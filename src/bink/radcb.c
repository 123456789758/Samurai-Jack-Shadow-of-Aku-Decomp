// RAD Game Tools periodic callback handler (Bink SDK, shared/time/radcb.c)
// Function names from the BFBB decomp's symbol map; layout from the Samurai Jack DOL.

#include "radcb.h"

void* memset(); // called unprototyped in the original

static u32 remove_cb_from_list(RADCBHANDLER* h, RADCB* cb)
{
    RADCB* c;

    if (h == NULL)
    {
        return 0;
    }
    c = h->callbacks;
    if (c == cb)
    {
        h->callbacks = c->next;
        return 1;
    }
    while (c->next != NULL)
    {
        RADCB* n = c->next;
        if (n == cb)
        {
            c->next = n->next;
            return 1;
        }
        c = n;
    }
    return 0;
}

static void insert_cb_by_priority(RADCB** list, RADCB* cb)
{
    RADCB* c;
    RADCB* n = *list;

    if (n == NULL)
    {
        cb->run_next = n;
        *list = cb;
    }
    else if (cb->priority >= n->priority)
    {
        cb->run_next = n;
        *list = cb;
    }
    else
    {
        for (c = n; c->run_next != NULL; c = c->run_next)
        {
            if (cb->priority >= c->run_next->priority)
            {
                cb->run_next = c->run_next;
                c->run_next = cb;
                return;
            }
        }
        cb->run_next = NULL;
        c->run_next = cb;
    }
}

static void call_callbacks(RADCBHANDLER* h)
{
    RADCB* list;
    RADCB* cb;

    h->tick++;
    if (h->state == 1)
    {
        list = NULL;
        for (cb = h->callbacks; cb != NULL; cb = cb->next)
        {
            if (h->state != 1)
            {
                return;
            }
            if (cb->state == 1)
            {
                if ((cb->priority = cb->check(cb, h->tick)) != 0)
                {
                    insert_cb_by_priority(&list, cb);
                }
            }
        }
        for (cb = list; cb != NULL; cb = cb->run_next)
        {
            cb->run(cb, h->tick);
        }
    }
}

static void RAD_callback_timer(OSAlarm* alarm, OSContext* context)
{
    RADCBHANDLER* h = (RADCBHANDLER*)((u8*)alarm - 8);

    if (h != NULL && h->callbacks != NULL)
    {
        BOOL enabled = OSEnableInterrupts();
        call_callbacks(h);
        OSRestoreInterrupts(enabled);
    }
}

RADCBHANDLER* RADCB_allocate_handler(s32 hz)
{
    RADCBHANDLER* h = radmalloc(sizeof(RADCBHANDLER));

    if (h != NULL)
    {
        memset(h, 0, sizeof(RADCBHANDLER));
        h->state = 0;
        h->suspend_count = 1;
        h->callbacks = NULL;
        h->tick = 1;
        h->count = 0;
        if (hz < 0)
        {
            hz = -hz;
        }
        h->hz = hz;
    }
    return h;
}

void RADCB_register_callback(RADCBHANDLER* h, RADCB* cb, RADCBCHECK check, RADCBRUN run)
{
    BOOL enabled = OSDisableInterrupts();

    cb->state = 1;
    cb->check = check;
    cb->run = run;
    cb->suspend_count = 0;
    cb->next = h->callbacks;
    h->callbacks = cb;
    h->count++;
    OSRestoreInterrupts(enabled);
}

u32 RADCB_unregister_callback(RADCBHANDLER* h, RADCB* cb, u32 flags)
{
    u32 freed = 0;

    if (h != NULL && cb != NULL && cb->run != NULL && cb->check != NULL)
    {
        BOOL enabled = OSDisableInterrupts();
        if (remove_cb_from_list(h, cb))
        {
            h->count--;
            if ((flags & 1) && h->callbacks == NULL)
            {
                freed = 1;
                RADCB_free_handler(h);
            }
        }
        OSRestoreInterrupts(enabled);
    }
    return freed;
}

