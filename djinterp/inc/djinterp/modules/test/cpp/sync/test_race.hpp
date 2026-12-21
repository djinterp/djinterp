/*******************************************************************************
* djinterp [test.sync]                                             test_race.hpp
*
* Probing for races, and recording linearization, for DTest's threads.
*   A data race cannot be detected reliably without a tool at run time such
* as TSAN: the standard makes any racing read and write undefined behaviour,
* which may give any result. But three things catch the bugs in practice.
* Race probes: many threads hammer a location that is not atomic for a long
* time, and when the final value that sequential reasoning expects is not the
* one seen, a race occurred; the probe runs many times, to miss fewer. Checks
* of atomicity: whether an operation said to be atomic looks so from outside,
* by taking snapshots of the state from many threads and checking that no
* state in between is ever seen. Recording linearization: threads record the
* start, the end, the operation, its arguments and its result for each
* operation, and afterwards the record can be analysed for serializability:
* is there a sequential order of the operations that agrees with both the
* times and the results seen?
*
*   The parts:
*
*     DRaceProbe          drives N threads against a value that is not
*                         atomic, and reports how often its final value
*                         was wrong
*     DAtomicityObserver  takes snapshots of the states in between
*     DLinearizationLog   a log of operations and their times, only added to
*     DConsistencyCheck   checks a log, afterwards, for sequential
*                         consistency
*
*   It needs C++11.
*
*   THE C BENEATH. Each part runs on the C's (c/sync/test_race.h): its probe,
* its observers, its log and its check. The C++ adds what C cannot say:
* std::function for each step, observers templated on their snapshot, logs of
* std::string with std::chrono times, and exceptions. An exception from a
* step stays on the C++ side: from an operation it is evidence of a race,
* from a look or an invariant a state not allowed, and from a probe's setup
* it ends the probe and leaves run(). The log's strings go to the C with
* their lengths, so they come back whole, a NUL among them too. Code that
* uses them links djinterp_c_test_sync.
*
* HOW TO USE
* ----------
*   Probe a suspected race with a DRaceProbe, record operations in a
* DLinearizationLog, and check atomicity with a DAtomicityObserver; each report
* converts to a DBasicTest.
*
* OPTIONS
* -------
*   The probe's operations, iterations and invariant, given to the probe.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_race.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RACE PROBE
    --------------
2.  THE ATOMICITY OBSERVER
    ----------------------
3.  THE LINEARIZATION LOG
    ---------------------
4.  THE CONSISTENCY CHECK
    ---------------------
5.  THE FACTORY
    -----------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_RACE_HPP
#define DJINTERP_TEST_SYNC_TEST_RACE_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the closed_interval.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <atomic>        // std::atomic
    #include <chrono>        // std::chrono::duration
    #include <cstdlib>       // std::free
    #include <exception>     // std::exception_ptr
    #include <functional>    // std::function
    #include <memory>        // std::unique_ptr
    #include <mutex>         // std::mutex, std::lock_guard
    #include <new>           // std::bad_alloc
    #include <system_error>  // std::system_error
    #include <vector>        // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"       // framework root
#include "../../../../c/util/timer/timer.h"  // d_clock_ns
#include "../test_common.hpp"                // DTestTypeId
#include "../test_object.hpp"                // DBasicTest
#include "./test_thread.hpp"                 // DTestThread
#include "../../c/sync/test_race.h"          // the C probe, observers, log
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TEST

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    /**
     * @brief Gives a duration in whole nanoseconds for the C: a negative
     *        one is zero, which the C waits for ever on, as the C++ did.
     *
     * @param[in] _duration  the duration.
     * @return the nanoseconds.
     */
    D_INLINE
    uint64_t
    race_ns(
        DTestThread::duration_type _duration
    )
    {
        const long long count = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                _duration).count());

        return (count > 0) ? static_cast<uint64_t>(count)
                           : 0u;
    }

    /**
     * @brief Throws what std::mutex throws when the system cannot give one.
     */
    [[noreturn]] D_INLINE
    void
    race_no_resource()
    {
        throw std::system_error(
            std::make_error_code(std::errc::resource_unavailable_try_again));
    }

