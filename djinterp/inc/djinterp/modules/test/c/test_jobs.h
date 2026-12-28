/*******************************************************************************
* djinterp [test]                                                    test_jobs.h
*
* Jobs: a run's spec tests side by side, in worker processes or threads,
* reported as one run.
*   --jobs=N runs N tests at a time, and --jobs=auto as many as the machine
* has cores (d_test_cores). One is the default, so a run is as it was until
* it asks. How they run is the run's to choose (--jobs-mode): a pool of
* worker processes forked once, each handed a test at a time
* (D_TEST_JOBS_POOL); a child process for each test, N at a time
* (D_TEST_JOBS_CHILD); or threads of the one process (D_TEST_JOBS_THREAD),
* where every test must be safe to run beside the others. D_TEST_JOBS_AUTO,
* the default, takes the pool where the platform can fork; where it cannot,
* the run takes one job and says so, since threads change what a test may
* share, and are for a run that asks for them.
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
*   D_CFG_TEST_JOBS, D_CFG_TEST_JOBS_MODE, D_CFG_TEST_JOBS_REPORT and
* D_CFG_TEST_JOBS_ORDER, in modules/test/config/c/cfg_test_suite.h: the
* options' defaults: 1, auto, ordered and longest.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_jobs.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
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
2.  FUNCTIONS
    ---------
    1.  d_test_cores
    2.  d_test_jobs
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
//   constant: a pool of worker processes where the platform can fork;
// elsewhere one job.
#define D_TEST_JOBS_AUTO    0

// D_TEST_JOBS_POOL
//   constant: worker processes forked once, each handed a test at a time.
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


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

D_EXTERN_C_BEGIN

// dj_test_suite_options
//   struct: test_suite_options.h's.
struct dj_test_suite_options;

// 2.1    d_test_cores
//------------------------------------------------------------------------------
size_t d_test_cores(void);

// 2.2    d_test_jobs
//------------------------------------------------------------------------------
size_t d_test_jobs(const struct dj_test_suite_options* _options,
                   int*                                _mode,
                   char*                               _why,
                   size_t                              _size);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_JOBS_H
