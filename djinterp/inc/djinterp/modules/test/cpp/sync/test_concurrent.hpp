/*******************************************************************************
* djinterp [test.sync]                                       test_concurrent.hpp
*
* DTest's concurrent runner: one callable, run from N threads at once.
*   The runner takes on the four awkward parts of writing a concurrent test by
* hand. Starting every thread at once: threads made through std::thread do not
* start together, as scheduling jitters, so the runner holds each worker at a
* starting line (c/sync's dj_start_line) until all have checked in, then fires
* it. Joining within a timeout: real concurrent bugs deadlock, and a join with
* no timeout deadlocks the framework beside the bug, so the runner enforces a
* hard timeout and reports the threads still alive as failures. Gathering
* exceptions: each worker can throw on its own, so the runner gathers every
* captured exception into a report for each thread and makes one DTestObject
* that sums the run up. Gathering results: many concurrent tests compute a
* value for each thread (a local sum, a sequence seen) that the assertion
* checks afterwards, so the runner keeps a report for each thread, by its id.
*
*   The patterns made ready:
*
*     run_simultaneous   every thread runs the same callable, all starting at
*                        the same instant
*     add_worker         each thread gets a callable of its own, all starting
*                        at once
*     run_reader_writer  N readers and M writers, started together
*     DPipelineRunner    the threads move through phases together, with a
*                        barrier between each
*
*   It runs on its C face, test_concurrent.h: a run is d_test_concurrent_run
* and a pipeline d_test_pipeline_run, each worker or phase called through the
* C, which counts, times and joins the threads; a worker that throws is a
* worker that failed, and its exception is kept beside the C's record. A run
* that times out returns at its timeout: the threads that live on hold the
* run's own copy of their callables, and what those capture by reference must
* outlive them (capture by value, or by a shared pointer). A pipeline thread
* whose phase throws leaves the barrier, so the others go on. It links
* djinterp_c_test_sync.
*   It needs C++11. Below it only a stub of the report is left, and code that
* needs concurrency must compile under C++11 or later.
*
* HOW TO USE
* ----------
*   Make a runner, give it a thread count and a worker, and run it; the report
* converts to a DBasicTest with to_test_object:
*
*     DConcurrentRunner runner = make_concurrent_runner(8, worker);
*
* OPTIONS
* -------
*   The thread count, the worker or phases, a simultaneous start and a join
* timeout, each set on the runner.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_concurrent.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE RUNNER
    ----------
3.  THE PATTERNS
    ------------
4.  THE FACTORY
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_CONCURRENT_HPP
#define DJINTERP_TEST_SYNC_TEST_CONCURRENT_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the closed_interval.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>    // std::size_t
#include <exception>  // std::exception_ptr
#include <string>     // std::string
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <chrono>        // std::chrono::duration
    #include <functional>    // std::function
    #include <memory>        // std::shared_ptr, std::make_shared
    #include <system_error>  // std::system_error, std::make_error_code
    #include <vector>        // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../test_common.hpp"            // DTestTypeId
#include "../test_object.hpp"            // DBasicTest
#include "./test_thread.hpp"             // DTestThread, DTestThreadState
#include "../../c/sync/test_concurrent.h"  // d_test_concurrent_run


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE REPORT
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DConcurrentRunOutcome
//   enum: how a concurrent run ended, as a whole.
enum class DConcurrentRunOutcome
{
    success      = 0,  // every thread finished normally
    thread_threw = 1,  // at least one thread captured an exception
    timed_out    = 2,  // the join's deadline passed; some threads live on
    not_started  = 3,  // run was never called, or stopped before launch
    unknown      = 4   // none of the above
};

// DThreadReport
//   struct: what the runner records of one thread.
struct DThreadReport
{
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;

    /**
     * @brief Makes an empty report: id 0, idle, not failed.
     */
    DThreadReport()
        : id(0),
          name(),
          final_state(DTestThreadState::idle),
          failed(false),
          exception_message(),
          elapsed(duration_type::zero())
    {}

    size_type        id;                 // the thread's id
    std::string      name;               // its name
    DTestThreadState final_state;        // the state it ended in
    bool             failed;             // whether it threw
    std::string      exception_message;  // what it threw, when it did
    duration_type    elapsed;            // how long it ran
};

// DConcurrentRunReport
//   struct: what one concurrent run comes to, as a whole and thread by
// thread.
struct DConcurrentRunReport
{
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;

