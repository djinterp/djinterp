/*******************************************************************************
* djinterp [test.sync]                                               test_race.c
*
* The probes, observers, log and check of test_race.h.
*   A probe's run is a fixed stress run (test_stress.h). The observers count
* into a block their run owns, counted twice as a stress run's is, so an
* observer that outlives the join counts into memory still there. The log
* copies each string before it takes its mutex, and holds the mutex only to
* grow its array and append or stamp an event.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_race.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_race.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // strlen, memcpy
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"                           // framework root
#include "../../../../../../inc/djinterp/c/sync/datomic.h"                       // dj_atomic_size_t
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"                        // d_mutex_lock
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"            // d_test_clock_real_ns
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent.h"  // the run
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_stress.h"      // the probe's runs
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"      // dj_test_predicate_fn
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent_options.h"  // dj_test_concurrent_options
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_race_options.h"  // dj_test_race_probe_options
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_stress_options.h"  // dj_test_stress_options
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


// dj_test_observer_block
//   struct: the observers' block, counted between their run and the call.
struct dj_test_observer_block
{
    dj_atomic_int        refs;          // the run, and the call
    dj_test_predicate_fn look;          // the look
    void*                context;       // its context
    size_t               observations;  // the looks each
    dj_atomic_size_t     allowed;       // allowed states seen
    dj_atomic_size_t     forbidden;     // others seen
};

/**
 * @brief Lets go of one reference to an observers' block, freeing it with
 *        the last; their run calls it as its release.
 *
 * @param[in,out] _block  the struct dj_test_observer_block.
 */
static void
d_internal_observer_release(
    void* _block
)
{
    struct dj_test_observer_block* b = (struct dj_test_observer_block*)_block;

    // someone else still holds it
    if (d_atomic_fetch_sub_int(&b->refs,
                               1) != 1)
    {
        return;
    }

    free(b);

    return;
}

/**
 * @brief An observer: its looks, each counted allowed or not.
 *
 * @param[in]     _id     the observer's id.
 * @param[in,out] _block  the struct dj_test_observer_block.
 * @return `true`: a forbidden state is counted, not a failure.
 */
static bool
d_internal_observer_worker(
    size_t _id,
    void*  _block
)
{
    struct dj_test_observer_block* b = (struct dj_test_observer_block*)_block;
    size_t                         i = 0;

    (void)_id;

    for (i = 0; i < b->observations; ++i)
    {
        if (b->look(b->context))
        {
            (void)d_atomic_fetch_add_size(&b->allowed,
                                          1u);
        }
        else
        {
            (void)d_atomic_fetch_add_size(&b->forbidden,
                                          1u);
        }
    }

    return true;
}

/**
 * @brief Copies bytes onto the heap, with a 0 after them.
 *
 * @param[in]  _text    the bytes; `NULL` copies to `NULL`.
 * @param[in]  _length  how many.
 * @param[out] _ok      set `false` when memory could not be had.
 * @return the copy, or `NULL`.
 */
static char*
d_internal_race_copy(
    const char* _text,
    size_t      _length,
    bool*       _ok
)
{
    char* copy = NULL;

    // nothing to copy
    if (_text == NULL)
    {
        return NULL;
    }

    // too long to end with a 0
    if (_length == SIZE_MAX)
    {
        *_ok = false;

        return NULL;
    }

    copy = (char*)malloc(_length + 1u);

    // the memory was not there
    if (copy == NULL)
    {
        *_ok = false;

        return NULL;
    }

    if (_length != 0u)
    {
        memcpy(copy,
               _text,
               _length);
    }

    copy[_length] = '\0';

    return copy;
}

/**
 * @brief Gives a C string's length, 0 for `NULL`.
 *
 * @param[in] _text  the string, or `NULL`.
 * @return its length.
 */
static size_t
d_internal_race_length(
    const char* _text
)
{
    return (_text != NULL) ? strlen(_text)
                           : 0u;
}

/**
 * @brief Appends an event, growing the array; the log's mutex is held.
 *
 * @param[in,out] _log    the log.
 * @param[in]     _event  the event, its strings already the log's.
 * @return the event's index; D_TEST_LIN_NO_EVENT when memory could not be
 *         had.
 */
