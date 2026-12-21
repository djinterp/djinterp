/*******************************************************************************
* djinterp [test.sync]                                           test_thread.hpp
*
* DTest's test thread: a managed thread that captures exceptions.
*   A thread wrapper for the DTest framework that captures exceptions, records
* times, and keeps a thread's identity (an id, and a name if wanted) for test
* reports. It is thin on purpose, and adds three things to a raw thread.
* Capturing exceptions: an exception thrown by the callable the caller gives
* is caught and kept as a std::exception_ptr, which the harness can throw
* again on the main thread (rethrow_if_failed) or ask the message of
* (exception_what). Times: the thread records its start and its stop, and
* gives started_at, stopped_at and elapsed on std::chrono::steady_clock.
* Identity: each thread carries a logical id (size_type) that the runner
* assigns, and a name, readable by people, if wanted.
*
*   It runs on its C face, test_thread.h's struct dj_test_thread, which
* makes the thread, records the times and the state, and joins. The C
* worker it is given catches what the C++ worker throws, keeps it, and
* fails the C thread, C's form of an exception; the times are d_clock_ns's,
* moved onto the steady clock by an offset taken at the start. What the
* running thread reads or writes lives in the C thread's counted block and
* in a block of the C++'s that the running thread holds, so a DTestThread
* may be moved while it runs, and destroyed after detach; DTestThreadGroup
* keeps its threads in a deque, so a reference into the group holds across
* emplace. It needs djinterp_c_test_sync, the C face's library.
*
*   It needs C++11, for <thread> and <chrono>. Below it, the class compiles
* to a stub on one thread: each operation runs at once on the calling
* thread, and start and join do nothing. The stub is on purpose: it lets the
* same test code build against DNullLockPolicy, the path on one thread,
* with no branching of the preprocessor where it is called.
*
*   The traits and the concepts. The surface of SFINAE traits (once
* test_thread_traits.hpp) and the layer of C++20 concepts (once
* test_thread_concepts.hpp) live in this header, in djinterp::test::traits,
* from C++11 and from C++20; the two headers of their own are retired.
* DTestThread itself still shrinks to the stub on one thread below C++11.
*
* HOW TO USE
* ----------
*     DTestThread t = make_test_thread(1, [] { work(); });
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
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_thread.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STATE
    ---------
2.  THE THREAD
    ----------
3.  THE GROUP
    ---------
4.  THE FACTORIES
    -------------
5.  THE TRAITS
    ----------
    1.  From concurrency_strategy_traits
    2.  From threadsafe_container_traits
    3.  Nested types
    4.  The lock interface
    5.  Snapshots and copy on write
    6.  The atomic interface
    7.  The strategies
    8.  The classification
    9.  The variable templates
6.  THE CONCEPTS
    ------------
    1.  Nested types
    2.  The lock interface
    3.  Snapshots and copy on write
    4.  The atomic interface
    5.  The strategies
    6.  The profiles
*/

#ifndef DJINTERP_TEST_SYNC_TEST_THREAD_HPP
#define DJINTERP_TEST_SYNC_TEST_THREAD_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the closed_interval.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>    // std::size_t
#include <exception>  // std::exception_ptr, std::rethrow_exception
#include <string>     // std::string
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <atomic>        // std::atomic, for the sync headers over this
    #include <chrono>        // std::chrono::steady_clock
    #include <deque>         // std::deque
    #include <functional>    // std::function
    #include <memory>        // std::shared_ptr, std::make_shared
    #include <new>           // std::bad_alloc
    #include <system_error>  // std::system_error, std::make_error_code
    #include <thread>        // std::thread, for the sync headers over this
    #include <type_traits>   // std::false_type, std::true_type
    #include <utility>       // std::declval
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"            // framework root
#include "../../../../cpp/meta/type_utility.hpp"  // void_t
#include "../../../../cpp/sync/condvar.hpp"       // d_thread_yield
#include "../../../../c/util/timer/timer.h"       // d_clock_ns
#include "../../c/sync/test_thread.h"             // dj_test_thread
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include "../../../../cpp/container/traits/threadsafe_container_traits.hpp"  // has_lock_policy_type
    #include "../../../../cpp/container/traits/concurrency_strategy_traits.hpp"  // has_read_lock_method
#endif


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE STATE
//==============================================================================

// DTestThreadState
//   enum: where a DTestThread is in its life.
enum class DTestThreadState
{
    idle      = 0,  // made, not yet started
    running   = 1,  // the worker is running
    completed = 2,  // the worker returned normally
    failed    = 3,  // the worker threw, and nothing caught it
    detached  = 4   // the std::thread was detached; no join is possible
};


//==============================================================================
// 2.  THE THREAD
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DTestThread
//   class: a managed thread for the DTest framework. It captures exceptions,
// records times, and carries a logical id and, if wanted, a name. The worker
// takes the thread's logical id as its first argument:
//
//     DTestThread t(0, "writer", [](std::size_t _id) {
//         // ... work ...
//     });
//     t.start();
//     t.join();
//     if (t.failed()) {
//         std::rethrow_exception(t.exception());
//     }
class DTestThread
{
public:
    using clock_type    = std::chrono::steady_clock;
    using time_point    = clock_type::time_point;
    using duration_type = clock_type::duration;
    using size_type     = std::size_t;
    using worker_fn     = std::function<void(size_type)>;

private:
    // DWork
    //   struct: what the C thread cannot hold for C++: the worker and the
    // exception it threw. The running thread holds it, by a std::shared_ptr
    // of its own, as long as it runs, so it outlives a move of the object, or
    // the object itself after detach. The exception is written before the C
    // thread stores the failed state, and read only after it is seen.
    struct DWork
    {
        /**
         * @brief Makes the work of thread `_id`, with nothing thrown yet.
         *
         * @param[in] _id      the thread's id.
         * @param[in] _worker  its worker, moved in.
         */
        DWork(
            size_type _id,
            worker_fn _worker
        )
            : id(_id),
              worker(static_cast<worker_fn&&>(_worker)),
              exception(nullptr)
        {}

