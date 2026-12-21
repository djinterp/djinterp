/*******************************************************************************
* djinterp [test.sync]                                             test_sync.hpp
*
* Primitives that coordinate the threads of DTest's multithreaded harness.
*   Barriers, latches, gates and meeting points that hold test threads to
* well defined moments. They are apart from production's primitives in
* threadsafe on purpose: tuned for coordinating tests, clarity and
* correctness over raw speed, and they show what production's primitives
* deliberately hide (the count of arrivals, which thread arrived last).
*
*   The primitives:
*
*     DTestLatch          a countdown latch, of one use (count_down, wait)
*     DTestBarrier        a barrier of N ways, used again and again, with a
*                         callable to run on completion, if wanted
*     DTestGate           a gate reset by hand (open, close, wait)
*     DTestRendezvous     where two threads meet, and pass a payload
*     DSimultaneousStart  a gate for "every thread goes on my mark"
*
*   They need C++11, and are built on c/sync's meeting points (dcoord.h):
* each class holds one of its structs, and its calls are dcoord's, so the
* two tiers count, wait and let go alike. They link djinterp_c_sync, which
* djinterp_c_test_sync links. Below C++11, DTestLatch, DTestBarrier and
* DTestGate shrink to stubs on one thread: the counters still advance, but
* nothing blocks, as there is no other thread to wait for.
*
* HOW TO USE
* ----------
*   Coordinate test threads at chosen moments with DTestBarrier, DTestLatch,
* DTestGate, DSimultaneousStart or DTestRendezvous.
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_sync.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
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
5.  THE SIMULTANEOUS START
    ----------------------
6.  BELOW C++11
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_HPP
#define DJINTERP_TEST_SYNC_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t, std::nullptr_t
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <chrono>        // std::chrono::duration, system_clock
    #include <ctime>         // struct timespec, time_t
    #include <functional>    // std::function
    #include <system_error>  // std::system_error, std::make_error_code
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"   // framework root
#include "../../../../c/sync/dcoord.h"   // dj_latch, dj_barrier, dj_gate


NS_DJINTERP
NS_TEST

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    /**
     * @brief Turns a wait of `_timeout` into the absolute time by the
     *        realtime clock that c/sync's timed waits take. A change to that
     *        clock while a wait waits moves its end with it.
     *
     * @tparam     Rep        the duration's representation.
     * @tparam     Period     its period.
     * @param[in]  _timeout   the wait; one of none or less means now.
     * @param[out] _deadline  the deadline.
     * @return `false` when the wait is too long for a deadline (a century or
     *         more), which the caller waits out with no deadline.
     */
    template<typename Rep,
             typename Period>
    bool
    sync_deadline(
        const std::chrono::duration<Rep, Period>& _timeout,
        struct timespec*                          _deadline
    )
    {
        using std::chrono::duration_cast;
        using std::chrono::nanoseconds;
        using std::chrono::seconds;
        using std::chrono::system_clock;

        // a century: longer is no deadline at all
        const std::chrono::duration<double> longest(3155760000.0);
        const std::chrono::duration<double> wait =
            duration_cast<std::chrono::duration<double>>(_timeout);
        nanoseconds                         at   =
            duration_cast<nanoseconds>(system_clock::now().time_since_epoch());

        // too long to say as a time
        if (wait >= longest)
        {
            return false;
        }

        // a wait of none or less is a deadline already passed
        if (wait.count() > 0.0)
        {
            at += duration_cast<nanoseconds>(_timeout);
        }

        const seconds whole = duration_cast<seconds>(at);

        _deadline->tv_sec  = static_cast<time_t>(whole.count());
        _deadline->tv_nsec = static_cast<long>((at - whole).count());

        return true;
    }

    /**
     * @brief Throws for a meeting point whose mutex or condition variable
     *        could not be made: the platform's error for a resource it could
     *        not give.
     *
     * @param[in] _what  what could not be made.
     */
    D_NORETURN
    inline
    void
    sync_cannot_make(
        const char* _what
    )
    {
        throw std::system_error(
            std::make_error_code(std::errc::resource_unavailable_try_again),
            _what);
    }

NS_END  // internal


//==============================================================================
// 1.  THE LATCH
//==============================================================================