s32 RADCB_unregister_2_callbacks(RADCBHANDLER* h1, RADCB* cb1, RADCBHANDLER* h2, RADCB* cb2, u32 flags)
{
    return RADCB_unregister_callback(h1, cb1, flags) | (RADCB_unregister_callback(h2, cb2, flags) << 1);
}

u32 RADCB_registered_count(RADCBHANDLER* h)
{
    return h->count;
}

u32 RADCB_try_to_suspend_handler(RADCBHANDLER* h)
{
    u32 suspended;

    if (h != NULL)
    {
        BOOL enabled = OSDisableInterrupts();
        if (h->state == 1)
        {
            h->state = 2;
        }
        h->suspend_count++;
        OSRestoreInterrupts(enabled);
        suspended = 1;
        if (h->state == 1)
        {
            suspended = 0;
        }
    }
    else
    {
        suspended = 1;
    }
    return suspended;
}

void RADCB_suspend_handler(RADCBHANDLER* h)
{
    while (!RADCB_try_to_suspend_handler(h))
    {
        OSYieldThread();
    }
}

void RADCB_resume_handler(RADCBHANDLER* h)
{
    if (h != NULL)
    {
        BOOL enabled = OSDisableInterrupts();
        h->suspend_count--;
        if (h->suspend_count == 0)
        {
            if (h->state == 0)
            {
                OSSetPeriodicAlarm(&h->alarm, OSGetTime(), OSMillisecondsToTicks(1000 / h->hz), RAD_callback_timer);
            }
            h->state = 1;
        }
        OSRestoreInterrupts(enabled);
    }
}

u32 RADCB_try_to_suspend_callback(RADCBHANDLER* h, RADCB* cb)
{
    u32 suspended;

    if (h != NULL && cb != NULL && cb->run != NULL && cb->check != NULL)
    {
        BOOL enabled = OSDisableInterrupts();
        if (cb->state == 1)
        {
            cb->state = 2;
        }
        cb->suspend_count++;
        OSRestoreInterrupts(enabled);
        suspended = 1;
        if (cb->state == 1)
        {
            suspended = 0;
        }
    }
    else
    {
        suspended = 1;
    }
    return suspended;
}

void RADCB_suspend_callback(RADCBHANDLER* h, RADCB* cb)
{
    if (h != NULL && cb != NULL && cb->run != NULL && cb->check != NULL)
    {
        while (!RADCB_try_to_suspend_callback(h, cb))
        {
            OSYieldThread();
        }
    }
}

void RADCB_suspend_2_callbacks(RADCBHANDLER* h1, RADCB* cb1, RADCBHANDLER* h2, RADCB* cb2)
{
    RADCB_suspend_callback(h1, cb1);
    RADCB_suspend_callback(h2, cb2);
}

void RADCB_resume_callback(RADCBHANDLER* h, RADCB* cb)
{
    if (h != NULL && cb != NULL && cb->run != NULL && cb->check != NULL)
    {
        BOOL enabled = OSDisableInterrupts();
        cb->suspend_count--;
        if (cb->suspend_count == 0)
        {
            cb->state = 1;
        }
        OSRestoreInterrupts(enabled);
    }
}

void RADCB_suspend_2_handlers(RADCBHANDLER* h1, RADCBHANDLER* h2)
{
    RADCB_suspend_handler(h1);
    RADCB_suspend_handler(h2);
}

void RADCB_free_handler(RADCBHANDLER* h)
{
    if (h != NULL)
    {
        RADCB_suspend_handler(h);
        OSCancelAlarm(&h->alarm);
        radfree(h);
    }
}

void RADCB_free_2_handlers(RADCBHANDLER* h1, RADCBHANDLER* h2)
{
    RADCB_free_handler(h1);
    RADCB_free_handler(h2);
}

void RADCB_idle_on_callbacks(void)
{
}

u32 RADCB_callback_size(void)
{
    return sizeof(RADCB);
}
