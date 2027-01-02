/*******************************************************************************
* djinterp [test]                                                    test_jobs.h
*
* Jobs: a run's spec tests side by side, in worker processes or threads,
* reported as one run.
*   --jobs=N runs N tests at a time, and --jobs=auto as many as the machine
* has cores (d_test_cores). One is the default, so a run is as it was until
* it asks. How they run is the run's to choose (--jobs-mode): a pool of
* worker processes started once, each handed a test at a time
* (D_TEST_JOBS_POOL); a child process for each test, N at a time
* (D_TEST_JOBS_CHILD); or threads of the one process (D_TEST_JOBS_THREAD),
* where every test must be safe to run beside the others. D_TEST_JOBS_AUTO,
* the default, takes the pool where worker processes are built; where they
* are not, the run takes one job and says so, since threads change what a
* test may share, and are for a run that asks for them. A worker process is
* a fork of the run, or the program run again as a worker for it, always on
* Windows and elsewhere by --child=exec (test_child.h), which takes its
* tests by where they were written.
*   In threads, DTest's own state is each thread's own: its suite, the test it
* runs, where that test's checks go, its scopes and their directories, and
* its stack of fixtures set up. What is the whole process's stays shared:
* fakes, fixtures' values, captured output and ending checks, snapshot
* redactions, the defaults a runner sets for checks made with no suite, the
* environment and the working directory. A test that uses them is tagged
* serial, and runs alone; a test beside others is refused them, and fails,
* saying why (d_test_jobs_refuses). A run that asks for leak checks or
* isolation, or runs under LeakSanitizer, takes worker processes where they
* are built, else one job, and says why: LeakSanitizer checks a child
* process, such as an ending check's, as a process of one thread, and would
* count what the other threads hold as leaked. No one can kill a thread: a
* test past its limit fails when it returns, or ends the run there where the
* run keeps a watchdog, and a crash ends the run. Threads are built with
* D_CFG_TEST_JOBS_THREADS, which needs c/sync's threads.
*   Any test goes to any worker. A worker runs a module's and a block's
* setup before the first test it takes from them, and their teardown when
* it is done with them; each worker holds its own run fixtures; a test's
* before_each and after_each run around it, as ever. A teardown's failure
* fails the last test the worker ran under it. A test, block or module
* tagged `serial` (D_TEST_JOBS_SERIAL) runs alone, no other test running
* beside it.
*   Tests are handed out a module and a block at a time, in the run's order
* (its shuffle and its failures first included), so a worker never goes back
* to a block it has left; within a block the longest go first by the state
* file's last times, where the run keeps one (D_TEST_JOBS_LONGEST), or in the
* run's order (D_TEST_JOBS_RUN). The report is the run's: its tests in the
* run's order (D_TEST_JOBS_ORDERED), each told to the listeners and the
* streams once those before it are; or in the order they end
* (D_TEST_JOBS_ENDED), told as they end. A test past its time limit is
* killed with its worker, and a crash ends one test, not the run; a new
* worker takes the next test. A stop (--stop-on-failure, --max-failures)
* hands out no more, and the tests it did not reach are not run.
*   Imperative suites, --list, --list-probes and --break run one job, and so
* does a mode this build cannot run, saying why.
*
* HOW TO USE
* ----------
*     ./my_tests --jobs=auto
*     ./my_tests --jobs=4 --jobs-mode=child --jobs-report=ended
*
*     static const struct dj_test_case_spec rows[] =
*     {
*         D_TEST_CASE_TAGS(tests_port_bind, "binds the fixed port", "serial")
*     };
*
* OPTIONS
* -------
*   dj_test_suite_options' jobs (--jobs=N|auto): how many tests at a time,
* D_TEST_JOBS_CORES for the machine's cores. jobs_mode (--jobs-mode=auto|
* pool|child|thread), jobs_report (--jobs-report=ordered|ended) and
* jobs_order (--jobs-order=longest|run): how they run, how they are told,
* and the order they are handed out.
*
* CONFIGURATION
* -------------
*   The D_CFG_TEST_JOBS family, in modules/test/config/c/cfg_test_suite.h:
* the options' defaults (one job, auto, ordered, longest), and whether worker
* processes (built by default) and worker threads (left out by default) are
* built.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_jobs.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  How many
    2.  How they run
    3.  How they are told
    4.  The order they are handed out
    5.  D_TEST_JOBS_SERIAL
    6.  A worker thread
2.  FUNCTIONS
    ---------
    1.  d_test_cores
    2.  d_test_jobs
    3.  d_test_jobs_thread
    4.  d_test_jobs_thread_set
    5.  d_test_jobs_refuses
*/

#ifndef DJINTERP_C_TEST_JOBS_H
#define DJINTERP_C_TEST_JOBS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    How many
//------------------------------------------------------------------------------
// D_TEST_JOBS_CORES
//   constant: a run's jobs: as many as the machine has cores (--jobs=auto).
#define D_TEST_JOBS_CORES   0

