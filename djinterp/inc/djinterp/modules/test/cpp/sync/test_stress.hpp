/*******************************************************************************
* djinterp [test.sync]                                           test_stress.hpp
*
* DTest's harness for stress: many operations, on many threads.
*   It drives a set of operations many times across many threads, with a
* limit of iterations or of time, a weighted random mix of operations, and a
* seed for the random numbers, so a failure can be run again.
*
*   Stress is about volume and variation. A bug that shows once in 10,000
* interleavings will not be caught by one deterministic run. This harness
* multiplies an operation by tens of thousands of runs across many threads,
* each thread choosing its next operation by a weighted random draw, and
* reports the result as one DTestObject.
*
*   The parts:
*
*     DStressRunner  drives one operation a fixed number of times
*     DTimedStress   drives it for a time (N seconds)
*     DChaosRunner   drives a random mix of operations
*     DStressOp      a named operation, with its weight and its callable,
*                    for DChaosRunner
*     DStressReport  the counts of each operation, the iterations in all,
*                    the errors
*
*   Runs can be repeated. DChaosRunner takes a seed of 64 bits; given the
* same seed and the same operations, two runs choose the same operations in
* the same order on each thread (the threads interleave differently each
* time, but each thread's own stream of operations is deterministic).
*
*   It runs on its C face, test_stress.h: each run is a C stress run, which
* counts the operations in a block of its own, each operation called through
* the C; an operation that throws ends its thread as a failure, and its
* exception is kept. A mix draws through the C's generator, so a seed picks
* the same operations in both. A run that times out returns at its timeout,
* its living threads on their own copy of the operations; what those
* capture by reference must outlive them. It links djinterp_c_test_sync.
*   It needs C++11.
*
* HOW TO USE
* ----------
*   Add operations to a DStressRunner (or a DTimedStress), set the threads and
* iterations, and run; a failing run is re-runnable from its seed.
*
* OPTIONS
* -------
*   The thread count, iterations or duration, the op mix, the RNG seed and the
* join timeout and grace, each set on the runner.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/sync/test_stress.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  A FIXED NUMBER OF ITERATIONS
    ----------------------------
3.  FOR A TIME
    ----------
4.  AN OPERATION
    ------------
5.  A WEIGHTED MIX
    --------------
6.  THE FACTORIES
    -------------
*/

#ifndef DJINTERP_TEST_SYNC_TEST_STRESS_HPP
#define DJINTERP_TEST_SYNC_TEST_STRESS_HPP 1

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
    #include <chrono>      // std::chrono::duration_cast
    #include <climits>     // UINT_MAX
    #include <exception>   // std::exception_ptr, std::current_exception
    #include <functional>  // std::function
    #include <memory>      // std::shared_ptr, std::make_shared
    #include <vector>      // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../test_common.hpp"            // DTestTypeId
#include "../test_object.hpp"            // DBasicTest
#include "./test_thread.hpp"             // DTestThread
#include "./test_concurrent.hpp"         // DConcurrentRunReport
#include "../../c/sync/test_stress.h"    // d_test_stress_run
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TEST

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// DStressReport
//   struct: what a stress run comes to: the DConcurrentRunReport beneath it,
// with the counts stress adds (the operations run, in all and on each
// thread, and, for DChaosRunner, of each operation).
struct DStressReport
{
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;

    /**
     * @brief Makes an empty report.
     */
    DStressReport()
        : underlying(),
          total_ops(0),
          ops_per_thread(),
          ops_per_kind(),
          op_names(),
          wall_clock(duration_type::zero())
    {}

    /**
     * @brief Says whether the run beneath succeeded.
     *
     * @return `true` when it did.
     */
    bool success() const D_NOEXCEPT
    {
        return underlying.success();
    }

