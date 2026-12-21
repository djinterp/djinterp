/*******************************************************************************
* djinterp [test.sync]                          test_concurrent_tests_parity.cpp
*
*   Section TU: the runner and the pipeline beside their C face,
* test_concurrent.h, which they run on now. The same random runs, from a
* fixed xorshift64 seed, go through each tier, a C++ worker throwing where
* the C one returns `false`: the outcome, the counts, the first failure and
* every thread's record must agree, and each C++ failure keeps its exception.
* The pipeline's runs agree phase by phase, a thread that throws leaving the
* barrier rather than holding the rest. A run that times out returns at its
* timeout, its living thread on its own copy of the worker.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_concurrent_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <atomic>     // std::atomic
#include <chrono>     // std::chrono::seconds, std::chrono::milliseconds
#include <cstddef>    // std::size_t
#include <memory>     // std::shared_ptr, std::make_shared
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string, std::to_string
#include <thread>     // std::this_thread::yield
// djinterp
#include "test_concurrent_tests.hpp"                                          // corresponding header
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent.h"  // the C face
#include "../../../../../../inc/djinterp/modules/test/cpp/sync/test_sync.hpp"   // DTestGate, DTestLatch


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

// parity_c_fails
//   the C worker: fails the threads whose bit is set in the mask.
bool parity_c_fails(std::size_t _id, void* _mask)
{
    return (((*static_cast<unsigned*>(_mask)) >> _id) & 1u) == 0u;
}

// parity_kinds
//   struct: which ids each kind of worker ran with, one bit an id.
struct parity_kinds
{
    std::atomic<unsigned> readers;
    std::atomic<unsigned> writers;

    parity_kinds()
        : readers(0u),
          writers(0u)
    {}
};

bool parity_c_reader(std::size_t _id, void* _kinds)
{
    (void)static_cast<parity_kinds*>(_kinds)->readers.fetch_or(1u << _id);

    return true;
}

bool parity_c_writer(std::size_t _id, void* _kinds)
{
    (void)static_cast<parity_kinds*>(_kinds)->writers.fetch_or(1u << _id);

    return true;
}

// parity_phases
//   struct: a pipeline's record: how many threads ended each phase, and
// which thread fails which phase (a thread past the count for none).
struct parity_phases
{
    std::atomic<int> ended[3];
    std::size_t      failing;
    std::size_t      failing_phase;

    parity_phases(std::size_t _failing, std::size_t _phase)
        : failing(_failing),
          failing_phase(_phase)
    {
        for (std::atomic<int>& e : ended)
        {
            e.store(0);
        }
    }

    // whether thread `_id` fails phase `_phase`; counts it past it if not
    bool fails(std::size_t _id, std::size_t _phase)
    {
        if ( (_id == failing) &&
             (_phase == failing_phase) )
        {
            return true;
        }

        (void)ended[_phase].fetch_add(1);

        return false;
    }
};

bool parity_c_phase(std::size_t _id, std::size_t _phase, void* _record)
{
    return !static_cast<parity_phases*>(_record)->fails(_id, _phase);
}

// parity_same_report
//   checks a C++ report against a C one: the outcome, the counts, and each
// thread's id, state and failure; and that the first exception is the first
// failed thread's.
void parity_same_report(
    const dt::DConcurrentRunReport&         _cpp,
    const struct dj_test_concurrent_report& _c
)
{
    D_HC_CHECK(static_cast<int>(_cpp.outcome) == static_cast<int>(_c.outcome));
    D_HC_CHECK(_cpp.thread_count == _c.thread_count);
    D_HC_CHECK(_cpp.completed_count == _c.completed_count);
    D_HC_CHECK(_cpp.failed_count == _c.failed_count);
    D_HC_CHECK(_cpp.surviving_count == _c.surviving_count);
    D_HC_CHECK(_cpp.threads.size() == _c.thread_count);

    // each thread
    for (std::size_t i = 0;
         ( (i < _cpp.threads.size()) &&
           (i < _c.thread_count) );
         ++i)
    {
        const dt::DThreadReport& row = _cpp.threads[i];

        D_HC_CHECK(row.id == _c.threads[i].id);
        D_HC_CHECK(static_cast<int>(row.final_state) ==
                   static_cast<int>(_c.threads[i].final_state));
        D_HC_CHECK(row.failed == _c.threads[i].failed);
        D_HC_CHECK(row.failed == !row.exception_message.empty());
    }

    // the first failure: the C's index, the C++'s exception
    D_HC_CHECK((_c.first_failure < _c.thread_count) ==
               static_cast<bool>(_cpp.first_exception));

    if (_c.first_failure < _cpp.threads.size())
    {
        D_HC_CHECK(_cpp.threads[_c.first_failure].failed);

        try
        {
            std::rethrow_exception(_cpp.first_exception);
        }
        catch (const std::exception& e)
        {
            D_HC_CHECK(std::string(e.what()) ==
                       _cpp.threads[_c.first_failure].exception_message);
        }
        catch (...)
        {
            D_HC_CHECK(false);
        }
    }

    return;
}

}  // namespace

/*
tests_cparity_run
  Tests that a DConcurrentRunner and d_test_concurrent_run, given the same
random thread counts, starts and failing threads, report alike: the outcome,
the counts, each thread's record and the first failure; a C++ worker throws
where the C one fails, and its message is kept.
*/
bool tests_cparity_run()
{
    parity_rng rng(0x5EEDC0C0C0001ull);

    for (std::size_t trial = 0; trial < 24u; ++trial)
    {
        const std::size_t threads      = 1u + rng.below(6);
        unsigned          mask         =
            static_cast<unsigned>(
                rng.below(static_cast<std::size_t>(1) << threads));
        const bool        simultaneous = (rng.below(2) == 0);

        // half the trials fail no thread
        if (rng.below(2) == 0)
        {
            mask = 0u;
        }

        dt::DConcurrentRunner runner(threads);

        runner.set_worker(
            [mask](std::size_t _id)
            {
                if (((mask >> _id) & 1u) != 0u)
                {
                    throw std::runtime_error("fail " + std::to_string(_id));
                }
            });
        runner.set_simultaneous_start(simultaneous);
        runner.set_join_timeout(std::chrono::seconds(10));

        const dt::DConcurrentRunReport    cpp = runner.run();
        struct dj_test_concurrent_options o   = D_TEST_CONCURRENT_OPTIONS_INIT;
        struct dj_test_concurrent_report  c   = D_TEST_CONCURRENT_REPORT_INIT;

        o.thread_count    = threads;
        o.worker          = &parity_c_fails;
        o.context         = &mask;
        o.join_timeout_ns = parity_ten_seconds;
        o.simultaneous    = simultaneous;

        D_HC_CHECK(d_test_concurrent_run(&o, &c));
        parity_same_report(cpp, c);

        // each failure's message names its thread
        for (const dt::DThreadReport& row : cpp.threads)
        {
            if (row.failed)
            {
                D_HC_CHECK(row.exception_message ==
                           "fail " + std::to_string(row.id));
            }
        }

        d_test_concurrent_report_free(&c);
    }

    return true;
}