// D_TEST_JOBS_MAX
//   constant: the most jobs a run takes; more are held to it.
#define D_TEST_JOBS_MAX     256

// 1.2    How they run
//------------------------------------------------------------------------------
// D_TEST_JOBS_AUTO
//   constant: a pool of worker processes where they are built; elsewhere one
// job.
#define D_TEST_JOBS_AUTO    0

// D_TEST_JOBS_POOL
//   constant: worker processes started once, each handed a test at a time.
#define D_TEST_JOBS_POOL    1

// D_TEST_JOBS_CHILD
//   constant: a child process for each test, so many at a time.
#define D_TEST_JOBS_CHILD   2

// D_TEST_JOBS_THREAD
//   constant: threads of the one process; every test must be safe to run
// beside the others.
#define D_TEST_JOBS_THREAD  3

// 1.3    How they are told
//------------------------------------------------------------------------------
// D_TEST_JOBS_ORDERED
//   constant: the tests in the run's order, each told once those before it
// are.
#define D_TEST_JOBS_ORDERED 0

// D_TEST_JOBS_ENDED
//   constant: the tests in the order they end, each told as it ends.
#define D_TEST_JOBS_ENDED   1

// 1.4    The order they are handed out
//------------------------------------------------------------------------------
// D_TEST_JOBS_LONGEST
//   constant: within a block, the longest first by the state file's last
// times, where the run keeps one; else as D_TEST_JOBS_RUN.
#define D_TEST_JOBS_LONGEST 0

// D_TEST_JOBS_RUN
//   constant: in the run's order.
#define D_TEST_JOBS_RUN     1

// 1.5    D_TEST_JOBS_SERIAL
//------------------------------------------------------------------------------
// D_TEST_JOBS_SERIAL
//   constant: the tag that runs a test, or a block's or a module's tests,
// alone.
#define D_TEST_JOBS_SERIAL  "serial"

// 1.6    A worker thread
//------------------------------------------------------------------------------
// D_TEST_JOBS_NO_THREAD
//   constant: a thread that runs no job of a run's: every thread, until a
// runner says otherwise.
#define D_TEST_JOBS_NO_THREAD  0

// D_TEST_JOBS_BESIDE
//   constant: a worker thread whose test runs beside others: the process's
// things are refused it.
#define D_TEST_JOBS_BESIDE     1

// D_TEST_JOBS_ALONE
//   constant: a worker thread whose test runs alone (serial): the process's
// things are its to use.
#define D_TEST_JOBS_ALONE      2


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

D_EXTERN_C_BEGIN

// dj_test_suite_options
//   struct: test_suite_options.h's.
struct dj_test_suite_options;

// 2.1    d_test_cores
//------------------------------------------------------------------------------
/**
 * @brief How many cores the machine offers this process.
 *
 * @return how many; 1 where the system does not say.
 */
size_t
d_test_cores(void);

// 2.2    d_test_jobs
//------------------------------------------------------------------------------
/**
 * @brief How many jobs a run with these options has, and how they run.
 *
 * @param[in]  _options  the options.
 * @param[out] _mode     receives D_TEST_JOBS_POOL, _CHILD or _THREAD, for
 *                       more than one job; may be `NULL`.
 * @param[out] _why      receives why a run that asks for more has one, ""
 *                       when nothing keeps it to one; may be `NULL`.
 * @param[in]  _size     the room in `_why`.
 * @return how many, 1 or more.
 */
size_t
d_test_jobs(
    const struct dj_test_suite_options* _options,
    int*                                _mode,
    char*                               _why,
    size_t                              _size
);

// 2.3    d_test_jobs_thread
//------------------------------------------------------------------------------
/**
 * @brief Says what the calling thread is to a run's jobs.
 *
 * @return D_TEST_JOBS_NO_THREAD, D_TEST_JOBS_BESIDE or D_TEST_JOBS_ALONE.
 */
int
d_test_jobs_thread(void);

// 2.4    d_test_jobs_thread_set
//------------------------------------------------------------------------------
/**
 * @brief Says what the calling thread is to a run's jobs: a runner's worker
 *        thread says so as it starts, and for each test whether it runs
 *        alone; NO_THREAD as it ends. Where worker threads are not built,
 *        the one value is every thread's.
 *
 * @param[in] _how  D_TEST_JOBS_NO_THREAD, D_TEST_JOBS_BESIDE or
 *                  D_TEST_JOBS_ALONE.
 * @return what it was.
 */
int
d_test_jobs_thread_set(
    int _how
);

// 2.5    d_test_jobs_refuses
//------------------------------------------------------------------------------
/**
 * @brief Refuses the running test a thing that is the whole process's, in a
 *        worker thread whose test runs beside others: the test fails, the
 *        failure naming `_what` and the serial tag. Anywhere else nothing
 *        is refused.
 *
 * @param[in] _what  what the test does, as "it calls a fake".
 * @return `true` when it was refused.
 */
bool
d_test_jobs_refuses(
    const char* _what
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_JOBS_H