// DTestLatch
//   class: a countdown latch, of one use. Threads call count_down to lower
// the counter; threads in wait are let go when it reaches zero. Once it does,
// the latch stays open, and every later wait returns at once. It is the
// starting gun turned round: instead of starting threads, it lets a
// coordinator wait for N workers to finish a step of setup. It runs on
// c/sync's struct dj_latch.
//
//     DTestLatch latch(4);
//     for (int i = 0; i < 4; ++i) {
//         group.emplace([&latch](std::size_t) {
//             // ... setup ...
//             latch.count_down();
//             // ... the work ...
//         });
//     }
//     latch.wait();  // until all four reach this point
class DTestLatch
{
public:
    using size_type = std::size_t;

    /**
     * @brief Makes a latch that opens after `_count` counts down.
     *
     * @param[in] _count  the count.
     * @throws std::system_error when its mutex or condition variable could
     *        not be made.
     */
    explicit
    DTestLatch(
        size_type _count
    )
        : m_latch()
    {
        // its mutex and condition variable, or nothing
        if (!d_latch_init(&m_latch,
                          _count))
        {
            internal::sync_cannot_make("DTestLatch");
        }
    }

    DTestLatch(
        const DTestLatch&
    ) = delete;

    DTestLatch& operator=(
        const DTestLatch&
    ) = delete;

    /**
     * @brief Gives back the latch's mutex and condition variable; no thread
     *        may be waiting on it.
     */
    ~DTestLatch()
    {
        d_latch_destroy(&m_latch);
    }

    /**
     * @brief Lowers the counter by `_amount`, letting every waiter go when
     *        it reaches zero.
     *
     * @param[in] _amount  how much; 1 by default, and no more than is left.
     */
    void count_down(
        size_type _amount = 1
    )
    {
        d_latch_count_down(&m_latch,
                           _amount);

        return;
    }

    /**
     * @brief Counts down by one and waits, as one step, until the latch
     *        opens.
     */
    void arrive_and_wait()
    {
        d_latch_arrive_and_wait(&m_latch);

        return;
    }

    /**
     * @brief Waits until the latch opens; returns at once when it is open.
     */
    void wait() const
    {
        d_latch_wait(&m_latch);

        return;
    }

    /**
     * @brief Waits until the latch opens or `_timeout` passes.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout.
     * @return `true` when it opened; `false` on the timeout.
     */
    template<typename Rep,
             typename Period>
    bool wait_for(
        const std::chrono::duration<Rep, Period>& _timeout
    ) const
    {
        struct timespec deadline = {};

        // too long a wait for a deadline: no deadline
        if (!internal::sync_deadline(_timeout,
                                          &deadline))
        {
            d_latch_wait(&m_latch);

            return true;
        }

        return d_latch_timedwait(&m_latch,
                                 &deadline);
    }

    /**
     * @brief Says, without waiting, whether the latch is open.
     *
     * @return `true` when it is.
     */
    bool try_wait() const
    {
        return d_latch_try_wait(&m_latch);
    }

    /**
     * @brief Gives the counter, which may change as soon as this returns.
     *
     * @return the counter.
     */
    size_type remaining() const
    {
        return d_latch_remaining(&m_latch);
    }

    /**
     * @brief Gives how much has been counted down in all.
     *
     * @return the total.
     */
    size_type arrival_count() const
    {
        return d_latch_arrival_count(&m_latch);
    }

    /**
     * @brief Gives the count the latch was made with.
     *
     * @return the count.
     */
    size_type initial_count() const D_NOEXCEPT
    {
        return m_latch.initial;
    }

    /**
     * @brief Says whether the latch is open.
     *
     * @return `true` when it is.
     */
    bool is_open() const
    {
        return try_wait();
    }

private:
    mutable struct dj_latch m_latch;  // the latch, c/sync's
};


//==============================================================================
// 2.  THE BARRIER
//==============================================================================

