/*******************************************************************************
* djinterp [test]                                             test_timer_event.c
*
* DTest's timer tie-in: two timer_event.h bindings on one test timer.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/util/timer/test_timer_event.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/test/c/util/timer/test_timer_event.h"  // corresponding header
// djinterp
#include "../../../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ref
#include "../../../../../../../inc/djinterp/c/util/timer/timer_event.h"  // dj_timer_event
#include "../../../../../../../inc/djinterp/modules/test/c/util/timer/test_timer.h"  // dj_test_timer


/*
d_test_timer_event_init
  A START and a STOP on the plain timer the test timer wraps; d_timer_event_init
ignores a NULL binding, so either may be left out.
*/
void
d_test_timer_event_init(
    struct dj_timer_event* _start,
    struct dj_timer_event* _stop,
    struct dj_test_timer*  _timer
)
{
    const struct dj_timer_ref target =
        d_timer_ns64_ref(d_test_timer_as_timer(_timer));

    d_timer_event_init(_start,
                       target,
                       D_TIMER_EVENT_START,
                       0);
    d_timer_event_init(_stop,
                       target,
                       D_TIMER_EVENT_STOP,
                       0);

    return;
}