    /**
     * @brief Gives the run's throughput.
     *
     * @return operations a second; zero when the run took no time (as a run
     *         that did nothing does).
     */
    double ops_per_second() const D_NOEXCEPT
    {
        const double seconds =
            std::chrono::duration_cast<std::chrono::duration<double>>(
                wall_clock).count();

        // no time to divide by
        if (seconds <= 0.0)
        {
            return 0.0;
        }

        return static_cast<double>(total_ops) / seconds;
    }

    /**
     * @brief Turns the report into a DBasicTest for a test tree.
     *
     * @warning Allocates.
     *
     * @param[in] _type_id  the test's kind.
     * @param[in] _name     its name; "stress_run" by default.
     * @return the test.
     */
    DBasicTest to_test_object(
        DTestTypeId _type_id,
        const char* _name = "stress_run"
    ) const
    {
        DBasicTest test(_type_id,
                        success());

        test.metadata().set("name",
                            _name);

        // the message, by the outcome
        if (!success())
        {
            test.metadata().set("message",
                                "stress run reported failure");
        }
        else
        {
            test.metadata().set("message",
                                "stress run completed");
        }

        return test;
    }

    DConcurrentRunReport     underlying;      // the run beneath
    size_type                total_ops;       // the operations, in all
    std::vector<size_type>   ops_per_thread;  // on each thread
    std::vector<size_type>   ops_per_kind;    // of each one (chaos only)
    std::vector<std::string> op_names;        // their names (chaos only)
    duration_type            wall_clock;      // the run's time
};

