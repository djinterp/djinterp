/*******************************************************************************
* djinterp [test]                                                   test_child.h
*
* A test's child process: how DTest starts one, and how a child that crashed
* reads. An ending check (D_TEST_EXPECT_EXIT and its kin) runs its
* expression in a child, so that a crash or an exit ends the child, not the
* run.
*   A child is a fork of the run (D_TEST_CHILD_FORK) where the system has
* fork, or the program run again for its one test (D_TEST_CHILD_EXEC): the
* same program with the same arguments, which runs that test alone, as far
* as its ending check, and tells the parent how its expression went on a
* pipe. Windows has no fork, so a child there is always the program run
* again (CreateProcessW, in a job object, so that the test's own children
* end with it); elsewhere fork is the default and exec an option
* (--child=exec), which gives the child none of the run's threads or state.
* A test isolated by --timeout-mode=isolate runs in a fork, where the system
* has one.
*   The program run again finds its test by the path of the test the run
* began with, a spec test's (D_TEST, D_TEST_CASE and their kin), and counts
* the ending checks under it until it reaches the one it was started for: a
* check in an inner suite, or deep in a test, is reached so. The checks
* before it give the verdicts and outputs they gave in the parent, so the
* test goes on there as it did. The program must take the same way: a test
* whose way depends on time or chance may not reach its ending check in the
* child, which fails the check and says so. An imperative suite's tests
* cannot be found by path: their ending checks are noted as not checked.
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
*                                                            revised: 2026.12.27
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
3.  MACROS
    ------
    1.  D_TEST_EXPECT_EXCEPTION_CODE
    2.  D_TEST_REQUIRE_EXCEPTION_CODE
    3.  D_TEST_CHECK_EXCEPTION_CODE
*/

#ifndef DJINTERP_C_TEST_CHILD_H
#define DJINTERP_C_TEST_CHILD_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "../../../env/env.h"     // D_ENV_PP_HAS_VARIADIC_MACROS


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
 * @brief Whether a run isolates its tests here, as its options ask: not in
 *        the program run again for an ending check, which runs the check's
 *        test in place, so that the check is its own.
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
 *        under it from here.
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

    #define D_TEST_REQUIRE_EXCEPTION_CODE(_code, _expr)                       \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_EXCEPTION_CODE(_code,                          \
                                              _expr))                         \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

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