/*
tests_cparity_reader_writer
  Tests that run_reader_writer and d_test_concurrent_run_reader_writer, for
the same random numbers of readers and writers, give the readers the first
ids and the writers the ones after, and report alike.
*/
bool tests_cparity_reader_writer()
{
    parity_rng rng(0x5EEDC0C0C0002ull);

    for (std::size_t trial = 0; trial < 8u; ++trial)
    {
        const std::size_t readers = 1u + rng.below(3);
        const std::size_t writers = 1u + rng.below(3);
        parity_kinds      cpp_kinds;
        parity_kinds      c_kinds;

        const dt::DConcurrentRunReport cpp = dt::run_reader_writer(
            readers,
            writers,
            [&cpp_kinds](std::size_t _id)
            {
                (void)cpp_kinds.readers.fetch_or(1u << _id);
            },
            [&cpp_kinds](std::size_t _id)
            {
                (void)cpp_kinds.writers.fetch_or(1u << _id);
            });
        struct dj_test_concurrent_report c = D_TEST_CONCURRENT_REPORT_INIT;

        D_HC_CHECK(d_test_concurrent_run_reader_writer(readers,
                                                      writers,
                                                      &parity_c_reader,
                                                      &parity_c_writer,
                                                      &c_kinds,
                                                      parity_ten_seconds,
                                                      &c));
        parity_same_report(cpp, c);
        D_HC_CHECK(cpp_kinds.readers.load() == c_kinds.readers.load());
        D_HC_CHECK(cpp_kinds.writers.load() == c_kinds.writers.load());
        D_HC_CHECK(cpp_kinds.readers.load() == (1u << readers) - 1u);

        d_test_concurrent_report_free(&c);
    }

    return true;
}

