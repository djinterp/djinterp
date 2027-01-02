/*******************************************************************************
* djinterp [test]                                                   test_child.h
*
* A test's child process: how DTest starts one, and how a child that crashed
* reads. A test runs in a child of its own where the run isolates it
* (--timeout-mode=isolate), and an ending check (D_TEST_EXPECT_EXIT and its
* kin) runs its expression in one, so that a crash, an exit or a kill at the
* test's limit ends the child, not the run.
*   A child is a fork of the run (D_TEST_CHILD_FORK) where the system has
* fork, or the program run again for its one test (D_TEST_CHILD_EXEC): the
* same program with the same arguments, which runs that test alone, as far
* as its ending check or its isolated test, and tells the parent on a pipe
* how the check's expression went, or what the isolated test recorded; it
* takes the run's directory and its scopes' numbers, so the test's
* directories there are the parent's. Windows has no fork, so a child there is always the program run
* again (CreateProcessW, in a job object, so that the test's own children
* end with it); elsewhere fork is the default and exec an option
* (--child=exec), which gives the child none of the run's threads or state.
*   The program run again finds its test by the path of the test the run
* began with, a spec test's (D_TEST, D_TEST_CASE and their kin), and counts
* the ending checks and isolated tests under it until it reaches the one it
* was started for: one in an inner suite, or deep in a test, is reached so.
* The ones before it give what they gave in the parent, an ending check its
* verdict and output, an isolated test its results, so the test goes on
* there as it did. The program must take the same way: a test whose way
* depends on time or chance may not reach its child's event there, which
* fails it and says so. An imperative suite's tests cannot be found by path:
* their ending checks are noted as not checked, and their isolated tests
* run in place.
*   On Windows a child that crashes ends with its structured exception's
* code (0xC0000005 for an access violation). DTest names it, as POSIX's
* signal is named (d_test_exception_name); D_TEST_EXPECT_SIGNAL's signals
* match their exceptions (SIGSEGV an access violation, a stack overflow or an
* in-page error; SIGFPE a divide by zero or an overflow; SIGILL an illegal or
* privileged instruction; SIGABRT an abort, which the child tells, a fast
* fail, an invalid parameter, or an exit with 3, abort's code), and
* D_TEST_EXPECT_EXCEPTION_CODE checks a code itself.
*
* HOW TO USE
* ----------
*     D_TEST(parse, refused, "a NULL input is refused by abort")
*     {
*         D_TEST_EXPECT_SIGNAL(SIGABRT, parse_or_abort(NULL));
*
*         return true;
*     }
*
*     D_TEST(driver, bad_pointer, "a bad pointer is an access violation")
*     {
*         D_TEST_EXPECT_EXCEPTION_CODE(0xC0000005ul, driver_poke(NULL));
*
*         return true;
*     }
*
* OPTIONS
* -------
*   child (--child=HOW): fork or exec, how a test's child starts; a djin row
* and the environment's DJINTERP_TEST_CHILD too.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_CHILD (0, fork) is child's default (cfg_test_suite.h); a
* Windows build always runs a child again.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_child.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_CHILD_FORK
    2.  D_TEST_CHILD_EXEC
    3.  D_TEST_ENDS_EXCEPTION
2.  FUNCTIONS
    ---------
    1.  How a child starts
    2.  Exceptions
    3.  A runner's tests
    4.  A runner's isolated tests
    5.  A runner's workers
3.  MACROS
    ------
    1.  D_TEST_EXPECT_EXCEPTION_CODE
    2.  D_TEST_REQUIRE_EXCEPTION_CODE
    3.  D_TEST_CHECK_EXCEPTION_CODE
*/

#ifndef DJINTERP_C_TEST_CHILD_H
#define DJINTERP_C_TEST_CHILD_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"                        // framework root
#include "../../../env/env.h"                           // D_ENV_PP_HAS_VARIADIC_MACROS
#include "../../../../re_std/c/cstdint/dstdint.h"  // intptr_t, uint64_t


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1
// D_TEST_CHILD_FORK
//   constant: a test's child is a fork of the run, which carries the run's
// state into it; POSIX's default.
#define D_TEST_CHILD_FORK 0

// 1.2
// D_TEST_CHILD_EXEC
//   constant: a test's child is the program run again for that test, which
// starts afresh; Windows' only way.
#define D_TEST_CHILD_EXEC 1

