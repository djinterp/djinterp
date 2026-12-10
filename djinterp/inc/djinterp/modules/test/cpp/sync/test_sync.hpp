/*******************************************************************************
* djinterp [cpp][test.sync]                                        test_sync.hpp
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
*   They need C++11, and are built on DPortableCondvar (condvar.hpp). Below
* C++11, DTestLatch, DTestBarrier and DTestGate shrink to stubs on one
* thread: the counters still advance, but nothing blocks, as there is no
* other thread to wait for.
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
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_sync.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.11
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
    #include <chrono>      // std::chrono::duration
    #include <functional>  // std::function
    #include <mutex>       // std::mutex, std::unique_lock, std::lock_guard
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"       // framework root
#include "../../../../cpp/sync/condvar.hpp"  // DPortableCondvar
#include "../../../../cpp/sync/lock_policy.hpp"  // DExclusiveLockPolicy


NS_DJINTERP
NS_TEST


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// the foundation's primitives this module waits with, named in this
// namespace
using djinterp::DPortableCondvar;
using djinterp::DExclusiveLockPolicy;


//==============================================================================
// 1.  THE LATCH
//==============================================================================

// DTestLatch
//   class: a countdown latch, of one use. Threads call count_down to lower
// the counter; threads in wait are let go when it reaches zero. Once it does,
// the latch stays open, and every later wait returns at once. It is the
// starting gun turned round: instead of starting threads, it lets a
// coordinator wait for N workers to finish a step of setup.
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
     */
    explicit
    DTestLatch(
        size_type _count
    )
        : m_initial(_count),
          m_remaining(_count),
          m_arrival_count(0),
          m_mutex(),
          m_cv()
    {}

    DTestLatch(
        const DTestLatch&
    ) = delete;
    DTestLatch& operator=(
        const DTestLatch&
    ) = delete;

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
        std::unique_lock<std::mutex> lock(m_mutex);

        // no lower than zero
        if (_amount > m_remaining)
        {
            _amount = m_remaining;
        }

        m_remaining     -= _amount;
        m_arrival_count += _amount;

        // it opened
        if (m_remaining == 0)
        {
            lock.unlock();
            m_cv.notify_all();
        }

        return;
    }

    /**
     * @brief Counts down by one and waits, as one step, until the latch
     *        opens.
     */
    void arrive_and_wait()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        // not open yet: this arrival counts
        if (m_remaining > 0)
        {
            --m_remaining;
            ++m_arrival_count;

            // this arrival opened it
            if (m_remaining == 0)
            {
                lock.unlock();
                m_cv.notify_all();

                return;
            }
        }

        m_cv.wait(lock,
                  [this]()
                  {
                      return (m_remaining == 0);
                  });

        return;
    }

    /**
     * @brief Waits until the latch opens; returns at once when it is open.
     */
    void wait() const
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        m_cv.wait(lock,
                  [this]()
                  {
                      return (m_remaining == 0);
                  });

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
        std::unique_lock<std::mutex> lock(m_mutex);

        return m_cv.wait_for(lock,
                             _timeout,
                             [this]()
                             {
                                 return (m_remaining == 0);
                             });
    }

    /**
     * @brief Says, without waiting, whether the latch is open.
     *
     * @return `true` when it is.
     */
    bool try_wait() const
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        return (m_remaining == 0);
    }

    /**
     * @brief Gives the counter, which may change as soon as this returns.
     *
     * @return the counter.
     */
    size_type remaining() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_remaining;
    }

    /**
     * @brief Gives how much has been counted down in all.
     *
     * @return the total.
     */
    size_type arrival_count() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_arrival_count;
    }

    /**
     * @brief Gives the count the latch was made with.
     *
     * @return the count.
     */
    size_type initial_count() const D_NOEXCEPT
    {
        return m_initial;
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
    size_type          m_initial;        // the count it was made with
    size_type          m_remaining;      // what is left to count down
    size_type          m_arrival_count;  // what has been counted down
    mutable std::mutex m_mutex;          // guards the counts
    mutable DPortableCondvar<DExclusiveLockPolicy> m_cv;  // the waiters
};


//==============================================================================
// 2.  THE BARRIER
//==============================================================================

