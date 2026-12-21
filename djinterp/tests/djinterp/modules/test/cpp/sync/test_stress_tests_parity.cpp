/*******************************************************************************
* djinterp [test.sync]                              test_stress_tests_parity.cpp
*
*   Section TU: the three runners beside their C face, test_stress.h, which
* they run on now. The same random runs, from a fixed xorshift64 seed, go
* through each tier, a C++ operation throwing where the C one returns
* `false`: the counts on each thread, in all and of each kind must agree,
* and the runs beneath report alike. A mix draws through the C's generator,
* so each thread's stream of kinds is the same in both, draw for draw. A mix
* whose weights pass what the draws count is refused by both.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_stress_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <chrono>     // std::chrono::milliseconds
#include <climits>    // UINT_MAX
#include <cstddef>    // std::size_t
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string, std::to_string
#include <vector>     // std::vector
// djinterp
#include "test_stress_tests.hpp"                                         // corresponding header
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_stress.h"  // the C face


NS_DJINTERP
NS_TESTING

namespace
{

// parity_rng
//   class: xorshift64, from a fixed seed, so a failure reproduces.
class parity_rng
{
public:
    explicit parity_rng(re_std::uint64_t _seed)
        : m_state(_seed)
    {}

    re_std::uint64_t next()
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 7;
        m_state ^= m_state << 17;

        return m_state;
    }

    std::size_t below(std::size_t _n)
    {
        return (_n == 0) ? 0 : static_cast<std::size_t>(next() % _n);
    }

private:
    re_std::uint64_t m_state;
};

// parity_ten_seconds
//   the join's timeout of every run that must not time out.
const re_std::uint64_t parity_ten_seconds = 10000000000ull;

// parity_fault
//   struct: which thread fails, at which iteration (a thread past the count
// for none).
struct parity_fault
{
    std::size_t thread;
    std::size_t iteration;

    bool hits(std::size_t _id, std::size_t _iteration) const
    {
        return ( (_id == thread) &&
                 (_iteration == iteration) );
    }
};

bool parity_c_op(std::size_t _id, std::size_t _iteration, void* _fault)
{
    return !static_cast<const parity_fault*>(_fault)->hits(_id, _iteration);
}

// parity_draws
//   struct: the kinds each thread ran, in order, one list a thread; each
// thread writes only its own.
struct parity_draws
{
    std::vector<std::vector<std::size_t> > seen;
};

// parity_kind
//   struct: one C kind's context: the record, and which kind it is.
struct parity_kind
{
    parity_draws* draws;
    std::size_t   index;
};

bool parity_c_kind(std::size_t _id, std::size_t _iteration, void* _kind)
{
    const parity_kind* const kind = static_cast<const parity_kind*>(_kind);

    (void)_iteration;
    kind->draws->seen[_id].push_back(kind->index);

    return true;
}

// parity_same_counts
//   checks a C++ stress report against a C one: the runs beneath, and the
// counts on each thread and in all.
void parity_same_counts(
    const dt::DStressReport&            _cpp,
    const struct dj_test_stress_report& _c
)
{
    D_HS_CHECK(static_cast<int>(_cpp.underlying.outcome) ==
               static_cast<int>(_c.run.outcome));
    D_HS_CHECK(_cpp.underlying.thread_count == _c.run.thread_count);
    D_HS_CHECK(_cpp.underlying.completed_count == _c.run.completed_count);
    D_HS_CHECK(_cpp.underlying.failed_count == _c.run.failed_count);
    D_HS_CHECK(_cpp.total_ops == _c.total_ops);
    D_HS_CHECK(_cpp.ops_per_thread.size() == _c.run.thread_count);

    for (std::size_t i = 0;
         ( (i < _cpp.ops_per_thread.size()) &&
           (i < _c.run.thread_count) );
         ++i)
    {
        D_HS_CHECK(_cpp.ops_per_thread[i] == _c.ops_per_thread[i]);
    }

    return;
}

}  // namespace

/*
tests_sparity_fixed
  Tests that a DStressRunner and d_test_stress_run, given the same random
threads, iterations and failing thread, count alike: the failing thread
stops at its failing iteration in both, and the C++ keeps its exception.
*/
bool tests_sparity_fixed()
{
    parity_rng rng(0x5EED5772E5001ull);

    for (std::size_t trial = 0; trial < 16u; ++trial)
    {
        const std::size_t threads    = 1u + rng.below(4);
        const std::size_t iterations = 1u + rng.below(200);
        const parity_fault fault     = { rng.below(threads + 1u),
                                         rng.below(iterations) };
        dt::DStressRunner  runner;

        runner.set_thread_count(threads);
        runner.set_iterations(iterations);
        runner.set_operation(
            [fault](std::size_t _id, std::size_t _iteration)
            {
                if (fault.hits(_id, _iteration))
                {
                    throw std::runtime_error("stress failed");
                }
            });
        runner.set_join_timeout(std::chrono::seconds(10));

        const dt::DStressReport       cpp = runner.run();
        struct dj_test_stress_options o   = D_TEST_STRESS_OPTIONS_INIT;
        struct dj_test_stress_report  c   = D_TEST_STRESS_REPORT_INIT;

        o.thread_count    = threads;
        o.iterations      = iterations;
        o.operation       = &parity_c_op;
        o.context         = const_cast<parity_fault*>(&fault);
        o.join_timeout_ns = parity_ten_seconds;

        D_HS_CHECK(d_test_stress_run(&o, &c));
        parity_same_counts(cpp, c);

        // the failing thread: its count is where it failed, its exception
        // kept
        if (fault.thread < threads)
        {
            D_HS_CHECK(cpp.ops_per_thread[fault.thread] == fault.iteration);
            D_HS_CHECK(cpp.underlying.threads[fault.thread].exception_message ==
                       "stress failed");
        }
        else
        {
            D_HS_CHECK(cpp.total_ops == threads * iterations);
        }

        d_test_stress_report_free(&c);
    }

    return true;
}

