/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stddef.h>

#include "rtos/delete_notify.h"

struct subscription
{
    struct subscription *next;
    TaskHandle_t target;
    TaskHandle_t subscriber;
    uint32_t value;
    eNotifyAction action;
};

static struct subscription *subscriptions;

static struct subscription *find(TaskHandle_t target, TaskHandle_t subscriber)
{
    for (struct subscription *entry = subscriptions; entry != NULL;
         entry = entry->next)
    {
        if (entry->target == target && entry->subscriber == subscriber)
        {
            return entry;
        }
    }
    return NULL;
}

static struct subscription *add(TaskHandle_t target, TaskHandle_t subscriber)
{
    struct subscription *entry = pvPortMalloc(sizeof(*entry));
    if (entry != NULL)
    {
        *entry = (struct subscription){
            .next = subscriptions,
            .target = target,
            .subscriber = subscriber,
        };
        subscriptions = entry;
    }
    return entry;
}

bool delete_notify_subscribe(TaskHandle_t target, TaskHandle_t subscriber,
                             uint32_t value, eNotifyAction action)
{
    if (target == NULL || subscriber == NULL || target == subscriber)
    {
        return false;
    }

    bool subscribed = false;
    vTaskSuspendAll();
    if (eTaskGetState(target) != eDeleted)
    {
        struct subscription *entry = find(target, subscriber);
        if (entry == NULL)
        {
            entry = add(target, subscriber);
        }
        if (entry != NULL)
        {
            entry->value = value;
            entry->action = action;
            subscribed = true;
        }
    }
    xTaskResumeAll();
    return subscribed;
}

void delete_notify_publish(TaskHandle_t task)
{
    vTaskSuspendAll();
    struct subscription **link = &subscriptions;
    while (*link != NULL)
    {
        struct subscription *entry = *link;
        if (entry->target != task && entry->subscriber != task)
        {
            link = &entry->next;
            continue;
        }
        if (entry->target == task)
        {
            xTaskGenericNotify(entry->subscriber, tskDEFAULT_INDEX_TO_NOTIFY,
                               entry->value, entry->action, NULL);
        }
        *link = entry->next;
        vPortFree(entry);
    }
    xTaskResumeAll();
}
