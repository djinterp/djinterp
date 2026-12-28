/*******************************************************************************
* djinterp [test]                                      test_suite_tests_jobs.cpp
*
* test_suite.h from C++, section 18: a run's tests side by side under the C++
* face's runner (c/test_jobs.h). The options, both ways with the C face's;
* and, where worker processes are built, a module run in a pool and with a
* child for each test: the verdicts of a run one at a time, the listeners
* told in the run's order, a crash and a test past its limit ending one test
* each, a teardown's failure on the last test its worker ran, and a stop.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_jobs.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstdlib>  // std::abort, std::strtol
#include <set>      // std::set
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


// D_INTERNAL_TESTS_JOBS_INSIDE
//   constant: 1 where a run inside a test takes worker processes: forks,
// which Windows has none of; its workers are the program run again, which a
// run inside a test cannot take. 0 elsewhere.
#if ( D_TEST_SUITE_HAS_JOBS &&                                                \
      !defined(_WIN32) )
    #define D_INTERNAL_TESTS_JOBS_INSIDE 1
#else
    #define D_INTERNAL_TESTS_JOBS_INSIDE 0
#endif  // the platform forks

// D_INTERNAL_TESTS_JOBS_PID
//   macro: the process's id, for the notes that say which process ran a
// test; where a run inside a test takes worker processes, never on Windows.
#if D_TEST_SUITE_HAS_JOBS
    #if !defined(_WIN32)
        // std
        #include <ctime>     // nanosleep, timespec
        // posix
        #include <unistd.h>  // getpid

        #define D_INTERNAL_TESTS_JOBS_PID() (static_cast<long>(::getpid()))
    #endif  // !_WIN32
#endif  // D_TEST_SUITE_HAS_JOBS

NS_DJINTERP
NS_TESTING

/*
tests_suite_jobs_cpp_options
  The jobs' options under the C++ face.
  Tests the following:
  - one job by default, in auto mode, told in the run's order, the longest
    first
  - the C face's options carry the four both ways
  - a listing takes one job and says why
*/
bool
tests_suite_jobs_cpp_options()
{
    using ::djinterp::test::DTestJobsMode;
    using ::djinterp::test::DTestJobsOrder;
    using ::djinterp::test::DTestJobsReport;
    using ::djinterp::test::DTestOptionSet;

    DTestOptionSet opts = ::djinterp::test::default_test_options();

    D_TEST_EXPECT(::djinterp::test::run_jobs(opts) ==
                  static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_JOBS));
    D_TEST_EXPECT(::djinterp::test::run_jobs_mode(opts) ==
                  static_cast<DTestJobsMode>(D_INTERNAL_TEST_SUITE_JOBS_MODE));
    D_TEST_EXPECT(::djinterp::test::run_jobs_report(opts) ==
                  static_cast<DTestJobsReport>(
                      D_INTERNAL_TEST_SUITE_JOBS_REPORT));
    D_TEST_EXPECT(::djinterp::test::run_jobs_order(opts) ==
                  static_cast<DTestJobsOrder>(
                      D_INTERNAL_TEST_SUITE_JOBS_ORDER));

    opts.jobs        = 4u;
    opts.jobs_mode   = DTestJobsMode::child;
    opts.jobs_report = DTestJobsReport::ended;
    opts.jobs_order  = DTestJobsOrder::run;

    const dj_test_suite_options c    =
        ::djinterp::test::internal::c_options_from(opts);
    DTestOptionSet              back = ::djinterp::test::default_test_options();

    ::djinterp::test::internal::take_c_options(c,
                                               back,
                                               nullptr,
                                               false);
    D_TEST_EXPECT( (c.jobs == 4u)                        &&
                   (c.jobs_mode == D_TEST_JOBS_CHILD)    &&
                   (c.jobs_report == D_TEST_JOBS_ENDED)  &&
                   (c.jobs_order == D_TEST_JOBS_RUN) );
    D_TEST_EXPECT( (back.jobs == 4u)                             &&
                   (back.jobs_mode == DTestJobsMode::child)      &&
                   (back.jobs_report == DTestJobsReport::ended)  &&
                   (back.jobs_order == DTestJobsOrder::run) );

    DTestJobsMode mode = DTestJobsMode::automatic;
    std::string   why{};

    opts.list = true;
    D_TEST_EXPECT(::djinterp::test::internal::test_jobs_count(opts,
                                                              mode,
                                                              why) == 1u);
    D_TEST_EXPECT(why.find("listing") != std::string::npos);

    return true;
}

