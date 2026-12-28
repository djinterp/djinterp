/*******************************************************************************
* djinterp [test]                                                   test_scope.h
*
* What a test changes for its length, and gets back when it ends.
*   A test may ask for a temporary directory of its own, set or remove an
* environment variable, move the working directory, or hand over a cleanup
* of its own. Each is undone as the test ends, the last first: the directory
* is removed with everything in it, the variable and the working directory
* are put back as they were, and the cleanups are called. A run's runner
* opens a scope for each test, and one for the run, so the same calls made
* in a setup hook last until the run ends.
*
*   Both faces' runners open and close the scopes: a C suite's tests, the C++
* face's run_module and run_test, and a test isolated in a child process,
* whose directory the parent removes even when the child crashed. A jobs
* run's workers (test_jobs.h) each make their tests' directories in one of
* their own, inside the run's: a worker process's named w and its process's
* number, a worker thread's t and its own. Outside a run there is no scope,
* and the calls do nothing and answer so.
*
*   Not thread-safe, as a suite is not: one test runs at a time in a
* thread, and its own threads leave these calls to it. Where worker threads
* are built (D_TEST_SUITE_HAS_JOB_THREADS), each thread's scopes are its own;
* the working directory and the environment are the process's still, and a
* test beside others in a worker thread is refused them (test_jobs.h).
*
* HOW TO USE
* ----------
*     static bool
*     tests_config_reads_home(void)
*     {
*         const char* const dir = d_test_temp_dir();
*
*         D_TEST_REQUIRE(dir != NULL);
*         D_TEST_REQUIRE(d_test_setenv("HOME", dir));
*         D_TEST_REQUIRE(d_test_chdir(dir));
*         D_TEST_REQUIRE(config_load() == 0);
*
*         return true;
*     }
*
*   As the test ends, HOME and the working directory are as they were, and
* the directory is gone, unless the run keeps it (--keep-temp).
*
* OPTIONS
* -------
*   The run's keep_temp (test_suite_options.h, --keep-temp): whether a test's
* directory is kept when the test ends, never, when it failed, or always.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_KEEP_TEMP, in modules/test/config/c/cfg_test_suite.h: the
* option's default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_scope.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  fn_test_cleanup
2.  FUNCTIONS
    ---------
    1.  What a test changes
    2.  For a runner
*/

#ifndef DJINTERP_C_TEST_SCOPE_H
#define DJINTERP_C_TEST_SCOPE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    fn_test_cleanup
//------------------------------------------------------------------------------
// fn_test_cleanup
//   type: a cleanup a test hands to d_test_defer, called with its context as
// the scope it was handed to ends.
typedef void (*fn_test_cleanup)(void* _context);


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    What a test changes
//------------------------------------------------------------------------------

/**
 * @brief Hands a cleanup to the scope open, to be called as it ends: after
 *        any handed over later, before any handed over earlier.
 *
 * @param[in] _fn       the cleanup.
 * @param[in] _context  what it is called with; may be `NULL`.
 * @return `true` when it was taken; `false` outside a run, for a `NULL`
 *         `_fn`, or when out of memory, and then it is not called.
 */
bool
d_test_defer(
    fn_test_cleanup _fn,
    void*           _context
);

/**
 * @brief The open scope's own directory, made empty at the first call and
 *        removed with everything in it as the scope ends, unless the run
 *        keeps it.
 *
 * @note Each test's is its own, under a directory the run makes in the
 *       system's temporary one (d_dir_temp), named dtest-, a number, and
 *       the test's number. A setup hook's is the run's, or its block's.
 *
 * @return the directory's path, valid until the scope ends; `NULL` outside
 *         a run, or when it could not be made (errno says why).
 */
const char*
d_test_temp_dir(void);

/**
 * @brief Sets an environment variable for the open scope's length; as it
 *        ends, the variable has its value again, or is unset again.
 *
 * @param[in] _name   the variable's name.
 * @param[in] _value  its value, copied; `NULL` or "" removes it, as
 *                    d_setenv's "" does on every platform.
 * @return `true` when it was set or removed; `false` outside a run, for a
 *         name the platform refuses, or when out of memory, and then nothing
 *         changed.
 */
bool
d_test_setenv(
    const char* _name,
    const char* _value
);

/**
 * @brief Moves the working directory for the open scope's length; as it
 *        ends, the directory it moved from is the working one again.
 *
 * @warning The working directory is the process's, so every thread of the
 *          test resolves relative paths against it.
 *
 * @param[in] _path  the directory to move to.
 * @return `true` when it moved; `false` outside a run, when the move failed
 *         (errno says why), or when out of memory, and then nothing changed.
 */
