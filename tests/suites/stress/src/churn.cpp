/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "stress.hpp"

#include <cstdio>
#include <cstring>

using namespace pros::c;

namespace stress
{

namespace
{

constexpr size_t SLOTS = 24;
constexpr size_t STATIC_SLOTS = 4;
constexpr size_t STATIC_TCB_BYTES = 1024;
constexpr size_t SLOT_NAME = 24;
constexpr uint32_t VICTIM_LIFE_MIN_MS = 10;
constexpr uint32_t VICTIM_LIFE_MAX_MS = 500;
constexpr uint32_t MORTAL_OVERDUE_MS = 15000;
constexpr uint32_t DRAIN_TIMEOUT_MS = PARK_TIMEOUT_MS - 3000;
constexpr uint32_t REAP_WAIT_MS = 50;
constexpr uint32_t STEP_MAX_MS = 3;
constexpr uint32_t VICTIM_WAIT_MAX_MS = 50;

enum slot_state : uint32_t
{
    SLOT_FREE,
    SLOT_MORTAL,
    SLOT_VICTIM,
    SLOT_JOIN_TARGET,
    SLOT_JOINER,
};

enum mortal_kind : uint32_t
{
    KIND_RETURN,
    KIND_DELETE_NULL,
    KIND_DELETE_SELF,
    KIND_LAMBDA,
    KIND_STATIC,
    KIND_MIN_STACK,
    KINDS,
};

enum victim_error : uint32_t
{
    ERROR_HELD_TAKEN,
    ERROR_NEVER_SEM_TAKEN,
    ERROR_NEVER_QUEUE_RECEIVED,
    ERROR_CONTENDED_OWNER,
    ERROR_DELAY_UNTIL,
    VICTIM_ERRORS,
};

const char *const victim_error_text[VICTIM_ERRORS] = {
    "a victim took a mutex that is never given",
    "a victim took a semaphore that is never posted",
    "a victim received from a queue that is never written",
    "a victim holding the contended mutex is not its owner",
    "task_delay_until did not advance the wake time by the period",
};

struct Slot
{
    std::atomic<uint32_t> state{SLOT_FREE};
    pros::task_t task;
    uint32_t kind;
    uint32_t serial;
    uint32_t deadline;
    int static_index;
    Slot *partner;
    bool overdue_reported;
    bool starved_counted;
    uint32_t waiting_since;
    std::atomic<bool> finished{false};
    std::atomic<bool> in_critical{false};
    char name[SLOT_NAME];
};

Workload *churn_load;
Worker *reaper;
Slot slots[SLOTS];
alignas(8) uint8_t static_tcbs[STATIC_SLOTS][STATIC_TCB_BYTES];
uint32_t static_stacks[STATIC_SLOTS][STACK_WORKER];
bool static_busy[STATIC_SLOTS];

mutex_t contended;
mutex_t held_mutex;
sem_t never_sem;
sem_t holder_sem;
queue_t never_queue;

std::atomic<uint32_t> victim_errors[VICTIM_ERRORS];
uint32_t victim_errors_reported[VICTIM_ERRORS];

std::atomic<uint32_t> spawned{0};
std::atomic<uint32_t> deaths_seen{0};
std::atomic<uint32_t> kills{0};
std::atomic<uint32_t> mortals_done{0};
std::atomic<uint32_t> joins{0};
std::atomic<uint32_t> static_reuses{0};
std::atomic<uint32_t> create_failures{0};
std::atomic<uint32_t> kill_retries{0};
std::atomic<uint32_t> heap_backoffs{0};
std::atomic<uint32_t> starved{0};
constexpr size_t HEAP_RESERVE = 128 * 1024;
constexpr uint32_t STUCK_MS = 1000;
constexpr uint32_t VICTIM_ACTIONS = 11;
constexpr uint32_t VICTIM_SUBSCRIBES = 9;
uint32_t serial_next = 1;

void hold_scheduler()
{
    if (!reference_kernel())
    {
        rtos_suspend_all();
    }
}

void release_scheduler()
{
    if (!reference_kernel())
    {
        rtos_resume_all();
    }
}

void victim_error_raise(victim_error code) { victim_errors[code].fetch_add(1); }

const char *wait_state_name(uint32_t state)
{
    return state == E_TASK_STATE_SUSPENDED ? "suspended" : "blocked";
}

void watch_overdue(Slot &s, uint32_t now, bool waiting_expected)
{
    if (s.overdue_reported || (int32_t)(now - s.deadline) < 0)
    {
        return;
    }
    uint32_t state = task_get_state(s.task);
    bool waiting =
        state == E_TASK_STATE_BLOCKED || state == E_TASK_STATE_SUSPENDED;
    if (!waiting || waiting_expected)
    {
        s.waiting_since = 0;
        if (!s.starved_counted)
        {
            s.starved_counted = true;
            starved.fetch_add(1);
        }
        return;
    }
    if (s.waiting_since == 0)
    {
        s.waiting_since = now | 1;
        return;
    }
    if (now - s.waiting_since > STUCK_MS)
    {
        s.overdue_reported = true;
        if (s.partner)
        {
            fail(*churn_load, "%s still %s %lu ms after %s ended", s.name,
                 wait_state_name(state), (unsigned long)(now - s.waiting_since),
                 s.partner->name);
        }
        else
        {
            fail(*churn_load,
                 "%s (kind %lu) %s for %lu ms with nothing to wait for", s.name,
                 (unsigned long)s.kind, wait_state_name(state),
                 (unsigned long)(now - s.waiting_since));
        }
    }
}

void mortal_body(Rng &rng, uint32_t kind)
{
    switch (rng.below(4))
    {
    case 0:
        delay(rng.below(20));
        break;
    case 1:
        spin_us(rng.below(kind == KIND_MIN_STACK ? 200 : 2000));
        break;
    case 2:
        for (uint32_t k = rng.below(10); k > 0; k--)
        {
            delay(0);
        }
        break;
    default:
        break;
    }
}

void mortal_main(void *parameters)
{
    Slot &s = *static_cast<Slot *>(parameters);
    Rng rng;
    uint32_t kind = s.kind;
    mortal_body(rng, kind);
    s.finished.store(true);
    if (kind == KIND_DELETE_NULL)
    {
        task_delete(nullptr);
    }
    else if (kind == KIND_DELETE_SELF)
    {
        task_delete(task_get_current());
    }
}

void joiner_main(void *parameters)
{
    Slot &s = *static_cast<Slot *>(parameters);
    Slot &target = *s.partner;
    task_join(target.task);
    if (!target.finished.load())
    {
        fail(*churn_load, "%s: task_join returned before %s ended", s.name,
             target.name);
    }
    joins.fetch_add(1);
    s.finished.store(true);
}

uint32_t victim_timeout(Rng &rng)
{
    return rng.chance(30) ? TIMEOUT_MAX : rng.range(1, VICTIM_WAIT_MAX_MS);
}

void victim_main(void *parameters)
{
    Slot &s = *static_cast<Slot *>(parameters);
    Slot *self_slot = &s;
    Rng rng;
    while (true)
    {
        uint32_t action = rng.below(VICTIM_ACTIONS);
        if (reference_kernel() && action == VICTIM_SUBSCRIBES)
        {
            continue;
        }
        switch (action)
        {
        case 0:
            delay(rng.range(1, 20));
            break;
        case 1:
            self_slot->in_critical.store(true);
            if (mutex_take(contended, rng.below(10)))
            {
                if (mutex_get_owner(contended) != task_get_current())
                {
                    victim_error_raise(ERROR_CONTENDED_OWNER);
                }
                spin_us(rng.below(100));
                mutex_give(contended);
            }
            self_slot->in_critical.store(false);
            break;
        case 2:
            if (mutex_take(held_mutex, rng.range(1, 30)))
            {
                victim_error_raise(ERROR_HELD_TAKEN);
                mutex_give(held_mutex);
            }
            break;
        case 3:
            if (sem_wait(never_sem, victim_timeout(rng)))
            {
                victim_error_raise(ERROR_NEVER_SEM_TAKEN);
            }
            break;
        case 4:
        {
            uint32_t item;
            if (queue_recv(never_queue, &item, victim_timeout(rng)))
            {
                victim_error_raise(ERROR_NEVER_QUEUE_RECEIVED);
            }
            break;
        }
        case 5:
            task_notify_take(true, victim_timeout(rng));
            break;
        case 6:
            task_suspend(nullptr);
            break;
        case 7:
            spin_us(rng.below(500));
            break;
        case 8:
            delay(0);
            break;
        case VICTIM_SUBSCRIBES:
        {
            hold_scheduler();
            size_t start = rng.below(SLOTS);
            for (size_t k = 0; k < SLOTS; k++)
            {
                Slot &other = slots[(start + k) % SLOTS];
                if (&other != self_slot && other.state.load() == SLOT_VICTIM)
                {
                    task_notify_when_deleting(other.task, nullptr, 1,
                                              E_NOTIFY_ACTION_INCR);
                    break;
                }
            }
            release_scheduler();
            task_notify_take(true, rng.range(1, 100));
            break;
        }
        default:
        {
            uint32_t period = rng.range(1, 10);
            uint32_t previous = millis();
            uint32_t expected = previous + period;
            task_delay_until(&previous, period);
            if (previous != expected)
            {
                victim_error_raise(ERROR_DELAY_UNTIL);
            }
            break;
        }
        }
    }
}

Slot *free_slot()
{
    for (auto &s : slots)
    {
        if (s.state.load() == SLOT_FREE)
        {
            return &s;
        }
    }
    return nullptr;
}

int free_static()
{
    for (size_t k = 0; k < STATIC_SLOTS; k++)
    {
        if (!static_busy[k])
        {
            return (int)k;
        }
    }
    return -1;
}

void prepare(Slot &s, uint32_t kind, uint32_t lifetime, const char *prefix)
{
    s.kind = kind;
    s.serial = serial_next++;
    s.deadline = millis() + lifetime;
    s.static_index = -1;
    s.partner = nullptr;
    s.overdue_reported = false;
    s.starved_counted = false;
    s.waiting_since = 0;
    s.finished.store(false);
    s.in_critical.store(false);
    s.task = nullptr;
    snprintf(s.name, sizeof s.name, "%s%lu", prefix, (unsigned long)s.serial);
}

bool publish(Slot &s, pros::task_t task, slot_state state)
{
    if (task == nullptr)
    {
        create_failures.fetch_add(1);
        return false;
    }
    s.task = task;
    task_notify_when_deleting(task, reaper->task, 1, E_NOTIFY_ACTION_INCR);
    spawned.fetch_add(1);
    s.state.store(state);
    return true;
}

void spawn_mortal(Rng &rng)
{
    Slot *s = free_slot();
    if (!s)
    {
        return;
    }
    uint32_t kind = rng.below(KINDS);
    int static_index = kind == KIND_STATIC ? free_static() : -1;
    if (kind == KIND_STATIC && static_index < 0)
    {
        kind = KIND_RETURN;
    }
    prepare(*s, kind, MORTAL_OVERDUE_MS, "m");
    uint32_t priority = rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX);
    hold_scheduler();
    pros::task_t task = nullptr;
    switch (kind)
    {
    case KIND_LAMBDA:
        task = pros::Task::create([s] { mortal_main(s); }, priority,
                                  STACK_WORKER, s->name);
        break;
    case KIND_STATIC:
        task = task_create_static(mortal_main, s, priority, STACK_WORKER,
                                  s->name, static_stacks[static_index],
                                  static_tcbs[static_index]);
        if (task)
        {
            s->static_index = static_index;
            static_busy[static_index] = true;
            static_reuses.fetch_add(1);
        }
        break;
    case KIND_MIN_STACK:
        task = task_create(mortal_main, s, priority, TASK_STACK_DEPTH_MIN,
                           s->name);
        break;
    default:
        task = task_create(mortal_main, s, priority,
                           rng.range(STACK_SMALL * 2, STACK_WORKER), s->name);
        break;
    }
    publish(*s, task, SLOT_MORTAL);
    release_scheduler();
}

void spawn_victim(Rng &rng)
{
    Slot *s = free_slot();
    if (!s)
    {
        return;
    }
    prepare(*s, 0, rng.range(VICTIM_LIFE_MIN_MS, VICTIM_LIFE_MAX_MS), "v");
    uint32_t priority = rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX);
    hold_scheduler();
    publish(*s,
            task_create(victim_main, s, priority,
                        rng.range(STACK_SMALL * 2, STACK_WORKER), s->name),
            SLOT_VICTIM);
    release_scheduler();
}