#if ( D_INTERNAL_TESTS_JOBS_INSIDE ||                                         \
      D_TEST_SUITE_HAS_JOB_THREADS )

// the inner runs' helpers, for worker processes and worker threads
//------------------------------------------------------------------------------

/**
 * @brief A test row.
 *
 * @param[in] _name   its name.
 * @param[in] _fn     its function.
 * @param[in] _limit  its limit; 0 for the run's.
 * @param[in] _tags   its tags, or `nullptr`.
 * @return the row.
 */
static ::djinterp::test::DTestSpec
suite_inner_jobs_row(
    const char*                    _name,
    ::djinterp::test::DTestFnPtr   _fn,
    unsigned long                  _limit = 0,
    const char*                    _tags  = nullptr
)
{
    ::djinterp::test::DTestSpec row;

    row.name       = _name;
    row.fn         = _fn;
    row.timeout_ms = _limit;
    row.tags       = _tags;

    return row;
}

// DSuiteInnerJobsTold
//   struct: what the listeners were told: every event a line (its kind, its
// node's path, id and counts, a skip, an outcome, or a failed check's text
// and line; times left out, as they differ run to run), and the tests'
// ends, in the order they were told.
struct DSuiteInnerJobsTold
{
    std::vector<std::string> events;
    std::vector<std::string> ended;
};

/**
 * @brief Keeps a line for an event the listeners were told.
 *
 * @warning Allocates.
 *
 * @param[in] _context  the record.
 * @param[in] _payload  the event.
 * @return D_TEST_VERDICT_PASS.
 */
static int
suite_inner_jobs_listen(
    void*                        _context,
    const dj_test_event_payload* _payload
)
{
    DSuiteInnerJobsTold* const told = static_cast<DSuiteInnerJobsTold*>(
                                          _context);
    std::string                line = std::to_string(_payload->kind) + " ";

    // a failed check: its test, its text and its line
    if (_payload->kind == D_TEST_EVENT_CHECK_FAILED)
    {
        const dj_test_suite_event_check* const check =
            static_cast<const dj_test_suite_event_check*>(_payload->context);

        line += std::string(check->node->name) + " " + check->text + " " +
                std::to_string(check->line);
        told->events.push_back(line);

        return D_TEST_VERDICT_PASS;
    }

    const dj_test_suite_event_node* const node =
        static_cast<const dj_test_suite_event_node*>(_payload->context);
    const std::string                     path =
        std::string((node->block != nullptr) ? node->block : "") + "/" +
        node->name;

    line += path + " " + std::to_string(node->id) + " " +
            std::to_string(node->checks) + "/" +
            std::to_string(node->checks_failed) +
            ((node->skipped) ? " skipped" : "") +
            ((node->not_run) ? " not run" : "") + " " +
            std::to_string(node->outcome);
    told->events.push_back(line);

    if (_payload->kind == D_TEST_EVENT_TEST_END)
    {
        told->ended.push_back(path);
    }

    return D_TEST_VERDICT_PASS;
}

/**
 * @brief Runs a module with the options given, its listeners recording what
 *        they are told.
 *
 * @param[in]  _module  the module.
 * @param[in]  _opts    the options.
 * @param[out] _told    what the listeners were told.
 * @return its runs.
 */
