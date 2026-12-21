/*******************************************************************************
* djinterp [sync]                                                       dcoord.h
*
* Points where threads meet: latches, barriers, gates, a rendezvous and a
* starting line, over dmutex.h's mutexes and condition variables.
*
*     dj_latch        a countdown latch, of one use
*     dj_barrier      a barrier of N ways, used again and again, with a
*                     function to run on each completion, if wanted
*     dj_gate         a gate opened and closed by hand
*     dj_rendezvous   where two threads meet, and one hands the other a
*                     pointer
*     dj_start_line   "every thread goes on my mark": workers say they are
*                     ready, a coordinator waits for them all, then fires
*
*   They show what such primitives usually hide (the count of arrivals, the
* phase a barrier is in, how many passed a gate), which is what a test, a
* benchmark or a staged start wants to see. Each is a struct the caller owns,
* made with its _init and given back with its _destroy; each holds a mutex and
* its condition variables, and nothing is allocated. A wait has a timed form,
* _timedwait, taking an absolute time by the realtime clock, as
* d_cond_timedwait does.
*   DTest's C++ sync helpers (test_sync.hpp) are built on these.
*
* HOW TO USE
* ----------
*     struct dj_start_line line;
*
*     d_start_line_init(&line, 4);
*     // each of 4 workers:   d_start_line_ready_and_go(&line);
*     d_start_line_wait_then_signal(&line);    // the coordinator
*     d_start_line_destroy(&line);
*
* OPTIONS
* -------
*   Each primitive's count, and a barrier's completion function.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/sync/dcoord.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LATCH
    ---------
2.  THE BARRIER
    -----------
3.  THE GATE
    --------
4.  THE RENDEZVOUS
    --------------
5.  THE START LINE
    --------------
*/

#ifndef DJINTERP_C_SYNC_DCOORD_H
#define DJINTERP_C_SYNC_DCOORD_H 1

// std
#include <stddef.h>  // size_t
#include <time.h>    // struct timespec
// djinterp
#include "../djinterp.h"  // framework root
#include "./dmutex.h"     // dj_mutex_t, dj_cond_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE LATCH
//==============================================================================

// dj_latch
//   struct: a countdown latch of one use. Waiters pass once the count is 0,
// and every later wait passes at once.
struct dj_latch
{
    size_t     initial;    // the count it was made with
    size_t     remaining;  // what is left to count down
    size_t     arrivals;   // what has been counted down
    dj_mutex_t mutex;      // guards the counts
    dj_cond_t  cond;       // the waiters
};

/**
 * @brief Makes a latch that opens after `_count` arrivals.
 *
 * @param[out] _latch  the latch.
 * @param[in]  _count  the arrivals it waits for; 0 makes it open.
 * @return `false` when the mutex or condition variable could not be made, or
 *         `_latch` is `NULL`.
 */
bool
d_latch_init(
    struct dj_latch* _latch,
    size_t           _count
);

/**
 * @brief Gives back a latch's mutex and condition variable; no thread may be
 *        waiting on it.
 *
 * A thread whose wait returned may destroy the latch at once, even while the
 * thread that opened it is still in d_latch_count_down: the opener is done
 * with it once a waiter can return. The same holds for every meeting point
 * here.
 *
 * @param[in,out] _latch  the latch; `NULL` is accepted.
 */
void
d_latch_destroy(
    struct dj_latch* _latch
);

/**
 * @brief Counts down by `_amount`, no further than 0, and opens the latch
 *        when it reaches 0.
 *
 * @param[in,out] _latch   the latch.
 * @param[in]     _amount  how many arrivals.
 */
void
d_latch_count_down(
    struct dj_latch* _latch,
    size_t           _amount
);

/**
 * @brief Waits until the latch is open.
 *
 * @param[in,out] _latch  the latch.
 */
void
d_latch_wait(
    struct dj_latch* _latch
);

/**
 * @brief Counts down by one, then waits until the latch is open.
 *
 * @param[in,out] _latch  the latch.
 */
void
d_latch_arrive_and_wait(
    struct dj_latch* _latch
);

/**
 * @brief Waits until the latch is open, until `_deadline` at most.
 *
 * @param[in,out] _latch  the latch.
 * @param[in]     _deadline  when to give up: an absolute time by the
 *                           realtime clock, as d_cond_timedwait takes it.
 * @return `true` when it is open.
 */
bool
d_latch_timedwait(
    struct dj_latch*       _latch,
    const struct timespec* _deadline
);

/**
 * @brief Says whether the latch is open, without waiting.
 *
 * @param[in,out] _latch  the latch.
 * @return `true` when its count is 0.
 */
bool
d_latch_try_wait(
    struct dj_latch* _latch
);

/**
 * @brief Gives what is left to count down.
 *
 * @param[in,out] _latch  the latch.
 * @return the count.
 */
size_t
d_latch_remaining(
    struct dj_latch* _latch
);

