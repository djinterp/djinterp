/*******************************************************************************
* djinterp [cpp][test]                                           test_stress.hpp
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
*   It needs C++11 for <thread> and <random>.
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
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/sync/test_stress.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.09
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
    #include <atomic>      // std::atomic, std::memory_order_relaxed
    #include <chrono>      // std::chrono::duration_cast
    #include <functional>  // std::function
    #include <random>      // std::mt19937_64
    #include <thread>      // std::thread, std::this_thread::sleep_for
    #include <vector>      // std::vector
#endif
// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../../../cpp/sync/atomic.hpp"  // atomic_size
#include "../test_common.hpp"               // DTestTypeId
#include "../test_object.hpp"               // DBasicTest
#include "./test_thread.hpp"                // DTestThread
#include "./test_concurrent.hpp"            // DConcurrentRunner
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TEST


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// the foundation's counter this module counts with, named in this namespace
using djinterp::atomic_size;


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

    /**
     * @brief Sets each counter to zero.
     *
     * @param[in,out] _counters  the counters.
     */
    inline
    void
    stress_zero_helper(
        std::vector<atomic_size>& _counters
    )
    {
        // each counter
        for (std::size_t i = 0; i < _counters.size(); ++i)
        {
            _counters[i].store(0,
                               std::memory_order_relaxed);
        }

        return;
    }

    /**
     * @brief Copies each thread's count into `_report`, adding each to the
     *        total.
     *
     * @warning Allocates.
     *
     * @param[in,out] _per_thread  each thread's count.
     * @param[in,out] _report      the report.
     */
    inline
    void
    stress_tally_helper(
        std::vector<atomic_size>& _per_thread,
        DStressReport&            _report
    )
    {
        _report.ops_per_thread.reserve(_per_thread.size());

        // each thread's count
        for (std::size_t i = 0; i < _per_thread.size(); ++i)
        {
            const std::size_t count =
                _per_thread[i].load(std::memory_order_relaxed);

            _report.ops_per_thread.push_back(count);
            _report.total_ops += count;
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 2.  A FIXED NUMBER OF ITERATIONS
//==============================================================================

// DStressRunner
//   class: drives one callable a fixed number of times on each of N threads.
// The callable takes the thread's id and the iteration's index.
//
//     threadsafe_counter<int, exclusive_lock_policy> counter;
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
        const DStressRunner&
    ) = delete;
    DStressRunner& operator=(
        const DStressRunner&
    ) = delete;
    DStressRunner(
        DStressRunner&&
    ) = default;
    DStressRunner& operator=(
        DStressRunner&&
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
     */
    DStressReport run()
    {
        DStressReport report{};

        // nothing to run
        if ( (m_thread_count == 0) ||
             (m_iterations == 0) ||
             (!m_operation) )
        {
            return report;
        }

        const size_type    iterations = m_iterations;
        const operation_fn op         = m_operation;
        DConcurrentRunner  runner(m_thread_count);

        // each thread's count, atomic so a worker can add to it; the
        // contention is outside the code under test
        std::vector<atomic_size> per_thread(m_thread_count);

        internal::stress_zero_helper(per_thread);

        runner.set_join_timeout(m_join_timeout);

        runner.set_worker([iterations, op, &per_thread](size_type _tid)
        {
            // each iteration
            for (size_type i = 0; i < iterations; ++i)
            {
                op(_tid,
                   i);

                per_thread[_tid].fetch_add(1,
                                           std::memory_order_relaxed);
            }
        });

        const auto wall_start = clock_type::now();

        report.underlying = runner.run();
        report.wall_clock = clock_type::now() - wall_start;

        internal::stress_tally_helper(per_thread,
                                      report);

        return report;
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
        const DTimedStress&
    ) = delete;
    DTimedStress& operator=(
        const DTimedStress&
    ) = delete;
    DTimedStress(
        DTimedStress&&
    ) = default;
    DTimedStress& operator=(
        DTimedStress&&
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
     *
     * A watchdog thread raises the stop when the duration is spent; the
     * workers run through the runner on the calling thread's path. The join's
     * timeout is the duration and the grace, when there is a grace.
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

        const operation_fn       op       = m_operation;
        const duration_type      duration = m_duration;
        std::vector<atomic_size> per_thread(m_thread_count);
        std::atomic<bool>        stop_flag(false);
        DConcurrentRunner        runner(m_thread_count);

        internal::stress_zero_helper(per_thread);

        // the join waits the duration and the grace
        if (m_join_grace != duration_type::zero())
        {
            runner.set_join_timeout(duration + m_join_grace);
        }

        runner.set_worker([op, &per_thread, &stop_flag](size_type _tid)
        {
            size_type iteration = 0;

            // until the stop
            while (!stop_flag.load(std::memory_order_acquire))
            {
                op(_tid,
                   iteration);

                per_thread[_tid].fetch_add(1,
                                           std::memory_order_relaxed);

                ++iteration;
            }
        });

        std::thread watchdog([&stop_flag, duration]()
        {
            std::this_thread::sleep_for(duration);

            stop_flag.store(true,
                            std::memory_order_release);
        });

        const auto wall_start = clock_type::now();

        report.underlying = runner.run();

        // the stop is raised even when the run ended before the duration (a
        // worker threw, say)
        stop_flag.store(true,
                        std::memory_order_release);
        watchdog.join();

        report.wall_clock = clock_type::now() - wall_start;

        internal::stress_tally_helper(per_thread,
                                      report);

        return report;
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
// seed. Each thread has its own std::mt19937_64, seeded from the master seed
// and the thread's id, so each thread's stream of operations is
// deterministic; how the streams interleave is, by design, not.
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
        const DChaosRunner&
    ) = delete;
    DChaosRunner& operator=(
        const DChaosRunner&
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
     *         operation.
     */
    DStressReport run()
    {
        DStressReport report{};

        // nothing to run
        if ( (m_thread_count == 0) ||
             (m_iterations == 0) ||
             (m_ops.empty()) )
        {
            return report;
        }

        const size_type               iterations   = m_iterations;
        const re_std::uint64_t        seed         = m_seed;
        const std::vector<DStressOp>& ops          = m_ops;
        const std::vector<unsigned>   cumulative   = m_cumulative_weights();
        const unsigned                total_weight = cumulative.back();
        DConcurrentRunner             runner(m_thread_count);

        // each thread's count and each operation's, the latter shared, as the
        // threads draw apart but the totals are one
        std::vector<atomic_size> per_thread(m_thread_count);
        std::vector<atomic_size> per_op(ops.size());

        internal::stress_zero_helper(per_thread);
        internal::stress_zero_helper(per_op);

        runner.set_join_timeout(m_join_timeout);

        runner.set_worker([iterations,
                           seed,
                           &ops,
                           &cumulative,
                           total_weight,
                           &per_thread,
                           &per_op](size_type _tid)
        {
            std::mt19937_64 rng(seed ^ static_cast<re_std::uint64_t>(_tid));
            std::uniform_int_distribution<unsigned> dist(0,
                                                         total_weight - 1);

            // each draw, and the operation it picks
            for (size_type i = 0; i < iterations; ++i)
            {
                const size_type picked = m_pick(cumulative,
                                                dist(rng));

                ops[picked].action(_tid,
                                   i);

                per_op[picked].fetch_add(1,
                                         std::memory_order_relaxed);
                per_thread[_tid].fetch_add(1,
                                           std::memory_order_relaxed);
            }
        });

        const auto wall_start = clock_type::now();

        report.underlying = runner.run();
        report.wall_clock = clock_type::now() - wall_start;

        internal::stress_tally_helper(per_thread,
                                      report);

        // each operation's count and name
        for (size_type i = 0; i < ops.size(); ++i)
        {
            report.ops_per_kind.push_back(
                per_op[i].load(std::memory_order_relaxed));
            report.op_names.push_back(ops[i].name);
        }

        return report;
    }

private:
    /**
     * @brief Gives the menu's weights as running totals, for a draw that
     *        searches in O(log N); a weight of 0 counts as 1.
     *
     * @warning Allocates.
     *
     * @return the running totals, one an operation.
     * @pre The menu is not empty.
     */
    std::vector<unsigned> m_cumulative_weights() const
    {
        std::vector<unsigned> cumulative{};
        unsigned              running = 0;

        cumulative.reserve(m_ops.size());

        // each operation's weight, added on
        for (const DStressOp& op : m_ops)
        {
            running += (op.weight > 0) ? op.weight : 1u;

            cumulative.push_back(running);
        }

        return cumulative;
    }

    /**
     * @brief Gives the operation a draw picks: the first whose running total
     *        passes the roll, by binary search.
     *
     * @param[in] _cumulative  the running totals.
     * @param[in] _roll        the draw, below the last total.
     * @return the operation's place, no further than the last.
     */
    static
    size_type m_pick(
        const std::vector<unsigned>& _cumulative,
        unsigned                     _roll
    ) D_NOEXCEPT
    {
        size_type low  = 0;
        size_type high = _cumulative.size();

        // halve the range until it closes
        while (low < high)
        {
            const size_type mid = low + ((high - low) / 2);

            // the roll is at or past this total
            if (_cumulative[mid] <= _roll)
            {
                low = mid + 1;
            }
            else
            {
                high = mid;
            }
        }

        return (low < _cumulative.size()) ? low : (_cumulative.size() - 1);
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