NS_END  // internal


//==============================================================================
// 1.  THE RACE PROBE
//==============================================================================

// DRaceProbeReport
//   struct: what a race probe found.
struct DRaceProbeReport : dj_test_race_probe_report
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of no runs.
     */
    DRaceProbeReport()
        : dj_test_race_probe_report()
    {}

    /**
     * @brief Gives how often the bug showed under this pattern of stress: a
     *        coarse estimate.
     *
     * @return the runs with evidence over the runs made; zero when none was
     *         made.
     */
    double probability_estimate() const D_NOEXCEPT
    {
        // no run to divide by
        if (runs_performed == 0)
        {
            return 0.0;
        }

        return static_cast<double>(runs_with_race_evidence) /
               static_cast<double>(runs_performed);
    }

    /**
     * @brief Says whether no run gave evidence of a race.
     *
     * @return `true` when none did.
     */
    bool success() const D_NOEXCEPT
    {
        return !any_evidence;
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "race_probe" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "race_probe"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "no race evidence observed"
                                   : "race evidence observed");

        return test;
    }

    // the counts are the C face's: runs_performed,
    // runs_with_race_evidence, total_thread_iterations, any_evidence
};

// DRaceProbe
//   class: drives a workload many times across many threads, and checks that
// an invariant the caller gives holds at the end of each run; a run that
// breaks it counts as evidence of a race.
//
//   A counter that is not atomic:
//
//     int counter = 0;
//     DRaceProbe probe;
//     probe.set_thread_count(8);
//     probe.set_iterations_per_thread(1000);
//     probe.set_runs(20);
//     probe.set_setup([&counter]() { counter = 0; });
//     probe.set_operation([&counter](std::size_t, std::size_t) {
//         ++counter;  // racy on purpose
//     });
//     probe.set_invariant([&counter]() {
//         return (counter == 8 * 1000);
//     });
//     auto report = probe.run();
//     // a counter that is not atomic should give any_evidence == true
class DRaceProbe
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using setup_fn      = std::function<void()>;
    using operation_fn  = std::function<void(size_type /*tid*/,
                                             size_type /*iter*/)>;
    using invariant_fn  = std::function<bool()>;

    /**
     * @brief Makes a probe of 2 threads, 1000 iterations and 10 runs, with
     *        nothing to run and no timeout.
     */
    DRaceProbe()
        : m_thread_count(2),
          m_iterations(1000),
          m_runs(10),
          m_setup(),
          m_operation(),
          m_invariant(),
          m_join_timeout(duration_type::zero())
    {}

    DRaceProbe(
        const DRaceProbe&
    ) = delete;
    DRaceProbe& operator=(
        const DRaceProbe&
    ) = delete;
    DRaceProbe(
        DRaceProbe&&
    ) = default;
    DRaceProbe& operator=(
        DRaceProbe&&
    ) = default;

    /**
     * @brief Sets how many threads run.
     *
     * @param[in] _count  how many.
     */
    void set_thread_count(
        size_type _count
    ) D_NOEXCEPT
    {
        m_thread_count = _count;

        return;
    }

    /**
     * @brief Sets how many times each thread runs the operation in a run.
     *
     * @param[in] _iterations  how many.
     */
    void set_iterations_per_thread(
        size_type _iterations
    ) D_NOEXCEPT
    {
        m_iterations = _iterations;

        return;
    }

    /**
     * @brief Sets how many runs the probe makes.
     *
     * @param[in] _runs  how many.
     */
    void set_runs(
        size_type _runs
    ) D_NOEXCEPT
    {
        m_runs = _runs;

        return;
    }

    /**
     * @brief Sets what runs before each run.
     *
     * @warning Allocates.
     *
     * @param[in] _setup  the setup, moved in.
     */
    void set_setup(
        setup_fn _setup
    )
    {
        m_setup = static_cast<setup_fn&&>(_setup);

        return;
    }

    /**
     * @brief Sets the operation each iteration runs.
     *
     * @warning Allocates.
     *
     * @param[in] _op  the operation, moved in.
     */
    void set_operation(
        operation_fn _op
    )
    {
        m_operation = static_cast<operation_fn&&>(_op);

        return;
    }

    /**
     * @brief Sets the invariant checked after each run.
     *
     * @warning Allocates.
     *
     * @param[in] _invariant  the invariant, moved in.
     */
    void set_invariant(
        invariant_fn _invariant
    )
    {
        m_invariant = static_cast<invariant_fn&&>(_invariant);

        return;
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
        m_join_timeout = std::chrono::duration_cast<duration_type>(_timeout);

        return;
    }

    /**
     * @brief Makes the runs on the C's probe, checking the invariant after
     *        each.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no thread, iteration, run,
     *         operation or invariant.
     * @throw what the setup threw; the probe stops there.
     */
    DRaceProbeReport run()
    {
        DRaceProbeReport                  report{};
        struct dj_test_race_probe_options options =
            D_TEST_RACE_PROBE_OPTIONS_INIT;
        std::unique_ptr<DProbeState>      state;
        std::exception_ptr                failure;

        // nothing to run
        if ( (m_thread_count == 0)  ||
             (m_iterations == 0)    ||
             (m_runs == 0)          ||
             (!m_operation)         ||
             (!m_invariant) )
        {
            return report;
        }

        state.reset(new DProbeState(m_setup,
                                    m_operation,
                                    m_invariant));
        options.thread_count    = m_thread_count;
        options.iterations      = m_iterations;
        options.runs            = m_runs;
        options.setup           = m_setup ? &DRaceProbe::m_setup_c
                                          : NULL;
        options.operation       = &DRaceProbe::m_operation_c;
        options.invariant       = &DRaceProbe::m_invariant_c;
        options.context         = state.get();
        options.join_timeout_ns = internal::race_ns(m_join_timeout);

        (void)d_test_race_probe_run(&options,
                                    &report);
        failure = state->failure;

        // a thread the timeout left behind may still use the state
        if ( (options.join_timeout_ns != 0u) &&
             (report.any_evidence) )
        {
            (void)state.release();
        }

        // the setup threw
        if (failure)
        {
            std::rethrow_exception(failure);
        }

        return report;
    }