static ::djinterp::test::DModuleRun
suite_inner_jobs_run_module(
    const ::djinterp::test::DModuleSpec&    _module,
    const ::djinterp::test::DTestOptionSet& _opts,
    DSuiteInnerJobsTold&                    _told
)
{
    ::djinterp::test::DTestListeners  listeners;
    ::djinterp::test::DTestRunControl control;

    // every node's event and every failed check's: the kinds a run tells,
    // each with its node as the context, or a failed check
    for (int kind = D_TEST_EVENT_MODULE_START;
         kind <= D_TEST_EVENT_CHECK_FAILED;
         ++kind)
    {
        if ( (kind <= D_TEST_EVENT_TEST_SKIPPED) ||
             (kind == D_TEST_EVENT_CHECK_FAILED) )
        {
            (void)listeners.on(kind,
                               &suite_inner_jobs_listen,
                               &_told);
        }
    }

    control.listeners = &listeners;

    return ::djinterp::test::run_module_tests(_module,
                                              _opts,
                                              control);
}

/**
 * @brief Whether a run said a line holding `_part`.
 *
 * @param[in] _run   the run.
 * @param[in] _part  the text.
 * @return `true` when a line holds it.
 */
static bool
suite_inner_jobs_said(
    const ::djinterp::test::DTestRun& _run,
    const std::string&                _part
)
{
    for (const std::string& line : _run.said)
    {
        if (line.find(_part) != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

#endif  // a run inside a test takes workers

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)

// the inner tests
//------------------------------------------------------------------------------

// passes, saying which process ran it
static bool
suite_inner_jobs_one()
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

static bool
suite_inner_jobs_two()
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

static bool
suite_inner_jobs_three()
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

// fails
static bool
suite_inner_jobs_fails()
{
    D_TEST_EXPECT(1 + 1 == 3);

    return true;
}

// skips
static bool
suite_inner_jobs_skips()
{
    D_TEST_SKIP("not here");

    return true;
}

// runs alone
static bool
suite_inner_jobs_alone()
{
    D_TEST_EXPECT(true);

    return true;
}

// crashes its worker
static bool
suite_inner_jobs_crashes()
{
    std::abort();
}

// runs past its limit
static bool
suite_inner_jobs_hangs()
{
    const struct timespec nap = { 0, 25000000L };
    int                   i   = 0;

    for (i = 0; i < 200; ++i)
    {
        (void)::nanosleep(&nap,
                          nullptr);
    }

    D_TEST_EXPECT(true);

    return true;
}

/**
 * @brief The inner module: a block of work (passes, a failure, a skip and a
 *        serial test), one of lost tests (a crash, a hang past its limit,
 *        and a pass), and one whose teardown fails.
 *
 * @return the module.
 */
static ::djinterp::test::DModuleSpec
suite_inner_jobs_module()
{
    ::djinterp::test::DBlockSpec  work;
    ::djinterp::test::DBlockSpec  lost;
    ::djinterp::test::DBlockSpec  after;
    ::djinterp::test::DModuleSpec module;

    work.name  = "work";
    work.tests = { suite_inner_jobs_row("one",
                                        &suite_inner_jobs_one),
                   suite_inner_jobs_row("two",
                                        &suite_inner_jobs_two),
                   suite_inner_jobs_row("three",
                                        &suite_inner_jobs_three),
                   suite_inner_jobs_row("fails",
                                        &suite_inner_jobs_fails),
                   suite_inner_jobs_row("skips",
                                        &suite_inner_jobs_skips),
                   suite_inner_jobs_row("alone",
                                        &suite_inner_jobs_alone,
                                        0,
                                        D_TEST_JOBS_SERIAL) };
    lost.name  = "lost";
    lost.tests = { suite_inner_jobs_row("crashes",
                                        &suite_inner_jobs_crashes),
                   suite_inner_jobs_row("hangs",
                                        &suite_inner_jobs_hangs,
                                        200),
                   suite_inner_jobs_row("one",
                                        &suite_inner_jobs_one) };
    after.name     = "after";
    after.tests    = { suite_inner_jobs_row("one",
                                            &suite_inner_jobs_one),
                       suite_inner_jobs_row("two",
                                            &suite_inner_jobs_two) };
    after.teardown = []() -> bool
    {
        return false;
    };
    module.name   = "jobs";
    module.blocks = { work, lost, after };

    return module;
}

/**
 * @brief Runs the inner module with the options given.
 *
 * @param[in]  _opts  the options.
 * @param[out] _told  what the listeners were told.
 * @return its runs.
 */
static ::djinterp::test::DModuleRun
suite_inner_jobs_run(
    const ::djinterp::test::DTestOptionSet& _opts,
    DSuiteInnerJobsTold&                    _told
)
{
    static const ::djinterp::test::DModuleSpec module =
        suite_inner_jobs_module();

    return suite_inner_jobs_run_module(module,
                                       _opts,
                                       _told);
}

/**
 * @brief The processes a block's notes say ran its tests.
 *
 * @param[in] _run    the module's run.
 * @param[in] _block  the block.
 * @return the processes' ids.
 */
static std::set<long>
suite_inner_jobs_processes(
    const ::djinterp::test::DModuleRun& _run,
    std::size_t                         _block
)
{
    std::set<long> seen{};

    for (const ::djinterp::test::DTestRun& one : _run.blocks[_block])
    {
        for (const std::string& line : one.said)
        {
            const std::size_t at = line.find("ran in ");

            if (at != std::string::npos)
            {
                seen.insert(std::strtol(line.c_str() + at + 7,
                                        nullptr,
                                        10));
            }
        }
    }

    return seen;
}

/*
tests_suite_jobs_cpp_pool
  A pool of workers under the C++ face's runner.
  Tests the following:
  - each test's verdict and counts are a run one at a time's
  - the work ran in two processes at least, none of them this one
  - the listeners are told every event a run one at a time tells them, in
    its order: the module's and the block's, each test's, each failed
    check
  - a crash fails its test, saying its signal, and a test past its limit is
    killed at it; the test after them still runs, in a new worker
  - a teardown's failure fails the last test its worker ran under it
*/
bool
tests_suite_jobs_cpp_pool()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestJobsMode;
    using ::djinterp::test::DTestOptionSet;
    using ::djinterp::test::DTestStatus;

    DTestOptionSet      opts = ::djinterp::test::default_test_options();
    DSuiteInnerJobsTold serial_told{};
    DSuiteInnerJobsTold pool_told{};

    opts.filter = "jobs/work/*";

    const DModuleRun one = suite_inner_jobs_run(opts,
                                                serial_told);

    opts.jobs      = 3u;
    opts.jobs_mode = DTestJobsMode::pool;

    const DModuleRun pool = suite_inner_jobs_run(opts,
                                                 pool_told);

    D_TEST_REQUIRE( (one.blocks.size() == 3u)   &&
                    (pool.blocks.size() == 3u)  &&
                    (pool.blocks[0].size() == 6u) );

    std::size_t i = 0;

    // each verdict, as one at a time gives it
    for (i = 0; i < 6u; ++i)
    {
        D_TEST_EXPECT(pool.blocks[0][i].status == one.blocks[0][i].status);
        D_TEST_EXPECT(pool.blocks[0][i].checks == one.blocks[0][i].checks);
        D_TEST_EXPECT(pool.blocks[0][i].checks_failed ==
                      one.blocks[0][i].checks_failed);
    }

    D_TEST_EXPECT(pool.blocks[0][3].status == DTestStatus::failed);
    D_TEST_EXPECT(pool.blocks[0][4].status == DTestStatus::skipped);
    D_TEST_EXPECT(pool.blocks[0][5].status == DTestStatus::passed);

    // the workers, and the order the listeners were told
    const std::set<long> ran = suite_inner_jobs_processes(pool,
                                                          0u);

    D_TEST_EXPECT(ran.size() >= 2u);
    D_TEST_EXPECT(ran.count(D_INTERNAL_TESTS_JOBS_PID()) == 0u);
    D_TEST_EXPECT(pool_told.ended == serial_told.ended);
    D_TEST_EXPECT(pool_told.ended.size() == 6u);
    D_TEST_EXPECT(pool_told.events == serial_told.events);
    D_TEST_EXPECT(pool_told.events.size() > 20u);

    // a crash and a test past its limit each end one test
    DSuiteInnerJobsTold lost_told{};

    opts.filter = "jobs/lost/*";
    opts.jobs   = 2u;

    const DModuleRun lost = suite_inner_jobs_run(opts,
                                                 lost_told);

    D_TEST_REQUIRE(lost.blocks[1].size() == 3u);
    D_TEST_EXPECT(lost.blocks[1][0].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_jobs_said(lost.blocks[1][0],
                                        "crashed: signal "));
    D_TEST_EXPECT(lost.blocks[1][1].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_jobs_said(lost.blocks[1][1],
                                        "timed out: killed at its 200 ms "
                                        "limit"));
    D_TEST_EXPECT(lost.blocks[1][2].status == DTestStatus::passed);

    // a teardown's failure, its block's last test's in that worker
    DSuiteInnerJobsTold after_told{};

    opts.filter = "jobs/after/*";

    const DModuleRun after = suite_inner_jobs_run(opts,
                                                  after_told);

    D_TEST_REQUIRE(after.blocks[2].size() == 2u);
    D_TEST_EXPECT( (after.blocks[2][0].status == DTestStatus::failed) ||
                   (after.blocks[2][1].status == DTestStatus::failed) );
    D_TEST_EXPECT( (suite_inner_jobs_said(after.blocks[2][0],
                                          "teardown")) ||
                   (suite_inner_jobs_said(after.blocks[2][1],
                                          "teardown")) );

    return true;
}

/*
tests_suite_jobs_cpp_child
  A child for each test, and a stop.
  Tests the following:
  - each test has a process of its own; the verdicts are one at a time's
  - told as they end, every test is told once
  - with stop_on_failure, the run hands out no more after the failure, and
    the tests it did not reach are not run
*/
bool
tests_suite_jobs_cpp_child()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestJobsMode;
    using ::djinterp::test::DTestJobsReport;
    using ::djinterp::test::DTestOptionSet;
    using ::djinterp::test::DTestStatus;

    DTestOptionSet      opts = ::djinterp::test::default_test_options();
    DSuiteInnerJobsTold told{};

    opts.filter      = "jobs/work/one,jobs/work/two,jobs/work/three";
    opts.jobs        = 2u;
    opts.jobs_mode   = DTestJobsMode::child;
    opts.jobs_report = DTestJobsReport::ended;

    const DModuleRun child = suite_inner_jobs_run(opts,
                                                  told);

    D_TEST_REQUIRE(child.blocks[0].size() == 6u);
    D_TEST_EXPECT(suite_inner_jobs_processes(child,
                                             0u).size() == 3u);
    D_TEST_EXPECT( (child.blocks[0][0].status == DTestStatus::passed)  &&
                   (child.blocks[0][1].status == DTestStatus::passed)  &&
                   (child.blocks[0][2].status == DTestStatus::passed) );
    D_TEST_EXPECT(told.ended.size() == 3u);

    // a stop: one at a time after the failure, so nothing is out beside it
    DSuiteInnerJobsTold stopped{};

    opts.filter          = "jobs/work/*";
    opts.jobs            = 1u;
    opts.stop_on_failure = true;

    const DModuleRun one = suite_inner_jobs_run(opts,
                                                stopped);

    opts.jobs = 2u;

    DSuiteInnerJobsTold jobs_stopped{};
    const DModuleRun    jobs = suite_inner_jobs_run(opts,
                                                    jobs_stopped);

    D_TEST_EXPECT(one.blocks[0][5].not_run);
    D_TEST_EXPECT(jobs.blocks[0][3].status == DTestStatus::failed);
    D_TEST_EXPECT(jobs.blocks[0][5].not_run);
    D_TEST_EXPECT(jobs_stopped.ended.size() == 6u);

    return true;
}