bool
d_test_chdir(
    const char* _path
);

// 2.2    For a runner
//------------------------------------------------------------------------------

/**
 * @brief Opens a scope, inside any open: what is changed from now is undone
 *        when it closes.
 *
 * @return its depth, for d_test_scope_close; `(size_t)-1` when out of
 *         memory, and then no scope opened.
 */
size_t
d_test_scope_open(void);

/**
 * @brief Closes the scope opened at `_depth`, and any still open inside it,
 *        the innermost first: each change undone, the last first, and its
 *        directory removed or kept.
 *
 * @note When the outermost scope closes, the run's directory is removed too,
 *       unless a directory in it was kept.
 *
 * @param[in] _depth   as d_test_scope_open gave it; `(size_t)-1` does
 *                     nothing.
 * @param[in] _failed  whether what the scope held failed, for
 *                     D_TEST_SUITE_KEEP_TEMP_FAILED.
 * @param[in] _keep    D_TEST_SUITE_KEEP_TEMP_*.
 * @return the path of the scope's directory when it was kept, valid until
 *         the next call of this function, for the runner to name it; `NULL`
 *         when there was none, or it was removed.
 */
const char*
d_test_scope_close(
    size_t _depth,
    bool   _failed,
    int    _keep
);

/**
 * @brief How many changes the open scopes hold, for d_test_scope_unwind.
 *
 * @return the count.
 */
size_t
d_test_scope_changes(void);

/**
 * @brief Undoes the changes made since d_test_scope_changes gave
 *        `_changes`, the last first, leaving every scope and directory
 *        open: what a test's child process does before it ends, so its
 *        cleanups run, and its directory is left for the parent.
 *
 * @param[in] _changes  as d_test_scope_changes gave it.
 */
void
d_test_scope_unwind(
    size_t _changes
);

/**
 * @brief Makes the run's directory, before a runner forks a test's child
 *        process, so the directory the child makes is one the parent can
 *        find and remove.
 *
 * @return `true` when the run's directory is there.
 */
bool
d_test_scope_before_fork(void);

/**
 * @brief A jobs run's worker, just forked or run again, takes a directory
 *        of its own in the run's, named for its process (w and its number),
 *        so its tests' directories and those of the tests beside it, in
 *        other workers, keep apart; it has kept nothing yet (test_jobs.h).
 *
 * @param[in] _pid  the worker's process.
 * @return `true` when it has its own directory in the run's; else it makes
 *         a run's directory of its own when a test first asks for one.
 */
bool
d_test_scope_worker_begin(
    long _pid
);

/**
 * @brief A worker at its end: its directory goes, unless it kept one in it.
 */
void
d_test_scope_worker_end(void);

/**
 * @brief A worker's directory once the worker is gone, in the parent: where
 *        the run keeps no directory, removed with whatever a lost worker
 *        left; else kept, since a worker that ended may have kept a
 *        failure's in it, and a lost one's holds its lost test's.
 *
 * @param[in] _pid   the worker's process.
 * @param[in] _keep  whether the run keeps any directory (--keep-temp).
 * @return the kept directory's path, the caller's to free; or `NULL`.
 */
char*
d_test_scope_worker_lost(
    long _pid,
    bool _keep
);

/**
 * @brief The parent, its workers ended: what they kept stays, and the run's
 *        directory with it; an empty one goes now.
 */
void
d_test_scope_workers_ended(void);

/**
 * @brief The run's directory, as the calling thread knows it: the one
 *        d_test_scope_before_fork made, for a runner to give its worker
 *        threads; `NULL` while there is none.
 *
 * @return the path, the scope's own; or `NULL`.
 */
const char*
d_test_scope_run_dir(void);

/**
 * @brief A jobs run's worker thread, just started, takes a directory of its
 *        own in the run's, named t and its number, so its tests'
 *        directories keep apart from those of the threads beside it.
 *
 * @param[in] _run_dir  the run's directory, as its parent gave it; may be
 *                      `NULL`.
 * @param[in] _number   the thread's number in the run, from 1.
 * @return `true` when it has its own directory; else it makes a run's
 *         directory of its own when a test first asks for one.
 */
bool
d_test_scope_thread_begin(
    const char* _run_dir,
    long        _number
);

/**
 * @brief A worker thread at its end: its scopes closed, its directory gone
 *        unless it kept one in it, and what the thread held freed.
 */
void
d_test_scope_thread_end(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SCOPE_H
