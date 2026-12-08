/*******************************************************************************
* djinterp [cpp][test]                                       test_concurrent.hpp
*
* DTest's concurrent runner: one callable, run from N threads at once.
*   The runner takes on the four awkward parts of writing a concurrent test by
* hand. Starting every thread at once: threads made through std::thread do not
* start together, as scheduling jitters, so the runner holds each worker at a
* gate (DSimultaneousStart) until all have checked in, then opens it. Joining
* within a timeout: real concurrent bugs deadlock, and a join with no timeout
* deadlocks the framework beside the bug, so the runner enforces a hard
* timeout and reports the threads still alive as failures. Gathering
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
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_concurrent.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.09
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
    #include <chrono>      // std::chrono::duration
    #include <functional>  // std::function
    #include <memory>      // std::make_shared
    #include <vector>      // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../test_common.hpp"            // DTestTypeId
#include "../test_object.hpp"            // DBasicTest
#include "./test_thread.hpp"             // DTestThread, DTestThreadGroup
#include "./test_sync.hpp"               // DSimultaneousStart, DTestBarrier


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
//     threadsafe_counter<int, exclusive_lock_policy> ctr;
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
     */
    DConcurrentRunReport run()
    {
        DConcurrentRunReport report{};
        const size_type      total      = thread_count();
        bool                 all_joined = true;

        // nothing to run, or a thread without a worker
        if (!m_workers_ready(total))
        {
            report.outcome = DConcurrentRunOutcome::not_started;

            return report;
        }

        report.thread_count = total;

        DTestThreadGroup   group{};
        DSimultaneousStart start(total);

        m_spawn(group,
                start,
                total);

        const auto wall_start = clock_type::now();

        group.start_all();

        // open the gate once every thread has reached it
        if (m_use_simultaneous_start)
        {
            start.wait_until_ready();
            start.signal();
        }

        // join, within the timeout when there is one
        if (m_join_timeout != duration_type::zero())
        {
            all_joined = group.try_join_all_for(m_join_timeout);
        }
        else
        {
            group.join_all();
        }

        report.wall_clock = clock_type::now() - wall_start;

        m_collect(group,
                  total,
                  report);

        report.outcome = m_outcome_of(report,
                                      all_joined);

        return report;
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

    /**
     * @brief Makes the threads in `_group`, each worker wrapped in the
     *        handshake of a simultaneous start when that is on.
     *
     * @warning Allocates.
     *
     * @param[in,out] _group  the group the threads join.
     * @param[in,out] _start  the gate; it must outlive the threads.
     * @param[in]     _total  how many threads.
     */
    void m_spawn(
        DTestThreadGroup&   _group,
        DSimultaneousStart& _start,
        size_type           _total
    ) const
    {
        DSimultaneousStart* const gate = &_start;

        // each thread, with its worker
        for (size_type i = 0; i < _total; ++i)
        {
            const worker_fn user_worker = m_worker_for(i);

            // the worker waits at the gate first
            if (m_use_simultaneous_start)
            {
                const worker_fn wrapped = [gate, user_worker](size_type _id)
                {
                    gate->ready_and_go();

                    user_worker(_id);
                };

                _group.emplace(i,
                               wrapped);
            }
            else
            {
                _group.emplace(i,
                               user_worker);
            }
        }

        return;
    }

    /**
     * @brief Gathers each thread's state into `_report`: its own report, and
     *        the counts of those that finished, threw and live on.
     *
     * @warning Allocates.
     *
     * @param[in,out] _group   the threads.
     * @param[in]     _total   how many.
     * @param[in,out] _report  the report.
     */
    static
    void m_collect(
        DTestThreadGroup&     _group,
        size_type             _total,
        DConcurrentRunReport& _report
    )
    {
        // each thread
        for (size_type i = 0; i < _total; ++i)
        {
            DTestThread&  thread = _group.at(i);
            DThreadReport row{};

            row.id          = thread.id();
            row.name        = thread.name();
            row.final_state = thread.state();
            row.failed      = thread.failed();
            row.elapsed     = thread.elapsed();

            // it threw: the first exception is kept
            if (thread.failed())
            {
                row.exception_message = thread.exception_what();
                ++_report.failed_count;

                // none was kept yet
                if (!_report.first_exception)
                {
                    _report.first_exception = thread.exception();
                }
            }

            // it finished
            if (thread.completed())
            {
                ++_report.completed_count;
            }

            // it lives on
            if (thread.is_running())
            {
                ++_report.surviving_count;
            }

            _report.threads.push_back(static_cast<DThreadReport&&>(row));
        }

        return;
    }

    /**
     * @brief Gives a run's outcome from its counts.
     *
     * @param[in] _report      the report, gathered.
     * @param[in] _all_joined  whether every thread joined in time.
     * @return timed_out, thread_threw, success or unknown, in that order.
     */
    static
    DConcurrentRunOutcome m_outcome_of(
        const DConcurrentRunReport& _report,
        bool                        _all_joined
    ) D_NOEXCEPT
    {
        // a thread outlived the timeout
        if (!_all_joined)
        {
            return DConcurrentRunOutcome::timed_out;
        }

        // a thread threw
        if (_report.failed_count > 0)
        {
            return DConcurrentRunOutcome::thread_threw;
        }

        // every thread finished
        if (_report.completed_count == _report.thread_count)
        {
            return DConcurrentRunOutcome::success;
        }

        return DConcurrentRunOutcome::unknown;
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
     *
     * @warning Allocates.
     *
     * @return the report of the whole pipeline.
     */
    DConcurrentRunReport run()
    {
        DConcurrentRunner            runner(m_thread_count);
        const auto                   barrier =
            std::make_shared<DTestBarrier>(m_thread_count);
        const std::vector<phase_fn>& phases = m_phases;

        runner.set_join_timeout(m_join_timeout);

        runner.set_worker([barrier, &phases](std::size_t _tid)
        {
            // each phase, then the barrier
            for (std::size_t p = 0; p < phases.size(); ++p)
            {
                phases[p](_tid,
                          p);

                barrier->arrive_and_wait();
            }
        });

        return runner.run();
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