#else

// Windows' worker processes are the program run again, which a run inside
// a test cannot take
bool
tests_suite_jobs_cpp_pool()
{
    D_TEST_SKIP("a run inside a test takes no worker processes on Windows");

    return true;
}

bool
tests_suite_jobs_cpp_child()
{
    D_TEST_SKIP("a run inside a test takes no worker processes on Windows");

    return true;
}

#endif  // !defined(_WIN32)
#else

bool
tests_suite_jobs_cpp_pool()
{
    D_TEST_SKIP("worker processes are not built here");

    return true;
}

bool
tests_suite_jobs_cpp_child()
{
    D_TEST_SKIP("worker processes are not built here");

    return true;
}

#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS

// the inner tests, in threads
//------------------------------------------------------------------------------

// suite_inner_jobs_here
//   variable: a byte each thread has of its own; its address, in a note,
// says which thread ran a test.
static thread_local char suite_inner_jobs_here = 0;

// passes, saying which thread ran it, a worker thread beside others
static bool
suite_inner_jobs_mark()
{
    (void)D_TEST_NOTE("in thread %p.",
                      static_cast<void*>(&suite_inner_jobs_here));
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_BESIDE);

    return true;
}

// fails, a check of its own
static bool
suite_inner_jobs_mark_fails()
{
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_NO_THREAD);

    return true;
}