void spawn_join_pair(Rng &rng)
{
    Slot *target = free_slot();
    if (!target)
    {
        return;
    }
    target->state.store(SLOT_JOIN_TARGET);
    Slot *joiner = free_slot();
    target->state.store(SLOT_FREE);
    if (!joiner)
    {
        return;
    }
    prepare(*target, rng.chance(50) ? KIND_RETURN : KIND_DELETE_NULL,
            MORTAL_OVERDUE_MS, "t");
    prepare(*joiner, 0, MORTAL_OVERDUE_MS, "j");
    joiner->partner = target;
    uint32_t target_priority = rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX - 1);
    uint32_t joiner_priority = rng.range(target_priority + 1, PRIO_WORKER_MAX);
    hold_scheduler();
    if (publish(*target,
                task_create(mortal_main, target, target_priority, STACK_WORKER,
                            target->name),
                SLOT_JOIN_TARGET))
    {
        if (!publish(*joiner,
                     task_create(joiner_main, joiner, joiner_priority,
                                 STACK_WORKER, joiner->name),
                     SLOT_JOINER))
        {
            target->state.store(SLOT_MORTAL);
        }
    }
    release_scheduler();
}

bool kill(Slot &s)
{
    hold_scheduler();
    bool killable = !s.in_critical.load();
    if (killable)
    {
        task_delete(s.task);
        s.state.store(SLOT_FREE);
    }
    release_scheduler();
    if (killable)
    {
        kills.fetch_add(1);
    }
    else
    {
        kill_retries.fetch_add(1);
    }
    return killable;
}

