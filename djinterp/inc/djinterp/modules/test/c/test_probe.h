/*******************************************************************************
* djinterp [test]                                                   test_probe.h
*
* Capability probes: named questions a run answers once, such as whether the
* host has an IPv6 loopback, which tests ask before they run.
*   A probe has a name, a function that says whether its capability is here
* and why, a context for it, and a line that says what it tells. DTest has
* its own, for what a build and its host can tell portably: threads, fork,
* the isolate mode, IPv4 and IPv6 loopback, symbolic links, a file system
* that tells names apart by case, a temporary directory to write in, root or
* an administrator, a terminal, a debugger, and the platform, compiler and
* processor (section 1.4 names them). D_TEST_PROBE(name, fn, context, brief)
* defines another at file scope, entered as the program starts (or by
* d_test_probe_add, where the toolchain has no constructor form, or for one
* made at run time).
*   A test asks for one in its body, D_TEST_REQUIRES_PROBE(ipv6), or by a
* tag on it, its block or its module: requires:ipv6, or requires:!windows
* for one that must not hold. Where it does not hold the test is unsupported
* (test_marks.h): skipped, before its hooks run when a tag asks, its reason
* the probe's, "unsupported: requires ipv6: no IPv6 loopback: ...". Each
* probe runs once in a run, at its first ask.
*   A run can force answers before any is asked: --assume=LIST holds the
* probes it names to hold and --deny=LIST not to, a name no probe has among
* them, so a CI job can say what it knows (--deny wins where both name one).
* A name no probe has, and neither list names, does not hold; with
* --unknown-probe=fail the test that asks for it fails instead, so a typed
* name is caught. --list-probes prints each probe's answer and why, and runs
* no test. Not thread-safe: a test's threads leave the asking to it.
*
* HOW TO USE
* ----------
*     static bool
*     probe_gpu(void* _context, char* _why, size_t _size)
*     {
*         (void)_context;
*
*         return gpu_open_any(_why, _size);
*     }
*
*     D_TEST_PROBE(gpu, probe_gpu, NULL, "a GPU this process can open")
*
*     static bool
*     tests_render_frame(void)
*     {
*         D_TEST_REQUIRES_PROBE(gpu);
*         D_TEST_REQUIRE(render_frame() == 0);
*
*         return true;
*     }
*
*     static const struct dj_test_case_spec rows[] =
*     {
*         D_TEST_CASE_TAGS(tests_dual_stack, "both families", "requires:ipv6")
*     };
*
* OPTIONS
* -------
*   dj_test_suite_options' assume (--assume=LIST) and deny (--deny=LIST):
* the probes held to hold, and not to. unknown_probe_fails
* (--unknown-probe=fail|unsupported): whether a test that asks for a name no
* probe has fails. list_probes (--list-probes): print every answer, run no
* test.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_ASSUME, D_CFG_TEST_DENY and D_CFG_TEST_UNKNOWN_PROBE_FAILS, in
* modules/test/config/c/cfg_test_suite.h: the options' defaults: the empty
* string, the empty string, and 0.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_probe.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  The answers
    2.  Where an answer came from
    3.  D_TEST_PROBE_WHY_SIZE
    4.  The built-in probes
2.  TYPES
    -----
    1.  fn_test_probe
    2.  dj_test_probe
3.  FUNCTIONS
    ---------
    1.  Probes
    2.  For a runner
4.  MACROS
    ------
    1.  D_TEST_PROBE
    2.  D_TEST_REQUIRES_PROBE
*/

#ifndef DJINTERP_C_TEST_PROBE_H
#define DJINTERP_C_TEST_PROBE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./test_register.h"      // D_INTERNAL_TEST_KEEP


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    The answers
//------------------------------------------------------------------------------
// D_TEST_PROBE_UNASKED
//   constant: a probe's answer before its first ask in the run.
#define D_TEST_PROBE_UNASKED  0

// D_TEST_PROBE_NO
//   constant: a probe's answer: its capability is not here.
#define D_TEST_PROBE_NO       1

// D_TEST_PROBE_YES
//   constant: a probe's answer: its capability is here.
#define D_TEST_PROBE_YES      2

// 1.2    Where an answer came from
//------------------------------------------------------------------------------
// D_TEST_PROBE_ASKED
//   constant: where an answer came from: the probe's own function.
#define D_TEST_PROBE_ASKED    0

// D_TEST_PROBE_ASSUMED
//   constant: where an answer came from: the run's assume list.
#define D_TEST_PROBE_ASSUMED  1

// D_TEST_PROBE_DENIED
//   constant: where an answer came from: the run's deny list.
#define D_TEST_PROBE_DENIED   2

// 1.3    D_TEST_PROBE_WHY_SIZE
//------------------------------------------------------------------------------
// D_TEST_PROBE_WHY_SIZE
//   constant: the room for a probe's reason, its terminator with it.
#define D_TEST_PROBE_WHY_SIZE  160