// 1.3
// D_TEST_ENDS_EXCEPTION
//   constant: an ending check of a structured exception's code, which only
// Windows' children end with (D_TEST_ENDS_EXIT and D_TEST_ENDS_SIGNAL are
// test_suite.h's).
#define D_TEST_ENDS_EXCEPTION 3

// D_INTERNAL_TEST_CHILD_ENV
//   constant: the environment variable that tells the program run again
// which test, and which of its children, it runs.
#define D_INTERNAL_TEST_CHILD_ENV "DJINTERP_TEST_CHILD_OF"

// D_INTERNAL_TEST_CHILD_ABORTED
//   constant: the eight bytes an isolated test's child on Windows sends in
// place of its message when the test aborts, abort's exit code, 3, being an
// exit's too (d_test_child_isolate_mine).
#define D_INTERNAL_TEST_CHILD_ABORTED "DTSTABRT"

D_EXTERN_C_BEGIN

// a run's options (test_suite_options.h), which a child's run takes
struct dj_test_suite_options;


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    How a child starts
//------------------------------------------------------------------------------
/**
 * @brief How the run's test children start: as its options' child says,
 *        where the system allows it.
 *
 * @return D_TEST_CHILD_EXEC on Windows and where the options ask it and the
 *         program can be run again; D_TEST_CHILD_FORK otherwise.
 */
int
d_test_child_how(void);

/**
 * @brief Whether a test's child can be the program run again here: on
 *        Windows, and on POSIX where a runner was given the program's
 *        arguments and the system shows its POSIX calls.
 *
 * @return `true` when it can.
 */
bool
d_test_child_can_exec(void);

/**
 * @brief Whether this process is a test's child, the program run again for
 *        it.
 *
 * @return `true` in such a child.
 */
bool
d_test_child_again(void);

/**
 * @brief Whether an isolated test met now runs in a child of its own: not
 *        in the program run again before it reaches what it was run for,
 *        which passes the events before it by as the parent had them.
 *
 * @return `false` in such a child; `true` elsewhere.
 */
bool
d_test_child_isolates(void);

// 2.2    Exceptions
//------------------------------------------------------------------------------
/**
 * @brief A structured exception's name, as a report says it: "an access
 *        violation" for 0xC0000005.
 *
 * @param[in] _code  the code, as a child that crashed on Windows ended with.
 * @return the name, constant; `NULL` for a code DTest does not know.
 */
const char*
d_test_exception_name(
    unsigned long _code
);

/**
 * @brief The signal a structured exception stands for in an ending check:
 *        SIGSEGV for an access violation, a stack overflow, an in-page
 *        error or an array bound; SIGFPE for a divide by zero, an overflow
 *        or a floating point fault; SIGILL for an illegal or privileged
 *        instruction; SIGABRT for a fast fail, an invalid parameter or an
 *        unhandled C++ exception; SIGINT for a Ctrl+C.
 *
 * @param[in] _code  the code.
 * @return the signal, or 0 for none.
 */
int
d_test_exception_signal(
    unsigned long _code
);

// 2.3    A runner's tests
//------------------------------------------------------------------------------
/**
 * @brief A runner tells the children that a test of the run's own, not an
 *        inner suite's, starts an attempt: its path counts the ending checks
 *        and isolated tests under it from here.
 *
 * @param[in] _path  the test's path, module/block/name; `NULL` for a test
 *                   that cannot be found by path (an imperative suite's).
 * @return `true` when the attempt is the run's own, and the runner calls
 *         d_test_child_top_end as it ends; `false` inside another test.
 *
 * Both faces' runners call it and d_test_child_top_end; a test does not.
 */
bool
d_test_child_top_begin(
    const char* _path
);

/**
 * @brief A runner tells the children that the attempt it began ended.
 */
void
d_test_child_top_end(void);

/**
 * @brief Readies a run, its options read: the program's arguments kept for
 *        children run again (d_test_child_args); and where this process is
 *        such a child, the options of a run begun outside its test made a
 *        child's: no report, and no stream, file or list of its own, one run
 *        of one job, no retries, no watch, no shard and no limit, which the
 *        parent keeps. A runner calls it, as do d_test_suite_new and
 *        d_test_suite_set_options, with no arguments.
 *
 * @param[in]     _argc     the argument count, or 0.
 * @param[in]     _argv     the arguments, or `NULL`.
 * @param[in,out] _options  the run's options.
 * @return `true` when it made them a child's.
 */