static size_t
d_internal_lin_append_locked(
    struct dj_test_lin_log*         _log,
    const struct dj_test_lin_event* _event
)
{
    // full: grow to twice, or to sixteen
    if (_log->count == _log->capacity)
    {
        size_t                    cap  = (_log->capacity == 0u)
                                             ? 16u
                                             : (_log->capacity * 2u);
        struct dj_test_lin_event* more = NULL;

        // too many to count
        if ( (cap < _log->capacity) ||
             (cap > (SIZE_MAX / sizeof(*more))) )
        {
            return D_TEST_LIN_NO_EVENT;
        }

        more = (struct dj_test_lin_event*)realloc(_log->events,
                                                  cap * sizeof(*more));

        // the memory was not there
        if (more == NULL)
        {
            return D_TEST_LIN_NO_EVENT;
        }

        _log->events   = more;
        _log->capacity = cap;
    }

    _log->events[_log->count] = *_event;

    return _log->count++;
}

/**
 * @brief Gives back an event's strings.
 *
 * @param[in,out] _event  the event.
 */
static void
d_internal_lin_event_free(
    struct dj_test_lin_event* _event
)
{
    free(_event->op_name);
    free(_event->args);
    free(_event->result);
    _event->op_name        = NULL;
    _event->args           = NULL;
    _event->result         = NULL;
    _event->op_name_length = 0u;
    _event->args_length    = 0u;
    _event->result_length  = 0u;

    return;
}

/**
 * @brief Says whether an event began before its thread's last event, the
 *        nearest before it in the log, ended.
 *
 * @param[in] _events  the events.
 * @param[in] _i       the event.
 * @return `true` when it did; `false` when its thread had none before it.
 */
static bool
d_internal_lin_breaks_order(
    const struct dj_test_lin_event* _events,
    size_t                          _i
)
{
    size_t j = 0;

    for (j = _i; j > 0u; --j)
    {
        // the thread's last before it
        if (_events[j - 1u].thread_id == _events[_i].thread_id)
        {
            return (_events[_i].invoked_ns < _events[j - 1u].completed_ns);
        }
    }

    return false;
}


//==============================================================================
// 1.  THE RACE PROBE
//==============================================================================

/*
d_test_race_probe_run
  Each run a fixed stress run; a run that was not a success, or after which
the invariant fails, is evidence.
*/
bool
d_test_race_probe_run(
    const struct dj_test_race_probe_options* _options,
    struct dj_test_race_probe_report*        _report
)
{
    struct dj_test_stress_options s = D_TEST_STRESS_OPTIONS_INIT;
    size_t                        r = 0;

    // nowhere to report
    if (_report == NULL)
    {
        return false;
    }

    _report->runs_performed          = 0u;
    _report->runs_with_race_evidence = 0u;
    _report->total_thread_iterations = 0u;
    _report->any_evidence            = false;

    // nothing to run
    if ( (_options == NULL)              ||
         (_options->operation == NULL)   ||
         (_options->invariant == NULL)   ||
         (_options->thread_count == 0u)  ||
         (_options->iterations == 0u)    ||
         (_options->runs == 0u) )
    {
        return false;
    }

    s.thread_count    = _options->thread_count;
    s.iterations      = _options->iterations;
    s.operation       = _options->operation;
    s.context         = _options->context;
    s.join_timeout_ns = _options->join_timeout_ns;

    for (r = 0; r < _options->runs; ++r)
    {
        struct dj_test_stress_report report = D_TEST_STRESS_REPORT_INIT;
        bool                         clean  = false;

        if (_options->setup != NULL)
        {
            _options->setup(_options->context);
        }

        clean = ( (d_test_stress_run(&s,
                                     &report)) &&
                  (d_test_stress_report_success(&report)) );
        d_test_stress_report_free(&report);

        // a failed run, or a broken invariant
        if ( (!clean) ||
             (!_options->invariant(_options->context)) )
        {
            ++_report->runs_with_race_evidence;
            _report->any_evidence = true;
        }

        ++_report->runs_performed;
        _report->total_thread_iterations +=
            (_options->thread_count * _options->iterations);
    }

    return true;
}

