/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "stress.hpp"

#include <cstdio>

using namespace pros::c;

namespace stress
{

namespace
{

constexpr uint32_t US_PER_MS = 1000;
constexpr uint32_t TICK_SLACK_US = 1100;

bool waited_long_enough(uint64_t start_us, uint32_t timeout_ms)
{
    uint64_t elapsed = micros() - start_us;
    return elapsed + TICK_SLACK_US >= (uint64_t)timeout_ms * US_PER_MS;
}

uint32_t pick_timeout(Rng &rng, bool allow_forever, uint32_t max_ms)
{
    uint32_t roll = rng.below(100);
    if (roll < 20)
    {
        return 0;
    }
    if (allow_forever && roll >= 85)
    {
        return TIMEOUT_MAX;
    }
    return rng.range(1, max_ms);
}

void hold_for(Rng &rng)
{
    switch (rng.below(5))
    {
    case 0:
        break;
    case 1:
        delay(0);
        break;
    case 2:
        delay(rng.below(3));
        break;
    case 3:
        spin_us(rng.below(200));
        break;
    default:
        for (uint32_t k = rng.below(20); k > 0; k--)
        {
            delay(0);
        }
        break;
    }
}

constexpr int MUTEX_WORKERS = 6;
constexpr int MUTEX_STRICT_FROM = 3;
constexpr uint32_t MUTEX_TIMEOUT_MAX_MS = 20;

Workload *mutex_load;
mutex_t mutex_handle;
struct
{
    volatile uint32_t a;
    volatile uint32_t b;
    uint32_t per[MUTEX_WORKERS];
} mutex_shared;

void mutex_worker(Worker &self)
{
    int id = (int)(intptr_t)self.arg;
    bool strict = id >= MUTEX_STRICT_FROM;
    Rng rng;
    while (true)
    {
        checkpoint(self);
        uint32_t timeout = pick_timeout(rng, strict, MUTEX_TIMEOUT_MAX_MS);
        uint64_t start = micros();
        if (!mutex_take(mutex_handle, timeout))
        {
            if (strict && timeout == TIMEOUT_MAX)
            {
                fail(*mutex_load, "%s: mutex_take(TIMEOUT_MAX) returned false",
                     self.name);
            }
            else if (strict && !waited_long_enough(start, timeout))
            {
                fail(*mutex_load, "%s: mutex_take(%lu) gave up after %lu us",
                     self.name, (unsigned long)timeout,
                     (unsigned long)(micros() - start));
            }
            continue;
        }
        if (mutex_get_owner(mutex_handle) != task_get_current())
        {
            fail(*mutex_load, "%s: mutex owner is not the task holding it",
                 self.name);
        }
        uint32_t a = mutex_shared.a;
        if (a != mutex_shared.b)
        {
            fail(*mutex_load, "%s: guarded pair torn on entry (%lu, %lu)",
                 self.name, (unsigned long)a, (unsigned long)mutex_shared.b);
        }
        hold_for(rng);
        if (mutex_shared.a != a)
        {
            fail(*mutex_load, "%s: guarded value changed while held",
                 self.name);
        }
        mutex_shared.a = a + 1;
        hold_for(rng);
        mutex_shared.b = a + 1;
        mutex_shared.per[id]++;
        if (!mutex_give(mutex_handle))
        {
            fail(*mutex_load, "%s: mutex_give failed for the owner", self.name);
        }
        self.load->ops.fetch_add(1);
        if (rng.chance(30))
        {
            delay(rng.below(3));
        }
    }
}

void mutex_audit(Workload &w)
{
    if (mutex_get_owner(mutex_handle) != nullptr)
    {
        fail(w, "mutex still owned while every worker is parked");
    }
    uint32_t sum = 0;
    for (uint32_t count : mutex_shared.per)
    {
        sum += count;
    }
    if (mutex_shared.a != sum || mutex_shared.b != sum)
    {
        fail(w, "guarded counters %lu/%lu, sum of increments %lu",
             (unsigned long)mutex_shared.a, (unsigned long)mutex_shared.b,
             (unsigned long)sum);
    }
}

constexpr int RECURSIVE_WORKERS = 3;
constexpr uint32_t RECURSIVE_DEPTH_MAX = 8;

Workload *recursive_load;
mutex_t recursive_handle;
struct
{
    volatile uint32_t depth;
    volatile uint32_t value;
    uint32_t per[RECURSIVE_WORKERS];
} recursive_shared;

void recursive_worker(Worker &self)
{
    int id = (int)(intptr_t)self.arg;
    Rng rng;
    while (true)
    {
        checkpoint(self);
        uint32_t timeout = pick_timeout(rng, false, MUTEX_TIMEOUT_MAX_MS);
        if (!mutex_recursive_take(recursive_handle, timeout))
        {
            continue;
        }
        if (recursive_shared.depth != 0)
        {
            fail(*recursive_load, "%s: depth %lu on first entry", self.name,
                 (unsigned long)recursive_shared.depth);
        }
        uint32_t depth = rng.range(1, RECURSIVE_DEPTH_MAX);
        uint32_t value = recursive_shared.value;
        recursive_shared.depth = 1;
        for (uint32_t level = 2; level <= depth; level++)
        {
            hold_for(rng);
            if (!mutex_recursive_take(recursive_handle,
                                      rng.chance(50) ? 0 : TIMEOUT_MAX))
            {
                fail(*recursive_load, "%s: nested take at level %lu failed",
                     self.name, (unsigned long)level);
                depth = level - 1;
                break;
            }
            if (recursive_shared.depth != level - 1)
            {
                fail(*recursive_load, "%s: depth %lu, expected %lu", self.name,
                     (unsigned long)recursive_shared.depth,
                     (unsigned long)(level - 1));
            }
            recursive_shared.depth = level;
        }
        if (mutex_get_owner(recursive_handle) != task_get_current())
        {
            fail(*recursive_load,
                 "%s: recursive mutex owner wrong at depth %lu", self.name,
                 (unsigned long)depth);
        }
        recursive_shared.value = value + 1;
        recursive_shared.per[id]++;
        for (uint32_t level = depth; level >= 1; level--)
        {
            if (recursive_shared.depth != level ||
                recursive_shared.value != value + 1)
            {
                fail(*recursive_load,
                     "%s: state changed under the recursive mutex", self.name);
            }
            recursive_shared.depth = level - 1;
            if (!mutex_recursive_give(recursive_handle))
            {
                fail(*recursive_load, "%s: give at level %lu failed", self.name,
                     (unsigned long)level);
            }
            if (level > 1)
            {
                hold_for(rng);
            }
        }
        if (mutex_get_owner(recursive_handle) == task_get_current())
        {
            fail(*recursive_load, "%s: still owner after the last give",
                 self.name);
        }
        if (mutex_recursive_give(recursive_handle))
        {
            fail(*recursive_load, "%s: extra give succeeded", self.name);
        }
        self.load->ops.fetch_add(1);
    }
}

void recursive_audit(Workload &w)
{
    uint32_t sum = 0;
    for (uint32_t count : recursive_shared.per)
    {
        sum += count;
    }
    if (recursive_shared.value != sum || recursive_shared.depth != 0 ||
        mutex_get_owner(recursive_handle) != nullptr)
    {
        fail(w, "value %lu, sum %lu, depth %lu",
             (unsigned long)recursive_shared.value, (unsigned long)sum,
             (unsigned long)recursive_shared.depth);
    }
}

constexpr int SEM_WORKERS = 7;
constexpr uint32_t SEM_MAX = 4;

Workload *sem_load;
sem_t counting;
std::atomic<uint32_t> sem_holders{0};

void sem_worker(Worker &self)
{
    Rng rng;
    while (true)
    {
        checkpoint(self);
        if (!sem_wait(counting, pick_timeout(rng, false, MUTEX_TIMEOUT_MAX_MS)))
        {
            continue;
        }
        uint32_t holders = sem_holders.fetch_add(1) + 1;
        if (holders > SEM_MAX)
        {
            fail(*sem_load, "%s: %lu holders of a %lu-count semaphore",
                 self.name, (unsigned long)holders, (unsigned long)SEM_MAX);
        }
        rtos_suspend_all();
        uint32_t snapshot_holders = sem_holders.load();
        uint32_t snapshot_count = sem_get_count(counting);
        rtos_resume_all();
        if (snapshot_count + snapshot_holders > SEM_MAX)
        {
            fail(*sem_load, "%s: count %lu with %lu holders", self.name,
                 (unsigned long)snapshot_count,
                 (unsigned long)snapshot_holders);
        }
        hold_for(rng);
        sem_holders.fetch_sub(1);
        if (!sem_post(counting))
        {
            fail(*sem_load, "%s: sem_post failed below the maximum", self.name);
        }
        self.load->ops.fetch_add(1);
    }
}

void sem_audit(Workload &w)
{
    if (sem_get_count(counting) != SEM_MAX || sem_holders.load() != 0)
    {
        fail(w, "count %lu, holders %lu while parked",
             (unsigned long)sem_get_count(counting),
             (unsigned long)sem_holders.load());
    }
    if (sem_post(counting))
    {
        fail(w, "sem_post above the maximum succeeded");
        sem_wait(counting, 0);
    }
}

constexpr uint32_t PINGPONG_WAIT_MS = 50;
constexpr uint32_t PARTNER_ALIVE_MS = 500;

Workload *pingpong_load;
sem_t ping_sem[2];
Worker *pingpong_workers[2];
volatile uint32_t pingpong_turn = 0;

bool partner_alive(const Worker *partner)
{
    return partner && millis() - partner->progress_ms.load() < PARTNER_ALIVE_MS;
}

void pingpong_worker(Worker &self)
{
    uint32_t side = (uint32_t)(intptr_t)self.arg;
    Rng rng;
    uint32_t waiting_since = millis();
    while (true)
    {
        if (checkpoint(self))
        {
            waiting_since = millis();
        }
        if (!sem_wait(ping_sem[side], PINGPONG_WAIT_MS))
        {
            if (!partner_alive(pingpong_workers[1 - side]))
            {
                waiting_since = millis();
            }
            else if (!g_pause.load() &&
                     millis() - waiting_since > LOST_WAKEUP_MS)
            {
                fail(*pingpong_load, "%s: no token for %lu ms", self.name,
                     (unsigned long)(millis() - waiting_since));
                waiting_since = millis();
            }
            continue;
        }
        uint32_t turn = pingpong_turn;
        if (turn % 2 != side)
        {
            fail(*pingpong_load, "%s: woke on turn %lu", self.name,
                 (unsigned long)turn);
        }
        if (rng.chance(10))
        {
            hold_for(rng);
        }
        pingpong_turn = turn + 1;
        sem_post(ping_sem[1 - side]);
        self.load->ops.fetch_add(1);
        waiting_since = millis();
    }
}

void pingpong_audit(Workload &w)
{
    uint32_t tokens = sem_get_count(ping_sem[0]) + sem_get_count(ping_sem[1]);
    if (tokens != 1)
    {
        fail(w, "%lu tokens in flight, expected 1", (unsigned long)tokens);
    }
    else if (sem_get_count(ping_sem[pingpong_turn % 2]) != 1)
    {
        fail(w, "token is on the wrong side for turn %lu",
             (unsigned long)pingpong_turn);
    }
}

constexpr uint32_t QUEUE_LENGTH = 4;
constexpr int QUEUE_PRODUCERS = 3;
constexpr int QUEUE_CONSUMERS = 3;
constexpr uint32_t QUEUE_TIMEOUT_MAX_MS = 10;
constexpr uint32_t QUEUE_RESET_ODDS = 500;

struct Message
{
    uint16_t producer;
    uint16_t kind;
    uint32_t seq;
    uint32_t check;
    uint32_t pad;
};

uint32_t message_check(const Message &m)
{
    return (m.seq * 0x9e3779b9u) ^ (m.producer * 0x85ebca6bu) ^ m.kind;
}

Workload *queue_load;
queue_t mpmc;
std::atomic<uint32_t> queue_sent[QUEUE_PRODUCERS];
std::atomic<uint32_t> queue_received{0};
std::atomic<uint32_t> queue_discarded{0};

void producer_worker(Worker &self)
{
    int id = (int)(intptr_t)self.arg;
    Rng rng;
    uint32_t seq = 1;
    while (true)
    {
        checkpoint(self);
        Message m{(uint16_t)id, 0, seq, 0, 0};
        m.check = message_check(m);
        if (!queue_append(mpmc, &m,
                          pick_timeout(rng, false, QUEUE_TIMEOUT_MAX_MS)))
        {
            continue;
        }
        queue_sent[id].fetch_add(1);
        seq++;
        self.load->ops.fetch_add(1);
        if (rng.chance(20))
        {
            hold_for(rng);
        }
    }
}

void consumer_worker(Worker &self)
{
    Rng rng;
    uint32_t last[QUEUE_PRODUCERS] = {};
    while (true)
    {
        checkpoint(self);
        if (rng.below(QUEUE_RESET_ODDS) == 0)
        {
            rtos_suspend_all();
            uint32_t waiting = queue_get_waiting(mpmc);
            uint32_t available = queue_get_available(mpmc);
            queue_reset(mpmc);
            queue_discarded.fetch_add(waiting);
            uint32_t after = queue_get_waiting(mpmc);
            rtos_resume_all();
            if (waiting + available != QUEUE_LENGTH || after != 0)
            {
                fail(*queue_load,
                     "%s: waiting %lu + available %lu, %lu after reset",
                     self.name, (unsigned long)waiting,
                     (unsigned long)available, (unsigned long)after);
            }
        }
        Message m;
        if (!queue_recv(mpmc, &m,
                        pick_timeout(rng, false, QUEUE_TIMEOUT_MAX_MS)))
        {
            continue;
        }
        queue_received.fetch_add(1);
        if (m.producer >= QUEUE_PRODUCERS || m.check != message_check(m))
        {
            fail(*queue_load, "%s: corrupt message (producer %u, seq %lu)",
                 self.name, m.producer, (unsigned long)m.seq);
            continue;
        }
        if (m.seq <= last[m.producer])
        {
            fail(*queue_load, "%s: producer %u seq %lu after %lu", self.name,
                 m.producer, (unsigned long)m.seq,
                 (unsigned long)last[m.producer]);
        }
        last[m.producer] = m.seq;
        self.load->ops.fetch_add(1);
        if (rng.chance(20))
        {
            hold_for(rng);
        }
    }
}

void queue_audit(Workload &w)
{
    uint32_t sent = 0;
    for (auto &count : queue_sent)
    {
        sent += count.load();
    }
    uint32_t waiting = queue_get_waiting(mpmc);
    uint32_t accounted =
        queue_received.load() + queue_discarded.load() + waiting;
    if (sent != accounted)
    {
        fail(w, "sent %lu, received %lu + discarded %lu + waiting %lu",
             (unsigned long)sent, (unsigned long)queue_received.load(),
             (unsigned long)queue_discarded.load(), (unsigned long)waiting);
    }
    if (waiting + queue_get_available(mpmc) != QUEUE_LENGTH)
    {
        fail(w, "waiting %lu + available %lu != %lu", (unsigned long)waiting,
             (unsigned long)queue_get_available(mpmc),
             (unsigned long)QUEUE_LENGTH);
    }
}

constexpr uint32_t SPSC_LENGTH = 2;
constexpr uint32_t SPSC_WAIT_MS = 50;
constexpr uint16_t KIND_NORMAL = 0;
constexpr uint16_t KIND_URGENT = 1;

Workload *spsc_load;
queue_t spsc;
Worker *spsc_producer_worker;
std::atomic<uint32_t> spsc_sent[2];
std::atomic<uint32_t> spsc_received[2];

void spsc_producer(Worker &self)
{
    Rng rng;
    uint32_t seq[2] = {1, 1};
    while (true)
    {
        checkpoint(self);
        bool urgent_free =
            spsc_sent[KIND_URGENT].load() == spsc_received[KIND_URGENT].load();
        uint16_t kind =
            urgent_free && rng.chance(10) ? KIND_URGENT : KIND_NORMAL;
        Message m{0, kind, seq[kind], 0, 0};
        m.check = message_check(m);
        bool sent = kind == KIND_URGENT
                        ? queue_prepend(spsc, &m, rng.below(SPSC_WAIT_MS))
                        : queue_append(spsc, &m, rng.below(SPSC_WAIT_MS));
        if (sent)
        {
            spsc_sent[kind].fetch_add(1);
            seq[kind]++;
            self.load->ops.fetch_add(1);
        }
        if (rng.chance(10))
        {
            hold_for(rng);
        }
    }
}

void spsc_consumer(Worker &self)
{
    Rng rng;
    uint32_t expect[2] = {1, 1};
    uint32_t waiting_since = millis();
    while (true)
    {
        if (checkpoint(self))
        {
            waiting_since = millis();
        }
        Message peeked;
        bool have_peek = rng.chance(50) &&
                         queue_peek(spsc, &peeked, rng.below(SPSC_WAIT_MS));
        Message m;
        if (!queue_recv(spsc, &m, SPSC_WAIT_MS))
        {
            if (have_peek)
            {
                fail(*spsc_load, "%s: recv failed after a successful peek",
                     self.name);
            }
            if (!partner_alive(spsc_producer_worker))
            {
                waiting_since = millis();
            }
            else if (!g_pause.load() &&
                     millis() - waiting_since > LOST_WAKEUP_MS)
            {
                fail(*spsc_load, "%s: nothing received for %lu ms", self.name,
                     (unsigned long)(millis() - waiting_since));
                waiting_since = millis();
            }
            continue;
        }
        waiting_since = millis();
        if (m.kind > KIND_URGENT || m.check != message_check(m))
        {
            fail(*spsc_load, "%s: corrupt message", self.name);
            continue;
        }
        if (have_peek && (peeked.kind != m.kind || peeked.seq != m.seq) &&
            m.kind != KIND_URGENT)
        {
            fail(*spsc_load,
                 "%s: peeked kind %u seq %lu, received kind %u seq %lu",
                 self.name, peeked.kind, (unsigned long)peeked.seq, m.kind,
                 (unsigned long)m.seq);
        }
        if (m.seq != expect[m.kind])
        {
            fail(*spsc_load, "%s: kind %u seq %lu, expected %lu", self.name,
                 m.kind, (unsigned long)m.seq, (unsigned long)expect[m.kind]);
        }
        expect[m.kind] = m.seq + 1;
        spsc_received[m.kind].fetch_add(1);
        self.load->ops.fetch_add(1);
        if (rng.chance(10))
        {
            hold_for(rng);
        }
    }
}

void spsc_audit(Workload &w)
{
    uint32_t sent = spsc_sent[0].load() + spsc_sent[1].load();
    uint32_t received = spsc_received[0].load() + spsc_received[1].load();
    uint32_t waiting = queue_get_waiting(spsc);
    if (sent != received + waiting)
    {
        fail(w, "sent %lu, received %lu, waiting %lu", (unsigned long)sent,
             (unsigned long)received, (unsigned long)waiting);
    }
}

constexpr uint32_t INHERIT_GAP_MIN_MS = 500;
constexpr uint32_t INHERIT_GAP_MAX_MS = 3000;
constexpr uint32_t INHERIT_HOLD_US = 4000;
constexpr uint32_t INHERIT_SPIN_US = 40000;
constexpr uint32_t INHERIT_LIMIT_US = 15000;
constexpr uint32_t INHERIT_SHORT_TIMEOUT_MS = 2;
constexpr uint32_t INHERIT_LOWERED = PRIO_INHERIT_LOW - 1;
constexpr uint32_t INHERIT_SETTLE_MS = 2;
constexpr uint32_t INHERIT_WAIT_MS = 200;

enum inherit_variant : uint32_t
{
    INHERIT_PLAIN,
    INHERIT_REBASE,
    INHERIT_TIMEOUT,
    INHERIT_VARIANTS,
};

Workload *inherit_load;
mutex_t inherit_mutex;
pros::task_t inherit_low_task;
pros::task_t inherit_mid_task;
std::atomic<bool> inherit_holding{false};
std::atomic<uint32_t> inherit_low_max{0};
std::atomic<uint32_t> inherit_rebase_kept{0};
std::atomic<uint32_t> inherit_variant{INHERIT_PLAIN};
std::atomic<uint32_t> inherit_worst_us{0};
std::atomic<uint32_t> inherit_rounds{0};

void inherit_low(Worker &self)
{
    while (true)
    {
        checkpoint(self);
        if (!task_notify_take(true, PARK_POLL_MS * 10))
        {
            continue;
        }
        if (!mutex_take(inherit_mutex, INHERIT_WAIT_MS))
        {
            fail(*inherit_load,
                 "low task could not take the uncontended mutex");
            continue;
        }
        inherit_holding.store(true);
        uint32_t max_seen = 0;
        bool rebased = false;
        uint64_t end = micros() + INHERIT_HOLD_US;
        while (micros() < end)
        {
            uint32_t now = task_get_priority(nullptr);
            max_seen = now > max_seen ? now : max_seen;
            if (!rebased && now == PRIO_INHERIT_HIGH &&
                inherit_variant.load() == INHERIT_REBASE)
            {
                rebased = true;
                task_set_priority(nullptr, INHERIT_LOWERED);
                inherit_rebase_kept.store(task_get_priority(nullptr));
            }
        }
        inherit_low_max.store(max_seen);
        inherit_holding.store(false);
        mutex_give(inherit_mutex);
        self.progress_ms.store(millis());
    }
}

void inherit_mid(Worker &self)
{
    while (true)
    {
        checkpoint(self);
        if (!task_notify_take(true, PARK_POLL_MS * 10))
        {
            continue;
        }
        spin_us(INHERIT_SPIN_US);
    }
}

void inherit_high(Worker &self)
{
    Rng rng;
    while (true)
    {
        uint32_t gap = rng.range(INHERIT_GAP_MIN_MS, INHERIT_GAP_MAX_MS);
        uint32_t start_gap = millis();
        while (millis() - start_gap < gap)
        {
            checkpoint(self);
            delay(PARK_POLL_MS * 10);
        }
        uint32_t variant = rng.below(INHERIT_VARIANTS);
        inherit_variant.store(variant);
        inherit_low_max.store(0);
        inherit_rebase_kept.store(0);
        task_set_priority(inherit_low_task, PRIO_INHERIT_LOW);
        task_notify(inherit_low_task);
        delay(INHERIT_SETTLE_MS);
        if (!inherit_holding.load())
        {
            delay(INHERIT_SETTLE_MS);
            continue;
        }
        task_notify(inherit_mid_task);
        if (variant == INHERIT_TIMEOUT)
        {
            bool got = mutex_take(inherit_mutex, INHERIT_SHORT_TIMEOUT_MS);
            if (got)
            {
                mutex_give(inherit_mutex);
            }
            else
            {
                uint32_t low_now = task_get_priority(inherit_low_task);
                if (inherit_holding.load() && low_now != PRIO_INHERIT_LOW)
                {
                    fail(*inherit_load,
                         "low task at priority %lu after the waiter timed out, "
                         "base %lu",
                         (unsigned long)low_now,
                         (unsigned long)PRIO_INHERIT_LOW);
                }
            }
            while (inherit_holding.load())
            {
                delay(1);
            }
        }
        else
        {
            uint64_t start = micros();
            if (!mutex_take(inherit_mutex, INHERIT_WAIT_MS))
            {
                fail(*inherit_load,
                     "high task timed out waiting for the low task's mutex");
                continue;
            }
            uint32_t waited = (uint32_t)(micros() - start);
            mutex_give(inherit_mutex);
            uint32_t low_after = task_get_priority(inherit_low_task);
            if (waited > inherit_worst_us.load())
            {
                inherit_worst_us.store(waited);
            }
            if (waited > INHERIT_LIMIT_US)
            {
                fail(*inherit_load,
                     "high task waited %lu us behind a medium task, "
                     "inheritance not applied",
                     (unsigned long)waited);
            }
            if (inherit_low_max.load() != PRIO_INHERIT_HIGH)
            {
                fail(*inherit_load,
                     "low task peaked at priority %lu, expected %lu",
                     (unsigned long)inherit_low_max.load(),
                     (unsigned long)PRIO_INHERIT_HIGH);
            }
            bool rebased =
                variant == INHERIT_REBASE && inherit_rebase_kept.load() != 0;
            uint32_t base = rebased ? INHERIT_LOWERED : PRIO_INHERIT_LOW;
            if (low_after != base)
            {
                fail(*inherit_load,
                     "low task at priority %lu after giving, base %lu",
                     (unsigned long)low_after, (unsigned long)base);
            }
            if (rebased && inherit_rebase_kept.load() != PRIO_INHERIT_HIGH)
            {
                fail(*inherit_load,
                     "lowering the base priority dropped an inherited priority "
                     "to %lu",
                     (unsigned long)inherit_rebase_kept.load());
            }
        }
        task_set_priority(inherit_low_task, PRIO_INHERIT_LOW);
        inherit_rounds.fetch_add(1);
        self.load->ops.fetch_add(1);
    }
}

} // namespace

void start_sync()
{
    char name[24];

    mutex_load = &workload("mutex", mutex_audit);
    mutex_handle = mutex_create();
    for (int k = 0; k < MUTEX_WORKERS; k++)
    {
        snprintf(name, sizeof name, "mutex %d", k);
        spawn(*mutex_load, name, mutex_worker, (void *)(intptr_t)k,
              PRIO_WORKER_MIN + k % PRIO_WORKER_MAX, STACK_WORKER,
              k >= MUTEX_STRICT_FROM ? CHAOS_SUSPEND | CHAOS_PRIORITY
                                     : CHAOS_ALL);
    }

    recursive_load = &workload("recursive", recursive_audit);
    recursive_handle = mutex_recursive_create();
    for (int k = 0; k < RECURSIVE_WORKERS; k++)
    {
        snprintf(name, sizeof name, "recursive %d", k);
        spawn(*recursive_load, name, recursive_worker, (void *)(intptr_t)k,
              2 + 2 * k, STACK_WORKER, CHAOS_ALL);
    }

    sem_load = &workload("sem", sem_audit);
    counting = sem_create(SEM_MAX, SEM_MAX);
    for (int k = 0; k < SEM_WORKERS; k++)
    {
        snprintf(name, sizeof name, "sem %d", k);
        spawn(*sem_load, name, sem_worker, nullptr, PRIO_WORKER_MIN + k,
              STACK_WORKER, CHAOS_ALL);
    }

    pingpong_load = &workload("pingpong", pingpong_audit);
    ping_sem[0] = sem_binary_create();
    ping_sem[1] = sem_binary_create();
    sem_post(ping_sem[0]);
    pingpong_workers[0] = &spawn(*pingpong_load, "ping", pingpong_worker,
                                 (void *)0, 4, STACK_WORKER, CHAOS_ALL);
    pingpong_workers[1] = &spawn(*pingpong_load, "pong", pingpong_worker,
                                 (void *)1, 6, STACK_WORKER, CHAOS_ALL);

    queue_load = &workload("queue", queue_audit);
    mpmc = queue_create(QUEUE_LENGTH, sizeof(Message));
    for (int k = 0; k < QUEUE_PRODUCERS; k++)
    {
        snprintf(name, sizeof name, "producer %d", k);
        spawn(*queue_load, name, producer_worker, (void *)(intptr_t)k, 3 + k,
              STACK_WORKER, CHAOS_ALL);
    }
    for (int k = 0; k < QUEUE_CONSUMERS; k++)
    {
        snprintf(name, sizeof name, "consumer %d", k);
        spawn(*queue_load, name, consumer_worker, nullptr, 2 + 2 * k,
              STACK_WORKER, CHAOS_ALL);
    }

    spsc_load = &workload("spsc", spsc_audit);
    spsc = queue_create(SPSC_LENGTH, sizeof(Message));
    spsc_producer_worker = &spawn(*spsc_load, "spsc producer", spsc_producer,
                                  nullptr, 5, STACK_WORKER, CHAOS_ALL);
    spawn(*spsc_load, "spsc consumer", spsc_consumer, nullptr, 5, STACK_WORKER,
          CHAOS_ALL);

    inherit_load = &workload("inherit");
    inherit_mutex = mutex_create();
    inherit_low_task = spawn(*inherit_load, "inherit low", inherit_low, nullptr,
                             PRIO_INHERIT_LOW, STACK_WORKER, CHAOS_NONE)
                           .task;
    inherit_mid_task = spawn(*inherit_load, "inherit mid", inherit_mid, nullptr,
                             PRIO_INHERIT_MID, STACK_WORKER, CHAOS_NONE)
                           .task;
    spawn(*inherit_load, "inherit high", inherit_high, nullptr,
          PRIO_INHERIT_HIGH, STACK_WORKER, CHAOS_NONE);
}

} // namespace stress
