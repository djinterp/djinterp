/*******************************************************************************
* djinterp [utility]                                               timer_event.c
*
* The timer tie-in's handler: one switch over the operation, applied through
* the target's table, whatever kind of timer it is.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/timer/timer_event.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/timer/timer_event.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"            // framework root
#include "../../../../../inc/djinterp/c/util/timer/timer.h"    // dj_timer_ref
#include "../../../../../inc/djinterp/c/event/event_common.h"  // D_VERDICT_PASS
#include "../../../../../inc/djinterp/c/event/event_handler_common.h"  // dj_event_step
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


/*
d_timer_event_init
  Every field is written, so a binding needs no zeroing first.
*/
void
d_timer_event_init(
    struct dj_timer_event* _binding,
    struct dj_timer_ref    _target,
    enum dj_timer_event_op _op,
    int64_t                _amount
)
{
    // parameter validation
    if (!_binding)
    {
        return;
    }

    _binding->target = _target;
    _binding->op     = _op;
    _binding->amount = _amount;

    return;
}

/**
 * @brief Moves a timer by a signed amount of its unit.
 *
 * @param[in] _target  the timer.
 * @param[in] _amount  the amount: added when positive, its magnitude removed
 *                     when negative.
 * @return whether the whole amount applied.
 *
 * The magnitude of a negative amount is -(_amount + 1) + 1, so INT64_MIN needs
 * no negation.
 */
static
bool
d_internal_timer_event_move(
    struct dj_timer_ref _target,
    int64_t             _amount
)
{
    return (_amount >= 0)
        ? d_timer_ref_add(_target,
                          (uint64_t)_amount)
        : d_timer_ref_sub(_target,
                          (uint64_t)(-(_amount + 1)) + 1u);
}

/*
d_timer_event_apply
  ADD takes its amount from the occurrence, and START and STOP their reading
when it carries one; everything else comes from the binding.
A start on a running timer, or a stop on a stopped one, is a no-op here, as
it is in timer.h: an event that arrives twice does not corrupt the time.
*/
int32_t
d_timer_event_apply(
    void* _payload,
    void* _binding
)
{
    const struct dj_timer_event* binding =
        (const struct dj_timer_event*)_binding;

    // nothing bound, nothing to do
    if (!binding)
    {
        return D_VERDICT_PASS;
    }

    // one of timer.h's d_timer_ref_* functions per operation
    switch (binding->op)
    {
        case D_TIMER_EVENT_START:
        {
            // the reading the occurrence carries, or the clock's
            (void)( (_payload)
                    ? d_timer_ref_start_at(binding->target,
                                           *(const uint64_t*)_payload)
                    : d_timer_ref_start(binding->target) );

            break;
        }

        case D_TIMER_EVENT_STOP:
        {
            (void)( (_payload)
                    ? d_timer_ref_stop_at(binding->target,
                                          *(const uint64_t*)_payload)
                    : d_timer_ref_stop(binding->target) );

            break;
        }

        case D_TIMER_EVENT_INCREMENT:
        {
            (void)d_internal_timer_event_move(binding->target,
                                              binding->amount);

            break;
        }

        case D_TIMER_EVENT_DECREMENT:
        {
            // the other way: the magnitude added, or removed
            (void)( (binding->amount >= 0)
                    ? d_timer_ref_sub(binding->target,
                                      (uint64_t)binding->amount)
                    : d_timer_ref_add(
                          binding->target,
                          (uint64_t)(-(binding->amount + 1)) + 1u) );

            break;
        }

        case D_TIMER_EVENT_ADD:
        {
            // the time the occurrence carries, in the timer's unit; none
            // adds nothing
            const int64_t amount = (_payload)
                                       ? *(const int64_t*)_payload
                                       : 0;

            (void)d_internal_timer_event_move(binding->target,
                                              amount);

            break;
        }

        case D_TIMER_EVENT_RESET:
        {
            d_timer_ref_reset(binding->target);

            break;
        }

        default:
        {
            // an operation this build does not know does nothing
            break;
        }
    }

    return D_VERDICT_PASS;
}

/*
d_timer_event_step
  The binding as the event core's (function, state) pair; binding it is the
caller's business.
*/
struct dj_event_step
d_timer_event_step(
    struct dj_timer_event* _binding
)
{
    return d_event_step_make(d_timer_event_apply,
                             _binding);
}