        const size_type    id;         // the thread's id
        worker_fn          worker;     // what it runs
        std::exception_ptr exception;  // what it threw
    };

public:
    /**
     * @brief Makes an idle thread of id 0 with no worker.
     *
     * @warning Allocates.
     */
    DTestThread()
        : m_id(0),
          m_name(),
          m_work(std::make_shared<DWork>(0,
                                         worker_fn())),
          m_thread(),
          m_offset_ns(0)
    {
        m_clear();
    }

    /**
     * @brief Makes an idle, named thread.
     *
     * @warning Allocates.
     *
     * @param[in] _id      its id.
     * @param[in] _name    its name.
     * @param[in] _worker  its worker, moved in.
     */
    DTestThread(
        size_type   _id,
        std::string _name,
        worker_fn   _worker
    )
        : m_id(_id),
          m_name(static_cast<std::string&&>(_name)),
          m_work(std::make_shared<DWork>(
              _id,
              static_cast<worker_fn&&>(_worker))),
          m_thread(),
          m_offset_ns(0)
    {
        m_clear();
    }

    /**
     * @brief Makes an idle thread with no name.
     *
     * @warning Allocates.
     *
     * @param[in] _id      its id.
     * @param[in] _worker  its worker, moved in.
     */
    DTestThread(
        size_type _id,
        worker_fn _worker
    )
        : m_id(_id),
          m_name(),
          m_work(std::make_shared<DWork>(
              _id,
              static_cast<worker_fn&&>(_worker))),
          m_thread(),
          m_offset_ns(0)
    {
        m_clear();
    }

    DTestThread(
        const DTestThread&
    ) = delete;
    DTestThread& operator=(
        const DTestThread&
    ) = delete;

    /**
     * @brief Takes `_other` over, while it runs too: the running thread
     *        writes only the C thread's counted block and the work, which
     *        the move hands over whole.
     *
     * @param[in,out] _other  the thread; left empty: idle, with no worker,
     *                        so its start does nothing.
     */
    DTestThread(
        DTestThread&& _other
    ) noexcept
        : m_id(_other.m_id),
          m_name(static_cast<std::string&&>(_other.m_name)),
          m_work(static_cast<std::shared_ptr<DWork>&&>(_other.m_work)),
          m_thread(_other.m_thread),
          m_offset_ns(_other.m_offset_ns)
    {
        _other.m_clear();
    }

    /**
     * @brief Joins the thread when it is joinable, then lets go of the C
     *        thread; a detached one runs on to its end.
     */
    ~DTestThread()
    {
        (void)d_test_thread_join(&m_thread);
        d_test_thread_destroy(&m_thread);
    }

    /**
     * @brief Gives the logical id it was made with.
     *
     * @return the id.
     */
    size_type id() const D_NOEXCEPT
    {
        return m_id;
    }

    /**
     * @brief Gives its name, readable by people; it may be empty.
     *
     * @return the name.
     */
    const std::string& name() const D_NOEXCEPT
    {
        return m_name;
    }

    /**
     * @brief Sets its name.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the name, moved in.
     */
    void set_name(
        std::string _name
    )
    {
        m_name = static_cast<std::string&&>(_name);

        return;
    }

    /**
     * @brief Gives where it is in its life: the C thread's state.
     *
     * @return the state; idle for a thread moved from.
     */
    DTestThreadState state() const D_NOEXCEPT
    {
        return static_cast<DTestThreadState>(d_test_thread_state(&m_thread));
    }

