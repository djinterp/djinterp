/*******************************************************************************
* djinterp [test]                                                   test_timer.c
*
* DTest's timer: timer.h's nanosecond timer functions, forwarded to the timer
* it wraps, with DTest's signed amounts and its report in milliseconds.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/util/timer/test_timer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/test/c/util/timer/test_timer.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ns64
// re_std
#include "../../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t,
  // INT64_MAX

/**
 * @brief Nanoseconds as DTest reports them: an int64_t, held at INT64_MAX.
 *
 * @param[in] _nanoseconds  the time.
 * @return it, at most INT64_MAX.
 */
static
int64_t
d_internal_test_timer_signed(
    uint64_t _nanoseconds
)
{
    return (_nanoseconds > (uint64_t)INT64_MAX) ? INT64_MAX
                                                : (int64_t)_nanoseconds;
}

/*
d_test_timer_init
  Stopped at zero: timer.h's reset.
*/
void
d_test_timer_init(
    struct dj_test_timer* _timer
)
{
    d_timer_ns64_reset(d_test_timer_as_timer(_timer));

    return;
}

/*
d_test_timer_start_at
  timer.h's, on the wrapped timer.
*/
bool
d_test_timer_start_at(
    struct dj_test_timer* _timer,
    uint64_t              _now
)
{
    return d_timer_ns64_start_at(d_test_timer_as_timer(_timer),
                                 _now);
}

/*
d_test_timer_start
  timer.h's, on the wrapped timer.
*/
bool
d_test_timer_start(
    struct dj_test_timer* _timer
)
{
    return d_timer_ns64_start(d_test_timer_as_timer(_timer));
}

/*
d_test_timer_stop_at
  timer.h's, on the wrapped timer.
*/
bool
d_test_timer_stop_at(
    struct dj_test_timer* _timer,
    uint64_t              _now
)
{
    return d_timer_ns64_stop_at(d_test_timer_as_timer(_timer),
                                _now);
}

/*
d_test_timer_stop
  timer.h's, on the wrapped timer.
*/
bool
d_test_timer_stop(
    struct dj_test_timer* _timer
)
{
    return d_timer_ns64_stop(d_test_timer_as_timer(_timer));
}

/*
d_test_timer_increment
  timer.h's add or sub, by the amount's sign; INT64_MIN's magnitude, 2^63, is
reached without negating it.
*/
bool
d_test_timer_increment(
    struct dj_test_timer* _timer,
    int64_t               _amount
)
{
    struct dj_timer_ns64* timer = d_test_timer_as_timer(_timer);

    return (_amount >= 0)
        ? d_timer_ns64_add(timer,
                           (uint64_t)_amount)
        : d_timer_ns64_sub(timer,
                           (uint64_t)(-(_amount + 1)) + 1u);
}

/*
d_test_timer_decrement
  The other way.
*/
bool
d_test_timer_decrement(
    struct dj_test_timer* _timer,
    int64_t               _amount
)
{
    struct dj_timer_ns64* timer = d_test_timer_as_timer(_timer);

    return (_amount >= 0)
        ? d_timer_ns64_sub(timer,
                           (uint64_t)_amount)
        : d_timer_ns64_add(timer,
                           (uint64_t)(-(_amount + 1)) + 1u);
}

/*
d_test_timer_compare
  timer.h's, on the wrapped timers.
*/
int
d_test_timer_compare(
    const struct dj_test_timer* _a,
    const struct dj_test_timer* _b
)
{
    return d_timer_ns64_compare( (_a) ? &_a->timer : NULL,
                                 (_b) ? &_b->timer : NULL );
}

/*
d_test_timer_merge
  timer.h's, on the wrapped timers.
*/
bool
d_test_timer_merge(
    struct dj_test_timer*       _destination,
    const struct dj_test_timer* _source
)
{
    return d_timer_ns64_merge(d_test_timer_as_timer(_destination),
                              (_source) ? &_source->timer : NULL);
}

/*
d_test_timer_reset
  timer.h's, on the wrapped timer.
*/
void
d_test_timer_reset(
    struct dj_test_timer* _timer
)
{
    d_timer_ns64_reset(d_test_timer_as_timer(_timer));

    return;
}

/*
d_test_timer_elapsed_at
  timer.h's, held to int64_t.
*/
int64_t
d_test_timer_elapsed_at(
    const struct dj_test_timer* _timer,
    uint64_t                    _now
)
{
    return (_timer)
        ? d_internal_test_timer_signed(
              d_timer_ns64_elapsed_at(&_timer->timer,
                                      _now))
        : 0;
}

/*
d_test_timer_elapsed
  timer.h's, held to int64_t.
*/
int64_t
d_test_timer_elapsed(
    const struct dj_test_timer* _timer
)
{
    return (_timer)
        ? d_internal_test_timer_signed(d_timer_ns64_elapsed(&_timer->timer))
        : 0;
}

/*
d_test_timer_elapsed_ms
  The nanoseconds as milliseconds, for a report's "took 1.234 ms".
*/
double
d_test_timer_elapsed_ms(
    const struct dj_test_timer* _timer
)
{
    return (double)d_test_timer_elapsed(_timer) / 1000000.0;
}

/*
d_test_timer_running
  timer.h's, on the wrapped timer.
*/
bool
d_test_timer_running(
    const struct dj_test_timer* _timer
)
{
    return ( (_timer) &&
             (d_timer_ns64_running(&_timer->timer)) );
}

/*
d_test_timer_as_timer
  The timer as timer.h sees it.
*/
struct dj_timer_ns64*
d_test_timer_as_timer(
    struct dj_test_timer* _timer
)
{
    return (_timer) ? &_timer->timer : NULL;
}