private:
    // DProbeState
    //   struct: what the C's steps call, and what the setup threw.
    struct DProbeState
    {
        DProbeState(
            const setup_fn&     _setup,
            const operation_fn& _operation,
            const invariant_fn& _invariant
        )
            : setup(_setup),
              operation(_operation),
              invariant(_invariant),
              failure(),
              stopped(false)
        {}

        setup_fn           setup;      // before each run
        operation_fn       operation;  // each iteration
        invariant_fn       invariant;  // after each run
        std::exception_ptr failure;    // what the setup threw
        std::atomic<bool>  stopped;    // the setup threw: the rest is idle
    };

    /**
     * @brief The C's setup: the C++ setup, unless one threw before; what it
     *        throws is kept, and stops the probe.
     *
     * @param[in] _context  the probe's state.
     */
    static void m_setup_c(
        void* _context
    )
    {
        DProbeState* const state = static_cast<DProbeState*>(_context);

        // a setup threw: nothing more runs
        if (state->stopped.load())
        {
            return;
        }

        // nothing may leave through the C's frames
        try
        {
            state->setup();
        }
        catch (...)
        {
            state->failure = std::current_exception();
            state->stopped.store(true);
        }

        return;
    }

    /**
     * @brief The C's operation: the C++ operation; one that throws fails,
     *        which is evidence.
     *
     * @param[in] _id         the thread's index.
     * @param[in] _iteration  the iteration.
     * @param[in] _context    the probe's state.
     * @return `false` when the operation threw.
     */
    static bool m_operation_c(
        size_t _id,
        size_t _iteration,
        void*  _context
    )
    {
        DProbeState* const state = static_cast<DProbeState*>(_context);

        // a setup threw: nothing more runs
        if (state->stopped.load(std::memory_order_relaxed))
        {
            return true;
        }

        // nothing may leave through the C's frames
        try
        {
            state->operation(_id,
                             _iteration);
        }
        catch (...)
        {
            return false;
        }

        return true;
    }

    /**
     * @brief The C's invariant, on the calling thread, where nothing contends
     *        by now: the C++ invariant; one that throws does not hold.
     *
     * @param[in] _context  the probe's state.
     * @return whether it holds.
     */
    static bool m_invariant_c(
        void* _context
    )
    {
        DProbeState* const state = static_cast<DProbeState*>(_context);

        // a setup threw: nothing more runs
        if (state->stopped.load())
        {
            return true;
        }

        // nothing may leave through the C's frames
        try
        {
            return state->invariant();
        }
        catch (...)
        {
            return false;
        }
    }

    size_type     m_thread_count;  // how many threads
    size_type     m_iterations;    // how many times on each, a run
    size_type     m_runs;          // how many runs
    setup_fn      m_setup;         // what runs before each run
    operation_fn  m_operation;     // what each iteration runs
    invariant_fn  m_invariant;     // what must hold after each run
    duration_type m_join_timeout;  // zero waits for ever
};