bool
d_test_child_prepare(
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options
);

/**
 * @brief A runner gives the program's arguments, as main received them,
 *        which a child run again on POSIX is started with; the first given
 *        are kept.
 *
 * @param[in] _argc  the argument count.
 * @param[in] _argv  the arguments; they must outlive the run, as main's do.
 */
void
d_test_child_args(
    int    _argc,
    char** _argv
);

/**
 * @brief The test a runner's own walk keeps to alone, in the program run
 *        again: the path it was run for.
 *
 * @return the path, module/block/name; `NULL` outside such a child, and
 *         inside a test, whose own runs select as ever.
 */
const char*
d_test_child_target(void);

// 2.4    A runner's isolated tests
//------------------------------------------------------------------------------
// A runner of another's, as the C++ face is, takes an isolated test's turn
// as the C face does: a fork, the program run again, its own in the program
// run again for it, one passed by as the parent had it, or here; and notes
// each result for the children after it. Built with isolation
// (D_TEST_SUITE_HAS_ISOLATE).

// D_TEST_CHILD_TURN_FORK
// D_TEST_CHILD_TURN_EXEC
// D_TEST_CHILD_TURN_MINE
// D_TEST_CHILD_TURN_SKIP
// D_TEST_CHILD_TURN_HERE
//   constants: an isolated test's turn: forked; the program run again for
// it; this process is the program run again for it, which runs it, sends its
// message on d_test_child_tell's pipe, and ends; passed by, in the program
// run again for a later event, as the parent had it
// (d_test_child_isolate_given); or here, where no child can be had.
#define D_TEST_CHILD_TURN_FORK 0
#define D_TEST_CHILD_TURN_EXEC 1
#define D_TEST_CHILD_TURN_MINE 2
#define D_TEST_CHILD_TURN_SKIP 3
#define D_TEST_CHILD_TURN_HERE 4

/**
 * @brief An isolated test's turn under the run's own test, counted as the
 *        program run again counts it.
 *
 * @return D_TEST_CHILD_TURN_FORK, _EXEC, _MINE, _SKIP or _HERE.
 */
int
d_test_child_isolate_turn(void);

/**
 * @brief What the parent noted for the isolated test this process passes
 *        by (D_TEST_CHILD_TURN_SKIP): run here, its failure, or its child's
 *        message; past the parent's record, here.
 *
 * @param[out] _here      `true` when it ran here: run it here again.
 * @param[out] _returned  what it returned.
 * @param[out] _failure   the failure its parent counted, or `NULL`.
 * @param[out] _message   its child's message, or `NULL`.
 * @param[out] _length    the message's length.
 * @return `false` past the record.
 */
bool
d_test_child_isolate_given(
    bool*        _here,
    bool*        _returned,
    const char** _failure,
    const void** _message,
    size_t*      _length
);

/**
 * @brief Notes an isolated test's result, for a child run again for an
 *        event after it: here (before it runs, so a child run again from
 *        inside it runs it here too), its failure, or its child's message.
 *
 * @param[in] _here      it runs in this process.
 * @param[in] _returned  what it returned.
 * @param[in] _failure   the failure counted, or `NULL`.
 * @param[in] _message   the message applied, or `NULL`.
 * @param[in] _length    its length.
 */
void
d_test_child_isolate_note(
    bool        _here,
    bool        _returned,
    const char* _failure,
    const void* _message,
    size_t      _length
);

/**
 * @brief Starts the program run again for an isolated test
 *        (D_TEST_CHILD_TURN_EXEC): its input the null device, its output the
 *        run's.
 *
 * @param[out] _process  receives the child: a pid, or a HANDLE.
 * @param[out] _job      receives its job (Windows), or -1.
 * @param[out] _said     receives the pipe's reading end its message comes
 *                       on: a descriptor, or a HANDLE.
 * @return `true` when it started.
 */
bool
d_test_child_isolate_start(
    intptr_t* _process,
    intptr_t* _job,
    intptr_t* _said
);

/**
 * @brief The program run again for an isolated test begins it
 *        (D_TEST_CHILD_TURN_MINE): noted as run here, for a child it starts
 *        in turn; on Windows an abort is told on its pipe
 *        (D_INTERNAL_TEST_CHILD_ABORTED).
 */