// 1.4    The built-in probes
//------------------------------------------------------------------------------
// The names DTest's own probes answer to, each with what it tells:
//   threads            a thread can be started (with the watchdog built, one
//                      is; else what the platform says)
//   fork               a process can fork
//   isolate            the isolate mode is built (--timeout-mode=isolate)
//   ipv4, ipv6         a TCP socket binds to 127.0.0.1, or to ::1
//   symlinks           a symbolic link can be made in the temporary directory
//   case_sensitive_fs  the temporary directory tells names apart by case
//   temp_dir           a file can be made in the temporary directory
//   root               the process runs as root, or as an elevated
//                      administrator
//   terminal           the standard output is a terminal
//   debugger           a debugger is attached (d_test_suite_debugger_attached)
//   windows, posix, linux, macos, bsd
//                      what the build is for
//   gcc, clang, msvc   what compiled it
//   x86, x86_64, arm, arm64, 32bit, 64bit, little_endian, big_endian
//                      the processor


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    fn_test_probe
//------------------------------------------------------------------------------
// fn_test_probe
//   function pointer: a probe's question: whether its capability is here,
// given its context; it may say why, either way, into _why, which holds
// _size bytes, its terminator with them.
typedef bool (*fn_test_probe)(void* _context, char* _why, size_t _size);