    /**
     * @brief Makes a report of a run that did not start.
     */
    DConcurrentRunReport()
        : outcome(DConcurrentRunOutcome::not_started),
          thread_count(0),
          completed_count(0),
          failed_count(0),
          surviving_count(0),
          wall_clock(duration_type::zero()),
          threads(),
          first_exception(nullptr)
    {}

    /**
     * @brief Says whether every thread finished, without an exception, within
     *        the timeout.
     *
     * @return `true` when it did.
     */
    bool success() const D_NOEXCEPT
    {
        return (outcome == DConcurrentRunOutcome::success);
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree: the outcome
     *        as a pass or a fail, and a message that sums the run up.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "concurrent_run" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "concurrent_run"
    ) const
    {
        DBasicTest test(_type_id,
                        success());

        test.metadata().set("name",
                            _name);

        // the message, by the outcome
        if (success())
        {
            test.metadata().set("message",
                                "all threads completed");
        }
        else if (outcome == DConcurrentRunOutcome::timed_out)
        {
            test.metadata().set("message",
                                "timed out: surviving threads remain");
        }
        else if (outcome == DConcurrentRunOutcome::thread_threw)
        {
            test.metadata().set("message",
                                "at least one thread threw");
        }
        else
        {
            test.metadata().set("message",
                                "did not start or unknown failure");
        }

        return test;
    }

    DConcurrentRunOutcome      outcome;          // how it ended
    size_type                  thread_count;     // the threads launched
    size_type                  completed_count;  // those that finished
    size_type                  failed_count;     // those that threw
    size_type                  surviving_count;  // those still running
    duration_type              wall_clock;       // the run's time
    std::vector<DThreadReport> threads;          // each thread's report
    std::exception_ptr         first_exception;  // the first one thrown
};