//==============================================================================
// 2.  THE ATOMICITY OBSERVER
//==============================================================================

// DAtomicityObserverReport
//   struct: what an observation of atomicity found.
struct DAtomicityObserverReport : dj_test_observer_report
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of no observations.
     */
    DAtomicityObserverReport()
        : dj_test_observer_report()
    {}

    /**
     * @brief Says whether no forbidden state was seen.
     *
     * @return `true` when none was.
     */
    bool success() const D_NOEXCEPT
    {
        return (forbidden_state_observations == 0);
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "atomicity" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "atomicity"
    ) const
    {
        const bool passed = success();
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "only allowed states observed"
                                   : "intermediate state observed: not "
                                     "atomic");

        return test;
    }

    // the counts are the C face's: total_observations,
    // allowed_state_observations, forbidden_state_observations
};

// DAtomicityObserver
//   class: makes N observer threads that take a snapshot of a value again and
// again through a reader the caller gives, sort each by a predicate the
// caller gives, and count each kind. When the operation under test should be
// atomic, the predicate is true for the states that may be seen (those in
// between that are valid, and the final ones); a false one means a torn read
// or a partial update: the operation is not atomic. Snapshot is the type the
// reader gives.
//
//   Torn writes on a field of 64 bits:
//
//     re_std::uint64_t field = 0;
//     DAtomicityObserver<re_std::uint64_t> obs;
//     obs.set_observer_count(4);
//     obs.set_observation_count(100000);
//     obs.set_reader([&field]() { return field; });
//     obs.set_allowed([](re_std::uint64_t v) {
//         return (v == 0 || v == 0xAAAA'AAAA'AAAA'AAAAull);
//     });
//     // ... a writer thread swaps field between the two values ...
//     auto report = obs.run_observers();
template<typename Snapshot>
class DAtomicityObserver
{
public:
    using size_type     = std::size_t;
    using snapshot_type = Snapshot;
    using reader_fn     = std::function<snapshot_type()>;
    using allowed_fn    = std::function<bool(const snapshot_type&)>;

    /**
     * @brief Makes an observer of 2 threads and 10000 observations each, with
     *        no reader, no predicate and no timeout.
     */
    DAtomicityObserver()
        : m_observer_count(2),
          m_observations(10000),
          m_reader(),
          m_allowed(),
          m_join_timeout(DTestThread::duration_type::zero())
    {}