    /**
     * @brief Says whether it is idle.
     *
     * @return `true` when it is.
     */
    bool is_idle() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::idle);
    }

    /**
     * @brief Says whether its worker is running.
     *
     * @return `true` when it is.
     */
    bool is_running() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::running);
    }

    /**
     * @brief Says whether its worker returned normally.
     *
     * @return `true` when it did.
     */
    bool completed() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::completed);
    }

    /**
     * @brief Says whether its worker threw.
     *
     * @return `true` when it did.
     */
    bool failed() const D_NOEXCEPT
    {
        return (state() == DTestThreadState::failed);
    }

    /**
     * @brief Says whether it can be joined.
     *
     * @return `true` when it can.
     */
    bool joinable() const D_NOEXCEPT
    {
        return d_test_thread_joinable(&m_thread);
    }

    /**
     * @brief Makes the worker's thread, on the C thread beneath. It does
     *        nothing once started, with no worker, or on a thread moved from.
     *
     * @warning Allocates.
     *
     * @throws std::bad_alloc when the C thread's block could not be had;
     *         std::system_error when no thread could be made. The thread
     *         stays idle then.
     *
     * The running thread holds the work, so the thread object may be moved,
     * or destroyed after detach, while it runs.
     */
    void start()
    {
        // moved from, started already, or nothing to run
        if ( (!m_work)                  ||
             (m_thread.shared != NULL)  ||
             (!m_work->worker) )
        {
            return;
        }

        // the running thread's own hold on the work, which it lets go of
        std::shared_ptr<DWork>* const held =
            new std::shared_ptr<DWork>(m_work);

        // no block for the C thread
        if (!d_test_thread_init(&m_thread,
                                m_id,
                                NULL,
                                &m_run_worker,
                                held))
        {
            delete held;
            m_clear();

            throw std::bad_alloc();
        }

        m_offset_ns = m_steady_ns() -
                      static_cast<long long>(d_clock_ns());

        // no thread could be made: idle again, and the hold given back
        if (!d_test_thread_start(&m_thread))
        {
            delete held;
            d_test_thread_destroy(&m_thread);
            m_clear();

            throw std::system_error(
                std::make_error_code(
                    std::errc::resource_unavailable_try_again),
                "DTestThread: no thread could be made");
        }

        return;
    }

    /**
     * @brief Waits until the worker's thread finishes; does nothing when it
     *        cannot be joined.
     */
    void join()
    {
        (void)d_test_thread_join(&m_thread);

        return;
    }

    /**
     * @brief Detaches the thread beneath: it runs to the end on its own and
     *        cannot be joined. The state becomes detached.
     */
    void detach()
    {
        (void)d_test_thread_detach(&m_thread);

        return;
    }

    /**
     * @brief Tries to join the thread within `_timeout`, waiting on the C
     *        thread's gate, which opens when the worker ends.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout; one of no time, or less, waits no
     *                      time at all.
     * @return `true` when it joined (or there was nothing to join); `false`
     *         on the timeout, the thread still running, to be joined or
     *         detached apart.
     */
    template<typename Rep,
             typename Period>
    bool try_join_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        const long long ns = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                _timeout).count());

        // nothing to join
        if (!joinable())
        {
            return true;
        }

        // no time to wait: joined only if the worker has already ended (the
        // C call's 0 would wait for ever)
        if (ns <= 0)
        {
            return ( (is_ended()) &&
                     (d_test_thread_join(&m_thread)) );
        }

        return d_test_thread_try_join_for(&m_thread,
                                          static_cast<uint64_t>(ns));
    }

    /**
     * @brief Gives the exception captured.
     *
     * @return the exception_ptr; null when the worker has not failed (it is
     *         read only once the failed state is seen, which the C thread
     *         stores after the worker returns).
     */
    std::exception_ptr exception() const D_NOEXCEPT
    {
        // it has not failed, or is moved from
        if ( (!failed()) ||
             (!m_work) )
        {
            return nullptr;
        }

        return m_work->exception;
    }

    /**
     * @brief Gives the message of the exception captured, for reports.
     *
     * @warning Allocates.
     *
     * @return the message; empty when there is none, and "unknown exception"
     *         for one that is not a std::exception.
     */
    std::string exception_what() const
    {
        const std::exception_ptr captured = exception();

        // nothing was captured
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

    /**
     * @brief Throws again, on the calling thread, the exception the worker
     *        threw; does nothing when it returned normally.
     */
    void rethrow_if_failed() const
    {
        const std::exception_ptr captured = exception();

        // the worker threw
        if (captured)
        {
            std::rethrow_exception(captured);
        }

        return;
    }

    /**
     * @brief Gives when the worker began; safe to read while it runs.
     *
     * @return the time; the clock's epoch when it has not begun.
     */
    time_point started_at() const D_NOEXCEPT
    {
        return m_time_of(d_test_thread_started_at_ns(&m_thread));
    }

    /**
     * @brief Gives when the worker ended; safe to read while it runs.
     *
     * @return the time; the clock's epoch while it has not ended, and once
     *         it is detached.
     */
    time_point stopped_at() const D_NOEXCEPT
    {
        return m_time_of(d_test_thread_stopped_at_ns(&m_thread));
    }

    /**
     * @brief Gives the time from the start to the stop, as the C thread
     *        counts it.
     *
     * @return the time; so far, while it runs; zero before the worker
     *         begins.
     */
    duration_type elapsed() const D_NOEXCEPT
    {
        return std::chrono::duration_cast<duration_type>(
            std::chrono::nanoseconds(
                static_cast<long long>(
                    d_test_thread_elapsed_ns(&m_thread))));
    }

    /**
     * @brief Replaces the worker. It does nothing once the thread has
     *        started, or on a thread moved from.
     *
     * @warning Allocates.
     *
     * @param[in] _worker  the worker, moved in.
     */
    void set_worker(
        worker_fn _worker
    )
    {
        // idle, and not moved from
        if ( (m_work) &&
             (m_thread.shared == NULL) )
        {
            m_work->worker = static_cast<worker_fn&&>(_worker);
        }

        return;
    }

private:
    /**
     * @brief Says whether the worker has ended, completed or failed.
     *
     * @return `true` when it has.
     */
    bool is_ended() const D_NOEXCEPT
    {
        const DTestThreadState now_state = state();

        return ( (now_state == DTestThreadState::completed) ||
                 (now_state == DTestThreadState::failed) );
    }

    /**
     * @brief Empties the C thread: idle, nothing to join, no block.
     */
    void m_clear() D_NOEXCEPT
    {
        m_thread.id       = m_id;
        m_thread.name     = NULL;
        m_thread.shared   = NULL;
        m_thread.handle   = dj_thread_t();
        m_thread.joinable = false;

        return;
    }

    /**
     * @brief Gives the steady clock's reading, in nanoseconds.
     *
     * @return the reading.
     */
    static
    long long m_steady_ns() D_NOEXCEPT
    {
        return static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                clock_type::now().time_since_epoch()).count());
    }

    /**
     * @brief Gives a time of d_clock_ns on the steady clock, by the offset
     *        taken at the start.
     *
     * @param[in] _ns  the time on d_clock_ns; 0 for none.
     * @return the time; the clock's epoch for none.
     */
    time_point m_time_of(
        uint64_t _ns
    ) const D_NOEXCEPT
    {
        // no time
        if (_ns == 0u)
        {
            return time_point();
        }

        return time_point(std::chrono::duration_cast<duration_type>(
            std::chrono::nanoseconds(static_cast<long long>(_ns) +
                                     m_offset_ns)));
    }

    /**
     * @brief The C thread's worker: runs the C++ worker, and turns what it
     *        throws into a failure, the exception kept in the work.
     *
     * @param[in] _id       the thread's id.
     * @param[in] _context  the running thread's hold on the work, which
     *                      this takes over and lets go of at its end.
     * @return `true` when the worker returned; `false` when it threw.
     */
    static
    bool m_run_worker(
        size_t _id,
        void*  _context
    )
    {
        std::shared_ptr<DWork>* const held =
            static_cast<std::shared_ptr<DWork>*>(_context);
        const std::shared_ptr<DWork>  work(
            static_cast<std::shared_ptr<DWork>&&>(*held));

        delete held;

        try
        {
            work->worker(_id);
        }
        catch (...)
        {
            work->exception = std::current_exception();

            return false;
        }

        return true;
    }

    size_type              m_id;         // the logical id
    std::string            m_name;       // the name
    std::shared_ptr<DWork> m_work;       // the worker, and what it threw
    struct dj_test_thread  m_thread;     // the C thread beneath
    long long              m_offset_ns;  // the steady clock less d_clock_ns
};