NS_INTERNAL

    // the C outcomes are the C++ ones, value for value
    static_assert( (static_cast<int>(DConcurrentRunOutcome::success) ==
                    D_TEST_CONCURRENT_SUCCESS)      &&
                   (static_cast<int>(DConcurrentRunOutcome::thread_threw) ==
                    D_TEST_CONCURRENT_FAILED)       &&
                   (static_cast<int>(DConcurrentRunOutcome::timed_out) ==
                    D_TEST_CONCURRENT_TIMED_OUT)    &&
                   (static_cast<int>(DConcurrentRunOutcome::not_started) ==
                    D_TEST_CONCURRENT_NOT_STARTED)  &&
                   (static_cast<int>(DConcurrentRunOutcome::unknown) ==
                    D_TEST_CONCURRENT_UNKNOWN),
                   "DConcurrentRunOutcome must match the C outcomes");

    // DConcurrentShared
    //   struct: what a run's threads share with the runner: each thread's
    // worker, or the pipeline's phases, and what each thread threw. The C run
    // owns a counted reference, given back when its last thread is done; the
    // runner keeps its own, to read the exceptions of the threads that
    // failed.
    struct DConcurrentShared
    {
        using worker_fn = DTestThread::worker_fn;
        using phase_fn  = std::function<void(std::size_t, std::size_t)>;

        std::vector<worker_fn>          workers;     // thread i's
        std::vector<phase_fn>           phases;      // a pipeline's
        std::vector<std::exception_ptr> exceptions;  // thread i's, if any
    };

    // DConcurrentHandle
    //   type: a counted reference to a run's shared state; the C run is
    // handed one on the heap, and gives it back with concurrent_release.
    using DConcurrentHandle = std::shared_ptr<DConcurrentShared>;

    // DConcurrentCReport
    //   struct: a C run's report, given back when this goes.
    struct DConcurrentCReport
    {
        DConcurrentCReport() = default;

        DConcurrentCReport(
            const DConcurrentCReport&
        ) = delete;

        DConcurrentCReport& operator=(
            const DConcurrentCReport&
        ) = delete;

        /**
         * @brief Gives back the C report's thread records.
         */
        ~DConcurrentCReport()
        {
            d_test_concurrent_report_free(&report);
        }

        struct dj_test_concurrent_report report =
            D_TEST_CONCURRENT_REPORT_INIT;  // the C's
    };

    /**
     * @brief A run's worker, as the C calls it: thread `_id`'s callable,
     *        whose exception is kept and turned into a failure.
     *
     * @param[in] _id      the thread's id.
     * @param[in] _handle  the run's DConcurrentHandle.
     * @return `false` when the callable threw.
     */
    inline
    bool
    concurrent_worker(
        std::size_t _id,
        void*       _handle
    ) D_NOEXCEPT
    {
        DConcurrentShared& shared =
            **static_cast<DConcurrentHandle*>(_handle);

        try
        {
            shared.workers[_id](_id);
        }
        catch (...)
        {
            shared.exceptions[_id] = std::current_exception();

            return false;
        }

        return true;
    }

    /**
     * @brief A pipeline's phase, as the C calls it: phase `_phase` for
     *        thread `_id`, whose exception is kept and turned into a
     *        failure, which takes the thread out of the barrier.
     *
     * @param[in] _id      the thread's id.
     * @param[in] _phase   the phase's index.
     * @param[in] _handle  the run's DConcurrentHandle.
     * @return `false` when the phase threw.
     */
    inline
    bool
    concurrent_phase(
        std::size_t _id,
        std::size_t _phase,
        void*       _handle
    ) D_NOEXCEPT
    {
        DConcurrentShared& shared =
            **static_cast<DConcurrentHandle*>(_handle);

        try
        {
            shared.phases[_phase](_id,
                                  _phase);
        }
        catch (...)
        {
            shared.exceptions[_id] = std::current_exception();

            return false;
        }

        return true;
    }

    /**
     * @brief Gives back the C run's reference, once it and every thread it
     *        started are done with it.
     *
     * @param[in] _handle  the run's DConcurrentHandle, on the heap.
     */
    inline
    void
    concurrent_release(
        void* _handle
    ) D_NOEXCEPT
    {
        delete static_cast<DConcurrentHandle*>(_handle);

        return;
    }

    /**
     * @brief Gives a join's timeout as the C takes it: zero waits for ever,
     *        and one below zero is the shortest wait there is.
     *
     * @param[in] _timeout  the timeout.
     * @return the nanoseconds.
     */
    inline
    uint64_t
    concurrent_timeout_ns(
        DTestThread::duration_type _timeout
    ) D_NOEXCEPT
    {
        const std::chrono::nanoseconds::rep ns =
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                _timeout).count();

        // already passed
        if (ns < 0)
        {
            return 1u;
        }

        return static_cast<uint64_t>(ns);
    }

    /**
     * @brief Gives the message of a captured exception, for reports.
     *
     * @warning Allocates.
     *
     * @param[in] _captured  the exception.
     * @return the message; empty for none, and "unknown exception" for one
     *         that is not a std::exception.
     */
    inline
    std::string
    concurrent_what(
        const std::exception_ptr& _captured
    )
    {
        // nothing was captured
        if (!_captured)
        {
            return std::string();
        }

        try
        {
            std::rethrow_exception(_captured);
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
     * @brief Turns a C run's report into a DConcurrentRunReport, each failed
     *        thread with its exception.
     *
     * @warning Allocates.
     *
     * @param[in] _c           the C run's report.
     * @param[in] _exceptions  what each thread threw, by its id.
     * @return the report.
     */
    inline
    DConcurrentRunReport
    concurrent_report(
        const struct dj_test_concurrent_report& _c,
        const std::vector<std::exception_ptr>&  _exceptions
    )
    {
        DConcurrentRunReport report{};

        report.outcome         = static_cast<DConcurrentRunOutcome>(_c.outcome);
        report.thread_count    = _c.thread_count;
        report.completed_count = _c.completed_count;
        report.failed_count    = _c.failed_count;
        report.surviving_count = _c.surviving_count;
        report.wall_clock      =
            std::chrono::duration_cast<DTestThread::duration_type>(
                std::chrono::nanoseconds(_c.wall_ns));
        report.threads.reserve(_c.thread_count);

        // each thread
        for (std::size_t i = 0; i < _c.thread_count; ++i)
        {
            const struct dj_test_thread_report& t   = _c.threads[i];
            DThreadReport                       row{};

            row.id          = t.id;
            row.name        = (t.name != NULL) ? std::string(t.name)
                                               : std::string();
            row.final_state = static_cast<DTestThreadState>(t.final_state);
            row.failed      = t.failed;
            row.elapsed     =
                std::chrono::duration_cast<DTestThread::duration_type>(
                    std::chrono::nanoseconds(t.elapsed_ns));

            // it threw: the first exception is kept
            if ( (t.failed) &&
                 (t.id < _exceptions.size()) )
            {
                row.exception_message = concurrent_what(_exceptions[t.id]);

                // none was kept yet
                if (!report.first_exception)
                {
                    report.first_exception = _exceptions[t.id];
                }
            }

            report.threads.push_back(static_cast<DThreadReport&&>(row));
        }

        return report;
    }

    /**
     * @brief Throws for a run the C could not start though its options were
     *        whole: a thread, or the memory for one, could not be had.
     *
     * @param[in] _what  the runner.
     */
    D_NORETURN
    inline
    void
    concurrent_cannot_start(
        const char* _what
    )
    {
        throw std::system_error(
            std::make_error_code(std::errc::resource_unavailable_try_again),
            _what);
    }

NS_END  // internal


//==============================================================================
// 2.  THE RUNNER
//==============================================================================

// DConcurrentRunner
//   class: the engine that runs concurrent workloads. The thread count, a
// join timeout and the workers are set through setters; run drives the whole
// of it and returns a DConcurrentRunReport.
//
//   One workload on every thread:
//
//     threadsafe_counter<int, DExclusiveLockPolicy> ctr;
//     DConcurrentRunner runner;
//     runner.set_thread_count(8);
//     runner.set_worker(
//         [&ctr](std::size_t /*tid*/) {
//             for (int i = 0; i < 1000; ++i) ctr.increment();
//         });
//     auto report = runner.run();
//     // ctr.value() == 8000
//
//   A workload of its own on each thread:
//
//     DConcurrentRunner runner;
//     runner.add_worker([](std::size_t) { /* reader */ });
//     runner.add_worker([](std::size_t) { /* writer */ });
//     runner.add_worker([](std::size_t) { /* watcher */ });
//     auto report = runner.run();
class DConcurrentRunner
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using clock_type    = DTestThread::clock_type;
    using worker_fn     = DTestThread::worker_fn;

    /**
     * @brief Makes a runner of no threads, no workers and no timeout, that
     *        starts its threads at once.
     */
    DConcurrentRunner()
        : m_thread_count(0),
          m_homogeneous_worker(),
          m_heterogeneous_workers(),
          m_join_timeout(duration_type::zero()),
          m_use_simultaneous_start(true)
    {}

    /**
     * @brief Makes a runner of `_thread_count` threads.
     *
     * @param[in] _thread_count  how many threads.
     */
    explicit
    DConcurrentRunner(
        size_type _thread_count
    )
        : m_thread_count(_thread_count),
          m_homogeneous_worker(),
          m_heterogeneous_workers(),
          m_join_timeout(duration_type::zero()),
          m_use_simultaneous_start(true)
    {}

    DConcurrentRunner(
        const DConcurrentRunner&
    ) = delete;
    DConcurrentRunner& operator=(
        const DConcurrentRunner&
    ) = delete;
    DConcurrentRunner(
        DConcurrentRunner&&
    ) = default;
    DConcurrentRunner& operator=(
        DConcurrentRunner&&
    ) = default;

    /**
     * @brief Sets how many threads one worker runs on. It counts for nothing
     *        once a worker of its own was added for each thread.
     *
     * @param[in] _count  how many threads.
     */
    void set_thread_count(
        size_type _count
    ) D_NOEXCEPT
    {
        m_thread_count = _count;

        return;
    }

    /**
     * @brief Gives how many threads a run launches.
     *
     * @return the workers added, when any were; else the thread count.
     */
    size_type thread_count() const D_NOEXCEPT
    {
        // a worker for each thread
        if (!m_heterogeneous_workers.empty())
        {
            return m_heterogeneous_workers.size();
        }

        return m_thread_count;
    }

    /**
     * @brief Sets the one worker every thread runs.
     *
     * @warning Allocates.
     *
     * @param[in] _worker  the worker, moved in.
     */
    void set_worker(
        worker_fn _worker
    )
    {
        m_homogeneous_worker = static_cast<worker_fn&&>(_worker);

        return;
    }

    /**
     * @brief Adds a worker for one thread. Once one is added this way, a run
     *        launches one thread for each, and thread_count says how many.
     *
     * @warning Allocates.
     *
     * @param[in] _worker  the worker, moved in.
     */
    void add_worker(
        worker_fn _worker
    )
    {
        m_heterogeneous_workers.emplace_back(
            static_cast<worker_fn&&>(_worker));

        return;
    }

    /**
     * @brief Clears both the one worker and the workers added.
     */
    void clear_workers()
    {
        m_homogeneous_worker = worker_fn();
        m_heterogeneous_workers.clear();

        return;
    }

    /**
     * @brief Sets the longest time, on the wall clock, to wait for the
     *        threads to join after the start.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout; zero waits for ever.
     */
    template<typename Rep,
             typename Period>
    void set_join_timeout(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        m_join_timeout = std::chrono::duration_cast<duration_type>(_timeout);

        return;
    }

    /**
     * @brief Gives the join's timeout.
     *
     * @return the timeout; zero waits for ever.
     */
    duration_type join_timeout() const D_NOEXCEPT
    {
        return m_join_timeout;
    }

    /**
     * @brief Turns on or off starting every thread at once. Off, each thread
     *        starts as soon as it is made, with the usual jitter.
     *
     * @param[in] _enabled  whether they start at once.
     */
    void set_simultaneous_start(
        bool _enabled
    ) D_NOEXCEPT
    {
        m_use_simultaneous_start = _enabled;

        return;
    }

    /**
     * @brief Launches the workers, waits for them to finish (or for the
     *        timeout), and reports.
     *
     * @warning Allocates.
     *
     * @return the report; its outcome is not_started when there is no
     *         thread to run or a thread has no worker.
     * @throws std::system_error when a thread, or the memory for one, could
     *         not be had.
     *
     * A run that times out returns then: the threads that live on run to
     * their ends on their own, with their own copy of the workers.
     */
    DConcurrentRunReport run()
    {
        DConcurrentRunReport report{};
        const size_type      total = thread_count();

        // nothing to run, or a thread without a worker
        if (!m_workers_ready(total))
        {
            report.outcome = DConcurrentRunOutcome::not_started;

            return report;
        }

        const internal::DConcurrentHandle shared =
            std::make_shared<internal::DConcurrentShared>();
        internal::DConcurrentCReport      c{};
        struct dj_test_concurrent_options options =
            D_TEST_CONCURRENT_OPTIONS_INIT;

        // each thread's worker, and a place for what it throws
        shared->workers.reserve(total);

        for (size_type i = 0; i < total; ++i)
        {
            shared->workers.push_back(m_worker_for(i));
        }

        shared->exceptions.resize(total);

        options.thread_count    = total;
        options.worker          = &internal::concurrent_worker;
        options.join_timeout_ns =
            internal::concurrent_timeout_ns(m_join_timeout);
        options.simultaneous    = m_use_simultaneous_start;
        options.release         = &internal::concurrent_release;
        options.context         = new internal::DConcurrentHandle(shared);

        // the C gave the handle back, and started nothing
        if (!d_test_concurrent_run(&options,
                                   &c.report))
        {
            internal::concurrent_cannot_start("DConcurrentRunner");
        }

        return internal::concurrent_report(c.report,
                                           shared->exceptions);
    }

private:
    /**
     * @brief Gives thread `_i`'s worker: its own, when workers were added,
     *        else the one worker.
     *
     * @warning Allocates.
     *
     * @param[in] _i  the thread's place.
     * @return the worker, which may be empty.
     */
    worker_fn m_worker_for(
        size_type _i
    ) const
    {
        // a worker for each thread
        if (!m_heterogeneous_workers.empty())
        {
            return m_heterogeneous_workers[_i];
        }

        return m_homogeneous_worker;
    }

    /**
     * @brief Says whether a run of `_total` threads can start: there is a
     *        thread, and each has a worker.
     *
     * @warning Allocates.
     *
     * @param[in] _total  how many threads.
     * @return `true` when it can.
     */
    bool m_workers_ready(
        size_type _total
    ) const
    {
        // no thread to run
        if (_total == 0)
        {
            return false;
        }

        // each thread's worker must be there
        for (size_type i = 0; i < _total; ++i)
        {
            if (!m_worker_for(i))
            {
                return false;
            }
        }

        return true;
    }

    size_type              m_thread_count;            // the one worker's
                                                      // threads
    worker_fn              m_homogeneous_worker;      // the one worker
    std::vector<worker_fn> m_heterogeneous_workers;   // a worker a thread
    duration_type          m_join_timeout;            // zero waits for ever
    bool                   m_use_simultaneous_start;  // start all at once
};


//==============================================================================
// 3.  THE PATTERNS
//==============================================================================

/**
 * @brief Runs `_worker` on `_thread_count` threads that start at once, with
 *        no timeout.
 *
 * @warning Allocates.
 *
 * @tparam    Worker        the worker's type: callable with a thread's id.
 * @param[in] _thread_count  how many threads.
 * @param[in] _worker        the worker.
 * @return the report.
 */
template<typename Worker>
inline
DConcurrentRunReport
run_simultaneous(
    std::size_t _thread_count,
    Worker&&    _worker
)
{
    DConcurrentRunner runner(_thread_count);

    runner.set_worker(DTestThread::worker_fn(static_cast<Worker&&>(_worker)));

    return runner.run();
}

/**
 * @brief Runs as run_simultaneous does, within a join's timeout.
 *
 * @warning Allocates.
 *
 * @tparam    Worker        the worker's type: callable with a thread's id.
 * @tparam    Rep           the duration's representation.
 * @tparam    Period        its period.
 * @param[in] _thread_count  how many threads.
 * @param[in] _timeout       the join's timeout.
 * @param[in] _worker        the worker.
 * @return the report.
 */
template<typename Worker,
         typename Rep,
         typename Period>
inline
DConcurrentRunReport
run_simultaneous_with_timeout(
    std::size_t                               _thread_count,
    const std::chrono::duration<Rep, Period>& _timeout,
    Worker&&                                  _worker
)
{
    DConcurrentRunner runner(_thread_count);

    runner.set_worker(DTestThread::worker_fn(static_cast<Worker&&>(_worker)));
    runner.set_join_timeout(_timeout);

    return runner.run();
}

/**
 * @brief Runs `_readers` reader threads and `_writers` writer threads,
 *        started together.
 *
 * @warning Allocates.
 *
 * @tparam    ReaderFn  the reader's type: callable with a thread's id.
 * @tparam    WriterFn  the writer's type: callable with a thread's id.
 * @param[in] _readers  how many readers.
 * @param[in] _writers  how many writers.
 * @param[in] _reader   the reader.
 * @param[in] _writer   the writer.
 * @return the report.
 *
 * The readers take ids 0 to `_readers` - 1, and the writers the ids after.
 */
template<typename ReaderFn,
         typename WriterFn>
inline
DConcurrentRunReport
run_reader_writer(
    std::size_t _readers,
    std::size_t _writers,
    ReaderFn&&  _reader,
    WriterFn&&  _writer
)
{
    DConcurrentRunner            runner{};
    const DTestThread::worker_fn reader =
        DTestThread::worker_fn(static_cast<ReaderFn&&>(_reader));
    const DTestThread::worker_fn writer =
        DTestThread::worker_fn(static_cast<WriterFn&&>(_writer));

    // the readers first
    for (std::size_t i = 0; i < _readers; ++i)
    {
        runner.add_worker(reader);
    }

    // then the writers
    for (std::size_t i = 0; i < _writers; ++i)
    {
        runner.add_worker(writer);
    }

    return runner.run();
}

// DPipelineRunner
//   class: a concurrent runner in phases. Each thread runs a sequence of
// phases, and a barrier keeps every thread in the same phase at once: the
// canonical pattern for testing producer and consumer, or handshake,
// protocols that must move in lock step.
//
//     DPipelineRunner pipeline(4);
//     pipeline.add_phase([](std::size_t tid, std::size_t /*phase*/) {
//         // phase 0: setup
//     });
//     pipeline.add_phase([](std::size_t tid, std::size_t /*phase*/) {
//         // phase 1: contended access
//     });
//     pipeline.add_phase([](std::size_t tid, std::size_t /*phase*/) {
//         // phase 2: validate
//     });
//     auto report = pipeline.run();
class DPipelineRunner
{
public:
    using size_type = std::size_t;
    using phase_fn  = std::function<void(size_type /*tid*/,
                                         size_type /*phase*/)>;

    /**
     * @brief Makes a pipeline of `_thread_count` threads, no phases and no
     *        timeout.
     *
     * @param[in] _thread_count  how many threads.
     */
    explicit
    DPipelineRunner(
        size_type _thread_count
    )
        : m_thread_count(_thread_count),
          m_phases(),
          m_join_timeout(DTestThread::duration_type::zero())
    {}

    DPipelineRunner(
        const DPipelineRunner&
    ) = delete;
    DPipelineRunner& operator=(
        const DPipelineRunner&
    ) = delete;

    /**
     * @brief Adds a phase. Every thread finishes a phase before any moves on
     *        to the next.
     *
     * @warning Allocates.
     *
     * @param[in] _phase  the phase, moved in.
     */
    void add_phase(
        phase_fn _phase
    )
    {
        m_phases.emplace_back(static_cast<phase_fn&&>(_phase));

        return;
    }

    /**
     * @brief Gives how many phases there are.
     *
     * @return the count.
     */
    size_type phase_count() const D_NOEXCEPT
    {
        return m_phases.size();
    }

    /**
     * @brief Sets the join's timeout.
     *
     * @tparam    Rep       the duration's representation.
     * @tparam    Period    its period.
     * @param[in] _timeout  the timeout; zero waits for ever.
     */
    template<typename Rep,
             typename Period>
    void set_join_timeout(
        const std::chrono::duration<Rep, Period>& _timeout
    )
    {
        m_join_timeout =
            std::chrono::duration_cast<DTestThread::duration_type>(_timeout);

        return;
    }

    /**
     * @brief Runs every phase on every thread, with a barrier between each.
     *        A thread whose phase throws runs no more phases, and leaves the
     *        barrier, so the others go on without it.
     *
     * @warning Allocates.
     *
     * @return the report of the whole pipeline; its outcome is not_started
     *         when there is no thread.
     * @throws std::system_error when a thread, or the memory for one, could
     *         not be had.
     */
    DConcurrentRunReport run()
    {
        DConcurrentRunReport report{};

        // no thread to run
        if (m_thread_count == 0)
        {
            report.outcome = DConcurrentRunOutcome::not_started;

            return report;
        }

        const internal::DConcurrentHandle   shared =
            std::make_shared<internal::DConcurrentShared>();
        const std::vector<dj_test_phase_fn> steps(m_phases.size(),
                                                  &internal::concurrent_phase);
        internal::DConcurrentCReport        c{};
        struct dj_test_pipeline_options     options =
            D_TEST_PIPELINE_OPTIONS_INIT;

        // the phases, the threads' own copy, and a place for what each throws
        shared->phases = m_phases;
        shared->exceptions.resize(m_thread_count);

        options.thread_count    = m_thread_count;
        options.phases          = steps.empty() ? NULL
                                                : steps.data();
        options.phase_count     = steps.size();
        options.join_timeout_ns =
            internal::concurrent_timeout_ns(m_join_timeout);
        options.release         = &internal::concurrent_release;
        options.context         = new internal::DConcurrentHandle(shared);

        // the C gave the handle back, and started nothing
        if (!d_test_pipeline_run(&options,
                                 &c.report))
        {
            internal::concurrent_cannot_start("DPipelineRunner");
        }

        return internal::concurrent_report(c.report,
                                           shared->exceptions);
    }

private:
    size_type                  m_thread_count;  // how many threads
    std::vector<phase_fn>      m_phases;        // the phases, in order
    DTestThread::duration_type m_join_timeout;  // zero waits for ever
};


//==============================================================================
// 4.  THE FACTORY
//==============================================================================

/**
 * @brief Makes a runner of `_thread_count` threads running `_worker`, ready
 *        to run.
 *
 * @warning Allocates.
 *
 * @tparam    Worker        the worker's type: callable with a thread's id.
 * @param[in] _thread_count  how many threads.
 * @param[in] _worker        the worker.
 * @return the runner.
 */
template<typename Worker>
inline
DConcurrentRunner
make_concurrent_runner(
    std::size_t _thread_count,
    Worker&&    _worker
)
{
    DConcurrentRunner runner(_thread_count);

    runner.set_worker(DTestThread::worker_fn(static_cast<Worker&&>(_worker)));

    return runner;
}

#else  // !D_ENV_LANG_IS_CPP11_OR_HIGHER

// DConcurrentRunReport
//   struct: below C++11 the runner is an empty shell, and its report says
// only that nothing failed; code that needs concurrency must compile under
// C++11 or later.
struct DConcurrentRunReport
{
    /**
     * @brief Makes a report of success.
     */
    DConcurrentRunReport()
        : success(true)
    {}

    bool success;  // always true
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_TEST_CONCURRENT_HPP
