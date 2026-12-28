/*******************************************************************************
* djinterp [test.sync]                                          test_invariant.c
*
* The monitor and guards of test_invariant.h.
*   The monitor's thread checks, then waits on the stopper gate until the
* next poll is due; stopping opens the gate, so the thread wakes at once and
* ends, and the stop joins it. A failure's note is written outside the
* mutex, into a buffer of the thread's, and copied in under it.
*   The monotonic guard raises its highest seen by compare-and-swap, so of
* two values reported at once the higher stands; a value below what it read
* is a fall.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_invariant.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_invariant.h"  // corresponding header

// std
#include <stdlib.h>  // NULL, malloc, free
#include <string.h>  // memcpy
#include <time.h>    // struct timespec, TIME_UTC
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"                       // framework root
#include "../../../../../../inc/djinterp/c/dtime.h"                          // d_timespec_add
#include "../../../../../../inc/djinterp/c/sync/datomic.h"                   // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"                    // dj_gate
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"                    // d_mutex_lock
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"        // d_test_clock_real_ns
#include "../../../../../../inc/djinterp/env/c/env_long_long.h"              // D_ENV_HAS_LONG_LONG
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"  // dj_test_thread
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


/**
 * @brief The monitor's thread: a check, then a wait on the stopper until
 *        the next poll is due, until the stopper opens.
 *
 * @param[in]     _id       unused.
 * @param[in,out] _monitor  the struct dj_test_invariant_monitor.
 * @return `true`: a failed check is recorded, not a failure of the thread.
 */
static bool
d_internal_invariant_poll(
    size_t _id,
    void*  _monitor
)
{
    struct dj_test_invariant_monitor* m =
        (struct dj_test_invariant_monitor*)_monitor;

    (void)_id;

    for (;;)
    {
        struct timespec now  = { 0, 0 };
        struct timespec span = { 0, 0 };
        struct timespec due  = { 0, 0 };
        int64_t         wall = 0;

        (void)d_test_invariant_monitor_check_now(m);

        // the platform's calendar, past any test's clock
        wall        = d_test_clock_real_wall_ns();
        now.tv_sec  = (time_t)(wall / 1000000000);
        now.tv_nsec = (long)(wall % 1000000000);
        span.tv_sec  = (time_t)(m->poll_interval_ns / 1000000000u);
        span.tv_nsec = (long)(m->poll_interval_ns % 1000000000u);
        d_timespec_add(&now,
                       &span,
                       &due);

        // stopped
        if (d_gate_timedwait(&m->stopper,
                             &due))
        {
            return true;
        }
    }
}


//==============================================================================
// 1.  THE MONITOR
//==============================================================================