// DTestBarrier
//   class: a barrier of N ways, used again and again. Each thread that
// arrives calls arrive_and_wait; when N have arrived, all are let go and the
// barrier resets for the next phase. A completion callable, if given, is run
// by the last thread to arrive before any is let go: the classic place to
// reset shared state between phases. It runs on c/sync's struct dj_barrier,
// whose completion calls this one's.
//
//     DTestBarrier barrier(4, []() { /* the phase's end */ });
//     for (int i = 0; i < 4; ++i) {
//         group.emplace([&barrier](std::size_t) {
//             // ... phase 1 ...
//             barrier.arrive_and_wait();
//             // ... phase 2 ...
//             barrier.arrive_and_wait();
//         });
//     }
class DTestBarrier
{
public:
    using size_type     = std::size_t;
    using completion_fn = std::function<void()>;

    /**
     * @brief Makes a barrier of `_count` ways.
     *
     * @warning Allocates.
     *
     * @param[in] _count       how many threads a phase waits for.
     * @param[in] _completion  what the last to arrive runs; none by default.
     * @throws std::system_error when its mutex or condition variable could
     *        not be made.
     */
    explicit
    DTestBarrier(
        size_type     _count,
        completion_fn _completion = completion_fn()
    )
        : m_completion(static_cast<completion_fn&&>(_completion)),
          m_barrier()
    {
        // its mutex and condition variable, or nothing
        if (!d_barrier_init(&m_barrier,
                            _count,
                            &DTestBarrier::m_run_completion,
                            this))
        {
            internal::sync_cannot_make("DTestBarrier");
        }
    }

    DTestBarrier(
        const DTestBarrier&
    ) = delete;

    DTestBarrier& operator=(
        const DTestBarrier&
    ) = delete;

    /**
     * @brief Gives back the barrier's mutex and condition variable; no
     *        thread may be waiting on it.
     */
    ~DTestBarrier()
    {
        d_barrier_destroy(&m_barrier);
    }

    /**
     * @brief Waits until the barrier's count of threads has arrived; the
     *        last to arrive runs the completion, if any, before all are let
     *        go.
     *
     * @return the phase just completed, for code of several phases.
     */
    size_type arrive_and_wait()
    {
        return d_barrier_arrive_and_wait(&m_barrier);
    }

    /**
     * @brief Lowers the count the barrier waits for, for good, without
     *        waiting: for a worker that leaves early and must not hold the
     *        others.
     */
    void arrive_and_drop()
    {
        d_barrier_arrive_and_drop(&m_barrier);

        return;
    }

    /**
     * @brief Gives how many threads a phase waits for.
     *
     * @return the count.
     */
    size_type expected() const
    {
        size_type count = 0;

        d_barrier_state(&m_barrier,
                        &count,
                        NULL,
                        NULL);

        return count;
    }

    /**
     * @brief Gives how many have arrived in this phase.
     *
     * @return the count.
     */
    size_type arrived() const
    {
        size_type arrived = 0;

        d_barrier_state(&m_barrier,
                        NULL,
                        &arrived,
                        NULL);

        return arrived;
    }

    /**
     * @brief Gives the current phase's index.
     *
     * @return the index.
     */
    size_type phase() const
    {
        size_type phase = 0;

        d_barrier_state(&m_barrier,
                        NULL,
                        NULL,
                        &phase);

        return phase;
    }

private:
    /**
     * @brief The C barrier's completion: runs this one's, if any,
     *        swallowing what it throws (a throw would strand the others).
     *        The C barrier then resets the count of arrivals, moves to the
     *        next phase and lets every waiter go.
     *
     * @param[in] _self  the barrier.
     */
    static
    void m_run_completion(
        void* _self
    )
    {
        DTestBarrier* const self = static_cast<DTestBarrier*>(_self);

        // the completion, when there is one
        if (self->m_completion)
        {
            try
            {
                self->m_completion();
            }
            catch (...)
            {
                // swallowed: a throwing completion would strand the others
            }
        }

        return;
    }

    completion_fn             m_completion;  // run by the last to arrive
    mutable struct dj_barrier m_barrier;     // the barrier, c/sync's
};


//==============================================================================
// 3.  THE GATE
//==============================================================================