void
d_test_child_isolate_mine(void);

/**
 * @brief The pipe the program run again for an isolated test sends its
 *        message on (D_TEST_CHILD_TURN_MINE).
 *
 * @return a descriptor, or a HANDLE on Windows; -1 elsewhere.
 */
intptr_t
d_test_child_tell(void);

/**
 * @brief Sends bytes on a child's pipe, every one or none: through signals
 *        on POSIX, in pieces on Windows.
 *
 * @param[in] _tell    the pipe.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return `true` when all were sent.
 */
bool
d_test_child_send(
    intptr_t    _tell,
    const void* _bytes,
    size_t      _length
);

#if defined(_WIN32)
/**
 * @brief Reads a child's message on Windows until it closes its end or its
 *        limit passes.
 *
 * @param[in]  _said     the pipe's reading end.
 * @param[in]  _limit    the limit in milliseconds; 0 for none.
 * @param[in]  _started  when the test started (d_test_clock_real_ns).
 * @param[out] _bytes    receives the message, the caller's to free.
 * @param[out] _length   receives its length.
 * @return `true` when the limit passed first. The pipe is closed.
 */
bool
d_test_child_collect(
    intptr_t      _said,
    unsigned long _limit,
    uint64_t      _started,
    char**        _bytes,
    size_t*       _length
);

/**
 * @brief Ends a child on Windows, and its own children with its job.
 *
 * @param[in] _process  the child.
 * @param[in] _job      its job, or -1.
 */
void
d_test_child_kill(
    intptr_t _process,
    intptr_t _job
);

/**
 * @brief Waits for a child on Windows to end, and closes it and its job.
 *
 * @param[in] _process  the child.
 * @param[in] _job      its job, or -1.
 * @return its exit code: a structured exception's code where it crashed
 *         (d_test_exception_name).
 */
unsigned long
d_test_child_wait(
    intptr_t _process,
    intptr_t _job
);
#endif  // _WIN32

// 2.5    A runner's workers
//------------------------------------------------------------------------------
// A jobs run's worker process (test_jobs.h) is a fork, or the program run
// again as a worker for the run (--child=exec, and always on Windows): the
// same program with the same arguments, which plans nothing of its own and
// runs the tests its parent hands it by their places in the run's modules.
// Only the program's own runs take such workers: a run inside a test forks
// them, and on Windows takes one job.
// A runner of another's, as the C++ face is, counts its runs and starts and
// ends its workers through these.

/**
 * @brief A runner's run begins: outside every test, the next ordinal, which
 *        names the run to a worker run again for it; inside one, the run
 *        it is in.
 *
 * @return the run's ordinal, from 1.
 */
unsigned
d_test_child_run_begins(void);

/**
 * @brief Starts the program again as a worker for the run under way (its
 *        ordinal, d_test_child_run_begins): its input the null device, its
 *        output the run's, two pipes between it and its parent. Refused for
 *        a run inside a test, which the program run again would not find.
 *
 * @param[in]  _part     the part of the run it works on: the C++ face's
 *                       module's place; 0 for the C face's.
 * @param[out] _process  receives the worker: a pid, or a HANDLE.
 * @param[out] _job      receives its job (Windows), or -1.
 * @param[out] _pid      receives its process's id, which names its
 *                       directory in the run's (test_scope.h).
 * @param[out] _to       receives the tasks' pipe's writing end, a
 *                       descriptor.
 * @param[out] _from     receives the results' pipe's reading end, a
 *                       descriptor.
 * @return `true` when it started.
 */
bool
d_test_child_worker_start(
    unsigned  _part,
    intptr_t* _process,
    intptr_t* _job,
    long*     _pid,
    int*      _to,
    int*      _from
);

/**
 * @brief Whether this process is the program run again as a jobs run's
 *        worker, and for which run and part, asked at a run outside its
 *        tests, before it works; it takes nothing.
 *
 * @param[out] _run   receives the run's ordinal.
 * @param[out] _part  receives the part.
 * @return `true` in such a worker, there.
 */
bool
d_test_child_worker_for(
    unsigned* _run,
    unsigned* _part
);