    DAtomicityObserver(
        const DAtomicityObserver&
    ) = delete;
    DAtomicityObserver& operator=(
        const DAtomicityObserver&
    ) = delete;

    /**
     * @brief Sets how many observer threads run.
     *
     * @param[in] _count  how many.
     */
    void set_observer_count(
        size_type _count
    ) D_NOEXCEPT
    {
        m_observer_count = _count;

        return;
    }

    /**
     * @brief Sets how many snapshots each observer takes.
     *
     * @param[in] _observations  how many.
     */
    void set_observation_count(
        size_type _observations
    ) D_NOEXCEPT
    {
        m_observations = _observations;

        return;
    }

    /**
     * @brief Sets what takes a snapshot.
     *
     * @warning Allocates.
     *
     * @param[in] _reader  the reader, moved in.
     */
    void set_reader(
        reader_fn _reader
    )
    {
        m_reader = static_cast<reader_fn&&>(_reader);

        return;
    }

    /**
     * @brief Sets what says a snapshot's state may be seen.
     *
     * @warning Allocates.
     *
     * @param[in] _allowed  the predicate, moved in.
     */
    void set_allowed(
        allowed_fn _allowed
    )
    {
        m_allowed = static_cast<allowed_fn&&>(_allowed);

        return;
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
     * @brief Launches the C's observers, each taking and sorting its
     *        snapshots, and reports. It runs beside a writer the caller sets
     *        going.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no observer, observation,
     *         reader or predicate.
     */
    DAtomicityObserverReport run_observers()
    {
        DAtomicityObserverReport        report{};
        struct dj_test_observer_options options =
            D_TEST_OBSERVER_OPTIONS_INIT;
        std::unique_ptr<DObserverState> state;
        bool                            ran = false;

        // nothing to run
        if ( (m_observer_count == 0)  ||
             (m_observations == 0)    ||
             (!m_reader)              ||
             (!m_allowed) )
        {
            return report;
        }

        state.reset(new DObserverState(m_reader,
                                       m_allowed));
        options.observer_count  = m_observer_count;
        options.observations    = m_observations;
        options.look            = &DAtomicityObserver::m_look_c;
        options.context         = state.get();
        options.join_timeout_ns = internal::race_ns(m_join_timeout);

        ran = d_test_observer_run(&options,
                                  &report);

        // an observer the timeout left behind may still look
        if ( (!ran) &&
             (options.join_timeout_ns != 0u) )
        {
            (void)state.release();
        }

        return report;
    }

private:
    // DObserverState
    //   struct: what the C's looks call.
    struct DObserverState
    {
        DObserverState(
            const reader_fn&  _reader,
            const allowed_fn& _allowed
        )
            : reader(_reader),
              allowed(_allowed)
        {}

        reader_fn  reader;   // takes a snapshot
        allowed_fn allowed;  // sorts it
    };

    /**
     * @brief The C's look: a snapshot taken and sorted; a reader or a
     *        predicate that throws saw a state not allowed.
     *
     * @param[in] _context  the observer's state.
     * @return whether the state may be seen.
     */
    static bool m_look_c(
        void* _context
    )
    {
        const DObserverState* const state =
            static_cast<const DObserverState*>(_context);

        // nothing may leave through the C's frames
        try
        {
            const snapshot_type snap = state->reader();

            return state->allowed(snap);
        }
        catch (...)
        {
            return false;
        }
    }

    size_type                  m_observer_count;  // how many observers
    size_type                  m_observations;    // the snapshots each
    reader_fn                  m_reader;          // takes a snapshot
    allowed_fn                 m_allowed;         // sorts it
    DTestThread::duration_type m_join_timeout;    // zero waits for ever
};


//==============================================================================
// 3.  THE LINEARIZATION LOG
//==============================================================================

// DLinearizationEvent
//   struct: one operation recorded in the log.
struct DLinearizationEvent
{
    using size_type  = std::size_t;
    using clock_type = DTestThread::clock_type;
    using time_point = DTestThread::time_point;