/**
 * @brief Gives what has been counted down.
 *
 * @param[in,out] _latch  the latch.
 * @return the arrivals.
 */
size_t
d_latch_arrival_count(
    struct dj_latch* _latch
);


//==============================================================================
// 2.  THE BARRIER
//==============================================================================

// dj_barrier_fn
//   function pointer: what the last thread to arrive runs, with the
// barrier's context, before the others are released.
typedef void (*dj_barrier_fn)(void* _context);

// dj_barrier
//   struct: a barrier of `count` ways, used again and again. Each time the
// last arrives, the completion runs, the phase advances, and all are
// released.
struct dj_barrier
{
    size_t             count;       // how many a phase waits for
    size_t             arrived;     // how many have arrived
    size_t             phase;       // the current phase
    dj_barrier_fn completion;  // run by the last to arrive
    void*              context;     // the completion's
    dj_mutex_t         mutex;       // guards the counts
    dj_cond_t          cond;        // the waiters
};

/**
 * @brief Makes a barrier of `_count` ways.
 *
 * @param[out] _barrier     the barrier.
 * @param[in]  _count       the threads each phase waits for.
 * @param[in]  _completion  what the last to arrive runs; `NULL` for nothing.
 * @param[in]  _context     the completion's context.
 * @return `false` when the mutex or condition variable could not be made, or
 *         `_barrier` is `NULL`.
 */
bool
d_barrier_init(
    struct dj_barrier* _barrier,
    size_t             _count,
    dj_barrier_fn      _completion,
    void*              _context
);

/**
 * @brief Gives back a barrier's mutex and condition variable; no thread may
 *        be waiting on it.
 *
 * @param[in,out] _barrier  the barrier; `NULL` is accepted.
 */
void
d_barrier_destroy(
    struct dj_barrier* _barrier
);

/**
 * @brief Arrives, and waits until the phase completes.
 *
 * @param[in,out] _barrier  the barrier.
 * @return the phase it arrived in.
 */
size_t
d_barrier_arrive_and_wait(
    struct dj_barrier* _barrier
);

/**
 * @brief Leaves the barrier for good: each later phase waits for one fewer,
 *        and a phase that now has all it waits for completes.
 *
 * @param[in,out] _barrier  the barrier.
 */
void
d_barrier_arrive_and_drop(
    struct dj_barrier* _barrier
);

/**
 * @brief Gives the barrier's count, its arrivals and its phase at once.
 *
 * @param[in,out] _barrier      the barrier.
 * @param[out]    _out_count    how many a phase waits for; `NULL` accepted.
 * @param[out]    _out_arrived  how many have arrived; `NULL` accepted.
 * @param[out]    _out_phase    the phase; `NULL` accepted.
 */
void
d_barrier_state(
    struct dj_barrier* _barrier,
    size_t*            _out_count,
    size_t*            _out_arrived,
    size_t*            _out_phase
);


//==============================================================================
// 3.  THE GATE
//==============================================================================

// dj_gate
//   struct: a gate opened and closed by hand. A waiter passes while it is
// open, and is counted.
struct dj_gate
{
    bool       open;    // whether it is open
    size_t     passes;  // the waits that passed
    dj_mutex_t mutex;   // guards the state
    dj_cond_t  cond;    // the waiters
};

/**
 * @brief Makes a closed gate.
 *
 * @param[out] _gate  the gate.
 * @return `false` when the mutex or condition variable could not be made, or
 *         `_gate` is `NULL`.
 */
bool
d_gate_init(
    struct dj_gate* _gate
);

/**
 * @brief Gives back a gate's mutex and condition variable; no thread may be
 *        waiting on it.
 *
 * @param[in,out] _gate  the gate; `NULL` is accepted.
 */
void
d_gate_destroy(
    struct dj_gate* _gate
);

/**
 * @brief Opens the gate, and lets every waiter through.
 *
 * @param[in,out] _gate  the gate.
 */
void
d_gate_open(
    struct dj_gate* _gate
);

/**
 * @brief Closes the gate; later waiters wait.
 *
 * @param[in,out] _gate  the gate.
 */
void
d_gate_close(
    struct dj_gate* _gate
);

/**
 * @brief Waits until the gate is open, and passes.
 *
 * @param[in,out] _gate  the gate.
 */
void
d_gate_wait(
    struct dj_gate* _gate
);

/**
 * @brief Waits until the gate is open, until `_deadline` at most, and
 *        passes when it opened.
 *
 * @param[in,out] _gate  the gate.
 * @param[in]     _deadline  when to give up: an absolute time by the
 *                           realtime clock, as d_cond_timedwait takes it.
 * @return `true` when it passed.
 */
bool
d_gate_timedwait(
    struct dj_gate*        _gate,
    const struct timespec* _deadline
);

/**
 * @brief Gives whether the gate is open, and how many waits passed it.
 *
 * @param[in,out] _gate        the gate.
 * @param[out]    _out_passes  the passes; `NULL` is accepted.
 * @return `true` when it is open.
 */