/*
d_test_race_probe_success
  No evidence.
*/
bool
d_test_race_probe_success(
    const struct dj_test_race_probe_report* _report
)
{
    return ( (_report != NULL) &&
             (!_report->any_evidence) );
}

/*
d_test_race_probe_probability
  Runs with evidence over runs made.
*/
double
d_test_race_probe_probability(
    const struct dj_test_race_probe_report* _report
)
{
    // no runs
    if ( (_report == NULL) ||
         (_report->runs_performed == 0u) )
    {
        return 0.0;
    }

    return (double)_report->runs_with_race_evidence /
           (double)_report->runs_performed;
}


//==============================================================================
// 2.  THE ATOMICITY OBSERVER
//==============================================================================

/*
d_test_observer_run
  A block the run owns, the observers run on it, and the counts copied out.
*/
bool
d_test_observer_run(
    const struct dj_test_observer_options* _options,
    struct dj_test_observer_report*        _report
)
{
    struct dj_test_concurrent_options o   = D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_report  run = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_test_observer_block*    b   = NULL;
    bool                              ran = false;

    // nowhere to report
    if (_report == NULL)
    {
        return false;
    }

    _report->total_observations           = 0u;
    _report->allowed_state_observations   = 0u;
    _report->forbidden_state_observations = 0u;

    // nothing to run
    if ( (_options == NULL)                ||
         (_options->look == NULL)          ||
         (_options->observer_count == 0u)  ||
         (_options->observations == 0u) )
    {
        return false;
    }

    b = (struct dj_test_observer_block*)malloc(sizeof(*b));

    // the memory was not there
    if (b == NULL)
    {
        return false;
    }

    d_atomic_init_int(&b->refs,
                      2);
    b->look         = _options->look;
    b->context      = _options->context;
    b->observations = _options->observations;
    d_atomic_init_size(&b->allowed,
                       0u);
    d_atomic_init_size(&b->forbidden,
                       0u);

    o.thread_count    = _options->observer_count;
    o.worker          = d_internal_observer_worker;
    o.context         = b;
    o.join_timeout_ns = _options->join_timeout_ns;
    o.release         = d_internal_observer_release;

    ran = d_test_concurrent_run(&o,
                                &run);
    d_test_concurrent_report_free(&run);

    _report->allowed_state_observations   = d_atomic_load_size(&b->allowed);
    _report->forbidden_state_observations = d_atomic_load_size(&b->forbidden);
    _report->total_observations           =
        _report->allowed_state_observations +
        _report->forbidden_state_observations;
    d_internal_observer_release(b);

    return ran;
}

/*
d_test_observer_success
  No forbidden state seen.
*/
bool
d_test_observer_success(
    const struct dj_test_observer_report* _report
)
{
    return ( (_report != NULL) &&
             (_report->forbidden_state_observations == 0u) );
}


//==============================================================================
// 3.  THE LINEARIZATION LOG
//==============================================================================

/*
d_test_lin_log_init
  No events, and a mutex.
*/
bool
d_test_lin_log_init(
    struct dj_test_lin_log* _log
)
{
    // nothing to make
    if (_log == NULL)
    {
        return false;
    }

    _log->events   = NULL;
    _log->count    = 0u;
    _log->capacity = 0u;

    return (d_mutex_init(&_log->mutex) == D_MUTEX_SUCCESS);
}

/*
d_test_lin_log_destroy
  The events cleared, the array and the mutex given back.
*/
void
d_test_lin_log_destroy(
    struct dj_test_lin_log* _log
)
{
    // nothing to give back
    if (_log == NULL)
    {
        return;
    }

    d_test_lin_log_clear(_log);
    free(_log->events);
    _log->events   = NULL;
    _log->capacity = 0u;
    d_mutex_destroy(&_log->mutex);

    return;
}

/*
d_test_lin_log_begin
  d_test_lin_log_begin_n, with the strings' lengths.
*/
size_t
d_test_lin_log_begin(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    const char*             _args
)
{
    return d_test_lin_log_begin_n(_log,
                                  _thread_id,
                                  _op_name,
                                  d_internal_race_length(_op_name),
                                  _args,
                                  d_internal_race_length(_args));
}