#else  // !D_ENV_LANG_IS_CPP11_OR_HIGHER

// DTestThread
//   class: the stub on one thread: each operation runs at once on the calling
// thread, so test code written for C++11 also builds under C++98 with no
// branching where it is called.
class DTestThread
{
public:
    typedef std::size_t size_type;
    typedef void        (*worker_fn_ptr)(size_type);

    /**
     * @brief Makes an idle thread of id 0 with no worker.
     */
    DTestThread()
        : m_id(0),
          m_worker(0),
          m_state(DTestThreadState::idle),
          m_failed(false)
    {}

    /**
     * @brief Makes an idle thread.
     *
     * @param[in] _id      its id.
     * @param[in] _worker  its worker.
     */
    DTestThread(
        size_type     _id,
        worker_fn_ptr _worker
    )
        : m_id(_id),
          m_worker(_worker),
          m_state(DTestThreadState::idle),
          m_failed(false)
    {}

    /**
     * @brief Gives its id.
     *
     * @return the id.
     */
    size_type id() const
    {
        return m_id;
    }

    /**
     * @brief Gives where it is in its life.
     *
     * @return the state.
     */
    DTestThreadState state() const
    {
        return m_state;
    }

    /**
     * @brief Says whether its worker returned.
     *
     * @return `true` when it did.
     */
    bool completed() const
    {
        return (m_state == DTestThreadState::completed);
    }

    /**
     * @brief Says whether it failed: never, on one thread.
     *
     * @return `false`.
     */
    bool failed() const
    {
        return m_failed;
    }

    /**
     * @brief Says whether it can be joined: never, on one thread.
     *
     * @return `false`.
     */
    bool joinable() const
    {
        return false;
    }

    /**
     * @brief Runs the worker at once, on the calling thread.
     */
    void start()
    {
        // nothing to run
        if (!m_worker)
        {
            return;
        }

        m_state = DTestThreadState::running;

        m_worker(m_id);

        m_state = DTestThreadState::completed;

        return;
    }

    /**
     * @brief Does nothing: the worker ran in start.
     */
    void join()
    {
        return;
    }

private:
    size_type        m_id;      // the logical id
    worker_fn_ptr    m_worker;  // what it runs
    DTestThreadState m_state;   // where it is
    bool             m_failed;  // always false
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  THE GROUP
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DTestThreadGroup
//   class: a group of test threads started and joined together, which
// gathers their exceptions.
//
//     DTestThreadGroup group;
//     for (std::size_t i = 0; i < 4; ++i)
//     {
//         group.emplace(i, [](std::size_t _id) { ... });
//     }
//     group.start_all();
//     group.join_all();
//     if (group.any_failed()) { ... }
class DTestThreadGroup
{
public:
    using size_type      = std::size_t;
    using worker_fn      = DTestThread::worker_fn;
    using duration_type  = DTestThread::duration_type;
    using iterator       = std::deque<DTestThread>::iterator;
    using const_iterator = std::deque<DTestThread>::const_iterator;

    /**
     * @brief Makes an empty group.
     */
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

    /**
     * @brief Joins every thread, as best it can.
     */
    ~DTestThreadGroup()
    {
        try
        {
            join_all();
        }
        catch (...)
        {
            // swallowed: a destructor must not throw
        }
    }