bool
d_gate_is_open(
    struct dj_gate* _gate,
    size_t*         _out_passes
);


//==============================================================================
// 4.  THE RENDEZVOUS
//==============================================================================

// dj_rendezvous
//   struct: where a sender and a receiver meet. A send waits until the last
// value was taken, leaves its own, and waits until it is taken in turn.
struct dj_rendezvous
{
    void*      value;     // the value in hand
    bool       has;       // whether one is in hand
    bool       consumed;  // whether the last was taken
    dj_mutex_t mutex;     // guards the state
    dj_cond_t  sent;      // receivers wait here
    dj_cond_t  taken;     // senders wait here
};

/**
 * @brief Makes an empty rendezvous.
 *
 * @param[out] _r  the rendezvous.
 * @return `false` when its mutex or condition variables could not be made,
 *         or `_r` is `NULL`.
 */
bool
d_rendezvous_init(
    struct dj_rendezvous* _r
);

/**
 * @brief Gives back a rendezvous's mutex and condition variables; no thread
 *        may be waiting on it.
 *
 * @param[in,out] _r  the rendezvous; `NULL` is accepted.
 */
void
d_rendezvous_destroy(
    struct dj_rendezvous* _r
);

/**
 * @brief Hands `_value` to a receiver, and waits until one took it.
 *
 * @param[in,out] _r      the rendezvous.
 * @param[in]     _value  the value; the rendezvous does not own it.
 */
void
d_rendezvous_send(
    struct dj_rendezvous* _r,
    void*                 _value
);

/**
 * @brief Takes the value in hand, if there is one, without waiting.
 *
 * @param[in,out] _r          the rendezvous.
 * @param[out]    _out_value  the value; `NULL` is accepted.
 * @return `true` when one was taken.
 */
bool
d_rendezvous_try_receive(
    struct dj_rendezvous* _r,
    void**                _out_value
);

/**
 * @brief Waits until a value is in hand, and takes it.
 *
 * @param[in,out] _r  the rendezvous.
 * @return the value.
 */
void*
d_rendezvous_receive(
    struct dj_rendezvous* _r
);


//==============================================================================
// 5.  THE START LINE
//==============================================================================

// dj_start_line
//   struct: a starting line, for "every thread goes on my mark". Workers say
// they are ready and wait for the signal; the coordinator waits until all
// `expected` are ready, then fires, and every waiter goes at once.
struct dj_start_line
{
    size_t     expected;  // the workers it waits for
    size_t     ready;     // those at the line
    bool       fired;     // whether it fired
    dj_mutex_t mutex;     // guards the state
    dj_cond_t  at_line;   // the coordinator waits here
    dj_cond_t  go;        // the workers wait here
};

/**
 * @brief Makes a starting line for `_expected` workers.
 *
 * @param[out] _start     the line.
 * @param[in]  _expected  the workers.
 * @return `false` when its mutex or condition variables could not be made,
 *         or `_start` is `NULL`.
 */
bool
d_start_line_init(
    struct dj_start_line* _start,
    size_t                _expected
);

/**
 * @brief Gives back a line's mutex and condition variables; no thread may be
 *        waiting on it.
 *
 * @param[in,out] _start  the line; `NULL` is accepted.
 */
void
d_start_line_destroy(
    struct dj_start_line* _start
);

/**
 * @brief Says one worker is at the line, without waiting.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_ready(
    struct dj_start_line* _start
);

/**
 * @brief Waits for the signal.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_go(
    struct dj_start_line* _start
);

/**
 * @brief Says one worker is at the line, and waits for the signal.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_ready_and_go(
    struct dj_start_line* _start
);

/**
 * @brief Waits until every worker is at the line.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_wait_until_ready(
    struct dj_start_line* _start
);

/**
 * @brief Waits until every worker is at the line, until `_deadline` at most.
 *
 * @param[in,out] _start  the line.
 * @param[in]     _deadline  when to give up: an absolute time by the
 *                           realtime clock, as d_cond_timedwait takes it.
 * @return `true` when all are ready.
 */
bool
d_start_line_timedwait_until_ready(
    struct dj_start_line*  _start,
    const struct timespec* _deadline
);

/**
 * @brief Fires: every waiter, and every later one, goes.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_signal(
    struct dj_start_line* _start
);

/**
 * @brief The coordinator's part: waits until every worker is ready, then
 *        fires.
 *
 * @param[in,out] _start  the line.
 */
void
d_start_line_wait_then_signal(
    struct dj_start_line* _start
);

/**
 * @brief Gives how many are at the line, and whether it fired.
 *
 * @param[in,out] _start      the line.
 * @param[out]    _out_fired  whether it fired; `NULL` is accepted.
 * @return the workers ready.
 */
size_t
d_start_line_ready_count(
    struct dj_start_line* _start,
    bool*                 _out_fired
);

D_EXTERN_C_END


#endif  // DJINTERP_C_SYNC_DCOORD_H