void reclaim(bool drain)
{
    uint32_t now = millis();
    for (auto &s : slots)
    {
        switch (s.state.load())
        {
        case SLOT_MORTAL:
            if (s.finished.load())
            {
                if (s.static_index >= 0)
                {
                    if (task_get_state(s.task) != E_TASK_STATE_DELETED)
                    {
                        break;
                    }
                    static_busy[s.static_index] = false;
                }
                mortals_done.fetch_add(1);
                s.state.store(SLOT_FREE);
            }
            else
            {
                watch_overdue(s, now, false);
            }
            break;
        case SLOT_JOINER:
            if (s.finished.load())
            {
                mortals_done.fetch_add(2);
                s.partner->state.store(SLOT_FREE);
                s.state.store(SLOT_FREE);
            }
            else
            {
                watch_overdue(s, now, !s.partner->finished.load());
            }
            break;
        case SLOT_JOIN_TARGET:
            if (!s.finished.load())
            {
                watch_overdue(s, now, false);
            }
            break;
        case SLOT_VICTIM:
            if (drain || (int32_t)(now - s.deadline) >= 0)
            {
                kill(s);
            }
            break;
        default:
            break;
        }
    }
}

void poke_victim(Rng &rng)
{
    size_t start = rng.below(SLOTS);
    for (size_t k = 0; k < SLOTS; k++)
    {
        Slot &s = slots[(start + k) % SLOTS];
        if (s.state.load() != SLOT_VICTIM)
        {
            continue;
        }
        switch (rng.below(6))
        {
        case 0:
            task_resume(s.task);
            break;
        case 1:
            task_notify(s.task);
            break;
        case 2:
            task_abort_delay(s.task);
            break;
        case 3:
            task_set_priority(s.task,
                              rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX));
            break;
        case 4:
            if (task_get_by_name(s.name) != s.task)
            {
                fail(*churn_load,
                     "task_get_by_name(\"%s\") returned the wrong task",
                     s.name);
            }
            break;
        default:
        {
            uint32_t state = task_get_state(s.task);
            if (state == E_TASK_STATE_DELETED || state == E_TASK_STATE_INVALID)
            {
                fail(*churn_load, "live victim %s reports state %lu", s.name,
                     (unsigned long)state);
            }
            break;
        }
        }
        return;
    }
}

