/*******************************************************************************
* djinterp [utility]                                                     timer.c
*
* The default clocks, the plain timers' table, and the functions that work on
* any timer through a struct dj_timer_ref. The clocks read dtime.h's monotonic
* clock; the plain table casts to the timer of the reference's width and calls
* its typed functions.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/timer/timer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_type
#include "../../../../../inc/djinterp/c/dtime.h"     // d_monotonic_time_ns
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t,
                                                          // UINT32_MAX


//==============================================================================
// 1.  THE DEFAULT CLOCKS
//==============================================================================

/*
d_clock_ns
  d_monotonic_time_ns, held at 0 should the platform's clock ever answer a
negative time.
*/
uint64_t
d_clock_ns(void)
{
    int64_t now = d_monotonic_time_ns();

    return (now > 0) ? (uint64_t)now : 0u;
}

/*
d_clock_us
  d_clock_ns divided by 1000: one clock, read at two scales.
*/
uint64_t
d_clock_us(void)
{
    return d_clock_ns() / 1000u;
}


//==============================================================================
// 2.  THE PLAIN KIND
//==============================================================================

/**
 * @brief The plain kind's start_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width.
 * @param[in]     _now    the reading.
 * @return as d_timer_<t>_start_at.
 */
static
bool
d_internal_timer_plain_start_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_start_at((struct dj_timer_us32*)_timer,
                                (uint32_t)_now)
        : d_timer_ns64_start_at((struct dj_timer_ns64*)_timer,
                                _now);
}

/**
 * @brief The plain kind's stop_at.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width.
 * @param[in]     _now    the reading.
 * @return as d_timer_<t>_stop_at.
 */
static
bool
d_internal_timer_plain_stop_at(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_stop_at((struct dj_timer_us32*)_timer,
                               (uint32_t)_now)
        : d_timer_ns64_stop_at((struct dj_timer_ns64*)_timer,
                               _now);
}

/**
 * @brief The plain kind's elapsed_at.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width.
 * @param[in] _now    the reading.
 * @return as d_timer_<t>_elapsed_at.
 */
static
uint64_t
d_internal_timer_plain_elapsed_at(
    const void*          _timer,
    enum dj_counter_type _type,
    uint64_t             _now
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_elapsed_at((const struct dj_timer_us32*)_timer,
                                  (uint32_t)_now)
        : d_timer_ns64_elapsed_at((const struct dj_timer_ns64*)_timer,
                                  _now);
}

/**
 * @brief The plain kind's running.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width.
 * @return as d_timer_<t>_running.
 */
static
bool
d_internal_timer_plain_running(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_running((const struct dj_timer_us32*)_timer)
        : d_timer_ns64_running((const struct dj_timer_ns64*)_timer);
}

/**
 * @brief The plain kind's add.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width.
 * @param[in]     _amount  the time to add.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_timer_plain_add(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    if (_type == D_COUNTER_U32)
    {
        const bool whole = (_amount <= UINT32_MAX);

        const bool moved =
            d_timer_us32_add((struct dj_timer_us32*)_timer,
                             whole ? (uint32_t)_amount : UINT32_MAX);

        return ( (moved) &&
                 (whole) );
    }

    return d_timer_ns64_add((struct dj_timer_ns64*)_timer,
                            _amount);
}

/**
 * @brief The plain kind's sub.
 *
 * @param[in,out] _timer   the timer; not `NULL`.
 * @param[in]     _type    its width.
 * @param[in]     _amount  the time to remove.
 * @return whether the whole amount applied.
 */
static
bool
d_internal_timer_plain_sub(
    void*                _timer,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    if (_type == D_COUNTER_U32)
    {
        const bool whole = (_amount <= UINT32_MAX);

        const bool moved =
            d_timer_us32_sub((struct dj_timer_us32*)_timer,
                             whole ? (uint32_t)_amount : UINT32_MAX);

        return ( (moved) &&
                 (whole) );
    }

    return d_timer_ns64_sub((struct dj_timer_ns64*)_timer,
                            _amount);
}

/**
 * @brief The plain kind's reset.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width.
 */
static
void
d_internal_timer_plain_reset(
    void*                _timer,
    enum dj_counter_type _type
)
{
    if (_type == D_COUNTER_U32)
    {
        d_timer_us32_reset((struct dj_timer_us32*)_timer);
    }
    else
    {
        d_timer_ns64_reset((struct dj_timer_ns64*)_timer);
    }

    return;
}

/**
 * @brief The plain kind's start: the default clock, read as the typed
 *        function reads it.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width.
 * @return as d_timer_<t>_start.
 */
static
bool
d_internal_timer_plain_start(
    void*                _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_start((struct dj_timer_us32*)_timer)
        : d_timer_ns64_start((struct dj_timer_ns64*)_timer);
}

/**
 * @brief The plain kind's stop: the default clock, read as the typed
 *        function reads it.
 *
 * @param[in,out] _timer  the timer; not `NULL`.
 * @param[in]     _type   its width.
 * @return as d_timer_<t>_stop.
 */
static
bool
d_internal_timer_plain_stop(
    void*                _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_stop((struct dj_timer_us32*)_timer)
        : d_timer_ns64_stop((struct dj_timer_ns64*)_timer);
}

/**
 * @brief The plain kind's elapsed: the default clock, read only when the
 *        timer runs.
 *
 * @param[in] _timer  the timer; not `NULL`.
 * @param[in] _type   its width.
 * @return as d_timer_<t>_elapsed, widened.
 */