/*
tests_sparity_chaos
  Tests that a DChaosRunner and d_test_stress_run_chaos, given the same
random seeds, threads, draws and weights (a weight of 0 among them), run the
same kinds on each thread in the same order, and count each kind alike.
*/
bool tests_sparity_chaos()
{
    parity_rng rng(0x5EED5772E5002ull);

    for (std::size_t trial = 0; trial < 16u; ++trial)
    {
        const std::size_t      threads    = 1u + rng.below(4);
        const std::size_t      iterations = 1u + rng.below(300);
        const std::size_t      count      = 1u + rng.below(4);
        const re_std::uint64_t seed       = rng.next();
        parity_draws           cpp_draws;
        parity_draws           c_draws;
        std::vector<unsigned>  weights(count);
        dt::DChaosRunner       chaos;

        cpp_draws.seen.resize(threads);
        c_draws.seen.resize(threads);

        for (std::size_t k = 0; k < count; ++k)
        {
            weights[k] = static_cast<unsigned>(rng.below(6));
        }

        chaos.set_thread_count(threads);
        chaos.set_iterations(iterations);
        chaos.set_seed(seed);
        chaos.set_join_timeout(std::chrono::seconds(10));

        for (std::size_t k = 0; k < count; ++k)
        {
            chaos.add_op("kind " + std::to_string(k),
                         weights[k],
                         [&cpp_draws, k](std::size_t _id, std::size_t)
                         {
                             cpp_draws.seen[_id].push_back(k);
                         });
        }

        const dt::DStressReport        cpp = chaos.run();
        std::vector<parity_kind>       contexts(count);
        std::vector<dj_test_stress_op> ops(count);
        struct dj_test_chaos_options   o   = D_TEST_CHAOS_OPTIONS_INIT;
        struct dj_test_stress_report   c   = D_TEST_STRESS_REPORT_INIT;

        for (std::size_t k = 0; k < count; ++k)
        {
            contexts[k].draws = &c_draws;
            contexts[k].index = k;
            ops[k].name       = "kind";
            ops[k].weight     = weights[k];
            ops[k].action     = &parity_c_kind;
            ops[k].context    = &contexts[k];
        }

        o.thread_count    = threads;
        o.iterations      = iterations;
        o.seed            = seed;
        o.ops             = ops.data();
        o.op_count        = count;
        o.join_timeout_ns = parity_ten_seconds;

        D_HS_CHECK(d_test_stress_run_chaos(&o, &c));
        parity_same_counts(cpp, c);
        D_HS_CHECK(cpp.ops_per_kind.size() == c.kind_count);
        D_HS_CHECK(cpp.op_names.size() == count);

        for (std::size_t k = 0;
             ( (k < cpp.ops_per_kind.size()) &&
               (k < c.kind_count) );
             ++k)
        {
            D_HS_CHECK(cpp.ops_per_kind[k] == c.ops_per_kind[k]);
            D_HS_CHECK(cpp.op_names[k] == "kind " + std::to_string(k));
        }

        // each thread's stream, draw for draw
        for (std::size_t t = 0; t < threads; ++t)
        {
            D_HS_CHECK(cpp_draws.seen[t] == c_draws.seen[t]);
            D_HS_CHECK(cpp_draws.seen[t].size() == iterations);
        }

        d_test_stress_report_free(&c);
    }

    return true;
}

