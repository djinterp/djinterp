/*******************************************************************************
* djinterp [cpp][test]                                           test_thread.hpp
*
*   Exception-capturing test thread: a managed thread wrapper for the
* DTest framework that captures exceptions, records timings, and
* preserves a thread identity (numeric id, optional name) for use in
* test reporting.
*
*   The class is intentionally thin - it adds three things to a raw
* std::thread:
*
*     1. Exception capture
*        Any exception thrown by the user-supplied callable is caught
*        and stored as a std::exception_ptr.  The harness can rethrow
*        on the main thread (rethrow_if_failed) or query the message
*        (exception_what).
*
*     2. Timing
*        The thread records its start and stop time using a
*        std::chrono::steady_clock, exposing started_at(),
*        stopped_at(), and elapsed().
*
*     3. Identity
*        Each thread carries a logical id (size_type) assigned by the
*        runner and an optional human-readable name.
*
*   Everything the worker reads or writes lives in a heap block that the
* worker and the object share, so a test_thread may be moved while it runs,
* and destroyed after detach(); DTestThreadGroup keeps its threads in a deque,
* so a reference into the group holds across emplace.
*
* PORTABILITY
* -----------
*   Requires C++11 or later for <thread> and <chrono>.  On C++98/03
* the class compiles to a single-threaded stub: every operation runs
* synchronously on the calling thread and start()/join() are no-ops.
*
*   This stub mode is intentional: it lets the same test code build
* against the null_lock_policy / single-threaded path without
* preprocessor branching at the call site.
*
*
* FOLDED MODULES (2026.07)
* ------------------------
*   The SFINAE trait surface (formerly test_thread_traits.hpp) and the
* C++20 concept layer (formerly test_thread_concepts.hpp) now live in this
* header under namespace djinterp::test::traits, guarded for C++11+ and
* C++20+ respectively.  The two standalone headers are retired - include
* this header instead.  test_thread itself is unchanged and still degrades
* to the single-threaded C++98 stub.
*
* HOW TO USE
* ----------
*     test_thread t = make_test_thread(1, [] { work(); });
*
*     t.start();
*     t.join();
*     t.rethrow_if_failed();
*
* OPTIONS
* -------
*   A thread's id and optional name.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_thread.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.11.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    THREAD STATE
      ------------

II.   TEST THREAD
      -----------

III.  THREAD GROUP
      ------------

IV.   FACTORY HELPERS
      ---------------

V.    THREADSAFE-TESTABLE TRAITS      (folded: test_thread_traits.hpp)
      ----------------------------------------------------------------

VI.   THREADSAFE-TESTABLE CONCEPTS    (folded: test_thread_concepts.hpp)
      ------------------------------------------------------------------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_THREAD_HPP
#define DJINTERP_TEST_SYNC_TEST_THREAD_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/interval/closed_interval.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>    // std::size_t
#include <exception>  // std::exception_ptr, std::rethrow_exception
#include <string>     // std::string

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root
#include "../../../../cpp/meta/type_utility.hpp" // void_t
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // fixed-width integers

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <atomic>       // std::memory_order_acquire, std::atomic
    #include <chrono>       // std::chrono::steady_clock
    #include <deque>        // std::deque
    #include <functional>   // std::function
    #include <memory>       // std::make_shared, std::shared_ptr
    #include <thread>       // std::thread, std::this_thread::sleep_for
    #include <type_traits>  // std::false_type
    #include <utility>      // std::declval
    #include <vector>       // unused here
#endif

// djinterp
#include "../../../../cpp/sync/condvar.hpp" // unused here
#include "../test_common.hpp"         // unused here

// --- folded trait/concept dependencies (C++11+) ---
//   Pulled in only for the traits/concepts sections below; the C++98
// stub path needs none of them.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include "../../../../cpp/meta/type_traits.hpp"                    // void_t
    #include "../../../../cpp/container/traits/threadsafe_container_traits.hpp" // threadsafe_container_traits
    #include "../../../../cpp/container/traits/concurrency_strategy_traits.hpp" // atomic
#endif


NS_DJINTERP
NS_TEST


///////////////////////////////////////////////////////////////////////////////
///                I.   THREAD STATE                                        ///
///////////////////////////////////////////////////////////////////////////////

// DTestThreadState
//   enum: lifecycle state of a test_thread.
//
//   idle      - constructed but not yet started
//   running   - the worker function is currently executing
//   completed - the worker function returned normally
//   failed    - the worker function threw an uncaught exception
//   detached  - the std::thread was detached (no join possible)
enum class DTestThreadState
{
    idle      = 0,
    running   = 1,
    completed = 2,
    failed    = 3,
    detached  = 4
};


///////////////////////////////////////////////////////////////////////////////
///                II.  TEST THREAD                                         ///
///////////////////////////////////////////////////////////////////////////////

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// test_thread
//   class: managed thread wrapper for the DTest framework.
// Captures exceptions, records timings, and carries a
// logical id and optional name.
//
//   The worker callable receives the thread's logical id
// as its first argument:
//
//     test_thread t(0, "writer", [](std::size_t _id) {
//         // ... work ...
//     });
//     t.start();
//     t.join();
//     if (t.failed()) {
//         std::rethrow_exception(t.exception());
//     }
class test_thread
{
public:
    using clock_type    = std::chrono::steady_clock;
    using time_point    = clock_type::time_point;
    using duration_type = clock_type::duration;
    using size_type     = std::size_t;
    using worker_fn     = std::function<void(size_type)>;

    // -----------------------------------------------------------------
    //  construction
    // -----------------------------------------------------------------

    // default
    test_thread()
        : m_id(0),
          m_name(),
          m_thread(),
          m_shared(std::make_shared<shared_state>(0, worker_fn()))
    {}

    // from id, name, and worker
    test_thread(
        size_type    _id,
        std::string  _name,
        worker_fn    _worker
    )
        : m_id(_id),
          m_name(static_cast<std::string&&>(_name)),
          m_thread(),
          m_shared(std::make_shared<shared_state>(
              _id,
              static_cast<worker_fn&&>(_worker)))
    {}

    // from id and worker (anonymous)
    test_thread(
        size_type _id,
        worker_fn _worker
    )
        : m_id(_id),
          m_name(),
          m_thread(),
          m_shared(std::make_shared<shared_state>(
              _id,
              static_cast<worker_fn&&>(_worker)))
    {}

    // non-copyable: thread is non-copyable
    test_thread(
        const test_thread&
    ) = delete;
    test_thread& operator=(
        const test_thread&
    ) = delete;

    // movable, while running too: the worker writes only the shared
    // block, which the move hands over whole. The moved-from thread is
    // empty: idle, with no worker, and start() does nothing.
    test_thread(test_thread&& _other) noexcept
        : m_id(_other.m_id),
          m_name(static_cast<std::string&&>(_other.m_name)),
          m_thread(static_cast<std::thread&&>(_other.m_thread)),
          m_shared(static_cast<std::shared_ptr<shared_state>&&>(
              _other.m_shared))
    {}

    // destructor: joins if joinable, ignores exceptions
    ~test_thread()
    {
        if (m_thread.joinable())
        {
            try
            {
                m_thread.join();
            }
            catch (...)
            {
                // swallow: destructor must not throw
            }
        }
    }

    // -----------------------------------------------------------------
    //  identity
    // -----------------------------------------------------------------

    // id
    //   returns the logical thread id assigned at construction.
    size_type id() const D_NOEXCEPT
    {
        return m_id;
    }

    // name
    //   returns the human-readable thread name (may be empty).
    const std::string& name() const D_NOEXCEPT
    {
        return m_name;
    }

    // set_name
    void set_name(
        std::string _name
    )
    {
        m_name = static_cast<std::string&&>(_name);

        return;
    }

    // -----------------------------------------------------------------
    //  state
    // -----------------------------------------------------------------

    // state
    //   returns the current lifecycle state; idle for a moved-from
    // thread.
    DTestThreadState state() const D_NOEXCEPT
    {
        if (!m_shared)
        {
            return DTestThreadState::idle;
        }

        return m_shared->state.load(std::memory_order_acquire);
    }

    bool is_idle() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::idle);
    }

    bool is_running() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::running);
    }

    bool completed() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::completed);
    }

    bool failed() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::failed);
    }

    bool joinable() const D_NOEXCEPT
    {
        return m_thread.joinable();
    }

    // -----------------------------------------------------------------
    //  lifecycle
    // -----------------------------------------------------------------

    // start
    //   spawns the worker thread.  Has no effect once started (even
    // before the worker has begun), if no worker has been bound, or on
    // a moved-from thread.  The worker holds the shared block, so the
    // thread object may be moved, or destroyed after detach(), while it
    // runs.
    void start()
    {
        if ( (!m_shared)                                          ||
             (m_thread.joinable())                                ||
             (m_shared->state.load(std::memory_order_acquire) !=
              DTestThreadState::idle)                             ||
             (!m_shared->worker) )
        {
            return;
        }

        std::shared_ptr<shared_state> shared = m_shared;

        m_thread = std::thread(
            [shared]()
            {
                run_worker_(*shared);
            });

        return;
    }

    // join
    //   blocks until the worker thread completes.  Has no
    // effect if the thread is not joinable.
    void join()
    {
        if (m_thread.joinable())
        {
            m_thread.join();
        }

        return;
    }

    // detach
    //   detaches the underlying std::thread.  After detach,
    // the thread runs to completion independently and cannot
    // be joined.  State transitions to detached.
    void detach()
    {
        if (m_thread.joinable())
        {
            m_thread.detach();
            m_shared->state.store(DTestThreadState::detached,
                                  std::memory_order_release);
        }

        return;
    }

    // try_join_for
    //   attempts to join the thread within _timeout.  Returns
    // true if the thread joined, false on timeout.  When false
    // is returned the thread is still running and must be
    // joined or detached separately.
    template<typename Rep,
             typename Period>
    bool try_join_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        if (!m_thread.joinable())
        {
            return true;
        }

        // poll the state at coarse intervals; std::thread
        // lacks a native timed_join, so we approximate.
        time_point start    = clock_type::now();
        time_point deadline = start + _timeout;

        while (clock_type::now() < deadline)
        {
            DTestThreadState s = state();

            if ( (s == DTestThreadState::completed) ||
                 (s == DTestThreadState::failed) )
            {
                m_thread.join();

                return true;
            }

            d_thread_yield();
            std::this_thread::sleep_for(
                std::chrono::microseconds(100));
        }

        return false;
    }

    // -----------------------------------------------------------------
    //  exception capture
    // -----------------------------------------------------------------

    // exception
    //   returns the captured exception_ptr, or nullptr if the worker
    // has not failed (it is read only once the failed state is seen,
    // which the worker stores after it).
    std::exception_ptr exception() const D_NOEXCEPT
    {
        if (!failed())
        {
            return nullptr;
        }

        return m_shared->exception;
    }

    // exception_what
    //   returns the message of the captured exception, or
    // an empty string if none.  Convenience wrapper for
    // reporting.
    std::string exception_what() const
    {
        const std::exception_ptr captured = exception();

        if (!captured)
        {
            return std::string();
        }

        try
        {
            std::rethrow_exception(captured);
        }
        catch (const std::exception& e)
        {
            return std::string(e.what());
        }
        catch (...)
        {
            return std::string("unknown exception");
        }
    }

    // rethrow_if_failed
    //   if the worker threw, rethrows the captured
    // exception on the calling thread.  No-op if the worker
    // completed normally.
    void rethrow_if_failed() const
    {
        const std::exception_ptr captured = exception();

        if (captured)
        {
            std::rethrow_exception(captured);
        }

        return;
    }

    // -----------------------------------------------------------------
    //  timing
    // -----------------------------------------------------------------

    // started_at
    //   returns the time_point at which the worker began; the clock's
    // epoch if it has not begun.  Safe to read while it runs.
    time_point started_at() const D_NOEXCEPT
    {
        if (!m_shared)
        {
            return time_point();
        }

        return time_point(duration_type(
            m_shared->started.load(std::memory_order_acquire)));
    }

    // stopped_at
    //   returns the time_point at which the worker finished; the
    // clock's epoch if it has not finished.  Safe to read while it
    // runs.
    time_point stopped_at() const D_NOEXCEPT
    {
        if (!m_shared)
        {
            return time_point();
        }

        return time_point(duration_type(
            m_shared->stopped.load(std::memory_order_acquire)));
    }

    // elapsed
    //   returns the total wall-clock duration from start to
    // stop.  If the thread is still running, returns the
    // duration so far; zero before the worker begins.
    duration_type elapsed() const D_NOEXCEPT
    {
        const DTestThreadState s = state();

        if (s == DTestThreadState::idle)
        {
            return duration_type::zero();
        }

        // a detached worker may not have stopped yet
        if ( (s == DTestThreadState::running) ||
             ( (s == DTestThreadState::detached) &&
               (stopped_at() == time_point()) ) )
        {
            return clock_type::now() - started_at();
        }

        return stopped_at() - started_at();
    }

    // -----------------------------------------------------------------
    //  worker assignment
    // -----------------------------------------------------------------

    // set_worker
    //   replaces the worker function.  Has no effect once the thread
    // has started, or on a moved-from thread.
    void set_worker(
        worker_fn _worker
    )
    {
        if ( (m_shared)              &&
             (!m_thread.joinable())  &&
             (is_idle()) )
        {
            m_shared->worker = static_cast<worker_fn&&>(_worker);
        }

        return;
    }

private:
    // -----------------------------------------------------------------
    //  shared state
    // -----------------------------------------------------------------

    // shared_state
    //   the block the worker and the thread object share: everything
    // the worker reads or writes. The worker holds it as long as it
    // runs, so it outlives a move of the object, or the object itself
    // after detach(). The times are the clock's ticks, atomic so they
    // can be read while the worker writes them; the exception is
    // written before the failed state is stored, and read only after.
    struct shared_state
    {
        const size_type                     id;
        worker_fn                           worker;
        std::atomic<DTestThreadState>       state;
        std::exception_ptr                  exception;
        std::atomic<duration_type::rep>     started;
        std::atomic<duration_type::rep>     stopped;

        shared_state(
            size_type _id,
            worker_fn _worker
        )
            : id(_id),
              worker(static_cast<worker_fn&&>(_worker)),
              state(DTestThreadState::idle),
              exception(nullptr),
              started(0),
              stopped(0)
        {}
    };

    // -----------------------------------------------------------------
    //  worker entry point
    // -----------------------------------------------------------------

    // run_worker_
    //   internal: dispatches the worker callable, capturing
    // any exception and recording timings, all in the shared block.
    static void run_worker_(
        shared_state& _shared
    )
    {
        _shared.started.store(clock_type::now().time_since_epoch().count(),
                              std::memory_order_release);
        _shared.state.store(DTestThreadState::running,
                            std::memory_order_release);

        try
        {
            _shared.worker(_shared.id);

            _shared.stopped.store(
                clock_type::now().time_since_epoch().count(),
                std::memory_order_release);
            finish_(_shared, DTestThreadState::completed);
        }
        catch (...)
        {
            _shared.exception = std::current_exception();
            _shared.stopped.store(
                clock_type::now().time_since_epoch().count(),
                std::memory_order_release);
            finish_(_shared, DTestThreadState::failed);
        }

        return;
    }

    // finish_
    //   internal: stores the worker's last state, unless the thread was
    // detached meanwhile, which state stays.
    static void finish_(
        shared_state&    _shared,
        DTestThreadState _last
    )
    {
        DTestThreadState running = DTestThreadState::running;

        (void)_shared.state.compare_exchange_strong(
            running,
            _last,
            std::memory_order_acq_rel,
            std::memory_order_acquire);

        return;
    }

    // -----------------------------------------------------------------
    //  storage
    // -----------------------------------------------------------------

    size_type                     m_id;
    std::string                   m_name;
    std::thread                   m_thread;
    std::shared_ptr<shared_state> m_shared;
};


#else  // C++98/03 single-threaded stub


// test_thread
//   class: single-threaded stub.  All operations execute
// synchronously on the calling thread.  Provided so that
// test code targeting C++11+ can also build under C++98
// without preprocessor branches at the call site.
class test_thread
{
public:
    typedef std::size_t                            size_type;
    typedef void                                   (*worker_fn_ptr)(size_type);

    test_thread()
        : m_id(0),
          m_worker(0),
          m_state(DTestThreadState::idle),
          m_failed(false)
    {}

    test_thread(size_type     _id,
                worker_fn_ptr _worker)
        : m_id(_id),
          m_worker(_worker),
          m_state(DTestThreadState::idle),
          m_failed(false)
    {}

    size_type           id()        const { return m_id;    }
    DTestThreadState   state()     const { return m_state; }
    bool completed() const
    {
        return (m_state == DTestThreadState::completed);
    }
    bool                failed()    const { return m_failed; }
    bool                joinable()  const { return false;    }

    void start()
    {
        if (!m_worker)
        {
            return;
        }

        m_state = DTestThreadState::running;

        m_worker(m_id);

        m_state = DTestThreadState::completed;
    }

    void join() {}

private:
    size_type         m_id;
    worker_fn_ptr     m_worker;
    DTestThreadState m_state;
    bool              m_failed;
};


#endif  // C++11


///////////////////////////////////////////////////////////////////////////////
///                III. THREAD GROUP                                        ///
///////////////////////////////////////////////////////////////////////////////

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DTestThreadGroup
//   class: a group of test_threads launched and joined
// together.  The group enforces matched start/join calls
// and aggregates exception state.
//
// Usage:
//   DTestThreadGroup group;
//   for (std::size_t i = 0; i < 4; ++i)
//   {
//       group.emplace(i, [](std::size_t _id) { ... });
//   }
//   group.start_all();
//   group.join_all();
//   if (group.any_failed()) { ... }
class DTestThreadGroup
{
public:
    using size_type     = std::size_t;
    using worker_fn     = test_thread::worker_fn;
    using duration_type = test_thread::duration_type;

    // -----------------------------------------------------------------
    //  construction
    // -----------------------------------------------------------------

    DTestThreadGroup()
        : m_threads()
    {}

    DTestThreadGroup(
        const DTestThreadGroup&
    ) = delete;
    DTestThreadGroup& operator=(
        const DTestThreadGroup&
    ) = delete;

    DTestThreadGroup(
        DTestThreadGroup&&
    ) = default;
    DTestThreadGroup& operator=(
        DTestThreadGroup&&
    ) = default;

    ~DTestThreadGroup()
    {
        // best-effort join in destructor
        try
        {
            join_all();
        }
        catch (...)
        {}
    }

    // -----------------------------------------------------------------
    //  membership
    // -----------------------------------------------------------------

    // emplace
    //   constructs a new test_thread in place at the back of
    // the group with the given id, name, and worker.  The group
    // keeps its threads in a deque, so an emplace never moves the
    // threads before it: the reference returned, like every
    // reference into the group, holds until clear().
    test_thread& emplace(
        size_type   _id,
        std::string _name,
        worker_fn   _worker
    )
    {
        m_threads.emplace_back(_id,
                               static_cast<std::string&&>(_name),
                               static_cast<worker_fn&&>(_worker));

        return m_threads.back();
    }

    // emplace (anonymous)
    test_thread& emplace(
        size_type _id,
        worker_fn _worker
    )
    {
        m_threads.emplace_back(_id,
                               static_cast<worker_fn&&>(_worker));

        return m_threads.back();
    }

    // emplace (auto-id)
    //   convenience: assigns the next sequential id.
    test_thread& emplace(
        worker_fn _worker
    )
    {
        size_type next_id = m_threads.size();

        m_threads.emplace_back(next_id,
                               static_cast<worker_fn&&>(_worker));

        return m_threads.back();
    }

    // size
    size_type size() const D_NOEXCEPT
    {
        return m_threads.size();
    }

    // empty
    bool empty() const D_NOEXCEPT
    {
        return m_threads.empty();
    }

    // at
    test_thread& at(
        size_type _index
    )
    {
        return m_threads.at(_index);
    }

    const test_thread& at(
        size_type _index
    ) const
    {
        return m_threads.at(_index);
    }

    // clear
    //   joins all threads (if any) and removes them from
    // the group.
    void clear()
    {
        join_all();
        m_threads.clear();

        return;
    }

    // -----------------------------------------------------------------
    //  bulk lifecycle
    // -----------------------------------------------------------------

    // start_all
    //   starts every thread in the group.
    void start_all()
    {
        for (auto& t : m_threads)
        {
            t.start();
        }

        return;
    }

    // join_all
    //   joins every thread in the group.
    void join_all()
    {
        for (auto& t : m_threads)
        {
            t.join();
        }

        return;
    }

    // try_join_all_for
    //   attempts to join all threads within _timeout.
    // Returns true if every thread joined.  Threads that
    // did not finish are left running.
    template<typename Rep,
             typename Period>
    bool try_join_all_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        bool all_joined = true;

        for (auto& t : m_threads)
        {
            if (!t.try_join_for(_timeout))
            {
                all_joined = false;
            }
        }

        return all_joined;
    }

    // -----------------------------------------------------------------
    //  aggregate state queries
    // -----------------------------------------------------------------

    // any_failed
    //   returns true if at least one thread captured an
    // exception.
    bool any_failed() const D_NOEXCEPT
    {
        for (const auto& t : m_threads)
        {
            if (t.failed())
            {
                return true;
            }
        }

        return false;
    }

    // all_completed
    //   returns true if every thread finished without
    // exception.
    bool all_completed() const D_NOEXCEPT
    {
        for (const auto& t : m_threads)
        {
            if (!t.completed())
            {
                return false;
            }
        }

        return !m_threads.empty();
    }

    // failure_count
    //   returns the number of threads that captured
    // exceptions.
    size_type failure_count() const D_NOEXCEPT
    {
        size_type count = 0;

        for (const auto& t : m_threads)
        {
            if (t.failed())
            {
                ++count;
            }
        }

        return count;
    }

    // first_exception
    //   returns the first captured exception_ptr in id
    // order, or nullptr if none.
    std::exception_ptr first_exception() const D_NOEXCEPT
    {
        for (const auto& t : m_threads)
        {
            if (t.exception())
            {
                return t.exception();
            }
        }

        return nullptr;
    }

    // rethrow_first_failure
    //   rethrows the first captured exception, if any.
    void rethrow_first_failure() const
    {
        std::exception_ptr ep = first_exception();

        if (ep)
        {
            std::rethrow_exception(ep);
        }

        return;
    }

    // -----------------------------------------------------------------
    //  iteration
    // -----------------------------------------------------------------

    using iterator       = std::deque<test_thread>::iterator;
    using const_iterator = std::deque<test_thread>::const_iterator;

    iterator       begin()        D_NOEXCEPT { return m_threads.begin();  }
    const_iterator begin()  const D_NOEXCEPT { return m_threads.begin();  }
    iterator       end()          D_NOEXCEPT { return m_threads.end();    }
    const_iterator end()    const D_NOEXCEPT { return m_threads.end();    }
    const_iterator cbegin() const D_NOEXCEPT { return m_threads.cbegin(); }
    const_iterator cend()   const D_NOEXCEPT { return m_threads.cend();   }

private:
    std::deque<test_thread> m_threads;
};

#endif  // C++11


///////////////////////////////////////////////////////////////////////////////
///                IV.  FACTORY HELPERS                                     ///
///////////////////////////////////////////////////////////////////////////////

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// make_test_thread
//   function: convenience constructor for an anonymous
// test_thread bound to a worker callable.
template<typename Worker>
inline
test_thread make_test_thread(
    std::size_t _id,
    Worker&&    _worker
)
{
    return test_thread(_id,
                       test_thread::worker_fn(
                           static_cast<Worker&&>(_worker)));
}

// make_named_test_thread
//   function: convenience constructor for a named
// test_thread.
template<typename Worker>
inline
test_thread make_named_test_thread(
    std::size_t _id,
    std::string _name,
    Worker&&    _worker
)
{
    return test_thread(_id,
                       static_cast<std::string&&>(_name),
                       test_thread::worker_fn(
                           static_cast<Worker&&>(_worker)));
}

#endif  // C++11



///////////////////////////////////////////////////////////////////////////////
///        V.   THREADSAFE-TESTABLE TRAITS                                   ///
///             (folded from test_thread_traits.hpp; the internal            ///
///              I-IX numbering below is that module's own sub-TOC)          ///
///////////////////////////////////////////////////////////////////////////////
//   Structural SFINAE classification of threadsafe-testable types.
// Requires C++11 (void_t / declval / variadic templates); the
// single-threaded C++98 stub above intentionally carries none of it.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_TRAITS


///////////////////////////////////////////////////////////////////////////////
///                I.   RE-EXPORTED TRAITS FROM traits            ///
///////////////////////////////////////////////////////////////////////////////
//   These traits are defined canonically in
// concurrency_strategy_traits.hpp.  Bringing them into
// the test::traits namespace lets test-side code spell
// them with a short qualified name while guaranteeing
// the test classification stays in lockstep with the
// container classification.

using ::djinterp::has_concurrency_strategy_tag;
using ::djinterp::has_read_lock_method;
using ::djinterp::has_write_lock_method;
using ::djinterp::has_snapshot_method;
using ::djinterp::has_cow_state_type;
using ::djinterp::has_rcu_protected_type;
using ::djinterp::has_epoch_type;
using ::djinterp::has_hazard_domain_type;
using ::djinterp::has_atomic_load_at;


///////////////////////////////////////////////////////////////////////////////
///                II.  RE-EXPORTED TRAITS FROM djinterp                    ///
///////////////////////////////////////////////////////////////////////////////
//   These traits live at namespace djinterp (no
// `traits` sub-namespace) in threadsafe_container_traits.hpp.
// They are re-exported here under their canonical names,
// with one rename: has_mutex_type_alias is exposed as
// has_mutex_type for symmetry with the rest of this
// header's nested-alias detection family.

using ::djinterp::has_lock_policy_type;
using ::djinterp::has_atomic_size_type;
using ::djinterp::has_atomic_version_type;

// has_mutex_type
//   alias: presence-detection for a `mutex_type` nested
// alias.  Same predicate as upstream
// `has_mutex_type_alias`, exposed here under
// a shorter name.
template<typename Type>
using has_mutex_type = ::djinterp::has_mutex_type_alias<Type>;


///////////////////////////////////////////////////////////////////////////////
///                III. TEST-SPECIFIC NESTED TYPE DETECTION                 ///
///////////////////////////////////////////////////////////////////////////////
//   These probes have no upstream counterpart.

// has_thread_safety_level
//   trait: true if Type exposes a `thread_safety_level`
// nested alias.  Distinct from upstream
// `container_thread_safety_level<T>` which is a value
// extractor, not a presence probe.
template<typename Type,
         typename = void>
struct has_thread_safety_level : std::false_type
{};

template<typename Type>
struct has_thread_safety_level<Type, void_t<
    typename Type::thread_safety_level
>> : std::true_type
{};


///////////////////////////////////////////////////////////////////////////////
///                IV.  TEST-SPECIFIC LOCK INTERFACE DETECTION              ///
///////////////////////////////////////////////////////////////////////////////
//   read_lock / write_lock are aliased from upstream;
// these add try_lock and the composite.

// has_try_lock_method
//   trait: true if Type exposes try_lock() returning an
// optional / pointer guard.
template<typename Type,
         typename = void>
struct has_try_lock_method : std::false_type
{};

template<typename Type>
struct has_try_lock_method<Type, void_t<
    decltype(std::declval<Type&>().try_lock())
>> : std::true_type
{};

// has_full_lock_interface
//   trait: composite - both read_lock() and write_lock()
// are present.
template<typename Type>
struct has_full_lock_interface
{
    static D_CONSTEXPR bool value =
        ( has_read_lock_method<Type>::value &&
          has_write_lock_method<Type>::value );
};


///////////////////////////////////////////////////////////////////////////////
///                V.   TEST-SPECIFIC SNAPSHOT / COW DETECTION              ///
///////////////////////////////////////////////////////////////////////////////
//   snapshot() is aliased from upstream; this adds
// publish() and the composite.

// has_publish_method
//   trait: true if Type exposes publish(...) for COW-style
// state replacement.
template<typename Type,
         typename = void>
struct has_publish_method : std::false_type
{};

template<typename Type>
struct has_publish_method<Type, void_t<
    decltype(std::declval<Type&>().publish())
>> : std::true_type
{};

// has_cow_interface
//   trait: composite - snapshot() and publish() both
// present, indicating COW-style lifecycle.
template<typename Type>
struct has_cow_interface
{
    static D_CONSTEXPR bool value =
        ( has_snapshot_method<Type>::value &&
          has_publish_method<Type>::value );
};


///////////////////////////////////////////////////////////////////////////////
///                VI.  TEST-SPECIFIC ATOMIC INTERFACE DETECTION            ///
///////////////////////////////////////////////////////////////////////////////
//   Upstream provides has_atomic_load_at (load by index);
// these probe the unindexed atomic interface used by
// scalar atomic wrappers.

// has_atomic_load_method
//   trait: true if Type exposes load() as a const member.
template<typename Type,
         typename = void>
struct has_atomic_load_method : std::false_type
{};

template<typename Type>
struct has_atomic_load_method<Type, void_t<
    decltype(std::declval<const Type&>().load())
>> : std::true_type
{};

// has_atomic_store_method
//   trait: true if Type exposes store(value) as a mutable
// member.
template<typename Type,
         typename = void>
struct has_atomic_store_method : std::false_type
{};

template<typename Type>
struct has_atomic_store_method<Type, void_t<
    decltype(std::declval<Type&>().store(
        std::declval<typename Type::value_type>()))
>> : std::true_type
{};

// has_atomic_compare_exchange_method
//   trait: true if Type exposes
// compare_exchange_weak(expected, desired) as a mutable
// member.
template<typename Type,
         typename = void>
struct has_atomic_compare_exchange_method : std::false_type
{};

template<typename Type>
struct has_atomic_compare_exchange_method<Type, void_t<
    decltype(std::declval<Type&>().compare_exchange_weak(
        std::declval<typename Type::value_type&>(),
        std::declval<typename Type::value_type>()))
>> : std::true_type
{};

// has_atomic_interface
//   trait: composite - load() and store() both present.
template<typename Type>
struct has_atomic_interface
{
    static D_CONSTEXPR bool value =
        ( has_atomic_load_method<Type>::value &&
          has_atomic_store_method<Type>::value );
};


///////////////////////////////////////////////////////////////////////////////
///                VII. STRATEGY-LEVEL COMPOSITES                           ///
///////////////////////////////////////////////////////////////////////////////
//   Test-suite-friendly composites built on the aliased
// upstream probes plus the test-specific atomic probes.

// is_locked_testable
//   trait: true if Type appears to use lock-based
// synchronization (lock_policy_type alias OR full
// read_lock/write_lock interface).
template<typename Type>
struct is_locked_testable
{
    static D_CONSTEXPR bool value =
        ( has_lock_policy_type<Type>::value     ||
          has_full_lock_interface<Type>::value );
};

// is_cow_testable
//   trait: true if Type appears to use copy-on-write
// (cow_state_type alias OR snapshot()/publish() interface).
template<typename Type>
struct is_cow_testable
{
    static D_CONSTEXPR bool value =
        ( has_cow_state_type<Type>::value      ||
          has_cow_interface<Type>::value );
};

// is_rcu_testable
//   trait: true if Type exposes RCU markers.
template<typename Type>
struct is_rcu_testable
{
    static D_CONSTEXPR bool value =
        has_rcu_protected_type<Type>::value;
};

// is_hazard_testable
//   trait: true if Type exposes hazard-pointer markers.
template<typename Type>
struct is_hazard_testable
{
    static D_CONSTEXPR bool value =
        has_hazard_domain_type<Type>::value;
};

// is_lock_free_testable
//   trait: true if Type appears to be lock-free (atomic
// interface OR hazard / RCU strategy).
template<typename Type>
struct is_lock_free_testable
{
    static D_CONSTEXPR bool value =
        ( has_atomic_interface<Type>::value ||
          is_hazard_testable<Type>::value   ||
          is_rcu_testable<Type>::value );
};


///////////////////////////////////////////////////////////////////////////////
///                VIII. COMBINED CLASSIFICATION                            ///
///////////////////////////////////////////////////////////////////////////////

// is_threadsafe_testable
//   trait: true if Type is recognized as threadsafe under
// any supported strategy.
template<typename Type>
struct is_threadsafe_testable
{
    static D_CONSTEXPR bool value =
        ( is_locked_testable<Type>::value          ||
          is_cow_testable<Type>::value             ||
          is_rcu_testable<Type>::value             ||
          is_hazard_testable<Type>::value          ||
          has_atomic_interface<Type>::value        ||
          has_concurrency_strategy_tag<Type>::value ||
          has_thread_safety_level<Type>::value );
};

// thread_test_class
//   struct: comprehensive structural classification of a
// type for the threadsafe testing harness.  Every flag
// is independent and may be queried in isolation.
template<typename Type>
struct thread_test_class
{
    // nested type aliases
    static D_CONSTEXPR bool has_safety_level =
        has_thread_safety_level<Type>::value;
    static D_CONSTEXPR bool has_strategy_tag =
        has_concurrency_strategy_tag<Type>::value;
    static D_CONSTEXPR bool has_lock_policy =
        has_lock_policy_type<Type>::value;
    static D_CONSTEXPR bool has_mutex =
        has_mutex_type<Type>::value;
    static D_CONSTEXPR bool has_cow_state =
        has_cow_state_type<Type>::value;
    static D_CONSTEXPR bool has_rcu_protected =
        has_rcu_protected_type<Type>::value;
    static D_CONSTEXPR bool has_hazard_domain =
        has_hazard_domain_type<Type>::value;

    // lock interface
    static D_CONSTEXPR bool has_read_lock =
        has_read_lock_method<Type>::value;
    static D_CONSTEXPR bool has_write_lock =
        has_write_lock_method<Type>::value;
    static D_CONSTEXPR bool has_try_lock =
        has_try_lock_method<Type>::value;
    static D_CONSTEXPR bool has_full_lock =
        has_full_lock_interface<Type>::value;

    // cow interface
    static D_CONSTEXPR bool has_snapshot =
        has_snapshot_method<Type>::value;
    static D_CONSTEXPR bool has_publish =
        has_publish_method<Type>::value;
    static D_CONSTEXPR bool has_cow =
        has_cow_interface<Type>::value;

    // atomic interface
    static D_CONSTEXPR bool has_load =
        has_atomic_load_method<Type>::value;
    static D_CONSTEXPR bool has_store =
        has_atomic_store_method<Type>::value;
    static D_CONSTEXPR bool has_compare_exchange =
        has_atomic_compare_exchange_method<Type>::value;
    static D_CONSTEXPR bool has_atomic =
        has_atomic_interface<Type>::value;

    // strategy classification
    static D_CONSTEXPR bool is_locked =
        is_locked_testable<Type>::value;
    static D_CONSTEXPR bool is_cow =
        is_cow_testable<Type>::value;
    static D_CONSTEXPR bool is_rcu =
        is_rcu_testable<Type>::value;
    static D_CONSTEXPR bool is_hazard =
        is_hazard_testable<Type>::value;
    static D_CONSTEXPR bool is_lock_free =
        is_lock_free_testable<Type>::value;
    static D_CONSTEXPR bool is_threadsafe =
        is_threadsafe_testable<Type>::value;
};


///////////////////////////////////////////////////////////////////////////////
///                IX.  VARIABLE TEMPLATES                                  ///
///////////////////////////////////////////////////////////////////////////////

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // re-exported _v variants from traits
    using ::djinterp::has_concurrency_strategy_tag_v;
    using ::djinterp::has_read_lock_method_v;
    using ::djinterp::has_write_lock_method_v;
    using ::djinterp::has_snapshot_method_v;
    using ::djinterp::has_cow_state_type_v;
    using ::djinterp::has_rcu_protected_type_v;
    using ::djinterp::has_epoch_type_v;
    using ::djinterp::has_hazard_domain_type_v;
    using ::djinterp::has_atomic_load_at_v;

    // re-exported _v variants from djinterp
    using ::djinterp::has_lock_policy_type_v;
    using ::djinterp::has_atomic_size_type_v;
    using ::djinterp::has_atomic_version_type_v;

    // has_mutex_type_v: same predicate as upstream
    // has_mutex_type_alias_v.
    template<typename Type>
    D_CONSTEXPR bool has_mutex_type_v =
        ::djinterp::has_mutex_type_alias_v<Type>;

    // test-specific
    template<typename Type>
    D_CONSTEXPR bool has_thread_safety_level_v =
        has_thread_safety_level<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_try_lock_method_v =
        has_try_lock_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_full_lock_interface_v =
        has_full_lock_interface<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_publish_method_v =
        has_publish_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_cow_interface_v =
        has_cow_interface<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_atomic_load_method_v =
        has_atomic_load_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_atomic_store_method_v =
        has_atomic_store_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_atomic_compare_exchange_method_v =
        has_atomic_compare_exchange_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_atomic_interface_v =
        has_atomic_interface<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_locked_testable_v =
        is_locked_testable<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_cow_testable_v =
        is_cow_testable<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_rcu_testable_v =
        is_rcu_testable<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_hazard_testable_v =
        is_hazard_testable<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_lock_free_testable_v =
        is_lock_free_testable<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_threadsafe_testable_v =
        is_threadsafe_testable<Type>::value;

#endif  // variable templates

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

///////////////////////////////////////////////////////////////////////////////
///        VI.  THREADSAFE-TESTABLE CONCEPTS                                 ///
///             (folded from test_thread_concepts.hpp; C++20 concepts        ///
///              layered over the traits above)                             ///
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
///                I.   NESTED TYPE ALIAS CONCEPTS                          ///
///////////////////////////////////////////////////////////////////////////////

// safety_level_aware_type
//   concept: the type exposes a thread_safety_level alias.
template<typename Type>
concept safety_level_aware_type =
    has_thread_safety_level<Type>::value;

// strategy_tagged_type
//   concept: the type exposes a concurrency_strategy_tag.
template<typename Type>
concept strategy_tagged_type =
    has_concurrency_strategy_tag<Type>::value;

// lock_policy_aware_type
//   concept: the type exposes a lock_policy_type alias.
template<typename Type>
concept lock_policy_aware_type =
    has_lock_policy_type<Type>::value;

// mutex_aware_type
//   concept: the type exposes a mutex_type alias.
template<typename Type>
concept mutex_aware_type =
    has_mutex_type<Type>::value;

// cow_state_aware_type
//   concept: the type exposes a cow_state_type alias.
template<typename Type>
concept cow_state_aware_type =
    has_cow_state_type<Type>::value;

// rcu_protected_aware_type
//   concept: the type exposes an rcu_protected_type alias.
template<typename Type>
concept rcu_protected_aware_type =
    has_rcu_protected_type<Type>::value;

// hazard_domain_aware_type
//   concept: the type exposes a hazard_domain_type alias.
template<typename Type>
concept hazard_domain_aware_type =
    has_hazard_domain_type<Type>::value;


///////////////////////////////////////////////////////////////////////////////
///                II.  LOCK INTERFACE CONCEPTS                             ///
///////////////////////////////////////////////////////////////////////////////

// read_lockable_type
//   concept: the type exposes read_lock() as a const member.
template<typename Type>
concept read_lockable_type =
    has_read_lock_method<Type>::value;

// write_lockable_type
//   concept: the type exposes write_lock() as a mutable member.
template<typename Type>
concept write_lockable_type =
    has_write_lock_method<Type>::value;

// try_lockable_type
//   concept: the type exposes try_lock().
template<typename Type>
concept try_lockable_type =
    has_try_lock_method<Type>::value;

// fully_lockable_type
//   concept: the type exposes both read_lock() and
// write_lock() - full reader/writer interface.
template<typename Type>
concept fully_lockable_type =
    has_full_lock_interface<Type>::value;


///////////////////////////////////////////////////////////////////////////////
///                III. SNAPSHOT / COW CONCEPTS                             ///
///////////////////////////////////////////////////////////////////////////////

// snapshottable_type
//   concept: the type exposes snapshot().
template<typename Type>
concept snapshottable_type =
    has_snapshot_method<Type>::value;

// publishable_type
//   concept: the type exposes publish().
template<typename Type>
concept publishable_type =
    has_publish_method<Type>::value;

// cow_capable_type
//   concept: the type exposes the full COW interface.
template<typename Type>
concept cow_capable_type =
    has_cow_interface<Type>::value;


///////////////////////////////////////////////////////////////////////////////
///                IV.  ATOMIC INTERFACE CONCEPTS                           ///
///////////////////////////////////////////////////////////////////////////////

// atomic_loadable_type
//   concept: the type exposes load().
template<typename Type>
concept atomic_loadable_type =
    has_atomic_load_method<Type>::value;

// atomic_storable_type
//   concept: the type exposes store(value).
template<typename Type>
concept atomic_storable_type =
    has_atomic_store_method<Type>::value;

// atomic_cas_type
//   concept: the type exposes compare_exchange_weak.
template<typename Type>
concept atomic_cas_type =
    has_atomic_compare_exchange_method<Type>::value;

// atomic_capable_type
//   concept: the type exposes the full atomic interface
// (load + store).
template<typename Type>
concept atomic_capable_type =
    has_atomic_interface<Type>::value;


///////////////////////////////////////////////////////////////////////////////
///                V.   STRATEGY CLASSIFICATION CONCEPTS                    ///
///////////////////////////////////////////////////////////////////////////////

// locked_testable_type
//   concept: the type uses lock-based synchronization.
template<typename Type>
concept locked_testable_type =
    is_locked_testable<Type>::value;

// cow_testable_type
//   concept: the type uses copy-on-write synchronization.
template<typename Type>
concept cow_testable_type =
    is_cow_testable<Type>::value;

// rcu_testable_type
//   concept: the type uses RCU / epoch-based reclamation.
template<typename Type>
concept rcu_testable_type =
    is_rcu_testable<Type>::value;

// hazard_testable_type
//   concept: the type uses hazard-pointer protection.
template<typename Type>
concept hazard_testable_type =
    is_hazard_testable<Type>::value;

// lock_free_testable_type
//   concept: the type appears lock-free (atomic OR hazard
// OR RCU).
template<typename Type>
concept lock_free_testable_type =
    is_lock_free_testable<Type>::value;


///////////////////////////////////////////////////////////////////////////////
///                VI.  AGGREGATE PROFILE CONCEPTS                          ///
///////////////////////////////////////////////////////////////////////////////

// threadsafe_testable_type
//   concept: shorthand for any type recognized as
// threadsafe by the trait system.
template<typename Type>
concept threadsafe_testable_type =
    is_threadsafe_testable<Type>::value;

// classified_thread_test_type
//   concept: shorthand for any type recognized by
// thread_test_class as threadsafe.
template<typename Type>
concept classified_thread_test_type =
    thread_test_class<Type>::is_threadsafe;

// fully_described_threadsafe_type
//   concept: a thread-safe type that exposes both type
// aliases AND a method-level interface - the richest
// classification suitable for full-spectrum tests.
template<typename Type>
concept fully_described_threadsafe_type =
    threadsafe_testable_type<Type>          &&
    ( safety_level_aware_type<Type>         ||
      strategy_tagged_type<Type> )          &&
    ( fully_lockable_type<Type>             ||
      cow_capable_type<Type>                ||
      atomic_capable_type<Type> );

// race_testable_type
//   concept: a type that can meaningfully be subjected to
// race-probing - exposes either a reader/writer interface
// or atomic loads.
template<typename Type>
concept race_testable_type =
    fully_lockable_type<Type> ||
    snapshottable_type<Type>  ||
    atomic_loadable_type<Type>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // traits

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER  (folded traits + concepts)


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_SYNC_TEST_THREAD_HPP