NS_INTERNAL

    // DStressShared
    //   struct: what a stress run's threads share with the runner: the
    // operation, or the mix's operations, with a place for each kind's
    // context and name, and what each thread threw. The C run owns a counted
    // reference, given back when its last thread is done; the runner keeps
    // its own, to read the exceptions of the threads that failed.
    struct DStressShared
    {
        using operation_fn = std::function<void(std::size_t, std::size_t)>;

        // DKind
        //   struct: one kind's context, as the C hands it back.
        struct DKind
        {
            DStressShared* shared;  // the state it is part of
            std::size_t    index;   // which operation
        };

        std::vector<operation_fn>       operations;  // the one, or each kind
        std::vector<std::string>        names;       // each kind's name
        std::vector<DKind>              kinds;       // each kind's context
        std::vector<std::exception_ptr> exceptions;  // thread i's, if any
    };

    // DStressHandle
    //   type: a counted reference to a stress run's shared state; the C run
    // is handed one on the heap, and gives it back with stress_release.
    using DStressHandle = std::shared_ptr<DStressShared>;

    // DStressCReport
    //   struct: a C stress run's report, given back when this goes.
    struct DStressCReport
    {
        DStressCReport() = default;

        DStressCReport(
            const DStressCReport& _other
        ) = delete;

        DStressCReport& operator=(
            const DStressCReport& _other
        ) = delete;

        /**
         * @brief Gives back the C report's counts and records.
         */
        ~DStressCReport()
        {
            d_test_stress_report_free(&report);
        }

        struct dj_test_stress_report report =
            D_TEST_STRESS_REPORT_INIT;  // the C's
    };

    /**
     * @brief Runs operation `_index` of `_shared` for thread `_id`, keeping
     *        what it throws as the thread's failure.
     *
     * @param[in,out] _shared     the run's shared state.
     * @param[in]     _index      the operation's place.
     * @param[in]     _id         the thread's id.
     * @param[in]     _iteration  the iteration's index.
     * @return `false` when it threw.
     */
    inline
    bool
    stress_call(
        DStressShared& _shared,
        std::size_t    _index,
        std::size_t    _id,
        std::size_t    _iteration
    ) D_NOEXCEPT
    {
        D_TRY
        {
            _shared.operations[_index](_id,
                                       _iteration);
        }
        D_CATCH_ALL
        {
            _shared.exceptions[_id] = std::current_exception();

            return false;
        }

        return true;
    }

    /**
     * @brief The operation of a fixed or a timed run, as the C calls it.
     *
     * @param[in] _id         the thread's id.
     * @param[in] _iteration  the iteration's index.
     * @param[in] _handle     the run's DStressHandle.
     * @return `false` when the operation threw.
     */
    inline
    bool
    stress_operation(
        std::size_t _id,
        std::size_t _iteration,
        void*       _handle
    ) D_NOEXCEPT
    {
        return stress_call(**static_cast<DStressHandle*>(_handle),
                           0,
                           _id,
                           _iteration);
    }

    /**
     * @brief A kind of a mix, as the C calls it.
     *
     * @param[in] _id         the thread's id.
     * @param[in] _iteration  the iteration's index.
     * @param[in] _kind       the kind's DStressShared::DKind.
     * @return `false` when the kind threw.
     */
    inline
    bool
    stress_kind(
        std::size_t _id,
        std::size_t _iteration,
        void*       _kind
    ) D_NOEXCEPT
    {
        const DStressShared::DKind* const kind =
            static_cast<const DStressShared::DKind*>(_kind);

        return stress_call(*kind->shared,
                           kind->index,
                           _id,
                           _iteration);
    }

    /**
     * @brief Gives back the C run's reference, once it and every thread it
     *        started are done with it.
     *
     * @param[in] _handle  the run's DStressHandle, on the heap.
     */
    inline
    void
    stress_release(
        void* _handle
    ) D_NOEXCEPT
    {
        delete static_cast<DStressHandle*>(_handle);

        return;
    }

    /**
     * @brief Makes a stress run's shared state for `_threads` threads.
     *
     * @warning Allocates.
     *
     * @param[in] _threads  how many threads.
     * @return the state, with a place for each thread's exception.
     */
    inline
    DStressHandle
    stress_shared(
        std::size_t _threads
    )
    {
        const DStressHandle shared = std::make_shared<DStressShared>();

        shared->exceptions.resize(_threads);

        return shared;
    }

    /**
     * @brief Turns a C stress run's report into a DStressReport: the run
     *        beneath, with each failed thread's exception, and the counts.
     *
     * @warning Allocates.
     *
     * @param[in] _c       the C stress run's report.
     * @param[in] _shared  the run's shared state.
     * @return the report; its kinds' names are the shared state's.
     */
    inline
    DStressReport
    stress_report(
        const struct dj_test_stress_report& _c,
        const DStressShared&                _shared
    )
    {
        DStressReport report{};

        report.underlying = concurrent_report(_c.run,
                                              _shared.exceptions);
        report.total_ops  = _c.total_ops;
        report.wall_clock =
            std::chrono::duration_cast<DTestThread::duration_type>(
                std::chrono::nanoseconds(_c.wall_ns));

        if (_c.ops_per_thread != NULL)
        {
            report.ops_per_thread.assign(
                _c.ops_per_thread,
                _c.ops_per_thread + _c.run.thread_count);
        }

        // each kind's count and name
        for (std::size_t i = 0; i < _c.kind_count; ++i)
        {
            report.ops_per_kind.push_back(_c.ops_per_kind[i]);
            report.op_names.push_back(_shared.names[i]);
        }

        return report;
    }

NS_END  // internal


//==============================================================================
// 2.  A FIXED NUMBER OF ITERATIONS
//==============================================================================