/*
tests_cparity_pipeline
  Tests that a DPipelineRunner and d_test_pipeline_run, given the same random
threads, phases and failing thread, run alike: each phase is ended by the
same number of threads, and the reports agree. A thread whose phase throws
leaves the barrier: the run ends failed, never timed out.
*/
bool tests_cparity_pipeline()
{
    parity_rng rng(0x5EEDC0C0C0003ull);

    for (std::size_t trial = 0; trial < 16u; ++trial)
    {
        const std::size_t threads = 1u + rng.below(4);
        const std::size_t phases  = rng.below(4);
        const std::size_t failing = rng.below(threads + 1u);
        const std::size_t phase   = rng.below(phases + 1u);
        parity_phases     cpp_record(failing, phase);
        parity_phases     c_record(failing, phase);
        dt::DPipelineRunner pipeline(threads);

        for (std::size_t p = 0; p < phases; ++p)
        {
            pipeline.add_phase(
                [&cpp_record](std::size_t _id, std::size_t _phase)
                {
                    if (cpp_record.fails(_id, _phase))
                    {
                        throw std::runtime_error("phase failed");
                    }
                });
        }

        pipeline.set_join_timeout(std::chrono::seconds(10));

        const dt::DConcurrentRunReport   cpp       = pipeline.run();
        const dj_test_phase_fn           steps[3]  =
            { &parity_c_phase, &parity_c_phase, &parity_c_phase };
        struct dj_test_pipeline_options  o         =
            D_TEST_PIPELINE_OPTIONS_INIT;
        struct dj_test_concurrent_report c         =
            D_TEST_CONCURRENT_REPORT_INIT;

        o.thread_count    = threads;
        o.phases          = (phases > 0u) ? steps : NULL;
        o.phase_count     = phases;
        o.context         = &c_record;
        o.join_timeout_ns = parity_ten_seconds;

        D_HC_CHECK(d_test_pipeline_run(&o, &c));
        parity_same_report(cpp, c);
        D_HC_CHECK(cpp.outcome != dt::DConcurrentRunOutcome::timed_out);

        for (std::size_t p = 0; p < 3u; ++p)
        {
            D_HC_CHECK(cpp_record.ended[p].load() ==
                       c_record.ended[p].load());
        }

        d_test_concurrent_report_free(&c);
    }

    return true;
}

/*
tests_cparity_timeout_returns
  Tests that a run whose worker outlives the timeout returns at the timeout,
timed out with one thread living on, while that thread still waits; and
that the thread, on its own copy of the worker and what it holds, ends once
let go.
*/
bool tests_cparity_timeout_returns()
{
    const std::shared_ptr<dt::DTestGate>  gate =
        std::make_shared<dt::DTestGate>();
    const std::shared_ptr<dt::DTestLatch> done =
        std::make_shared<dt::DTestLatch>(1u);
    dt::DConcurrentRunner                 runner(2);

    runner.set_worker(
        [gate, done](std::size_t _id)
        {
            // thread 0 waits to be let go
            if (_id == 0u)
            {
                gate->wait();
                done->count_down();
            }
        });
    runner.set_join_timeout(std::chrono::milliseconds(20));

    const dt::DConcurrentRunReport rep = runner.run();

    D_HC_CHECK(rep.outcome == dt::DConcurrentRunOutcome::timed_out);
    D_HC_CHECK(rep.surviving_count == 1u);
    D_HC_CHECK(rep.completed_count == 1u);
    D_HC_CHECK(rep.threads.size() == 2u);
    D_HC_CHECK(rep.threads[0].final_state == dt::DTestThreadState::running);
    D_HC_CHECK(gate->pass_count() == 0u);

    gate->open();

    D_HC_CHECK(done->wait_for(std::chrono::seconds(10)));

    return true;
}

NS_END  // testing
NS_END  // djinterp