/*
d_test_invariant_monitor_init
  The defaults, an empty report, a closed stopper and a mutex.
*/
bool
d_test_invariant_monitor_init(
    struct dj_test_invariant_monitor* _monitor,
    dj_test_predicate_fn              _predicate,
    void*                             _context
)
{
    // nothing to make
    if ( (_monitor == NULL) ||
         (_predicate == NULL) )
    {
        return false;
    }

    _monitor->predicate               = _predicate;
    _monitor->detail                  = NULL;
    _monitor->context                 = _context;
    _monitor->poll_interval_ns        = 1000000u;
    _monitor->max_recorded            = 64u;
    _monitor->thread.shared           = NULL;
    _monitor->thread.joinable         = false;
    _monitor->report.checks_performed = 0u;
    _monitor->report.violation_count  = 0u;
    _monitor->report.violations       = NULL;
    _monitor->report.recorded         = 0u;
    d_atomic_init_int(&_monitor->running,
                      0);

    // the mutex could not be made
    if (d_mutex_init(&_monitor->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    // the stopper could not be made
    if (!d_gate_init(&_monitor->stopper))
    {
        d_mutex_destroy(&_monitor->mutex);

        return false;
    }

    return true;
}

/*
d_test_invariant_monitor_destroy
  Stopped, then the records, the thread, the stopper and the mutex given
back.
*/
void
d_test_invariant_monitor_destroy(
    struct dj_test_invariant_monitor* _monitor
)
{
    // nothing to give back
    if (_monitor == NULL)
    {
        return;
    }

    d_test_invariant_monitor_stop(_monitor);
    d_test_thread_destroy(&_monitor->thread);
    free(_monitor->report.violations);
    _monitor->report.violations = NULL;
    _monitor->report.recorded   = 0u;
    d_gate_destroy(&_monitor->stopper);
    d_mutex_destroy(&_monitor->mutex);

    return;
}

/*
d_test_invariant_monitor_start
  The stopper closed, a fresh thread made over the poll, and started.
*/
bool
d_test_invariant_monitor_start(
    struct dj_test_invariant_monitor* _monitor
)
{
    // no monitor, or it runs already
    if ( (_monitor == NULL) ||
         (d_atomic_load_int(&_monitor->running) != 0) )
    {
        return false;
    }

    d_test_thread_destroy(&_monitor->thread);
    d_gate_close(&_monitor->stopper);

    // the thread could not be had
    if ( (!d_test_thread_init(&_monitor->thread,
                              0u,
                              "invariant monitor",
                              d_internal_invariant_poll,
                              _monitor)) ||
         (!d_test_thread_start(&_monitor->thread)) )
    {
        d_test_thread_destroy(&_monitor->thread);

        return false;
    }

    d_atomic_store_int(&_monitor->running,
                       1);

    return true;
}

/*
d_test_invariant_monitor_stop
  The stopper opened, the thread joined.
*/
void
d_test_invariant_monitor_stop(
    struct dj_test_invariant_monitor* _monitor
)
{
    // nothing running
    if ( (_monitor == NULL) ||
         (d_atomic_load_int(&_monitor->running) == 0) )
    {
        return;
    }

    d_gate_open(&_monitor->stopper);
    (void)d_test_thread_join(&_monitor->thread);
    d_atomic_store_int(&_monitor->running,
                       0);

    return;
}

/*
d_test_invariant_monitor_running
  The running flag.
*/
bool
d_test_invariant_monitor_running(
    const struct dj_test_invariant_monitor* _monitor
)
{
    return ( (_monitor != NULL) &&
             (d_atomic_load_int(&_monitor->running) != 0) );
}

/*
d_test_invariant_monitor_check_now
  The predicate asked; then, under the mutex, the check counted, and a
failure kept while there is room, with its time and its detail.
*/
bool
d_test_invariant_monitor_check_now(
    struct dj_test_invariant_monitor* _monitor
)
{
    bool     held = true;
    uint64_t when = 0u;

    // no monitor
    if (_monitor == NULL)
    {
        return false;
    }

    held = _monitor->predicate(_monitor->context);
    when = (uint64_t)d_test_clock_real_ns();

    d_mutex_lock(&_monitor->mutex);
    ++_monitor->report.checks_performed;

    if (!held)
    {
        ++_monitor->report.violation_count;

        // the first failure: room for those kept
        if ( (_monitor->report.violations == NULL)  &&
             (_monitor->max_recorded != 0u)         &&
             (_monitor->max_recorded <=
                  (SIZE_MAX / sizeof(*_monitor->report.violations))) )
        {
            _monitor->report.violations =
                (struct dj_test_invariant_violation*)malloc(
                    _monitor->max_recorded *
                    sizeof(*_monitor->report.violations));
        }

        // room to keep it
        if ( (_monitor->report.violations != NULL) &&
             (_monitor->report.recorded < _monitor->max_recorded) )
        {
            struct dj_test_invariant_violation* v =
                &_monitor->report.violations[_monitor->report.recorded];

            v->observed_ns = when;
            v->detail[0]   = '\0';

            // why, when there is something to say it
            if (_monitor->detail != NULL)
            {
                (void)_monitor->detail(_monitor->context,
                                       v->detail,
                                       sizeof(v->detail));
                v->detail[sizeof(v->detail) - 1u] = '\0';
            }

            ++_monitor->report.recorded;
        }
    }

    d_mutex_unlock(&_monitor->mutex);

    return held;
}

/*
d_test_invariant_monitor_report
  The monitor's own report.
*/
const struct dj_test_invariant_report*
d_test_invariant_monitor_report(
    const struct dj_test_invariant_monitor* _monitor
)
{
    return (_monitor != NULL) ? &_monitor->report
                              : NULL;
}

/*
d_test_invariant_monitor_success
  No failed check, under the mutex.
*/
bool
d_test_invariant_monitor_success(
    struct dj_test_invariant_monitor* _monitor
)
{
    bool none = false;

    // no monitor
    if (_monitor == NULL)
    {
        return false;
    }

    d_mutex_lock(&_monitor->mutex);
    none = (_monitor->report.violation_count == 0u);
    d_mutex_unlock(&_monitor->mutex);

    return none;
}

/*
d_test_invariant_monitor_violation_count
  The count, under the mutex.
*/
size_t
d_test_invariant_monitor_violation_count(
    struct dj_test_invariant_monitor* _monitor
)
{
    size_t count = 0u;

    // no monitor
    if (_monitor == NULL)
    {
        return 0u;
    }

    d_mutex_lock(&_monitor->mutex);
    count = _monitor->report.violation_count;
    d_mutex_unlock(&_monitor->mutex);

    return count;
}

/*
d_test_invariant_monitor_snapshot
  The counts, and a copy of the failures kept, under the mutex.
*/
bool
d_test_invariant_monitor_snapshot(
    struct dj_test_invariant_monitor* _monitor,
    struct dj_test_invariant_report*  _out
)
{
    bool   copied = true;
    size_t kept   = 0u;

    // nothing to copy, or nowhere to
    if ( (_monitor == NULL) ||
         (_out == NULL) )
    {
        return false;
    }

    _out->violations = NULL;
    _out->recorded   = 0u;

    d_mutex_lock(&_monitor->mutex);
    _out->checks_performed = _monitor->report.checks_performed;
    _out->violation_count  = _monitor->report.violation_count;
    kept                   = _monitor->report.recorded;

    // failures kept: copied
    if (kept != 0u)
    {
        _out->violations = (struct dj_test_invariant_violation*)malloc(
            kept * sizeof(*_out->violations));

        if (_out->violations != NULL)
        {
            memcpy(_out->violations,
                   _monitor->report.violations,
                   kept * sizeof(*_out->violations));
            _out->recorded = kept;
        }
        else
        {
            copied = false;
        }
    }

    d_mutex_unlock(&_monitor->mutex);

    return copied;
}

/*
d_test_invariant_monitor_reset
  A stopped monitor's report emptied, its room given back.
*/
bool
d_test_invariant_monitor_reset(
    struct dj_test_invariant_monitor* _monitor
)
{
    // no monitor, or it runs
    if ( (_monitor == NULL) ||
         (d_atomic_load_int(&_monitor->running) != 0) )
    {
        return false;
    }

    d_mutex_lock(&_monitor->mutex);
    free(_monitor->report.violations);
    _monitor->report.violations       = NULL;
    _monitor->report.recorded         = 0u;
    _monitor->report.checks_performed = 0u;
    _monitor->report.violation_count  = 0u;
    d_mutex_unlock(&_monitor->mutex);

    return true;
}

/*
d_test_invariant_report_free
  A copy's failures given back.
*/
void
d_test_invariant_report_free(
    struct dj_test_invariant_report* _report
)
{
    // nothing to give back
    if (_report == NULL)
    {
        return;
    }

    free(_report->violations);
    _report->violations       = NULL;
    _report->recorded         = 0u;
    _report->checks_performed = 0u;
    _report->violation_count  = 0u;

    return;
}
/*
d_test_invariant_scope_begin
  Made, paced, started; destroyed when it would not start.
*/
bool
d_test_invariant_scope_begin(
    struct dj_test_invariant_monitor* _monitor,
    dj_test_predicate_fn              _predicate,
    void*                             _context,
    uint64_t                          _poll_interval_ns
)
{
    // it could not be made
    if (!d_test_invariant_monitor_init(_monitor,
                                       _predicate,
                                       _context))
    {
        return false;
    }

    if (_poll_interval_ns != 0u)
    {
        _monitor->poll_interval_ns = _poll_interval_ns;
    }

    // it would not start
    if (!d_test_invariant_monitor_start(_monitor))
    {
        d_test_invariant_monitor_destroy(_monitor);

        return false;
    }

    return true;
}

/*
d_test_invariant_scope_end
  Stopped; whether it held throughout.
*/
bool
d_test_invariant_scope_end(
    struct dj_test_invariant_monitor* _monitor
)
{
    d_test_invariant_monitor_stop(_monitor);

    return d_test_invariant_monitor_success(_monitor);
}


//==============================================================================
// 2.  THE GUARDS
//==============================================================================
#if D_ENV_HAS_LONG_LONG

/*
d_test_monotonic_guard_init
  The highest seen the initial value, no counts.
*/
void
d_test_monotonic_guard_init(
    struct dj_test_monotonic_guard* _guard,
    uint64_t                        _initial
)
{
    // nothing to make
    if (_guard == NULL)
    {
        return;
    }

    d_atomic_init_uint64(&_guard->max_seen,
                         _initial);
    d_atomic_init_size(&_guard->violations,
                       0u);
    d_atomic_init_size(&_guard->observations,
                       0u);

    return;
}

/*
d_test_monotonic_guard_observe
  Counted; a fall below what is read is a violation; otherwise raised by
compare-and-swap until it stands or a higher value does.
*/
bool
d_test_monotonic_guard_observe(
    struct dj_test_monotonic_guard* _guard,
    uint64_t                        _value
)
{
    uint64_t current = 0u;

    // no guard
    if (_guard == NULL)
    {
        return false;
    }

    current = d_atomic_load_uint64(&_guard->max_seen);
    (void)d_atomic_fetch_add_size(&_guard->observations,
                                  1u);

    for (;;)
    {
        // it fell
        if (_value < current)
        {
            (void)d_atomic_fetch_add_size(&_guard->violations,
                                          1u);

            return false;
        }

        // it stands, or the same value already does
        if ( (_value == current) ||
             (d_atomic_compare_exchange_weak_uint64(&_guard->max_seen,
                                                    &current,
                                                    _value)) )
        {
            return true;
        }
    }
}

/*
d_test_monotonic_guard_max_seen
  The highest seen.
*/
uint64_t
d_test_monotonic_guard_max_seen(
    struct dj_test_monotonic_guard* _guard
)
{
    return (_guard != NULL) ? d_atomic_load_uint64(&_guard->max_seen)
                            : 0u;
}

/*
d_test_monotonic_guard_violations
  The falls.
*/
size_t
d_test_monotonic_guard_violations(
    struct dj_test_monotonic_guard* _guard
)
{
    return (_guard != NULL) ? d_atomic_load_size(&_guard->violations)
                            : 0u;
}

/*
d_test_monotonic_guard_observations
  The values seen.
*/
size_t
d_test_monotonic_guard_observations(
    struct dj_test_monotonic_guard* _guard
)
{
    return (_guard != NULL) ? d_atomic_load_size(&_guard->observations)
                            : 0u;
}

/*
d_test_monotonic_guard_success
  No falls.
*/
bool
d_test_monotonic_guard_success(
    struct dj_test_monotonic_guard* _guard
)
{
    return ( (_guard != NULL) &&
             (d_atomic_load_size(&_guard->violations) == 0u) );
}

/*
d_test_bounded_guard_init
  The value and the bounds, no counts.
*/
void
d_test_bounded_guard_init(
    struct dj_test_bounded_guard* _guard,
    int64_t                       _initial,
    int64_t                       _low,
    int64_t                       _high
)
{
    // nothing to make
    if (_guard == NULL)
    {
        return;
    }

    d_atomic_init_llong(&_guard->value,
                        (long long)_initial);
    _guard->low  = _low;
    _guard->high = _high;
    d_atomic_init_size(&_guard->violations,
                       0u);
    d_atomic_init_size(&_guard->observations,
                       0u);

    return;
}

/*
d_test_bounded_guard_observe
  Stored as the value now, counted, and a violation when out of bounds.
*/
bool
d_test_bounded_guard_observe(
    struct dj_test_bounded_guard* _guard,
    int64_t                       _value
)
{
    bool within = false;

    // no guard
    if (_guard == NULL)
    {
        return false;
    }

    within = ( (_value >= _guard->low) &&
               (_value <= _guard->high) );
    d_atomic_store_llong(&_guard->value,
                         (long long)_value);
    (void)d_atomic_fetch_add_size(&_guard->observations,
                                  1u);

    // it left its bounds
    if (!within)
    {
        (void)d_atomic_fetch_add_size(&_guard->violations,
                                      1u);
    }

    return within;
}

/*
d_test_bounded_guard_current
  The value now.
*/
int64_t
d_test_bounded_guard_current(
    struct dj_test_bounded_guard* _guard
)
{
    return (_guard != NULL) ? (int64_t)d_atomic_load_llong(&_guard->value)
                            : 0;
}

/*
d_test_bounded_guard_violations
  The values out of bounds.
*/
size_t
d_test_bounded_guard_violations(
    struct dj_test_bounded_guard* _guard
)
{
    return (_guard != NULL) ? d_atomic_load_size(&_guard->violations)
                            : 0u;
}

/*
d_test_bounded_guard_observations
  The values seen.
*/
size_t
d_test_bounded_guard_observations(
    struct dj_test_bounded_guard* _guard
)
{
    return (_guard != NULL) ? d_atomic_load_size(&_guard->observations)
                            : 0u;
}

/*
d_test_bounded_guard_success
  No value out of bounds.
*/
bool
d_test_bounded_guard_success(
    struct dj_test_bounded_guard* _guard
)
{
    return ( (_guard != NULL) &&
             (d_atomic_load_size(&_guard->violations) == 0u) );
}


#endif  // D_ENV_HAS_LONG_LONG