    /**
     * @brief Makes an empty event.
     */
    DLinearizationEvent()
        : thread_id(0),
          op_name(),
          args(),
          result(),
          invoked_at(),
          completed_at()
    {}

    size_type   thread_id;     // the thread that ran it
    std::string op_name;       // the operation's name
    std::string args;          // its arguments, in a form the caller picks
    std::string result;        // its result, likewise
    time_point  invoked_at;    // when it began
    time_point  completed_at;  // when it ended
};

// DLinearizationLog
//   class: a log of operations and their times, only added to. Threads call
// begin_event before an operation and end_event after it, and the log keeps
// the interval of each.
//
//   The classic test of linearizability asks whether there is a total order of
// the events, each placed somewhere in its interval, that agrees with the
// results recorded. Checking it in full is NP-hard in general, though well
// studied for particular data structures; this log gives the raw data, and
// DConsistencyCheck below a basic check of sequential consistency.
//
//     DLinearizationLog log;
//
//     // in a worker:
//     auto h = log.begin_event(tid, "push", "42");
//     q.push(42);
//     log.end_event(h, "ok");
//
//     // afterwards:
//     auto events = log.snapshot();
//     // ... to a checker ...
class DLinearizationLog
{
public:
    using size_type  = std::size_t;
    using clock_type = DTestThread::clock_type;
    using time_point = DTestThread::time_point;

    // DEventHandle
    //   struct: the token begin_event gives, for end_event.
    struct DEventHandle
    {
        size_type index;  // the event's place in the log
    };

    /**
     * @brief Makes an empty log.
     *
     * @throw std::system_error when the C's mutex could not be had.
     */
    DLinearizationLog()
        : m_mutex(),
          m_log(),
          m_offset_ns(m_clock_offset())
    {
        // its mutex could not be made
        if (!d_test_lin_log_init(&m_log))
        {
            internal::race_no_resource();
        }

        return;
    }

    /**
     * @brief Gives back what the C holds; no thread may be adding to it.
     */
    ~DLinearizationLog()
    {
        d_test_lin_log_destroy(&m_log);

        return;
    }

    DLinearizationLog(
        const DLinearizationLog&
    ) = delete;
    DLinearizationLog& operator=(
        const DLinearizationLog&
    ) = delete;

    /**
     * @brief Records an operation's start.
     *
     * @warning Allocates.
     *
     * @param[in] _thread_id  the thread running it.
     * @param[in] _op_name    its name.
     * @param[in] _args       its arguments; none by default.
     * @return the handle for end_event.
     * @throw std::bad_alloc when memory could not be had.
     */
    DEventHandle begin_event(
        size_type   _thread_id,
        std::string _op_name,
        std::string _args = std::string()
    )
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        DEventHandle                handle{};

        handle.index = d_test_lin_log_begin_n(&m_log,
                                              _thread_id,
                                              _op_name.data(),
                                              _op_name.size(),
                                              _args.data(),
                                              _args.size());

        // memory could not be had
        if (handle.index == D_TEST_LIN_NO_EVENT)
        {
            throw std::bad_alloc();
        }

        return handle;
    }

    /**
     * @brief Records the end and the result of an operation that
     *        begin_event opened; a handle not the log's does nothing.
     *
     * @warning Allocates.
     *
     * @param[in] _handle  its handle.
     * @param[in] _result  its result; none by default.
     * @throw std::bad_alloc when the result could not be kept; the end is
     *        recorded anyway.
     */
    void end_event(
        DEventHandle _handle,
        std::string  _result = std::string()
    )
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // no event of the log's
        if (_handle.index == D_TEST_LIN_NO_EVENT)
        {
            return;
        }

        // the result could not be kept
        if (!d_test_lin_log_end_n(&m_log,
                                  _handle.index,
                                  _result.data(),
                                  _result.size()))
        {
            throw std::bad_alloc();
        }