static
uint64_t
d_internal_timer_plain_elapsed(
    const void*          _timer,
    enum dj_counter_type _type
)
{
    return (_type == D_COUNTER_U32)
        ? d_timer_us32_elapsed((const struct dj_timer_us32*)_timer)
        : d_timer_ns64_elapsed((const struct dj_timer_ns64*)_timer);
}

const struct dj_timer_ops dj_timer_plain_ops =
{
    d_internal_timer_plain_start_at,
    d_internal_timer_plain_stop_at,
    d_internal_timer_plain_elapsed_at,
    d_internal_timer_plain_running,
    d_internal_timer_plain_add,
    d_internal_timer_plain_sub,
    d_internal_timer_plain_reset,
    d_internal_timer_plain_start,
    d_internal_timer_plain_stop,
    d_internal_timer_plain_elapsed
};


//==============================================================================
// 3.  ANY TIMER
//==============================================================================

/*
d_timer_ref_is_valid
  A table, a timer, and one of the two tick types: what every other ref function
reads before it calls through the table.
*/
bool
d_timer_ref_is_valid(
    struct dj_timer_ref _ref
)
{
    return ( (_ref.ops != NULL)    &&
             (_ref.timer != NULL)  &&
             ( (_ref.type == (unsigned char)D_COUNTER_U32) ||
               (_ref.type == (unsigned char)D_COUNTER_U64) ) );
}

/*
d_timer_ref_clock
  The default clock of the ref's width: microseconds for a us32 timer,
nanoseconds for the rest, as each typed function reads it.
*/
uint64_t
d_timer_ref_clock(
    struct dj_timer_ref _ref
)
{
    return (_ref.type == (unsigned char)D_COUNTER_U32) ? d_clock_us()
                                                       : d_clock_ns();
}

/*
d_timer_ref_start_at
  Through the kind's table, after the ref is checked, so a ref that is not valid
fails without a call.
*/
bool
d_timer_ref_start_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
)
{
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->start_at(_ref.timer,
                                 (enum dj_counter_type)_ref.type,
                                 _now)) );
}

/*
d_timer_ref_start
  The kind reads the clock, after whatever keeps the reading current: an atomic
timer reads it inside its compare-and-swap loop, a mutex timer under its lock.
*/
bool
d_timer_ref_start(
    struct dj_timer_ref _ref
)
{
    // the kind reads the clock, after what keeps the reading current
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->start(_ref.timer,
                              (enum dj_counter_type)_ref.type)) );
}

/*
d_timer_ref_stop_at
  As d_timer_ref_start_at, through the table's stop_at.
*/
bool
d_timer_ref_stop_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
)
{
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->stop_at(_ref.timer,
                                (enum dj_counter_type)_ref.type,
                                _now)) );
}

/*
d_timer_ref_stop
  As d_timer_ref_start, through the table's stop.
*/
bool
d_timer_ref_stop(
    struct dj_timer_ref _ref
)
{
    // the kind reads the clock, after what keeps the reading current
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->stop(_ref.timer,
                             (enum dj_counter_type)_ref.type)) );
}

/*
d_timer_ref_elapsed_at
  Through the kind's table; a ref that is not valid reads as no time.
*/
uint64_t
d_timer_ref_elapsed_at(
    struct dj_timer_ref _ref,
    uint64_t            _now
)
{
    return d_timer_ref_is_valid(_ref)
        ? _ref.ops->elapsed_at(_ref.timer,
                               (enum dj_counter_type)_ref.type,
                               _now)
        : 0u;
}

/*
d_timer_ref_elapsed
  The kind reads the clock, and only for a running timer; a ref that is not
valid reads as no time.
*/
uint64_t
d_timer_ref_elapsed(
    struct dj_timer_ref _ref
)
{
    // the kind reads the clock, and only for a running timer
    return d_timer_ref_is_valid(_ref)
        ? _ref.ops->elapsed(_ref.timer,
                            (enum dj_counter_type)_ref.type)
        : 0u;
}

/*
d_timer_ref_running
  Through the kind's table; a ref that is not valid is not running.
*/
bool
d_timer_ref_running(
    struct dj_timer_ref _ref
)
{
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->running(_ref.timer,
                                (enum dj_counter_type)_ref.type)) );
}

/*
d_timer_ref_add
  Through the kind's table, after the ref is checked; the table cuts an amount
past a us32 timer's maximum and reports the cut.
*/
bool
d_timer_ref_add(
    struct dj_timer_ref _ref,
    uint64_t            _amount
)
{
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->add(_ref.timer,
                            (enum dj_counter_type)_ref.type,
                            _amount)) );
}

/*
d_timer_ref_sub
  As d_timer_ref_add, through the table's sub.
*/
bool
d_timer_ref_sub(
    struct dj_timer_ref _ref,
    uint64_t            _amount
)
{
    return ( (d_timer_ref_is_valid(_ref)) &&
             (_ref.ops->sub(_ref.timer,
                            (enum dj_counter_type)_ref.type,
                            _amount)) );
}

/*
d_timer_ref_reset
  Through the kind's table; a ref that is not valid does nothing.
*/
void
d_timer_ref_reset(
    struct dj_timer_ref _ref
)
{
    if (d_timer_ref_is_valid(_ref))
    {
        _ref.ops->reset(_ref.timer,
                        (enum dj_counter_type)_ref.type);
    }

    return;
}

/*
d_timer_ref_tick_ns
  From the ref's tick type alone: a us32 tick is 1000 ns, an ns64 tick 1 ns.
*/
uint64_t
d_timer_ref_tick_ns(
    struct dj_timer_ref _ref
)
{
    if (!d_timer_ref_is_valid(_ref))
    {
        return 0u;
    }

    return (_ref.type == (unsigned char)D_COUNTER_U32) ? 1000u : 1u;
}