// DTestGate
//   class: a gate reset by hand. Threads in wait are held until another
// thread calls open; once open, the gate stays open for every later wait
// until close is called. Unlike DTestLatch, it has two states and can be used
// again. It runs on c/sync's struct dj_gate.
//
//     DTestGate gate;
//     for (int i = 0; i < 4; ++i) {
//         group.emplace([&gate](std::size_t) {
//             gate.wait();  // all four held here
//             // ... the work, in parallel ...
//         });
//     }
//     group.start_all();
//     gate.open();  // all four let go
class DTestGate
{
public:
    /**
     * @brief Makes a closed gate.
     *
     * @throws std::system_error when its mutex or condition variable could
     *        not be made.
     */
    DTestGate()
        : m_gate()
    {
        // its mutex and condition variable, or nothing
        if (!d_gate_init(&m_gate))
        {
            internal::sync_cannot_make("DTestGate");
        }
    }

    DTestGate(
        const DTestGate&
    ) = delete;

    DTestGate& operator=(
        const DTestGate&
    ) = delete;

    /**
     * @brief Gives back the gate's mutex and condition variable; no thread
     *        may be waiting on it.
     */
    ~DTestGate()
    {
        d_gate_destroy(&m_gate);
    }

    /**
     * @brief Opens the gate and lets every waiter go.
     */
    void open()
    {
        d_gate_open(&m_gate);

        return;
    }

    /**
     * @brief Closes the gate; later waits are held until the next open.
     */
    void close()
    {
        d_gate_close(&m_gate);

        return;
    }

    /**
     * @brief Waits while the gate is closed; returns at once when it is
     *        open.
     */
    void wait()
    {
        d_gate_wait(&m_gate);

        return;
    }

    /**
     * @brief Waits while the gate is closed, for `_timeout` at most.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout.
     * @return `true` when the gate was open within it.
     */
    template<typename Rep,
             typename Period>
    bool wait_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        struct timespec deadline = {};

        // too long a wait for a deadline: no deadline
        if (!internal::sync_deadline(_timeout,
                                          &deadline))
        {
            d_gate_wait(&m_gate);

            return true;
        }

        return d_gate_timedwait(&m_gate,
                                &deadline);
    }

    /**
     * @brief Says whether the gate is open.
     *
     * @return `true` when it is.
     */
    bool is_open() const
    {
        return d_gate_is_open(&m_gate,
                              NULL);
    }

    /**
     * @brief Gives how many threads have passed the gate since it was made.
     *
     * @return the count.
     */
    std::size_t pass_count() const
    {
        std::size_t passes = 0;

        (void)d_gate_is_open(&m_gate,
                             &passes);

        return passes;
    }

private:
    mutable struct dj_gate m_gate;  // the gate, c/sync's
};


//==============================================================================
// 4.  THE RENDEZVOUS
//==============================================================================

// DTestRendezvous
//   class: where two threads meet, and pass a payload. One thread calls send,
// the other receive, and both wait until the meeting is done: a synchronous
// channel of no capacity, for testing handoffs, signals and protocols in the
// manner of CSP. Payload is the value passed; std::nullptr_t by default, for
// a rendezvous that only signals.
//   It runs on c/sync's struct dj_rendezvous, which hands a pointer. A send
// moves its value to the heap and hands that, and the receiver takes it
// from there: the sender may return as soon as it is taken, so the value
// must not live in the sender's frame.
template<typename Payload = std::nullptr_t>
class DTestRendezvous
{
public:
    using payload_type = Payload;

    /**
     * @brief Makes an empty rendezvous.
     *
     * @throws std::system_error when its mutex or condition variables could
     *        not be made.
     */
    DTestRendezvous()
        : m_rendezvous()
    {
        // its mutex and condition variables, or nothing
        if (!d_rendezvous_init(&m_rendezvous))
        {
            internal::sync_cannot_make("DTestRendezvous");
        }
    }

    DTestRendezvous(
        const DTestRendezvous&
    ) = delete;

    DTestRendezvous& operator=(
        const DTestRendezvous&
    ) = delete;

    /**
     * @brief Gives back the rendezvous's mutex and condition variables; no
     *        thread may be waiting on it.
     */
    ~DTestRendezvous()
    {
        d_rendezvous_destroy(&m_rendezvous);
    }

    /**
     * @brief Hands `_value` to a receiver, waiting until one takes it.
     *
     * @warning Allocates.
     *
     * @param[in] _value  the value, moved in.
     */
    void send(
        payload_type _value
    )
    {
        payload_type* held =
            new payload_type(static_cast<payload_type&&>(_value));

        d_rendezvous_send(&m_rendezvous,
                          held);

        return;
    }