        return;
    }

    /**
     * @brief Records an event of no length: both its times are now.
     *
     * @warning Allocates.
     *
     * @param[in] _thread_id  the thread that ran it.
     * @param[in] _op_name    its name.
     * @param[in] _result     its result; none by default.
     * @throw std::bad_alloc when memory could not be had.
     */
    void record_event(
        size_type   _thread_id,
        std::string _op_name,
        std::string _result = std::string()
    )
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        const uint64_t              now = d_clock_ns();

        // memory could not be had
        if (!d_test_lin_log_record_n(&m_log,
                                     _thread_id,
                                     _op_name.data(),
                                     _op_name.size(),
                                     "",
                                     0u,
                                     _result.data(),
                                     _result.size(),
                                     now,
                                     now))
        {
            throw std::bad_alloc();
        }

        return;
    }

    /**
     * @brief Gives a copy of the events, in the order they began; safe from
     *        any thread. An event not yet ended has no result, and ended at
     *        the clock's epoch.
     *
     * @warning Allocates.
     *
     * @return the events.
     * @throw std::bad_alloc when memory could not be had.
     */
    std::vector<DLinearizationEvent> snapshot() const
    {
        std::lock_guard<std::mutex>      lock(m_mutex);
        std::vector<DLinearizationEvent> out{};
        size_type                        n      = 0;
        struct dj_test_lin_event* const  events =
            d_test_lin_log_snapshot(&m_log,
                                    &n);

        // events there, but not copied out
        if ( (events == NULL) &&
             (d_test_lin_log_size(&m_log) != 0u) )
        {
            throw std::bad_alloc();
        }

        // each event, in C++; the C's array goes back either way
        try
        {
            out.reserve(n);

            for (size_type i = 0; i < n; ++i)
            {
                out.push_back(m_event(events[i]));
            }
        }
        catch (...)
        {
            std::free(events);

            throw;
        }

        std::free(events);

        return out;
    }

    /**
     * @brief Gives how many events the log holds.
     *
     * @return the count.
     */
    size_type size() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        return d_test_lin_log_size(&m_log);
    }

    /**
     * @brief Empties the log.
     */
    void clear()
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        d_test_lin_log_clear(&m_log);

        return;
    }

private:
    friend class DConsistencyCheck;

    /**
     * @brief Gives how far the steady clock is ahead of d_clock_ns, taken
     *        once, so every time of a log maps the same way.
     *
     * @return the nanoseconds; negative when behind.
     */
    static long long m_clock_offset()
    {
        const long long steady = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                clock_type::now().time_since_epoch()).count());

        return steady - static_cast<long long>(d_clock_ns());
    }

    /**
     * @brief Gives a time of d_clock_ns on the steady clock.
     *
     * @param[in] _ns  the time.
     * @return the time point.
     */
    time_point m_time(
        uint64_t _ns
    ) const
    {
        return time_point(
            std::chrono::duration_cast<clock_type::duration>(
                std::chrono::nanoseconds(static_cast<long long>(_ns) +
                                         m_offset_ns)));
    }

    /**
     * @brief Gives a C string of the log's as a std::string, every byte of
     *        it, a 0 among them too.
     *
     * @warning Allocates.
     *
     * @param[in] _text    the bytes, or `NULL` for none.
     * @param[in] _length  how many.
     * @return the string.
     */
    static std::string m_text(
        const char* _text,
        std::size_t _length
    )
    {
        return (_text != NULL) ? std::string(_text,
                                             _length)
                               : std::string();
    }

    /**
     * @brief Gives a C event as a C++ one.
     *
     * @warning Allocates.
     *
     * @param[in] _event  the C event.
     * @return the event.
     */
    DLinearizationEvent m_event(
        const struct dj_test_lin_event& _event
    ) const
    {
        DLinearizationEvent event{};

        event.thread_id  = _event.thread_id;
        event.op_name    = m_text(_event.op_name,
                                  _event.op_name_length);
        event.args       = m_text(_event.args,
                                  _event.args_length);
        event.result     = m_text(_event.result,
                                  _event.result_length);
        event.invoked_at = m_time(_event.invoked_ns);

        // ended: its time; not yet: the epoch, as a fresh event's
        if (_event.completed_ns != 0u)
        {
            event.completed_at = m_time(_event.completed_ns);
        }

        return event;
    }

    mutable std::mutex             m_mutex;      // each C call runs in it
    mutable struct dj_test_lin_log m_log;        // the C beneath
    long long                      m_offset_ns;  // steady less d_clock_ns
};