// 2.2    dj_test_probe
//------------------------------------------------------------------------------
// dj_test_probe
//   struct: a named probe: its name, what it tells, its question and its
// context, written by its maker; and its answer, the run's, which starts
// zeroed.
struct dj_test_probe
{
    const char*           name;      // the name a test asks by
    const char*           brief;     // what it tells; may be NULL
    fn_test_probe         probe;     // its question; NULL never holds
    void*                 context;   // given to it; may be NULL
    struct dj_test_probe* next;      // the next probe the run holds
    int                   answer;    // D_TEST_PROBE_UNASKED, _NO or _YES
    int                   source;    // D_TEST_PROBE_ASKED, _ASSUMED, _DENIED
    char                  why[D_TEST_PROBE_WHY_SIZE];  // its reason
    bool                  entered;   // whether the run holds it
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Probes
//------------------------------------------------------------------------------
/**
 * @brief Enters a probe in the run, once: what D_TEST_PROBE's constructor
 *        calls, and a maker of one at run time.
 *
 * @param[in,out] _probe  the probe, which outlives the run.
 * @return `true` when the run holds it; `false` for `NULL`, a name that is
 *         not one (letters, digits, '_', '-' and '.', 1 to 63 of them), or a
 *         name another probe has, DTest's own among them.
 */
bool
d_test_probe_add(
    struct dj_test_probe* _probe
);

/**
 * @brief Finds a probe, DTest's own or one the run holds, by name.
 *
 * @param[in] _name  the name.
 * @return the probe, or `NULL` for none.
 */
struct dj_test_probe*
d_test_probe_find(
    const char* _name
);

/**
 * @brief The probes, DTest's own first, then those the run holds, in the
 *        order they were entered.
 *
 * @param[in] _after  the probe before; `NULL` for the first.
 * @return the next probe, or `NULL` after the last.
 */
struct dj_test_probe*
d_test_probe_next(
    const struct dj_test_probe* _after
);

/**
 * @brief A probe's answer: asked at its first call in the run, unless the
 *        run's lists name it, and kept.
 *
 * @param[in]  _name  the name.
 * @param[out] _why   receives the answer's reason, which lives until the
 *                    run forgets its answers, or, for a name no probe
 *                    has, until the next ask of one; may be `NULL`.
 * @return D_TEST_PROBE_YES or D_TEST_PROBE_NO; a name no probe has is
 *         D_TEST_PROBE_NO, unless the run's assume list names it.
 */
int
d_test_probe_answer(
    const char*  _name,
    const char** _why
);

/**
 * @brief Whether a probe holds, as d_test_probe_answer says.
 *
 * @param[in] _name  the name; "!name" for whether it does not.
 * @return `true` when it holds.
 */
bool
d_test_probe_holds(
    const char* _name
);

/**
 * @brief Asks a probe for the test being run: when it does not hold, marks
 *        the test unsupported (d_test_suite_unsupported), its reason the
 *        probe's, or fails it, for a name no probe has where the run says
 *        so.
 *
 * @param[in] _name  the name; "!name" for a probe that must not hold.
 * @return `true` when the test may go on.
 */
bool
d_test_probe_require(
    const char* _name
);

// 3.2    For a runner
//------------------------------------------------------------------------------
/**
 * @brief Forgets every probe's answer, so each is asked again at its next
 *        ask.
 */
void
d_test_probes_forget(void);

/**
 * @brief Sets the run's forced answers, and forgets every answer, so each
 *        probe is asked again at its next ask.
 *
 * @param[in] _assumed        names, separated by spaces or commas, held to
 *                            hold; copied; may be `NULL`.
 * @param[in] _deny           names held not to; copied; may be `NULL`.
 * @param[in] _unknown_fails  whether a test that asks for a name no probe
 *                            has, and neither list names, fails.
 * @return `false` when there was no memory for the lists; the run then
 *         forces none.
 */
bool
d_test_probes_configure(
    const char* _assumed,
    const char* _deny,
    bool        _unknown_fails
);

/**
 * @brief Whether a test's tags ask only for probes that hold: each
 *        `requires:NAME` holds, and each `requires:!NAME` does not.
 *
 * @param[in]  _tags   the test's tags, its block's and module's with them;
 *                     may be `NULL`.
 * @param[out] _why    receives, when one does not, its reason,
 *                     "requires NAME: " and the probe's; may be `NULL`.
 * @param[in]  _size   the room at `_why`.
 * @param[out] _fails  receives whether the test is to fail rather than be
 *                     unsupported: a name no probe has, where the run says;
 *                     may be `NULL`.
 * @return `true` when every one holds, or the tags ask for none.
 */
bool
d_test_probes_met(
    const char* _tags,
    char*       _why,
    size_t      _size,
    bool*       _fails
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// D_INTERNAL_TEST_PROBE_ENTER
//   macro: what enters a probe in the run as the program starts, as a
// fixture's entry does (test_fixture.h); with no constructor form, nothing,
// and the maker calls d_test_probe_add.
#if defined(__cplusplus)
    // dj_internal_test_probe_registrar
    //   class: a static object whose constructor enters a probe.
    struct dj_internal_test_probe_registrar
    {
        explicit dj_internal_test_probe_registrar(
            struct dj_test_probe* _probe
        )
        {
            (void)d_test_probe_add(_probe);
        }
    };

    #define D_INTERNAL_TEST_PROBE_ENTER(_name)                                 \
        static const dj_internal_test_probe_registrar                          \
            _name##_probe_registrar(&_name##_probe);
#elif defined(__GNUC__)
    #define D_INTERNAL_TEST_PROBE_ENTER(_name)                                 \
        __attribute__((constructor))                                           \
        static void _name##_probe_enter(void)                                  \
        {                                                                      \
            (void)d_test_probe_add(&_name##_probe);                            \
        }
#elif ( defined(_MSC_VER) &&                                                   \
        (defined(_WIN32) || defined(_WIN64)) )
    #pragma section(".CRT$XCU", read)
    #define D_INTERNAL_TEST_PROBE_ENTER(_name)                                 \
        static void _name##_probe_enter(void)                                  \
        {                                                                      \
            (void)d_test_probe_add(&_name##_probe);                            \
        }                                                                      \
        extern void (*const _name##_probe_entered)(void);                      \
        __declspec(allocate(".CRT$XCU"))                                       \
        void (*const _name##_probe_entered)(void) = _name##_probe_enter;       \
        D_INTERNAL_TEST_KEEP(_name##_probe_entered)
#else
    #define D_INTERNAL_TEST_PROBE_ENTER(_name)
#endif  // D_INTERNAL_TEST_PROBE_ENTER

// 4.1    D_TEST_PROBE
//------------------------------------------------------------------------------
// D_TEST_PROBE
//   macro: defines a probe at file scope, name_probe, and enters it as the
// program starts: its name, its question (fn_test_probe), its context, and
// what it tells.
#define D_TEST_PROBE(_name, _fn, _context, _brief)                             \
    struct dj_test_probe _name##_probe =                                       \
    {                                                                          \
        #_name,                                                                \
        (_brief),                                                              \
        (_fn),                                                                 \
        (_context),                                                            \
        NULL,                                                                  \
        D_TEST_PROBE_UNASKED,                                                  \
        D_TEST_PROBE_ASKED,                                                    \
        { 0 },                                                                 \
        false                                                                  \
    };                                                                         \
    D_INTERNAL_TEST_PROBE_ENTER(_name)

// 4.2    D_TEST_REQUIRES_PROBE
//------------------------------------------------------------------------------
// D_TEST_REQUIRES_PROBE
//   macro: inside a test, asks the probe of that name; where it does not
// hold, ends the test, unsupported, returning true as D_TEST_REQUIRES does
// (or failed, for a name no probe has, where the run says so).
#define D_TEST_REQUIRES_PROBE(_name)                                           \
    do                                                                         \
    {                                                                          \
        if (!d_test_probe_require(#_name))                                     \
        {                                                                      \
            return true;                                                       \
        }                                                                      \
    } while (0)


#endif  // DJINTERP_C_TEST_PROBE_H