// a serial test: alone, and the environment its to change
static bool
suite_inner_jobs_mark_alone()
{
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_ALONE);
    D_TEST_EXPECT(d_test_setenv("DTEST_JOBS_THREADS_CPP",
                                "alone"));

    return true;
}

// beside others: refused the environment, so it fails, saying why
static bool
suite_inner_jobs_mark_shares()
{
    (void)d_test_setenv("DTEST_JOBS_THREADS_CPP",
                        "beside");

    return true;
}

/**
 * @brief The inner module of threads' tests: four that say their thread, a
 *        failure, a serial test and one refused the environment.
 *
 * @return the module.
 */
static ::djinterp::test::DModuleSpec
suite_inner_jobs_thread_module()
{
    ::djinterp::test::DBlockSpec  work;
    ::djinterp::test::DModuleSpec module;

    work.name  = "work";
    work.tests = { suite_inner_jobs_row("mark1",
                                        &suite_inner_jobs_mark),
                   suite_inner_jobs_row("mark2",
                                        &suite_inner_jobs_mark),
                   suite_inner_jobs_row("mark3",
                                        &suite_inner_jobs_mark),
                   suite_inner_jobs_row("mark4",
                                        &suite_inner_jobs_mark),
                   suite_inner_jobs_row("fails",
                                        &suite_inner_jobs_mark_fails),
                   suite_inner_jobs_row("alone",
                                        &suite_inner_jobs_mark_alone,
                                        0,
                                        D_TEST_JOBS_SERIAL),
                   suite_inner_jobs_row("shares",
                                        &suite_inner_jobs_mark_shares) };
    module.name   = "threads";
    module.blocks = { work };

    return module;
}