/**
 * @brief In the program run again as a worker, the first call: the run it
 *        works for, the part it works on and its lines to the parent; its
 *        own directory in the run's is begun (test_scope.h).
 *
 * @param[out] _run   receives the run's ordinal.
 * @param[out] _part  receives the part.
 * @param[out] _in    receives the tasks' pipe's reading end, a descriptor.
 * @param[out] _out   receives the results' pipe's writing end, a
 *                    descriptor.
 * @return `true` in such a worker; `false` elsewhere, and at a second call.
 */
bool
d_test_child_worker(
    unsigned* _run,
    unsigned* _part,
    int*      _in,
    int*      _out
);

/**
 * @brief Ends a worker process, a fork or the program run again: killed
 *        first where asked, waited for, and freed. Its pipes are the
 *        caller's to close.
 *
 * @param[in] _process  the worker: a pid, or a HANDLE.
 * @param[in] _job      its job, or -1.
 * @param[in] _kill     whether it is killed first.
 * @return how it ended: a status as waitpid gives it, or on Windows its
 *         exit code.
 */
int
d_test_child_worker_end(
    intptr_t _process,
    intptr_t _job,
    bool     _kill
);

/**
 * @brief How a worker process that ended without its test's result ended,
 *        in the words a lost test's failure says.
 *
 * @param[in]  _status  as d_test_child_worker_end gave it.
 * @param[out] _how     receives the words.
 * @param[in]  _size    their room.
 */
void
d_test_child_worker_ended(
    int    _status,
    char*  _how,
    size_t _size
);

#if defined(_WIN32)
/**
 * @brief The bytes a worker's pipe holds now, without waiting: Windows waits
 *        on no anonymous pipe, so its parent looks every few milliseconds.
 *
 * @param[in] _fd  the pipe's reading end, a descriptor.
 * @return how many; -1 when the pipe is broken, its worker gone.
 */
long
d_test_child_held(
    int _fd
);

/**
 * @brief Waits the few milliseconds between looks at the workers' pipes,
 *        past any test's clock.
 */
void
d_test_child_nap(void);
#endif  // _WIN32

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================
// Each runs its expression once, in a child process, and judges the
// structured exception the child ended with, as D_TEST_EXPECT_SIGNAL judges a
// signal (test_suite.h, 4.4). Off Windows no child ends so, and the check
// fails, saying so. The code comes first and the expression last.

#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN

    // 3.1
    // D_TEST_EXPECT_EXCEPTION_CODE
    //   macro: checks that the expression ends the process by the structured
    // exception `_code`, or D_TEST_ENDS_ANY for any; gives the check's result.
    #define D_TEST_EXPECT_EXCEPTION_CODE(_code, ...)                          \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_EXCEPTION,                    \
                                    (int)(unsigned int)(_code),               \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    // 3.2
    // D_TEST_REQUIRE_EXCEPTION_CODE
    //   macro: D_TEST_EXPECT_EXCEPTION_CODE, returning false from the test
    // when it fails.
    #define D_TEST_REQUIRE_EXCEPTION_CODE(_code, ...)                         \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_EXCEPTION_CODE(_code,                          \
                                              __VA_ARGS__))                   \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

    // 3.3
    // D_TEST_CHECK_EXCEPTION_CODE
    //   macro: D_TEST_EXPECT_EXCEPTION_CODE, recorded in the suite given.
    #define D_TEST_CHECK_EXCEPTION_CODE(_suite, _code, ...)                   \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_EXCEPTION,                    \
                                    (int)(unsigned int)(_code),               \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    D_ENV_PP_VARIADIC_QUIET_END
#else
    // the same three, each expression one argument: the preprocessor has no
    // variadic macros

    // D_TEST_EXPECT_EXCEPTION_CODE
    //   macro: as above.
    #define D_TEST_EXPECT_EXCEPTION_CODE(_code, _expr)                        \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_EXCEPTION,                    \
                                    (int)(unsigned int)(_code),               \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )

    // D_TEST_REQUIRE_EXCEPTION_CODE
    //   macro: as above.
    #define D_TEST_REQUIRE_EXCEPTION_CODE(_code, _expr)                       \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_EXCEPTION_CODE(_code,                          \
                                              _expr))                         \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

    // D_TEST_CHECK_EXCEPTION_CODE
    //   macro: as above.
    #define D_TEST_CHECK_EXCEPTION_CODE(_suite, _code, _expr)                 \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_EXCEPTION,                    \
                                    (int)(unsigned int)(_code),               \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


#endif  // DJINTERP_C_TEST_CHILD_H