    /**
     * @brief Waits until a value is sent, then takes it.
     *
     * @return the value.
     */
    payload_type receive()
    {
        return m_take(d_rendezvous_receive(&m_rendezvous));
    }

    /**
     * @brief Takes a value without waiting, when one was sent.
     *
     * @param[out] _out  where the value goes; may be null, which drops it.
     * @return `true` when a value was there.
     */
    bool try_receive(
        payload_type* _out
    )
    {
        void* held = NULL;

        // nothing was sent
        if (!d_rendezvous_try_receive(&m_rendezvous,
                                      &held))
        {
            return false;
        }

        // the caller wants the value
        if (_out != nullptr)
        {
            *_out = m_take(held);
        }
        else
        {
            delete static_cast<payload_type*>(held);
        }

        return true;
    }

private:
    /**
     * @brief Moves a sent value out of the heap, and frees its place.
     *
     * @param[in] _held  the value a send made.
     * @return the value.
     */
    static
    payload_type m_take(
        void* _held
    )
    {
        payload_type* const held  = static_cast<payload_type*>(_held);
        payload_type        value = static_cast<payload_type&&>(*held);

        delete held;

        return value;
    }

    struct dj_rendezvous m_rendezvous;  // the meeting point, c/sync's
};


//==============================================================================
// 5.  THE SIMULTANEOUS START
//==============================================================================

// DSimultaneousStart
//   class: a gate shaped for the pattern that rules concurrent setups: every
// thread stands at the line and goes on the signal. It also counts the
// workers at the line, so the coordinator can fire as soon as all are ready.
// It runs on c/sync's struct dj_start_line.
//
//     DSimultaneousStart start(4);
//     for (int i = 0; i < 4; ++i) {
//         group.emplace([&start](std::size_t) {
//             start.ready();  // checks in
//             start.go();     // held until the signal
//             // ... the work ...
//         });
//     }
//     group.start_all();
//     start.wait_until_ready();  // until all 4 check in
//     start.signal();            // fire
class DSimultaneousStart
{
public:
    using size_type = std::size_t;

    /**
     * @brief Makes a start for `_expected` workers.
     *
     * @param[in] _expected  how many.
     * @throws std::system_error when its mutex or condition variables could
     *        not be made.
     */
    explicit
    DSimultaneousStart(
        size_type _expected
    )
        : m_line()
    {
        // its mutex and condition variables, or nothing
        if (!d_start_line_init(&m_line,
                               _expected))
        {
            internal::sync_cannot_make("DSimultaneousStart");
        }
    }

    DSimultaneousStart(
        const DSimultaneousStart&
    ) = delete;

    DSimultaneousStart& operator=(
        const DSimultaneousStart&
    ) = delete;

    /**
     * @brief Gives back the line's mutex and condition variables; no thread
     *        may be waiting on it.
     */
    ~DSimultaneousStart()
    {
        d_start_line_destroy(&m_line);
    }

    /**
     * @brief Says, from a worker, that it has reached the line.
     */
    void ready()
    {
        d_start_line_ready(&m_line);

        return;
    }

    /**
     * @brief Holds a worker until the signal fires.
     */
    void go()
    {
        d_start_line_go(&m_line);

        return;
    }

    /**
     * @brief Does ready, then go, as one step.
     */
    void ready_and_go()
    {
        d_start_line_ready_and_go(&m_line);

        return;
    }

    /**
     * @brief Waits until every expected worker has called ready.
     */
    void wait_until_ready()
    {
        d_start_line_wait_until_ready(&m_line);

        return;
    }

    /**
     * @brief Waits as wait_until_ready does, for `_timeout` at most.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout.
     * @return `true` when every worker was ready within it.
     */
    template<typename Rep,
             typename Period>
    bool wait_until_ready_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        struct timespec deadline = {};

        // too long a wait for a deadline: no deadline
        if (!internal::sync_deadline(_timeout,
                                          &deadline))
        {
            d_start_line_wait_until_ready(&m_line);

            return true;
        }