void report_victim_errors()
{
    for (uint32_t k = 0; k < VICTIM_ERRORS; k++)
    {
        uint32_t now = victim_errors[k].load();
        if (now != victim_errors_reported[k])
        {
            fail(*churn_load, "%s (%lu times)", victim_error_text[k],
                 (unsigned long)(now - victim_errors_reported[k]));
            victim_errors_reported[k] = now;
        }
    }
}

bool all_free()
{
    for (auto &s : slots)
    {
        if (s.state.load() != SLOT_FREE)
        {
            return false;
        }
    }
    return true;
}

void drain()
{
    uint32_t start = millis();
    while (!all_free())
    {
        reclaim(true);
        if (millis() - start > DRAIN_TIMEOUT_MS)
        {
            for (auto &s : slots)
            {
                if (s.state.load() != SLOT_FREE)
                {
                    fail(*churn_load,
                         "%s did not finish before the audit (state %lu, "
                         "finished %d)",
                         s.name, (unsigned long)s.state.load(),
                         s.finished.load());
                }
            }
            return;
        }
        delay(PARK_POLL_MS);
    }
}

void controller(Worker &self)
{
    Rng rng;
    while (mutex_get_owner(held_mutex) == nullptr)
    {
        delay(1);
    }
    while (true)
    {
        if (g_pause.load())
        {
            drain();
            report_victim_errors();
            park(self);
            continue;
        }
        self.progress_ms.store(millis());
        reclaim(false);
        uint32_t roll = rng.below(100);
        if (xPortGetFreeHeapSize() < HEAP_RESERVE)
        {
            heap_backoffs.fetch_add(1);
            poke_victim(rng);
        }
        else if (roll < 40)
        {
            spawn_mortal(rng);
        }
        else if (roll < 70)
        {
            spawn_victim(rng);
        }
        else if (roll < 80)
        {
            spawn_join_pair(rng);
        }
        else
        {
            poke_victim(rng);
        }
        report_victim_errors();
        self.load->ops.fetch_add(1);
        delay(rng.range(1, STEP_MAX_MS));
    }
}