// DTestBarrier
//   class: a barrier of N ways, used again and again. Each thread that
// arrives calls arrive_and_wait; when N have arrived, all are let go and the
// barrier resets for the next phase. A completion callable, if given, is run
// by the last thread to arrive before any is let go: the classic place to
// reset shared state between phases.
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
     */
    explicit
    DTestBarrier(
        size_type     _count,
        completion_fn _completion = completion_fn()
    )
        : m_count(_count),
          m_arrived(0),
          m_phase(0),
          m_completion(static_cast<completion_fn&&>(_completion)),
          m_mutex(),
          m_cv()
    {}

    DTestBarrier(
        const DTestBarrier&
    ) = delete;
    DTestBarrier& operator=(
        const DTestBarrier&
    ) = delete;

    /**
     * @brief Waits until the barrier's count of threads has arrived; the
     *        last to arrive runs the completion, if any, before all are let
     *        go.
     *
     * @return the phase just completed, for code of several phases.
     */
    size_type arrive_and_wait()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        const size_type              my_phase = m_phase;

        ++m_arrived;

        // the last to arrive completes the phase and lets the rest go
        if (m_arrived == m_count)
        {
            m_complete_phase(lock);

            return my_phase;
        }

        m_cv.wait(lock,
                  [this, my_phase]()
                  {
                      return (m_phase != my_phase);
                  });

        return my_phase;
    }

    /**
     * @brief Lowers the count the barrier waits for, for good, without
     *        waiting: for a worker that leaves early and must not hold the
     *        others.
     */
    void arrive_and_drop()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        // one fewer to wait for
        if (m_count > 0)
        {
            --m_count;
        }

        // leaving completes the phase: the others are let go
        if ( (m_arrived >= m_count) &&
             (m_count > 0) )
        {
            m_complete_phase(lock);
        }

        return;
    }

    /**
     * @brief Gives how many threads a phase waits for.
     *
     * @return the count.
     */
    size_type expected() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_count;
    }

    /**
     * @brief Gives how many have arrived in this phase.
     *
     * @return the count.
     */
    size_type arrived() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_arrived;
    }

    /**
     * @brief Gives the current phase's index.
     *
     * @return the index.
     */
    size_type phase() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_phase;
    }

private:
    /**
     * @brief Completes the phase: runs the completion, if any, swallowing
     *        what it throws (a throw would strand the others), resets the
     *        count of arrivals, moves to the next phase and lets every
     *        waiter go.
     *
     * @param[in,out] _lock  the barrier's lock, held; unlocked on return.
     */
    void m_complete_phase(
        std::unique_lock<std::mutex>& _lock
    )
    {
        // the completion, when there is one
        if (m_completion)
        {
            try
            {
                m_completion();
            }
            catch (...)
            {
                // swallowed: a throwing completion would strand the others
            }
        }

        m_arrived = 0;
        ++m_phase;

        _lock.unlock();
        m_cv.notify_all();

        return;
    }

    size_type          m_count;       // how many a phase waits for
    size_type          m_arrived;     // how many have arrived
    size_type          m_phase;       // the current phase
    completion_fn      m_completion;  // run by the last to arrive
    mutable std::mutex m_mutex;       // guards the counts
    mutable DPortableCondvar<DExclusiveLockPolicy> m_cv;  // the waiters
};


//==============================================================================
// 3.  THE GATE
//==============================================================================

// DTestGate
//   class: a gate reset by hand. Threads in wait are held until another
// thread calls open; once open, the gate stays open for every later wait
// until close is called. Unlike DTestLatch, it has two states and can be used
// again.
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
     */
    DTestGate()
        : m_open(false),
          m_pass_count(0),
          m_mutex(),
          m_cv()
    {}

    DTestGate(
        const DTestGate&
    ) = delete;
    DTestGate& operator=(
        const DTestGate&
    ) = delete;

    /**
     * @brief Opens the gate and lets every waiter go.
     */
    void open()
    {
        // opened under the lock
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            m_open = true;
        }

        m_cv.notify_all();

        return;
    }

    /**
     * @brief Closes the gate; later waits are held until the next open.
     */
    void close()
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        m_open = false;

        return;
    }

    /**
     * @brief Waits while the gate is closed; returns at once when it is
     *        open.
     */
    void wait()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        m_cv.wait(lock,
                  [this]()
                  {
                      return m_open;
                  });

        ++m_pass_count;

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
        std::unique_lock<std::mutex> lock(m_mutex);
        const bool                   opened = m_cv.wait_for(lock,
                                                            _timeout,
                                                            [this]()
                                                            {
                                                                return m_open;
                                                            });

        // it passed
        if (opened)
        {
            ++m_pass_count;
        }

        return opened;
    }

    /**
     * @brief Says whether the gate is open.
     *
     * @return `true` when it is.
     */
    bool is_open() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_open;
    }

    /**
     * @brief Gives how many threads have passed the gate since it was made.
     *
     * @return the count.
     */
    std::size_t pass_count() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_pass_count;
    }

private:
    bool               m_open;        // whether it is open
    std::size_t        m_pass_count;  // the threads that passed
    mutable std::mutex m_mutex;       // guards the state
    mutable DPortableCondvar<DExclusiveLockPolicy> m_cv;  // the waiters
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
template<typename Payload = std::nullptr_t>
class DTestRendezvous
{
public:
    using payload_type = Payload;

    /**
     * @brief Makes an empty rendezvous.
     */
    DTestRendezvous()
        : m_value(),
          m_has_value(false),
          m_value_consumed(false),
          m_mutex(),
          m_cv_send(),
          m_cv_recv()
    {}

    DTestRendezvous(
        const DTestRendezvous&
    ) = delete;
    DTestRendezvous& operator=(
        const DTestRendezvous&
    ) = delete;