        return d_start_line_timedwait_until_ready(&m_line,
                                                  &deadline);
    }

    /**
     * @brief Fires the signal, letting every waiting worker go.
     */
    void signal()
    {
        d_start_line_signal(&m_line);

        return;
    }

    /**
     * @brief Does wait_until_ready, then signal.
     */
    void wait_then_signal()
    {
        d_start_line_wait_then_signal(&m_line);

        return;
    }

    /**
     * @brief Gives how many workers it waits for.
     *
     * @return the count.
     */
    size_type expected() const D_NOEXCEPT
    {
        return m_line.expected;
    }

    /**
     * @brief Gives how many workers are at the line.
     *
     * @return the count.
     */
    size_type ready_count() const
    {
        return d_start_line_ready_count(&m_line,
                                        NULL);
    }

    /**
     * @brief Says whether the signal has fired.
     *
     * @return `true` when it has.
     */
    bool fired() const
    {
        bool fired = false;

        (void)d_start_line_ready_count(&m_line,
                                       &fired);

        return fired;
    }

private:
    mutable struct dj_start_line m_line;  // the line, c/sync's
};

#else  // !D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 6.  BELOW C++11
//==============================================================================
//   just enough of the surface that test code written for C++11 also builds
// under C++98: nothing blocks, and nothing is coordinated, but the counters
// still advance, to be looked at.

// DTestLatch
//   class: the latch, on one thread.
class DTestLatch
{
public:
    typedef std::size_t size_type;

    /**
     * @brief Makes a latch that opens after `_count` counts down.
     *
     * @param[in] _count  the count.
     */
    explicit
    DTestLatch(
        size_type _count
    )
        : m_remaining(_count)
    {}

    /**
     * @brief Lowers the counter by `_amount`, no lower than zero.
     *
     * @param[in] _amount  how much; 1 by default.
     */
    void count_down(
        size_type _amount = 1
    )
    {
        // no lower than zero
        if (_amount > m_remaining)
        {
            _amount = m_remaining;
        }

        m_remaining -= _amount;

        return;
    }

    /**
     * @brief Counts down by one; nothing waits.
     */
    void arrive_and_wait()
    {
        count_down(1);

        return;
    }

    /**
     * @brief Does nothing: there is no other thread to wait for.
     */
    void wait() const
    {
        return;
    }

    /**
     * @brief Says whether the latch is open.
     *
     * @return `true` when it is.
     */
    bool try_wait() const
    {
        return (m_remaining == 0);
    }

    /**
     * @brief Gives the counter.
     *
     * @return the counter.
     */
    size_type remaining() const
    {
        return m_remaining;
    }

private:
    size_type m_remaining;  // what is left to count down
};

// DTestBarrier
//   class: the barrier, on one thread.
class DTestBarrier
{
public:
    typedef std::size_t size_type;

    /**
     * @brief Makes a barrier of `_count` ways.
     *
     * @param[in] _count  how many arrivals a phase takes.
     */
    explicit
    DTestBarrier(
        size_type _count
    )
        : m_count(_count),
          m_arrived(0),
          m_phase(0)
    {}

    /**
     * @brief Counts an arrival, moving to the next phase when the phase is
     *        full; nothing waits.
     *
     * @return the phase arrived in.
     */
    size_type arrive_and_wait()
    {
        const size_type phase = m_phase;

        ++m_arrived;

        // the phase is full
        if (m_arrived == m_count)
        {
            m_arrived = 0;
            ++m_phase;
        }

        return phase;
    }

private:
    size_type m_count;    // how many a phase takes
    size_type m_arrived;  // how many have arrived
    size_type m_phase;    // the current phase
};

// DTestGate
//   class: the gate, on one thread.
class DTestGate
{
public:
    /**
     * @brief Makes a closed gate.
     */
    DTestGate()
        : m_open(false)
    {}

    /**
     * @brief Opens the gate.
     */
    void open()
    {
        m_open = true;

        return;
    }

    /**
     * @brief Closes the gate.
     */
    void close()
    {
        m_open = false;

        return;
    }

    /**
     * @brief Does nothing: there is no other thread to wait for.
     */
    void wait()
    {
        return;
    }

    /**
     * @brief Says whether the gate is open.
     *
     * @return `true` when it is.
     */
    bool is_open() const
    {
        return m_open;
    }

private:
    bool m_open;  // whether it is open
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_HPP
