/*******************************************************************************
* djinterp [sync]                                                       dcoord.c
*
* The latches, barriers, gates, rendezvous and starting lines of dcoord.h,
* each a mutex and its condition variables (dmutex.h) around a few counts.
*   Every signal and broadcast is made with the mutex held. A waiter cannot
* return before the signaller lets the mutex go, and the signaller touches
* nothing after, so a waiter that sees the latch open, or the gate, or the
* line fired, may destroy it at once: the usual "wait, then give back".
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/sync/dcoord.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../inc/djinterp/c/sync/dcoord.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <time.h>    // struct timespec
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"     // framework root
#include "../../../../inc/djinterp/c/sync/dmutex.h"  // dj_cond_t


/**
 * @brief Waits on `_cond`, whose mutex the caller holds, until it is
 *        signalled or `_deadline` passes; the caller checks its own condition
 *        after.
 *
 * @param[in] _cond      the condition variable.
 * @param[in] _mutex     the mutex the caller holds.
 * @param[in] _deadline  when to give up.
 * @return `false` when the deadline passed, or the wait failed.
 */
static bool
d_internal_coord_wait_until(
    dj_cond_t*             _cond,
    dj_mutex_t*            _mutex,
    const struct timespec* _deadline
)
{
    return (d_cond_timedwait(_cond,
                             _mutex,
                             _deadline) == D_MUTEX_SUCCESS);
}


//==============================================================================
// 1.  THE LATCH
//==============================================================================