// DStressRunner
//   class: drives one callable a fixed number of times on each of N threads.
// The callable takes the thread's id and the iteration's index.
//
//     threadsafe_counter<int, DExclusiveLockPolicy> counter;
//     DStressRunner stress;
//     stress.set_thread_count(8);
//     stress.set_iterations(10000);
//     stress.set_operation(
//         [&counter](std::size_t /*tid*/, std::size_t /*iter*/) {
//             counter.increment();
//         });
//     auto report = stress.run();
//     // counter.value() == 8 * 10000
class DStressRunner
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using clock_type    = DTestThread::clock_type;
    using operation_fn  = std::function<void(size_type /*tid*/,
                                             size_type /*iter*/)>;

    /**
     * @brief Makes a runner of one thread and 1000 iterations, with no
     *        operation and no timeout.
     */
    DStressRunner()
        : m_thread_count(1),
          m_iterations(1000),
          m_operation(),
          m_join_timeout(duration_type::zero())
    {}

    DStressRunner(
        const DStressRunner& _other
    ) = delete;
    DStressRunner& operator=(
        const DStressRunner& _other
    ) = delete;
    DStressRunner(
        DStressRunner&& _other
    ) = default;
    DStressRunner& operator=(
        DStressRunner&& _other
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
     * @brief Sets how many times each thread runs the operation; the total
     *        is the thread count times this.
     *
     * @param[in] _iterations  how many.
     */
    void set_iterations(
        size_type _iterations
    ) D_NOEXCEPT
    {
        m_iterations = _iterations;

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
     * @brief Gives how many threads run.
     *
     * @return the count.
     */
    size_type thread_count() const D_NOEXCEPT
    {
        return m_thread_count;
    }

    /**
     * @brief Gives how many times each thread runs the operation.
     *
     * @return the count.
     */
    size_type iterations() const D_NOEXCEPT
    {
        return m_iterations;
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
     * @brief Runs the workload and reports.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no thread, no iteration or no
     *         operation.
     * @throws std::system_error when a thread, or the memory for one, could
     *         not be had.
     */
    DStressReport run()
    {
        DStressReport report{};

        // nothing to run
        if ( (m_thread_count == 0)  ||
             (m_iterations == 0)    ||
             (!m_operation) )
        {
            return report;
        }

        const internal::DStressHandle shared =
            internal::stress_shared(m_thread_count);
        internal::DStressCReport      c{};
        struct dj_test_stress_options options = D_TEST_STRESS_OPTIONS_INIT;

        shared->operations.push_back(m_operation);

        options.thread_count    = m_thread_count;
        options.iterations      = m_iterations;
        options.operation       = &internal::stress_operation;
        options.join_timeout_ns =
            internal::concurrent_timeout_ns(m_join_timeout);
        options.release         = &internal::stress_release;
        options.context         = new internal::DStressHandle(shared);

        // the C gave the handle back, and started nothing
        if (!d_test_stress_run(&options,
                               &c.report))
        {
            internal::fail_resource("DStressRunner");
        }

        return internal::stress_report(c.report,
                                       *shared);
    }

private:
    size_type     m_thread_count;  // how many threads
    size_type     m_iterations;    // how many times on each
    operation_fn  m_operation;     // what each runs
    duration_type m_join_timeout;  // zero waits for ever
};


//==============================================================================
// 3.  FOR A TIME
//==============================================================================

// DTimedStress
//   class: drives the operation in a tight loop on each thread until a
// budget of time on the wall clock is spent: for "let it cook for 5 seconds
// and tell me what happened".
//
//     DTimedStress stress;
//     stress.set_thread_count(8);
//     stress.set_duration(std::chrono::seconds(5));
//     stress.set_operation([&q](std::size_t tid, std::size_t /*iter*/) {
//         if (tid % 2 == 0) q.push(42);
//         else              q.try_pop();
//     });
//     auto report = stress.run();
class DTimedStress
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using clock_type    = DTestThread::clock_type;
    using operation_fn  = DStressRunner::operation_fn;

    /**
     * @brief Makes a runner of one thread for one second, with no operation
     *        and no grace.
     */
    DTimedStress()
        : m_thread_count(1),
          m_duration(std::chrono::seconds(1)),
          m_operation(),
          m_join_grace(duration_type::zero())
    {}

    DTimedStress(
        const DTimedStress& _other
    ) = delete;
    DTimedStress& operator=(
        const DTimedStress& _other
    ) = delete;
    DTimedStress(
        DTimedStress&& _other
    ) = default;
    DTimedStress& operator=(
        DTimedStress&& _other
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
     * @brief Sets how long the threads run.
     *
     * @tparam    Rep        the duration's representation.
     * @tparam    Period     its period.
     * @param[in] _duration  how long.
     */
    template<typename Rep,
             typename Period>
    void set_duration(
        const std::chrono::duration<Rep, Period>& _duration
    )
    {
        m_duration = std::chrono::duration_cast<duration_type>(_duration);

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
     * @brief Sets the longest time to wait, past the duration, for the
     *        workers to see the stop and leave.
     *
     * @tparam    Rep     the duration's representation.
     * @tparam    Period  its period.
     * @param[in] _grace  the grace; zero waits for ever.
     */
    template<typename Rep,
             typename Period>
    void set_join_grace(
        const std::chrono::duration<Rep, Period>& _grace
    )
    {
        m_join_grace = std::chrono::duration_cast<duration_type>(_grace);

        return;
    }

    /**
     * @brief Runs the workload for the duration, and reports.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no thread or no operation.
     * @throws std::system_error when a thread, or the memory for one, could
     *         not be had.
     *
     * Each thread runs the operation until the duration has passed since it
     * began. The join's timeout is the duration and the grace, when there is
     * a grace; with none, it waits for ever.
     */
    DStressReport run()
    {
        DStressReport report{};

        // nothing to run
        if ( (m_thread_count == 0) ||
             (!m_operation) )
        {
            return report;
        }

        const internal::DStressHandle       shared =
            internal::stress_shared(m_thread_count);
        const std::chrono::nanoseconds      duration =
            std::chrono::duration_cast<std::chrono::nanoseconds>(m_duration);
        internal::DStressCReport            c{};
        struct dj_test_timed_stress_options options =
            D_TEST_TIMED_STRESS_OPTIONS_INIT;

        shared->operations.push_back(m_operation);

        options.thread_count  = m_thread_count;
        options.duration_ns   = (duration.count() > 0)
                                    ? static_cast<uint64_t>(duration.count())
                                    : 0u;
        options.operation     = &internal::stress_operation;
        options.join_grace_ns =
            internal::concurrent_timeout_ns(m_join_grace);
        options.release       = &internal::stress_release;
        options.context       = new internal::DStressHandle(shared);

        // the C gave the handle back, and started nothing
        if (!d_test_stress_run_timed(&options,
                                     &c.report))
        {
            internal::fail_resource("DTimedStress");
        }

        return internal::stress_report(c.report,
                                       *shared);
    }

private:
    size_type     m_thread_count;  // how many threads
    duration_type m_duration;      // how long they run
    operation_fn  m_operation;     // what each runs
    duration_type m_join_grace;    // the wait past the duration
};


//==============================================================================
// 4.  AN OPERATION
//==============================================================================

// DStressOp
//   struct: one named operation, with its weight of selection, for
// DChaosRunner.
struct DStressOp
{
    using size_type    = std::size_t;
    using operation_fn = std::function<void(size_type /*tid*/,
                                            size_type /*iter*/)>;

    /**
     * @brief Makes an unnamed operation of weight 1 and no action.
     */
    DStressOp()
        : name(),
          weight(1),
          action()
    {}

    /**
     * @brief Makes a named operation.
     *
     * @warning Allocates.
     *
     * @param[in] _name    its name.
     * @param[in] _weight  its weight.
     * @param[in] _action  its action, moved in.
     */
    DStressOp(
        std::string  _name,
        unsigned     _weight,
        operation_fn _action
    )
        : name(static_cast<std::string&&>(_name)),
          weight(_weight),
          action(static_cast<operation_fn&&>(_action))
    {}

    std::string  name;    // the label the report shows
    unsigned     weight;  // its weight of selection; 0 counts as 1
    operation_fn action;  // what it runs, with the thread's id and the
                          // iteration's index
};


//==============================================================================
// 5.  A WEIGHTED MIX
//==============================================================================

// DChaosRunner
//   class: a stress driver in which each thread, on each iteration, draws an
// operation at random from a weighted menu, the same draws for the same
// seed. Each thread draws from its own generator, the C face's (a
// splitmix64), seeded from the master seed and the thread's id, so each
// thread's stream of operations is deterministic, and the same as a C mix's
// of the same seed and weights; how the streams interleave is, by design,
// not.
//
//     DChaosRunner chaos;
//     chaos.set_thread_count(8);
//     chaos.set_iterations(50000);
//     chaos.set_seed(0xDEADBEEFu);
//     chaos.add_op("push", 3, [&](std::size_t, std::size_t) { q.push(0); });
//     chaos.add_op("pop",  2, [&](std::size_t, std::size_t) { q.try_pop(); });
//     chaos.add_op("size", 1, [&](std::size_t, std::size_t) { q.size(); });
//     auto report = chaos.run();
class DChaosRunner
{
public:
    using size_type     = std::size_t;
    using duration_type = DTestThread::duration_type;
    using clock_type    = DTestThread::clock_type;
    using operation_fn  = DStressOp::operation_fn;

    /**
     * @brief Makes a runner of one thread and 1000 iterations, seeded
     *        0xC0FFEE, with no operations and no timeout.
     */
    DChaosRunner()
        : m_thread_count(1),
          m_iterations(1000),
          m_seed(0xC0FFEEu),
          m_ops(),
          m_join_timeout(duration_type::zero())
    {}

    DChaosRunner(
        const DChaosRunner& _other
    ) = delete;
    DChaosRunner& operator=(
        const DChaosRunner& _other
    ) = delete;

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
     * @brief Sets how many draws each thread makes.
     *
     * @param[in] _iterations  how many.
     */
    void set_iterations(
        size_type _iterations
    ) D_NOEXCEPT
    {
        m_iterations = _iterations;

        return;
    }

    /**
     * @brief Sets the master seed of the draws: the same seed and the same
     *        operations give each thread the same stream.
     *
     * @param[in] _seed  the seed.
     */
    void set_seed(
        re_std::uint64_t _seed
    ) D_NOEXCEPT
    {
        m_seed = _seed;

        return;
    }

    /**
     * @brief Adds a named operation to the menu.
     *
     * @warning Allocates.
     *
     * @param[in] _name    its name.
     * @param[in] _weight  its weight.
     * @param[in] _action  its action, moved in.
     */
    void add_op(
        std::string  _name,
        unsigned     _weight,
        operation_fn _action
    )
    {
        m_ops.emplace_back(static_cast<std::string&&>(_name),
                           _weight,
                           static_cast<operation_fn&&>(_action));

        return;
    }

    /**
     * @brief Adds an operation named "op", of weight 1, to the menu.
     *
     * @warning Allocates.
     *
     * @param[in] _action  its action, moved in.
     */
    void add_op(
        operation_fn _action
    )
    {
        m_ops.emplace_back(std::string("op"),
                           1u,
                           static_cast<operation_fn&&>(_action));

        return;
    }

    /**
     * @brief Gives how many operations the menu has.
     *
     * @return the count.
     */
    size_type op_count() const D_NOEXCEPT
    {
        return m_ops.size();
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
     * @brief Runs the mix: each thread makes its draws, running the
     *        operation each draw picks, and the report counts each
     *        operation.
     *
     * @warning Allocates.
     *
     * @return the report; empty when there is no thread, no iteration or no
     *         operation, or when the weights add up to more than UINT_MAX.
     * @throws std::system_error when a thread, or the memory for one, could
     *         not be had.
     */
    DStressReport run()
    {
        DStressReport report{};

        // nothing to run, or weights past what the draws count
        if ( (m_thread_count == 0)  ||
             (m_iterations == 0)    ||
             (m_ops.empty())        ||
             (!m_weights_countable()) )
        {
            return report;
        }

        const internal::DStressHandle  shared =
            internal::stress_shared(m_thread_count);
        std::vector<dj_test_stress_op> kinds(m_ops.size());
        internal::DStressCReport       c{};
        struct dj_test_chaos_options   options = D_TEST_CHAOS_OPTIONS_INIT;

        shared->operations.reserve(m_ops.size());
        shared->names.reserve(m_ops.size());
        shared->kinds.reserve(m_ops.size());

        // each kind: its action and name in the shared state, the C's
        // context pointing there
        for (size_type i = 0; i < m_ops.size(); ++i)
        {
            shared->operations.push_back(m_ops[i].action);
            shared->names.push_back(m_ops[i].name);
            shared->kinds.push_back(
                internal::DStressShared::DKind{ shared.get(), i });
        }

        for (size_type i = 0; i < m_ops.size(); ++i)
        {
            kinds[i].name    = shared->names[i].c_str();
            kinds[i].weight  = m_ops[i].weight;
            kinds[i].action  = &internal::stress_kind;
            kinds[i].context = &shared->kinds[i];
        }

        options.thread_count    = m_thread_count;
        options.iterations      = m_iterations;
        options.seed            = m_seed;
        options.ops             = kinds.data();
        options.op_count        = kinds.size();
        options.join_timeout_ns =
            internal::concurrent_timeout_ns(m_join_timeout);
        options.release         = &internal::stress_release;
        options.owned           = new internal::DStressHandle(shared);

        // the C gave the handle back, and started nothing
        if (!d_test_stress_run_chaos(&options,
                                     &c.report))
        {
            internal::fail_resource("DChaosRunner");
        }

        return internal::stress_report(c.report,
                                       *shared);
    }

private:
    /**
     * @brief Says whether the menu's weights, a weight of 0 counting as 1,
     *        add up to no more than the draws can count (UINT_MAX).
     *
     * @return `true` when they do.
     */
    bool m_weights_countable() const D_NOEXCEPT
    {
        unsigned long long total = 0;

        // each operation's weight, added on
        for (const DStressOp& op : m_ops)
        {
            total += (op.weight > 0) ? op.weight : 1u;

            // past counting
            if (total > UINT_MAX)
            {
                return false;
            }
        }

        return true;
    }

    size_type              m_thread_count;  // how many threads
    size_type              m_iterations;    // how many draws on each
    re_std::uint64_t       m_seed;          // the master seed
    std::vector<DStressOp> m_ops;           // the menu
    duration_type          m_join_timeout;  // zero waits for ever
};


//==============================================================================
// 6.  THE FACTORIES
//==============================================================================

/**
 * @brief Makes a DStressRunner, ready to run.
 *
 * @warning Allocates.
 *
 * @tparam    Op             the operation's type.
 * @param[in] _thread_count  how many threads.
 * @param[in] _iterations    how many times on each.
 * @param[in] _op            the operation.
 * @return the runner.
 */
template<typename Op>
inline
DStressRunner
make_stress(
    std::size_t _thread_count,
    std::size_t _iterations,
    Op&&        _op
)
{
    DStressRunner runner{};

    runner.set_thread_count(_thread_count);
    runner.set_iterations(_iterations);
    runner.set_operation(
        DStressRunner::operation_fn(static_cast<Op&&>(_op)));

    return runner;
}

/**
 * @brief Makes a DTimedStress, ready to run.
 *
 * @warning Allocates.
 *
 * @tparam    Op             the operation's type.
 * @tparam    Rep            the duration's representation.
 * @tparam    Period         its period.
 * @param[in] _thread_count  how many threads.
 * @param[in] _duration      how long.
 * @param[in] _op            the operation.
 * @return the runner.
 */
template<typename Op,
         typename Rep,
         typename Period>
inline
DTimedStress
make_timed_stress(
    std::size_t                               _thread_count,
    const std::chrono::duration<Rep, Period>& _duration,
    Op&&                                      _op
)
{
    DTimedStress stress{};

    stress.set_thread_count(_thread_count);
    stress.set_duration(_duration);
    stress.set_operation(
        DTimedStress::operation_fn(static_cast<Op&&>(_op)));

    return stress;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_SYNC_TEST_STRESS_HPP