    /**
     * @brief Hands `_value` to a receiver, waiting until one takes it.
     *
     * @param[in] _value  the value, moved in.
     */
    void send(
        payload_type _value
    )
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        // until the last value, if any, was taken
        m_cv_send.wait(lock,
                       [this]()
                       {
                           return !m_has_value;
                       });

        m_value          = static_cast<payload_type&&>(_value);
        m_has_value      = true;
        m_value_consumed = false;

        // wake one receiver
        m_cv_recv.notify_one();

        // until the receiver takes it
        m_cv_send.wait(lock,
                       [this]()
                       {
                           return m_value_consumed;
                       });

        return;
    }

    /**
     * @brief Waits until a value is sent, then takes it.
     *
     * @return the value.
     */
    payload_type receive()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        m_cv_recv.wait(lock,
                       [this]()
                       {
                           return m_has_value;
                       });

        payload_type value = static_cast<payload_type&&>(m_value);

        m_has_value      = false;
        m_value_consumed = true;

        // wake the sender, and any other senders queued
        m_cv_send.notify_all();

        return value;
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
        std::lock_guard<std::mutex> lock(m_mutex);

        // nothing was sent
        if (!m_has_value)
        {
            return false;
        }

        // the caller wants the value
        if (_out != nullptr)
        {
            *_out = static_cast<payload_type&&>(m_value);
        }

        m_has_value      = false;
        m_value_consumed = true;

        m_cv_send.notify_all();

        return true;
    }

private:
    payload_type       m_value;           // the value in hand
    bool               m_has_value;       // whether one is in hand
    bool               m_value_consumed;  // whether it was taken
    mutable std::mutex m_mutex;           // guards the state
    DPortableCondvar<DExclusiveLockPolicy> m_cv_send;  // senders wait here
    DPortableCondvar<DExclusiveLockPolicy> m_cv_recv;  // receivers here
};


//==============================================================================
// 5.  THE SIMULTANEOUS START
//==============================================================================

// DSimultaneousStart
//   class: a gate shaped for the pattern that rules concurrent setups: every
// thread stands at the line and goes on the signal. It also counts the
// workers at the line, so the coordinator can fire as soon as all are ready.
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
     */
    explicit
    DSimultaneousStart(
        size_type _expected
    )
        : m_expected(_expected),
          m_ready_count(0),
          m_signaled(false),
          m_mutex(),
          m_cv_ready(),
          m_cv_go()
    {}

    DSimultaneousStart(
        const DSimultaneousStart&
    ) = delete;
    DSimultaneousStart& operator=(
        const DSimultaneousStart&
    ) = delete;

    /**
     * @brief Says, from a worker, that it has reached the line.
     */
    void ready()
    {
        // counted under the lock
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            ++m_ready_count;
        }

        m_cv_ready.notify_all();

        return;
    }

    /**
     * @brief Holds a worker until the signal fires.
     */
    void go()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        m_cv_go.wait(lock,
                     [this]()
                     {
                         return m_signaled;
                     });

        return;
    }

    /**
     * @brief Does ready, then go, as one step.
     */
    void ready_and_go()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        ++m_ready_count;

        m_cv_ready.notify_all();

        m_cv_go.wait(lock,
                     [this]()
                     {
                         return m_signaled;
                     });

        return;
    }

    /**
     * @brief Waits until every expected worker has called ready.
     */
    void wait_until_ready()
    {
        std::unique_lock<std::mutex> lock(m_mutex);

        m_cv_ready.wait(lock,
                        [this]()
                        {
                            return (m_ready_count >= m_expected);
                        });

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
        std::unique_lock<std::mutex> lock(m_mutex);

        return m_cv_ready.wait_for(lock,
                                   _timeout,
                                   [this]()
                                   {
                                       return (m_ready_count >= m_expected);
                                   });
    }

    /**
     * @brief Fires the signal, letting every waiting worker go.
     */
    void signal()
    {
        // fired under the lock
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            m_signaled = true;
        }

        m_cv_go.notify_all();

        return;
    }

    /**
     * @brief Does wait_until_ready, then signal.
     */
    void wait_then_signal()
    {
        wait_until_ready();
        signal();

        return;
    }

    /**
     * @brief Gives how many workers it waits for.
     *
     * @return the count.
     */
    size_type expected() const D_NOEXCEPT
    {
        return m_expected;
    }

    /**
     * @brief Gives how many workers are at the line.
     *
     * @return the count.
     */
    size_type ready_count() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_ready_count;
    }

    /**
     * @brief Says whether the signal has fired.
     *
     * @return `true` when it has.
     */
    bool fired() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return m_signaled;
    }

private:
    size_type          m_expected;     // the workers it waits for
    size_type          m_ready_count;  // those at the line
    bool               m_signaled;     // whether it fired
    mutable std::mutex m_mutex;        // guards the state
    DPortableCondvar<DExclusiveLockPolicy> m_cv_ready;  // the coordinator
    DPortableCondvar<DExclusiveLockPolicy> m_cv_go;     // the workers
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