//==============================================================================
// 4.  THE CONSISTENCY CHECK
//==============================================================================

// DConsistencyCheckReport
//   struct: what an analysis of sequential consistency found.
struct DConsistencyCheckReport : dj_test_consistency_report
{
    using size_type = std::size_t;

    /**
     * @brief Makes a report of nothing examined: consistent.
     */
    DConsistencyCheckReport()
        : dj_test_consistency_report()
    {
        consistent = true;
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "consistency" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "consistency"
    ) const
    {
        const bool passed = consistent;
        DBasicTest test(_type_id,
                        passed);

        test.metadata().set("name",
                            _name);
        test.metadata().set("message",
                            passed ? "events are sequentially consistent"
                                   : "consistency violation observed");

        return test;
    }

    // the counts are the C face's: events_examined, ordering_violations,
    // interval_violations, consistent
};

// DConsistencyCheck
//   class: a basic check of sequential consistency on a DLinearizationLog. It
// checks two structural properties. That each interval is valid: each event
// ends no earlier than it begins. That each thread keeps its program order:
// within one thread, an operation begins no earlier than the one before it
// ended; this catches a corrupt log (a handle used twice, say), and is a
// necessary condition of sequential consistency. Checking linearizability in
// full is NP-hard, and particular to each data structure, and is beyond this
// check on purpose; a caller can take the log's snapshot to a checker made
// for it.
class DConsistencyCheck
{
public:
    using size_type = std::size_t;

    /**
     * @brief Checks `_log`, with the C's check.
     *
     * @warning Allocates.
     *
     * @param[in] _log  the log.
     * @return the report.
     * @throw std::bad_alloc when the events could not be copied out.
     *
     * The order of each thread is checked by comparing each event with the
     * last event of its thread before it: a plain O(N*T) scan, fine for
     * diagnosing tests.
     */
    DConsistencyCheckReport check(
        const DLinearizationLog& _log
    ) const
    {
        std::lock_guard<std::mutex> lock(_log.m_mutex);
        DConsistencyCheckReport     report{};

        // the events could not be copied out
        if (!d_test_consistency_check(&_log.m_log,
                                      &report))
        {
            throw std::bad_alloc();
        }

        return report;
    }
};


//==============================================================================
// 5.  THE FACTORY
//==============================================================================

/**
 * @brief Makes a DRaceProbe, ready to run.
 *
 * @warning Allocates.
 *
 * @tparam    Op             the operation's type.
 * @tparam    Inv            the invariant's type.
 * @param[in] _thread_count  how many threads.
 * @param[in] _iterations    how many times on each, a run.
 * @param[in] _runs          how many runs.
 * @param[in] _operation     the operation.
 * @param[in] _invariant     the invariant.
 * @return the probe.
 */
template<typename Op,
         typename Inv>
inline
DRaceProbe
make_race_probe(
    std::size_t _thread_count,
    std::size_t _iterations,
    std::size_t _runs,
    Op&&        _operation,
    Inv&&       _invariant
)
{
    DRaceProbe probe{};

    probe.set_thread_count(_thread_count);
    probe.set_iterations_per_thread(_iterations);
    probe.set_runs(_runs);
    probe.set_operation(
        DRaceProbe::operation_fn(static_cast<Op&&>(_operation)));
    probe.set_invariant(
        DRaceProbe::invariant_fn(static_cast<Inv&&>(_invariant)));

    return probe;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_TEST_RACE_HPP