/*
d_test_lin_log_end
  d_test_lin_log_end_n, with the result's length.
*/
bool
d_test_lin_log_end(
    struct dj_test_lin_log* _log,
    size_t                  _handle,
    const char*             _result
)
{
    return d_test_lin_log_end_n(_log,
                                _handle,
                                _result,
                                d_internal_race_length(_result));
}

/*
d_test_lin_log_record
  d_test_lin_log_record_n, with the strings' lengths.
*/
bool
d_test_lin_log_record(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    const char*             _args,
    const char*             _result,
    uint64_t                _invoked_ns,
    uint64_t                _completed_ns
)
{
    return d_test_lin_log_record_n(_log,
                                   _thread_id,
                                   _op_name,
                                   d_internal_race_length(_op_name),
                                   _args,
                                   d_internal_race_length(_args),
                                   _result,
                                   d_internal_race_length(_result),
                                   _invoked_ns,
                                   _completed_ns);
}

/*
d_test_lin_log_begin_n
  The strings copied and the time taken before the mutex; the event appended
under it.
*/
size_t
d_test_lin_log_begin_n(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    size_t                  _op_name_length,
    const char*             _args,
    size_t                  _args_length
)
{
    struct dj_test_lin_event e      = { 0u, NULL, NULL, NULL, 0u, 0u,
                                        0u, 0u, 0u };
    bool                     ok     = true;
    size_t                   handle = D_TEST_LIN_NO_EVENT;

    // no log
    if (_log == NULL)
    {
        return D_TEST_LIN_NO_EVENT;
    }

    e.thread_id      = _thread_id;
    e.op_name        = d_internal_race_copy(_op_name,
                                            _op_name_length,
                                            &ok);
    e.op_name_length = (e.op_name != NULL) ? _op_name_length : 0u;
    e.args           = d_internal_race_copy(_args,
                                            _args_length,
                                            &ok);
    e.args_length    = (e.args != NULL) ? _args_length : 0u;
    e.invoked_ns     = (uint64_t)d_test_clock_real_ns();

    if (ok)
    {
        d_mutex_lock(&_log->mutex);
        handle = d_internal_lin_append_locked(_log,
                                              &e);
        d_mutex_unlock(&_log->mutex);
    }

    // not recorded: the copies go
    if (handle == D_TEST_LIN_NO_EVENT)
    {
        d_internal_lin_event_free(&e);
    }

    return handle;
}

/*
d_test_lin_log_end_n
  The result copied and the time taken before the mutex; the event stamped
under it.
*/
bool
d_test_lin_log_end_n(
    struct dj_test_lin_log* _log,
    size_t                  _handle,
    const char*             _result,
    size_t                  _result_length
)
{
    bool     ok     = true;
    char*    result = NULL;
    uint64_t now    = (uint64_t)d_test_clock_real_ns();

    // no log, or no event
    if ( (_log == NULL) ||
         (_handle == D_TEST_LIN_NO_EVENT) )
    {
        return false;
    }

    result = d_internal_race_copy(_result,
                                  _result_length,
                                  &ok);

    d_mutex_lock(&_log->mutex);

    if (_handle < _log->count)
    {
        free(_log->events[_handle].result);
        _log->events[_handle].result        = result;
        _log->events[_handle].result_length = (result != NULL)
                                                  ? _result_length
                                                  : 0u;
        _log->events[_handle].completed_ns  = now;
        result                              = NULL;
    }

    d_mutex_unlock(&_log->mutex);
    free(result);

    return ok;
}