/*
d_latch_init
  Makes a latch that opens after `_count` arrivals.
*/
bool
d_latch_init(
    struct dj_latch* _latch,
    size_t           _count
)
{
    // no latch
    if (_latch == NULL)
    {
        return false;
    }

    _latch->initial   = _count;
    _latch->remaining = _count;
    _latch->arrivals  = 0u;

    // the mutex, then its condition
    if (d_mutex_init(&_latch->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    if (d_cond_init(&_latch->cond) != D_MUTEX_SUCCESS)
    {
        d_mutex_destroy(&_latch->mutex);

        return false;
    }

    return true;
}

/*
d_latch_destroy
  Gives back a latch's mutex and condition variable; no thread may be waiting
on it.
*/
void
d_latch_destroy(
    struct dj_latch* _latch
)
{
    // no latch
    if (_latch == NULL)
    {
        return;
    }

    d_cond_destroy(&_latch->cond);
    d_mutex_destroy(&_latch->mutex);

    return;
}

/*
d_latch_count_down
  Counts down by `_amount`, no further than 0, and opens the latch when it
reaches 0.
*/
void
d_latch_count_down(
    struct dj_latch* _latch,
    size_t           _amount
)
{
    bool opened = false;

    d_mutex_lock(&_latch->mutex);

    // no further than 0
    if (_amount > _latch->remaining)
    {
        _amount = _latch->remaining;
    }

    _latch->remaining -= _amount;
    _latch->arrivals  += _amount;
    opened             = (_latch->remaining == 0u);

    if (opened)
    {
        d_cond_broadcast(&_latch->cond);
    }

    d_mutex_unlock(&_latch->mutex);

    return;
}

/*
d_latch_wait
  Waits until the latch is open.
*/
void
d_latch_wait(
    struct dj_latch* _latch
)
{
    d_mutex_lock(&_latch->mutex);

    while (_latch->remaining > 0u)
    {
        d_cond_wait(&_latch->cond,
                    &_latch->mutex);
    }

    d_mutex_unlock(&_latch->mutex);

    return;
}

/*
d_latch_arrive_and_wait
  Counts down by one, then waits until the latch is open.
*/
void
d_latch_arrive_and_wait(
    struct dj_latch* _latch
)
{
    d_latch_count_down(_latch,
                            1u);
    d_latch_wait(_latch);

    return;
}

/*
d_latch_timedwait
  Waits until the latch is open, until `_deadline` at most.
*/
bool
d_latch_timedwait(
    struct dj_latch*       _latch,
    const struct timespec* _deadline
)
{
    bool            open     = false;

    d_mutex_lock(&_latch->mutex);

    // until open, or the deadline passes
    while ( (_latch->remaining > 0u) &&
            (d_internal_coord_wait_until(&_latch->cond,
                                    &_latch->mutex,
                                    _deadline)) )
    {
    }

    open = (_latch->remaining == 0u);
    d_mutex_unlock(&_latch->mutex);

    return open;
}

/*
d_latch_try_wait
  Says whether the latch is open, without waiting.
*/
bool
d_latch_try_wait(
    struct dj_latch* _latch
)
{
    bool open = false;

    d_mutex_lock(&_latch->mutex);
    open = (_latch->remaining == 0u);
    d_mutex_unlock(&_latch->mutex);

    return open;
}

/*
d_latch_remaining
  Gives what is left to count down.
*/
size_t
d_latch_remaining(
    struct dj_latch* _latch
)
{
    size_t n = 0;

    d_mutex_lock(&_latch->mutex);
    n = _latch->remaining;
    d_mutex_unlock(&_latch->mutex);

    return n;
}

/*
d_latch_arrival_count
  Gives what has been counted down.
*/
size_t
d_latch_arrival_count(
    struct dj_latch* _latch
)
{
    size_t n = 0;

    d_mutex_lock(&_latch->mutex);
    n = _latch->arrivals;
    d_mutex_unlock(&_latch->mutex);

    return n;
}


//==============================================================================
// 2.  THE BARRIER
//==============================================================================

/*
d_barrier_init
  Makes a barrier of `_count` ways.
*/
bool
d_barrier_init(
    struct dj_barrier* _barrier,
    size_t             _count,
    dj_barrier_fn      _completion,
    void*              _context
)
{
    // no barrier
    if (_barrier == NULL)
    {
        return false;
    }

    _barrier->count      = _count;
    _barrier->arrived    = 0u;
    _barrier->phase      = 0u;
    _barrier->completion = _completion;
    _barrier->context    = _context;

    // the mutex, then its condition
    if (d_mutex_init(&_barrier->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    if (d_cond_init(&_barrier->cond) != D_MUTEX_SUCCESS)
    {
        d_mutex_destroy(&_barrier->mutex);

        return false;
    }

    return true;
}

/*
d_barrier_destroy
  Gives back a barrier's mutex and condition variable; no thread may be
waiting on it.
*/
void
d_barrier_destroy(
    struct dj_barrier* _barrier
)
{
    // no barrier
    if (_barrier == NULL)
    {
        return;
    }

    d_cond_destroy(&_barrier->cond);
    d_mutex_destroy(&_barrier->mutex);

    return;
}

/**
 * @brief Completes the phase: runs the completion, resets the arrivals,
 *        advances the phase, and releases the waiters. The caller holds the
 *        mutex, which this gives up.
 *
 * @param[in,out] _barrier  the barrier.
 */
static void
d_internal_barrier_complete_locked(
    struct dj_barrier* _barrier
)
{
    // the completion, by the last to arrive
    if (_barrier->completion != NULL)
    {
        _barrier->completion(_barrier->context);
    }

    _barrier->arrived = 0u;
    ++_barrier->phase;

    d_cond_broadcast(&_barrier->cond);
    d_mutex_unlock(&_barrier->mutex);

    return;
}

/*
d_barrier_arrive_and_wait
  Arrives, and waits until the phase completes.
*/
size_t
d_barrier_arrive_and_wait(
    struct dj_barrier* _barrier
)
{
    size_t mine = 0;

    d_mutex_lock(&_barrier->mutex);
    mine = _barrier->phase;
    ++_barrier->arrived;

    // the last to arrive
    if (_barrier->arrived >= _barrier->count)
    {
        d_internal_barrier_complete_locked(_barrier);

        return mine;
    }

    while (_barrier->phase == mine)
    {
        d_cond_wait(&_barrier->cond,
                    &_barrier->mutex);
    }

    d_mutex_unlock(&_barrier->mutex);

    return mine;
}

/*
d_barrier_arrive_and_drop
  Leaves the barrier for good: each later phase waits for one fewer, and a
phase that now has all it waits for completes.
*/
void
d_barrier_arrive_and_drop(
    struct dj_barrier* _barrier
)
{
    d_mutex_lock(&_barrier->mutex);

    // one fewer
    if (_barrier->count > 0u)
    {
        --_barrier->count;
    }

    // the others are all here already
    if ( (_barrier->count > 0u) &&
         (_barrier->arrived >= _barrier->count) )
    {
        d_internal_barrier_complete_locked(_barrier);

        return;
    }

    d_mutex_unlock(&_barrier->mutex);

    return;
}

/*
d_barrier_state
  Gives the barrier's count, its arrivals and its phase at once.
*/
void
d_barrier_state(
    struct dj_barrier* _barrier,
    size_t*            _out_count,
    size_t*            _out_arrived,
    size_t*            _out_phase
)
{
    d_mutex_lock(&_barrier->mutex);

    if (_out_count != NULL)
    {
        *_out_count = _barrier->count;
    }

    if (_out_arrived != NULL)
    {
        *_out_arrived = _barrier->arrived;
    }

    if (_out_phase != NULL)
    {
        *_out_phase = _barrier->phase;
    }

    d_mutex_unlock(&_barrier->mutex);

    return;
}


//==============================================================================
// 3.  THE GATE
//==============================================================================

/*
d_gate_init
  Makes a closed gate.
*/
bool
d_gate_init(
    struct dj_gate* _gate
)
{
    // no gate
    if (_gate == NULL)
    {
        return false;
    }

    _gate->open   = false;
    _gate->passes = 0u;

    // the mutex, then its condition
    if (d_mutex_init(&_gate->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    if (d_cond_init(&_gate->cond) != D_MUTEX_SUCCESS)
    {
        d_mutex_destroy(&_gate->mutex);

        return false;
    }

    return true;
}

/*
d_gate_destroy
  Gives back a gate's mutex and condition variable; no thread may be waiting
on it.
*/
void
d_gate_destroy(
    struct dj_gate* _gate
)
{
    // no gate
    if (_gate == NULL)
    {
        return;
    }

    d_cond_destroy(&_gate->cond);
    d_mutex_destroy(&_gate->mutex);

    return;
}

/*
d_gate_open
  Opens the gate, and lets every waiter through.
*/
void
d_gate_open(
    struct dj_gate* _gate
)
{
    d_mutex_lock(&_gate->mutex);
    _gate->open = true;
    d_cond_broadcast(&_gate->cond);
    d_mutex_unlock(&_gate->mutex);

    return;
}

/*
d_gate_close
  Closes the gate; later waiters wait.
*/
void
d_gate_close(
    struct dj_gate* _gate
)
{
    d_mutex_lock(&_gate->mutex);
    _gate->open = false;
    d_mutex_unlock(&_gate->mutex);

    return;
}

/*
d_gate_wait
  Waits until the gate is open, and passes.
*/
void
d_gate_wait(
    struct dj_gate* _gate
)
{
    d_mutex_lock(&_gate->mutex);

    while (!_gate->open)
    {
        d_cond_wait(&_gate->cond,
                    &_gate->mutex);
    }

    ++_gate->passes;
    d_mutex_unlock(&_gate->mutex);

    return;
}

/*
d_gate_timedwait
  Waits until the gate is open, until `_deadline` at most, and passes when it
opened.
*/
bool
d_gate_timedwait(
    struct dj_gate*        _gate,
    const struct timespec* _deadline
)
{
    bool            passed   = false;

    d_mutex_lock(&_gate->mutex);

    // until open, or the deadline passes
    while ( (!_gate->open) &&
            (d_internal_coord_wait_until(&_gate->cond,
                                    &_gate->mutex,
                                    _deadline)) )
    {
    }

    passed = _gate->open;

    if (passed)
    {
        ++_gate->passes;
    }

    d_mutex_unlock(&_gate->mutex);

    return passed;
}

/*
d_gate_is_open
  Gives whether the gate is open, and how many waits passed it.
*/
bool
d_gate_is_open(
    struct dj_gate* _gate,
    size_t*         _out_passes
)
{
    bool open = false;

    d_mutex_lock(&_gate->mutex);
    open = _gate->open;

    if (_out_passes != NULL)
    {
        *_out_passes = _gate->passes;
    }

    d_mutex_unlock(&_gate->mutex);

    return open;
}


//==============================================================================
// 4.  THE RENDEZVOUS
//==============================================================================

/*
d_rendezvous_init
  Makes an empty rendezvous.
*/
bool
d_rendezvous_init(
    struct dj_rendezvous* _r
)
{
    // no rendezvous
    if (_r == NULL)
    {
        return false;
    }

    _r->value    = NULL;
    _r->has      = false;
    _r->consumed = false;

    // the mutex, then both conditions
    if (d_mutex_init(&_r->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    if (d_cond_init(&_r->sent) != D_MUTEX_SUCCESS)
    {
        d_mutex_destroy(&_r->mutex);

        return false;
    }

    if (d_cond_init(&_r->taken) != D_MUTEX_SUCCESS)
    {
        d_cond_destroy(&_r->sent);
        d_mutex_destroy(&_r->mutex);

        return false;
    }

    return true;
}

/*
d_rendezvous_destroy
  Gives back a rendezvous's mutex and condition variables; no thread may be
waiting on it.
*/
void
d_rendezvous_destroy(
    struct dj_rendezvous* _r
)
{
    // no rendezvous
    if (_r == NULL)
    {
        return;
    }

    d_cond_destroy(&_r->taken);
    d_cond_destroy(&_r->sent);
    d_mutex_destroy(&_r->mutex);

    return;
}

/*
d_rendezvous_send
  Hands `_value` to a receiver, and waits until one took it.
*/
void
d_rendezvous_send(
    struct dj_rendezvous* _r,
    void*                 _value
)
{
    d_mutex_lock(&_r->mutex);

    // the last value, taken first
    while (_r->has)
    {
        d_cond_wait(&_r->taken,
                    &_r->mutex);
    }

    _r->value    = _value;
    _r->has      = true;
    _r->consumed = false;
    d_cond_signal(&_r->sent);

    // this value, taken
    while (!_r->consumed)
    {
        d_cond_wait(&_r->taken,
                    &_r->mutex);
    }

    d_mutex_unlock(&_r->mutex);

    return;
}

/*
d_rendezvous_try_receive
  Takes the value in hand, if there is one, without waiting.
*/
bool
d_rendezvous_try_receive(
    struct dj_rendezvous* _r,
    void**                _out_value
)
{
    bool took = false;

    d_mutex_lock(&_r->mutex);

    if (_r->has)
    {
        if (_out_value != NULL)
        {
            *_out_value = _r->value;
        }

        _r->has      = false;
        _r->consumed = true;
        took         = true;
    }

    if (took)
    {
        d_cond_broadcast(&_r->taken);
    }

    d_mutex_unlock(&_r->mutex);

    return took;
}

/*
d_rendezvous_receive
  Waits until a value is in hand, and takes it.
*/
void*
d_rendezvous_receive(
    struct dj_rendezvous* _r
)
{
    void* value = NULL;

    d_mutex_lock(&_r->mutex);

    while (!_r->has)
    {
        d_cond_wait(&_r->sent,
                    &_r->mutex);
    }

    value        = _r->value;
    _r->has      = false;
    _r->consumed = true;

    d_cond_broadcast(&_r->taken);
    d_mutex_unlock(&_r->mutex);

    return value;
}


//==============================================================================
// 5.  THE START LINE
//==============================================================================

/*
d_start_line_init
  Makes a starting line for `_expected` workers.
*/
bool
d_start_line_init(
    struct dj_start_line* _start,
    size_t                _expected
)
{
    // no line
    if (_start == NULL)
    {
        return false;
    }

    _start->expected = _expected;
    _start->ready    = 0u;
    _start->fired    = false;

    // the mutex, then both conditions
    if (d_mutex_init(&_start->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    if (d_cond_init(&_start->at_line) != D_MUTEX_SUCCESS)
    {
        d_mutex_destroy(&_start->mutex);

        return false;
    }

    if (d_cond_init(&_start->go) != D_MUTEX_SUCCESS)
    {
        d_cond_destroy(&_start->at_line);
        d_mutex_destroy(&_start->mutex);

        return false;
    }

    return true;
}

/*
d_start_line_destroy
  Gives back a line's mutex and condition variables; no thread may be waiting
on it.
*/
void
d_start_line_destroy(
    struct dj_start_line* _start
)
{
    // no line
    if (_start == NULL)
    {
        return;
    }

    d_cond_destroy(&_start->go);
    d_cond_destroy(&_start->at_line);
    d_mutex_destroy(&_start->mutex);

    return;
}

/*
d_start_line_ready
  Says one worker is at the line, without waiting.
*/
void
d_start_line_ready(
    struct dj_start_line* _start
)
{
    d_mutex_lock(&_start->mutex);
    ++_start->ready;
    d_cond_broadcast(&_start->at_line);
    d_mutex_unlock(&_start->mutex);

    return;
}

/*
d_start_line_go
  Waits for the signal.
*/
void
d_start_line_go(
    struct dj_start_line* _start
)
{
    d_mutex_lock(&_start->mutex);

    while (!_start->fired)
    {
        d_cond_wait(&_start->go,
                    &_start->mutex);
    }

    d_mutex_unlock(&_start->mutex);

    return;
}

/*
d_start_line_ready_and_go
  Says one worker is at the line, and waits for the signal.
*/
void
d_start_line_ready_and_go(
    struct dj_start_line* _start
)
{
    d_start_line_ready(_start);
    d_start_line_go(_start);

    return;
}

/*
d_start_line_wait_until_ready
  Waits until every worker is at the line.
*/
void
d_start_line_wait_until_ready(
    struct dj_start_line* _start
)
{
    d_mutex_lock(&_start->mutex);

    while (_start->ready < _start->expected)
    {
        d_cond_wait(&_start->at_line,
                    &_start->mutex);
    }

    d_mutex_unlock(&_start->mutex);

    return;
}

/*
d_start_line_timedwait_until_ready
  Waits until every worker is at the line, until `_deadline` at most.
*/
bool
d_start_line_timedwait_until_ready(
    struct dj_start_line*  _start,
    const struct timespec* _deadline
)
{
    bool            all      = false;

    d_mutex_lock(&_start->mutex);

    // until all are ready, or the deadline passes
    while ( (_start->ready < _start->expected) &&
            (d_internal_coord_wait_until(&_start->at_line,
                                    &_start->mutex,
                                    _deadline)) )
    {
    }

    all = (_start->ready >= _start->expected);
    d_mutex_unlock(&_start->mutex);

    return all;
}

/*
d_start_line_signal
  Fires: every waiter, and every later one, goes.
*/
void
d_start_line_signal(
    struct dj_start_line* _start
)
{
    d_mutex_lock(&_start->mutex);
    _start->fired = true;
    d_cond_broadcast(&_start->go);
    d_mutex_unlock(&_start->mutex);

    return;
}

/*
d_start_line_wait_then_signal
  The coordinator's part: waits until every worker is ready, then fires.
*/
void
d_start_line_wait_then_signal(
    struct dj_start_line* _start
)
{
    d_start_line_wait_until_ready(_start);
    d_start_line_signal(_start);

    return;
}

/*
d_start_line_ready_count
  Gives how many are at the line, and whether it fired.
*/
size_t
d_start_line_ready_count(
    struct dj_start_line* _start,
    bool*                 _out_fired
)
{
    size_t n = 0;

    d_mutex_lock(&_start->mutex);
    n = _start->ready;

    if (_out_fired != NULL)
    {
        *_out_fired = _start->fired;
    }

    d_mutex_unlock(&_start->mutex);

    return n;
}