    /**
     * @brief Makes a named thread at the back of the group.
     *
     * @warning Allocates.
     *
     * @param[in] _id      its id.
     * @param[in] _name    its name.
     * @param[in] _worker  its worker, moved in.
     * @return the thread; like every reference into the group, it holds
     *         until clear, as the group's deque never moves the threads
     *         before an emplace.
     */
    DTestThread& emplace(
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

    /**
     * @brief Makes a thread with no name at the back of the group.
     *
     * @warning Allocates.
     *
     * @param[in] _id      its id.
     * @param[in] _worker  its worker, moved in.
     * @return the thread, good until clear.
     */
    DTestThread& emplace(
        size_type _id,
        worker_fn _worker
    )
    {
        m_threads.emplace_back(_id,
                               static_cast<worker_fn&&>(_worker));

        return m_threads.back();
    }

    /**
     * @brief Makes a thread at the back of the group, with the next id in
     *        order.
     *
     * @warning Allocates.
     *
     * @param[in] _worker  its worker, moved in.
     * @return the thread, good until clear.
     */
    DTestThread& emplace(
        worker_fn _worker
    )
    {
        const size_type next_id = m_threads.size();

        m_threads.emplace_back(next_id,
                               static_cast<worker_fn&&>(_worker));

        return m_threads.back();
    }

    /**
     * @brief Gives how many threads it holds.
     *
     * @return the count.
     */
    size_type size() const D_NOEXCEPT
    {
        return m_threads.size();
    }

    /**
     * @brief Says whether it holds no thread.
     *
     * @return `true` when it holds none.
     */
    bool empty() const D_NOEXCEPT
    {
        return m_threads.empty();
    }

    /**
     * @brief Gives the thread at `_index`.
     *
     * @param[in] _index  its place.
     * @return the thread; std::out_of_range is thrown past the end.
     */
    DTestThread& at(
        size_type _index
    )
    {
        return m_threads.at(_index);
    }

    /**
     * @brief Gives the thread at `_index`.
     *
     * @param[in] _index  its place.
     * @return the thread; std::out_of_range is thrown past the end.
     */
    const DTestThread& at(
        size_type _index
    ) const
    {
        return m_threads.at(_index);
    }

    /**
     * @brief Joins every thread and empties the group.
     */
    void clear()
    {
        join_all();

        m_threads.clear();

        return;
    }

    /**
     * @brief Starts every thread.
     *
     * @warning Allocates.
     */
    void start_all()
    {
        // each thread
        for (DTestThread& thread : m_threads)
        {
            thread.start();
        }

        return;
    }

    /**
     * @brief Joins every thread.
     */
    void join_all()
    {
        // each thread
        for (DTestThread& thread : m_threads)
        {
            thread.join();
        }

        return;
    }

    /**
     * @brief Tries to join every thread, each within `_timeout`.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout, for each.
     * @return `true` when every thread joined; those that did not are left
     *         running.
     */
    template<typename Rep,
             typename Period>
    bool try_join_all_for(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        bool all_joined = true;

        // each thread
        for (DTestThread& thread : m_threads)
        {
            if (!thread.try_join_for(_timeout))
            {
                all_joined = false;
            }
        }

        return all_joined;
    }

    /**
     * @brief Says whether any thread captured an exception.
     *
     * @return `true` when one did.
     */
    bool any_failed() const D_NOEXCEPT
    {
        // each thread
        for (const DTestThread& thread : m_threads)
        {
            if (thread.failed())
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Says whether every thread finished without an exception.
     *
     * @return `true` when every one did, and there is one.
     */
    bool all_completed() const D_NOEXCEPT
    {
        // each thread
        for (const DTestThread& thread : m_threads)
        {
            if (!thread.completed())
            {
                return false;
            }
        }

        return !m_threads.empty();
    }

    /**
     * @brief Gives how many threads captured an exception.
     *
     * @return the count.
     */
    size_type failure_count() const D_NOEXCEPT
    {
        size_type count = 0;

        // each thread that failed
        for (const DTestThread& thread : m_threads)
        {
            if (thread.failed())
            {
                ++count;
            }
        }

        return count;
    }

    /**
     * @brief Gives the first exception captured, in the order of ids.
     *
     * @return the exception_ptr; null when there is none.
     */
    std::exception_ptr first_exception() const D_NOEXCEPT
    {
        // each thread, in order
        for (const DTestThread& thread : m_threads)
        {
            if (thread.exception())
            {
                return thread.exception();
            }
        }

        return nullptr;
    }

    /**
     * @brief Throws the first exception captured again, if there is one.
     */
    void rethrow_first_failure() const
    {
        const std::exception_ptr first = first_exception();

        // there is one
        if (first)
        {
            std::rethrow_exception(first);
        }

        return;
    }

    /**
     * @brief Gives an iterator to the first thread.
     *
     * @return the iterator.
     */
    iterator begin() D_NOEXCEPT
    {
        return m_threads.begin();
    }

    /**
     * @brief Gives an iterator to the first thread.
     *
     * @return the iterator.
     */
    const_iterator begin() const D_NOEXCEPT
    {
        return m_threads.begin();
    }

    /**
     * @brief Gives an iterator past the last thread.
     *
     * @return the iterator.
     */
    iterator end() D_NOEXCEPT
    {
        return m_threads.end();
    }

    /**
     * @brief Gives an iterator past the last thread.
     *
     * @return the iterator.
     */
    const_iterator end() const D_NOEXCEPT
    {
        return m_threads.end();
    }

    /**
     * @brief Gives a const iterator to the first thread.
     *
     * @return the iterator.
     */
    const_iterator cbegin() const D_NOEXCEPT
    {
        return m_threads.cbegin();
    }

    /**
     * @brief Gives a const iterator past the last thread.
     *
     * @return the iterator.
     */
    const_iterator cend() const D_NOEXCEPT
    {
        return m_threads.cend();
    }

private:
    std::deque<DTestThread> m_threads;  // the threads, in order
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 4.  THE FACTORIES
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Makes a DTestThread with no name, bound to `_worker`.
 *
 * @warning Allocates.
 *
 * @tparam    Worker   the worker's type: callable with the thread's id.
 * @param[in] _id      its id.
 * @param[in] _worker  its worker.
 * @return the thread, idle.
 */
template<typename Worker>
inline
DTestThread
make_test_thread(
    std::size_t _id,
    Worker&&    _worker
)
{
    return DTestThread(
        _id,
        DTestThread::worker_fn(static_cast<Worker&&>(_worker)));
}

/**
 * @brief Makes a named DTestThread, bound to `_worker`.
 *
 * @warning Allocates.
 *
 * @tparam    Worker   the worker's type: callable with the thread's id.
 * @param[in] _id      its id.
 * @param[in] _name    its name.
 * @param[in] _worker  its worker.
 * @return the thread, idle.
 */
template<typename Worker>
inline
DTestThread
make_named_test_thread(
    std::size_t _id,
    std::string _name,
    Worker&&    _worker
)
{
    return DTestThread(
        _id,
        static_cast<std::string&&>(_name),
        DTestThread::worker_fn(static_cast<Worker&&>(_worker)));
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 5.  THE TRAITS
//==============================================================================
//   how a type that is threadsafe to test is told apart, by its structure,
// with SFINAE. It needs C++11 (void_t, declval, variadic templates); the stub
// on one thread above carries none of it on purpose.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_TRAITS

// 5.1    From concurrency_strategy_traits
//------------------------------------------------------------------------------
//   these traits are defined in concurrency_strategy_traits.hpp. Naming them in
// test::traits lets the test's code spell them with a short qualified name,
// and keeps the tests' classification in step with the containers'.
using ::djinterp::has_concurrency_strategy_tag;
using ::djinterp::has_read_lock_method;
using ::djinterp::has_write_lock_method;
using ::djinterp::has_snapshot_method;
using ::djinterp::has_cow_state_type;
using ::djinterp::has_rcu_protected_type;
using ::djinterp::has_epoch_type;
using ::djinterp::has_hazard_domain_type;
using ::djinterp::has_atomic_load_at;

// 5.2    From threadsafe_container_traits
//------------------------------------------------------------------------------
//   these traits live in namespace djinterp (with no `traits` namespace of
// their own), in threadsafe_container_traits.hpp. They keep their names here,
// but for one: has_mutex_type_alias is has_mutex_type, to match the rest of
// this header's family of nested aliases.
using ::djinterp::has_lock_policy_type;
using ::djinterp::has_atomic_size_type;
using ::djinterp::has_atomic_version_type;

// has_mutex_type
//   trait: whether a type has a nested `mutex_type` alias: the same predicate
// as has_mutex_type_alias, by a shorter name.
template<typename Type>
using has_mutex_type = ::djinterp::has_mutex_type_alias<Type>;

// 5.3    Nested types
//------------------------------------------------------------------------------
//   these probes have no counterpart upstream.

// has_thread_safety_level
//   trait: whether Type has a nested `thread_safety_level` alias. It differs
// from container_thread_safety_level<T> upstream, which extracts the value
// rather than probing for it.
template<typename Type,
         typename = void>
struct has_thread_safety_level : std::false_type
{};

// has_thread_safety_level<Type, ...>
//   trait: the case of a type with the alias.
template<typename Type>
struct has_thread_safety_level<Type,
                               void_t<typename Type::thread_safety_level>>
    : std::true_type
{};

// 5.4    The lock interface
//------------------------------------------------------------------------------
//   read_lock and write_lock come from upstream; these add try_lock and the
// composite.

// has_try_lock_method
//   trait: whether Type has try_lock(), giving an optional or a pointer
// guard.
template<typename Type,
         typename = void>
struct has_try_lock_method : std::false_type
{};

// has_try_lock_method<Type, ...>
//   trait: the case of a type with try_lock().
template<typename Type>
struct has_try_lock_method<Type,
                           void_t<decltype(std::declval<Type&>().try_lock())>>
    : std::true_type
{};

// has_full_lock_interface
//   trait: the composite: read_lock() and write_lock() both there.
template<typename Type>
struct has_full_lock_interface
{
    static D_CONSTEXPR bool value =
        ( has_read_lock_method<Type>::value &&
          has_write_lock_method<Type>::value );
};

// 5.5    Snapshots and copy on write
//------------------------------------------------------------------------------
//   snapshot() comes from upstream; this adds publish() and the composite.

// has_publish_method
//   trait: whether Type has publish(...), to replace its state by copy on
// write.
template<typename Type,
         typename = void>
struct has_publish_method : std::false_type
{};

// has_publish_method<Type, ...>
//   trait: the case of a type with publish().
template<typename Type>
struct has_publish_method<Type,
                          void_t<decltype(std::declval<Type&>().publish())>>
    : std::true_type
{};

// has_cow_interface
//   trait: the composite: snapshot() and publish() both there, the life of
// copy on write.
template<typename Type>
struct has_cow_interface
{
    static D_CONSTEXPR bool value =
        ( has_snapshot_method<Type>::value &&
          has_publish_method<Type>::value );
};

// 5.6    The atomic interface
//------------------------------------------------------------------------------
//   upstream gives has_atomic_load_at (a load by index); these probe the
// atomic interface without an index, as wrappers of one atomic scalar use.

// has_atomic_load_method
//   trait: whether Type has load() as a const member.
template<typename Type,
         typename = void>
struct has_atomic_load_method : std::false_type
{};

// has_atomic_load_method<Type, ...>
//   trait: the case of a type with load().
template<typename Type>
struct has_atomic_load_method<Type,
                              void_t<decltype(
                                  std::declval<const Type&>().load())>>
    : std::true_type
{};

// has_atomic_store_method
//   trait: whether Type has store(value) as a member that is not const.
template<typename Type,
         typename = void>
struct has_atomic_store_method : std::false_type
{};

// has_atomic_store_method<Type, ...>
//   trait: the case of a type with store(value).
template<typename Type>
struct has_atomic_store_method<Type,
                               void_t<decltype(
                                   std::declval<Type&>().store(
                                       std::declval<
                                           typename Type::value_type>()))>>
    : std::true_type
{};

// has_atomic_compare_exchange_method
//   trait: whether Type has compare_exchange_weak(expected, desired) as a
// member that is not const.
template<typename Type,
         typename = void>
struct has_atomic_compare_exchange_method : std::false_type
{};

// has_atomic_compare_exchange_method<Type, ...>
//   trait: the case of a type with compare_exchange_weak.
template<typename Type>
struct has_atomic_compare_exchange_method<
    Type,
    void_t<decltype(std::declval<Type&>().compare_exchange_weak(
        std::declval<typename Type::value_type&>(),
        std::declval<typename Type::value_type>()))>>
    : std::true_type
{};

// has_atomic_interface
//   trait: the composite: load() and store() both there.
template<typename Type>
struct has_atomic_interface
{
    static D_CONSTEXPR bool value =
        ( has_atomic_load_method<Type>::value &&
          has_atomic_store_method<Type>::value );
};

// 5.7    The strategies
//------------------------------------------------------------------------------
//   composites for the test suite, built on the probes from upstream and the
// tests' own atomic probes.

// is_locked_testable
//   trait: whether Type looks to synchronize by locks (a lock_policy_type
// alias, or the full read_lock and write_lock interface).
template<typename Type>
struct is_locked_testable
{
    static D_CONSTEXPR bool value =
        ( has_lock_policy_type<Type>::value ||
          has_full_lock_interface<Type>::value );
};

// is_cow_testable
//   trait: whether Type looks to use copy on write (a cow_state_type alias,
// or the snapshot() and publish() interface).
template<typename Type>
struct is_cow_testable
{
    static D_CONSTEXPR bool value =
        ( has_cow_state_type<Type>::value ||
          has_cow_interface<Type>::value );
};

// is_rcu_testable
//   trait: whether Type has the marks of RCU.
template<typename Type>
struct is_rcu_testable
{
    static D_CONSTEXPR bool value =
        has_rcu_protected_type<Type>::value;
};

// is_hazard_testable
//   trait: whether Type has the marks of hazard pointers.
template<typename Type>
struct is_hazard_testable
{
    static D_CONSTEXPR bool value =
        has_hazard_domain_type<Type>::value;
};

// is_lock_free_testable
//   trait: whether Type looks lock free (the atomic interface, or the
// strategy of hazard pointers or of RCU).
template<typename Type>
struct is_lock_free_testable
{
    static D_CONSTEXPR bool value =
        ( has_atomic_interface<Type>::value  ||
          is_hazard_testable<Type>::value    ||
          is_rcu_testable<Type>::value );
};

// 5.8    The classification
//------------------------------------------------------------------------------

// is_threadsafe_testable
//   trait: whether Type is recognized as threadsafe under any strategy
// supported.
template<typename Type>
struct is_threadsafe_testable
{
    static D_CONSTEXPR bool value =
        ( is_locked_testable<Type>::value            ||
          is_cow_testable<Type>::value               ||
          is_rcu_testable<Type>::value               ||
          is_hazard_testable<Type>::value            ||
          has_atomic_interface<Type>::value          ||
          has_concurrency_strategy_tag<Type>::value  ||
          has_thread_safety_level<Type>::value );
};

// thread_test_class
//   trait: the full structural classification of a type for the threadsafe
// harness. Each flag stands alone, and may be asked of alone.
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

    // the lock interface
    static D_CONSTEXPR bool has_read_lock =
        has_read_lock_method<Type>::value;
    static D_CONSTEXPR bool has_write_lock =
        has_write_lock_method<Type>::value;
    static D_CONSTEXPR bool has_try_lock =
        has_try_lock_method<Type>::value;
    static D_CONSTEXPR bool has_full_lock =
        has_full_lock_interface<Type>::value;

    // copy on write
    static D_CONSTEXPR bool has_snapshot =
        has_snapshot_method<Type>::value;
    static D_CONSTEXPR bool has_publish =
        has_publish_method<Type>::value;
    static D_CONSTEXPR bool has_cow =
        has_cow_interface<Type>::value;

    // the atomic interface
    static D_CONSTEXPR bool has_load =
        has_atomic_load_method<Type>::value;
    static D_CONSTEXPR bool has_store =
        has_atomic_store_method<Type>::value;
    static D_CONSTEXPR bool has_compare_exchange =
        has_atomic_compare_exchange_method<Type>::value;
    static D_CONSTEXPR bool has_atomic =
        has_atomic_interface<Type>::value;

    // the strategies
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

// 5.9    The variable templates
//------------------------------------------------------------------------------

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// the _v forms, from concurrency_strategy_traits
using ::djinterp::has_concurrency_strategy_tag_v;
using ::djinterp::has_read_lock_method_v;
using ::djinterp::has_write_lock_method_v;
using ::djinterp::has_snapshot_method_v;
using ::djinterp::has_cow_state_type_v;
using ::djinterp::has_rcu_protected_type_v;
using ::djinterp::has_epoch_type_v;
using ::djinterp::has_hazard_domain_type_v;
using ::djinterp::has_atomic_load_at_v;

// the _v forms, from threadsafe_container_traits
using ::djinterp::has_lock_policy_type_v;
using ::djinterp::has_atomic_size_type_v;
using ::djinterp::has_atomic_version_type_v;

// has_mutex_type_v
//   value: has_mutex_type's value; the same predicate as
// has_mutex_type_alias_v.
template<typename Type>
D_CONSTEXPR bool has_mutex_type_v =
    ::djinterp::has_mutex_type_alias_v<Type>;

// has_thread_safety_level_v
//   value: has_thread_safety_level's value.
template<typename Type>
D_CONSTEXPR bool has_thread_safety_level_v =
    has_thread_safety_level<Type>::value;

// has_try_lock_method_v
//   value: has_try_lock_method's value.
template<typename Type>
D_CONSTEXPR bool has_try_lock_method_v =
    has_try_lock_method<Type>::value;

// has_full_lock_interface_v
//   value: has_full_lock_interface's value.
template<typename Type>
D_CONSTEXPR bool has_full_lock_interface_v =
    has_full_lock_interface<Type>::value;

// has_publish_method_v
//   value: has_publish_method's value.
template<typename Type>
D_CONSTEXPR bool has_publish_method_v =
    has_publish_method<Type>::value;

// has_cow_interface_v
//   value: has_cow_interface's value.
template<typename Type>
D_CONSTEXPR bool has_cow_interface_v =
    has_cow_interface<Type>::value;

// has_atomic_load_method_v
//   value: has_atomic_load_method's value.
template<typename Type>
D_CONSTEXPR bool has_atomic_load_method_v =
    has_atomic_load_method<Type>::value;

// has_atomic_store_method_v
//   value: has_atomic_store_method's value.
template<typename Type>
D_CONSTEXPR bool has_atomic_store_method_v =
    has_atomic_store_method<Type>::value;

// has_atomic_compare_exchange_method_v
//   value: has_atomic_compare_exchange_method's value.
template<typename Type>
D_CONSTEXPR bool has_atomic_compare_exchange_method_v =
    has_atomic_compare_exchange_method<Type>::value;

// has_atomic_interface_v
//   value: has_atomic_interface's value.
template<typename Type>
D_CONSTEXPR bool has_atomic_interface_v =
    has_atomic_interface<Type>::value;

// is_locked_testable_v
//   value: is_locked_testable's value.
template<typename Type>
D_CONSTEXPR bool is_locked_testable_v =
    is_locked_testable<Type>::value;

// is_cow_testable_v
//   value: is_cow_testable's value.
template<typename Type>
D_CONSTEXPR bool is_cow_testable_v =
    is_cow_testable<Type>::value;

// is_rcu_testable_v
//   value: is_rcu_testable's value.
template<typename Type>
D_CONSTEXPR bool is_rcu_testable_v =
    is_rcu_testable<Type>::value;

// is_hazard_testable_v
//   value: is_hazard_testable's value.
template<typename Type>
D_CONSTEXPR bool is_hazard_testable_v =
    is_hazard_testable<Type>::value;

// is_lock_free_testable_v
//   value: is_lock_free_testable's value.
template<typename Type>
D_CONSTEXPR bool is_lock_free_testable_v =
    is_lock_free_testable<Type>::value;

// is_threadsafe_testable_v
//   value: is_threadsafe_testable's value.
template<typename Type>
D_CONSTEXPR bool is_threadsafe_testable_v =
    is_threadsafe_testable<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 6.  THE CONCEPTS
//==============================================================================
//   C++20 concepts laid over the traits above.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 6.1    Nested types
//------------------------------------------------------------------------------

// safety_level_aware_type
//   concept: has a thread_safety_level alias.
template<typename Type>
concept safety_level_aware_type =
    has_thread_safety_level<Type>::value;

// strategy_tagged_type
//   concept: has a concurrency_strategy_tag.
template<typename Type>
concept strategy_tagged_type =
    has_concurrency_strategy_tag<Type>::value;

// lock_policy_aware_type
//   concept: has a lock_policy_type alias.
template<typename Type>
concept lock_policy_aware_type =
    has_lock_policy_type<Type>::value;

// mutex_aware_type
//   concept: has a mutex_type alias.
template<typename Type>
concept mutex_aware_type =
    has_mutex_type<Type>::value;

// cow_state_aware_type
//   concept: has a cow_state_type alias.
template<typename Type>
concept cow_state_aware_type =
    has_cow_state_type<Type>::value;

// rcu_protected_aware_type
//   concept: has an rcu_protected_type alias.
template<typename Type>
concept rcu_protected_aware_type =
    has_rcu_protected_type<Type>::value;

// hazard_domain_aware_type
//   concept: has a hazard_domain_type alias.
template<typename Type>
concept hazard_domain_aware_type =
    has_hazard_domain_type<Type>::value;

// 6.2    The lock interface
//------------------------------------------------------------------------------

// read_lockable_type
//   concept: has read_lock() as a const member.
template<typename Type>
concept read_lockable_type =
    has_read_lock_method<Type>::value;

// write_lockable_type
//   concept: has write_lock() as a member that is not const.
template<typename Type>
concept write_lockable_type =
    has_write_lock_method<Type>::value;

// try_lockable_type
//   concept: has try_lock().
template<typename Type>
concept try_lockable_type =
    has_try_lock_method<Type>::value;

// fully_lockable_type
//   concept: has both read_lock() and write_lock(): the full interface of
// readers and writers.
template<typename Type>
concept fully_lockable_type =
    has_full_lock_interface<Type>::value;

// 6.3    Snapshots and copy on write
//------------------------------------------------------------------------------

// snapshottable_type
//   concept: has snapshot().
template<typename Type>
concept snapshottable_type =
    has_snapshot_method<Type>::value;

// publishable_type
//   concept: has publish().
template<typename Type>
concept publishable_type =
    has_publish_method<Type>::value;

// cow_capable_type
//   concept: has the full interface of copy on write.
template<typename Type>
concept cow_capable_type =
    has_cow_interface<Type>::value;

// 6.4    The atomic interface
//------------------------------------------------------------------------------

// atomic_loadable_type
//   concept: has load().
template<typename Type>
concept atomic_loadable_type =
    has_atomic_load_method<Type>::value;

// atomic_storable_type
//   concept: has store(value).
template<typename Type>
concept atomic_storable_type =
    has_atomic_store_method<Type>::value;

// atomic_cas_type
//   concept: has compare_exchange_weak.
template<typename Type>
concept atomic_cas_type =
    has_atomic_compare_exchange_method<Type>::value;

// atomic_capable_type
//   concept: has the full atomic interface (load and store).
template<typename Type>
concept atomic_capable_type =
    has_atomic_interface<Type>::value;

// 6.5    The strategies
//------------------------------------------------------------------------------

// locked_testable_type
//   concept: synchronizes by locks.
template<typename Type>
concept locked_testable_type =
    is_locked_testable<Type>::value;

// cow_testable_type
//   concept: synchronizes by copy on write.
template<typename Type>
concept cow_testable_type =
    is_cow_testable<Type>::value;

// rcu_testable_type
//   concept: reclaims by RCU, or by epochs.
template<typename Type>
concept rcu_testable_type =
    is_rcu_testable<Type>::value;

// hazard_testable_type
//   concept: protects with hazard pointers.
template<typename Type>
concept hazard_testable_type =
    is_hazard_testable<Type>::value;

// lock_free_testable_type
//   concept: looks lock free (atomic, hazard pointers or RCU).
template<typename Type>
concept lock_free_testable_type =
    is_lock_free_testable<Type>::value;

// 6.6    The profiles
//------------------------------------------------------------------------------

// threadsafe_testable_type
//   concept: any type the traits recognize as threadsafe.
template<typename Type>
concept threadsafe_testable_type =
    is_threadsafe_testable<Type>::value;

// classified_thread_test_type
//   concept: any type thread_test_class recognizes as threadsafe.
template<typename Type>
concept classified_thread_test_type =
    thread_test_class<Type>::is_threadsafe;

// fully_described_threadsafe_type
//   concept: a threadsafe type with both type aliases and an interface of
// members: the richest classification, fit for tests of the whole range.
template<typename Type>
concept fully_described_threadsafe_type =
    ( threadsafe_testable_type<Type>  &&
      ( safety_level_aware_type<Type> ||
        strategy_tagged_type<Type> )  &&
      ( fully_lockable_type<Type>  ||
        cow_capable_type<Type>     ||
        atomic_capable_type<Type> ) );

// race_testable_type
//   concept: a type that race probes can usefully be run against: it has an
// interface of readers and writers, or atomic loads.
template<typename Type>
concept race_testable_type =
    ( fully_lockable_type<Type>  ||
      snapshottable_type<Type>   ||
      atomic_loadable_type<Type> );

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // traits

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_TEST_THREAD_HPP