/**
 * @brief Checks that a run of the options takes worker processes where they
 *        are built, else one job, saying why, in the words given.
 *
 * @param[in]  _opts  the options, asking for threads.
 * @param[in]  _jobs  the jobs they ask for.
 * @param[in]  _why   words the reason holds.
 */
static void
suite_inner_jobs_moved(
    const ::djinterp::test::DTestOptionSet& _opts,
    std::size_t                             _jobs,
    const char*                             _why
)
{
    ::djinterp::test::DTestJobsMode mode =
        ::djinterp::test::DTestJobsMode::automatic;
    std::string why{};

    D_TEST_EXPECT(::djinterp::test::internal::test_jobs_count(_opts,
                                                              mode,
                                                              why) ==
                  ( (D_INTERNAL_TESTS_JOBS_INSIDE) ? _jobs : 1u ));
    D_TEST_EXPECT(why.find(_why) != std::string::npos);
    D_TEST_EXPECT( (!D_INTERNAL_TESTS_JOBS_INSIDE) ||
                   (mode == ::djinterp::test::DTestJobsMode::pool) );

    return;
}

/*
tests_suite_jobs_cpp_threads
  Worker threads under the C++ face's runner.
  Tests the following:
  - each verdict: four passes, a failure, the serial test's pass, and the
    refused test's failure, saying why
  - more than one thread ran the tests, none of them this one; each knew it
    ran beside others, and the serial test that it ran alone
  - the listeners are told the tests' ends in the run's order, as a run one
    at a time tells them
  - a run that asks for leak checks takes worker processes, where they are
    built, saying why; else one job, saying why
  - under LeakSanitizer, which checks the whole process, a run that asks for
    threads takes worker processes, where they are built, saying why; else
    one job, saying why; and nothing else here is threads'
*/
bool
tests_suite_jobs_cpp_threads()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestJobsMode;
    using ::djinterp::test::DTestOptionSet;
    using ::djinterp::test::DTestStatus;

    static const ::djinterp::test::DModuleSpec module =
        suite_inner_jobs_thread_module();
    DTestOptionSet      opts = ::djinterp::test::default_test_options();
    DSuiteInnerJobsTold serial_told{};
    DSuiteInnerJobsTold thread_told{};

    const DModuleRun one = suite_inner_jobs_run_module(module,
                                                       opts,
                                                       serial_told);

    opts.jobs      = 3u;
    opts.jobs_mode = DTestJobsMode::thread;

    // under LeakSanitizer: worker processes, else one job, saying why
    if (d_test_leak_checker() == D_TEST_LEAK_LSAN)
    {
        suite_inner_jobs_moved(opts,
                               3u,
                               "LeakSanitizer");

        return true;
    }

    const DModuleRun threads = suite_inner_jobs_run_module(module,
                                                           opts,
                                                           thread_told);

    D_TEST_REQUIRE( (one.blocks.size() == 1u)      &&
                    (threads.blocks.size() == 1u)  &&
                    (threads.blocks[0].size() == 7u) );

    std::size_t i = 0;

    // each verdict
    for (i = 0; i < 4u; ++i)
    {
        D_TEST_EXPECT(threads.blocks[0][i].status == DTestStatus::passed);
    }

    D_TEST_EXPECT(threads.blocks[0][4].status == DTestStatus::failed);
    D_TEST_EXPECT(threads.blocks[0][5].status == DTestStatus::passed);
    D_TEST_EXPECT(threads.blocks[0][6].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_jobs_said(threads.blocks[0][6],
                                        "it changes the environment, which "
                                        "is the whole process's"));

    // the threads: two at least, not this one
    std::set<std::string> seen{};
    char                  mine[40] = {0};

    (void)std::snprintf(mine,
                        sizeof(mine),
                        "%p",
                        static_cast<void*>(&suite_inner_jobs_here));

    for (const ::djinterp::test::DTestRun& run : threads.blocks[0])
    {
        for (const std::string& line : run.said)
        {
            const std::size_t at = line.find("in thread ");

            if (at != std::string::npos)
            {
                seen.insert(line.substr(at + 10,
                                        line.find('.', at + 10) -
                                            (at + 10)));
            }
        }
    }

    D_TEST_EXPECT(seen.size() >= 2u);
    D_TEST_EXPECT(seen.count(mine) == 0u);

    // the tests' ends, in the run's order
    D_TEST_EXPECT(thread_told.ended == serial_told.ended);
    D_TEST_EXPECT(thread_told.ended.size() == 7u);

    // leak checks: the whole process's
    opts.leak_check = true;
    suite_inner_jobs_moved(opts,
                           3u,
                           "leak checks");

    return true;
}

#else

// the run needs worker threads, which this build has not got
bool
tests_suite_jobs_cpp_threads()
{
    D_TEST_SKIP("no worker threads in this build (D_CFG_TEST_JOBS_THREADS)");

    return true;
}

#endif  // D_TEST_SUITE_HAS_JOB_THREADS

NS_END  // testing
NS_END  // djinterp