/*
tests_sparity_timed
  Tests that a DTimedStress and d_test_stress_run_timed, each for a short
time on two threads, both complete with every thread counting; and that a
thread whose operation fails at its fifth iteration counts four in both.
*/
bool tests_sparity_timed()
{
    const parity_fault                  fault = { 1u, 4u };
    dt::DTimedStress                    timed;
    struct dj_test_timed_stress_options o     =
        D_TEST_TIMED_STRESS_OPTIONS_INIT;
    struct dj_test_stress_report        c     = D_TEST_STRESS_REPORT_INIT;

    timed.set_thread_count(2);
    timed.set_duration(std::chrono::milliseconds(20));
    timed.set_join_grace(std::chrono::seconds(10));
    timed.set_operation(
        [fault](std::size_t _id, std::size_t _iteration)
        {
            if (fault.hits(_id, _iteration))
            {
                throw std::runtime_error("timed failed");
            }
        });

    const dt::DStressReport cpp = timed.run();

    o.thread_count  = 2u;
    o.duration_ns   = 20000000u;
    o.operation     = &parity_c_op;
    o.context       = const_cast<parity_fault*>(&fault);
    o.join_grace_ns = parity_ten_seconds;

    D_HS_CHECK(d_test_stress_run_timed(&o, &c));
    D_HS_CHECK(static_cast<int>(cpp.underlying.outcome) ==
               static_cast<int>(c.run.outcome));
    D_HS_CHECK(cpp.underlying.failed_count == 1u);
    D_HS_CHECK(c.run.failed_count == 1u);
    D_HS_CHECK(cpp.ops_per_thread.size() == 2u);
    D_HS_CHECK(cpp.ops_per_thread[1] == 4u);
    D_HS_CHECK(c.ops_per_thread[1] == 4u);
    D_HS_CHECK(cpp.ops_per_thread[0] > 0u);
    D_HS_CHECK(c.ops_per_thread[0] > 0u);
    D_HS_CHECK(cpp.total_ops == cpp.ops_per_thread[0] + 4u);

    d_test_stress_report_free(&c);

    return true;
}

/*
tests_sparity_weights_refused
  Tests that a mix whose weights add up past UINT_MAX is refused by both:
the C returns `false` with a run not started, and the C++ gives the empty
report, its run not started, without running a draw.
*/
bool tests_sparity_weights_refused()
{
    std::size_t                  calls = 0;
    dt::DChaosRunner             chaos;
    parity_draws                 draws;
    parity_kind                  context = { &draws, 0u };
    dj_test_stress_op            ops[2];
    struct dj_test_chaos_options o       = D_TEST_CHAOS_OPTIONS_INIT;
    struct dj_test_stress_report c       = D_TEST_STRESS_REPORT_INIT;

    draws.seen.resize(1);

    chaos.add_op("big", UINT_MAX, [&calls](std::size_t, std::size_t)
                                  {
                                      ++calls;
                                  });
    chaos.add_op("one", 1u, [&calls](std::size_t, std::size_t)
                            {
                                ++calls;
                            });

    const dt::DStressReport cpp = chaos.run();

    D_HS_CHECK(cpp.underlying.outcome ==
               dt::DConcurrentRunOutcome::not_started);
    D_HS_CHECK(cpp.total_ops == 0u);
    D_HS_CHECK(calls == 0u);

    ops[0].name    = "big";
    ops[0].weight  = UINT_MAX;
    ops[0].action  = &parity_c_kind;
    ops[0].context = &context;
    ops[1]         = ops[0];
    ops[1].weight  = 1u;
    o.ops          = ops;
    o.op_count     = 2u;

    D_HS_CHECK(!d_test_stress_run_chaos(&o, &c));
    D_HS_CHECK(c.run.outcome == D_TEST_CONCURRENT_NOT_STARTED);
    D_HS_CHECK(draws.seen[0].empty());

    d_test_stress_report_free(&c);

    return true;
}

NS_END  // testing
NS_END  // djinterp