/*
d_test_lin_log_record_n
  A whole event, its strings copied, appended under the mutex.
*/
bool
d_test_lin_log_record_n(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    size_t                  _op_name_length,
    const char*             _args,
    size_t                  _args_length,
    const char*             _result,
    size_t                  _result_length,
    uint64_t                _invoked_ns,
    uint64_t                _completed_ns
)
{
    struct dj_test_lin_event e      = { 0u, NULL, NULL, NULL, 0u, 0u,
                                        0u, 0u, 0u };
    bool                     ok     = true;
    size_t                   handle = D_TEST_LIN_NO_EVENT;

    // no log
    if (_log == NULL)
    {
        return false;
    }

    e.thread_id      = _thread_id;
    e.op_name        = d_internal_race_copy(_op_name,
                                            _op_name_length,
                                            &ok);
    e.op_name_length = (e.op_name != NULL) ? _op_name_length : 0u;
    e.args           = d_internal_race_copy(_args,
                                            _args_length,
                                            &ok);
    e.args_length    = (e.args != NULL) ? _args_length : 0u;
    e.result         = d_internal_race_copy(_result,
                                            _result_length,
                                            &ok);
    e.result_length  = (e.result != NULL) ? _result_length : 0u;
    e.invoked_ns     = _invoked_ns;
    e.completed_ns   = _completed_ns;

    if (ok)
    {
        d_mutex_lock(&_log->mutex);
        handle = d_internal_lin_append_locked(_log,
                                              &e);
        d_mutex_unlock(&_log->mutex);
    }

    // not recorded: the copies go
    if (handle == D_TEST_LIN_NO_EVENT)
    {
        d_internal_lin_event_free(&e);

        return false;
    }

    return true;
}

/*
d_test_lin_log_size
  The count, under the mutex.
*/
size_t
d_test_lin_log_size(
    struct dj_test_lin_log* _log
)
{
    size_t count = 0u;

    // no log
    if (_log == NULL)
    {
        return 0u;
    }

    d_mutex_lock(&_log->mutex);
    count = _log->count;
    d_mutex_unlock(&_log->mutex);

    return count;
}

/*
d_test_lin_log_snapshot
  The events copied out under the mutex, their strings shared.
*/
struct dj_test_lin_event*
d_test_lin_log_snapshot(
    struct dj_test_lin_log* _log,
    size_t*                 _out_count
)
{
    struct dj_test_lin_event* copy = NULL;
    size_t                    n    = 0u;

    if (_out_count != NULL)
    {
        *_out_count = 0u;
    }

    // no log
    if (_log == NULL)
    {
        return NULL;
    }

    d_mutex_lock(&_log->mutex);

    n = _log->count;

    if (n != 0u)
    {
        copy = (struct dj_test_lin_event*)malloc(n * sizeof(*copy));
    }

    if (copy != NULL)
    {
        memcpy(copy,
               _log->events,
               n * sizeof(*copy));
    }

    d_mutex_unlock(&_log->mutex);

    if ( (copy != NULL) &&
         (_out_count != NULL) )
    {
        *_out_count = n;
    }

    return copy;
}

/*
d_test_lin_log_clear
  Every event's strings given back, under the mutex; the array kept.
*/
void
d_test_lin_log_clear(
    struct dj_test_lin_log* _log
)
{
    size_t i = 0;

    // no log
    if (_log == NULL)
    {
        return;
    }

    d_mutex_lock(&_log->mutex);

    for (i = 0; i < _log->count; ++i)
    {
        d_internal_lin_event_free(&_log->events[i]);
    }

    _log->count = 0u;
    d_mutex_unlock(&_log->mutex);

    return;
}


//==============================================================================
// 4.  THE CONSISTENCY CHECK
//==============================================================================

/*
d_test_consistency_check
  A snapshot, each event held to its interval and to its thread's last.
*/
bool
d_test_consistency_check(
    struct dj_test_lin_log*            _log,
    struct dj_test_consistency_report* _report
)
{
    struct dj_test_lin_event* events = NULL;
    size_t                    n      = 0u;
    size_t                    i      = 0;

    // nothing to check, or nowhere to report
    if ( (_log == NULL) ||
         (_report == NULL) )
    {
        return false;
    }

    _report->events_examined     = 0u;
    _report->ordering_violations = 0u;
    _report->interval_violations = 0u;
    _report->consistent          = true;

    events = d_test_lin_log_snapshot(_log,
                                     &n);

    // events there, but not copied out
    if ( (events == NULL) &&
         (d_test_lin_log_size(_log) != 0u) )
    {
        return false;
    }

    _report->events_examined = n;

    for (i = 0; i < n; ++i)
    {
        // it ended before it began, or never ended
        if (events[i].completed_ns < events[i].invoked_ns)
        {
            ++_report->interval_violations;
            _report->consistent = false;
        }

        // it began before its thread's last ended
        if (d_internal_lin_breaks_order(events,
                                        i))
        {
            ++_report->ordering_violations;
            _report->consistent = false;
        }
    }

    free(events);

    return true;
}