void reaper_worker(Worker &self)
{
    while (true)
    {
        checkpoint(self);
        deaths_seen.fetch_add(task_notify_take(true, REAP_WAIT_MS));
    }
}

void holder_task(void *)
{
    mutex_take(held_mutex, TIMEOUT_MAX);
    while (true)
    {
        sem_wait(holder_sem, TIMEOUT_MAX);
    }
}

void churn_audit(Workload &w)
{
    uint32_t pending = 0;
    task_notify_ext(reaper->task, 0, E_NOTIFY_ACTION_NONE, &pending);
    uint32_t seen = deaths_seen.load() + pending;
    if (seen != spawned.load())
    {
        fail(w, "%lu tasks spawned, %lu deletion notifications",
             (unsigned long)spawned.load(), (unsigned long)seen);
    }
    if (mutex_get_owner(contended) != nullptr)
    {
        fail(w, "contended mutex still owned with no victims alive");
    }
}

} // namespace

void churn_status(char *buffer, size_t length)
{
    uint32_t live = 0;
    for (auto &s : slots)
    {
        live += s.state.load() != SLOT_FREE;
    }
    snprintf(
        buffer, length,
        "%lu spawned, %lu kills (%lu deferred), %lu ended on their own, %lu "
        "joins, %lu static, %lu live, "
        "%lu create failures, %lu heap backoffs, %lu starved past 15 s",
        (unsigned long)spawned.load(), (unsigned long)kills.load(),
        (unsigned long)kill_retries.load(), (unsigned long)mortals_done.load(),
        (unsigned long)joins.load(), (unsigned long)static_reuses.load(),
        (unsigned long)live, (unsigned long)create_failures.load(),
        (unsigned long)heap_backoffs.load(), (unsigned long)starved.load());
}

void start_churn()
{
    churn_load = &workload("churn", churn_audit);
    contended = mutex_create();
    held_mutex = mutex_create();
    never_sem = sem_binary_create();
    holder_sem = sem_binary_create();
    never_queue = queue_create(1, sizeof(uint32_t));
    task_create(holder_task, nullptr, PRIO_WORKER_MIN, STACK_SMALL,
                "stress mutex holder");
    reaper = &spawn(*churn_load, "churn reaper", reaper_worker, nullptr,
                    PRIO_CHURN, STACK_WORKER, CHAOS_NONE);
    spawn(*churn_load, "churn control", controller, nullptr, PRIO_CHURN,
          STACK_LARGE, CHAOS_NONE);
}

} // namespace stress
