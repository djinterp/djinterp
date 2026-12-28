/*******************************************************************************
* djinterp [test]                                                   test_suite.c
*
* DTest's C face: the suite, its builders, the spec runner and the report.
*   A suite keeps its nodes (modules, blocks and tests) in one array, in the
* order they were opened, and the checks worth reporting in a second, in the
* order they were made. Every check goes to the test opened last, and opening a
* module or a block closes the open test, so the checks of any one test sit
* together, after its node and before the next test's: the report walks both
* arrays in step and needs no index.
*
*   Only failing checks are kept, unless the options ask for every check: a
* kit such as dckdint's makes six hundred thousand checks a configuration, and
* keeping each would cost tens of megabytes for lines nobody asked to see.
*
*   Notes go in the second array too, each against the node opened last,
* which is the open test when one is open; so the array stays in node order,
* a heading's notes sit after its node and before the next node's records, and
* the report's walk takes them in the same step. Every note is kept: whether
* it is printed depends on a verdict not known until the run ends.
*
*   A text check compares two texts a line at a time, in place: a line ends at
* an LF, less a CR just before it, so neither side is copied to drop its CRs.
* A file is read whole first. The check's note is written only when it fails.
*
*   A check sink takes the place of every suite while it is installed: the
* spec macros, and a check made with no suite, hand it what they would have
* counted or kept. A spec test this file runs hides it, and gives it back.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_suite.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // corresponding header
// std
#include <errno.h>   // errno
#include <signal.h>  // raise, SIGTRAP
#include <stdarg.h>  // va_list, va_start, va_end
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // FILE, fopen, fputs, fprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memchr, memcpy, strchr, strerror(_s), strlen, strncmp,
                     // strstr
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul, d_ckd_add
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy, d_setenv
#include "../../../../../inc/djinterp/c/dtime.h"  // d_sleep_ms
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // is a terminal, d_file_dup_fd
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_create, d_dir_remove_all
#include "../../../../../inc/djinterp/c/filesys/file_link.h"  // d_file_symlink
#include "../../../../../inc/djinterp/c/filesys/file_ops.h"  // d_file_rename, d_file_remove
#include "../../../../../inc/djinterp/c/filesys/file_path.h"  // d_path_is_absolute
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_dir_exists
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_dir_temp
#include "../../../../../inc/djinterp/c/text/ostream_format.h"  // d_ostream_vprintf
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns
#include "../../../../../inc/djinterp/env/c/env_vendor_attributes.h"  // D_FORMAT_PRINTF
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_OS_*,
                                                  // D_ENV_COMPILER_*
#include "../../../../../inc/djinterp/modules/test/c/test_event.h"  // D_TEST_EVENT_*
#include "../../../../../inc/djinterp/modules/test/config/c/cfg_test_event.h"  // the listener cap
#include "../../../../../inc/djinterp/modules/test/config/c/cfg_test_suite.h"  // the knobs
#include "../../../../../inc/djinterp/c/dio.h"                                 // d_vformat_length
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"                    // d_utf8_decode
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // dj_doc_format
#include "../../../../../inc/djinterp/modules/test/c/test_suite_options.h"  // dj_test_suite_options
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t
#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // djinterp
    #include "../../../../../inc/djinterp/c/option/option_common.h"  // d_option_fail
    #include "../../../../../inc/djinterp/c/option/option_env.h"  // dj_option_env
    #include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // the registry
    #include "../../../../../inc/djinterp/modules/test/c/util/counter/test_counter.h"  // the counters' rows
#endif
#if ( D_TEST_SUITE_HAS_WATCHDOG || D_TEST_SUITE_HAS_JOB_THREADS )
    // std
    #include <time.h>  // struct timespec
    // djinterp
    #include "../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#endif
// the debugger: how a process asks whether one is attached. The BSDs' process
// records need the system's full level; at a strict POSIX one they are hidden,
// and the process cannot ask.
#if defined(__APPLE__)
    // posix
    #include <sys/types.h>  // pid_t, and sys/cdefs.h's __DARWIN_C_LEVEL
    #include <unistd.h>     // getpid
    #if ( defined(__DARWIN_C_LEVEL)  &&                                        \
          defined(__DARWIN_C_FULL)   &&                                        \
          (__DARWIN_C_LEVEL >= __DARWIN_C_FULL) )
        #include <sys/sysctl.h>  // sysctl, struct kinfo_proc, P_TRACED
        #define D_INTERNAL_TEST_SUITE_ASKS_TRACER 1
    #endif  // the full Darwin level
#elif defined(__FreeBSD__)
    // posix
    #include <sys/types.h>  // pid_t, and sys/cdefs.h's __BSD_VISIBLE
    #include <unistd.h>     // getpid
    #if ( defined(__BSD_VISIBLE) &&                                            \
          __BSD_VISIBLE )
        #include <sys/proc.h>    // P_TRACED
        #include <sys/sysctl.h>  // sysctl, KERN_PROC_PID
        #include <sys/user.h>    // struct kinfo_proc
        #define D_INTERNAL_TEST_SUITE_ASKS_TRACER 1
    #endif  // the BSD level
#elif defined(_WIN32)
    // WIN32_LEAN_AND_MEAN
    //   macro: keeps <windows.h> to its core, unless the user chose first.
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN

    // windows
    #include <windows.h>  // IsDebuggerPresent, GetSystemInfo
#endif

// D_INTERNAL_TEST_SUITE_ASKS_TRACER
//   constant: 1 when a BSD process can ask its own record whether it is
// traced; 0 elsewhere, and at a strict POSIX level there.
#ifndef D_INTERNAL_TEST_SUITE_ASKS_TRACER
    #define D_INTERNAL_TEST_SUITE_ASKS_TRACER 0
#endif
// the probes (section 24): POSIX's sockets and the process's identity; or
// Winsock's types, whose calls, with advapi32's, are loaded as a probe asks,
// so no program links them
#if ( ( defined(__unix__) || defined(__APPLE__) ) &&                          \
      !defined(__wasi__) )
    // posix
    #include <netinet/in.h>  // struct sockaddr_in, struct sockaddr_in6
    #include <sys/socket.h>  // socket, bind, AF_INET, AF_INET6, SOCK_STREAM
    #include <unistd.h>      // geteuid, _POSIX_THREADS
    #define D_INTERNAL_TEST_PROBE_POSIX 1
#elif defined(_WIN32)
    // windows
    #include <winsock2.h>  // SOCKET, WSADATA, AF_INET, AF_INET6, SOCK_STREAM
    #include <ws2tcpip.h>  // struct sockaddr_in6
    #define D_INTERNAL_TEST_PROBE_WIN32 1
#endif

// D_INTERNAL_TEST_PROBE_POSIX, D_INTERNAL_TEST_PROBE_WIN32
//   constants: 1 for the probes' platform, POSIX's or Windows's.
#ifndef D_INTERNAL_TEST_PROBE_POSIX
    #define D_INTERNAL_TEST_PROBE_POSIX 0
#endif
#ifndef D_INTERNAL_TEST_PROBE_WIN32
    #define D_INTERNAL_TEST_PROBE_WIN32 0
#endif

// D_INTERNAL_TEST_PROBE_THREADS
//   constant: 1 where the platform has threads: what the threads probe says
// where the build has no thread of its own to start.
#if D_INTERNAL_TEST_PROBE_WIN32
    #define D_INTERNAL_TEST_PROBE_THREADS 1
#elif ( D_INTERNAL_TEST_PROBE_POSIX &&                                        \
        defined(_POSIX_THREADS) )
    #if (_POSIX_THREADS > 0)
        #define D_INTERNAL_TEST_PROBE_THREADS 1
    #endif
#endif
#ifndef D_INTERNAL_TEST_PROBE_THREADS
    #define D_INTERNAL_TEST_PROBE_THREADS 0
#endif

// D_INTERNAL_TEST_PROBE_FORK
//   constant: 1 where a process can fork.
#if ( D_INTERNAL_TEST_PROBE_POSIX &&                                          \
      !defined(__EMSCRIPTEN__) )
    #define D_INTERNAL_TEST_PROBE_FORK 1
#else
    #define D_INTERNAL_TEST_PROBE_FORK 0
#endif

// D_INTERNAL_TEST_PROBE_IS_*
//   constants: 1 for what the build is for, and what compiled it.
#if defined(_WIN32)
    #define D_INTERNAL_TEST_PROBE_IS_WINDOWS 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_WINDOWS 0
#endif
#if defined(__linux__)
    #define D_INTERNAL_TEST_PROBE_IS_LINUX 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_LINUX 0
#endif
#if ( defined(__APPLE__) &&                                                   \
      defined(__MACH__) )
    #define D_INTERNAL_TEST_PROBE_IS_MACOS 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_MACOS 0
#endif
#if ( defined(__FreeBSD__)  ||                                                \
      defined(__NetBSD__)   ||                                                \
      defined(__OpenBSD__)  ||                                                \
      defined(__DragonFly__) )
    #define D_INTERNAL_TEST_PROBE_IS_BSD 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_BSD 0
#endif
#if defined(__clang__)
    #define D_INTERNAL_TEST_PROBE_IS_CLANG 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_CLANG 0
#endif
#if ( defined(__GNUC__) &&                                                    \
      !defined(__clang__) )
    #define D_INTERNAL_TEST_PROBE_IS_GCC 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_GCC 0
#endif
#if ( defined(_MSC_VER) &&                                                    \
      !defined(__clang__) )
    #define D_INTERNAL_TEST_PROBE_IS_MSVC 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_MSVC 0
#endif
#if ( defined(__x86_64__) ||                                                  \
      defined(_M_X64) )
    #define D_INTERNAL_TEST_PROBE_IS_X86_64 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_X86_64 0
#endif
#if ( defined(__i386__) ||                                                    \
      defined(_M_IX86) )
    #define D_INTERNAL_TEST_PROBE_IS_X86 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_X86 0
#endif
#if ( defined(__aarch64__) ||                                                 \
      defined(_M_ARM64) )
    #define D_INTERNAL_TEST_PROBE_IS_ARM64 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_ARM64 0
#endif
#if ( defined(__arm__) ||                                                     \
      defined(_M_ARM) )
    #define D_INTERNAL_TEST_PROBE_IS_ARM 1
#else
    #define D_INTERNAL_TEST_PROBE_IS_ARM 0
#endif
// the leak checkers: valgrind's client requests, where the build had them
// at hand, and LeakSanitizer's own check, where it is linked
#if defined(__has_include)
    #if __has_include(<valgrind/memcheck.h>)
        // valgrind
        #include <valgrind/memcheck.h>  // VALGRIND_COUNT_LEAKS, RUNNING_ON_VALGRIND
        #define D_INTERNAL_TEST_SUITE_HAS_MEMCHECK 1
    #endif  // <valgrind/memcheck.h>
#endif  // __has_include

// D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
//   constant: 1 when valgrind's client requests were compiled in.
#ifndef D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
    #define D_INTERNAL_TEST_SUITE_HAS_MEMCHECK 0
#endif

// D_INTERNAL_TEST_SUITE_HAS_LSAN
//   constant: 2 when LeakSanitizer's check is declared as the sanitizer
// built in (macOS, whose linker refuses an undefined weak name), 1 when it
// is declared weak, to be found at run time (ELF), 0 when it is not asked.
#if ( defined(__APPLE__) &&                                                    \
      defined(__has_feature) )
    #if __has_feature(address_sanitizer)
        #define D_INTERNAL_TEST_SUITE_HAS_LSAN 2
    #endif  // address_sanitizer
#elif ( !defined(_WIN32)   &&                                                  \
        ( defined(__GNUC__)  ||                                                \
          defined(__clang__) ) )
    #define D_INTERNAL_TEST_SUITE_HAS_LSAN 1
#endif  // the platform
#ifndef D_INTERNAL_TEST_SUITE_HAS_LSAN
    #define D_INTERNAL_TEST_SUITE_HAS_LSAN 0
#endif

#if (D_INTERNAL_TEST_SUITE_HAS_LSAN == 1)
    int __lsan_do_recoverable_leak_check(void) __attribute__((weak));
#elif (D_INTERNAL_TEST_SUITE_HAS_LSAN == 2)
    int __lsan_do_recoverable_leak_check(void);
#endif  // D_INTERNAL_TEST_SUITE_HAS_LSAN

// an ending check's child process; a capture's descriptors are filesys's
#if !defined(_WIN32)
    // posix
    #include <sys/wait.h>  // waitpid, WIFEXITED, WIFSIGNALED
    #include <unistd.h>    // fork, pipe, read, write, close, _exit
#endif  // !_WIN32
#if ( D_TEST_SUITE_HAS_ISOLATE || D_TEST_SUITE_HAS_JOBS )
    // std
    #include <poll.h>      // poll
    #include <signal.h>    // kill, SIGKILL, sigaction, SIGPIPE
    #include <sys/wait.h>  // waitpid, WIFSIGNALED
    #include <unistd.h>    // fork, pipe, read, write, _exit, sysconf
#endif
// a watch's own file (section 26), which Apple's systems give by name
#if ( D_TEST_SUITE_HAS_WATCH &&                                               \
      defined(__APPLE__) )
    // apple
    #include <mach-o/dyld.h>  // _NSGetExecutablePath
#endif

// D_INTERNAL_TEST_SUITE_NONE
//   constant: no node of this kind is open.
#define D_INTERNAL_TEST_SUITE_NONE ((size_t)-1)

// D_INTERNAL_TEST_SUITE_GROWTH
//   constant: the capacity an empty array first grows to.
#define D_INTERNAL_TEST_SUITE_GROWTH 16

// D_INTERNAL_TEST_SUITE_KIND_MODULE
//   constant: a node that is a module.
#define D_INTERNAL_TEST_SUITE_KIND_MODULE 0

// D_INTERNAL_TEST_SUITE_KIND_BLOCK
//   constant: a node that is a block.
#define D_INTERNAL_TEST_SUITE_KIND_BLOCK  1

// D_INTERNAL_TEST_SUITE_KIND_TEST
//   constant: a node that is a test.
#define D_INTERNAL_TEST_SUITE_KIND_TEST   2

// dj_test_suite_node
//   struct: a module, block or test, with a test's tallies.
struct dj_test_suite_node
{
    int           kind;           // D_INTERNAL_TEST_SUITE_KIND_*
    char*         name;           // owned
    char*         descriptor;     // owned; may be NULL
    char*         skip_reason;    // owned; may be NULL
    bool          skipped;        // a test marked skipped
    size_t        checks;         // a test's checks
    size_t        checks_failed;  // a test's failed checks
    bool          not_run;        // a test reached after the run stopped
    bool          closed;         // a test that has ended, and been accounted
    bool          timed;          // a test the run timed
    uint64_t      started_ns;     // when a timed test started
    uint64_t      elapsed_ns;     // a timed test's time, once it has ended
    bool          clocked;        // a test whose clock runs: timed, or limited
    unsigned long limit_ms;       // a test's time limit; 0 for none
    bool          guarded;        // a test a failed hook kept from running
    bool          paused;         // a test a paused run reached
    bool          omitted;        // a paused test left out of the report
    bool          ended;          // a module or block whose end was told
    bool          scoped;         // a test whose scope is open (test_scope.h)
    size_t        scope;          // that scope's depth
    size_t        leak_mark;      // the leak checker's mark as it started
    bool          planned;        // a test that said how many checks it makes
    size_t        plan;           // how many (test_kit.h)
    bool          xfail;          // a test marked expected to fail
    char*         xfail_reason;   // why; owned; may be NULL
    bool          unsupported;    // a test marked as not applying here
    int           outcome;        // D_TEST_OUTCOME_*, once the test has ended
    char*         tags;           // its tags and those above it; owned
    size_t        snapshots;      // the snapshots it has checked
    size_t        attempts;       // the runs it took past its first
    bool          after_each_done;  // its after_each ran between attempts
    bool          unresolved;     // a fixture it asked for could not be up
    bool          unmet;          // a probe its tags ask for does not hold
};

// dj_test_suite_listener
//   struct: a bound listener; a slot whose `fn` is NULL is free.
struct dj_test_suite_listener
{
    dj_test_listener_fn fn;
    void*               context;
    int                 kind;
    bool                own;      // the suite's own, its JUnit report's: a
                                  // quiet run still tells it
};

// D_INTERNAL_TEST_SUITE_LISTENERS_MAX
//   constant: how many listeners a suite binds at most.
#define D_INTERNAL_TEST_SUITE_LISTENERS_MAX                                    \
    ((size_t)D_INTERNAL_TEST_EVENT_MAX_LISTENERS)

// dj_test_suite_record
//   struct: a check or a note kept for the report.
struct dj_test_suite_record
{
    size_t node;     // the test it was made against; a note's node, any kind
    bool   note;     // a note, whose text is all it holds
    bool   result;   // whether it held
    char*  text;     // the expression, the check's name, or the note; owned
    char*  message;  // owned; may be NULL
    char*  file;     // owned; may be NULL
    int    line;
    bool   updated;  // a failed check that rewrote its expected text
    struct dj_test_check_values* values;  // owned, one block; may be NULL
};

// dj_test_suite
//   struct: the suite, defined here so that callers depend on its functions
// only.
struct dj_test_suite
{
    struct dj_test_suite_options   options;
    struct dj_test_suite_node*     nodes;
    size_t                         node_count;
    size_t                         node_capacity;
    struct dj_test_suite_record*   records;
    size_t                         record_count;
    size_t                         record_capacity;
    size_t                         open_module;
    size_t                         open_block;
    size_t                         open_test;
    size_t                         open_last;        // what describe names
    bool                           error;            // a node or check was lost
    bool                           told_open;        // a check's test, noted
    bool                           stopped;          // the run ended early
    size_t                         failures;         // tests failed so far
    bool                           paused;           // tests reached do not run
    bool                           started;          // session_start told
    bool                           ended;            // session_end told
    struct dj_test_suite_listener* listeners;        // D_..._LISTENERS_MAX
                                                     // slots
    struct dj_test_hooks           pending;          // the next block's hooks
    struct dj_test_hooks           block_hooks;      // the open block's
    char*                          block_guard;      // its failed setup; owned
    bool                           block_set_up;     // its setup ran and held
    size_t                         block_last;       // its last test, or NONE
    fn_test_hook                   next_setup;       // the next module's hooks
    fn_test_hook                   next_teardown;
    fn_test_hook                   module_teardown;  // the open module's
    char*                          module_guard;     // its failed setup; owned
    bool                           module_set_up;    // its setup ran and held
    size_t                         module_last;      // its last test, or NONE
    unsigned long                  row_limit;        // the spec row's own limit
    const char*                    row_tags;         // its node's own tags
    size_t                         row_case;         // the case its test runs,
                                                     // or NONE for every one
    void*                          junit;            // the JUnit report's state
    void*                          watchdog;         // the watchdog's state
    size_t                         scope;            // the run's scope's depth
    bool                           leak_told;        // leaks asked, no checker
    void*                          streams[2];       // the TAP and JSON streams
    uint32_t                       order_seed;       // add_module's shuffle; 0
                                                     // for as written
    bool                           spec_open;        // add_module opening
    bool                           imperative;       // a test opened by hand
    struct dj_test_state*          state;            // results remembered
                                                     // between runs; borrowed
    void*                          jobs_plan;        // a jobs run collects its
                                                     // tests here; NULL runs
                                                     // them as they are walked
    bool                           remote;           // the open test ran in a
                                                     // worker: only told here
    const struct dj_internal_test_suite_line*
                                   jobs_line;        // a worker's way to its
                                                     // parent; NULL none
    int32_t                        jobs_task;        // the task it runs
    bool                           probes_set;       // its probes' lists set
                                                     // before its worker
                                                     // threads started
    struct dj_test_progress        progress;         // its line of marks
                                                     // (section 26)
    bool                           focus;            // only its tests tagged
                                                     // focus run
    size_t                         unfocused;        // the tests focus left
                                                     // out
};

// D_INTERNAL_TEST_SUITE_ANY_JOBS
//   constant: 1 when a run's jobs are built at all: worker processes, worker
// threads, or both (section 25).
#define D_INTERNAL_TEST_SUITE_ANY_JOBS                                         \
    ( D_TEST_SUITE_HAS_JOBS || D_TEST_SUITE_HAS_JOB_THREADS )

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
// dj_internal_test_suite_task
//   struct: one test of a jobs run: where it is, and what came of it.
struct dj_internal_test_suite_task
{
    const struct dj_test_module_spec* module;  // its module
    const struct dj_test_block_spec*  block;   // its block
    const struct dj_test_case_spec*   row;     // its row
    size_t                            each;    // its case, or NONE
    char*                             name;    // its name; owned
    bool                              serial;  // tagged to run alone
    double                            last_ns; // its last time; 0 for none
    int                               state;   // _TASK_*
    char*                             result;  // its result's bytes; owned
    size_t                            result_length;
    char*                             late;    // its late bytes; owned
    size_t                            late_length;
    char                              lost[96];  // a failure the run made
                                                 // of it; "" for none
    char*                             kept;    // a lost test's directory,
                                               // kept; owned, or NULL
};

// dj_internal_test_suite_plan
//   struct: a jobs run's tasks, in the run's order.
struct dj_internal_test_suite_plan
{
    struct dj_internal_test_suite_task* tasks;
    size_t                              count;
    size_t                              capacity;
};

// the jobs run's own, section 25's, which the spec walk and the run call
static bool d_internal_test_suite_jobs_plan(struct dj_test_suite*,
                                            const struct dj_test_module_spec*,
                                            const struct dj_test_block_spec*,
                                            const struct dj_test_case_spec*,
                                            const char*,
                                            size_t,
                                            const char*);
static void d_internal_test_suite_plan_free(
                struct dj_internal_test_suite_plan*);
static void d_internal_test_suite_jobs_run(struct dj_test_suite*,
                                           struct dj_internal_test_suite_plan*,
                                           size_t,
                                           int);
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

// D_INTERNAL_TEST_SUITE_PER_THREAD
//   macro: what makes a variable each thread's own where worker threads run a
// run's jobs (D_THREAD_LOCAL); nothing elsewhere, so a build without them
// keeps the one variable it always had.
#if D_TEST_SUITE_HAS_JOB_THREADS
    #define D_INTERNAL_TEST_SUITE_PER_THREAD  D_THREAD_LOCAL
#else
    #define D_INTERNAL_TEST_SUITE_PER_THREAD
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

// dj_internal_test_suite_current
//   variable: the suite a spec test is running in, for D_TEST_REQUIRE; NULL
// outside d_test_suite_add_module's call of a test function. Calls nest: each
// restores the suite it found. Each thread's own where worker threads run a
// run's jobs, as each variable marked so below is.
static D_INTERNAL_TEST_SUITE_PER_THREAD struct dj_test_suite*
    dj_internal_test_suite_current = NULL;

// dj_internal_test_suite_sink
//   variable: the check sink installed (d_test_suite_set_check_sink), which
// takes the place of any suite; NULL when none is. A spec test hides it for
// its length.
static D_INTERNAL_TEST_SUITE_PER_THREAD const struct dj_test_check_sink*
    dj_internal_test_suite_sink = NULL;

// dj_internal_test_suite_update
//   variable: the update mode for checks made with no suite
// (d_test_suite_set_update_default), as the C++ face's runs make them.
static bool dj_internal_test_suite_update = (D_INTERNAL_TEST_SUITE_UPDATE != 0);

// dj_internal_test_suite_updated
//   variable: how many expected texts checks made with no suite rewrote
// (d_test_suite_updated_count).
static D_INTERNAL_TEST_SUITE_PER_THREAD size_t
    dj_internal_test_suite_updated = 0;

// dj_internal_test_suite_stop_asked
//   variable: a stop asked with no suite while a check sink was installed,
// for the runner that installed it (d_test_suite_take_stop).
static D_INTERNAL_TEST_SUITE_PER_THREAD bool
    dj_internal_test_suite_stop_asked = false;

// dj_internal_test_suite_paused
//   variable: the pause of a run with no suite, as the C++ face's runs are
// (d_test_suite_pause with NULL and no suite to find).
static D_INTERNAL_TEST_SUITE_PER_THREAD bool
    dj_internal_test_suite_paused = false;

// dj_internal_test_suite_array_diffs
//   variable: the differences an arrays-equal check made with no suite lists
// (d_test_suite_set_array_diffs_default), as the C++ face's runs set it.
static size_t dj_internal_test_suite_array_diffs =
    (size_t)D_INTERNAL_TEST_SUITE_ARRAY_DIFFS;

// dj_internal_test_suite_value_width
//   variable: the width a check made with no suite cuts its values to
// (d_test_suite_set_value_width_default), as the C++ face's runs set it.
static size_t dj_internal_test_suite_value_width =
    (size_t)D_INTERNAL_TEST_SUITE_VALUE_WIDTH;

// dj_internal_test_suite_break
//   variable: whether a failing check made with no suite stops in a debugger
// (d_test_suite_set_break_default), as the C++ face's runs set it.
static int dj_internal_test_suite_break = D_INTERNAL_TEST_SUITE_BREAK;

// D_INTERNAL_TEST_SUITE_CONSOLE
//   constant: the console stream a report goes to when nothing else is set
// (D_CFG_TEST_OUTPUT_STREAM).
#if ( D_INTERNAL_TEST_SUITE_OUTPUT_STREAM == 1 )
    #define D_INTERNAL_TEST_SUITE_CONSOLE stderr
#else
    #define D_INTERNAL_TEST_SUITE_CONSOLE stdout
#endif  // D_INTERNAL_TEST_SUITE_OUTPUT_STREAM


//==============================================================================
// 1.  STORAGE AND OUTPUT
//==============================================================================

/**
 * @brief Copies a string for the suite to own.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @param[in]     _text   the string; `NULL` copies to `NULL`.
 * @return the copy, or `NULL` for `NULL` or when allocation failed.
 */
static
char*
d_internal_test_suite_strdup(
    struct dj_test_suite* _suite,
    const char*           _text
)
{
    // a NULL string copies to NULL
    if (!_text)
    {
        return NULL;
    }

    const size_t length = strlen(_text);
    char*        copy   = (char*)malloc(length + 1);

    // allocation failed: the suite records the error
    if (!copy)
    {
        _suite->error = true;

        return NULL;
    }

    memcpy(copy,
           _text,
           length + 1);

    return copy;
}

/**
 * @brief Makes room for one more element in a suite array.
 *
 * @param[in,out] _suite     the suite, whose error flag a failure sets.
 * @param[in,out] _array     the array's pointer.
 * @param[in]     _count     the elements it holds.
 * @param[in,out] _capacity  the elements it has room for.
 * @param[in]     _size      the size of one element.
 * @return `true` if one more fits, `false` if the array could not grow.
 *
 * Doubles the capacity, with both the doubling and the byte count taken
 * through d_ckd_*, so a count that cannot be represented fails as an
 * allocation would rather than wrapping.
 */
static
bool
d_internal_test_suite_reserve(
    struct dj_test_suite* _suite,
    void**                _array,
    size_t                _count,
    size_t*               _capacity,
    size_t                _size
)
{
    // room for one more already
    if (_count < *_capacity)
    {
        return true;
    }

    size_t capacity = D_INTERNAL_TEST_SUITE_GROWTH;

    // start at the growth step, or double; a doubling that overflows fails
    if ( (*_capacity != 0) &&
         (d_ckd_mul(&capacity,
                    *_capacity,
                    (size_t)2)) )
    {
        _suite->error = true;

        return false;
    }

    size_t bytes = 0;

    // the byte count must be representable too
    if (d_ckd_mul(&bytes,
                  capacity,
                  _size))
    {
        _suite->error = true;

        return false;
    }

    void* grown = realloc(*_array,
                          bytes);

    // realloc failed: the array is as it was
    if (!grown)
    {
        _suite->error = true;

        return false;
    }

    *_array    = grown;
    *_capacity = capacity;

    return true;
}

// counting, defined in section 3, which the test's end and its hooks call
static
bool
d_internal_test_suite_count(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _text,
    const char*           _message,
    const char*           _file,
    int                   _line
);

// two texts as one, defined with the records, which a test's marks use
static
char*
d_internal_test_suite_join(
    struct dj_test_suite* _suite,
    const char*           _a,
    const char*           _b
);

// a snapshot mode's name, defined in section 19, which the flags read
static
int
d_internal_test_suite_snapshot_mode(
    const char* _name
);

// a row's function run for its cases, defined in section 18, which the spec
// runner and a child process call
static
bool
d_internal_test_suite_cases(
    struct dj_test_suite*           _suite,
    const struct dj_test_case_spec* _case
);

// dj_internal_test_jobs_thread
//   variable: what the calling thread is to a run's jobs (test_jobs.h):
// D_TEST_JOBS_NO_THREAD, or a worker thread whose test runs beside others
// (D_TEST_JOBS_BESIDE) or alone (D_TEST_JOBS_ALONE); each thread's own.
static D_INTERNAL_TEST_SUITE_PER_THREAD int
    dj_internal_test_jobs_thread = D_TEST_JOBS_NO_THREAD;

/*
d_test_jobs_thread
  D_TEST_JOBS_NO_THREAD in every thread a runner has not set.
*/
int
d_test_jobs_thread(void)
{
    return dj_internal_test_jobs_thread;
}

/*
d_test_jobs_thread_set
  A value that is none of the three sets D_TEST_JOBS_NO_THREAD.
*/
int
d_test_jobs_thread_set(
    int _how
)
{
    const int was = dj_internal_test_jobs_thread;

    dj_internal_test_jobs_thread = ( (_how == D_TEST_JOBS_BESIDE) ||
                                     (_how == D_TEST_JOBS_ALONE) )
                                       ? _how
                                       : D_TEST_JOBS_NO_THREAD;

    return was;
}

/*
d_test_jobs_refuses
  The failure goes where a check of the running test goes: its suite, or the
sink a runner installed.
*/
bool
d_test_jobs_refuses(
    const char* _what
)
{
    char text[256] = {0};

    // anywhere but a worker thread beside others, the process's things are
    // the test's to use
    if (dj_internal_test_jobs_thread != D_TEST_JOBS_BESIDE)
    {
        return false;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "%s, which is the whole process's: in a run of worker "
                   "threads, a test that does so is tagged serial",
                   (_what) ? _what : "it uses what the process shares");
    (void)d_internal_test_suite_count((dj_internal_test_suite_sink)
                                          ? NULL
                                          : dj_internal_test_suite_current,
                                      false,
                                      text,
                                      NULL,
                                      NULL,
                                      0);

    return true;
}

#if D_TEST_SUITE_HAS_JOB_THREADS
// dj_internal_test_jobs_lock
//   variable: the lock a probe is asked under, so worker threads ask each one
// once (section 24), made at its first use and kept for the process's life.
static dj_recursive_mutex_t dj_internal_test_jobs_lock;

// dj_internal_test_jobs_lock_once
//   variable: the flag that makes the lock once.
static dj_once_flag_t dj_internal_test_jobs_lock_once = D_ONCE_FLAG_INIT;

// dj_internal_test_jobs_lock_made
//   variable: whether the lock was made.
static bool dj_internal_test_jobs_lock_made = false;

/**
 * @brief Makes the probes' lock, once.
 */
static
void
d_internal_test_jobs_lock_make(void)
{
    dj_internal_test_jobs_lock_made =
        (d_recursive_mutex_init(&dj_internal_test_jobs_lock) ==
         D_MUTEX_SUCCESS);

    return;
}
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/**
 * @brief Holds or lets go of the probes' lock, where worker threads are
 *        built; nothing elsewhere.
 *
 * @param[in] _hold  `true` to hold it, `false` to let it go.
 */
static
void
d_internal_test_jobs_hold(
    bool _hold
)
{
#if D_TEST_SUITE_HAS_JOB_THREADS
    d_call_once(&dj_internal_test_jobs_lock_once,
                &d_internal_test_jobs_lock_make);

    if ( (dj_internal_test_jobs_lock_made) &&
         (_hold) )
    {
        (void)d_recursive_mutex_lock(&dj_internal_test_jobs_lock);
    }
    else if (dj_internal_test_jobs_lock_made)
    {
        (void)d_recursive_mutex_unlock(&dj_internal_test_jobs_lock);
    }
#else
    (void)_hold;
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    return;
}

// dj_internal_test_suite_attempt
//   struct: where a spec test stood before its first attempt, so that each
// retry starts from there (section 21); and its first failure, which a
// flaky test's note names.
struct dj_internal_test_suite_attempt
{
    size_t checks;         // its checks before its first attempt
    size_t checks_failed;  // and of them, failed
    size_t records;        // its records: an attempt's come after them
    size_t snapshots;      // the snapshots it had checked
    bool   planned;        // its plan, which its function may set
    size_t plan;
    char   first[256];     // its first failure, "TEXT at FILE:LINE"
};

// a test's mark as it ends, and focus, defined in section 26, which a
// test's end, a spec run's start and its list call
static
void
d_internal_test_suite_progress(
    struct dj_test_suite* _suite,
    size_t                _index,
    bool                  _counted
);

static
bool
d_internal_test_suite_focused(
    const char* _tags
);

static
size_t
d_internal_test_suite_focus_count(
    const struct dj_test_suite_options*      _options,
    const struct dj_test_state*              _rerun,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count
);

// a test's retries, defined in section 21, which the spec runner calls
static
bool
d_internal_test_suite_retry(
    struct dj_test_suite*                  _suite,
    struct dj_internal_test_suite_attempt* _at
);

static
void
d_internal_test_suite_settle_flaky(
    struct dj_test_suite*                        _suite,
    const struct dj_internal_test_suite_attempt* _at
);

// a failure in quarantine, defined in section 21, which a test's end settles
static
bool
d_internal_test_suite_settle_quarantine(
    struct dj_test_suite* _suite,
    size_t                _index
);

// a test's probes, defined in section 24, which a test's start asks; and
// their listing, which --list-probes prints
static
bool
d_internal_test_suite_probes_met(
    struct dj_test_suite* _suite,
    size_t                _index
);

struct dj_test_suite_out;

static
void
d_internal_test_suite_list_probes(
    const struct dj_test_suite_out* _out
);

// the slowest tests, defined in section 26, which the report lists; and a
// file of the run's own a watch passes over, which a spec run names
static
void
d_internal_test_suite_print_slowest(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
);

static
void
d_internal_test_watch_own_name(
    struct dj_test_watch* _watch,
    const char*           _name
);

// a check's values, kept and cut, and their lines, defined in section 15
static
struct dj_test_check_values*
d_internal_test_values_copy(
    const struct dj_test_check_values* _values,
    size_t                             _width
);

static
char*
d_internal_test_values_lines(
    const struct dj_test_check_values* _values,
    const char*                        _indent
);

/**
 * @brief The name of the nearest module or block at or above a node.
 *
 * @param[in] _suite  the suite.
 * @param[in] _index  the node.
 * @param[in] _kind   D_INTERNAL_TEST_SUITE_KIND_MODULE or _BLOCK.
 * @return the name, or `NULL` when there is none (a block above the node's
 *         module does not count).
 */
static
const char*
d_internal_test_suite_above(
    const struct dj_test_suite* _suite,
    size_t                      _index,
    int                         _kind
)
{
    // back from the node to the first node of the kind, or a module
    for (size_t i = _index + 1; i > 0; i--)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i - 1];

        if (node->kind == _kind)
        {
            return node->name;
        }

        // a module ends the search for a block
        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            return NULL;
        }
    }

    return NULL;
}

/**
 * @brief What a listener is told of a node.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _index  the node.
 * @param[out] _view   the node's view; its texts are the suite's.
 */
static
void
d_internal_test_suite_view(
    const struct dj_test_suite*      _suite,
    size_t                           _index,
    struct dj_test_suite_event_node* _view
)
{
    const struct dj_test_suite_node* const node = &_suite->nodes[_index];

    memset(_view,
           0,
           sizeof(*_view));
    _view->kind          = node->kind;
    _view->id            = _index;
    _view->name          = node->name;
    _view->descriptor    = node->descriptor;
    _view->module        =
        d_internal_test_suite_above(_suite,
                                    _index,
                                    D_INTERNAL_TEST_SUITE_KIND_MODULE);
    _view->block         =
        d_internal_test_suite_above(_suite,
                                    _index,
                                    D_INTERNAL_TEST_SUITE_KIND_BLOCK);
    _view->checks        = node->checks;
    _view->checks_failed = node->checks_failed;
    _view->skipped       = ( (node->skipped) ||
                             (node->not_run) );
    _view->skip_reason   = (node->not_run) ? "not run" : node->skip_reason;
    _view->elapsed_ns    = (node->clocked) ? (double)node->elapsed_ns : 0.0;
    _view->not_run       = node->not_run;
    _view->outcome       = node->outcome;
    _view->tags          = node->tags;
    _view->attempts      = node->attempts;

    return;
}

/**
 * @brief Tells the listeners bound to a kind of an event, in the order they
 *        were bound, until one consumes it.
 *
 * @param[in] _suite    the suite.
 * @param[in] _kind     the event's kind.
 * @param[in] _context  what the kind's context points at (test_event.h, 2).
 */
static
void
d_internal_test_suite_fire(
    const struct dj_test_suite* _suite,
    int                         _kind,
    const void*                 _context
)
{
#if D_INTERNAL_TEST_SUITE_LISTENERS
    struct dj_test_event_payload payload = { 0, NULL };

    // no listener bound
    if (!_suite->listeners)
    {
        return;
    }

    payload.kind    = (int32_t)_kind;
    payload.context = _context;

    // each listener bound to the kind, until one consumes the event
    for (size_t i = 0; i < D_INTERNAL_TEST_SUITE_LISTENERS_MAX; i++)
    {
        const struct dj_test_suite_listener* const one = &_suite->listeners[i];

        // a quiet run tells only the suite's own
        if ( (one->fn)                        &&
             (one->kind == _kind)             &&
             ( (one->own) ||
               (_suite->options.listeners) )  &&
             (D_TEST_VERDICT_CONSUMED(one->fn(one->context,
                                              &payload))) )
        {
            break;
        }
    }
#else
    (void)_suite;
    (void)_kind;
    (void)_context;
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS

    return;
}

/**
 * @brief Tells the listeners of a node-shaped event: its context is the
 *        node's view.
 *
 * @param[in] _suite  the suite.
 * @param[in] _kind   the event's kind.
 * @param[in] _index  the node.
 */
static
void
d_internal_test_suite_fire_node(
    const struct dj_test_suite* _suite,
    int                         _kind,
    size_t                      _index
)
{
    struct dj_test_suite_event_node view = {0};

    // no listener to tell
    if (!_suite->listeners)
    {
        return;
    }

    d_internal_test_suite_view(_suite,
                               _index,
                               &view);
    d_internal_test_suite_fire(_suite,
                               _kind,
                               &view);

    return;
}

#if D_TEST_SUITE_HAS_WATCHDOG
    // dj_test_watchdog
    //   struct: the watchdog's state: the thread, and the test it watches.
    struct dj_test_watchdog
    {
        dj_mutex_t    lock;
        dj_thread_t   thread;
        bool          quit;        // it is being freed
        bool          armed;       // a test is being watched
        uint64_t      started_ns;  // when it started
        unsigned long limit_ms;    // its limit
        char          path[384];   // module/block/test
    };

    /**
     * @brief The watchdog's thread: every few milliseconds, whether the test
     *        it watches has run past its limit; if so, it names the test on
     *        stderr and ends the process with D_TEST_SUITE_EXIT_TIMEOUT.
     *
     * @param[in] _arg  the watchdog.
     * @return D_THREAD_SUCCESS when the watchdog is freed.
     */
    static
    dj_thread_result_t
    d_internal_test_suite_watchdog(
        void* _arg
    )
    {
        struct dj_test_watchdog* const dog = (struct dj_test_watchdog*)_arg;
        struct timespec                nap = { 0, 5000000L };

        // until the watchdog is freed
        for (;;)
        {
            (void)d_mutex_lock(&dog->lock);

            if (dog->quit)
            {
                (void)d_mutex_unlock(&dog->lock);

                break;
            }

            const uint64_t now = d_clock_ns();

            // a hang: named, and the run ends; nothing else can end it
            if ( (dog->armed)             &&
                 (now > dog->started_ns)  &&
                 ((now - dog->started_ns) / 1000000u >
                  (uint64_t)dog->limit_ms) )
            {
                fflush(stdout);
                fprintf(stderr,
                        "\n[TIMEOUT] %s ran %lu ms, over its %lu ms limit: "
                        "the run ends\n",
                        dog->path,
                        (unsigned long)((now - dog->started_ns) / 1000000u),
                        dog->limit_ms);
                fflush(stderr);
                _Exit(D_TEST_SUITE_EXIT_TIMEOUT);
            }

            (void)d_mutex_unlock(&dog->lock);
            (void)d_thread_sleep(&nap,
                                 NULL);
        }

        return D_THREAD_SUCCESS;
    }

    /*
    d_test_watchdog_new
      The thread starts here, and watches nothing until armed.
    */
    struct dj_test_watchdog*
    d_test_watchdog_new(void)
    {
        struct dj_test_watchdog* const dog = calloc(1,
                                                    sizeof(*dog));

        if ( (!dog) ||
             (d_mutex_init(&dog->lock) != D_MUTEX_SUCCESS) )
        {
            free(dog);

            return NULL;
        }

        if (d_thread_create(&dog->thread,
                            d_internal_test_suite_watchdog,
                            dog) != 0)
        {
            (void)d_mutex_destroy(&dog->lock);
            free(dog);

            return NULL;
        }

        return dog;
    }

    /*
    d_test_watchdog_arm
      The clock starts now; the path is copied, cut to the room there is.
    */
    void
    d_test_watchdog_arm(
        struct dj_test_watchdog* _dog,
        const char*              _path,
        unsigned long            _limit_ms
    )
    {
        if (!_dog)
        {
            return;
        }

        (void)d_mutex_lock(&_dog->lock);
        (void)snprintf(_dog->path,
                       sizeof(_dog->path),
                       "%s",
                       (_path) ? _path : "");
        _dog->limit_ms   = _limit_ms;
        _dog->started_ns = d_clock_ns();
        _dog->armed      = true;
        (void)d_mutex_unlock(&_dog->lock);

        return;
    }

    /*
    d_test_watchdog_disarm
      Under the lock, so a test that ends as its limit passes is not named.
    */
    void
    d_test_watchdog_disarm(
        struct dj_test_watchdog* _dog
    )
    {
        if (!_dog)
        {
            return;
        }

        (void)d_mutex_lock(&_dog->lock);
        _dog->armed = false;
        (void)d_mutex_unlock(&_dog->lock);

        return;
    }

    /*
    d_test_watchdog_free
      The thread is told to quit, and joined.
    */
    void
    d_test_watchdog_free(
        struct dj_test_watchdog* _dog
    )
    {
        if (!_dog)
        {
            return;
        }

        (void)d_mutex_lock(&_dog->lock);
        _dog->quit = true;
        (void)d_mutex_unlock(&_dog->lock);
        (void)d_thread_join(_dog->thread,
                            NULL);
        (void)d_mutex_destroy(&_dog->lock);
        free(_dog);

        return;
    }
#endif  // D_TEST_SUITE_HAS_WATCHDOG

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
// d_internal_test_suite_jobs_watch
//   function: section 25's, for the watch below.
static void d_internal_test_suite_jobs_watch(const struct dj_test_suite*,
                                             size_t);
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

/**
 * @brief Points the watchdog at a test, or away from any.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test, or D_INTERNAL_TEST_SUITE_NONE.
 *
 * Only a run whose mode is the watchdog's, and only for a test with a limit;
 * the thread starts with the first such test. Built with
 * D_CFG_TEST_TIMEOUT_WATCHDOG; without, it does nothing.
 */
static
void
d_internal_test_suite_watch(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
#if D_INTERNAL_TEST_SUITE_ANY_JOBS
    // a worker's test tells its parent, which holds it to its limit
    if (_suite->jobs_line)
    {
        d_internal_test_suite_jobs_watch(_suite,
                                         _index);
    }
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

#if D_TEST_SUITE_HAS_WATCHDOG
    struct dj_test_watchdog* dog =
        (struct dj_test_watchdog*)_suite->watchdog;
    char                     path[384] = {0};
    const char*              module    = NULL;
    const char*              block     = NULL;

    // away: disarmed, if there is a watchdog
    if (_index == D_INTERNAL_TEST_SUITE_NONE)
    {
        d_test_watchdog_disarm(dog);

        return;
    }

    // not the watchdog's run, or a test with no limit
    if ( (_suite->options.timeout_mode != D_TEST_SUITE_TIMEOUT_WATCHDOG) ||
         (_suite->nodes[_index].limit_ms == 0) )
    {
        return;
    }

    // the thread starts with the first test it watches
    if (!dog)
    {
        dog = d_test_watchdog_new();

        if (!dog)
        {
            _suite->error = true;

            return;
        }

        _suite->watchdog = dog;
    }

    module = d_internal_test_suite_above(_suite,
                                         _index,
                                         D_INTERNAL_TEST_SUITE_KIND_MODULE);
    block  = d_internal_test_suite_above(_suite,
                                         _index,
                                         D_INTERNAL_TEST_SUITE_KIND_BLOCK);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s/%s",
                   (module) ? module : "",
                   (block) ? block : "",
                   _suite->nodes[_index].name);
    d_test_watchdog_arm(dog,
                        path,
                        _suite->nodes[_index].limit_ms);
#else
    (void)_suite;
    (void)_index;
#endif  // D_TEST_SUITE_HAS_WATCHDOG

    return;
}

/**
 * @brief Stops the watchdog's thread and frees it.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_test_suite_unwatch(
    struct dj_test_suite* _suite
)
{
#if D_TEST_SUITE_HAS_WATCHDOG
    d_test_watchdog_free((struct dj_test_watchdog*)_suite->watchdog);
    _suite->watchdog = NULL;
#else
    (void)_suite;
#endif  // D_TEST_SUITE_HAS_WATCHDOG

    return;
}

/**
 * @brief Writes "<what> of <kind> <name> failed", for a hook's failure.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @param[in]     _what   "setup", "teardown", "before_each" or "after_each".
 * @param[in]     _kind   "module" or "block".
 * @param[in]     _name   the module's or block's name.
 * @return the text, malloc'd, or `NULL`.
 */
static
char*
d_internal_test_suite_hook_text(
    struct dj_test_suite* _suite,
    const char*           _what,
    const char*           _kind,
    const char*           _name
)
{
    const size_t length = strlen(_what) + strlen(_kind) +
                          strlen((_name) ? _name : "") + 16;
    char* const  text   = malloc(length);

    // no memory: the suite's error
    if (!text)
    {
        _suite->error = true;

        return NULL;
    }

    (void)snprintf(text,
                   length,
                   "%s of %s %s failed",
                   _what,
                   _kind,
                   (_name) ? _name : "");

    return text;
}

/**
 * @brief The open block's name, for a hook's text.
 *
 * @param[in] _suite  the suite.
 * @return the name, or "" with no block open.
 */
static
const char*
d_internal_test_suite_block_name(
    const struct dj_test_suite* _suite
)
{
    return (_suite->open_block != D_INTERNAL_TEST_SUITE_NONE)
               ? _suite->nodes[_suite->open_block].name
               : "";
}

/**
 * @brief Runs a hook, if there is one.
 *
 * @param[in] _hook  the hook; may be `NULL`.
 * @return `false` when the hook ran and failed; `true` otherwise.
 *
 * A hook runs outside any test: checks it makes reach the suite's open test
 * as any check does.
 */
static
bool
d_internal_test_suite_hook(
    fn_test_hook _hook
)
{
#if D_INTERNAL_TEST_SUITE_HOOKS
    return ( (!_hook) ||
             (_hook()) );
#else
    (void)_hook;

    return true;
#endif  // D_INTERNAL_TEST_SUITE_HOOKS
}

/**
 * @brief Counts a test's failure towards the run's stop.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_test_suite_failed_one(
    struct dj_test_suite* _suite
)
{
    _suite->failures++;

    if ( (_suite->options.stop_on_failure) ||
         ( (_suite->options.max_failures != 0) &&
           (_suite->failures >= _suite->options.max_failures) ) )
    {
        _suite->stopped = true;
    }

    return;
}

/**
 * @brief Fails a test that has ended, for a teardown that failed after it.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test.
 * @param[in]     _text   the failed check's text.
 */
static
void
d_internal_test_suite_fail_after(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _text
)
{
    const size_t open   = _suite->open_test;
    const bool   passed = ( (_suite->nodes[_index].checks_failed == 0)  &&
                            (_suite->nodes[_index].checks != 0)         &&
                            (!_suite->nodes[_index].skipped)            &&
                            (!_suite->nodes[_index].not_run) );

    // a test the run did not reach is not failed by a teardown
    if ( (_suite->nodes[_index].not_run) ||
         (_suite->nodes[_index].omitted) )
    {
        return;
    }

    _suite->open_test = _index;
    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      _text,
                                      NULL,
                                      NULL,
                                      0);
    _suite->open_test = open;

    // a test that had passed is a failure now, with an 'F' of its own
    if (passed)
    {
        d_internal_test_suite_failed_one(_suite);
        d_internal_test_suite_progress(_suite,
                                       _index,
                                       false);
    }

    return;
}

/**
 * @brief Fails a test that returned past its time limit, with a check that
 *        says by how much; under isolation, the child's limit holds instead.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test, which ran and whose clock has stopped.
 */
static
void
d_internal_test_suite_hold_limit(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    const struct dj_test_suite_node* const test = &_suite->nodes[_index];

    // skipped, unlimited, isolated, or within its limit
    if ( (test->skipped)                                                 ||
         (test->limit_ms == 0)                                           ||
         (_suite->options.timeout_mode == D_TEST_SUITE_TIMEOUT_ISOLATE)  ||
         (test->elapsed_ns <= (uint64_t)test->limit_ms * 1000000u) )
    {
        return;
    }

    char text[96] = {0};

    (void)snprintf(text,
                   sizeof(text),
                   "ran %lu ms, over its %lu ms limit",
                   (unsigned long)(test->elapsed_ns / 1000000u),
                   test->limit_ms);
    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      text,
                                      NULL,
                                      NULL,
                                      0);

    return;
}

/**
 * @brief Ends a test's scope (test_scope.h), the last change first, and names
 *        its directory in a note on the test when the run keeps it.
 *
 * @param[in,out] _suite   the suite, with the test open.
 * @param[in]     _index   the test.
 * @param[in]     _failed  whether the test failed.
 */
static
void
d_internal_test_suite_close_scope(
    struct dj_test_suite* _suite,
    size_t                _index,
    bool                  _failed
)
{
    // a test whose scope never opened
    if (!_suite->nodes[_index].scoped)
    {
        return;
    }

    _suite->nodes[_index].scoped = false;

    const char* const kept = d_test_scope_close(_suite->nodes[_index].scope,
                                                _failed,
                                                _suite->options.keep_temp);

    // a directory kept, named
    if (kept)
    {
        (void)d_test_suite_note(_suite,
                                "kept its temporary directory: %s",
                                kept);
    }

    return;
}

/**
 * @brief Judges a test that ran for memory it leaked, once its scope has
 *        ended, and fails it for a leak; with no leak checker, marks the run
 *        so its summary says the tests were not checked.
 *
 * @param[in,out] _suite  the suite, with the test open.
 * @param[in]     _index  the test.
 * @param[in]     _ran    whether the test ran; one that did not is not
 *                        judged.
 */
static
void
d_internal_test_suite_close_leaks(
    struct dj_test_suite* _suite,
    size_t                _index,
    bool                  _ran
)
{
    char message[192] = {0};

    // not asked, or nothing ran
    if ( (!_suite->options.leak_check) ||
         (!_ran) )
    {
        return;
    }

    // no checker: the summary says so
    if (d_test_leak_checker() == D_TEST_LEAK_NONE)
    {
        _suite->leak_told = true;

        return;
    }

    // a leak fails the test
    if (d_test_leak_found(_suite->nodes[_index].leak_mark,
                          message,
                          sizeof(message)))
    {
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          "the test leaked no memory",
                                          message,
                                          NULL,
                                          0);
    }

    return;
}

/**
 * @brief Settles a test that ran as its marks say (test_marks.h): one that
 *        does not apply here is unsupported; one expected to fail that failed
 *        is an expected failure, told as skipped; one that passed is an
 *        unexpected pass, which fails it as the options' xpass_fails says.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_settle_marks(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    struct dj_test_suite_node* test = &_suite->nodes[_index];

    // unresolved: skipped or failed already, and counted apart
    if (test->unresolved)
    {
        test->outcome = D_TEST_OUTCOME_UNRESOLVED;

        return;
    }

    // not applying here: skipped already, and counted apart
    if (test->unsupported)
    {
        test->outcome = D_TEST_OUTCOME_UNSUPPORTED;

        return;
    }

    // no mark, or a skip, which the mark does not turn
    if ( (!test->xfail) ||
         (test->skipped) )
    {
        return;
    }

    // a failure, as expected: neither passed nor failed
    if ( (test->checks_failed != 0) ||
         (test->checks == 0) )
    {
        char* const reason = d_internal_test_suite_join(
                                 _suite,
                                 "expected failure:",
                                 (test->xfail_reason) ? test->xfail_reason
                                                      : "no reason given");

        test->skipped = true;
        test->outcome = D_TEST_OUTCOME_XFAIL;
        free(test->skip_reason);
        test->skip_reason = reason;

        return;
    }

    // a pass, which was not expected
    test->outcome = D_TEST_OUTCOME_XPASS;

    if (_suite->options.xpass_fails)
    {
        (void)d_internal_test_suite_count(
                  _suite,
                  false,
                  "the test passed, but was expected to fail",
                  test->xfail_reason,
                  NULL,
                  0);
    }
    else
    {
        (void)d_test_suite_note(_suite,
                                "an unexpected pass: %s",
                                (test->xfail_reason) ? test->xfail_reason
                                                     : "no reason given");
    }

    return;
}

/**
 * @brief Holds a test that ran to its plan (test_kit.h): a count of checks
 *        that differs is a failed check of its own. A skipped test is not
 *        held.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_hold_plan(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    const struct dj_test_suite_node* const test = &_suite->nodes[_index];
    char                                   text[96]    = {0};
    char                                   message[64] = {0};

    // no plan, a skip, or a plan kept
    if ( (!test->planned)  ||
         (test->skipped)   ||
         (test->checks == test->plan) )
    {
        return;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "the test planned %lu checks",
                   (unsigned long)test->plan);
    (void)snprintf(message,
                   sizeof(message),
                   "it made %lu",
                   (unsigned long)test->checks);
    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      text,
                                      message,
                                      NULL,
                                      0);

    return;
}

/**
 * @brief Holds a test that ran to what it was to do: its time limit, its
 *        plan, and then its marks, which settle what its checks came to.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_hold_test(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    d_internal_test_suite_hold_limit(_suite,
                                     _index);
    d_internal_test_suite_hold_plan(_suite,
                                    _index);
    d_internal_test_suite_settle_marks(_suite,
                                       _index);

    return;
}

/**
 * @brief Runs the block's after_each for the open test, its failure a
 *        failed check of the test's.
 *
 * @param[in,out] _suite  the suite, with the test open.
 */
static
void
d_internal_test_suite_after_each(
    struct dj_test_suite* _suite
)
{
    // it held, or there is none
    if (d_internal_test_suite_hook(_suite->block_hooks.after_each))
    {
        return;
    }

    char* const text = d_internal_test_suite_hook_text(
                           _suite,
                           "after_each",
                           "block",
                           d_internal_test_suite_block_name(_suite));

    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      (text) ? text : "after_each failed",
                                      NULL,
                                      NULL,
                                      0);
    free(text);

    return;
}

/**
 * @brief Tells how a test ended: a failure counted toward the run's stop,
 *        then the listeners told.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _index    the test.
 * @param[in]     _skipped  whether it is told as skipped.
 * @param[in]     _failed   whether it failed.
 */
static
void
d_internal_test_suite_told_end(
    struct dj_test_suite* _suite,
    size_t                _index,
    bool                  _skipped,
    bool                  _failed
)
{
    if (_failed)
    {
        d_internal_test_suite_failed_one(_suite);
    }

    d_internal_test_suite_fire_node(_suite,
                                    (_skipped) ? D_TEST_EVENT_TEST_SKIPPED
                                    : (_failed) ? D_TEST_EVENT_TEST_FAILED
                                    : D_TEST_EVENT_TEST_PASSED,
                                    _index);
    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_TEST_END,
                                    _index);
    d_internal_test_suite_progress(_suite,
                                   _index,
                                   true);

    return;
}

/**
 * @brief Ends a test a worker ran (section 25): counts its failure toward the
 *        run's stop, and tells the listeners how it ended.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_close_told(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    const struct dj_test_suite_node* const test = &_suite->nodes[_index];
    const bool skipped = ( (test->skipped) ||
                           (test->not_run) );
    const bool failed  = ( (!skipped) &&
                           ( (test->checks_failed != 0) ||
                             (test->checks == 0) ) );

    _suite->block_last  = _index;
    _suite->module_last = _index;
    d_internal_test_suite_told_end(_suite,
                                   _index,
                                   skipped,
                                   failed);

    return;
}

/**
 * @brief Ends the open test: takes its time, runs the block's after_each,
 *        holds it to its time limit, counts a failure towards the run's
 *        stop, and tells the listeners how it ended.
 *
 * @param[in,out] _suite  the suite.
 *
 * Called when another node opens, when a spec test returns, and when the
 * session ends, so each test is ended, and counted, once.
 */
static
void
d_internal_test_suite_close_test(
    struct dj_test_suite* _suite
)
{
    // no test open, or one already ended
    if ( (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE) ||
         (_suite->nodes[_suite->open_test].closed) )
    {
        return;
    }

    const size_t               index = _suite->open_test;
    struct dj_test_suite_node* test  = &_suite->nodes[index];
    const bool                 ran   = ( (!test->guarded)  &&
                                         (!test->not_run)  &&
                                         (!test->paused) );

    test->closed = true;

    // a test a worker ran, which saw to its hooks, limits, marks, scope and
    // leaks: only its end is told here (section 25)
    if (_suite->remote)
    {
        d_internal_test_suite_close_told(_suite,
                                         index);

        return;
    }

    // its clock stops first, so the hooks after it are not its time
    if (test->clocked)
    {
        const uint64_t now = d_clock_ns();

        test->elapsed_ns = (now >= test->started_ns) ? (now - test->started_ns)
                                                     : 0u;
    }

    d_internal_test_suite_watch(_suite,
                                D_INTERNAL_TEST_SUITE_NONE);

    // the block's after_each, for a test that ran, unless it ran between
    // the test's attempts and failed there; then its fixtures, before its
    // scope and leaks are judged (test_fixture.h)
    if ( (ran) &&
         (!test->after_each_done) )
    {
        d_internal_test_suite_after_each(_suite);
    }

    d_test_fixtures_end(D_TEST_FIXTURE_TEST);

    // a test that returned past its limit fails, and one that broke its
    // plan; and its marks are settled
    if (ran)
    {
        d_internal_test_suite_hold_test(_suite,
                                        index);
    }

    test = &_suite->nodes[index];

    // a paused test left out of the report is told of to no one
    if (test->omitted)
    {
        return;
    }

    _suite->block_last  = index;
    _suite->module_last = index;

    // a failed check, or none at all, is a failure; enough of them stop
    bool skipped = ( (test->skipped) ||
                     (test->not_run) );
    bool failed  = ( (!skipped) &&
                     ( (test->checks_failed != 0) ||
                       (test->checks == 0) ) );

    d_internal_test_suite_close_scope(_suite,
                                      index,
                                      failed);
    d_internal_test_suite_close_leaks(_suite,
                                      index,
                                      ran);
    test   = &_suite->nodes[index];
    failed = ( (failed) ||
               ( (!skipped) &&
                 (test->checks_failed != 0) ) );

    // a failure in quarantine is told as skipped, and fails nothing
    if ( (failed) &&
         (d_internal_test_suite_settle_quarantine(_suite,
                                                  index)) )
    {
        failed  = false;
        skipped = true;
    }

    d_internal_test_suite_told_end(_suite,
                                   index,
                                   skipped,
                                   failed);

    return;
}

/**
 * @brief Ends the open block: runs its teardown, whose failure fails its last
 *        test, and tells the listeners.
 *
 * @param[in,out] _suite  the suite; its test has ended.
 */
static
void
d_internal_test_suite_close_block(
    struct dj_test_suite* _suite
)
{
    // no block open, or its end told
    if ( (_suite->open_block == D_INTERNAL_TEST_SUITE_NONE) ||
         (_suite->nodes[_suite->open_block].ended) )
    {
        return;
    }

    const size_t index = _suite->open_block;

    // its fixtures, then its teardown, when its setup ran and held and a
    // test of it ended
    d_test_fixtures_end(D_TEST_FIXTURE_BLOCK);

    if ( (_suite->block_set_up)                              &&
         (!_suite->block_guard)                              &&
         (!_suite->module_guard)                             &&
         (_suite->block_last != D_INTERNAL_TEST_SUITE_NONE)  &&
         (!d_internal_test_suite_hook(_suite->block_hooks.teardown)) )
    {
        char* const text =
            d_internal_test_suite_hook_text(_suite,
                                            "teardown",
                                            "block",
                                            _suite->nodes[index].name);

        d_internal_test_suite_fail_after(_suite,
                                         _suite->block_last,
                                         (text) ? text : "teardown failed");
        free(text);
    }

    _suite->nodes[index].ended = true;
    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_MODULE_END,
                                    index);

    memset(&_suite->block_hooks,
           0,
           sizeof(_suite->block_hooks));
    free(_suite->block_guard);
    _suite->block_guard = NULL;
    _suite->block_last  = D_INTERNAL_TEST_SUITE_NONE;

    return;
}

/**
 * @brief Ends the open module: its block, then its teardown, whose failure
 *        fails its last test, and tells the listeners.
 *
 * @param[in,out] _suite  the suite; its test has ended.
 */
static
void
d_internal_test_suite_close_module(
    struct dj_test_suite* _suite
)
{
    d_internal_test_suite_close_block(_suite);

    // no module open, or its end told
    if ( (_suite->open_module == D_INTERNAL_TEST_SUITE_NONE) ||
         (_suite->nodes[_suite->open_module].ended) )
    {
        return;
    }

    const size_t index = _suite->open_module;

    // its fixtures, then its teardown, when its setup ran and held and a
    // test of it ended
    d_test_fixtures_end(D_TEST_FIXTURE_MODULE);

    if ( (_suite->module_set_up)                              &&
         (!_suite->module_guard)                              &&
         (_suite->module_last != D_INTERNAL_TEST_SUITE_NONE)  &&
         (!d_internal_test_suite_hook(_suite->module_teardown)) )
    {
        char* const text =
            d_internal_test_suite_hook_text(_suite,
                                            "teardown",
                                            "module",
                                            _suite->nodes[index].name);

        d_internal_test_suite_fail_after(_suite,
                                         _suite->module_last,
                                         (text) ? text : "teardown failed");
        free(text);
    }

    _suite->nodes[index].ended = true;
    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_MODULE_END,
                                    index);

    _suite->module_teardown = NULL;
    free(_suite->module_guard);
    _suite->module_guard = NULL;
    _suite->module_last  = D_INTERNAL_TEST_SUITE_NONE;

    return;
}

/**
 * @brief Ends the session: the open test, block and module, then
 *        session_end, once.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_test_suite_end(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite_event_session counts = { 0, 0 };

    // told once
    if (_suite->ended)
    {
        return;
    }

    d_internal_test_suite_close_test(_suite);
    d_internal_test_suite_close_module(_suite);
    d_internal_test_suite_close_block(_suite);
    d_test_fixtures_end(D_TEST_FIXTURE_RUN);
    _suite->ended = true;

    // a session that never started is not ended either
    if (!_suite->started)
    {
        return;
    }

    // each test, passed or failed
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        if ( (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)  ||
             (node->skipped)                                  ||
             (node->not_run)                                  ||
             (node->omitted) )
        {
            continue;
        }

        if ( (node->checks_failed != 0) ||
             (node->checks == 0) )
        {
            counts.failed++;
        }
        else
        {
            counts.passed++;
        }
    }

    d_internal_test_suite_fire(_suite,
                               D_TEST_EVENT_SESSION_END,
                               &counts);

    return;
}

/**
 * @brief Opens a test a failed setup guards: skipped, naming the setup, or
 *        failed with it, as the options' hook_failure says.
 *
 * @param[in,out] _suite  the suite, with the test just appended and open.
 * @param[in]     _index  the test.
 * @param[in]     _guard  the failed setup's text, which the suite owns.
 */
static
void
d_internal_test_suite_guard_test(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _guard
)
{
    struct dj_test_suite_node* const test = &_suite->nodes[_index];
    const bool                       skip =
        (_suite->options.hook_failure == D_TEST_SUITE_HOOK_SKIP);

    test->guarded = true;

    // skipped, naming the setup
    if (skip)
    {
        test->skipped     = true;
        test->skip_reason = d_internal_test_suite_strdup(_suite,
                                                         _guard);
    }

    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_TEST_START,
                                    _index);

    // failed, with the setup's text
    if (!skip)
    {
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          _guard,
                                          NULL,
                                          NULL,
                                          0);
    }

    return;
}

/**
 * @brief Guards a test whose block's before_each failed: skipped, naming
 *        the hook; or failed with it, and with stop, the run ends.
 *
 * @param[in,out] _suite  the suite, with the test open and started.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_before_failed(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    char* const text = d_internal_test_suite_hook_text(
                           _suite,
                           "before_each",
                           "block",
                           d_internal_test_suite_block_name(_suite));
    struct dj_test_suite_node* const test = &_suite->nodes[_index];

    test->guarded = true;

    // skipped, naming it; the test owns the text
    if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_SKIP)
    {
        test->skipped     = true;
        test->skip_reason = text;

        return;
    }

    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      (text) ? text : "before_each failed",
                                      NULL,
                                      NULL,
                                      0);
    free(text);

    // with stop, the run ends
    if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_STOP)
    {
        _suite->stopped = true;
    }

    return;
}

/**
 * @brief Whether a test's path passes the options' filter (d_test_selects)
 *        and, in a rerun, failed last time.
 *
 * @param[in] _filter  the filter text; `NULL` passes everything.
 * @param[in] _rerun   a rerun's state, whose failures alone run; `NULL`
 *                     for no rerun.
 * @param[in] _module  the module's name; may be `NULL`.
 * @param[in] _block   the block's name; may be `NULL`.
 * @param[in] _test    the test's name; may be `NULL`.
 * @param[in] _tags    the test's tags, its block's and module's with them;
 *                     may be `NULL`.
 * @return `true` if the test runs.
 *
 * The path is module/block/test, so a filter can name a whole module, a block
 * within it, or one test, and `tag:NAME` the tests with a tag. A path too
 * long for the buffer is put together in memory; when there is none, the
 * test runs, as a filter that cannot be judged leaves nothing out.
 */
static
bool
d_internal_test_suite_selected(
    const char*                 _filter,
    const struct dj_test_state* _rerun,
    const char*                 _module,
    const char*                 _block,
    const char*                 _test,
    const char*                 _tags
)
{
    // no filter and no rerun selects everything
    if ( ( (!_filter) ||
           (_filter[0] == '\0') ) &&
         (!_rerun) )
    {
        return true;
    }

    const char* const module = (_module) ? _module : "";
    const char* const block  = (_block) ? _block : "";
    const char* const test   = (_test) ? _test : "";
    const size_t      length = strlen(module) + strlen(block) + strlen(test) +
                               3u;
    char              room[512] = {0};
    char* const       path   = (length <= sizeof(room))
                                   ? room
                                   : (char*)malloc(length);

    // no memory for a long path
    if (!path)
    {
        return true;
    }

    (void)snprintf(path,
                   length,
                   "%s/%s/%s",
                   module,
                   block,
                   test);

    const bool selected = ( (d_test_selects_tagged(_filter,
                                                   path,
                                                   _tags)) &&
                            ( (!_rerun) ||
                              (d_test_state_failed_at(_rerun,
                                                      path)) ) );

    // a long path's own memory
    if (path != room)
    {
        free(path);
    }

    return selected;
}

/**
 * @brief A spec test's tags, its block's and module's with them.
 *
 * @warning Allocates: free the result.
 *
 * @param[in,out] _suite   the suite, whose error flag a failure sets; may be
 *                         `NULL`.
 * @param[in]     _module  the module.
 * @param[in]     _block   its block.
 * @param[in]     _test    the test.
 * @return the tags, a space between each spec's, or `NULL` for none or no
 *         memory.
 */
static
char*
d_internal_test_suite_spec_tags(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    const struct dj_test_case_spec*   _test
)
{
    const char* const parts[3] = { _module->tags, _block->tags, _test->tags };
    size_t            length   = 1u;
    size_t            at       = 0u;
    char*             tags     = NULL;

    // the room for each, a space after it
    for (size_t i = 0u; i < 3u; i++)
    {
        length += (parts[i]) ? strlen(parts[i]) + 1u : 0u;
    }

    // no tags at all
    if (length == 1u)
    {
        return NULL;
    }

    tags = (char*)malloc(length);

    // no memory: the test is picked by its path alone
    if (!tags)
    {
        if (_suite)
        {
            _suite->error = true;
        }

        return NULL;
    }

    // each spec's tags, a space after them
    for (size_t i = 0u; i < 3u; i++)
    {
        const size_t part = (parts[i]) ? strlen(parts[i]) : 0u;

        if (parts[i])
        {
            memcpy(tags + at,
                   parts[i],
                   part);
            at          += part;
            tags[at++]   = ' ';
        }
    }

    tags[at] = '\0';

    return tags;
}

/**
 * @brief The state a suite's rerun takes its tests from: its own, when its
 *        options ask for a rerun and the state holds a failure.
 *
 * @param[in] _suite  the suite.
 * @return the state, or `NULL` when the run takes every test.
 */
static
const struct dj_test_state*
d_internal_test_suite_rerun(
    const struct dj_test_suite* _suite
)
{
    return ( (_suite->options.rerun_failed) &&
             (d_test_state_failures(_suite->state) != 0u) )
               ? _suite->state
               : NULL;
}

/**
 * @brief The state a suite takes a failed-first order from: its own, when
 *        its options ask for one and the state holds a failure.
 *
 * @param[in] _suite  the suite.
 * @return the state, or `NULL` for the run's own order.
 */
static
const struct dj_test_state*
d_internal_test_suite_first(
    const struct dj_test_suite* _suite
)
{
    return ( (_suite->options.failed_first) &&
             (d_test_state_failures(_suite->state) != 0u) )
               ? _suite->state
               : NULL;
}

/**
 * @brief Whether a test opened by hand is one the filter, or a rerun, leaves
 *        out, which then runs as a paused test left out does: nothing it checks
 *        counts, and no view shows it. A test a spec opens was picked
 *        before it opened.
 *
 * @param[in,out] _suite  the suite, which learns that a test was opened by
 *                        hand.
 * @param[in]     _index  the test.
 * @return `true` when the filter leaves it out.
 */
static
bool
d_internal_test_suite_unpicked(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    struct dj_test_suite_node* const test = &_suite->nodes[_index];

    // a spec's test, already picked
    if (_suite->spec_open)
    {
        return false;
    }

    // opened by hand, in the order of the code
    _suite->imperative = true;

    if (d_internal_test_suite_selected(
            _suite->options.filter,
            d_internal_test_suite_rerun(_suite),
            (_suite->open_module != D_INTERNAL_TEST_SUITE_NONE)
                ? _suite->nodes[_suite->open_module].name
                : NULL,
            (_suite->open_block != D_INTERNAL_TEST_SUITE_NONE)
                ? _suite->nodes[_suite->open_block].name
                : NULL,
            test->name,
            test->tags))
    {
        return false;
    }

    test->paused  = true;
    test->omitted = true;

    return true;
}

/**
 * @brief Whether a test is kept from running before its hooks: guarded by a
 *        failed setup, skipped naming it or failed; or held back by a probe
 *        its tags ask for, unsupported or failed (section 24).
 *
 * @param[in,out] _suite  the suite, with the test just appended and open.
 * @param[in]     _index  the test.
 * @param[in]     _guard  a failed setup's text, or `NULL`.
 * @return `true` when the test is kept, and told as started.
 */
static
bool
d_internal_test_suite_kept(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _guard
)
{
    // a test a failed setup guards: skipped, naming it, or failed
    if (_guard)
    {
        d_internal_test_suite_guard_test(_suite,
                                         _index,
                                         _guard);

        return true;
    }

    // a probe its tags ask for that does not hold: unsupported, or failed
    return !d_internal_test_suite_probes_met(_suite,
                                             _index);
}

/**
 * @brief Begins a test in a paused run: left out, or skipped "paused"; its
 *        clock does not run.
 *
 * @param[in,out] _suite  the suite, paused.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_begin_paused(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    struct dj_test_suite_node* const test = &_suite->nodes[_index];

    test->paused = true;

    if (_suite->options.paused_tests == D_TEST_SUITE_PAUSED_OMIT)
    {
        test->omitted = true;

        return;
    }

    test->skipped     = true;
    test->skip_reason = d_internal_test_suite_strdup(_suite,
                                                     "paused");
    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_TEST_START,
                                    _index);

    return;
}

/**
 * @brief Opens a test's state: paused, not run, guarded by a failed setup,
 *        or running, with its clock, its limit and the block's before_each.
 *
 * @param[in,out] _suite  the suite, with the test just appended and open.
 * @param[in]     _index  the test.
 */
static
void
d_internal_test_suite_begin_test(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    struct dj_test_suite_node* test  = &_suite->nodes[_index];
    const char* const          guard = (_suite->module_guard)
                                           ? _suite->module_guard
                                           : _suite->block_guard;

    // a test a worker ran: its start told, and nothing run here (section 25)
    if (_suite->remote)
    {
        d_internal_test_suite_fire_node(_suite,
                                        D_TEST_EVENT_TEST_START,
                                        _index);

        return;
    }

    // a test opened by hand that the filter leaves out
    if (d_internal_test_suite_unpicked(_suite,
                                       _index))
    {
        return;
    }

    // a paused run: left out, or skipped "paused"; its clock does not run
    if (_suite->paused)
    {
        d_internal_test_suite_begin_paused(_suite,
                                           _index);

        return;
    }

    // a test after a stop is not run
    if (_suite->stopped)
    {
        test->not_run = true;
        d_internal_test_suite_fire_node(_suite,
                                        D_TEST_EVENT_TEST_START,
                                        _index);

        return;
    }

    // a test a failed setup guards, or a probe its tags ask for does not
    // hold for: skipped or failed, before its hooks run
    if (d_internal_test_suite_kept(_suite,
                                   _index,
                                   guard))
    {
        return;
    }

    // a test that runs: its limit, its clock, and the block's before_each
    test->limit_ms = (_suite->row_limit != 0) ? _suite->row_limit
                                              : _suite->options.timeout_ms;
    test->timed    = _suite->options.timing;
    test->clocked  = ( (test->timed) ||
                       (test->limit_ms != 0) );

    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_TEST_START,
                                    _index);

    // every fake as new (test_fake.h); then the leak mark, then the test's
    // scope, before its hook, so what the hook sets, changes and leaks is
    // the test's (test_scope.h)
    d_test_fakes_reset_for_test();
    test            = &_suite->nodes[_index];
    test->leak_mark = (_suite->options.leak_check) ? d_test_leak_mark() : 0u;
    test->scope     = d_test_scope_open();
    test->scoped    = (test->scope != D_INTERNAL_TEST_SUITE_NONE);

    // a failed before_each guards the test, as the options say
    if (!d_internal_test_suite_hook(_suite->block_hooks.before_each))
    {
        d_internal_test_suite_before_failed(_suite,
                                            _index);

        return;
    }

    // the clock starts after the hook, so the test's time is its own
    test = &_suite->nodes[_index];

    if (test->clocked)
    {
        test->started_ns = d_clock_ns();
    }

    d_internal_test_suite_watch(_suite,
                                _index);

    return;
}

/**
 * @brief Runs a module's or block's setup as it opens; a failure guards its
 *        tests, or ends the run, as the options' hook_failure says.
 *
 * @param[in,out] _suite  the suite, with the node just opened.
 * @param[in]     _kind   D_INTERNAL_TEST_SUITE_KIND_MODULE or _BLOCK.
 * @param[in]     _setup  the setup; may be `NULL`.
 * @param[in]     _name   the node's name.
 */
static
void
d_internal_test_suite_setup(
    struct dj_test_suite* _suite,
    int                   _kind,
    fn_test_hook          _setup,
    const char*           _name
)
{
    const bool module = (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE);
    bool* const set_up = (module) ? &_suite->module_set_up
                                  : &_suite->block_set_up;

    *set_up = false;

    // a block in a module whose setup failed runs nothing of its own, and a
    // stopped run sets up nothing it will not run
    if ( ( (!module) &&
           (_suite->module_guard) ) ||
         (_suite->stopped) )
    {
        return;
    }

    // the setup held, or there was none: its teardown is owed
    if (d_internal_test_suite_hook(_setup))
    {
        *set_up = true;

        return;
    }

    // stop: the run ends, and its tests are not run
    if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_STOP)
    {
        _suite->stopped = true;

        return;
    }

    char* const text = d_internal_test_suite_hook_text(_suite,
                                                       "setup",
                                                       (module) ? "module"
                                                                : "block",
                                                       _name);

    if (module)
    {
        free(_suite->module_guard);
        _suite->module_guard = (text) ? text
                                      : d_internal_test_suite_strdup(
                                            _suite,
                                            "setup failed");
    }
    else
    {
        free(_suite->block_guard);
        _suite->block_guard = (text) ? text
                                     : d_internal_test_suite_strdup(
                                           _suite,
                                           "setup failed");
    }

    return;
}

/**
 * @brief Starts a node just opened: a module or block is told, then set up
 *        with the hooks set for it; a test begins.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _kind   D_INTERNAL_TEST_SUITE_KIND_*.
 * @param[in]     _index  the node.
 */
static
void
d_internal_test_suite_start_node(
    struct dj_test_suite* _suite,
    int                   _kind,
    size_t                _index
)
{
    // a module: its hooks are the ones set for the next module
    if (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
    {
        const fn_test_hook setup = _suite->next_setup;

        _suite->module_teardown = _suite->next_teardown;
        _suite->next_setup      = NULL;
        _suite->next_teardown   = NULL;
        d_internal_test_suite_fire_node(_suite,
                                        D_TEST_EVENT_MODULE_START,
                                        _index);
        d_internal_test_suite_setup(_suite,
                                    _kind,
                                    setup,
                                    _suite->nodes[_index].name);

        return;
    }

    // a block: its hooks are the pending ones
    if (_kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
    {
        _suite->block_hooks = _suite->pending;
        memset(&_suite->pending,
               0,
               sizeof(_suite->pending));
        d_internal_test_suite_fire_node(_suite,
                                        D_TEST_EVENT_MODULE_START,
                                        _index);
        d_internal_test_suite_setup(_suite,
                                    _kind,
                                    _suite->block_hooks.setup,
                                    _suite->nodes[_index].name);

        return;
    }

    d_internal_test_suite_begin_test(_suite,
                                     _index);

    return;
}

/**
 * @brief Gives a node's tags: those of the block or module it opens in,
 *        which a test inherits, joined to its row's own, which are taken.
 *
 * @warning Allocates.
 *
 * @param[in,out] _suite  the suite; its row's tags are taken.
 * @param[in]     _kind   the node's kind; its block and module are open.
 * @return its tags, the suite's to free; or `NULL` for none.
 */
static
char*
d_internal_test_suite_node_tags(
    struct dj_test_suite* _suite,
    int                   _kind
)
{
    const char* const row   = _suite->row_tags;
    const size_t      above = (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
                                  ? D_INTERNAL_TEST_SUITE_NONE
                            : ( (_kind == D_INTERNAL_TEST_SUITE_KIND_TEST) &&
                                (_suite->open_block !=
                                 D_INTERNAL_TEST_SUITE_NONE) )
                                  ? _suite->open_block
                                  : _suite->open_module;

    _suite->row_tags = NULL;

    return d_internal_test_suite_join(_suite,
                                      (above != D_INTERNAL_TEST_SUITE_NONE)
                                          ? _suite->nodes[above].tags
                                          : NULL,
                                      row);
}

/**
 * @brief Appends a node and makes it the open one of its kind.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _kind   D_INTERNAL_TEST_SUITE_KIND_*.
 * @param[in]     _name   the node's name; copied; `NULL` reads as "".
 * @param[in]     _descriptor  its descriptor; copied; may be `NULL`.
 * @return `true` if the node was appended, `false` otherwise.
 *
 * Opening a module closes the open block and test; opening a block closes
 * the open test. That is what keeps each test's checks contiguous. Each
 * close is told to the listeners, and runs its hooks, before the node
 * opens; then the node's start is told, and its setup or before_each runs.
 */
static
bool
d_internal_test_suite_open(
    struct dj_test_suite* _suite,
    int                   _kind,
    const char*           _name,
    const char*           _descriptor
)
{
    // parameter validation
    if (!_suite)
    {
        return false;
    }

    void* nodes = _suite->nodes;

    // make room for the node
    if (!d_internal_test_suite_reserve(_suite,
                                       &nodes,
                                       _suite->node_count,
                                       &_suite->node_capacity,
                                       sizeof(struct dj_test_suite_node)))
    {
        return false;
    }

    _suite->nodes = (struct dj_test_suite_node*)nodes;

    // whatever opens, the open test has ended; a block or module ends the
    // open block, and a module the open module
    d_internal_test_suite_close_test(_suite);

    if (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
    {
        d_internal_test_suite_close_module(_suite);
    }
    else if (_kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
    {
        d_internal_test_suite_close_block(_suite);
    }

    const size_t               index = _suite->node_count;
    struct dj_test_suite_node* node  = &_suite->nodes[index];

    memset(node,
           0,
           sizeof(*node));
    node->kind       = _kind;
    node->name       = d_internal_test_suite_strdup(_suite,
                                                    _name ? _name : "");
    node->descriptor = d_internal_test_suite_strdup(_suite,
                                                    _descriptor);

    node->tags       = d_internal_test_suite_node_tags(_suite,
                                                       _kind);

    // the name could not be copied
    if (!node->name)
    {
        return false;
    }

    // a module closes the open block and test; a block, the open test
    if (_kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
    {
        _suite->open_module = index;
        _suite->open_block  = D_INTERNAL_TEST_SUITE_NONE;
        _suite->open_test   = D_INTERNAL_TEST_SUITE_NONE;
    }
    else if (_kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
    {
        _suite->open_block = index;
        _suite->open_test  = D_INTERNAL_TEST_SUITE_NONE;
    }
    else
    {
        _suite->open_test = index;
    }

    _suite->open_last = index;
    _suite->node_count++;

    // the session starts with its first node, the probes' forced answers as
    // the run gives them (test_probe.h); a worker thread's test beside others
    // takes them as its parent gave them, the lists being the process's, and
    // a run of threads set them before its threads started
    if (!_suite->started)
    {
        _suite->started = true;

        if ( (!_suite->probes_set) &&
             (d_test_jobs_thread() != D_TEST_JOBS_BESIDE) )
        {
            (void)d_test_probes_configure(_suite->options.assume,
                                          _suite->options.deny,
                                          _suite->options.unknown_probe_fails);
        }

        d_internal_test_suite_fire(_suite,
                                   D_TEST_EVENT_SESSION_START,
                                   NULL);
    }

    d_internal_test_suite_start_node(_suite,
                                     _kind,
                                     index);

    return true;
}

/**
 * @brief Appends an empty record.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @return the record, zeroed, or `NULL` if the array could not grow.
 */
static
struct dj_test_suite_record*
d_internal_test_suite_append(
    struct dj_test_suite* _suite
)
{
    void* records = _suite->records;

    // make room for the record
    if (!d_internal_test_suite_reserve(_suite,
                                       &records,
                                       _suite->record_count,
                                       &_suite->record_capacity,
                                       sizeof(struct dj_test_suite_record)))
    {
        return NULL;
    }

    _suite->records = (struct dj_test_suite_record*)records;

    struct dj_test_suite_record* record =
        &_suite->records[_suite->record_count];

    memset(record,
           0,
           sizeof(*record));
    _suite->record_count++;

    return record;
}

/**
 * @brief Two texts as one, a space between them; either may be `NULL` or
 *        empty, and is then left out.
 *
 * @param[in,out] _suite  the suite, whose error flag a failure sets.
 * @param[in]     _a      the first.
 * @param[in]     _b      the second.
 * @return the text, malloc'd, or `NULL` for both empty or no memory.
 */
static
char*
d_internal_test_suite_join(
    struct dj_test_suite* _suite,
    const char*           _a,
    const char*           _b
)
{
    const size_t a     = (_a) ? strlen(_a) : 0u;
    const size_t b     = (_b) ? strlen(_b) : 0u;
    char*        joined = NULL;

    // nothing to join
    if ( (a == 0u) &&
         (b == 0u) )
    {
        return NULL;
    }

    joined = (char*)malloc(a + b + 2u);

    // no memory: the suite records the error
    if (!joined)
    {
        _suite->error = true;

        return NULL;
    }

    (void)snprintf(joined,
                   a + b + 2u,
                   "%s%s%s",
                   (a) ? _a : "",
                   ( (a) && (b) ) ? " " : "",
                   (b) ? _b : "");

    return joined;
}

/**
 * @brief Keeps a check for the report.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether it held.
 * @param[in]     _text     the expression or name; copied.
 * @param[in]     _message  copied; may be `NULL`.
 * @param[in]     _values   its values, copied and cut to the run's
 *                          value_width; may be `NULL`.
 * @param[in]     _file     copied; may be `NULL`.
 * @param[in]     _line     the source line.
 * @return the record, or `NULL` when there was no room for it.
 */
static
struct dj_test_suite_record*
d_internal_test_suite_keep(
    struct dj_test_suite*              _suite,
    bool                               _result,
    const char*                        _text,
    const char*                        _message,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    struct dj_test_suite_record* record = d_internal_test_suite_append(_suite);

    // no room for the check: the suite records the error
    if (!record)
    {
        return NULL;
    }

    record->node    = _suite->open_test;
    record->result  = _result;
    record->text    = d_internal_test_suite_strdup(_suite,
                                                   _text ? _text : "");
    record->message = d_internal_test_suite_strdup(_suite,
                                                   _message);
    record->file    = d_internal_test_suite_strdup(_suite,
                                                   _file);
    record->line    = _line;

    // its values, when it kept them; losing them loses no verdict
    if (_values)
    {
        record->values = d_internal_test_values_copy(
                             _values,
                             _suite->options.value_width);

        if (!record->values)
        {
            _suite->error = true;
        }
    }

    return record;
}

/**
 * @brief Keeps a note against the node opened last.
 *
 * @param[in,out] _suite  the suite; a node is open.
 * @param[in]     _text   the note, malloc'd; the suite takes it, kept or not.
 * @return `true` if kept, `false` if the array could not grow.
 */
static
bool
d_internal_test_suite_keep_note(
    struct dj_test_suite* _suite,
    char*                 _text
)
{
    struct dj_test_suite_record* record = d_internal_test_suite_append(_suite);

    // no room for the note: its text is freed
    if (!record)
    {
        free(_text);

        return false;
    }

    record->node   = _suite->open_last;
    record->note   = true;
    record->result = true;
    record->text   = _text;

    return true;
}

// dj_test_suite_writer
//   struct: a note being written: a string that grows as text is put on it.
struct dj_test_suite_writer
{
    char*  text;      // malloc'd and NUL-terminated once anything is put
    size_t length;    // its length
    size_t capacity;  // the bytes allocated
    bool   failed;    // an allocation failed, and the text is lost
};

/**
 * @brief Puts bytes on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  how many.
 *
 * Doubles the capacity as needed, through d_ckd_*; once an allocation has
 * failed, the note puts nothing more, and the caller finds it failed.
 */
static
void
d_internal_test_suite_put(
    struct dj_test_suite_writer* _writer,
    const char*                  _bytes,
    size_t                       _length
)
{
    size_t needed = 0;

    // a failed note stays failed; the bytes and a NUL must be representable
    if ( (_writer->failed)     ||
         (d_ckd_add(&needed,
                    _writer->length,
                    _length))  ||
         (d_ckd_add(&needed,
                    needed,
                    (size_t)1)) )
    {
        _writer->failed = true;

        return;
    }

    size_t capacity = (_writer->capacity != 0) ? _writer->capacity : 128;

    // double until the bytes fit; a doubling that overflows fails
    while (capacity < needed)
    {
        // the doubling must be representable
        if (d_ckd_mul(&capacity,
                      capacity,
                      (size_t)2))
        {
            _writer->failed = true;

            return;
        }
    }

    // grow, when the bytes do not fit already
    if (capacity != _writer->capacity)
    {
        char* const grown = (char*)realloc(_writer->text,
                                           capacity);

        // realloc failed: the note is lost
        if (!grown)
        {
            _writer->failed = true;

            return;
        }

        _writer->text     = grown;
        _writer->capacity = capacity;
    }

    memcpy(_writer->text + _writer->length,
           _bytes,
           _length);
    _writer->length               += _length;
    _writer->text[_writer->length] = '\0';

    return;
}

/**
 * @brief Puts a string on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _text    the string; `NULL` puts nothing.
 */
static
void
d_internal_test_suite_puts(
    struct dj_test_suite_writer* _writer,
    const char*                  _text
)
{
    // a NULL string puts nothing
    if (_text)
    {
        d_internal_test_suite_put(_writer,
                                  _text,
                                  strlen(_text));
    }

    return;
}

/**
 * @brief Puts a count, in decimal, on the end of a note being written.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _count   the count.
 */
static
void
d_internal_test_suite_put_count(
    struct dj_test_suite_writer* _writer,
    size_t                       _count
)
{
    char digits[24] = {0};

    snprintf(digits,
             sizeof(digits),
             "%lu",
             (unsigned long)_count);
    d_internal_test_suite_puts(_writer,
                               digits);

    return;
}

/**
 * @brief Puts bytes on a note between quotes, escaped so that what is shown
 *        can be read back as exactly those bytes.
 *
 * @param[in,out] _writer  the note.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _start   the first byte shown.
 * @param[in]     _end     one past the last byte shown.
 * @param[in]     _length  how many bytes there are in all; "..." follows the
 *                         closing quote when _end falls short of it, and
 *                         precedes the opening quote when _start is not 0.
 *
 * A tab is \t, a CR \r, any other control byte \xNN, a quote \" and a
 * backslash \\; every other byte is itself, a UTF-8 sequence included.
 */
static
void
d_internal_test_suite_put_quoted(
    struct dj_test_suite_writer* _writer,
    const char*                  _bytes,
    size_t                       _start,
    size_t                       _end,
    size_t                       _length
)
{
    // a front that was cut
    if (_start > 0)
    {
        d_internal_test_suite_puts(_writer,
                                   "...");
    }

    d_internal_test_suite_puts(_writer,
                               "\"");

    // each byte shown, escaped where it would read as something else
    for (size_t i = _start; i < _end; i++)
    {
        const unsigned char byte      = (unsigned char)_bytes[i];
        char                escape[8] = {0};

        // the named escapes, then the other control bytes, then the byte
        if (byte == '\t')
        {
            d_internal_test_suite_puts(_writer,
                                       "\\t");
        }
        else if (byte == '\r')
        {
            d_internal_test_suite_puts(_writer,
                                       "\\r");
        }
        else if ( (byte == '"') ||
                  (byte == '\\') )
        {
            escape[0] = '\\';
            escape[1] = (char)byte;
            d_internal_test_suite_puts(_writer,
                                       escape);
        }
        else if ( (byte < 0x20) ||
                  (byte == 0x7f) )
        {
            snprintf(escape,
                     sizeof(escape),
                     "\\x%02x",
                     (unsigned int)byte);
            d_internal_test_suite_puts(_writer,
                                       escape);
        }
        else
        {
            d_internal_test_suite_put(_writer,
                                      &_bytes[i],
                                      1);
        }
    }

    d_internal_test_suite_puts(_writer,
                               "\"");

    // an end that was cut
    if (_end < _length)
    {
        d_internal_test_suite_puts(_writer,
                                   "...");
    }

    return;
}

// dj_test_suite_out
//   struct: where a report is being written: the ostream when one is set,
// else the C stream; with neither, nowhere. A file the run opened for its
// output is kept to be closed.
struct dj_test_suite_out
{
    struct dj_ostream* ostream;    // wins when set
    FILE*              file;       // written when there is no ostream
    FILE*              opened;     // the output file the run opened; or NULL
    const char*        named;      // the name it opened it by; or NULL
    bool               color;      // verdicts and the result in colour
    bool               timing;     // times printed
    int                time_unit;  // D_TEST_SUITE_TIME_*
    uint64_t           now_ns;     // the report's moment, for an open test
};

/**
 * @brief Opens a file with the C library, as every platform allows it.
 *
 * @param[in] _path  the file.
 * @param[in] _mode  an fopen mode.
 * @return the stream, or `NULL` with errno set.
 *
 * Microsoft's runtime is given fopen_s, which returns the errno fopen would
 * have set: it deprecates fopen (C4996), which /sdl makes an error.
 */
static
FILE*
d_internal_test_suite_fopen(
    const char* _path,
    const char* _mode
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    FILE*         file   = NULL;
    const errno_t opened = fopen_s(&file,
                                   _path,
                                   _mode);

    // fopen_s answers with the reason, which errno is given
    if (opened != 0)
    {
        errno = opened;

        return NULL;
    }

    return file;
#else
    return fopen(_path,
                 _mode);
#endif  // D_ENV_COMPILER_MSVC_FAMILY
}

/**
 * @brief The system's text for an errno value.
 *
 * @param[in]  _error   the value.
 * @param[out] _reason  receives the text, cut to its room.
 * @param[in]  _size    the room, at least 1.
 * @return _reason.
 *
 * Microsoft's runtime is given strerror_s, which writes the same text: it
 * deprecates strerror (C4996), which /sdl makes an error.
 */
static
const char*
d_internal_test_suite_reason(
    int    _error,
    char*  _reason,
    size_t _size
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    (void)strerror_s(_reason,
                     _size,
                     _error);
#else
    const char* const text = strerror(_error);

    snprintf(_reason,
             _size,
             "%s",
             (text) ? text : "");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

    return _reason;
}

/**
 * @brief Finds where a report goes, opening the output file when the options
 *        name one.
 *
 * @param[out] _out      the destination.
 * @param[in]  _options  the options.
 * @return `true`, or `false` when the output file could not be opened, with
 *         errno set; the destination is then nowhere.
 *
 * The first of these that is set wins: the output, by name; the ostream; the
 * stream; and the console stream (D_CFG_TEST_OUTPUT_STREAM). Whether the
 * report is in colour is settled here, by the options and the destination.
 */
static
bool
d_internal_test_suite_out_open(
    struct dj_test_suite_out*           _out,
    const struct dj_test_suite_options* _options
)
{
    _out->ostream   = NULL;
    _out->file      = NULL;
    _out->opened    = NULL;
    _out->named     = NULL;
    _out->color     = false;
    _out->timing    = _options->timing;
    _out->time_unit = _options->time_unit;
    _out->now_ns    = 0;

    // an output by name: nowhere, or a file the run opens, in binary mode,
    // so each line ends "\n" on Windows too
    if (_options->output)
    {
        // no report at all
        if (strcmp(_options->output,
                   D_TEST_SUITE_OUTPUT_NONE) == 0)
        {
            return true;
        }

        _out->opened = d_internal_test_suite_fopen(_options->output,
                                                   "wb");
        _out->file   = _out->opened;
        _out->named  = _options->output;
        _out->color  = ( (_out->opened) &&
                         (d_test_suite_color_on(_options->color,
                                                _out->opened,
                                                NULL)) );

        return (_out->opened != NULL);
    }

    // the ostream wins over the stream; the stream over the console
    if (_options->ostream)
    {
        _out->ostream = _options->ostream;
    }
    else
    {
        _out->file = (_options->stream) ? _options->stream
                                        : D_INTERNAL_TEST_SUITE_CONSOLE;
    }

    _out->color = d_test_suite_color_on(_options->color,
                                        _out->file,
                                        _out->ostream);

    return true;
}

/**
 * @brief Flushes a report's destination, and closes the file the run opened.
 *
 * @param[in,out] _out  the destination; nowhere afterwards.
 */
static
void
d_internal_test_suite_out_close(
    struct dj_test_suite_out* _out
)
{
    // the stream's buffered bytes reach their destination
    if (_out->ostream)
    {
        (void)d_ostream_flush(_out->ostream);
    }

    // a file the run opened is closed; any other is flushed and left open
    if (_out->opened)
    {
        fclose(_out->opened);
    }
    else if (_out->file)
    {
        fflush(_out->file);
    }

    _out->ostream = NULL;
    _out->file    = NULL;
    _out->opened  = NULL;
    _out->color   = false;

    return;
}

/**
 * @brief Writes bytes to a report's destination.
 *
 * @param[in] _out     the destination.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 */
static
void
d_internal_test_suite_out_write(
    const struct dj_test_suite_out* _out,
    const char*                     _bytes,
    size_t                          _length
)
{
    // nothing to write
    if (_length == 0)
    {
        return;
    }

    // the ostream, the file, or nowhere
    if (_out->ostream)
    {
        (void)d_ostream_write(_out->ostream,
                              _bytes,
                              _length);
    }
    else if (_out->file)
    {
        (void)fwrite(_bytes,
                     1,
                     _length,
                     _out->file);
    }

    return;
}

/**
 * @brief Writes a string to a report's destination.
 *
 * @param[in] _out   the destination.
 * @param[in] _text  the string; `NULL` writes nothing.
 */
static
void
d_internal_test_suite_out_puts(
    const struct dj_test_suite_out* _out,
    const char*                     _text
)
{
    // a NULL string writes nothing
    if (_text)
    {
        d_internal_test_suite_out_write(_out,
                                        _text,
                                        strlen(_text));
    }

    return;
}

/**
 * @brief Writes one character to a report's destination.
 *
 * @param[in] _out        the destination.
 * @param[in] _character  the character.
 */
static
void
d_internal_test_suite_out_putc(
    const struct dj_test_suite_out* _out,
    char                            _character
)
{
    d_internal_test_suite_out_write(_out,
                                    &_character,
                                    1);

    return;
}

// forward declarations
/**
 * @brief Writes printf-formatted text to a report's destination.
 *
 * @param[in] _out     the destination.
 * @param[in] _format  a printf format.
 * @param[in] ...      its arguments.
 */
static
void
d_internal_test_suite_out_printf(
    const struct dj_test_suite_out* _out,
    const char*                     _format,
    ...
) D_FORMAT_PRINTF(2, 3);

/*
d_internal_test_suite_out_printf
  Declared first so the format attribute checks every call; a destination
with neither an ostream nor a file takes nothing.
*/
static
void
d_internal_test_suite_out_printf(
    const struct dj_test_suite_out* _out,
    const char*                     _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    // the ostream, the file, or nowhere
    if (_out->ostream)
    {
        (void)d_ostream_vprintf(_out->ostream,
                                _format,
                                args);
    }
    else if (_out->file)
    {
        (void)vfprintf(_out->file,
                       _format,
                       args);
    }

    va_end(args);

    return;
}


//==============================================================================
// 2.  LIFETIME AND OPTIONS
//==============================================================================

/*
d_test_suite_new
  Every open index starts at NONE, so a check made before any test is open is
caught by d_test_suite_check rather than written to a node that is not there.
*/
struct dj_test_suite*
d_test_suite_new(void)
{
    struct dj_test_suite* suite = malloc(sizeof(*suite));

    // allocation failed
    if (!suite)
    {
        return NULL;
    }

    memset(suite,
           0,
           sizeof(*suite));
    d_test_suite_options_init(&suite->options);
    d_test_progress_begin(&suite->progress,
                          &suite->options);

    suite->open_module = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_block  = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_test   = D_INTERNAL_TEST_SUITE_NONE;
    suite->open_last   = D_INTERNAL_TEST_SUITE_NONE;
    suite->block_last  = D_INTERNAL_TEST_SUITE_NONE;
    suite->module_last = D_INTERNAL_TEST_SUITE_NONE;
    suite->row_case    = D_INTERNAL_TEST_SUITE_NONE;

    // the run's scope, which a setup's changes last for (test_scope.h)
    suite->scope       = d_test_scope_open();

    return suite;
}

/*
d_test_suite_free
  Strings first, then the two arrays, then the suite: every string is owned by
exactly one node or record.
*/
void
d_test_suite_free(
    struct dj_test_suite* _suite
)
{
    // parameter validation
    if (!_suite)
    {
        return;
    }

    // every node's strings
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        free(_suite->nodes[i].name);
        free(_suite->nodes[i].descriptor);
        free(_suite->nodes[i].skip_reason);
        free(_suite->nodes[i].xfail_reason);
        free(_suite->nodes[i].tags);
    }

    // every record's strings
    for (size_t i = 0; i < _suite->record_count; i++)
    {
        free(_suite->records[i].text);
        free(_suite->records[i].message);
        free(_suite->records[i].file);
        free(_suite->records[i].values);
    }

    free(_suite->nodes);
    free(_suite->records);
    free(_suite->listeners);
    free(_suite->block_guard);
    free(_suite->module_guard);
    d_test_junit_free((struct dj_test_junit*)_suite->junit);
    d_test_stream_free((struct dj_test_stream*)_suite->streams[0]);
    d_test_stream_free((struct dj_test_stream*)_suite->streams[1]);
    d_internal_test_suite_unwatch(_suite);

    // the run's scope, and any of its tests' left open, closed
    (void)d_test_scope_close(_suite->scope,
                             false,
                             _suite->options.keep_temp);

    // a spec run in progress must not reach a freed suite
    if (dj_internal_test_suite_current == _suite)
    {
        dj_internal_test_suite_current = NULL;
    }

    free(_suite);

    return;
}

/*
d_test_suite_options_init
  Each option is its knob (cfg_test_suite.h). The table is on by default
because the C++ entry points print it too: the two faces' consoles then read
alike.
*/
void
d_test_suite_options_init(
    struct dj_test_suite_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->show            = D_INTERNAL_TEST_SUITE_SHOW;
    _options->table           = (D_INTERNAL_TEST_SUITE_TABLE != 0);
    _options->color           = D_INTERNAL_TEST_SUITE_COLOR;
    _options->stream          = NULL;
    _options->filter          = NULL;
    _options->ostream         = NULL;
    _options->output          = NULL;
    _options->timing          = (D_INTERNAL_TEST_SUITE_TIMING != 0);
    _options->time_unit       = D_INTERNAL_TEST_SUITE_TIME_UNIT;
    _options->stop_on_failure = (D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE != 0);
    _options->max_failures    = (size_t)D_INTERNAL_TEST_SUITE_MAX_FAILURES;
    _options->repeat          = (size_t)D_INTERNAL_TEST_SUITE_REPEAT;
    _options->repeat_until    = D_INTERNAL_TEST_SUITE_REPEAT_UNTIL;
    _options->update          = (D_INTERNAL_TEST_SUITE_UPDATE != 0);
    _options->timeout_ms      =
        (unsigned long)D_INTERNAL_TEST_SUITE_TIMEOUT_MS;
    _options->timeout_mode    = D_INTERNAL_TEST_SUITE_TIMEOUT_MODE;
    _options->listeners       = true;
    _options->hook_failure    = D_INTERNAL_TEST_SUITE_HOOK_FAILURE;
    _options->paused_tests    = D_INTERNAL_TEST_SUITE_PAUSED_TESTS;
    _options->array_diffs     = (size_t)D_INTERNAL_TEST_SUITE_ARRAY_DIFFS;
    _options->report_junit    = NULL;
    _options->document        = (int)D_DOC_FORMAT_TEXT;
    _options->split           = D_TEST_SUITE_SPLIT_WHOLE_RUN;
    _options->output_file     = NULL;
    _options->break_on        = D_INTERNAL_TEST_SUITE_BREAK;
    _options->keep_temp       = D_INTERNAL_TEST_SUITE_KEEP_TEMP;
    _options->leak_check      = (D_INTERNAL_TEST_SUITE_LEAK_CHECK != 0);
    _options->list            = false;
    _options->shuffle         = (D_INTERNAL_TEST_SUITE_SHUFFLE != 0);
    _options->seed            = (uint32_t)D_INTERNAL_TEST_SUITE_SEED;
    _options->report_tap      = NULL;
    _options->report_json     = NULL;
    _options->state           = NULL;
    _options->rerun_failed    = false;
    _options->failed_first    = (D_INTERNAL_TEST_SUITE_FAILED_FIRST != 0);
    _options->value_width     = (size_t)D_INTERNAL_TEST_SUITE_VALUE_WIDTH;
    _options->value_format    = NULL;
    _options->value_context   = NULL;
    _options->xpass_fails     = (D_INTERNAL_TEST_SUITE_XPASS_FAILS != 0);
    _options->each            = D_INTERNAL_TEST_SUITE_EACH;
    _options->snapshot        = D_INTERNAL_TEST_SUITE_SNAPSHOT;
    _options->snapshot_path   = D_CFG_TEST_SNAPSHOT_PATH;
    _options->snapshot_redact = D_CFG_TEST_SNAPSHOT_REDACT;
    _options->retries         = (size_t)D_INTERNAL_TEST_SUITE_RETRIES;
    _options->flaky_fails     = (D_INTERNAL_TEST_SUITE_FLAKY_FAILS != 0);
    _options->quarantine      = D_CFG_TEST_QUARANTINE;

    // the probes' forced answers, and what asking an unknown one does
    _options->assume              = D_CFG_TEST_ASSUME;
    _options->deny                = D_CFG_TEST_DENY;
    _options->unknown_probe_fails =
        (D_INTERNAL_TEST_SUITE_UNKNOWN_PROBE_FAILS != 0);
    _options->list_probes         = false;

    // how many tests run at a time, how, how told, and in what order
    // (test_jobs.h)
    _options->jobs        = (size_t)D_INTERNAL_TEST_SUITE_JOBS;
    _options->jobs_mode   = D_INTERNAL_TEST_SUITE_JOBS_MODE;
    _options->jobs_report = D_INTERNAL_TEST_SUITE_JOBS_REPORT;
    _options->jobs_order  = D_INTERNAL_TEST_SUITE_JOBS_ORDER;

    // the developer loop: progress, the slowest tests, focus and a watch
    _options->progress          = D_INTERNAL_TEST_SUITE_PROGRESS;
    _options->durations         = (size_t)D_INTERNAL_TEST_SUITE_DURATIONS;
    _options->focus_fails       = (D_INTERNAL_TEST_SUITE_FOCUS_FAILS != 0);
    _options->watch             = (D_INTERNAL_TEST_SUITE_WATCH != 0);
    _options->watch_paths       = D_CFG_TEST_WATCH_PATHS;
    _options->watch_run         = D_CFG_TEST_WATCH_RUN;
    _options->watch_interval_ms =
        (unsigned long)D_INTERNAL_TEST_SUITE_WATCH_INTERVAL;

    return;
}

/**
 * @brief Prints a runner's synopsis, the flags it takes in brackets.
 *
 * @param[in] _out      where to print it.
 * @param[in] _program  the program's name; may be `NULL`.
 */
static
void
d_internal_test_suite_synopsis(
    const struct dj_test_suite_out* _out,
    const char*                     _program
)
{
    d_internal_test_suite_out_printf(
        _out,
        "usage: %s [--failures | --tests | --checks] [--no-table]\n"
        "          [--filter=LIST] [--output=WHERE] [--color=WHEN]\n"
        "          [--timing] [--time-unit=UNIT] [--stop-on-failure]\n"
        "          [--max-failures=N] [--repeat=N] [--repeat-until=WHEN]\n"
        "          [--update] [--timeout-ms=N] [--timeout-mode=MODE]\n"
        "          [--no-listeners] [--hook-failure=WHAT]\n"
        "          [--paused-tests=WHAT] [--array-diffs=N]\n"
        "          [--report-junit=PATH] [--report-tap=PATH]\n"
        "          [--report-json=PATH] [--document=FORMAT]\n"
        "          [--split=HOW] [--output-file=PATH] [--list]\n"
        "          [--shuffle] [--seed=N] [--state=PATH]\n"
        "          [--rerun-failed] [--failed-first]\n"
        "          [--value-width=N] [--xpass=WHAT] [--each=HOW]\n"
        "          [--snapshot=MODE] [--snapshot-path=TEMPLATE]\n"
        "          [--snapshot-redact=RULES] [--retries=N]\n"
        "          [--flaky=WHAT] [--quarantine=LIST] [--assume=LIST]\n"
        "          [--deny=LIST] [--unknown-probe=WHAT] [--list-probes]\n"
        "          [--jobs=N] [--jobs-mode=MODE] [--jobs-report=HOW]\n"
        "          [--jobs-order=HOW] [--progress=HOW] [--durations=N]\n"
        "          [--focus | --no-focus] [--watch[=PATHS]]\n"
        "          [--watch-run=CMD] [--watch-interval=MS] [--help]\n",
        (_program) ? _program : "tests");

    return;
}

/**
 * @brief Prints the flags of a run's probes (test_probe.h), the end of a
 *        runner's usage.
 *
 * @param[in] _out  where to print them.
 */
static
void
d_internal_test_suite_usage_probes(
    const struct dj_test_suite_out* _out
)
{
    d_internal_test_suite_out_puts(
        _out,
        "  --assume=LIST       probes held to hold, names separated by\n"
        "                      commas, a name no probe has among them\n"
        "  --deny=LIST         probes held not to hold; it wins where\n"
        "                      --assume names one too\n"
        "  --unknown-probe=W   unsupported (the default) or fail: what a\n"
        "                      test that asks for an unknown probe is\n"
        "  --list-probes       print every probe's answer and why, and\n"
        "                      run no test\n"
        "  --jobs=N            run N spec tests at a time, 1 (the\n"
        "                      default) to 256, or auto for the cores\n"
        "  --jobs-mode=MODE    auto (the default), pool (worker\n"
        "                      processes), child (one for each test) or\n"
        "                      thread\n"
        "  --jobs-report=HOW   ordered (the default), the run's order, or\n"
        "                      ended, as each test ends\n"
        "  --jobs-order=HOW    longest (the default) first by --state's\n"
        "                      times, or run, the run's order\n");

    return;
}

/**
 * @brief Prints the flags of the developer loop (3.17), after the probes'.
 *
 * @param[in] _out  where to print them.
 */
static
void
d_internal_test_suite_usage_loop(
    const struct dj_test_suite_out* _out
)
{
    d_internal_test_suite_out_puts(
        _out,
        "  --progress=HOW      none (the default) or dots: a mark as each\n"
        "                      test ends, then the report\n"
        "  --durations=N       list the N slowest tests after the report,\n"
        "                      0 (the default) to 1000; it times the run\n"
        "  --no-focus          forbid focus: a run with a test tagged\n"
        "                      focus runs every test and fails; --focus\n"
        "                      runs the focused tests alone (the default)\n"
        "  --watch[=PATHS]     once reported, wait for a change to the\n"
        "                      program's own file, or to PATHS, separated\n"
        "                      by commas, and run again, failures first;\n"
        "                      --no-watch turns it off\n"
        "  --watch-run=CMD     run CMD after a change, say the build, and\n"
        "                      the program again only when it succeeds\n"
        "  --watch-interval=MS how often a watch looks, 10 to 60000\n"
        "                      milliseconds; 500 by default\n");

    return;
}

/**
 * @brief Prints a runner's usage: its synopsis, then each flag.
 *
 * @param[in] _out      where to print it.
 * @param[in] _program  the program's name; may be `NULL`.
 */
static
void
d_internal_test_suite_usage(
    const struct dj_test_suite_out* _out,
    const char*                     _program
)
{
    d_internal_test_suite_synopsis(_out,
                                   _program);

    // the flags, in two pieces, each within C99's 4095 characters
    d_internal_test_suite_out_puts(
        _out,
        "  --failures          list only failing and skipped tests\n"
        "  --tests             list every test (the default)\n"
        "  --checks            list every check as well\n"
        "  --no-table          leave out each module's results table\n"
        "  --filter=LIST       run only the tests the patterns pick, each\n"
        "                      a part of a test's module/block/test path\n"
        "                      or, with * or ?, a glob over all of it,\n"
        "                      or tag:NAME for the tests with a tag;\n"
        "                      commas between them, and - before one to\n"
        "                      leave out what it matches\n"
        "  --list              name the tests a run would run, a path a\n"
        "                      line, and run none\n"
        "  --shuffle           run modules, blocks and tests in a shuffled\n"
        "                      order, naming its seed; --no-shuffle turns\n"
        "                      it off\n"
        "  --seed=N            a shuffled run's seed, 1 to 4294967295, or\n"
        "                      0 (the default) for one from the clock\n"
        "  --state=PATH        keep each test's last result and time in\n"
        "                      that file, read as the run starts\n"
        "  --rerun-failed      run only the tests the state file says\n"
        "                      failed, or every test when none did\n"
        "  --failed-first      run the tests the state file says failed\n"
        "                      first; --no-failed-first and\n"
        "                      --no-rerun-failed turn them off\n"
        "  --value-width=N     how much of a check's value is shown, 12\n"
        "                      to 65535 (72 by default), or 0 for all\n"
        "  --xpass=WHAT        fail (the default) or pass: what a test\n"
        "                      expected to fail that passes does\n"
        "  --each=HOW          tests (the default), each case of a table\n"
        "                      a test of its own, or loop, every case in\n"
        "                      one test, its failed checks labelled\n"
        "  --snapshot=MODE     check (the default), new, pending or\n"
        "                      rewrite: what a missing or differing\n"
        "                      snapshot does\n"
        "  --snapshot-path=T   a snapshot's path, from {dir}, {file},\n"
        "                      {module}, {block}, {test} and {name}\n"
        "  --snapshot-redact=R rules a snapshot is redacted by,\n"
        "                      PATTERN=REPLACEMENT separated by ';'\n"
        "  --retries=N         run a failing test again, up to N times\n"
        "                      (0 to 100); one that then passes is flaky\n"
        "  --flaky=WHAT        pass (the default) or fail: what a flaky\n"
        "                      test does to the run\n"
        "  --quarantine=LIST   the tests whose failures do not fail the\n"
        "                      run, patterns as --filter's\n"
        "  --output=WHERE      write the report to stdout (the default),\n"
        "                      stderr, none (no report) or a file's path\n"
        "  --color=WHEN        auto (on a terminal, the default), always\n"
        "                      or never\n"
        "  --timing            time each test, each block and the run\n"
        "  --time-unit=UNIT    ns, us, ms, s or auto (the default)\n"
        "  --stop-on-failure   end the run at the first failing test\n"
        "  --max-failures=N    end it once N tests have failed\n"
        "  --repeat=N          run every test N times, from 1 to 1000000\n"
        "  --repeat-until=WHEN all (the default) or failure\n"
        "  --update            rewrite each expected text read from a file\n"
        "                      that differs, and fail the run to say so\n"
        "  --timeout-ms=N      a test's time limit, 0 (none) to 86400000\n"
        "  --timeout-mode=MODE after (the default), watchdog or isolate,\n"
        "                      where the build has them\n"
        "  --no-listeners      keep the run's listeners quiet\n"
        "  --hook-failure=WHAT skip (the default), fail or stop: what a\n"
        "                      failed setup does to the tests it guards\n"
        "  --paused-tests=WHAT report (the default) or omit\n"
        "  --array-diffs=N     differences an arrays-equal failure lists,\n"
        "                      1 to 64\n");
    d_internal_test_suite_out_puts(
        _out,
        "  --report-junit=PATH write a JUnit report there, or - for stdout\n"
        "  --report-tap=PATH   stream the tests as TAP there, or - for\n"
        "                      stdout\n"
        "  --report-json=PATH  stream the run's events as JSON lines there,\n"
        "                      or - for stdout\n"
        "  --break[=WHEN]      stop in a debugger at a failing check: never\n"
        "                      (the default), attached (the bare flag)\n"
        "                      or always\n"
        "  --keep-temp=WHEN    keep a test's temporary directory: never\n"
        "                      (the default), failed or always\n"
        "  --leak-check        fail a test that leaks memory, under\n"
        "                      valgrind or LeakSanitizer; --no-leak-check\n"
        "                      turns it off\n"
        "  --document=FORMAT   a report builder's document: text (the\n"
        "                      default, none), pdf, html, markdown, tex,\n"
        "                      wiki or xml; a builder writes PDF\n"
        "  --split=HOW         whole-run (the default) or per-module\n"
        "  --output-file=PATH  the document's path, or its container's\n");
    d_internal_test_suite_usage_probes(_out);
    d_internal_test_suite_usage_loop(_out);

    return;
}

/**
 * @brief Where a runner's usage goes: where its report would, when that is a
 *        stream; otherwise the console stream given.
 *
 * @param[out] _out      the destination.
 * @param[in]  _options  the options.
 * @param[in]  _console  stdout for the usage asked for, stderr for an error.
 *
 * A named output is not opened for the usage, which is not a report.
 */
static
void
d_internal_test_suite_usage_out(
    struct dj_test_suite_out*           _out,
    const struct dj_test_suite_options* _options,
    FILE*                               _console
)
{
    _out->ostream = (_options->output) ? NULL : _options->ostream;
    _out->file    = ( (!_options->output) &&
                      (_options->stream) ) ? _options->stream : _console;
    _out->opened  = NULL;

    return;
}

/**
 * @brief Reads one `--output=WHERE` into options.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _where    the text after the '='; points into argv.
 * @return `true`, or `false` when WHERE is empty.
 *
 * The command line overrides what the program set: stdout and stderr become
 * the stream, with no ostream and no output; anything else is the output, by
 * name.
 */
static
bool
d_internal_test_suite_parse_output(
    struct dj_test_suite_options* _options,
    const char*                   _where
)
{
    // an empty destination names nothing
    if (_where[0] == '\0')
    {
        return false;
    }

    _options->ostream = NULL;
    _options->output  = NULL;

    // a console stream, or a destination by name
    if (strcmp(_where,
               "stdout") == 0)
    {
        _options->stream = stdout;
    }
    else if (strcmp(_where,
                    "stderr") == 0)
    {
        _options->stream = stderr;
    }
    else
    {
        _options->output = _where;
    }

    return true;
}

/**
 * @brief Reads a count from a command line value.
 *
 * @param[in]  _text  the digits.
 * @param[in]  _low   the least count allowed.
 * @param[in]  _high  the most.
 * @param[out] _out   receives the count.
 * @return `true`, or `false` for an empty value, a character that is not a
 *         digit, or a count outside [_low, _high].
 */
static
bool
d_internal_test_suite_parse_count(
    const char* _text,
    size_t      _low,
    size_t      _high,
    size_t*     _out
)
{
    size_t count = 0;

    // an empty value is no count
    if (_text[0] == '\0')
    {
        return false;
    }

    // each digit, refusing anything else and any count past the most
    for (const char* c = _text; *c != '\0'; c++)
    {
        if ( (*c < '0') ||
             (*c > '9') )
        {
            return false;
        }

        count = (count * 10) + (size_t)(*c - '0');

        if (count > _high)
        {
            return false;
        }
    }

    // a count below the least
    if (count < _low)
    {
        return false;
    }

    *_out = count;

    return true;
}

/**
 * @brief Finds a word in a list, for a command line value.
 *
 * @param[in]  _text   the value.
 * @param[in]  _words  the words, a `NULL` last; a word's index is its value.
 * @param[out] _out    receives the index.
 * @return `true` when the value is one of the words.
 */
static
bool
d_internal_test_suite_parse_word(
    const char*        _text,
    const char* const* _words,
    int*               _out
)
{
    // each word in turn
    for (int i = 0; _words[i]; i++)
    {
        if (strcmp(_text,
                   _words[i]) == 0)
        {
            *_out = i;

            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a time limit's mode is built here.
 *
 * @param[in] _mode  D_TEST_SUITE_TIMEOUT_*.
 * @return `true` for after, and for the watchdog and isolation where built.
 */
static
bool
d_internal_test_suite_mode_built(
    int _mode
)
{
    return ( (_mode == D_TEST_SUITE_TIMEOUT_AFTER)  ||
             ( (_mode == D_TEST_SUITE_TIMEOUT_WATCHDOG) &&
               (D_TEST_SUITE_HAS_WATCHDOG) )        ||
             ( (_mode == D_TEST_SUITE_TIMEOUT_ISOLATE) &&
               (D_TEST_SUITE_HAS_ISOLATE) ) );
}

/**
 * @brief Reads one of the run's time-limit settings: the limit, and its mode,
 *        which must be one the build has got.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_limit_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the modes, in their constants' order
    static const char* const modes[] = { "after", "watchdog", "isolate",
                                         NULL };

    // a mode the build has not got is refused by its own name, by
    // d_internal_test_suite_refuse
    if (strncmp(_arg,
                "--timeout-mode=",
                15) == 0)
    {
        int mode = 0;

        // a word, and a mode built
        if ( (!d_internal_test_suite_parse_word(_arg + 15,
                                                modes,
                                                &mode)) ||
             (!d_internal_test_suite_mode_built(mode)) )
        {
            return 0;
        }

        _options->timeout_mode = mode;

        return 1;
    }

    if (strncmp(_arg,
                "--timeout-ms=",
                13) == 0)
    {
        size_t limit = 0;

        // a count in range
        if (!d_internal_test_suite_parse_count(_arg + 13,
                                               0,
                                               (size_t)86400000,
                                               &limit))
        {
            return 0;
        }

        _options->timeout_ms = (unsigned long)limit;

        return 1;
    }

    return -1;
}

/**
 * @brief Reads one of the reports a run writes beside its own: the JUnit
 *        report and the TAP and JSON streams, each a path or "-".
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting, with a path, and -1 for
 *         any other.
 */
static
int
d_internal_test_suite_parse_report_path(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    static const char* const flags[3] = { "--report-junit=",
                                          "--report-tap=",
                                          "--report-json=" };
    const char**             slots[3] = { &_options->report_junit,
                                          &_options->report_tap,
                                          &_options->report_json };

    // each flag, which needs a path
    for (size_t i = 0; i < 3u; i++)
    {
        const size_t length = strlen(flags[i]);

        if ( (strncmp(_arg,
                      flags[i],
                      length) == 0) &&
             (_arg[length] != '\0') )
        {
            *slots[i] = _arg + length;

            return 1;
        }
    }

    return -1;
}

/**
 * @brief Reads one of the settings for which tests a run takes and in what
 *        order: --list, --shuffle and --no-shuffle, and --seed=N.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad seed, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_order_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    unsigned long long seed = 0;

    // a list, and no run
    if (strcmp(_arg,
               "--list") == 0)
    {
        _options->list = true;

        return 1;
    }

    // shuffled, or as written
    if ( (strcmp(_arg,
                 "--shuffle") == 0) ||
         (strcmp(_arg,
                 "--no-shuffle") == 0) )
    {
        _options->shuffle = (_arg[2] == 's');

        return 1;
    }

    // any other argument
    if (strncmp(_arg,
                "--seed=",
                7) != 0)
    {
        return -1;
    }

    // the seed's digits, up to 4294967295
    for (const char* c = _arg + 7; *c != '\0'; c++)
    {
        if ( (*c < '0') ||
             (*c > '9') )
        {
            return 0;
        }

        seed = (seed * 10u) + (unsigned long long)(*c - '0');

        if (seed > 4294967295ull)
        {
            return 0;
        }
    }

    // an empty seed is none
    if (_arg[7] == '\0')
    {
        return 0;
    }

    _options->seed = (uint32_t)seed;

    return 1;
}

/**
 * @brief Reads one of the settings for what a run remembers between runs: a
 *        state file's path, a rerun of last time's failures, and running
 *        them first.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting, with a path where one is
 *         needed, and -1 for any other.
 */
static
int
d_internal_test_suite_parse_memory_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // a state file, which needs a path, and not stdout
    if ( (strncmp(_arg,
                  "--state=",
                  8) == 0)  &&
         (_arg[8] != '\0')  &&
         (strcmp(_arg + 8,
                 "-") != 0) )
    {
        _options->state = _arg + 8;

        return 1;
    }

    // a rerun of last time's failures, on or off
    if ( (strcmp(_arg,
                 "--rerun-failed") == 0) ||
         (strcmp(_arg,
                 "--no-rerun-failed") == 0) )
    {
        _options->rerun_failed = (_arg[2] == 'r');

        return 1;
    }

    // last time's failures first, on or off
    if ( (strcmp(_arg,
                 "--failed-first") == 0) ||
         (strcmp(_arg,
                 "--no-failed-first") == 0) )
    {
        _options->failed_first = (_arg[2] == 'f');

        return 1;
    }

    return -1;
}

/**
 * @brief Reads a watch's settings (3.17): what it looks at, the command it
 *        runs first, and how often it looks.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_watch(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the program's own file, or the paths given; or no watch
    if ( (strcmp(_arg,
                 "--watch") == 0) ||
         (strcmp(_arg,
                 "--no-watch") == 0) )
    {
        _options->watch       = (_arg[2] == 'w');
        _options->watch_paths = "";

        return 1;
    }

    if (strncmp(_arg,
                "--watch=",
                8) == 0)
    {
        _options->watch       = (_arg[8] != '\0');
        _options->watch_paths = _arg + 8;

        return (_arg[8] != '\0') ? 1 : 0;
    }

    // the command it runs after a change
    if (strncmp(_arg,
                "--watch-run=",
                12) == 0)
    {
        _options->watch_run = _arg + 12;

        return 1;
    }

    // how often it looks
    if (strncmp(_arg,
                "--watch-interval=",
                17) == 0)
    {
        size_t ms = 0;

        if (!d_internal_test_suite_parse_count(_arg + 17,
                                               10u,
                                               60000u,
                                               &ms))
        {
            return 0;
        }

        _options->watch_interval_ms = (unsigned long)ms;

        return 1;
    }

    return -1;
}

/**
 * @brief Reads one of the developer loop's settings (3.17): the progress
 *        shown, the slowest tests listed, focus, and a watch's.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_loop(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // what the run shows while it runs
    if (strncmp(_arg,
                "--progress=",
                11) == 0)
    {
        const bool none = (strcmp(_arg + 11,
                                  "none") == 0);
        const bool dots = (strcmp(_arg + 11,
                                  "dots") == 0);

        _options->progress = (none) ? D_TEST_SUITE_PROGRESS_NONE
                           : (dots) ? D_TEST_SUITE_PROGRESS_DOTS
                           : _options->progress;

        return ( (none) ||
                 (dots) ) ? 1 : 0;
    }

    // the slowest tests, listed after the report
    if (strncmp(_arg,
                "--durations=",
                12) == 0)
    {
        size_t count = 0;

        if (!d_internal_test_suite_parse_count(_arg + 12,
                                               0u,
                                               1000u,
                                               &count))
        {
            return 0;
        }

        _options->durations = count;

        return 1;
    }

    // focus forbidden, or honoured
    if ( (strcmp(_arg,
                 "--no-focus") == 0) ||
         (strcmp(_arg,
                 "--focus") == 0) )
    {
        _options->focus_fails = (_arg[2] == 'n');

        return 1;
    }

    return d_internal_test_suite_parse_watch(_options,
                                             _arg);
}

/**
 * @brief Reads one of the run's settings for its jobs (test_jobs.h): how
 *        many, how they run, how they are told, and the order they are
 *        handed out in.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_jobs(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // how many: a number, or auto for the cores
    if (strncmp(_arg,
                "--jobs=",
                7) == 0)
    {
        size_t count = 0;

        if (strcmp(_arg + 7,
                   "auto") == 0)
        {
            _options->jobs = D_TEST_JOBS_CORES;

            return 1;
        }

        // a count in range
        if (!d_internal_test_suite_parse_count(_arg + 7,
                                               1u,
                                               (size_t)D_TEST_JOBS_MAX,
                                               &count))
        {
            return 0;
        }

        _options->jobs = count;

        return 1;
    }

    // how they run
    if (strncmp(_arg,
                "--jobs-mode=",
                12) == 0)
    {
        const char* const value = _arg + 12;
        const int         mode  =
            (strcmp(value, "auto") == 0)   ? D_TEST_JOBS_AUTO
          : (strcmp(value, "pool") == 0)   ? D_TEST_JOBS_POOL
          : (strcmp(value, "child") == 0)  ? D_TEST_JOBS_CHILD
          : (strcmp(value, "thread") == 0) ? D_TEST_JOBS_THREAD
                                           : -1;

        _options->jobs_mode = (mode >= 0) ? mode : _options->jobs_mode;

        return (mode >= 0) ? 1 : 0;
    }

    // how they are told
    if (strncmp(_arg,
                "--jobs-report=",
                14) == 0)
    {
        const bool ordered = (strcmp(_arg + 14,
                                     "ordered") == 0);
        const bool ended   = (strcmp(_arg + 14,
                                     "ended") == 0);

        _options->jobs_report = (ordered) ? D_TEST_JOBS_ORDERED
                              : (ended) ? D_TEST_JOBS_ENDED
                              : _options->jobs_report;

        return ( (ordered) ||
                 (ended) ) ? 1 : 0;
    }

    // the order they are handed out in
    if (strncmp(_arg,
                "--jobs-order=",
                13) == 0)
    {
        const bool longest = (strcmp(_arg + 13,
                                     "longest") == 0);
        const bool run     = (strcmp(_arg + 13,
                                     "run") == 0);

        _options->jobs_order = (longest) ? D_TEST_JOBS_LONGEST
                             : (run) ? D_TEST_JOBS_RUN
                             : _options->jobs_order;

        return ( (longest) ||
                 (run) ) ? 1 : 0;
    }

    return d_internal_test_suite_parse_loop(_options,
                                            _arg);
}

/**
 * @brief Reads one of the run's settings for its probes (test_probe.h): the
 *        names held to hold and not to, what asking an unknown one does,
 *        and the listing.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_probes(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the probes held to hold
    if (strncmp(_arg,
                "--assume=",
                9) == 0)
    {
        _options->assume = _arg + 9;

        return 1;
    }

    // and those held not to
    if (strncmp(_arg,
                "--deny=",
                7) == 0)
    {
        _options->deny = _arg + 7;

        return 1;
    }

    // what a test that asks for a name no probe has is
    if (strncmp(_arg,
                "--unknown-probe=",
                16) == 0)
    {
        const bool fails       = (strcmp(_arg + 16,
                                         "fail") == 0);
        const bool unsupported = (strcmp(_arg + 16,
                                         "unsupported") == 0);

        _options->unknown_probe_fails = (fails) ? true
                                      : (unsupported) ? false
                                      : _options->unknown_probe_fails;

        return ( (fails) ||
                 (unsupported) ) ? 1 : 0;
    }

    // every probe's answer, and no test
    if (strcmp(_arg,
               "--list-probes") == 0)
    {
        _options->list_probes = true;

        return 1;
    }

    return d_internal_test_suite_parse_jobs(_options,
                                            _arg);
}

/**
 * @brief Reads one of the run's settings for flaky tests (test_marks.h):
 *        the retries, the flaky verdict, the quarantine.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_flaky(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // how many more runs a failing test has
    if (strncmp(_arg,
                "--retries=",
                10) == 0)
    {
        size_t retries = 0;

        // a count in range
        if (!d_internal_test_suite_parse_count(_arg + 10,
                                               0,
                                               (size_t)100,
                                               &retries))
        {
            return 0;
        }

        _options->retries = retries;

        return 1;
    }

    // what a flaky test does to the run
    if (strncmp(_arg,
                "--flaky=",
                8) == 0)
    {
        const bool fails  = (strcmp(_arg + 8,
                                    "fail") == 0);
        const bool passes = (strcmp(_arg + 8,
                                    "pass") == 0);

        _options->flaky_fails = (fails) ? true
                              : (passes) ? false
                              : _options->flaky_fails;

        return ( (fails) ||
                 (passes) ) ? 1 : 0;
    }

    // the tests in quarantine
    if (strncmp(_arg,
                "--quarantine=",
                13) == 0)
    {
        _options->quarantine = _arg + 13;

        return 1;
    }

    return d_internal_test_suite_parse_probes(_options,
                                              _arg);
}

/**
 * @brief Reads one of the run's settings for its snapshots
 *        (test_snapshot.h): the mode, the path's template, the rules.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_snapshot(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // what a missing or differing snapshot does
    if (strncmp(_arg,
                "--snapshot=",
                11) == 0)
    {
        const int mode = d_internal_test_suite_snapshot_mode(_arg + 11);

        _options->snapshot = (mode >= 0) ? mode : _options->snapshot;

        return (mode >= 0) ? 1 : 0;
    }

    // a snapshot's path's template; empty, the default
    if (strncmp(_arg,
                "--snapshot-path=",
                16) == 0)
    {
        _options->snapshot_path = (_arg[16] != '\0') ? _arg + 16 : NULL;

        return 1;
    }

    // the rules a snapshot is redacted by
    if (strncmp(_arg,
                "--snapshot-redact=",
                18) == 0)
    {
        _options->snapshot_redact = _arg + 18;

        return 1;
    }

    return d_internal_test_suite_parse_flaky(_options,
                                             _arg);
}

/**
 * @brief Reads one of the run's settings for what a check says and checks:
 *        how much of a value it shows, and whether a test leaked memory.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_check_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    const int snapshot = d_internal_test_suite_parse_snapshot(_options,
                                                              _arg);

    // a snapshot's setting, or a flaky test's
    if (snapshot >= 0)
    {
        return snapshot;
    }

    // how a table's cases run: a test a case, or in one test
    if (strncmp(_arg,
                "--each=",
                7) == 0)
    {
        const bool tests = (strcmp(_arg + 7,
                                   "tests") == 0);
        const bool loop  = (strcmp(_arg + 7,
                                   "loop") == 0);

        _options->each = (tests) ? D_TEST_EACH_TESTS
                       : (loop) ? D_TEST_EACH_LOOP
                       : _options->each;

        return ( (tests) ||
                 (loop) ) ? 1 : 0;
    }

    // what a test expected to fail that passes does
    if (strncmp(_arg,
                "--xpass=",
                8) == 0)
    {
        const bool fails  = (strcmp(_arg + 8,
                                    "fail") == 0);
        const bool passes = (strcmp(_arg + 8,
                                    "pass") == 0);

        _options->xpass_fails = (fails) ? true
                              : (passes) ? false
                              : _options->xpass_fails;

        return ( (fails) ||
                 (passes) ) ? 1 : 0;
    }

    // how much of a value is shown; too narrow for a cut's marks, the
    // narrowest that fits
    if (strncmp(_arg,
                "--value-width=",
                14) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_count(_arg + 14,
                                              0,
                                              65535,
                                              &_options->value_width);

        if ( (good)                         &&
             (_options->value_width != 0u)  &&
             (_options->value_width < 12u) )
        {
            _options->value_width = 12u;
        }

        return (good) ? 1 : 0;
    }

    // on, or off
    if ( (strcmp(_arg,
                 "--leak-check") == 0) ||
         (strcmp(_arg,
                 "--no-leak-check") == 0) )
    {
        _options->leak_check = (_arg[2] == 'l');

        return 1;
    }

    return -1;
}

/**
 * @brief Reads one of the run's settings that shape how its tests run:
 *        listeners, a failed hook, a paused run, an arrays-equal failure's
 *        differences and a JUnit report.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_run_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the value words, each list in its constants' order
    static const char* const hooks[]  = { "skip", "fail", "stop", NULL };
    static const char* const paused[] = { "report", "omit", NULL };
    static const char* const breaks[] = { "never", "attached", "always",
                                          NULL };
    static const char* const keeps[]  = { "never", "failed", "always",
                                          NULL };

    if (strcmp(_arg,
               "--no-listeners") == 0)
    {
        _options->listeners = false;

        return 1;
    }

    // the bare flag stops where a debugger is attached
    if (strcmp(_arg,
               "--break") == 0)
    {
        _options->break_on = D_TEST_SUITE_BREAK_ATTACHED;

        return 1;
    }

    if (strncmp(_arg,
                "--break=",
                8) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 8,
                                             breaks,
                                             &_options->break_on);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--keep-temp=",
                12) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 12,
                                             keeps,
                                             &_options->keep_temp);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--hook-failure=",
                15) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 15,
                                             hooks,
                                             &_options->hook_failure);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--paused-tests=",
                15) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 15,
                                             paused,
                                             &_options->paused_tests);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--array-diffs=",
                14) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_count(_arg + 14,
                                              1,
                                              64,
                                              &_options->array_diffs);

        return (good) ? 1 : 0;
    }

    return -1;
}

/**
 * @brief Reads one of the run's settings that shape its report and its
 *        course: timing, stopping early, updating, colour, the time unit,
 *        the failure limit and repeating.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 */
static
int
d_internal_test_suite_parse_report_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the value words, each list in its constants' order
    static const char* const colors[] = { "auto", "always", "never", NULL };
    static const char* const units[]  = { "ns", "us", "ms", "s", "auto",
                                          NULL };
    static const char* const untils[] = { "all", "failure", NULL };

    // the switches, which take no value
    if (strcmp(_arg,
               "--timing") == 0)
    {
        _options->timing = true;

        return 1;
    }

    if (strcmp(_arg,
               "--stop-on-failure") == 0)
    {
        _options->stop_on_failure = true;

        return 1;
    }

    if (strcmp(_arg,
               "--update") == 0)
    {
        _options->update = true;

        return 1;
    }

    // the settings with a value
    if (strncmp(_arg,
                "--color=",
                8) == 0)
    {
        const bool good = d_internal_test_suite_parse_word(_arg + 8,
                                                           colors,
                                                           &_options->color);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--time-unit=",
                12) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 12,
                                             units,
                                             &_options->time_unit);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--max-failures=",
                15) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_count(_arg + 15,
                                              0,
                                              (size_t)2147483647,
                                              &_options->max_failures);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--repeat=",
                9) == 0)
    {
        const bool good = d_internal_test_suite_parse_count(_arg + 9,
                                                            1,
                                                            (size_t)1000000,
                                                            &_options->repeat);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--repeat-until=",
                15) == 0)
    {
        const bool good =
            d_internal_test_suite_parse_word(_arg + 15,
                                             untils,
                                             &_options->repeat_until);

        return (good) ? 1 : 0;
    }

    return -1;
}

/**
 * @brief Reads one of a report builder's settings: the document it writes,
 *        one for the run or one a module, and its path.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return 1 when the argument was such a setting and its value was good, 0
 *         for a bad value, and -1 for any other argument.
 *
 * The formats are named in enum dj_doc_format's order, so a name's index is
 * its value; the static assertion below says when the enum grows.
 */
static
int
d_internal_test_suite_parse_document_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    // the value words, each list in its constants' order
    static const char* const formats[] = { "html", "markdown", "pdf", "tex",
                                           "text", "wiki", "xml", NULL };
    static const char* const splits[]  = { "whole-run", "per-module", NULL };

    D_STATIC_ASSERT( (D_DOC_FORMAT_COUNT == 7)  &&
                     (D_DOC_FORMAT_PDF == 2)    &&
                     (D_DOC_FORMAT_XML == 6),
                     "--document's words follow enum dj_doc_format");

    if (strncmp(_arg,
                "--document=",
                11) == 0)
    {
        const bool good = d_internal_test_suite_parse_word(_arg + 11,
                                                           formats,
                                                           &_options->document);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--split=",
                8) == 0)
    {
        const bool good = d_internal_test_suite_parse_word(_arg + 8,
                                                           splits,
                                                           &_options->split);

        return (good) ? 1 : 0;
    }

    if (strncmp(_arg,
                "--output-file=",
                14) == 0)
    {
        // an empty path is no path
        if (_arg[14] == '\0')
        {
            return 0;
        }

        _options->output_file = _arg + 14;

        return 1;
    }

    return -1;
}

/**
 * @brief Reads one of the run's settings from the command line: colour,
 *        timing, stopping early, repeating, updating.
 *
 * @param[in,out] _options  the options.
 * @param[in]     _arg      the argument.
 * @return `true` when the argument was such a setting and its value was
 *         good; `false` for any other argument, and for a bad value.
 */
static
bool
d_internal_test_suite_parse_setting(
    struct dj_test_suite_options* _options,
    const char*                   _arg
)
{
    const int limit = d_internal_test_suite_parse_limit_setting(_options,
                                                                _arg);

    // a time-limit setting, good or bad
    if (limit >= 0)
    {
        return (limit == 1);
    }

    const int check = d_internal_test_suite_parse_check_setting(_options,
                                                                _arg);

    // what a check shows, or a check of more than a test's checks
    if (check >= 0)
    {
        return (check == 1);
    }

    // a report beside the run's own
    if (d_internal_test_suite_parse_report_path(_options,
                                                _arg) == 1)
    {
        return true;
    }

    // what the run remembers, and what it does with it
    if (d_internal_test_suite_parse_memory_setting(_options,
                                                   _arg) == 1)
    {
        return true;
    }

    const int order = d_internal_test_suite_parse_order_setting(_options,
                                                                _arg);

    // which tests, and in what order, good or bad
    if (order >= 0)
    {
        return (order == 1);
    }

    const int run = d_internal_test_suite_parse_run_setting(_options,
                                                            _arg);

    // a run setting, good or bad
    if (run >= 0)
    {
        return (run == 1);
    }

    const int document = d_internal_test_suite_parse_document_setting(_options,
                                                                      _arg);

    // a report builder's setting, good or bad
    if (document >= 0)
    {
        return (document == 1);
    }

    return (d_internal_test_suite_parse_report_setting(_options,
                                                       _arg) == 1);
}

/**
 * @brief Refuses an argument the runner does not know: says why, by name for
 *        a mode the build has not got, then prints the usage, to stderr
 *        unless the options set a stream.
 *
 * @param[in] _options  the options, for where the usage goes.
 * @param[in] _program  the program's name; may be `NULL`.
 * @param[in] _arg      the argument refused.
 */
static
void
d_internal_test_suite_refuse(
    const struct dj_test_suite_options* _options,
    const char*                         _program,
    const char*                         _arg
)
{
    const char* const        program = (_program) ? _program : "tests";
    struct dj_test_suite_out usage   = {0};

    d_internal_test_suite_usage_out(&usage,
                                    _options,
                                    stderr);

    // a mode the build has not got says so by name
    if ( (strcmp(_arg,
                 "--timeout-mode=watchdog") == 0) &&
         (!D_TEST_SUITE_HAS_WATCHDOG) )
    {
        d_internal_test_suite_out_printf(
            &usage,
            "%s: '%s' is not built here: it needs "
            "D_CFG_TEST_TIMEOUT_WATCHDOG 1\n",
            program,
            _arg);
    }
    else if ( (strcmp(_arg,
                      "--timeout-mode=isolate") == 0) &&
              (!D_TEST_SUITE_HAS_ISOLATE) )
    {
        d_internal_test_suite_out_printf(
            &usage,
            "%s: '%s' is not built here: it needs "
            "D_CFG_TEST_ISOLATE 1, where fork exists\n",
            program,
            _arg);
    }
    else
    {
        d_internal_test_suite_out_printf(&usage,
                                         "%s: unknown argument '%s'\n",
                                         program,
                                         _arg);
    }

    d_internal_test_suite_usage(&usage,
                                _program);
    d_internal_test_suite_out_close(&usage);

    return;
}

/*
d_test_suite_options_parse
  Strict on purpose: a misspelt option that ran every test anyway would look
like a filter that matched everything. The usage goes to the options' stream
when one is set, so a suite that tests its own runner keeps it off the
console.
*/
int
d_test_suite_options_parse(
    struct dj_test_suite_options* _options,
    int                           _argc,
    char**                        _argv
)
{
    // parameter validation
    if ( (!_options)  ||
         (_argc < 1)  ||
         (!_argv) )
    {
        return 0;
    }

    // each argument after the program's name
    for (int i = 1; i < _argc; i++)
    {
        const char* const arg = _argv[i];

        // a NULL argument is skipped, not refused
        if (!arg)
        {
            continue;
        }

        // the report's detail, the table, the filter, the usage
        if (strcmp(arg,
                   "--failures") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_FAILURES;
        }
        else if (strcmp(arg,
                        "--tests") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_TESTS;
        }
        else if (strcmp(arg,
                        "--checks") == 0)
        {
            _options->show = D_TEST_SUITE_SHOW_CHECKS;
        }
        else if (strcmp(arg,
                        "--no-table") == 0)
        {
            _options->table = false;
        }
        else if (strncmp(arg,
                         "--filter=",
                         9) == 0)
        {
            _options->filter = (arg[9] != '\0') ? (arg + 9) : NULL;
        }
        else if ( (strncmp(arg,
                           "--output=",
                           9) == 0) &&
                  (d_internal_test_suite_parse_output(_options,
                                                      arg + 9)) )
        {
            continue;
        }
        else if (d_internal_test_suite_parse_setting(_options,
                                                     arg))
        {
            continue;
        }
        else if ( (strcmp(arg,
                          "--help") == 0) ||
                  (strcmp(arg,
                          "-h") == 0) )
        {
            struct dj_test_suite_out help = {0};

            d_internal_test_suite_usage_out(&help,
                                            _options,
                                            stdout);
            d_internal_test_suite_usage(&help,
                                        _argv[0]);
            d_internal_test_suite_out_close(&help);

            return 1;
        }
        else
        {
            d_internal_test_suite_refuse(_options,
                                         _argv[0],
                                         arg);

            return -1;
        }
    }

    return 0;
}

/*
d_test_suite_set_options
  A copy, so the caller's struct may go out of scope; the filter is a pointer
into the caller's text, which is why the contract asks it to outlive the run.
*/
void
d_test_suite_set_options(
    struct dj_test_suite*               _suite,
    const struct dj_test_suite_options* _options
)
{
    // parameter validation
    if ( (!_suite) ||
         (!_options) )
    {
        return;
    }

    _suite->options = *_options;

    // a run that lists its slowest tests times them (section 26)
    if (_suite->options.durations != 0u)
    {
        _suite->options.timing = true;
    }

    // a list runs quietly: nothing told, nothing stopped in, no leak judged,
    // no mark made; so does a listing of the probes
    if ( (_suite->options.list) ||
         (_suite->options.list_probes) )
    {
        _suite->options.listeners    = false;
        _suite->options.break_on     = D_TEST_SUITE_BREAK_NEVER;
        _suite->options.leak_check   = false;
        _suite->options.report_junit = NULL;
        _suite->options.report_tap   = NULL;
        _suite->options.report_json  = NULL;
        _suite->options.progress     = D_TEST_SUITE_PROGRESS_NONE;
        _suite->options.durations    = 0u;
    }

    // marks made already end their line; the next go where these say
    d_test_progress_end(&_suite->progress);
    d_test_progress_begin(&_suite->progress,
                          &_suite->options);

    return;
}


//==============================================================================
// 3.  BUILDING
//==============================================================================

/*
d_test_suite_module
  Opening closes whatever block and test were open.
*/
bool
d_test_suite_module(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_MODULE,
                                      _name,
                                      NULL);
}

/*
d_test_suite_block
  A block opened before any module still counts: the report shows it at the
top level.
*/
bool
d_test_suite_block(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_BLOCK,
                                      _name,
                                      NULL);
}

/*
d_test_suite_test
  The test stays open until the next open of any kind.
*/
bool
d_test_suite_test(
    struct dj_test_suite* _suite,
    const char*           _name
)
{
    return d_internal_test_suite_open(_suite,
                                      D_INTERNAL_TEST_SUITE_KIND_TEST,
                                      _name,
                                      NULL);
}

/*
d_test_suite_describe
  Applies to the node opened last, whatever its kind, which is the order a
section writes them in: open, then describe.
*/
bool
d_test_suite_describe(
    struct dj_test_suite* _suite,
    const char*           _descriptor
)
{
    // parameter validation; a descriptor needs a node
    if ( (!_suite) ||
         (_suite->open_last == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    struct dj_test_suite_node* node = &_suite->nodes[_suite->open_last];

    free(node->descriptor);
    node->descriptor = d_internal_test_suite_strdup(_suite,
                                                    _descriptor);

    return ( (node->descriptor != NULL) ||
             (_descriptor == NULL) );
}

/**
 * @brief Formats a note into a buffer of its own length.
 *
 * @param[in]  _format     the printf format.
 * @param[in]  _args       its arguments, which are used up.
 * @param[out] _no_memory  set to whether a `NULL` return was for want of
 *                         memory.
 * @return the text, which the caller frees; `NULL` if vsnprintf refused the
 *         format, or memory ran out.
 *
 * Measures, then formats: a note has no length limit, and nothing is
 * truncated.
 */
static
char*
d_internal_test_suite_vformat(
    const char* _format,
    va_list     _args,
    bool*       _no_memory
)
{
    *_no_memory = false;

    const int length = d_vformat_length(_format,
                                        _args);

    // a format vsnprintf refuses gives no text
    if (length < 0)
    {
        return NULL;
    }

    char* text = (char*)malloc((size_t)length + 1);

    // allocation failed, which the caller may record
    if (!text)
    {
        *_no_memory = true;

        return NULL;
    }

    // a second pass that disagrees with the first gives no text
    if (vsnprintf(text,
                  (size_t)length + 1,
                  _format,
                  _args) != length)
    {
        free(text);

        return NULL;
    }

    return text;
}

/*
d_test_suite_vnote
  A format vsnprintf refuses records nothing and is not a suite error, since
the checks are unaffected; memory that runs out is.
*/
bool
d_test_suite_vnote(
    struct dj_test_suite* _suite,
    const char*           _format,
    va_list               _args
)
{
    bool no_memory = false;

    // parameter validation; a note needs a node
    if ( (!_suite)   ||
         (!_format)  ||
         (_suite->open_last == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    char* const text = d_internal_test_suite_vformat(_format,
                                                     _args,
                                                     &no_memory);

    // no text: the suite records the error if memory ran out
    if (!text)
    {
        if (no_memory)
        {
            _suite->error = true;
        }

        return false;
    }

    return d_internal_test_suite_keep_note(_suite,
                                           text);
}

/*
d_test_suite_note
  The variadic form of d_test_suite_vnote.
*/
bool
d_test_suite_note(
    struct dj_test_suite* _suite,
    const char*           _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const bool recorded = d_test_suite_vnote(_suite,
                                             _format,
                                             args);

    va_end(args);

    return recorded;
}

/**
 * @brief Notes, on the test a check has just opened, that the check opened it.
 *
 * @param[in,out] _suite  the suite; the check's test is open.
 * @param[in]     _text   the check's text; may be `NULL`.
 *
 * Called the first time a check opens a test in a suite, and never again for
 * it: one note tells a suite's author what happened, and a suite that means
 * to check this way is not told on every test.
 */
static
void
d_internal_test_suite_tell_open(
    struct dj_test_suite* _suite,
    const char*           _text
)
{
    struct dj_test_suite_writer note = { NULL, 0, 0, false };

    _suite->told_open = true;

    d_internal_test_suite_puts(&note,
                               "the check \"");
    d_internal_test_suite_puts(&note,
                               (_text) ? _text : "");
    d_internal_test_suite_puts(&note,
                               "\" opened this test, named after it, as no "
                               "test was open;\ncall d_test_suite_test before "
                               "checking to name a test (said once a suite)");

    // a note that could not be written is lost, and the suite says so
    if ( (note.failed) ||
         (!note.text) )
    {
        free(note.text);
        _suite->error = true;

        return;
    }

    d_internal_test_suite_keep_note(_suite,
                                    note.text);

    return;
}

/**
 * @brief Stops the program in a debugger, as a breakpoint does: execution
 *        goes on after it when the debugger lets it.
 *
 * The trap is the compiler's own where it has one, so the debugger stops in
 * this function rather than in the C library's; elsewhere SIGTRAP is raised,
 * and with no such signal the program ends.
 */
static
void
d_internal_test_suite_trap(void)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    __debugbreak();
#elif defined(__clang__)
    __builtin_debugtrap();
#elif ( defined(__GNUC__) &&                                                  \
        ( defined(__i386__) || defined(__x86_64__) ) )
    __asm__ volatile("int3");
#elif defined(SIGTRAP)
    (void)raise(SIGTRAP);
#else
    abort();
#endif

    return;
}

/**
 * @brief Stops in a debugger for a failing check, when the setting asks.
 *
 * @param[in] _when  D_TEST_SUITE_BREAK_*.
 */
static
void
d_internal_test_suite_break(
    int _when
)
{
    // never, or attached with no debugger: the check goes on
    if ( (_when == D_TEST_SUITE_BREAK_NEVER) ||
         ( (_when == D_TEST_SUITE_BREAK_ATTACHED) &&
           (!d_test_suite_debugger_attached()) ) )
    {
        return;
    }

    // a failing check: the debugger's caller frames are the test's
    d_internal_test_suite_trap();

    return;
}

/**
 * @brief Writes a failed check made with no suite and no sink to stderr,
 *        its values beneath it.
 *
 * @param[in] _text    the expression or name; may be `NULL`.
 * @param[in] _values  its values, cut; may be `NULL`.
 * @param[in] _file    may be `NULL`.
 * @param[in] _line    the source line.
 */
static
void
d_internal_test_suite_count_stderr(
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    // where the check was made, when the caller knew
    if (_file)
    {
        fprintf(stderr,
                "%s:%d: ",
                _file,
                _line);
    }

    fprintf(stderr,
            "check failed (no suite): %s\n",
            (_text) ? _text : "");

    // its values, beneath it
    if (_values)
    {
        char* const lines = d_internal_test_values_lines(_values,
                                                         "    ");

        if (lines)
        {
            fputs(lines,
                  stderr);
            free(lines);
        }
    }

    return;
}

/**
 * @brief Hands a check made with no suite to the check sink installed, or,
 *        with none, writes a failure to stderr; a failure a test made stops
 *        in the debugger first.
 *
 * @param[in] _result   whether the check held.
 * @param[in] _text     the expression or name; may be `NULL`.
 * @param[in] _message  may be `NULL`.
 * @param[in] _values   its values, cut here to the default value_width; may
 *                      be `NULL`.
 * @param[in] _file     may be `NULL`.
 * @param[in] _line     the source line.
 */
static
void
d_internal_test_suite_count_outside(
    bool                               _result,
    const char*                        _text,
    const char*                        _message,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    struct dj_test_check_values* cut = NULL;

    // a failing check a test made, not one the runner counted
    if ( (!_result) &&
         (_file) )
    {
        d_internal_test_suite_break(dj_internal_test_suite_break);
    }

    // its values, cut as the run cuts them; lost, the check goes on
    if (_values)
    {
        cut = d_internal_test_values_copy(_values,
                                          dj_internal_test_suite_value_width);
    }

    // the sink installed takes the check, with its values if it takes them
    if ( (dj_internal_test_suite_sink)  &&
         (cut)                          &&
         (dj_internal_test_suite_sink->check_values) )
    {
        dj_internal_test_suite_sink->check_values(
            dj_internal_test_suite_sink->context,
            _result,
            (_text) ? _text : "",
            cut,
            _file,
            _line);
    }
    else if ( (dj_internal_test_suite_sink) &&
              (dj_internal_test_suite_sink->check) )
    {
        dj_internal_test_suite_sink->check(
            dj_internal_test_suite_sink->context,
            _result,
            (_text) ? _text : "",
            _message,
            _file,
            _line);
    }
    else if ( (!dj_internal_test_suite_sink) &&
              (!_result) )
    {
        d_internal_test_suite_count_stderr(_text,
                                           cut,
                                           _file,
                                           _line);
    }

    free(cut);

    return;
}

/**
 * @brief A check's message as made in the labelled cases entered
 *        (test_each.h): their label, and the message after it.
 *
 * @warning Allocates: free the result.
 *
 * @param[in,out] _suite    the suite, which counts an error when memory runs
 *                          out.
 * @param[in]     _message  the check's message; may be `NULL`.
 * @return "case NAME" or "case NAME: message"; `NULL` outside every labelled
 *         case, or with no memory, the message then left as it is.
 */
static
char*
d_internal_test_suite_labelled(
    struct dj_test_suite* _suite,
    const char*           _message
)
{
    char         label[D_TEST_EACH_LABEL_MAX] = {0};
    const size_t length                       =
        d_test_each_label(label,
                          sizeof(label));

    // no labelled case
    if (length == 0u)
    {
        return NULL;
    }

    const size_t room = length + 3u + ((_message) ? strlen(_message) : 0u);
    char* const  text = (char*)malloc(room);

    // no memory: the message goes unlabelled
    if (!text)
    {
        _suite->error = true;

        return NULL;
    }

    // the label, and the message after it
    if (_message)
    {
        (void)snprintf(text,
                       room,
                       "%s: %s",
                       label,
                       _message);
    }
    else
    {
        memcpy(text,
               label,
               length + 1u);
    }

    return text;
}

/**
 * @brief Counts a check against the open test, opening one first if none is,
 *        and keeps its values with it.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether the check held.
 * @param[in]     _text     the expression or name.
 * @param[in]     _message  may be `NULL`.
 * @param[in]     _values   its values; may be `NULL`.
 * @param[in]     _file     may be `NULL`.
 * @param[in]     _line     the source line.
 * @return `_result`.
 */
static
bool
d_internal_test_suite_count_values(
    struct dj_test_suite*              _suite,
    bool                               _result,
    const char*                        _text,
    const char*                        _message,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    // no suite: the sink, or stderr
    if (!_suite)
    {
        d_internal_test_suite_count_outside(_result,
                                            _text,
                                            _message,
                                            _values,
                                            _file,
                                            _line);

        return _result;
    }

    // a check with no test open opens one named after it
    if (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE)
    {
        // a test that could not be opened loses the check
        if (!d_test_suite_test(_suite,
                               _text))
        {
            return _result;
        }

        // the first time in a suite, a note on the test says what happened
        if (!_suite->told_open)
        {
            d_internal_test_suite_tell_open(_suite,
                                            _text);
        }
    }

    struct dj_test_suite_node* test = &_suite->nodes[_suite->open_test];

    // a test not reached, a paused one, and one a probe keeps, count nothing
    if ( (test->not_run)  ||
         (test->paused)   ||
         (test->unmet) )
    {
        return _result;
    }

    test->checks++;

    // a failure counts against the test, and may stop in the debugger when
    // the test made it rather than the runner
    if (!_result)
    {
        test->checks_failed++;

        if (_file)
        {
            d_internal_test_suite_break(_suite->options.break_on);
        }
    }

    const struct dj_test_suite_record* kept     = NULL;
    char* const                        labelled =
        d_internal_test_suite_labelled(_suite,
                                       _message);

    // a check made in a labelled case says which (test_each.h)
    _message = (labelled) ? labelled : _message;

    // a failing check is always kept; a passing one at --checks
    if ( (!_result) ||
         (_suite->options.show == D_TEST_SUITE_SHOW_CHECKS) )
    {
        kept = d_internal_test_suite_keep(_suite,
                                          _result,
                                          _text,
                                          _message,
                                          _values,
                                          _file,
                                          _line);
    }

    // a failure is told to the listeners, with its values as kept
    if ( (!_result) &&
         (_suite->listeners) )
    {
        struct dj_test_suite_event_node  view  = {0};
        struct dj_test_suite_event_check check = {0};

        d_internal_test_suite_view(_suite,
                                   _suite->open_test,
                                   &view);
        check.node    = &view;
        check.text    = (_text) ? _text : "";
        check.message = _message;
        check.file    = _file;
        check.line    = _line;
        check.values  = (kept) ? kept->values : NULL;
        d_internal_test_suite_fire(_suite,
                                   D_TEST_EVENT_CHECK_FAILED,
                                   &check);
    }

    free(labelled);

    return _result;
}

/**
 * @brief Counts a check against the open test, opening one first if none is.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether the check held.
 * @param[in]     _text     the expression or name.
 * @param[in]     _message  may be `NULL`.
 * @param[in]     _file     may be `NULL`.
 * @param[in]     _line     the source line.
 * @return `_result`.
 */
static
bool
d_internal_test_suite_count(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _text,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_suite_count_values(_suite,
                                              _result,
                                              _text,
                                              _message,
                                              NULL,
                                              _file,
                                              _line);
}

/*
d_test_suite_check
  A thin wrapper: the expression is the check's text.
*/
bool
d_test_suite_check(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _expr,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_suite_count(_suite,
                                       _result,
                                       _expr,
                                       NULL,
                                       _file,
                                       _line);
}

/*
d_test_suite_check_msg
  As d_test_suite_check, with the leaf's name as the text and its message kept
beside it.
*/
bool
d_test_suite_check_msg(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _name,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_suite_count(_suite,
                                       _result,
                                       _name,
                                       _message,
                                       _file,
                                       _line);
}

/*
d_test_suite_skip
  A skipped test keeps any checks it made before it was skipped; the report
counts it as skipped all the same, since the skip is the test's own verdict.
*/
bool
d_test_suite_skip(
    struct dj_test_suite* _suite,
    const char*           _reason
)
{
    // parameter validation; skipping needs an open test
    if ( (!_suite) ||
         (_suite->open_test == D_INTERNAL_TEST_SUITE_NONE) )
    {
        return false;
    }

    struct dj_test_suite_node* test = &_suite->nodes[_suite->open_test];

    test->skipped = true;
    free(test->skip_reason);
    test->skip_reason = d_internal_test_suite_strdup(_suite,
                                                     _reason);

    return ( (test->skip_reason != NULL) ||
             (_reason == NULL) );
}

/*
d_test_suite_require
  The spec macros' way in: the suite is the one d_test_suite_add_module set,
or none, in which case d_internal_test_suite_count hands the check to the
sink installed, or writes a failure to stderr. A sink takes the place of the
suite.
*/
bool
d_test_suite_require(
    bool        _result,
    const char* _expr,
    const char* _file,
    int         _line
)
{
    return d_internal_test_suite_count((dj_internal_test_suite_sink)
                                           ? NULL
                                           : dj_internal_test_suite_current,
                                       _result,
                                       _expr,
                                       NULL,
                                       _file,
                                       _line);
}

/*
d_test_suite_require_msg
  d_test_suite_require with a message, reaching the same suite or sink.
*/
bool
d_test_suite_require_msg(
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    return d_internal_test_suite_count((dj_internal_test_suite_sink)
                                           ? NULL
                                           : dj_internal_test_suite_current,
                                       _result,
                                       _text,
                                       _message,
                                       _file,
                                       _line);
}

/*
d_test_suite_str_equal
  The standalone framework's d_test_str_equal, under the face's prefix; the
converter maps D_ASSERT_STR_EQUAL onto it.
*/
bool
d_test_suite_str_equal(
    const char* _a,
    const char* _b
)
{
    // two NULLs are equal; one NULL is not
    if ( (!_a) ||
         (!_b) )
    {
        return (_a == _b);
    }

    return (strcmp(_a,
                   _b) == 0);
}

/*
d_test_suite_skip_current
  A sink takes the skip; outside a spec run, with none, there is no test to
mark, and nothing to say.
*/
void
d_test_suite_skip_current(
    const char* _reason
)
{
    // a sink takes the place of the suite
    if (dj_internal_test_suite_sink)
    {
        if (dj_internal_test_suite_sink->skip)
        {
            dj_internal_test_suite_sink->skip(
                dj_internal_test_suite_sink->context,
                _reason);
        }

        return;
    }

    // outside a spec run there is no test to mark
    if (dj_internal_test_suite_current)
    {
        d_test_suite_skip(dj_internal_test_suite_current,
                          _reason);
    }

    return;
}

/*
d_test_suite_note_current
  A sink takes the note, formatted. Outside a spec run, with none, there is no
suite, and d_test_suite_vnote refuses a NULL one, so the note is dropped.
*/
bool
d_test_suite_note_current(
    const char* _format,
    ...
)
{
    va_list args;
    bool    recorded = false;

    va_start(args,
             _format);

    // a sink takes the place of the suite; with no note function, it drops it
    if (dj_internal_test_suite_sink)
    {
        bool  no_memory = false;
        char* text      = NULL;

        if ( (dj_internal_test_suite_sink->note) &&
             (_format) )
        {
            text = d_internal_test_suite_vformat(_format,
                                                 args,
                                                 &no_memory);
        }

        if (text)
        {
            dj_internal_test_suite_sink->note(
                dj_internal_test_suite_sink->context,
                text);
            free(text);
            recorded = true;
        }
    }
    else
    {
        recorded = d_test_suite_vnote(dj_internal_test_suite_current,
                                      _format,
                                      args);
    }

    va_end(args);

    return recorded;
}

/*
d_test_suite_set_check_sink
  The pointer is kept, not the struct copied, so a sink's context may change
while it is installed.
*/
const struct dj_test_check_sink*
d_test_suite_set_check_sink(
    const struct dj_test_check_sink* _sink
)
{
    const struct dj_test_check_sink* const previous =
        dj_internal_test_suite_sink;

    dj_internal_test_suite_sink = _sink;

    return previous;
}


//==============================================================================
// 4.  SPECS
//==============================================================================

#if ( D_TEST_SUITE_HAS_ISOLATE || D_INTERNAL_TEST_SUITE_ANY_JOBS )
    // a child's message, a worker process's and a worker thread's: built and
    // read the same way, on every system

    /**
     * @brief Puts a length-prefixed text on a child's message: its length as
     *        a 32-bit number, -1 for NULL, then its bytes.
     *
     * @param[in,out] _out   the message.
     * @param[in]     _text  the text; may be `NULL`.
     */
    static
    void
    d_internal_test_suite_put_text(
        struct dj_test_suite_writer* _out,
        const char*                  _text
    )
    {
        const int32_t length = (_text) ? (int32_t)strlen(_text) : -1;

        d_internal_test_suite_put(_out,
                                  (const char*)&length,
                                  sizeof(length));

        if (_text)
        {
            d_internal_test_suite_put(_out,
                                      _text,
                                      (size_t)length);
        }

        return;
    }

    /**
     * @brief Takes a 32-bit number off a child's message.
     *
     * @param[in,out] _at   the message's cursor.
     * @param[in]     _end  its end.
     * @param[out]    _out  the number.
     * @return `false` when the message ended first.
     */
    static
    bool
    d_internal_test_suite_take_int(
        const char** _at,
        const char*  _end,
        int32_t*     _out
    )
    {
        if ((size_t)(_end - *_at) < sizeof(*_out))
        {
            return false;
        }

        memcpy(_out,
               *_at,
               sizeof(*_out));
        *_at += sizeof(*_out);

        return true;
    }

    /**
     * @brief Takes a length-prefixed text off a child's message.
     *
     * @param[in,out] _suite  the suite, whose error flag a failure sets.
     * @param[in,out] _at     the message's cursor.
     * @param[in]     _end    its end.
     * @param[out]    _out    the text, malloc'd, or `NULL` for a NULL text.
     * @return `false` when the message ended first.
     */
    static
    bool
    d_internal_test_suite_take_text(
        struct dj_test_suite* _suite,
        const char**          _at,
        const char*           _end,
        char**                _out
    )
    {
        int32_t length = 0;

        *_out = NULL;

        if ( (!d_internal_test_suite_take_int(_at,
                                              _end,
                                              &length)) ||
             ( (length >= 0) &&
               ((size_t)(_end - *_at) < (size_t)length) ) )
        {
            return false;
        }

        // a NULL text
        if (length < 0)
        {
            return true;
        }

        *_out = malloc((size_t)length + 1);

        if (!*_out)
        {
            _suite->error = true;

            return false;
        }

        memcpy(*_out,
               *_at,
               (size_t)length);
        (*_out)[length] = '\0';
        *_at           += length;

        return true;
    }

    /**
     * @brief Puts a record on a message: its flags, its three texts, and its
     *        values when it kept them.
     *
     * @param[in,out] _out  the message.
     * @param[in]     _one  the record.
     */
    static
    void
    d_internal_test_suite_put_record(
        struct dj_test_suite_writer*       _out,
        const struct dj_test_suite_record* _one
    )
    {
        const int32_t flags[5] =
        {
            (_one->note) ? 1 : 0,
            (_one->result) ? 1 : 0,
            (_one->updated) ? 1 : 0,
            (int32_t)_one->line,
            (_one->values) ? 1 : 0
        };

        d_internal_test_suite_put(_out,
                                  (const char*)flags,
                                  sizeof(flags));
        d_internal_test_suite_put_text(_out,
                                       _one->text);
        d_internal_test_suite_put_text(_out,
                                       _one->message);
        d_internal_test_suite_put_text(_out,
                                       _one->file);

        // its values: the operator and kind, then the four texts
        if (_one->values)
        {
            const int32_t how[2] =
            {
                (int32_t)_one->values->op,
                (int32_t)_one->values->kind
            };

            d_internal_test_suite_put(_out,
                                      (const char*)how,
                                      sizeof(how));
            d_internal_test_suite_put_text(_out,
                                           _one->values->left_text);
            d_internal_test_suite_put_text(_out,
                                           _one->values->right_text);
            d_internal_test_suite_put_text(_out,
                                           _one->values->left);
            d_internal_test_suite_put_text(_out,
                                           _one->values->right);
        }

        return;
    }

    /**
     * @brief Applies one record of a child's message: a note, or a check kept
     *        as the child kept it, a failure told to the listeners here.
     *
     * @param[in,out] _suite  the suite.
     * @param[in]     _index  the open test.
     * @param[in,out] _at     where the record starts; moved past it.
     * @param[in]     _end    the message's end.
     * @return `true` when the record was whole.
     */
    static
    bool
    d_internal_test_suite_apply_record(
        struct dj_test_suite* _suite,
        size_t                _index,
        const char**          _at,
        const char*           _end
    )
    {
        int32_t flags[5]  = { 0, 0, 0, 0, 0 };
        int32_t how[2]    = { 0, 0 };
        char*   text      = NULL;
        char*   message   = NULL;
        char*   file      = NULL;
        char*   sides[4]  = { NULL, NULL, NULL, NULL };
        bool    whole     = true;

        // its flags, then its three texts
        for (size_t i = 0; i < 5; i++)
        {
            whole = ( (whole) &&
                      (d_internal_test_suite_take_int(_at,
                                                      _end,
                                                      &flags[i])) );
        }

        whole = ( (whole)                                      &&
                  (d_internal_test_suite_take_text(_suite,
                                                   _at,
                                                   _end,
                                                   &text))     &&
                  (d_internal_test_suite_take_text(_suite,
                                                   _at,
                                                   _end,
                                                   &message))  &&
                  (d_internal_test_suite_take_text(_suite,
                                                   _at,
                                                   _end,
                                                   &file)) );

        // its values, when it kept them
        if ( (whole) &&
             (flags[4]) )
        {
            whole = ( (d_internal_test_suite_take_int(_at,
                                                      _end,
                                                      &how[0])) &&
                      (d_internal_test_suite_take_int(_at,
                                                      _end,
                                                      &how[1])) );

            for (size_t i = 0; ( (whole) && (i < 4) ); i++)
            {
                whole = d_internal_test_suite_take_text(_suite,
                                                        _at,
                                                        _end,
                                                        &sides[i]);
            }
        }

        // a note keeps its text; a check is kept, a failure told
        if ( (whole) &&
             (flags[0]) )
        {
            (void)d_internal_test_suite_keep_note(_suite,
                                                  text);
            text = NULL;
        }
        else if (whole)
        {
            const struct dj_test_check_values values =
            {
                (int)how[0],
                (int)how[1],
                sides[0],
                sides[1],
                (sides[2]) ? sides[2] : "",
                sides[3]
            };
            const struct dj_test_suite_record* const kept =
                d_internal_test_suite_keep(_suite,
                                           flags[1] != 0,
                                           text,
                                           message,
                                           (flags[4]) ? &values : NULL,
                                           file,
                                           (int)flags[3]);

            // a check that rewrote its expected text
            if ( (flags[2]) &&
                 (_suite->record_count != 0) )
            {
                _suite->records[_suite->record_count - 1].updated = true;
            }

            // a failure is told here, where the listeners are
            if ( (!flags[1]) &&
                 (_suite->listeners) )
            {
                struct dj_test_suite_event_node  view  = {0};
                struct dj_test_suite_event_check check = {0};

                d_internal_test_suite_view(_suite,
                                           _index,
                                           &view);
                check.node    = &view;
                check.text    = (text) ? text : "";
                check.message = message;
                check.file    = file;
                check.line    = (int)flags[3];
                check.values  = (kept) ? kept->values : NULL;
                d_internal_test_suite_fire(_suite,
                                           D_TEST_EVENT_CHECK_FAILED,
                                           &check);
            }
        }

        free(text);
        free(message);
        free(file);

        for (size_t i = 0; i < 4; i++)
        {
            free(sides[i]);
        }

        return whole;
    }
#endif  // D_TEST_SUITE_HAS_ISOLATE || D_INTERNAL_TEST_SUITE_ANY_JOBS

#if ( D_TEST_SUITE_HAS_ISOLATE || D_TEST_SUITE_HAS_JOBS )
#if !defined(_WIN32)
    // isolation and a run's workers are fork's, so never Windows':
    // D_TEST_SUITE_HAS_ISOLATE and D_TEST_SUITE_HAS_JOBS say so, and this
    // says it again where check_crt_calls reads it

    /**
     * @brief Writes all of a buffer to a descriptor.
     *
     * @param[in] _fd      the descriptor.
     * @param[in] _bytes   the bytes.
     * @param[in] _length  how many.
     * @return `true` when all were written.
     */
    static
    bool
    d_internal_test_suite_write_all(
        int         _fd,
        const void* _bytes,
        size_t      _length
    )
    {
        const char* at = (const char*)_bytes;

        // until every byte is written, or the descriptor fails
        while (_length != 0)
        {
            const ssize_t wrote = write(_fd,
                                        at,
                                        _length);

            if (wrote < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }

                return false;
            }

            at      += wrote;
            _length -= (size_t)wrote;
        }

        return true;
    }

#if D_TEST_SUITE_HAS_ISOLATE
    /**
     * @brief The child's side: runs the test, then sends what it recorded.
     *
     * @param[in,out] _suite    the suite, as the fork copied it.
     * @param[in]     _case     the row.
     * @param[in]     _fd       the pipe's writing end.
     * @param[in]     _records  how many records the suite held at the fork.
     */
    static
    void
    d_internal_test_suite_child(
        struct dj_test_suite*           _suite,
        const struct dj_test_case_spec* _case,
        int                             _fd,
        size_t                          _records
    )
    {
        struct dj_test_suite_writer out     = { NULL, 0, 0, false };
        const size_t                index   = _suite->open_test;
        const size_t                checks  = _suite->nodes[index].checks;
        const size_t                failed  =
            _suite->nodes[index].checks_failed;
        const size_t                changes = d_test_scope_changes();
        struct dj_test_fixture* const top   = d_test_fixtures_top();
        const bool                  returned =
            d_internal_test_suite_cases(_suite,
                                        _case);

        // the fixtures it set up, as nothing outlives it; its own changes
        // undone, its cleanups run, and what it leaked judged here, where it
        // was leaked; its directory is left for the parent
        d_test_fixtures_unwind(top);
        d_test_scope_unwind(changes);

        // the parent notes a run with no checker, once
        if (d_test_leak_checker() != D_TEST_LEAK_NONE)
        {
            d_internal_test_suite_close_leaks(_suite,
                                              index,
                                              true);
        }

        const struct dj_test_suite_node* const test = &_suite->nodes[index];
        const int32_t header[7] =
        {
            0x44545354,                           // "DTST"
            (returned) ? 1 : 0,
            (int32_t)(test->checks - checks),
            (int32_t)(test->checks_failed - failed),
            (int32_t)(_suite->record_count - _records),
            (test->planned) ? (int32_t)test->plan : -1,
            ( (test->xfail) ? 1 : 0 ) | ( (test->unsupported) ? 2 : 0 ) |
                ( (test->unresolved) ? 4 : 0 )
        };

        d_internal_test_suite_put(&out,
                                  (const char*)header,
                                  sizeof(header));
        d_internal_test_suite_put_text(&out,
                                       (test->skipped)
                                           ? ( (test->skip_reason)
                                                   ? test->skip_reason
                                                   : "" )
                                           : NULL);
        d_internal_test_suite_put_text(&out,
                                       test->xfail_reason);

        // each record the test made
        for (size_t r = _records; r < _suite->record_count; r++)
        {
            d_internal_test_suite_put_record(&out,
                                             &_suite->records[r]);
        }

        fflush(NULL);

        // the message, whole, or nothing: the parent then says so
        if ( (!out.failed) &&
             (d_internal_test_suite_write_all(_fd,
                                              out.text,
                                              out.length)) )
        {
            _exit(0);
        }

        _exit(1);

        return;
    }

    /**
     * @brief Applies a child's message to the open test, as if it had run
     *        here.
     *
     * @param[in,out] _suite   the suite.
     * @param[in]     _bytes   the message.
     * @param[in]     _length  its length.
     * @param[out]    _ok      `true` when the message was whole.
     * @return what the test function returned.
     */
    static
    bool
    d_internal_test_suite_apply_child(
        struct dj_test_suite* _suite,
        const char*           _bytes,
        size_t                _length,
        bool*                 _ok
    )
    {
        const char* at        = _bytes;
        const char* end       = _bytes + _length;
        int32_t     header[7] = { 0, 0, 0, 0, 0, -1, 0 };
        char*       reason    = NULL;
        char*       xfail     = NULL;
        const size_t index    = _suite->open_test;

        *_ok = false;

        // the header, the skip and the expected failure's reason
        for (size_t i = 0; i < 7; i++)
        {
            if (!d_internal_test_suite_take_int(&at,
                                                end,
                                                &header[i]))
            {
                return false;
            }
        }

        if ( (header[0] != 0x44545354) ||
             (!d_internal_test_suite_take_text(_suite,
                                               &at,
                                               end,
                                               &reason)) )
        {
            return false;
        }

        // the child's marks, settled when the test ends here
        if (!d_internal_test_suite_take_text(_suite,
                                             &at,
                                             end,
                                             &xfail))
        {
            free(reason);

            return false;
        }

        _suite->nodes[index].xfail       = ((header[6] & 1) != 0);
        _suite->nodes[index].unsupported = ((header[6] & 2) != 0);
        _suite->nodes[index].unresolved  = ((header[6] & 4) != 0);

        // the child's unresolved test stops the run here, with stop
        if ( (_suite->nodes[index].unresolved) &&
             (_suite->options.hook_failure == D_TEST_SUITE_HOOK_STOP) )
        {
            _suite->stopped = true;
        }
        free(_suite->nodes[index].xfail_reason);
        _suite->nodes[index].xfail_reason = xfail;

        _suite->nodes[index].checks        += (size_t)header[2];
        _suite->nodes[index].checks_failed += (size_t)header[3];

        // the child's plan, held to when the test ends here
        if (header[5] >= 0)
        {
            _suite->nodes[index].planned = true;
            _suite->nodes[index].plan    = (size_t)header[5];
        }

        if (reason)
        {
            _suite->nodes[index].skipped = true;
            free(_suite->nodes[index].skip_reason);
            _suite->nodes[index].skip_reason = reason;
        }

        // each record, kept as the child kept it, a failure told
        for (int32_t r = 0; r < header[4]; r++)
        {
            // a record cut short: the message is not whole
            if (!d_internal_test_suite_apply_record(_suite,
                                                    index,
                                                    &at,
                                                    end))
            {
                return false;
            }
        }

        *_ok = true;

        return (header[1] != 0);
    }

    /**
     * @brief Reads a child's message until the child closes its end or the
     *        test's time is up.
     *
     * @param[in]     _fd       the pipe's reading end.
     * @param[in]     _limit    the test's limit in milliseconds; 0 for none.
     * @param[in]     _started  when the test started, as d_clock_ns gives it.
     * @param[in,out] _in       the message, as it arrives.
     * @return `true` when the limit was reached first.
     */
    static
    bool
    d_internal_test_suite_collect(
        int                          _fd,
        unsigned long                _limit,
        uint64_t                     _started,
        struct dj_test_suite_writer* _in
    )
    {
        for (;;)
        {
            char          buffer[4096] = {0};
            struct pollfd wait_for     = { 0, POLLIN, 0 };
            int           wait_ms      = -1;

            wait_for.fd = _fd;

            // a limit: what is left of it, or none
            if (_limit != 0)
            {
                const uint64_t spent = (d_clock_ns() - _started) / 1000000u;

                if (spent >= (uint64_t)_limit)
                {
                    return true;
                }

                wait_ms = (int)((uint64_t)_limit - spent);
            }

            const int ready = poll(&wait_for,
                                   1,
                                   wait_ms);

            // interrupted: wait again
            if ( (ready < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            // nothing before the limit
            if (ready == 0)
            {
                return true;
            }

            const ssize_t got = read(_fd,
                                     buffer,
                                     sizeof(buffer));

            // interrupted: read again
            if ( (got < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            // the child's end closed, or the pipe failed
            if (got <= 0)
            {
                return false;
            }

            d_internal_test_suite_put(_in,
                                      buffer,
                                      (size_t)got);
        }
    }

    /**
     * @brief Waits for a child that ended in time and takes its verdict: a
     *        crash, a lost message, or what its test returned.
     *
     * @param[in,out] _suite  the suite, with the test open.
     * @param[in]     _child  the child.
     * @param[in,out] _in     the child's message, which this frees.
     * @return what the test function returned; `true` after a failure this
     *         function counted itself.
     */
    static
    bool
    d_internal_test_suite_reap(
        struct dj_test_suite*        _suite,
        pid_t                        _child,
        struct dj_test_suite_writer* _in
    )
    {
        int status = 0;

        // the child, waiting again when interrupted
        while ( (waitpid(_child,
                         &status,
                         0) < 0) &&
                (errno == EINTR) )
        {
        }

        // a crash fails the test; the run goes on
        if (WIFSIGNALED(status))
        {
            char text[96] = {0};

            (void)snprintf(text,
                           sizeof(text),
                           "crashed: signal %d",
                           WTERMSIG(status));
            (void)d_internal_test_suite_count(_suite,
                                              false,
                                              text,
                                              NULL,
                                              NULL,
                                              0);
            free(_in->text);

            return true;
        }

        bool       whole    = false;
        const bool returned = (_in->failed)
                                  ? false
                                  : d_internal_test_suite_apply_child(
                                        _suite,
                                        _in->text,
                                        _in->length,
                                        &whole);

        free(_in->text);

        // a message lost on the way fails the test
        if (!whole)
        {
            (void)d_internal_test_suite_count(_suite,
                                              false,
                                              "the test's child process "
                                              "ended without its results",
                                              NULL,
                                              NULL,
                                              0);

            return true;
        }

        return returned;
    }

    /**
     * @brief Runs a spec test in a child process, held to its limit.
     *
     * @param[in,out] _suite  the suite, with the test open.
     * @param[in]     _case   the row.
     * @return what the test function returned; `true` after a failure this
     *         function counted itself (a time out, a crash, a lost message),
     *         so the caller adds nothing.
     */
    static
    bool
    d_internal_test_suite_isolate(
        struct dj_test_suite*           _suite,
        const struct dj_test_case_spec* _case
    )
    {
        const size_t                index   = _suite->open_test;
        const unsigned long         limit   = _suite->nodes[index].limit_ms;
        const uint64_t              started = d_clock_ns();
        struct dj_test_suite_writer in      = { NULL, 0, 0, false };
        int                         fds[2]  = { -1, -1 };

        // the run's directory first, so a directory the child makes is one
        // this process finds and removes (test_scope.h)
        (void)d_test_scope_before_fork();
        fflush(NULL);

        // no pipe, or no child: the test runs here
        if (pipe(fds) != 0)
        {
            return d_internal_test_suite_cases(_suite,
                                               _case);
        }

        const pid_t child = fork();

        // no child: the test runs here
        if (child < 0)
        {
            close(fds[0]);
            close(fds[1]);

            return d_internal_test_suite_cases(_suite,
                                               _case);
        }

        // the child runs the test and sends what it recorded
        if (child == 0)
        {
            close(fds[0]);
            d_internal_test_suite_child(_suite,
                                        _case,
                                        fds[1],
                                        _suite->record_count);
        }

        close(fds[1]);

        const bool timeout = d_internal_test_suite_collect(fds[0],
                                                           limit,
                                                           started,
                                                           &in);

        close(fds[0]);

        // in time: the child's verdict
        if (!timeout)
        {
            return d_internal_test_suite_reap(_suite,
                                              child,
                                              &in);
        }

        // past its limit: killed, and failed as timed out
        int  status   = 0;
        char text[96] = {0};

        (void)kill(child,
                   SIGKILL);
        (void)waitpid(child,
                      &status,
                      0);
        (void)snprintf(text,
                       sizeof(text),
                       "timed out: killed at its %lu ms limit",
                       limit);
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          text,
                                          NULL,
                                          NULL,
                                          0);
        free(in.text);

        return true;
    }
#endif  // D_TEST_SUITE_HAS_ISOLATE
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_ISOLATE || D_TEST_SUITE_HAS_JOBS

/**
 * @brief Runs one attempt of a spec test, the open test: once, or again
 *        when it failed and the run's retries allow (section 21).
 *
 * @param[in,out] _suite  the suite, with the test open.
 * @param[in]     _case   the row.
 * @param[in]     _at     where the test stood before its first attempt.
 *
 * The function's return is the test's own verdict: false fails it even when
 * every require held, and a test that made no require is counted as one check
 * of that return, which is what a C++ spec test's bool is.
 */
static
void
d_internal_test_suite_attempt(
    struct dj_test_suite*                        _suite,
    const struct dj_test_case_spec*              _case,
    const struct dj_internal_test_suite_attempt* _at
)
{
    const struct dj_test_suite_node* test   = NULL;
    const size_t                     checks = _at->checks;
    const size_t                     failed = _at->checks_failed;

    // restored, not cleared: a test may run a suite of its own (DTest's own
    // suite does), and the outer test's requires must still reach the outer;
    // a sink installed outside is hidden, and given back, the same way
    struct dj_test_suite*
    outer      = dj_internal_test_suite_current;
    const struct dj_test_check_sink* const outer_sink =
        dj_internal_test_suite_sink;

    dj_internal_test_suite_current = _suite;
    dj_internal_test_suite_sink    = NULL;

    // the test, here or in a child process
    const bool returned =
#if D_TEST_SUITE_HAS_ISOLATE
        (_suite->options.timeout_mode == D_TEST_SUITE_TIMEOUT_ISOLATE)
            ? d_internal_test_suite_isolate(_suite,
                                            _case)
            : d_internal_test_suite_cases(_suite,
                                          _case);
#else
        d_internal_test_suite_cases(_suite,
                                    _case);
#endif  // D_TEST_SUITE_HAS_ISOLATE

    dj_internal_test_suite_current = outer;
    dj_internal_test_suite_sink    = outer_sink;

    // the function may have grown the array: take the node again
    test = &_suite->nodes[_suite->open_test];

    // returning false fails the test, unless a require already did
    if ( (!returned) &&
         (test->checks_failed == failed) )
    {
        d_internal_test_suite_count(_suite,
                                    false,
                                    "the test returned false",
                                    NULL,
                                    NULL,
                                    0);
    }
    else if ( (returned)                &&
              (test->checks == checks)  &&
              (!test->skipped) )
    {
        d_internal_test_suite_count(_suite,
                                    true,
                                    "the test returned true",
                                    NULL,
                                    NULL,
                                    0);
    }

    return;
}

/**
 * @brief Runs one spec test as the open test: an attempt, and another while
 *        it fails and the run's retries allow; then a pass after a failure
 *        is settled as flaky (section 21), and the test ends.
 *
 * @param[in,out] _suite  the suite, with the test just opened.
 * @param[in]     _case   the row.
 */
static
void
d_internal_test_suite_run_case(
    struct dj_test_suite*           _suite,
    const struct dj_test_case_spec* _case
)
{
    const struct dj_test_suite_node* const test =
        &_suite->nodes[_suite->open_test];
    struct dj_internal_test_suite_attempt  at;

    // a test the run did not reach, a paused one, one a failed hook guards,
    // and one a probe keeps from running, run nothing
    if ( (test->not_run)  ||
         (test->paused)   ||
         (test->guarded)  ||
         (test->unmet) )
    {
        d_internal_test_suite_close_test(_suite);

        return;
    }

    // a row with no function fails its test
    if (!_case->fn)
    {
        d_internal_test_suite_count(_suite,
                                    false,
                                    "no test function",
                                    NULL,
                                    NULL,
                                    0);

        return;
    }

    memset(&at,
           0,
           sizeof(at));
    at.checks        = test->checks;
    at.checks_failed = test->checks_failed;
    at.records       = _suite->record_count;
    at.snapshots     = test->snapshots;
    at.planned       = test->planned;
    at.plan          = test->plan;

    // the test, and again while it fails and retries are left
    do
    {
        d_internal_test_suite_attempt(_suite,
                                      _case,
                                      &at);
    }
    while (d_internal_test_suite_retry(_suite,
                                       &at));

    d_internal_test_suite_settle_flaky(_suite,
                                       &at);

    // the test ends as it returns, so its time leaves out what comes next
    d_internal_test_suite_close_test(_suite);

    return;
}

/**
 * @brief The order a spec run takes a module's blocks or a block's tests
 *        in: as written, or shuffled by the suite's seed (d_test_order).
 *
 * @warning Allocates when the run shuffles: free the result.
 *
 * @param[in] _count  how many.
 * @param[in] _seed   the seed; 0 for as written, and no allocation.
 * @param[in] _outer  the module's name, the scope's first part.
 * @param[in] _inner  the block's name for its tests, or `NULL` for the
 *                    module's blocks.
 * @return the order, or `NULL` for as written: no shuffle, or none to be had
 *         (no memory, or a scope too long), which the run then takes.
 */
static
size_t*
d_internal_test_suite_order(
    size_t      _count,
    uint32_t    _seed,
    const char* _outer,
    const char* _inner
)
{
    // as written: nothing to keep
    if ( (_seed == 0u) ||
         (_count < 2u) )
    {
        return NULL;
    }

    char          scope[512] = {0};
    size_t* const order      = (size_t*)malloc(_count * sizeof(size_t));
    const int     written    = (_inner)
                                   ? snprintf(scope,
                                              sizeof(scope),
                                              "%s/%s",
                                              (_outer) ? _outer : "",
                                              _inner)
                                   : snprintf(scope,
                                              sizeof(scope),
                                              "%s",
                                              (_outer) ? _outer : "");

    // no memory, or a scope cut short: as written
    if ( (!order)       ||
         (written < 0)  ||
         ((size_t)written >= sizeof(scope)) )
    {
        free(order);

        return NULL;
    }

    d_test_order(order,
                 _count,
                 _seed,
                 scope);

    return order;
}

// fn_test_suite_name_at
//   function pointer: the name of the thing a run's order numbers `_index`,
// in an array of specs.
typedef const char* (*fn_test_suite_name_at)(const void* _items,
                                             size_t      _index);

/**
 * @brief A module's name in an array of module specs.
 *
 * @param[in] _items  the array.
 * @param[in] _index  the module.
 * @return its name, or `NULL`.
 */
static
const char*
d_internal_test_suite_module_name_at(
    const void* _items,
    size_t      _index
)
{
    return ((const struct dj_test_module_spec* const*)_items)[_index]->name;
}

/**
 * @brief A block's name in a module's array of block specs.
 *
 * @param[in] _items  the array.
 * @param[in] _index  the block.
 * @return its name, or `NULL`.
 */
static
const char*
d_internal_test_suite_block_name_at(
    const void* _items,
    size_t      _index
)
{
    return ((const struct dj_test_block_spec*)_items)[_index].name;
}

/**
 * @brief A test's name in a block's array of test specs.
 *
 * @param[in] _items  the array.
 * @param[in] _index  the test.
 * @return its name, or `NULL`.
 */
static
const char*
d_internal_test_suite_test_name_at(
    const void* _items,
    size_t      _index
)
{
    return ((const struct dj_test_case_spec*)_items)[_index].name;
}

/**
 * @brief Moves the things an order numbers that hold a test that failed last
 *        time to its front, each group keeping its order.
 *
 * @param[in,out] _order    the order, a number a thing.
 * @param[in]     _count    how many.
 * @param[in]     _first    the state the failures are read from.
 * @param[in]     _outer    the scope's first part: "" for a run's modules,
 *                          the module's name for its blocks and its tests.
 * @param[in]     _inner    the block's name for its tests, or `NULL`.
 * @param[in]     _name_at  the name of a thing.
 * @param[in]     _items    the things.
 * @return `false` when there was no memory, the order as it was.
 */
static
bool
d_internal_test_suite_failures_first(
    size_t*                     _order,
    size_t                      _count,
    const struct dj_test_state* _first,
    const char*                 _outer,
    const char*                 _inner,
    fn_test_suite_name_at       _name_at,
    const void*                 _items
)
{
    size_t* const held  = (size_t*)malloc(_count * sizeof(size_t));
    size_t        front = 0;
    size_t        back  = 0;

    // no memory: the order as it was
    if (!held)
    {
        return false;
    }

    // each thing's path, and whether it holds a failure
    for (size_t i = 0; i < _count; i++)
    {
        const char* const name   = _name_at(_items,
                                            _order[i]);
        char              path[512] = {0};
        const int         written = snprintf(
                                        path,
                                        sizeof(path),
                                        "%s%s%s%s%s",
                                        (_outer) ? _outer : "",
                                        ( (_outer) &&
                                          (_outer[0] != '\0') ) ? "/" : "",
                                        (_inner) ? _inner : "",
                                        (_inner) ? "/" : "",
                                        (name) ? name : "");

        // a failure first; a path too long stays in its place
        if ( (written > 0)                     &&
             ((size_t)written < sizeof(path))  &&
             (d_test_state_failed_at(_first,
                                     path)) )
        {
            _order[front++] = _order[i];
        }
        else
        {
            held[back++] = _order[i];
        }
    }

    // the rest after the failures, in their order
    for (size_t i = 0; i < back; i++)
    {
        _order[front + i] = held[i];
    }

    free(held);

    return true;
}

/**
 * @brief The order a spec run takes a level's things in: as written or
 *        shuffled (d_internal_test_suite_order), then, with a failed-first
 *        state, those holding last time's failures first.
 *
 * @warning Allocates when the order is not as written: free the result.
 *
 * @param[in] _count    how many.
 * @param[in] _seed     the seed; 0 for as written.
 * @param[in] _first    the state for a failed-first order, or `NULL`.
 * @param[in] _outer    the module's name, or "" for a run's modules.
 * @param[in] _inner    the block's name for its tests, or `NULL`.
 * @param[in] _name_at  the name of a thing.
 * @param[in] _items    the things.
 * @return the order, or `NULL` for as written.
 */
static
size_t*
d_internal_test_suite_arrange(
    size_t                      _count,
    uint32_t                    _seed,
    const struct dj_test_state* _first,
    const char*                 _outer,
    const char*                 _inner,
    fn_test_suite_name_at       _name_at,
    const void*                 _items
)
{
    size_t* order = d_internal_test_suite_order(_count,
                                                _seed,
                                                _outer,
                                                _inner);

    // no failures to put first
    if ( (!_first) ||
         (_count < 2u) )
    {
        return order;
    }

    // as written, made an order to move
    if (!order)
    {
        order = (size_t*)malloc(_count * sizeof(size_t));

        if (!order)
        {
            return NULL;
        }

        for (size_t i = 0; i < _count; i++)
        {
            order[i] = i;
        }
    }

    (void)d_internal_test_suite_failures_first(order,
                                               _count,
                                               _first,
                                               _outer,
                                               _inner,
                                               _name_at,
                                               _items);

    return order;
}

/**
 * @brief A test's name for a case of its row's: the row's name, and the
 *        case's in brackets, name[case] (test_each.h).
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _test   the row.
 * @param[in] _index  the case.
 * @return the name, or `NULL` with no memory.
 */
static
char*
d_internal_test_suite_case_name(
    const struct dj_test_case_spec* _test,
    size_t                          _index
)
{
    struct dj_test_each_cursor cursor = d_test_each_cursor(_test->each,
                                                           false);
    const char* const          name   = (_test->name) ? _test->name : "";

    // the case's name, or its index where the source has not the case
    if (!d_test_each_seek(&cursor,
                          _index))
    {
        (void)snprintf(cursor.name,
                       sizeof(cursor.name),
                       "%lu",
                       (unsigned long)_index);
    }

    d_test_each_close(&cursor);

    const size_t room = strlen(name) + strlen(cursor.name) + 3u;
    char* const  text = (char*)malloc(room);

    // name[case]
    if (text)
    {
        (void)snprintf(text,
                       room,
                       "%s[%s]",
                       name,
                       cursor.name);
    }

    return text;
}

/**
 * @brief Runs one test of a spec block, when the filter selects it, opening
 *        the module and the block first where they are not open.
 *
 * @param[in,out] _suite        the suite.
 * @param[in]     _module       the module's spec.
 * @param[in]     _block        the block's spec.
 * @param[in]     _test         the row.
 * @param[in]     _name         the test's name: the row's, or name[case].
 * @param[in]     _case         the case it runs, or NONE for every case.
 * @param[in,out] _block_open   whether the block is open; set when it opens.
 * @param[in,out] _module_open  whether the module is open; set when it opens.
 * @return `false` when a node could not be opened, which ends the module.
 */
static
bool
d_internal_test_suite_add_test(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    const struct dj_test_case_spec*   _test,
    const char*                       _name,
    size_t                            _case,
    bool*                             _block_open,
    bool*                             _module_open
)
{
    char* const tags   = d_internal_test_suite_spec_tags(_suite,
                                                         _module,
                                                         _block,
                                                         _test);
    bool        picked =
        d_internal_test_suite_selected(_suite->options.filter,
                                       d_internal_test_suite_rerun(_suite),
                                       _module->name,
                                       _block->name,
                                       _name,
                                       tags);

    // a focused run leaves out the tests focus does not tag, and counts them
    if ( (picked)         &&
         (_suite->focus)  &&
         (!d_internal_test_suite_focused(tags)) )
    {
        picked = false;
        _suite->unfocused++;
    }

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
    // a jobs run collects the test, to hand it out (section 25)
    if ( (picked) &&
         (_suite->jobs_plan) )
    {
        const bool kept = d_internal_test_suite_jobs_plan(_suite,
                                                          _module,
                                                          _block,
                                                          _test,
                                                          _name,
                                                          _case,
                                                          tags);

        free(tags);

        return kept;
    }
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

    free(tags);

    // a test the filter leaves out opens nothing
    if (!picked)
    {
        return true;
    }

    // the module opens with its first selected test, with its hooks
    if (!*_module_open)
    {
        _suite->next_setup    = _module->setup;
        _suite->next_teardown = _module->teardown;
        _suite->row_tags      = _module->tags;
        *_module_open = d_internal_test_suite_open(
                            _suite,
                            D_INTERNAL_TEST_SUITE_KIND_MODULE,
                            _module->name,
                            _module->descriptor);
    }

    // the block opens with its first selected test, with its hooks
    if (!*_block_open)
    {
        _suite->pending.setup       = _block->setup;
        _suite->pending.teardown    = _block->teardown;
        _suite->pending.before_each = _block->before_each;
        _suite->pending.after_each  = _block->after_each;
        _suite->row_tags            = _block->tags;
        *_block_open =
            d_internal_test_suite_open(_suite,
                                       D_INTERNAL_TEST_SUITE_KIND_BLOCK,
                                       _block->name,
                                       _block->descriptor);
    }

    // the row's own limit and tags, for the test it opens
    _suite->row_limit = _test->timeout_ms;
    _suite->row_tags  = _test->tags;

    const bool held = ( (*_module_open)  &&
                        (*_block_open)   &&
                        (d_internal_test_suite_open(
                             _suite,
                             D_INTERNAL_TEST_SUITE_KIND_TEST,
                             _name,
                             _test->descriptor)) );

    _suite->row_limit = 0;

    // a node that could not be opened ends the module
    if (held)
    {
        _suite->row_case = _case;
        d_internal_test_suite_run_case(_suite,
                                       _test);
        _suite->row_case = D_INTERNAL_TEST_SUITE_NONE;
    }

    return held;
}

/**
 * @brief Runs a spec row: one test, or, for a row run for each case of a
 *        table in a run of a test a case, a test for each case, name[case]
 *        (test_each.h).
 *
 * @param[in,out] _suite        the suite.
 * @param[in]     _module       the module's spec.
 * @param[in]     _block        the block's spec.
 * @param[in]     _test         the row.
 * @param[in,out] _block_open   whether the block is open; set when it opens.
 * @param[in,out] _module_open  whether the module is open; set when it opens.
 * @return `false` when a node could not be opened, or a name made, which
 *         ends the module.
 *
 * A table with no case runs as one test, which is skipped.
 */
static
bool
d_internal_test_suite_add_row(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    const struct dj_test_case_spec*   _test,
    bool*                             _block_open,
    bool*                             _module_open
)
{
    const size_t cases = ( (_test->each) &&
                           (_suite->options.each == D_TEST_EACH_TESTS) )
                             ? d_test_each_count(_test->each)
                             : 0u;
    bool         held  = true;

    // one test
    if (cases == 0u)
    {
        return d_internal_test_suite_add_test(_suite,
                                              _module,
                                              _block,
                                              _test,
                                              _test->name,
                                              D_INTERNAL_TEST_SUITE_NONE,
                                              _block_open,
                                              _module_open);
    }

    // a test a case
    for (size_t i = 0; ( (held) && (i < cases) ); i++)
    {
        char* const name = d_internal_test_suite_case_name(_test,
                                                           i);

        // no memory for its name
        if (!name)
        {
            _suite->error = true;

            return false;
        }

        held = d_internal_test_suite_add_test(_suite,
                                              _module,
                                              _block,
                                              _test,
                                              name,
                                              i,
                                              _block_open,
                                              _module_open);
        free(name);
    }

    return held;
}

/**
 * @brief Runs a spec block's tests the filter selects, in the run's order,
 *        opening the module and the block with the first.
 *
 * @param[in,out] _suite        the suite.
 * @param[in]     _module       the module's spec.
 * @param[in]     _block        the block's spec.
 * @param[in,out] _module_open  whether the module is open; set when it opens.
 * @return `false` when a node could not be opened, which ends the module.
 */
static
bool
d_internal_test_suite_add_block(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    bool*                             _module_open
)
{
    size_t* const order      = d_internal_test_suite_arrange(
                                   _block->count,
                                   _suite->order_seed,
                                   d_internal_test_suite_first(_suite),
                                   _module->name,
                                   _block->name,
                                   d_internal_test_suite_test_name_at,
                                   _block->tests);
    bool          block_open = false;
    bool          held       = true;

    // each row of the block, in the run's order
    for (size_t i = 0; ( (held) && (i < _block->count) ); i++)
    {
        held = d_internal_test_suite_add_row(
                   _suite,
                   _module,
                   _block,
                   &_block->tests[(order) ? order[i] : i],
                   &block_open,
                   _module_open);
    }

    free(order);

    return held;
}

/*
d_test_suite_add_module
  Modules and blocks open lazily, at their first selected test, so a filter
leaves no empty headings behind it. A shuffled run takes the blocks, and each
block's tests, in the order its seed gives (d_test_order); a failed-first run
then puts those holding last time's failures first.
*/
bool
d_test_suite_add_module(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module
)
{
    // parameter validation
    if ( (!_suite) ||
         (!_module) )
    {
        return false;
    }

    size_t* const order       = d_internal_test_suite_arrange(
                                    _module->count,
                                    _suite->order_seed,
                                    d_internal_test_suite_first(_suite),
                                    _module->name,
                                    NULL,
                                    d_internal_test_suite_block_name_at,
                                    _module->blocks);
    bool          module_open = false;
    bool          held        = true;

    _suite->spec_open = true;

    // each block of the spec, in the run's order
    for (size_t i = 0; ( (held) && (i < _module->count) ); i++)
    {
        held = d_internal_test_suite_add_block(
                   _suite,
                   _module,
                   &_module->blocks[(order) ? order[i] : i],
                   &module_open);
    }

    _suite->spec_open = false;
    free(order);

    return ( (held) &&
             (!_suite->error) );
}


//==============================================================================
// 5.  REPORT
//==============================================================================

/**
 * @brief A test's verdict word, as the report and the table print it.
 *
 * @param[in] _test  a test node.
 * @return "NOT RUN" (reached after the run stopped), "SKIP", "XFAIL" (an
 *         expected failure), "QUARANTINED" (a failure in quarantine) or
 *         "UNRESOLVED" (a fixture it asked for could not be up),
 *         "FAIL" (a failed check, or no check at all), "XPASS" (an
 *         unexpected pass the run lets through), "FLAKY" (a pass after a
 *         failure, which the run lets through) or "PASS".
 */
static
const char*
d_internal_test_suite_verdict(
    const struct dj_test_suite_node* _test
)
{
    // a test the run did not reach has no verdict of its own
    if (_test->not_run)
    {
        return "NOT RUN";
    }

    // a skipped test is neither passed nor failed; an expected failure,
    // and one in quarantine, says so
    if (_test->skipped)
    {
        return (_test->outcome == D_TEST_OUTCOME_XFAIL)       ? "XFAIL"
             : (_test->outcome == D_TEST_OUTCOME_QUARANTINED) ? "QUARANTINED"
             : (_test->outcome == D_TEST_OUTCOME_UNRESOLVED)  ? "UNRESOLVED"
                                                              : "SKIP";
    }

    // a failed check, or no check at all, fails the test
    if ( (_test->checks_failed != 0) ||
         (_test->checks == 0) )
    {
        return "FAIL";
    }

    return (_test->outcome == D_TEST_OUTCOME_XPASS) ? "XPASS"
         : (_test->outcome == D_TEST_OUTCOME_FLAKY) ? "FLAKY"
                                                    : "PASS";
}

/**
 * @brief A test's time, in nanoseconds.
 *
 * @param[in] _test    a test node.
 * @param[in] _now_ns  the report's moment, which ends a test still open.
 * @return the time, or 0 for a test that was not timed.
 */
static
double
d_internal_test_suite_elapsed(
    const struct dj_test_suite_node* _test,
    uint64_t                         _now_ns
)
{
    // an untimed test has no time
    if (!_test->timed)
    {
        return 0.0;
    }

    // a test still open ends at the report's moment
    if (!_test->closed)
    {
        return (_now_ns >= _test->started_ns)
                   ? (double)(_now_ns - _test->started_ns)
                   : 0.0;
    }

    return (double)_test->elapsed_ns;
}

/**
 * @brief The time of the tests beneath a heading.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @param[in] _now_ns   the report's moment.
 * @return the sum of their times.
 */
static
double
d_internal_test_suite_span_elapsed(
    const struct dj_test_suite* _suite,
    size_t                      _heading,
    uint64_t                    _now_ns
)
{
    const int rank = _suite->nodes[_heading].kind;
    double    sum  = 0.0;

    // each node until the next heading of this rank or above
    for (size_t i = _heading + 1; i < _suite->node_count; i++)
    {
        // a heading of this rank or above ends the span
        if (_suite->nodes[i].kind <= rank)
        {
            break;
        }

        sum += d_internal_test_suite_elapsed(&_suite->nodes[i],
                                             _now_ns);
    }

    return sum;
}

/**
 * @brief Prints a time, " (1.234 ms)", when the report is timed.
 *
 * @param[in] _out  the destination.
 * @param[in] _ns   the time.
 */
static
void
d_internal_test_suite_put_time(
    const struct dj_test_suite_out* _out,
    double                          _ns
)
{
    char text[48] = {0};

    // an untimed report prints no time
    if (!_out->timing)
    {
        return;
    }

    (void)d_test_suite_format_time(_ns,
                                   _out->time_unit,
                                   text,
                                   sizeof(text));
    d_internal_test_suite_out_printf(_out,
                                     " (%s)",
                                     text);

    return;
}

/**
 * @brief Prints a verdict word, in its colour when the report has colour.
 *
 * @param[in] _out   the destination.
 * @param[in] _word  "PASS", "FAIL", "SKIP", "NOT RUN", or a result.
 */
static
void
d_internal_test_suite_put_verdict(
    const struct dj_test_suite_out* _out,
    const char*                     _word
)
{
    // plain, without colour
    if (!_out->color)
    {
        d_internal_test_suite_out_puts(_out,
                                       _word);

        return;
    }

    // a pass green, a failure or an error red, the rest (a flaky pass
    // among them) as a skip
    d_internal_test_suite_out_puts(_out,
                                   (_word[0] == 'P') ? D_TEST_SUITE_SGR_PASS
                                 : (strcmp(_word,
                                           "FLAKY") == 0)
                                                     ? D_TEST_SUITE_SGR_SKIP
                                 : (_word[0] == 'F') ? D_TEST_SUITE_SGR_FAIL
                                 : (_word[0] == 'E') ? D_TEST_SUITE_SGR_FAIL
                                 : D_TEST_SUITE_SGR_SKIP);
    d_internal_test_suite_out_puts(_out,
                                   _word);
    d_internal_test_suite_out_puts(_out,
                                   D_TEST_SUITE_SGR_RESET);

    return;
}

/**
 * @brief Counts what a suite recorded.
 *
 * @param[in]  _suite    the suite.
 * @param[in]  _now_ns   the report's moment, which ends a test still open.
 * @param[out] _summary  the counts.
 */
static
void
d_internal_test_suite_tally(
    const struct dj_test_suite* _suite,
    uint64_t                    _now_ns,
    struct dj_test_summary*     _summary
)
{
    memset(_summary,
           0,
           sizeof(*_summary));

    const struct dj_test_suite_node* node = NULL;

    // each node, once
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        node = &_suite->nodes[i];

        // a module counts once; a test by its verdict
        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            _summary->modules++;
        }
        else if ( (node->kind == D_INTERNAL_TEST_SUITE_KIND_TEST) &&
                  (!node->omitted) )
        {
            _summary->tests++;
            _summary->checks        += node->checks;
            _summary->checks_failed += node->checks_failed;
            _summary->elapsed_ns    += d_internal_test_suite_elapsed(node,
                                                                     _now_ns);

            // not run, a skip, a failure or a pass
            if (node->not_run)
            {
                _summary->tests_not_run++;
            }
            else if (node->skipped)
            {
                _summary->tests_skipped++;
                _summary->tests_xfail +=
                    (node->outcome == D_TEST_OUTCOME_XFAIL) ? 1u : 0u;
                _summary->tests_unsup +=
                    (node->outcome == D_TEST_OUTCOME_UNSUPPORTED) ? 1u : 0u;
                _summary->tests_quarantined +=
                    (node->outcome == D_TEST_OUTCOME_QUARANTINED) ? 1u : 0u;
            }
            else if (strcmp(d_internal_test_suite_verdict(node),
                            "FAIL") == 0)
            {
                _summary->tests_failed++;
            }

            // an unexpected pass, a flaky test, failed or let through, and
            // an unresolved one, skipped or failed
            _summary->tests_xpass +=
                (node->outcome == D_TEST_OUTCOME_XPASS) ? 1u : 0u;
            _summary->tests_flaky +=
                (node->outcome == D_TEST_OUTCOME_FLAKY) ? 1u : 0u;
            _summary->tests_unresolved +=
                (node->outcome == D_TEST_OUTCOME_UNRESOLVED) ? 1u : 0u;

            // a test tagged focus, in a run that forbids it (section 26)
            _summary->tests_focus_forbidden +=
                ( (_suite->options.focus_fails) &&
                  (d_internal_test_suite_focused(node->tags)) ) ? 1u : 0u;
        }
    }

    _summary->tests_unfocused = _suite->unfocused;

    // each kept check that rewrote its expected text
    for (size_t r = 0; r < _suite->record_count; r++)
    {
        if (_suite->records[r].updated)
        {
            _summary->checks_updated++;
        }
    }

    return;
}

/**
 * @brief Prints one kept check beneath its test.
 *
 * @param[in] _out     the destination.
 * @param[in] _record  the check.
 */
static
void
d_internal_test_suite_print_record(
    const struct dj_test_suite_out*    _out,
    const struct dj_test_suite_record* _record
)
{
    d_internal_test_suite_out_printf(_out,
                                     "          %s ",
                                     (_record->result) ? "ok  " : "FAIL");

    // where the check was made, when the macro knew
    if (_record->file)
    {
        d_internal_test_suite_out_printf(_out,
                                         "%s:%d: ",
                                         _record->file,
                                         _record->line);
    }

    d_internal_test_suite_out_printf(_out,
                                     "%s",
                                     (_record->text) ? _record->text : "");

    // the check's message, when it has one
    if (_record->message)
    {
        d_internal_test_suite_out_printf(_out,
                                         " - %s",
                                         _record->message);
    }

    d_internal_test_suite_out_putc(_out,
                                   '\n');

    // its values, beneath it, each side its own line
    if (_record->values)
    {
        char* const lines = d_internal_test_values_lines(_record->values,
                                                         "               ");

        if (lines)
        {
            d_internal_test_suite_out_printf(_out,
                                             "%s",
                                             lines);
            free(lines);
        }
    }

    return;
}

/**
 * @brief Whether a test beneath a heading failed, or, with `_skips`, failed
 *        or was skipped.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @param[in] _skips    whether a skipped test counts.
 * @return `true` for such a test before the next heading of the heading's
 *         rank or above.
 */
static
bool
d_internal_test_suite_beneath(
    const struct dj_test_suite* _suite,
    size_t                      _heading,
    bool                        _skips
)
{
    const int rank = _suite->nodes[_heading].kind;

    // each node until the next heading of this rank or above
    for (size_t i = _heading + 1; i < _suite->node_count; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // a heading of this rank or above ends the heading's span
        if (node->kind <= rank)
        {
            break;
        }

        // only tests have verdicts; a paused test left out has none
        if ( (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST) ||
             (node->omitted) )
        {
            continue;
        }

        const char* const word = d_internal_test_suite_verdict(node);

        // a failure or a flaky pass, or a skip or a mark's verdict when
        // skips count
        if ( (word[0] == 'F') ||
             ( (_skips) &&
               ( (word[0] == 'S')  ||
                 (word[0] == 'X')  ||
                 (word[0] == 'Q')  ||
                 (word[0] == 'U') ) ) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a heading holds a test the report lists.
 *
 * @param[in] _suite    the suite.
 * @param[in] _heading  a module or block node.
 * @return `true` when the options list every test, or when a test beneath the
 *         heading did not pass.
 */
static
bool
d_internal_test_suite_heading_listed(
    const struct dj_test_suite* _suite,
    size_t                      _heading
)
{
    // every heading is listed unless the report lists failures only
    if (_suite->options.show != D_TEST_SUITE_SHOW_FAILURES)
    {
        return true;
    }

    return d_internal_test_suite_beneath(_suite,
                                         _heading,
                                         true);
}

/**
 * @brief Prints a note, a line of output per line of its text.
 *
 * @param[in] _out     the destination.
 * @param[in] _text    the note; may be `NULL`.
 * @param[in] _indent  the columns before "note", which the lines after the
 *                     first keep, plus the word's own width.
 *
 * A final newline ends the note rather than opening an empty line.
 */
static
void
d_internal_test_suite_print_note(
    const struct dj_test_suite_out* _out,
    const char*                     _text,
    int                             _indent
)
{
    const char* line  = (_text) ? _text : "";
    bool        first = true;

    // one output line per line of the note
    for (;;)
    {
        const char* const end    = strchr(line,
                                          '\n');
        const size_t      length = (end) ? (size_t)(end - line) : strlen(line);

        d_internal_test_suite_out_printf(_out,
                                         "%*s%s%.*s\n",
                                         _indent,
                                         "",
                                         (first) ? "note " : "     ",
                                         (int)length,
                                         line);

        first = false;

        // the text ends here, or at a final newline, which opens no line
        if ( (!end) ||
             (end[1] == '\0') )
        {
            break;
        }

        line = end + 1;
    }

    return;
}

/**
 * @brief Prints a module's or block's heading, when a test beneath it is
 *        listed: its name, a module's descriptor, and its time.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _out    the destination.
 * @param[in]  _index  the module or block.
 * @param[in]  _kept   whether the node has kept records.
 * @param[out] _notes  whether the node's notes are printed.
 * @return whether the heading is listed.
 *
 * A heading's notes cost a scan of its tests, which only a heading that has
 * notes pays.
 */
static
bool
d_internal_test_suite_print_heading(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _index,
    bool                            _kept,
    bool*                           _notes
)
{
    const struct dj_test_suite_node* const node = &_suite->nodes[_index];

    *_notes = false;

    // a heading with nothing listed beneath it is left out
    if (!d_internal_test_suite_heading_listed(_suite,
                                              _index))
    {
        return false;
    }

    // a module's heading carries its descriptor; either, its time
    if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
    {
        d_internal_test_suite_out_printf(
            _out,
            "\nmodule %s%s%s",
            node->name,
            (node->descriptor) ? " - " : "",
            (node->descriptor) ? node->descriptor : "");
    }
    else
    {
        d_internal_test_suite_out_printf(_out,
                                         "  block %s",
                                         node->name);
    }

    d_internal_test_suite_put_time(
        _out,
        d_internal_test_suite_span_elapsed(_suite,
                                           _index,
                                           _out->now_ns));
    d_internal_test_suite_out_putc(_out,
                                   '\n');

    // a heading pays for a scan of its tests only when it has notes
    if (_kept)
    {
        *_notes = ( (_suite->options.show == D_TEST_SUITE_SHOW_CHECKS) ||
                    (d_internal_test_suite_beneath(_suite,
                                                   _index,
                                                   false)) );
    }

    return true;
}

/**
 * @brief Prints a node's line: a module's or block's heading, or a test's
 *        verdict, as the options list it.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _out    the destination.
 * @param[in]  _index  the node.
 * @param[in]  _kept   whether the node has kept records.
 * @param[out] _notes  whether the node's notes are printed.
 * @return whether the node is listed, and so its kept checks with it.
 */
static
bool
d_internal_test_suite_print_node(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _index,
    bool                            _kept,
    bool*                           _notes
)
{
    const struct dj_test_suite_node* const node  = &_suite->nodes[_index];
    const bool                             every =
        (_suite->options.show == D_TEST_SUITE_SHOW_CHECKS);

    // a heading: listed, and its notes, by the tests beneath it
    if (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST)
    {
        return d_internal_test_suite_print_heading(_suite,
                                                   _out,
                                                   _index,
                                                   _kept,
                                                   _notes);
    }

    // a test left out of the report, paused or not picked, prints nothing
    if (node->omitted)
    {
        *_notes = false;

        return false;
    }

    const char* const word   = d_internal_test_suite_verdict(node);
    const bool        listed =
        ( (_suite->options.show != D_TEST_SUITE_SHOW_FAILURES)  ||
          (word[0] == 'F')                                      ||
          (word[0] == 'S')                                      ||
          (word[0] == 'X')                                      ||
          (word[0] == 'Q')                                      ||
          (word[0] == 'U') );

    // a failure's notes, a flaky test's, a marked test's, which say what
    // the mark met, one in quarantine's, and an unresolved one's
    *_notes = ( (listed) &&
                ( (every)           ||
                  (word[0] == 'F')  ||
                  (word[0] == 'X')  ||
                  (word[0] == 'Q')  ||
                  (word[0] == 'U') ) );

    // an unlisted test prints nothing, nor its checks
    if (!listed)
    {
        return false;
    }

    d_internal_test_suite_out_puts(_out,
                                   "    [");
    d_internal_test_suite_put_verdict(_out,
                                      word);
    d_internal_test_suite_out_printf(_out,
                                     "] %s",
                                     node->name);

    // a skip gives its reason; a test with no checks says so; a test the
    // run did not reach says nothing more
    if (node->not_run)
    {
        d_internal_test_suite_out_putc(_out,
                                       '\n');

        return true;
    }
    else if (node->skipped)
    {
        d_internal_test_suite_out_printf(
            _out,
            ": %s",
            (node->skip_reason) ? node->skip_reason : "skipped");
    }
    else if (node->checks == 0)
    {
        d_internal_test_suite_out_printf(_out,
                                         ": no checks");
    }

    d_internal_test_suite_put_time(_out,
                                   d_internal_test_suite_elapsed(node,
                                                                 _out->now_ns));
    d_internal_test_suite_out_putc(_out,
                                   '\n');

    return true;
}

/**
 * @brief Prints the tree: headings, tests and their kept checks.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 *
 * Walks the nodes and the records in step; a record belongs to the node it
 * names, and every record of a node follows that node and precedes the next
 * node's. A heading's records are notes; a test's are checks and notes, in
 * the order they were made.
 */
static
void
d_internal_test_suite_print_tree(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
)
{
    size_t r = 0;

    // the nodes and the records in step
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        // whether this node has records, which follow it
        const bool kept = ( (r < _suite->record_count) &&
                            (_suite->records[r].node == i) );

        bool       notes  = false;
        const bool listed = d_internal_test_suite_print_node(_suite,
                                                             _out,
                                                             i,
                                                             kept,
                                                             &notes);

        // a module's notes sit at its blocks' depth, a block's at its tests'
        const int indent =
            (_suite->nodes[i].kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
                ? 2
            : (_suite->nodes[i].kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
                ? 4
                : 10;

        // the records of this node, which follow it
        while ( (r < _suite->record_count) &&
                (_suite->records[r].node == i) )
        {
            const struct dj_test_suite_record* const record =
                &_suite->records[r];

            // a note prints by its own rule; a check with its node
            if (record->note)
            {
                // the node's notes were asked for
                if (notes)
                {
                    d_internal_test_suite_print_note(_out,
                                                     record->text,
                                                     indent);
                }
            }
            else if (listed)
            {
                d_internal_test_suite_print_record(_out,
                                                   record);
            }

            r++;
        }
    }

    return;
}

/**
 * @brief The columns a table cell takes once escaped.
 *
 * @param[in] _text  the cell's text; may be `NULL`.
 * @return its display width: the escape turns a bar and a newline into one
 *         column each, as the width counts them, and drops a carriage
 *         return, which the width does not count.
 */
static
size_t
d_internal_test_suite_cell_length(
    const char* _text
)
{
    return (_text) ? d_internal_test_suite_display_width(_text,
                                                         strlen(_text))
                   : 0;
}

/**
 * @brief Prints a table cell, escaped as test_defaults.hpp's pipe_escape
 *        does, and padded to a width in display columns: "| " text padding
 *        " ".
 *
 * @param[in] _out    the destination.
 * @param[in] _text   the cell's text; may be `NULL`.
 * @param[in] _width  the column's width.
 */
static
void
d_internal_test_suite_cell(
    const struct dj_test_suite_out* _out,
    const char*                     _text,
    size_t                          _width
)
{
    d_internal_test_suite_out_puts(_out,
                                   "| ");

    size_t length = d_internal_test_suite_cell_length(_text);

    // every byte, with the table's separator replaced
    while ( (_text) &&
            (*_text) )
    {
        // a bar would end the cell: it prints as a slash
        if (*_text == '|')
        {
            d_internal_test_suite_out_putc(_out,
                                           '/');
        }
        else if (*_text == '\n')
        {
            d_internal_test_suite_out_putc(_out,
                                           ' ');
        }
        else if (*_text != '\r')
        {
            d_internal_test_suite_out_putc(_out,
                                           *_text);
        }

        _text++;
    }

    // pad the cell to its column's width, in display columns
    for (; length < _width; length++)
    {
        d_internal_test_suite_out_putc(_out,
                                       ' ');
    }

    d_internal_test_suite_out_putc(_out,
                                   ' ');

    return;
}

/**
 * @brief The widths of a module's results table: each column as wide as its
 *        header or its widest cell, in display columns.
 *
 * @param[in]  _suite  the suite.
 * @param[in]  _out    the destination, whose timing and clock give a timed
 *                     test's cell.
 * @param[in]  _first  the module's node.
 * @param[in]  _end    the node after the module's last.
 * @param[out] _width  the four columns' widths: RESULT, #, TEST, DESCRIPTION.
 */
static
void
d_internal_test_suite_table_widths(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _first,
    size_t                          _end,
    size_t                          _width[5]
)
{
    size_t n = 0;

    // each column as wide as its header: "RESULT", "#", "TEST", "DESCRIPTION"
    // and, when the report is timed, "TIME"
    _width[0] = 6;
    _width[1] = 1;
    _width[2] = 4;
    _width[3] = 11;
    _width[4] = 4;

    // the widths: each column as wide as its widest cell
    for (size_t i = _first; i < _end; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // only tests have rows; a paused test left out has none
        if ( (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST) ||
             (node->omitted) )
        {
            continue;
        }

        char number[24] = {0};

        n++;
        snprintf(number,
                 sizeof(number),
                 "%lu",
                 (unsigned long)n);

        // the number column
        if (strlen(number) > _width[1])
        {
            _width[1] = strlen(number);
        }

        // the name column
        if (d_internal_test_suite_cell_length(node->name) > _width[2])
        {
            _width[2] = d_internal_test_suite_cell_length(node->name);
        }

        // the descriptor column
        if (d_internal_test_suite_cell_length(node->descriptor) > _width[3])
        {
            _width[3] = d_internal_test_suite_cell_length(node->descriptor);
        }

        // the result column, which a test not run widens
        if (strlen(d_internal_test_suite_verdict(node)) > _width[0])
        {
            _width[0] = strlen(d_internal_test_suite_verdict(node));
        }

        // the time column, when the report is timed
        if (_out->timing)
        {
            char         time[48] = {0};
            const size_t length   =
                d_test_suite_format_time(
                    d_internal_test_suite_elapsed(node,
                                                  _out->now_ns),
                    _out->time_unit,
                    time,
                    sizeof(time));

            if (length > _width[4])
            {
                _width[4] = length;
            }
        }
    }

    return;
}

/**
 * @brief Prints a table's RESULT cell, the word in its colour when the report
 *        has colour.
 *
 * @param[in] _out    the destination.
 * @param[in] _word   the verdict.
 * @param[in] _width  the column's width.
 */
static
void
d_internal_test_suite_verdict_cell(
    const struct dj_test_suite_out* _out,
    const char*                     _word,
    size_t                          _width
)
{
    d_internal_test_suite_out_puts(_out,
                                   "| ");
    d_internal_test_suite_put_verdict(_out,
                                      _word);

    // pad the cell to its column's width
    for (size_t length = strlen(_word); length < _width; length++)
    {
        d_internal_test_suite_out_putc(_out,
                                       ' ');
    }

    d_internal_test_suite_out_putc(_out,
                                   ' ');

    return;
}

/**
 * @brief Prints a results table's caption, its header row and the rule
 *        beneath it, as C++'s table does.
 *
 * @param[in] _out    the destination; its timing adds the TIME column.
 * @param[in] _name   the module's name.
 * @param[in] _width  the columns' widths.
 */
static
void
d_internal_test_suite_table_header(
    const struct dj_test_suite_out* _out,
    const char*                     _name,
    const size_t*                   _width
)
{
    const bool timed = _out->timing;

    d_internal_test_suite_out_printf(_out,
                                     "\n|-- results table (%s) --|\n",
                                     _name);
    d_internal_test_suite_cell(_out,
                               "RESULT",
                               _width[0]);
    d_internal_test_suite_cell(_out,
                               "#",
                               _width[1]);
    d_internal_test_suite_cell(_out,
                               "TEST",
                               _width[2]);
    d_internal_test_suite_cell(_out,
                               "DESCRIPTION",
                               _width[3]);

    // the time column, last, so the first four read alike timed or not
    if (timed)
    {
        d_internal_test_suite_cell(_out,
                                   "TIME",
                                   _width[4]);
    }

    d_internal_test_suite_out_puts(_out,
                                   "|\n|");

    // the header row's length less "|", its final "|" and the newline
    const size_t rule = (_width[0] + _width[1] + _width[2] + _width[3]) +
                        ( (timed) ? (_width[4] + 3) : 0 ) +
                        (4 * 3) + 1 - 2;

    // the rule beneath the header
    for (size_t i = 0; i < rule; i++)
    {
        d_internal_test_suite_out_putc(_out,
                                       '-');
    }

    d_internal_test_suite_out_puts(_out,
                                   "|\n");

    return;
}

/**
 * @brief Prints one module's results table, in test_defaults.hpp's columns:
 *        RESULT | # | TEST | DESCRIPTION.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 * @param[in] _first  the module's node.
 * @param[in] _end    the node after the module's last.
 *
 * Two passes over the module's tests: the widths (by
 * d_internal_test_suite_table_widths), then the rows. The caption and the
 * rule are C++'s (d_internal_test_suite_table_header), so a reader that
 * slices one face's table out of a console stream slices the other's too.
 */
static
void
d_internal_test_suite_print_table(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    size_t                          _first,
    size_t                          _end
)
{
    size_t     width[5] = {0};
    const bool timed    = _out->timing;

    d_internal_test_suite_table_widths(_suite,
                                       _out,
                                       _first,
                                       _end,
                                       width);
    d_internal_test_suite_table_header(_out,
                                       _suite->nodes[_first].name,
                                       width);

    size_t n = 0;

    // a row per test
    for (size_t i = _first; i < _end; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];

        // only tests have rows; a paused test left out has none
        if ( (node->kind != D_INTERNAL_TEST_SUITE_KIND_TEST) ||
             (node->omitted) )
        {
            continue;
        }

        char number[24] = {0};

        n++;
        snprintf(number,
                 sizeof(number),
                 "%lu",
                 (unsigned long)n);
        d_internal_test_suite_verdict_cell(_out,
                                           d_internal_test_suite_verdict(node),
                                           width[0]);
        d_internal_test_suite_cell(_out,
                                   number,
                                   width[1]);
        d_internal_test_suite_cell(_out,
                                   node->name,
                                   width[2]);
        d_internal_test_suite_cell(_out,
                                   node->descriptor,
                                   width[3]);

        // the test's time, when the report is timed
        if (timed)
        {
            char time[48] = {0};

            (void)d_test_suite_format_time(
                d_internal_test_suite_elapsed(node,
                                              _out->now_ns),
                _out->time_unit,
                time,
                sizeof(time));
            d_internal_test_suite_cell(_out,
                                       time,
                                       width[4]);
        }

        d_internal_test_suite_out_puts(_out,
                                       "|\n");
    }

    return;
}

/**
 * @brief Prints every module's results table.
 *
 * @param[in] _suite  the suite.
 * @param[in] _out    the destination.
 */
static
void
d_internal_test_suite_print_tables(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
)
{
    size_t first = D_INTERNAL_TEST_SUITE_NONE;

    // each module's span, ended by the next module or the end
    for (size_t i = 0; i <= _suite->node_count; i++)
    {
        // only a module, or the end, closes a span
        if ( (i < _suite->node_count) &&
             (_suite->nodes[i].kind != D_INTERNAL_TEST_SUITE_KIND_MODULE) )
        {
            continue;
        }

        // a span with a module before it gets its table
        if (first != D_INTERNAL_TEST_SUITE_NONE)
        {
            d_internal_test_suite_print_table(_suite,
                                              _out,
                                              first,
                                              i);
        }

        first = i;
    }

    return;
}

/**
 * @brief Prints the summary's counts: modules, tests, checks, and the tests'
 *        time when they were timed.
 *
 * @param[in] _out      the destination.
 * @param[in] _summary  the suite's counts.
 */
static
void
d_internal_test_suite_print_counts(
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _summary
)
{
    d_internal_test_suite_out_printf(
        _out,
        "\n-- summary --\n"
        "  modules: %lu\n"
        "  tests:   %lu (%lu passed, %lu failed, %lu skipped",
        (unsigned long)_summary->modules,
        (unsigned long)_summary->tests,
        (unsigned long)(_summary->tests - _summary->tests_failed
                                        - _summary->tests_skipped
                                        - _summary->tests_not_run),
        (unsigned long)_summary->tests_failed,
        (unsigned long)_summary->tests_skipped);

    // the tests a stop left, when there are any
    if (_summary->tests_not_run != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            ", %lu not run",
            (unsigned long)_summary->tests_not_run);
    }

    // the marked tests (test_marks.h), when there are any
    if ( (_summary->tests_xfail != 0)  ||
         (_summary->tests_xpass != 0)  ||
         (_summary->tests_unsup != 0) )
    {
        d_internal_test_suite_out_printf(
            _out,
            "; %lu expected to fail, %lu unexpectedly passed, %lu "
            "unsupported",
            (unsigned long)_summary->tests_xfail,
            (unsigned long)_summary->tests_xpass,
            (unsigned long)_summary->tests_unsup);
    }

    // the flaky tests and the failures in quarantine, when there are any
    if ( (_summary->tests_flaky != 0) ||
         (_summary->tests_quarantined != 0) )
    {
        d_internal_test_suite_out_printf(
            _out,
            "; %lu flaky, %lu quarantined",
            (unsigned long)_summary->tests_flaky,
            (unsigned long)_summary->tests_quarantined);
    }

    // the tests a fixture could not be up for, when there are any
    if (_summary->tests_unresolved != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            "; %lu unresolved",
            (unsigned long)_summary->tests_unresolved);
    }

    d_internal_test_suite_out_printf(_out,
                                     ")\n  checks:  %lu (%lu failed",
                                     (unsigned long)_summary->checks,
                                     (unsigned long)_summary->checks_failed);

    // the checks that rewrote their expected text, when any did
    if (_summary->checks_updated != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            ", %lu updated",
            (unsigned long)_summary->checks_updated);
    }

    d_internal_test_suite_out_puts(_out,
                                   ")\n");

    // the tests' time, when they were timed
    if (_out->timing)
    {
        char time[48] = {0};

        (void)d_test_suite_format_time(_summary->elapsed_ns,
                                       _out->time_unit,
                                       time,
                                       sizeof(time));
        d_internal_test_suite_out_printf(_out,
                                         "  time:    %s\n",
                                         time);
    }

    return;
}

/**
 * @brief Prints the summary's notes: an order the code kept, focus (section
 *        26), and leaks no checker could judge.
 *
 * @param[in] _suite    the suite.
 * @param[in] _out      the destination.
 * @param[in] _summary  the suite's counts.
 */
static
void
d_internal_test_suite_print_notes(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _summary
)
{
    // a shuffle asked of tests the code opens in its own order
    if ( (_suite->options.shuffle) &&
         (_suite->imperative) )
    {
        d_internal_test_suite_out_puts(_out,
                                       "  order:   as the code opens its "
                                       "tests: --shuffle reorders spec "
                                       "tests only\n");
    }
    else if ( (d_internal_test_suite_first(_suite)) &&
              (_suite->imperative) )
    {
        d_internal_test_suite_out_puts(_out,
                                       "  order:   as the code opens its "
                                       "tests: --failed-first reorders "
                                       "spec tests only\n");
    }

    // the tests focus left out, and focus where it is forbidden
    if (_summary->tests_unfocused != 0u)
    {
        d_internal_test_suite_out_printf(
            _out,
            "  focus:   %lu %s left out: only the tests tagged focus ran\n",
            (unsigned long)_summary->tests_unfocused,
            (_summary->tests_unfocused == 1u) ? "test" : "tests");
    }

    if (_summary->tests_focus_forbidden != 0u)
    {
        d_internal_test_suite_out_printf(
            _out,
            "  focus:   %lu %s tagged focus, which this run forbids: it "
            "fails\n",
            (unsigned long)_summary->tests_focus_forbidden,
            (_summary->tests_focus_forbidden == 1u) ? "test" : "tests");
    }

    // leak checks asked for, with nothing to make them
    if (_suite->leak_told)
    {
        d_internal_test_suite_out_puts(_out,
                                       "  leaks:   not checked: no leak "
                                       "checker (run under valgrind, or "
                                       "build\n           with -fsanitize="
                                       "address or leak)\n");
    }

    return;
}

/**
 * @brief Writes a suite's report, the summary last, and gives its exit code.
 *
 * @param[in] _suite    the suite.
 * @param[in] _out      the destination.
 * @param[in] _summary  the suite's counts.
 * @param[in] _opened   whether the destination could be had; when not, the
 *                      run is an error, whatever its tests did.
 * @return D_TEST_SUITE_EXIT_PASSED, _FAILED or _ERROR.
 */
static
int
d_internal_test_suite_report(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _summary,
    bool                            _opened
)
{
    d_internal_test_suite_print_tree(_suite,
                                     _out);

    // the results tables, when the options ask for them
    if (_suite->options.table)
    {
        d_internal_test_suite_print_tables(_suite,
                                           _out);
    }

    // the slowest tests, when the options ask for them (section 26)
    if (_suite->options.durations != 0u)
    {
        d_internal_test_suite_print_slowest(_suite,
                                            _out);
    }

    int code = 0;

    // an error proves nothing; a failure, a test not run, no test at all, or
    // focus where it is forbidden fails the run
    if ( (_suite->error) ||
         (!_opened) )
    {
        code = D_TEST_SUITE_EXIT_ERROR;
    }
    else if ( (_summary->tests_failed != 0)   ||
              (_summary->tests_not_run != 0)  ||
              (_summary->tests == 0)          ||
              (_summary->tests_focus_forbidden != 0) )
    {
        code = D_TEST_SUITE_EXIT_FAILED;
    }
    else
    {
        code = D_TEST_SUITE_EXIT_PASSED;
    }

    d_internal_test_suite_print_counts(_out,
                                       _summary);
    d_internal_test_suite_print_notes(_suite,
                                      _out,
                                      _summary);
    d_internal_test_suite_out_puts(_out,
                                   "  result:  ");
    d_internal_test_suite_put_verdict(
        _out,
        (code == D_TEST_SUITE_EXIT_PASSED) ? "PASSED"
        : (code == D_TEST_SUITE_EXIT_FAILED) ? "FAILED"
        : "ERROR");
    d_internal_test_suite_out_puts(
        _out,
        (code == D_TEST_SUITE_EXIT_PASSED) ? "\n"
        : (code == D_TEST_SUITE_EXIT_FAILED)
            ? ( (_summary->tests_not_run != 0) ? " (stopped early)\n"
              : ( (_summary->tests_failed == 0) &&
                  (_summary->tests_focus_forbidden != 0) )
                  ? " (focus is forbidden in this run)\n"
              : "\n" )
        : (_suite->error) ? " (a node or check could not be recorded)\n"
        : " (the report's output could not be opened)\n");

    // a run that rewrote expected texts says what to do next
    if (_summary->checks_updated != 0)
    {
        d_internal_test_suite_out_printf(
            _out,
            "\n%lu expected %s updated: review %s (git diff), then run "
            "again\n",
            (unsigned long)_summary->checks_updated,
            (_summary->checks_updated == 1) ? "text" : "texts",
            (_summary->checks_updated == 1) ? "it" : "them");
    }

    return code;
}

/**
 * @brief Names a suite's tests, a path a line, in the order they were
 *        opened, as a list run gives them in place of its report: those the
 *        filter left out are not named.
 *
 * @param[in] _suite   the suite.
 * @param[in] _out     the destination.
 * @param[in] _opened  whether the destination could be had.
 * @return D_TEST_SUITE_EXIT_PASSED, or _ERROR when the destination was not
 *         had or a node was lost.
 */
static
int
d_internal_test_suite_list_nodes(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out,
    bool                            _opened
)
{
    const char* module = "";
    const char* block  = "";

    // each node, the headings remembered for the tests under them
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];
        const char* const name = (node->name) ? node->name : "";

        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            module = name;
            block  = "";
        }
        else if (node->kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
        {
            block = name;
        }
        else if (!node->omitted)
        {
            d_internal_test_suite_out_printf(_out,
                                             "%s/%s/%s\n",
                                             module,
                                             block,
                                             name);
        }
    }

    return ( (_opened) &&
             (!_suite->error) ) ? D_TEST_SUITE_EXIT_PASSED
                                : D_TEST_SUITE_EXIT_ERROR;
}

/*
d_test_suite_run
  A run with no test at all fails: a runner that ran nothing has proved
nothing, and saying PASSED would hide a broken spec or an overeager filter.
An output file that cannot be opened is an error, said on stderr, since the
report it was to hold is lost.
*/
int
d_test_suite_run(
    const struct dj_test_suite* _suite,
    struct dj_test_summary*     _summary
)
{
    // parameter validation
    if (!_suite)
    {
        return D_TEST_SUITE_EXIT_ERROR;
    }

    // the session ends as it is reported: the last test, block and module are
    // told, their hooks run, then session_end. The suite is the caller's, made
    // by d_test_suite_new, so its state may change under a const pointer; what
    // changes is what a listener has heard, not what the report says
    d_internal_test_suite_end((struct dj_test_suite*)_suite);

    // the line of marks ends before the report begins (section 26)
    d_test_progress_end(&((struct dj_test_suite*)_suite)->progress);

    struct dj_test_suite_out out     = {0};
    struct dj_test_summary   summary = {0};
    const bool               opened  =
        d_internal_test_suite_out_open(&out,
                                       &_suite->options);

    // the report is lost, but the counts are not
    if (!opened)
    {
        char reason[128] = {0};

        fprintf(stderr,
                "error: could not open the report's output '%s': %s\n",
                _suite->options.output,
                d_internal_test_suite_reason(errno,
                                             reason,
                                             sizeof(reason)));
    }

    // the report's moment ends a test still open
    if (out.timing)
    {
        out.now_ns = d_clock_ns();
    }

    d_internal_test_suite_tally(_suite,
                                out.now_ns,
                                &summary);

    // a listing of the probes, or a list naming the tests, in place of the
    // report
    if (_suite->options.list_probes)
    {
        d_internal_test_suite_list_probes(&out);
    }

    const int code = (_suite->options.list_probes)
                         ? ( ( (opened) &&
                               (!_suite->error) )
                                 ? D_TEST_SUITE_EXIT_PASSED
                                 : D_TEST_SUITE_EXIT_ERROR )
                     : (_suite->options.list)
                         ? d_internal_test_suite_list_nodes(_suite,
                                                            &out,
                                                            opened)
                         : d_internal_test_suite_report(_suite,
                                                        &out,
                                                        &summary,
                                                        opened);

    d_internal_test_suite_out_close(&out);

    // the caller's copy of the counts
    if (_summary)
    {
        *_summary = summary;
    }

    return code;
}

/*
d_test_suite_stop
  A NULL suite is the suite a spec run is in; with a check sink installed and
no suite, it is the runner that installed the sink, which takes the stop with
d_test_suite_take_stop.
*/
void
d_test_suite_stop(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (dj_internal_test_suite_sink) ? NULL
                                      : dj_internal_test_suite_current;

    // the suite stops; with none, the runner behind the sink is told
    if (suite)
    {
        suite->stopped = true;
    }
    else if (dj_internal_test_suite_sink)
    {
        dj_internal_test_suite_stop_asked = true;
    }

    return;
}

/*
d_test_suite_stopped
  As d_test_suite_stop finds its suite.
*/
bool
d_test_suite_stopped(
    const struct dj_test_suite* _suite
)
{
    const struct dj_test_suite* const suite =
        (_suite)              ? _suite
      : (dj_internal_test_suite_sink) ? NULL
      : dj_internal_test_suite_current;

    return ( (suite) &&
             (suite->stopped) );
}

/**
 * @brief The suite a call with `NULL` means: the one a spec run is in, unless
 *        a check sink stands in for it.
 *
 * @param[in] _suite  the suite given; may be `NULL`.
 * @return the suite, or `NULL`.
 */
static
struct dj_test_suite*
d_internal_test_suite_which(
    struct dj_test_suite* _suite
)
{
    return (_suite)              ? _suite
         : (dj_internal_test_suite_sink) ? NULL
         : dj_internal_test_suite_current;
}

/*
d_test_suite_on
  A handle is a slot's place, plus one, so 0 is never one.
*/
size_t
d_test_suite_on(
    struct dj_test_suite* _suite,
    int                   _kind,
    dj_test_listener_fn   _fn,
    void*                 _context
)
{
#if D_INTERNAL_TEST_SUITE_LISTENERS
    // parameter validation; a kind of the alphabet
    if ( (!_suite)    ||
         (!_fn)       ||
         (_kind < 0)  ||
         (_kind >= (int)D_TEST_EVENT_KIND_COUNT) )
    {
        return 0;
    }

    // the slots, made with the first listener
    if (!_suite->listeners)
    {
        _suite->listeners = calloc(D_INTERNAL_TEST_SUITE_LISTENERS_MAX,
                                   sizeof(*_suite->listeners));

        if (!_suite->listeners)
        {
            return 0;
        }
    }

    // the first free slot
    for (size_t i = 0; i < D_INTERNAL_TEST_SUITE_LISTENERS_MAX; i++)
    {
        if (!_suite->listeners[i].fn)
        {
            _suite->listeners[i].fn      = _fn;
            _suite->listeners[i].context = _context;
            _suite->listeners[i].kind    = _kind;

            return i + 1;
        }
    }
#else
    (void)_suite;
    (void)_kind;
    (void)_fn;
    (void)_context;
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS

    return 0;
}

/*
d_test_suite_off
  The slot is freed for the next listener.
*/
bool
d_test_suite_off(
    struct dj_test_suite* _suite,
    size_t                _handle
)
{
    // parameter validation
    if ( (!_suite)                                        ||
         (!_suite->listeners)                             ||
         (_handle == 0)                                   ||
         (_handle > D_INTERNAL_TEST_SUITE_LISTENERS_MAX)  ||
         (!_suite->listeners[_handle - 1].fn) )
    {
        return false;
    }

    memset(&_suite->listeners[_handle - 1],
           0,
           sizeof(_suite->listeners[_handle - 1]));

    return true;
}

/*
d_test_suite_hooks
  Kept until the next block opens, which takes them.
*/
bool
d_test_suite_hooks(
    struct dj_test_suite*       _suite,
    const struct dj_test_hooks* _hooks
)
{
    // parameter validation
    if (!_suite)
    {
        return false;
    }

    if (_hooks)
    {
        _suite->pending = *_hooks;
    }
    else
    {
        memset(&_suite->pending,
               0,
               sizeof(_suite->pending));
    }

    return true;
}

/*
d_test_suite_pause
  As d_test_suite_stop finds its suite; with NULL and none to find, the run
that is not a C suite pauses.
*/
void
d_test_suite_pause(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite* const suite = d_internal_test_suite_which(_suite);

    if (suite)
    {
        suite->paused = true;
    }
    else if (!_suite)
    {
        dj_internal_test_suite_paused = true;
    }

    return;
}

/*
d_test_suite_resume
  As d_test_suite_pause finds its run.
*/
void
d_test_suite_resume(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite* const suite = d_internal_test_suite_which(_suite);

    if (suite)
    {
        suite->paused = false;
    }
    else if (!_suite)
    {
        dj_internal_test_suite_paused = false;
    }

    return;
}

/*
d_test_suite_paused
  As d_test_suite_pause finds its run.
*/
bool
d_test_suite_paused(
    const struct dj_test_suite* _suite
)
{
    const struct dj_test_suite* const suite =
        d_internal_test_suite_which((struct dj_test_suite*)_suite);

    return (suite)    ? suite->paused
         : (!_suite)  ? dj_internal_test_suite_paused
                      : false;
}

// the JUnit report: a listener of the suite's own, on the alphabet's events

// dj_test_junit_case
//   struct: one test, as the JUnit report keeps it.
struct dj_test_junit_case
{
    size_t id;           // its node
    char*  module;       // owned; may be NULL
    char*  block;        // owned; may be NULL
    char*  name;         // owned
    double elapsed_ns;
    int    state;        // 0 passed, 1 failed, 2 skipped, 3 flaky: passed
                         // after a failure
    char*  reason;       // a skip's; owned; may be NULL
    char*  failures;     // each failure's line, joined by newlines; owned
    char*  first;        // the first failure's text; owned
};

// dj_test_junit
//   struct: the JUnit report's state: where it goes, and the tests.
struct dj_test_junit
{
    char*                            path;
    struct dj_test_junit_case* cases;
    size_t                           count;
    size_t                           capacity;
    bool                             lost;   // memory ran out
};

/**
 * @brief Copies a text, or `NULL`.
 *
 * @param[in] _text  the text; may be `NULL`.
 * @return the copy, malloc'd, or `NULL`.
 */
static
char*
d_internal_test_suite_junit_copy(
    const char* _text
)
{
    char* copy = NULL;

    if (_text)
    {
        copy = malloc(strlen(_text) + 1);

        if (copy)
        {
            memcpy(copy,
                   _text,
                   strlen(_text) + 1);
        }
    }

    return copy;
}

/*
d_test_junit_new
  The path is copied; no case is kept until a test ends.
*/
struct dj_test_junit*
d_test_junit_new(
    const char* _path
)
{
    struct dj_test_junit* junit = NULL;

    // parameter validation
    if (!_path)
    {
        return NULL;
    }

    junit = calloc(1,
                   sizeof(*junit));

    if (!junit)
    {
        return NULL;
    }

    junit->path = d_internal_test_suite_junit_copy(_path);

    if (!junit->path)
    {
        free(junit);

        return NULL;
    }

    return junit;
}

/*
d_test_junit_free
  Every case's texts, the cases, the path.
*/
void
d_test_junit_free(
    struct dj_test_junit* _junit
)
{
    struct dj_test_junit* const junit = _junit;

    if (!junit)
    {
        return;
    }

    for (size_t i = 0; i < junit->count; i++)
    {
        free(junit->cases[i].module);
        free(junit->cases[i].block);
        free(junit->cases[i].name);
        free(junit->cases[i].reason);
        free(junit->cases[i].failures);
        free(junit->cases[i].first);
    }

    free(junit->cases);
    free(junit->path);
    free(junit);

    return;
}

/**
 * @brief The case kept for a test, made the first time it is heard of.
 *
 * @param[in,out] _junit  the report.
 * @param[in]     _node   the test's view.
 * @return the case, or `NULL` when memory ran out.
 */
static
struct dj_test_junit_case*
d_internal_test_suite_junit_case(
    struct dj_test_junit*                  _junit,
    const struct dj_test_suite_event_node* _node
)
{
    // heard of before: the latest cases are the likeliest
    for (size_t i = _junit->count; i > 0; i--)
    {
        if (_junit->cases[i - 1].id == _node->id)
        {
            return &_junit->cases[i - 1];
        }
    }

    // room for one more
    if (_junit->count == _junit->capacity)
    {
        const size_t capacity = (_junit->capacity) ? (_junit->capacity * 2)
                                                   : 16;
        void* const  grown    = realloc(_junit->cases,
                                        capacity * sizeof(*_junit->cases));

        if (!grown)
        {
            _junit->lost = true;

            return NULL;
        }

        _junit->cases    = (struct dj_test_junit_case*)grown;
        _junit->capacity = capacity;
    }

    struct dj_test_junit_case* const one = &_junit->cases[_junit->count];

    memset(one,
           0,
           sizeof(*one));
    one->id     = _node->id;
    one->module = d_internal_test_suite_junit_copy(_node->module);
    one->block  = d_internal_test_suite_junit_copy(_node->block);
    one->name   = d_internal_test_suite_junit_copy(_node->name);
    _junit->count++;

    return one;
}

/**
 * @brief How many bytes of a text make its next character. A check's message
 *        may be any bytes, and a reader refuses a whole report for one that
 *        is no character's.
 *
 * @param[in]  _text        the text, not at its end.
 * @param[out] _code_point  receives the character; 0 where there is none.
 * @return the bytes of the UTF-8 sequence that begins there; 0 for a byte that
 *         begins none.
 */
static
size_t
d_internal_test_suite_character(
    const char* _text,
    uint32_t*   _code_point
)
{
    size_t length = 1u;

    // what there is of a sequence's four bytes
    while ( (length < 4u) &&
            (_text[length] != '\0') )
    {
        length++;
    }

    *_code_point = 0u;

    return d_utf8_decode(_text,
                         length,
                         _code_point);
}

/**
 * @brief Writes a text into XML, escaped, a question mark for what is no
 *        character of XML's.
 *
 * @param[in] _file  the report.
 * @param[in] _text  the text; may be `NULL`.
 */
static
void
d_internal_test_suite_junit_text(
    FILE*       _file,
    const char* _text
)
{
    // each character, the five XML ones and the controls escaped
    for (const char* c = (_text) ? _text : ""; *c != '\0'; c++)
    {
        switch (*c)
        {
            case '&':
                fputs("&amp;",
                      _file);
                break;

            case '<':
                fputs("&lt;",
                      _file);
                break;

            case '>':
                fputs("&gt;",
                      _file);
                break;

            case '"':
                fputs("&quot;",
                      _file);
                break;

            case '\'':
                fputs("&apos;",
                      _file);
                break;

            default:
            {
                uint32_t     code_point = 0u;
                const size_t bytes      =
                    d_internal_test_suite_character(c,
                                                    &code_point);

                // no character, or none of XML's
                if ( (bytes == 0u)            ||
                     ( (code_point < 0x20u)  &&
                       (*c != '\t')          &&
                       (*c != '\n')          &&
                       (*c != '\r') )         ||
                     (code_point == 0xFFFEu)  ||
                     (code_point == 0xFFFFu) )
                {
                    fputc('?',
                          _file);
                }
                else
                {
                    fwrite(c,
                           1u,
                           bytes,
                           _file);
                }

                c += (bytes > 1u) ? (bytes - 1u) : 0u;
                break;
            }
        }
    }

    return;
}

/**
 * @brief Writes one testcase element: a pass alone, a failure with its first
 *        check and its lines, a skip with its reason, and a flaky pass with
 *        its failed attempts' checks as a flakyFailure, as Maven Surefire
 *        writes a test that passed when it was run again.
 *
 * @param[in] _file  where the report goes.
 * @param[in] _case  the case.
 */
static
void
d_internal_test_suite_junit_case_write(
    FILE*                            _file,
    const struct dj_test_junit_case* _case
)
{
    fputs("    <testcase classname=\"",
          _file);
    d_internal_test_suite_junit_text(_file,
                                     (_case->module) ? _case->module
                                                     : "tests");

    // a block, after its module
    if (_case->block)
    {
        fputc('.',
              _file);
        d_internal_test_suite_junit_text(_file,
                                         _case->block);
    }

    fputs("\" name=\"",
          _file);
    d_internal_test_suite_junit_text(_file,
                                     _case->name);
    fprintf(_file,
            "\" time=\"%.6f\"",
            _case->elapsed_ns / 1e9);

    // a pass is the element alone
    if (_case->state == 0)
    {
        fputs("/>\n",
              _file);

        return;
    }

    fputs(">\n",
          _file);

    // a flaky pass: its failed attempts' checks
    if (_case->state == 3)
    {
        fputs("      <flakyFailure message=\"",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         (_case->first)
                                             ? _case->first
                                             : "the test failed");
        fputs("\"><stackTrace>",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         _case->failures);
        fputs("</stackTrace></flakyFailure>\n",
              _file);
    }
    // a failure, with its first check and its lines; or a skip's reason
    else if (_case->state == 1)
    {
        fputs("      <failure message=\"",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         (_case->first)
                                             ? _case->first
                                             : "the test made no "
                                               "check");
        fputs("\">",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         _case->failures);
        fputs("</failure>\n",
              _file);
    }
    else
    {
        fputs("      <skipped message=\"",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         _case->reason);
        fputs("\"/>\n",
              _file);
    }

    fputs("    </testcase>\n",
          _file);

    return;
}

/**
 * @brief Writes the report: a testsuite per module, in the order the tests
 *        were heard of.
 *
 * @param[in] _junit  the report.
 * @param[in] _file   where it goes.
 */
static
void
d_internal_test_suite_junit_write(
    const struct dj_test_junit* _junit,
    FILE*                       _file
)
{
    size_t tests    = _junit->count;
    size_t failures = 0;
    size_t skipped  = 0;
    double seconds  = 0.0;

    for (size_t i = 0; i < _junit->count; i++)
    {
        failures += (_junit->cases[i].state == 1) ? 1u : 0u;
        skipped  += (_junit->cases[i].state == 2) ? 1u : 0u;
        seconds  += _junit->cases[i].elapsed_ns / 1e9;
    }

    fprintf(_file,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<testsuites tests=\"%lu\" failures=\"%lu\" skipped=\"%lu\" "
            "time=\"%.6f\">\n",
            (unsigned long)tests,
            (unsigned long)failures,
            (unsigned long)skipped,
            seconds);

    // each run of cases in one module, a testsuite
    for (size_t first = 0; first < _junit->count; )
    {
        const char* const module = _junit->cases[first].module;
        size_t            last   = first;
        size_t            fails  = 0;
        size_t            skips  = 0;
        double            time   = 0.0;

        while ( (last < _junit->count) &&
                ( ( (!module) &&
                    (!_junit->cases[last].module) ) ||
                  ( (module)                      &&
                    (_junit->cases[last].module)  &&
                    (strcmp(module,
                            _junit->cases[last].module) == 0) ) ) )
        {
            fails += (_junit->cases[last].state == 1) ? 1u : 0u;
            skips += (_junit->cases[last].state == 2) ? 1u : 0u;
            time  += _junit->cases[last].elapsed_ns / 1e9;
            last++;
        }

        fputs("  <testsuite name=\"",
              _file);
        d_internal_test_suite_junit_text(_file,
                                         (module) ? module : "tests");
        fprintf(_file,
                "\" tests=\"%lu\" failures=\"%lu\" skipped=\"%lu\" "
                "time=\"%.6f\">\n",
                (unsigned long)(last - first),
                (unsigned long)fails,
                (unsigned long)skips,
                time);

        // each case, an element
        for (size_t i = first; i < last; i++)
        {
            d_internal_test_suite_junit_case_write(_file,
                                                   &_junit->cases[i]);
        }

        fputs("  </testsuite>\n",
              _file);
        first = last;
    }

    fputs("</testsuites>\n",
          _file);

    return;
}

/**
 * @brief Keeps a test's state and time, at its end, for the JUnit report.
 *
 * @param[in,out] _junit  the report.
 * @param[in]     _node   the test.
 */
static
void
d_internal_test_suite_junit_end(
    struct dj_test_junit*                  _junit,
    const struct dj_test_suite_event_node* _node
)
{
    struct dj_test_junit_case* const one =
        d_internal_test_suite_junit_case(_junit,
                                         _node);

    // a case that could not be kept: the report says so at its end
    if (!one)
    {
        return;
    }

    one->elapsed_ns = _node->elapsed_ns;
    one->state      = (_node->skipped) ? 2
                    : ( (_node->checks_failed != 0) ||
                        (_node->checks == 0) ) ? 1
                    : (_node->outcome == D_TEST_OUTCOME_FLAKY) ? 3
                    : 0;

    // a skip's reason, the first heard
    if ( (_node->skipped) &&
         (!one->reason) )
    {
        one->reason = d_internal_test_suite_junit_copy(_node->skip_reason);
    }

    return;
}

/**
 * @brief Adds a failed check to its test's failure in the JUnit report: the
 *        first check names it, and each adds a line.
 *
 * @param[in,out] _junit  the report.
 * @param[in]     _check  the failed check.
 */
static
void
d_internal_test_suite_junit_failure(
    struct dj_test_junit*                   _junit,
    const struct dj_test_suite_event_check* _check
)
{
    struct dj_test_junit_case* const one =
        d_internal_test_suite_junit_case(_junit,
                                         _check->node);

    // a case that could not be kept: the report says so at its end
    if (!one)
    {
        return;
    }

    // a failure heard after the test's end fails it (a teardown's)
    one->state = 1;

    // the first failed check names the failure
    if (!one->first)
    {
        one->first = d_internal_test_suite_junit_copy(_check->text);
    }

    char head[64] = {0};

    // where the check was made, when it says
    if (_check->file)
    {
        (void)snprintf(head,
                       sizeof(head),
                       ":%d: ",
                       _check->line);
    }

    // its values, a line each beneath it
    char* const values =
        (_check->values) ? d_internal_test_values_lines(_check->values,
                                                        "  ")
                         : NULL;

    const size_t length = ( (one->failures) ? strlen(one->failures) + 1
                                            : 0 ) +
                          ( (_check->file) ? strlen(_check->file) : 0 ) +
                          strlen(head) +
                          strlen(_check->text) +
                          ( (_check->message) ? strlen(_check->message) + 3
                                              : 0 ) +
                          ( (values) ? strlen(values) : 0 ) + 1;
    char* const  line   = malloc(length);

    // no memory: the report says it lost tests
    if (!line)
    {
        free(values);
        _junit->lost = true;

        return;
    }

    // the values' lines end in a newline, which the next failure supplies
    if ( (values) &&
         (values[0]) )
    {
        values[strlen(values) - 1] = '\0';
    }

    (void)snprintf(line,
                   length,
                   "%s%s%s%s%s%s%s%s%s",
                   (one->failures) ? one->failures : "",
                   (one->failures) ? "\n" : "",
                   (_check->file) ? _check->file : "",
                   (_check->file) ? head : "",
                   _check->text,
                   (_check->message) ? " - " : "",
                   (_check->message) ? _check->message : "",
                   ( (values) && (values[0]) ) ? "\n" : "",
                   (values) ? values : "");
    free(values);
    free(one->failures);
    one->failures = line;

    return;
}

/**
 * @brief Writes the JUnit report at the session's end, to its path or to
 *        stdout for "-", saying on stderr what could not be done.
 *
 * @param[in] _junit  the report.
 */
static
void
d_internal_test_suite_junit_finish(
    const struct dj_test_junit* _junit
)
{
    const bool to_stdout = (strcmp(_junit->path,
                                   "-") == 0);
    FILE*      file      = (to_stdout)
                               ? stdout
                               : d_internal_test_suite_fopen(_junit->path,
                                                             "wb");

    // the file could not be opened
    if (!file)
    {
        fprintf(stderr,
                "error: could not open the JUnit report '%s'\n",
                _junit->path);

        return;
    }

    d_internal_test_suite_junit_write(_junit,
                                      file);

    // cases lost to memory make the report short
    if (_junit->lost)
    {
        fprintf(stderr,
                "error: the JUnit report '%s' lost tests: memory ran "
                "out\n",
                _junit->path);
    }

    // a file is closed; stdout is only flushed
    if (!to_stdout)
    {
        fclose(file);
    }
    else
    {
        fflush(file);
    }

    return;
}

/*
d_test_junit_listen
  A test's end keeps its state, a failed check a line of its failure, and the
session's end writes the file.
*/
int
d_test_junit_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    struct dj_test_junit* const junit =
        (struct dj_test_junit*)_context;

    // a test's end: its state and its time
    if (_payload->kind == D_TEST_EVENT_TEST_END)
    {
        d_internal_test_suite_junit_end(
            junit,
            (const struct dj_test_suite_event_node*)_payload->context);
    }
    else if (_payload->kind == D_TEST_EVENT_CHECK_FAILED)
    {
        // a failed check: a line of the test's failure
        d_internal_test_suite_junit_failure(
            junit,
            (const struct dj_test_suite_event_check*)_payload->context);
    }
    else if (_payload->kind == D_TEST_EVENT_SESSION_END)
    {
        // the session's end: the report is written
        d_internal_test_suite_junit_finish(junit);
    }

    return D_TEST_VERDICT_PASS;
}

/*
d_test_suite_report_junit
  Three listeners on one state; a suite has one JUnit report.
*/
bool
d_test_suite_report_junit(
    struct dj_test_suite* _suite,
    const char*           _path
)
{
    // parameter validation; one report a suite
    if ( (!_suite)  ||
         (!_path)   ||
         (_suite->junit) )
    {
        return false;
    }

    struct dj_test_junit* const junit = d_test_junit_new(_path);

    if (!junit)
    {
        return false;
    }

    const size_t on[3] =
    {
        (junit->path) ? d_test_suite_on(_suite,
                                        D_TEST_EVENT_TEST_END,
                                        d_test_junit_listen,
                                        junit) : 0u,
        (junit->path) ? d_test_suite_on(_suite,
                                        D_TEST_EVENT_CHECK_FAILED,
                                        d_test_junit_listen,
                                        junit) : 0u,
        (junit->path) ? d_test_suite_on(_suite,
                                        D_TEST_EVENT_SESSION_END,
                                        d_test_junit_listen,
                                        junit) : 0u
    };

    // all three, or none
    if ( (on[0] == 0)  ||
         (on[1] == 0)  ||
         (on[2] == 0) )
    {
        for (size_t i = 0; i < 3; i++)
        {
            (void)d_test_suite_off(_suite,
                                   on[i]);
        }

        d_test_junit_free(junit);

        return false;
    }

    // the report is the suite's own, told in a quiet run too
    for (size_t i = 0; i < 3; i++)
    {
        _suite->listeners[on[i] - 1].own = true;
    }

    _suite->junit = junit;

    return true;
}

// the TAP and JSON streams: listeners of the suite's own, on the alphabet's
// events

// D_INTERNAL_TEST_STREAM_KINDS
//   constant: the most kinds a stream listens to.
#define D_INTERNAL_TEST_STREAM_KINDS 8u

// dj_test_stream
//   struct: a stream's state: where it goes, its open file, and, for TAP,
// the tests numbered so far and the current test's failed checks as YAML.
struct dj_test_stream
{
    char*  path;
    int    format;  // D_TEST_STREAM_*
    FILE*  file;    // open from the session's start to its end
    bool   opened;  // the file is one the stream opened (not stdout)
    size_t count;   // TAP: tests numbered
    char*  diag;    // TAP: the current test's failed checks, as YAML
    bool   lost;    // memory ran out for a diagnostic
};

/**
 * @brief Writes a text as a JSON or YAML double-quoted string: quotes,
 *        backslashes and control characters escaped, U+FFFD for a byte that
 *        is no character's, the rest as it is; `NULL` as null.
 *
 * @param[in] _file  where.
 * @param[in] _text  the text; may be `NULL`.
 */
static
void
d_internal_test_stream_quote(
    FILE*       _file,
    const char* _text
)
{
    // no text
    if (!_text)
    {
        fputs("null",
              _file);

        return;
    }

    fputc('"',
          _file);

    // each character, escaped where it must be
    for (const unsigned char* c = (const unsigned char*)_text; *c; c++)
    {
        if ( (*c == '"') ||
             (*c == '\\') )
        {
            fputc('\\',
                  _file);
            fputc(*c,
                  _file);
        }
        else if (*c == '\n')
        {
            fputs("\\n",
                  _file);
        }
        else if (*c == '\r')
        {
            fputs("\\r",
                  _file);
        }
        else if (*c == '\t')
        {
            fputs("\\t",
                  _file);
        }
        else if (*c < 0x20u)
        {
            fprintf(_file,
                    "\\u%04x",
                    (unsigned)*c);
        }
        else
        {
            uint32_t     code_point = 0u;
            const size_t bytes      =
                d_internal_test_suite_character((const char*)c,
                                                &code_point);

            // no character, and JSON is of characters
            if (bytes == 0u)
            {
                fputs("\\ufffd",
                      _file);

                continue;
            }

            fwrite(c,
                   1u,
                   bytes,
                   _file);
            c += (bytes - 1u);
        }
    }

    fputc('"',
          _file);

    return;
}

/**
 * @brief Writes a text into a TAP line: a `#`, which would begin a directive,
 *        and a backslash behind a backslash, a space for a control character,
 *        which might end the line, and a question mark for a byte that is no
 *        character's.
 *
 * @param[in] _file  where.
 * @param[in] _text  the text; may be `NULL`.
 */
static
void
d_internal_test_stream_tap_text(
    FILE*       _file,
    const char* _text
)
{
    // each character, escaped where it must be
    for (const char* c = (_text) ? _text : ""; *c != '\0'; c++)
    {
        uint32_t     code_point = 0u;
        const size_t bytes      =
            d_internal_test_suite_character(c,
                                            &code_point);

        if ((unsigned char)*c < 0x20u)
        {
            fputc(' ',
                  _file);

            continue;
        }

        if (bytes == 0u)
        {
            fputc('?',
                  _file);

            continue;
        }

        if ( (*c == '#') ||
             (*c == '\\') )
        {
            fputc('\\',
                  _file);
        }

        fwrite(c,
               1u,
               bytes,
               _file);
        c += (bytes - 1u);
    }

    return;
}

/**
 * @brief Writes a node's path as a quoted string: a module's name, a block's
 *        module/block, a test's module/block/test.
 *
 * @param[in] _file  where.
 * @param[in] _node  the node.
 */
static
void
d_internal_test_stream_path(
    FILE*                                  _file,
    const struct dj_test_suite_event_node* _node
)
{
    const char* const module = (_node->module) ? _node->module : "";
    const char* const block  = (_node->block) ? _node->block : "";
    const char* const name   = (_node->name) ? _node->name : "";
    const size_t      length = strlen(module) + strlen(block) +
                               strlen(name) + 3u;
    char* const       path   = (char*)malloc(length);

    // no memory: the name alone
    if (!path)
    {
        d_internal_test_stream_quote(_file,
                                     _node->name);

        return;
    }

    // the path to the node, the node last
    if (_node->kind == D_TEST_SUITE_NODE_MODULE)
    {
        (void)snprintf(path,
                       length,
                       "%s",
                       name);
    }
    else if (_node->kind == D_TEST_SUITE_NODE_BLOCK)
    {
        (void)snprintf(path,
                       length,
                       "%s/%s",
                       module,
                       name);
    }
    else
    {
        (void)snprintf(path,
                       length,
                       "%s/%s/%s",
                       module,
                       block,
                       name);
    }

    d_internal_test_stream_quote(_file,
                                 path);
    free(path);

    return;
}

/**
 * @brief A test's status word, as both streams say it.
 *
 * @param[in] _node  the test, at its end.
 * @return "skipped", "failed" (a failed check, or none at all) or "passed".
 */
static
const char*
d_internal_test_stream_status(
    const struct dj_test_suite_event_node* _node
)
{
    return (_node->skipped) ? "skipped"
         : ( (_node->checks_failed != 0) ||
             (_node->checks == 0) ) ? "failed"
         : "passed";
}

/**
 * @brief Writes a field's text into a TAP line's YAML, escaped as JSON
 *        escapes it, which YAML reads: a quote and a backslash after a
 *        backslash, a control character as a space, each whole character as
 *        it is, and a byte that begins none as a question mark; while room
 *        is left for the longest character and the field's end.
 *
 * @param[in,out] _at    where it goes; moved past what was written.
 * @param[in,out] _left  the room left; less what was written.
 * @param[in]     _text  the text.
 */
static
void
d_internal_test_stream_tap_escape(
    char**      _at,
    size_t*     _left,
    const char* _text
)
{
    char*  at   = *_at;
    size_t left = *_left;

    // each character, while room is left
    for (const unsigned char* c = (const unsigned char*)_text;
         ( (*c) && (left > 8u) );
         c++)
    {
        if ( (*c == '"') ||
             (*c == '\\') )
        {
            *at++ = '\\';
            *at++ = (char)*c;
            left -= 2u;
        }
        else if (*c < 0x20u)
        {
            *at++ = ' ';
            left--;
        }
        else
        {
            uint32_t     code_point = 0u;
            const size_t bytes      =
                d_internal_test_suite_character((const char*)c,
                                                &code_point);

            // no character: a question mark for the byte
            if (bytes == 0u)
            {
                *at++ = '?';
                left--;

                continue;
            }

            memcpy(at,
                   c,
                   bytes);
            at   += bytes;
            left -= bytes;
            c    += (bytes - 1u);
        }
    }

    *_at   = at;
    *_left = left;

    return;
}

/**
 * @brief Keeps a failed check as a YAML entry for the TAP line of its test.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _check   the failed check.
 */
static
void
d_internal_test_stream_tap_check(
    struct dj_test_stream*                  _stream,
    const struct dj_test_suite_event_check* _check
)
{
    const struct dj_test_check_values* const values = _check->values;
    const char* const parts[6] =
    {
        (_check->text) ? _check->text : "",
        _check->message,
        _check->file,
        (values) ? values->left : NULL,
        (values) ? values->right : NULL,
        ( (values) &&
          (values->op != D_TEST_OP_NONE) ) ? d_test_op_text(values->op) : NULL
    };
    const char* const keys[6]  = { "    - check: ", "      message: ",
                                   "      file: ", "      found: ",
                                   "      wanted: ", "      compare: " };
    const size_t      had      = (_stream->diag) ? strlen(_stream->diag)
                                                 : 0u;
    size_t            room     = had + 240u;

    // room for each field, every byte of it escaped
    for (size_t k = 0; k < 6u; k++)
    {
        room += (parts[k]) ? (2u * strlen(parts[k])) : 0u;
    }

    char* const diag = (char*)realloc(_stream->diag,
                                      room);

    // no memory: the test's line says so
    if (!diag)
    {
        _stream->lost = true;

        return;
    }

    _stream->diag = diag;
    diag[had]     = '\0';

    char*  at   = diag + had;
    size_t left = room - had;

    // each field, escaped as JSON escapes it, which YAML reads; the line,
    // where the check says, after its file
    for (size_t k = 0; k < 6u; k++)
    {
        int n = 0;

        if ( (k == 3u) &&
             (parts[2]) )
        {
            n     = snprintf(at,
                             left,
                             "      line: %d\n",
                             _check->line);
            at   += n;
            left -= (size_t)n;
        }

        if (!parts[k])
        {
            continue;
        }

        n     = snprintf(at,
                         left,
                         "%s\"",
                         keys[k]);
        at   += n;
        left -= (size_t)n;

        d_internal_test_stream_tap_escape(&at,
                                          &left,
                                          parts[k]);

        n     = snprintf(at,
                         left,
                         "\"\n");
        at   += n;
        left -= (size_t)n;
    }

    return;
}

/**
 * @brief Writes a test's TAP line at its end, and its failed checks as YAML
 *        beneath it.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _node    the test.
 */
static
void
d_internal_test_stream_tap_end(
    struct dj_test_stream*                 _stream,
    const struct dj_test_suite_event_node* _node
)
{
    const char* const status = d_internal_test_stream_status(_node);
    const bool        failed = (status[0] == 'f');
    const bool        xfail  = (_node->outcome == D_TEST_OUTCOME_XFAIL);
    const bool        xpass  = ( (!failed) &&
                                 (_node->outcome == D_TEST_OUTCOME_XPASS) );
    const bool        held   =
        (_node->outcome == D_TEST_OUTCOME_QUARANTINED);
    const bool        flaky  = ( (!failed) &&
                                 (_node->outcome == D_TEST_OUTCOME_FLAKY) );

    _stream->count++;
    fprintf(_stream->file,
            "%s %lu - ",
            ( (failed)  ||
              (xfail)   ||
              (held) ) ? "not ok" : "ok",
            (unsigned long)_stream->count);
    d_internal_test_stream_tap_text(_stream->file,
                                    _node->module);
    fputc('/',
          _stream->file);
    d_internal_test_stream_tap_text(_stream->file,
                                    _node->block);
    fputc('/',
          _stream->file);
    d_internal_test_stream_tap_text(_stream->file,
                                    _node->name);

    // an expected failure is TAP's TODO, as is a failure in quarantine,
    // and an unexpected pass let through its passing TODO; a skip says why
    if ( (xfail) ||
         (held) )
    {
        fputs(" # TODO ",
              _stream->file);
        d_internal_test_stream_tap_text(
            _stream->file,
            (_node->skip_reason) ? _node->skip_reason : "expected failure");
    }
    else if (xpass)
    {
        fputs(" # TODO an unexpected pass",
              _stream->file);
    }
    else if (status[0] == 's')
    {
        fputs(" # SKIP ",
              _stream->file);
        d_internal_test_stream_tap_text(
            _stream->file,
            (_node->skip_reason) ? _node->skip_reason : "skipped");
    }

    fputc('\n',
          _stream->file);

    // a flaky pass, said as a comment: TAP has no word for it
    if (flaky)
    {
        fprintf(_stream->file,
                "# flaky: passed on attempt %lu\n",
                (unsigned long)(_node->attempts + 1u));
    }

    // a failure's checks, or that it made none; and those of a failure in
    // quarantine
    if ( (failed) ||
         (held) )
    {
        fputs("  ---\n",
              _stream->file);

        if (_node->checks == 0)
        {
            fputs("  reason: \"the test made no check\"\n",
                  _stream->file);
        }

        if (_stream->diag)
        {
            fprintf(_stream->file,
                    "  failures:\n%s",
                    _stream->diag);
        }

        if (_stream->lost)
        {
            fputs("  lost: \"memory ran out for some checks\"\n",
                  _stream->file);
        }

        fputs("  ...\n",
              _stream->file);
    }

    free(_stream->diag);
    _stream->diag = NULL;
    _stream->lost = false;
    fflush(_stream->file);

    return;
}

/**
 * @brief Writes a node's JSON event line: a module's, block's or test's start
 *        or end.
 *
 * @param[in] _stream  the stream.
 * @param[in] _kind    the event's kind.
 * @param[in] _node    the node.
 */
static
void
d_internal_test_stream_json_node(
    const struct dj_test_stream*           _stream,
    int                                    _kind,
    const struct dj_test_suite_event_node* _node
)
{
    const bool  start = ( (_kind == D_TEST_EVENT_MODULE_START) ||
                          (_kind == D_TEST_EVENT_TEST_START) );
    const char* what  = (_node->kind == D_TEST_SUITE_NODE_MODULE) ? "module"
                      : (_node->kind == D_TEST_SUITE_NODE_BLOCK)  ? "block"
                                                                  : "test";

    fprintf(_stream->file,
            "{\"event\":\"%s_%s\",\"id\":%lu,\"path\":",
            what,
            (start) ? "start" : "end",
            (unsigned long)_node->id);
    d_internal_test_stream_path(_stream->file,
                                _node);
    fputs(",\"name\":",
          _stream->file);
    d_internal_test_stream_quote(_stream->file,
                                 _node->name);

    // a start says what the node verifies
    if (start)
    {
        fputs(",\"descriptor\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _node->descriptor);
    }

    // a test's end: its status, counts, time and a skip's reason
    if ( (!start) &&
         (_node->kind == D_TEST_SUITE_NODE_TEST) )
    {
        fprintf(_stream->file,
                ",\"status\":\"%s\",\"checks\":%lu,\"checks_failed\":%lu,"
                "\"elapsed_ns\":%.0f,\"reason\":",
                d_internal_test_stream_status(_node),
                (unsigned long)_node->checks,
                (unsigned long)_node->checks_failed,
                _node->elapsed_ns);
        d_internal_test_stream_quote(_stream->file,
                                     (_node->skipped) ? _node->skip_reason
                                                      : NULL);

        // a marked test's outcome (test_marks.h), when it has one
        if (_node->outcome != D_TEST_OUTCOME_NONE)
        {
            fprintf(_stream->file,
                    ",\"outcome\":\"%s\"",
                    (_node->outcome == D_TEST_OUTCOME_XFAIL) ? "xfail"
                  : (_node->outcome == D_TEST_OUTCOME_XPASS) ? "xpass"
                  : (_node->outcome == D_TEST_OUTCOME_FLAKY) ? "flaky"
                  : (_node->outcome == D_TEST_OUTCOME_QUARANTINED)
                                                             ? "quarantined"
                  : (_node->outcome == D_TEST_OUTCOME_UNRESOLVED)
                                                             ? "unresolved"
                  : "unsupported");
        }

        // the runs it took past its first (--retries), when it took any
        if (_node->attempts != 0u)
        {
            fprintf(_stream->file,
                    ",\"attempts\":%lu",
                    (unsigned long)(_node->attempts + 1u));
        }
    }

    // a test's tags, when it has any
    if ( (_node->kind == D_TEST_SUITE_NODE_TEST) &&
         (_node->tags) )
    {
        fputs(",\"tags\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _node->tags);
    }

    fputs("}\n",
          _stream->file);

    return;
}

/**
 * @brief Writes a failed check's JSON event line.
 *
 * @param[in] _stream  the stream.
 * @param[in] _check   the check.
 */
static
void
d_internal_test_stream_json_check(
    const struct dj_test_stream*            _stream,
    const struct dj_test_suite_event_check* _check
)
{
    fprintf(_stream->file,
            "{\"event\":\"check_failed\",\"id\":%lu,\"path\":",
            (unsigned long)_check->node->id);
    d_internal_test_stream_path(_stream->file,
                                _check->node);
    fputs(",\"text\":",
          _stream->file);
    d_internal_test_stream_quote(_stream->file,
                                 _check->text);
    fputs(",\"message\":",
          _stream->file);
    d_internal_test_stream_quote(_stream->file,
                                 _check->message);
    fputs(",\"file\":",
          _stream->file);
    d_internal_test_stream_quote(_stream->file,
                                 _check->file);
    fprintf(_stream->file,
            ",\"line\":%d",
            (_check->file) ? _check->line : 0);

    // its values, when it kept them
    if (_check->values)
    {
        fputs(",\"values\":{\"op\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     d_test_op_text(_check->values->op));
        fputs(",\"left_text\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _check->values->left_text);
        fputs(",\"left\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _check->values->left);
        fputs(",\"right_text\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _check->values->right_text);
        fputs(",\"right\":",
              _stream->file);
        d_internal_test_stream_quote(_stream->file,
                                     _check->values->right);
        fputs("}",
              _stream->file);
    }

    fputs("}\n",
          _stream->file);

    return;
}

/**
 * @brief Opens a stream's file as its session starts, and writes its first
 *        line: TAP's version, or the JSON stream's format and version.
 *
 * @param[in,out] _stream  the stream.
 * @return `true` when it is open.
 */
static
bool
d_internal_test_stream_open(
    struct dj_test_stream* _stream
)
{
    const bool to_stdout = (strcmp(_stream->path,
                                   "-") == 0);

    // a session that started again: the last one's file first
    if ( (_stream->file) &&
         (_stream->opened) )
    {
        fclose(_stream->file);
    }

    _stream->file   = (to_stdout) ? stdout
                                  : d_internal_test_suite_fopen(_stream->path,
                                                                "wb");
    _stream->opened = ( (!to_stdout) &&
                        (_stream->file != NULL) );
    _stream->count  = 0u;

    // the file could not be opened
    if (!_stream->file)
    {
        fprintf(stderr,
                "error: could not open the %s stream '%s'\n",
                (_stream->format == D_TEST_STREAM_TAP) ? "TAP" : "JSON",
                _stream->path);

        return false;
    }

    fputs( (_stream->format == D_TEST_STREAM_TAP)
               ? "TAP version 14\n"
               : "{\"event\":\"session_start\",\"format\":"
                 "\"djinterp-test-events\",\"version\":1}\n",
           _stream->file);
    fflush(_stream->file);

    return true;
}

/**
 * @brief Ends a stream's session: TAP's plan, or the JSON stream's counts,
 *        and the file closed.
 *
 * @param[in,out] _stream   the stream.
 * @param[in]     _session  the session's counts; may be `NULL`.
 */
static
void
d_internal_test_stream_close(
    struct dj_test_stream*                    _stream,
    const struct dj_test_suite_event_session* _session
)
{
    if (_stream->format == D_TEST_STREAM_TAP)
    {
        fprintf(_stream->file,
                "1..%lu\n",
                (unsigned long)_stream->count);
    }
    else
    {
        fprintf(_stream->file,
                "{\"event\":\"session_end\",\"passed\":%lu,\"failed\":%lu}"
                "\n",
                (unsigned long)( (_session) ? _session->passed : 0u ),
                (unsigned long)( (_session) ? _session->failed : 0u ));
    }

    // a file is closed; stdout is only flushed
    if (_stream->opened)
    {
        fclose(_stream->file);
    }
    else
    {
        fflush(_stream->file);
    }

    _stream->file   = NULL;
    _stream->opened = false;

    return;
}

/*
d_test_stream_new
  The path is copied; the file opens at the session's start.
*/
struct dj_test_stream*
d_test_stream_new(
    const char* _path,
    int         _format
)
{
    struct dj_test_stream* stream = NULL;

    // parameter validation
    if ( (!_path) ||
         ( (_format != D_TEST_STREAM_TAP) &&
           (_format != D_TEST_STREAM_JSON) ) )
    {
        return NULL;
    }

    stream = (struct dj_test_stream*)calloc(1,
                                            sizeof(*stream));

    if (!stream)
    {
        return NULL;
    }

    stream->path   = d_internal_test_suite_junit_copy(_path);
    stream->format = _format;

    if (!stream->path)
    {
        free(stream);

        return NULL;
    }

    return stream;
}

/*
d_test_stream_kinds
  TAP needs a test's end and its failed checks, and the session's start and
end; JSON every node's start and end as well.
*/
size_t
d_test_stream_kinds(
    int  _format,
    int* _kinds
)
{
    static const int tap[4]  = { D_TEST_EVENT_SESSION_START,
                                 D_TEST_EVENT_TEST_END,
                                 D_TEST_EVENT_CHECK_FAILED,
                                 D_TEST_EVENT_SESSION_END };
    static const int json[7] = { D_TEST_EVENT_SESSION_START,
                                 D_TEST_EVENT_MODULE_START,
                                 D_TEST_EVENT_TEST_START,
                                 D_TEST_EVENT_CHECK_FAILED,
                                 D_TEST_EVENT_TEST_END,
                                 D_TEST_EVENT_MODULE_END,
                                 D_TEST_EVENT_SESSION_END };
    const int* const kinds = (_format == D_TEST_STREAM_TAP)  ? tap
                           : (_format == D_TEST_STREAM_JSON) ? json
                                                             : NULL;
    const size_t     count = (_format == D_TEST_STREAM_TAP)  ? 4u
                           : (_format == D_TEST_STREAM_JSON) ? 7u
                                                             : 0u;

    // the kinds, where asked
    for (size_t i = 0; ( (_kinds) && (i < count) ); i++)
    {
        _kinds[i] = kinds[i];
    }

    return count;
}

/*
d_test_stream_listen
  An event before the session's start, or after a file that could not be
opened, writes nothing.
*/
int
d_test_stream_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    struct dj_test_stream* const stream = (struct dj_test_stream*)_context;

    // parameter validation
    if ( (!stream) ||
         (!_payload) )
    {
        return D_TEST_VERDICT_PASS;
    }

    // the session's start opens the file
    if (_payload->kind == D_TEST_EVENT_SESSION_START)
    {
        (void)d_internal_test_stream_open(stream);

        return D_TEST_VERDICT_PASS;
    }

    // no file, nothing written
    if (!stream->file)
    {
        return D_TEST_VERDICT_PASS;
    }

    if (_payload->kind == D_TEST_EVENT_SESSION_END)
    {
        d_internal_test_stream_close(
            stream,
            (const struct dj_test_suite_event_session*)_payload->context);
    }
    else if (_payload->kind == D_TEST_EVENT_CHECK_FAILED)
    {
        // a failed check: kept for TAP's line, or a line of its own
        if (stream->format == D_TEST_STREAM_TAP)
        {
            d_internal_test_stream_tap_check(
                stream,
                (const struct dj_test_suite_event_check*)_payload->context);
        }
        else
        {
            d_internal_test_stream_json_check(
                stream,
                (const struct dj_test_suite_event_check*)_payload->context);
            fflush(stream->file);
        }
    }
    else if ( (_payload->kind == D_TEST_EVENT_TEST_END) &&
              (stream->format == D_TEST_STREAM_TAP) )
    {
        d_internal_test_stream_tap_end(
            stream,
            (const struct dj_test_suite_event_node*)_payload->context);
    }
    else if (stream->format == D_TEST_STREAM_JSON)
    {
        // a node's start or end
        d_internal_test_stream_json_node(
            stream,
            _payload->kind,
            (const struct dj_test_suite_event_node*)_payload->context);
        fflush(stream->file);
    }

    return D_TEST_VERDICT_PASS;
}

/*
d_test_stream_free
  A session still open, its end never told, leaves its file open: closed
here, with no plan, as a run cut short would leave it.
*/
void
d_test_stream_free(
    struct dj_test_stream* _stream
)
{
    if (!_stream)
    {
        return;
    }

    if ( (_stream->file) &&
         (_stream->opened) )
    {
        fclose(_stream->file);
    }

    free(_stream->diag);
    free(_stream->path);
    free(_stream);

    return;
}

/**
 * @brief Binds a stream of a format to a suite, as its own listener, told
 *        in a quiet run too.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _path    the stream's path, or "-".
 * @param[in]     _format  D_TEST_STREAM_TAP or D_TEST_STREAM_JSON.
 * @return `true` when bound.
 */
static
bool
d_internal_test_suite_report_stream(
    struct dj_test_suite* _suite,
    const char*           _path,
    int                   _format
)
{
    int    kinds[D_INTERNAL_TEST_STREAM_KINDS] = {0};
    size_t on[D_INTERNAL_TEST_STREAM_KINDS]    = {0};
    bool   bound                                = true;

    // parameter validation; one stream of a format a suite
    if ( (!_suite)  ||
         (!_path)   ||
         (_suite->streams[_format]) )
    {
        return false;
    }

    struct dj_test_stream* const stream = d_test_stream_new(_path,
                                                            _format);
    const size_t                 count  = d_test_stream_kinds(_format,
                                                              kinds);

    if (!stream)
    {
        return false;
    }

    // each kind it listens to, all or none
    for (size_t i = 0; i < count; i++)
    {
        on[i] = d_test_suite_on(_suite,
                                kinds[i],
                                d_test_stream_listen,
                                stream);
        bound = ( (bound) &&
                  (on[i] != 0u) );
    }

    if (!bound)
    {
        for (size_t i = 0; i < count; i++)
        {
            (void)d_test_suite_off(_suite,
                                   on[i]);
        }

        d_test_stream_free(stream);

        return false;
    }

    // the stream is the suite's own, told in a quiet run too
    for (size_t i = 0; i < count; i++)
    {
        _suite->listeners[on[i] - 1].own = true;
    }

    _suite->streams[_format] = stream;

    return true;
}

/*
d_test_suite_report_tap
  As d_internal_test_suite_report_stream binds it.
*/
bool
d_test_suite_report_tap(
    struct dj_test_suite* _suite,
    const char*           _path
)
{
    return d_internal_test_suite_report_stream(_suite,
                                               _path,
                                               D_TEST_STREAM_TAP);
}

/*
d_test_suite_report_json
  As d_internal_test_suite_report_stream binds it.
*/
bool
d_test_suite_report_json(
    struct dj_test_suite* _suite,
    const char*           _path
)
{
    return d_internal_test_suite_report_stream(_suite,
                                               _path,
                                               D_TEST_STREAM_JSON);
}

/**
 * @brief Prints the totals of a repeated run.
 *
 * @param[in] _out     the destination.
 * @param[in] _total   the runs' counts, summed.
 * @param[in] _runs    how many runs ran.
 * @param[in] _failed  how many of them failed.
 * @param[in] _code    the runs' exit code.
 */
static
void
d_internal_test_suite_print_runs(
    const struct dj_test_suite_out* _out,
    const struct dj_test_summary*   _total,
    size_t                          _runs,
    size_t                          _failed,
    int                             _code
)
{
    d_internal_test_suite_out_printf(
        _out,
        "\n-- runs --\n"
        "  runs:    %lu (%lu passed, %lu failed)\n"
        "  tests:   %lu (%lu failed, %lu skipped, %lu not run)\n"
        "  checks:  %lu (%lu failed)\n",
        (unsigned long)_runs,
        (unsigned long)(_runs - _failed),
        (unsigned long)_failed,
        (unsigned long)_total->tests,
        (unsigned long)_total->tests_failed,
        (unsigned long)_total->tests_skipped,
        (unsigned long)_total->tests_not_run,
        (unsigned long)_total->checks,
        (unsigned long)_total->checks_failed);

    // the runs' time, when they were timed
    if (_out->timing)
    {
        char time[48] = {0};

        (void)d_test_suite_format_time(_total->elapsed_ns,
                                       _out->time_unit,
                                       time,
                                       sizeof(time));
        d_internal_test_suite_out_printf(_out,
                                         "  time:    %s\n",
                                         time);
    }

    d_internal_test_suite_out_puts(_out,
                                   "  result:  ");
    d_internal_test_suite_put_verdict(
        _out,
        (_code == D_TEST_SUITE_EXIT_PASSED) ? "PASSED"
        : (_code == D_TEST_SUITE_EXIT_FAILED) ? "FAILED"
        : "ERROR");
    d_internal_test_suite_out_putc(_out,
                                   '\n');

    return;
}

/**
 * @brief Adds one run's counts to the totals.
 *
 * @param[in,out] _total    the totals.
 * @param[in]     _summary  the run's counts.
 */
static
void
d_internal_test_suite_add_summary(
    struct dj_test_summary*       _total,
    const struct dj_test_summary* _summary
)
{
    _total->modules        += _summary->modules;
    _total->tests          += _summary->tests;
    _total->tests_failed   += _summary->tests_failed;
    _total->tests_skipped  += _summary->tests_skipped;
    _total->checks         += _summary->checks;
    _total->checks_failed  += _summary->checks_failed;
    _total->tests_not_run  += _summary->tests_not_run;
    _total->checks_updated += _summary->checks_updated;
    _total->elapsed_ns     += _summary->elapsed_ns;
    _total->tests_xfail    += _summary->tests_xfail;
    _total->tests_xpass    += _summary->tests_xpass;
    _total->tests_unsup    += _summary->tests_unsup;
    _total->tests_flaky    += _summary->tests_flaky;
    _total->tests_quarantined += _summary->tests_quarantined;
    _total->tests_unresolved  += _summary->tests_unresolved;
    _total->tests_unfocused   += _summary->tests_unfocused;
    _total->tests_focus_forbidden += _summary->tests_focus_forbidden;

    return;
}

#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // whether the djin is in a registry (section 8)
    static
    bool
    d_internal_test_suite_djin_registered(void);

    // dj_internal_test_suite_refusals
    //   struct: what the run's import tells of each value it refused: the
    // program's name, where to say so, and how many.
    struct dj_internal_test_suite_refusals
    {
        const char*               program;
        struct dj_test_suite_out* out;
        size_t                    count;
    };

    /**
     * @brief Says which environment value was refused, and why: a mode the
     *        build has not got by name, as its flag does.
     *
     * @param[in,out] _context  the dj_internal_test_suite_refusals.
     * @param[in]     _report   the import's report.
     */
    static
    void
    d_internal_test_suite_refused(
        void*                              _context,
        const struct dj_option_env_report* _report
    )
    {
        struct dj_internal_test_suite_refusals* const refusals =
            (struct dj_internal_test_suite_refusals*)_context;

        refusals->count++;

        d_internal_test_suite_out_printf(
            refusals->out,
            "%s: %s=%s is %s\n",
            refusals->program,
            (_report->variable) ? _report->variable : "?",
            (_report->value) ? _report->value : "",
            (_report->reason == (int32_t)D_OPTION_ENV_REASON_UNBUILT)
                ? "not built here"
                : "refused");

        return;
    }
#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64

/*
d_test_suite_options_load
  Without the machine, the knobs. With it, the djin: registered, and the
environment read into it, when the program has not registered it, each value
refused said on stderr; then the options read from it.
*/
int
d_test_suite_options_load(
    struct dj_test_suite_options* _options,
    const char*                   _program
)
{
    // parameter validation
    if (!_options)
    {
        return -1;
    }

    d_test_suite_options_init(_options);

#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    if ( (!d_internal_test_suite_djin_registered()) &&
         (d_test_suite_register(NULL).is_ok) )
    {
        struct dj_test_suite_out               usage    = {0};
        struct dj_internal_test_suite_refusals refusals = {0};

        d_internal_test_suite_usage_out(&usage,
                                        _options,
                                        stderr);
        refusals.program = (_program) ? _program : "tests";
        refusals.out     = &usage;

        (void)d_option_env_import_each(d_test_suite_djin(),
                                       "DJINTERP_TEST_",
                                       d_internal_test_suite_refused,
                                       &refusals);
        d_internal_test_suite_out_close(&usage);

        // a refused value ends the run, as a refused flag does
        if (refusals.count != 0u)
        {
            return -1;
        }
    }

    (void)d_test_suite_options_from_env(d_test_suite_djin(),
                                        D_OPTION_ENV_GLOBAL,
                                        _options);
#else
    (void)_program;
#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64

    return 0;
}

/**
 * @brief Readies a runner's run: its options from the knobs or the djin,
 *        then its flags, and its report's destination.
 *
 * @param[in]  _argc     the argument count, as main received it.
 * @param[in]  _argv     the arguments, as main received them.
 * @param[out] _options  the run's options.
 * @param[out] _out      the report's destination, opened.
 * @return -1 when the run goes on; otherwise the exit code to end it with:
 *         D_TEST_SUITE_EXIT_PASSED after --help, D_TEST_SUITE_EXIT_ERROR for
 *         a refused value or flag, or a destination that could not be had.
 */
static
int
d_internal_test_suite_prepare(
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options,
    struct dj_test_suite_out*     _out
)
{
    // the knobs, or the djin; a refused environment value is an error
    if (d_test_suite_options_load(_options,
                                  ( (_argc > 0) &&
                                    (_argv) ) ? _argv[0] : NULL) != 0)
    {
        return D_TEST_SUITE_EXIT_ERROR;
    }

    const int parsed = d_test_suite_options_parse(_options,
                                                  _argc,
                                                  _argv);

    // --help exits passed; a refused argument, with an error
    if (parsed != 0)
    {
        return (parsed > 0) ? D_TEST_SUITE_EXIT_PASSED
                            : D_TEST_SUITE_EXIT_ERROR;
    }

#if !D_INTERNAL_TEST_SUITE_LISTENERS
    // the JUnit report is a listener: a build without them has none
    if (_options->report_junit)
    {
        fprintf(stderr,
                "error: the JUnit report '%s' needs the listeners "
                "(D_CFG_TEST_LISTENERS 1)\n",
                _options->report_junit);

        return D_TEST_SUITE_EXIT_ERROR;
    }
#endif  // !D_INTERNAL_TEST_SUITE_LISTENERS

    // the report's destination, opened when it is a file
    if (!d_internal_test_suite_out_open(_out,
                                        _options))
    {
        char reason[128] = {0};

        fprintf(stderr,
                "error: could not open the report's output '%s': %s\n",
                _options->output,
                d_internal_test_suite_reason(errno,
                                             reason,
                                             sizeof(reason)));

        return D_TEST_SUITE_EXIT_ERROR;
    }

    // the file opened is the suite's stream; no output names it again
    if (_out->opened)
    {
        _options->stream = _out->opened;
        _options->output = NULL;
    }

    return -1;
}

/**
 * @brief Binds a run's own listeners to its suite: the JUnit report, the
 *        streams and the state, as the options ask; each says on stderr
 *        when it cannot be bound.
 *
 * @param[in,out] _suite        the run's suite.
 * @param[in]     _options      the run's options.
 * @param[in,out] _state        the results remembered between runs, or
 *                              `NULL`.
 * @param[out]    _report_lost  set when one could not be bound.
 */
static
void
d_internal_test_suite_bind_own(
    struct dj_test_suite*               _suite,
    const struct dj_test_suite_options* _options,
    struct dj_test_state*               _state,
    bool*                               _report_lost
)
{
    // the JUnit report, a listener of each run's; the last run's stays
    if ( (_options->report_junit) &&
         (!d_test_suite_report_junit(_suite,
                                     _options->report_junit)) )
    {
        fprintf(stderr,
                "error: could not make the JUnit report '%s'\n",
                _options->report_junit);
        *_report_lost = true;
    }

    // the streams, each a listener of each run's; the last run's stays
    if ( (_options->report_tap) &&
         (!d_test_suite_report_tap(_suite,
                                   _options->report_tap)) )
    {
        fprintf(stderr,
                "error: could not make the TAP stream '%s'\n",
                _options->report_tap);
        *_report_lost = true;
    }

    if ( (_options->report_json) &&
         (!d_test_suite_report_json(_suite,
                                    _options->report_json)) )
    {
        fprintf(stderr,
                "error: could not make the JSON stream '%s'\n",
                _options->report_json);
        *_report_lost = true;
    }

    // the state, which keeps each test's result; the caller saves it
    if ( (_state) &&
         (!d_test_suite_remember(_suite,
                                 _state)) )
    {
        fprintf(stderr,
                "error: the state file '%s' needs the listeners "
                "(D_CFG_TEST_LISTENERS 1)\n",
                (_options->state) ? _options->state : "");
        *_report_lost = true;
    }

    return;
}

/**
 * @brief Says before a run's first test what its state file changes: that
 *        it reruns last time's failures, or runs every test since none
 *        failed, or runs the failures first.
 *
 * @param[in] _out      the report's destination.
 * @param[in] _options  the run's options.
 * @param[in] _state    the results remembered between runs, or `NULL`.
 */
static
void
d_internal_test_suite_memory_note(
    const struct dj_test_suite_out*     _out,
    const struct dj_test_suite_options* _options,
    const struct dj_test_state*         _state
)
{
    const size_t      failures = d_test_state_failures(_state);
    const char* const tests    = (failures == 1u) ? "test" : "tests";

    // nothing asked of the state
    if ( (!_state) ||
         ( (!_options->rerun_failed) &&
           (!_options->failed_first) ) )
    {
        return;
    }

    if ( (_options->rerun_failed) &&
         (failures == 0u) )
    {
        d_internal_test_suite_out_printf(_out,
                                         "no test failed last time (%s): "
                                         "running every test\n",
                                         _options->state);
    }
    else if (_options->rerun_failed)
    {
        d_internal_test_suite_out_printf(_out,
                                         "rerunning the %lu %s that failed "
                                         "last time (%s)\n",
                                         (unsigned long)failures,
                                         tests,
                                         _options->state);
    }
    else if (failures != 0u)
    {
        d_internal_test_suite_out_printf(_out,
                                         "running first the %lu %s that "
                                         "failed last time (%s)\n",
                                         (unsigned long)failures,
                                         tests,
                                         _options->state);
    }

    return;
}

/**
 * @brief Adds every module to a run's suite in the run's order: walked and
 *        run as they are added, or, in a jobs run, collected and then
 *        handed to its workers (section 25).
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _options  the run's options.
 * @param[in]     _out      the report's destination.
 * @param[in]     _modules  the module specs.
 * @param[in]     _count    how many.
 * @param[in]     _order    the run's order; `NULL` for as written.
 */
static
void
d_internal_test_suite_add_modules(
    struct dj_test_suite*                    _suite,
    const struct dj_test_suite_options*      _options,
    const struct dj_test_suite_out*          _out,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count,
    const size_t*                            _order
)
{
    int          mode     = D_TEST_JOBS_POOL;
    char         why[160] = {0};
    const size_t jobs     = d_test_jobs(_options,
                                        &mode,
                                        why,
                                        sizeof(why));

    // a run that asked for jobs and takes one says why; so does one that
    // asked for threads and takes worker processes
    if (why[0] != '\0')
    {
        d_internal_test_suite_out_printf(_out,
                                         (jobs > 1u)
                                             ? "jobs:    in worker processes: "
                                               "%s\n"
                                             : "jobs:    one at a time: %s\n",
                                         why);
    }

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
    // a jobs run collects its tests as the modules are walked
    struct dj_internal_test_suite_plan plan = { NULL, 0, 0 };

    _suite->jobs_plan = (jobs > 1u) ? &plan : NULL;
#else
    (void)jobs;
    (void)mode;
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

    for (size_t i = 0; i < _count; i++)
    {
        d_test_suite_add_module(_suite,
                                _modules[(_order) ? _order[i] : i]);
    }

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
    _suite->jobs_plan = NULL;

    if (jobs > 1u)
    {
        d_internal_test_suite_jobs_run(_suite,
                                       &plan,
                                       jobs,
                                       mode);
    }

    d_internal_test_suite_plan_free(&plan);
#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS

    return;
}

/**
 * @brief Runs every module once, in a suite of its own, and reports it.
 *
 * @param[in]  _options      the run's options.
 * @param[in]  _out          the report's destination.
 * @param[in]  _modules      the module specs; `NULL` adds none.
 * @param[in]  _count        how many there are.
 * @param[in]  _run          which run this is, from 0.
 * @param[in]  _seed         the run's seed; 0 for as written.
 * @param[in]  _state        the results remembered between runs, or `NULL`.
 * @param[out] _summary      the run's counts.
 * @param[out] _report_lost  `true` when the JUnit report could not be made.
 * @return the run's exit code, or -1 when its suite could not be made.
 */
static
int
d_internal_test_suite_run_once(
    const struct dj_test_suite_options*      _options,
    const struct dj_test_suite_out*          _out,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count,
    size_t                                   _run,
    uint32_t                                 _seed,
    struct dj_test_state*                    _state,
    struct dj_test_summary*                  _summary,
    bool*                                    _report_lost
)
{
    const size_t                runs  =
        (_options->repeat != 0) ? _options->repeat : 1;
    struct dj_test_suite* const suite = d_test_suite_new();

    // allocation failed
    if (!suite)
    {
        return -1;
    }

    d_test_suite_set_options(suite,
                             _options);
    d_internal_test_suite_bind_own(suite,
                                   _options,
                                   _state,
                                   _report_lost);

    // a run that picks a test tagged focus runs only such tests, unless it
    // forbids focus (section 26)
    suite->focus = ( (_modules)                &&
                     (!_options->focus_fails)  &&
                     (d_internal_test_suite_focus_count(
                          _options,
                          d_internal_test_suite_rerun(suite),
                          _modules,
                          _count) != 0u) );

    // a repeated run's own heading
    if (runs > 1)
    {
        d_internal_test_suite_out_printf(_out,
                                         "\n-- run %lu of %lu --\n",
                                         (unsigned long)(_run + 1),
                                         (unsigned long)runs);
    }

    d_internal_test_suite_memory_note(_out,
                                      _options,
                                      _state);

    // a shuffled run's seed, said before its first test, so a run that
    // crashes still says it
    if (_seed != 0u)
    {
        d_internal_test_suite_out_printf(_out,
                                         "shuffled with seed %lu (--seed=%lu "
                                         "runs this order again)\n",
                                         (unsigned long)_seed,
                                         (unsigned long)_seed);
    }

    const size_t  count = (_modules) ? _count : 0;
    size_t* const order = d_internal_test_suite_arrange(
                              count,
                              _seed,
                              d_internal_test_suite_first(suite),
                              "",
                              NULL,
                              d_internal_test_suite_module_name_at,
                              _modules);

    suite->order_seed = _seed;

    // every module spec, in the run's order; a NULL array adds nothing
    d_internal_test_suite_add_modules(suite,
                                      _options,
                                      _out,
                                      _modules,
                                      count,
                                      order);
    free(order);

    const int code = d_test_suite_run(suite,
                                      _summary);

    d_test_suite_free(suite);

    return code;
}

/**
 * @brief The seed of one run of a repeated shuffled run: the first run's
 *        seed, then each next one, never 0.
 *
 * @param[in] _first  the first run's seed; 0 for as written.
 * @param[in] _run    which run, from 0.
 * @return the run's seed; 0 when the run is not shuffled.
 */
static
uint32_t
d_internal_test_suite_run_seed(
    uint32_t _first,
    size_t   _run
)
{
    const uint32_t seed = _first + (uint32_t)_run;

    // as written, or a seed that wrapped to 0
    if (_first == 0u)
    {
        return 0u;
    }

    return (seed != 0u) ? seed : 1u;
}

/**
 * @brief Lists a spec row's tests the filter picks: the row's, or, in a run
 *        of a test a case, each of its cases', name[case]; in a focused run,
 *        only when focus tags the row (section 26).
 *
 * @param[in] _out     the destination; `NULL` only counts.
 * @param[in] _filter  the filter.
 * @param[in] _rerun   a rerun's state, or `NULL`.
 * @param[in] _each    whether each case is a test of its own.
 * @param[in] _focus   whether only the tests tagged focus count.
 * @param[in] _module  the module's spec.
 * @param[in] _block   the block's spec.
 * @param[in] _test    the row.
 * @return how many it named, or would have.
 */
static
size_t
d_internal_test_suite_list_row(
    const struct dj_test_suite_out*   _out,
    const char*                       _filter,
    const struct dj_test_state*       _rerun,
    bool                              _each,
    bool                              _focus,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    const struct dj_test_case_spec*   _test
)
{
    char* const  tags  = d_internal_test_suite_spec_tags(NULL,
                                                         _module,
                                                         _block,
                                                         _test);
    const size_t cases = ( (_each) &&
                           (_test->each) ) ? d_test_each_count(_test->each)
                                           : 0u;
    size_t       named = 0u;

    // a row focus does not tag, in a focused run, names nothing
    if ( (_focus) &&
         (!d_internal_test_suite_focused(tags)) )
    {
        free(tags);

        return 0u;
    }

    // the row's test, or each case's
    for (size_t i = 0; ( (i < cases) ||
                         ( (cases == 0u) &&
                           (i == 0u) ) ); i++)
    {
        char* const       made = (cases != 0u)
                                     ? d_internal_test_suite_case_name(_test,
                                                                       i)
                                     : NULL;
        const char* const name = (made) ? made
                               : (_test->name) ? _test->name : "";

        // a test the filter picks
        if (d_internal_test_suite_selected(_filter,
                                           _rerun,
                                           _module->name,
                                           _block->name,
                                           name,
                                           tags))
        {
            named++;

            if (_out)
            {
                d_internal_test_suite_out_printf(
                    _out,
                    "%s/%s/%s\n",
                    (_module->name) ? _module->name : "",
                    (_block->name) ? _block->name : "",
                    name);
            }
        }

        free(made);
    }

    free(tags);

    return named;
}

/**
 * @brief Names the tests a spec run would run, a path a line, in its order,
 *        and runs none: no hook, listener or test function is called.
 *
 * @param[in] _out      the destination.
 * @param[in] _options  the options: the filter, and what a state file
 *                      changes.
 * @param[in] _state    the results remembered between runs, or `NULL`.
 * @param[in] _modules  the module specs; `NULL` names none.
 * @param[in] _count    how many there are.
 * @param[in] _seed     the seed; 0 for as written.
 *
 * The destination is closed after. A seed the clock chose goes to stderr,
 * so the list stays paths.
 */
static
void
d_internal_test_suite_list_specs(
    struct dj_test_suite_out*                _out,
    const struct dj_test_suite_options*      _options,
    const struct dj_test_state*              _state,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count,
    uint32_t                                 _seed
)
{
    const char* const                 filter  = _options->filter;
    const bool                        clocked = (_options->seed == 0u);
    const struct dj_test_state* const rerun   =
        ( (_options->rerun_failed) &&
          (d_test_state_failures(_state) != 0u) ) ? _state : NULL;
    const struct dj_test_state* const first   =
        ( (_options->failed_first) &&
          (d_test_state_failures(_state) != 0u) ) ? _state : NULL;
    const size_t                      count   = (_modules) ? _count : 0;
    const bool                        focus   =
        ( (!_options->focus_fails) &&
          (d_internal_test_suite_focus_count(_options,
                                             rerun,
                                             _modules,
                                             count) != 0u) );
    size_t* const                     modules =
        d_internal_test_suite_arrange(count,
                                      _seed,
                                      first,
                                      "",
                                      NULL,
                                      d_internal_test_suite_module_name_at,
                                      _modules);

    // each module, block and test, in the run's order
    for (size_t m = 0; m < count; m++)
    {
        const struct dj_test_module_spec* const module =
            _modules[(modules) ? modules[m] : m];
        size_t* const blocks = d_internal_test_suite_arrange(
                                   module->count,
                                   _seed,
                                   first,
                                   module->name,
                                   NULL,
                                   d_internal_test_suite_block_name_at,
                                   module->blocks);

        for (size_t b = 0; b < module->count; b++)
        {
            const struct dj_test_block_spec* const block =
                &module->blocks[(blocks) ? blocks[b] : b];
            size_t* const tests = d_internal_test_suite_arrange(
                                      block->count,
                                      _seed,
                                      first,
                                      module->name,
                                      block->name,
                                      d_internal_test_suite_test_name_at,
                                      block->tests);

            for (size_t i = 0; i < block->count; i++)
            {
                (void)d_internal_test_suite_list_row(
                    _out,
                    filter,
                    rerun,
                    (_options->each == D_TEST_EACH_TESTS),
                    focus,
                    module,
                    block,
                    &block->tests[(tests) ? tests[i] : i]);
            }

            free(tests);
        }

        free(blocks);
    }

    free(modules);
    d_internal_test_suite_out_close(_out);

    // a seed the clock chose, said where the list is not
    if ( (_seed != 0u) &&
         (clocked) )
    {
        fprintf(stderr,
                "shuffled with seed %lu (--seed=%lu lists this order "
                "again)\n",
                (unsigned long)_seed,
                (unsigned long)_seed);
    }

    return;
}

/**
 * @brief Folds one run's exit code into a repeated run's: an error outranks
 *        a failure, which outranks a pass.
 *
 * @param[in] _code       the runs' exit code so far.
 * @param[in] _this_code  one run's.
 * @return the worse of the two.
 */
static
int
d_internal_test_suite_worse(
    int _code,
    int _this_code
)
{
    // an error, either way
    if ( (_code == D_TEST_SUITE_EXIT_ERROR) ||
         (_this_code == D_TEST_SUITE_EXIT_ERROR) )
    {
        return D_TEST_SUITE_EXIT_ERROR;
    }

    return ( (_code != D_TEST_SUITE_EXIT_PASSED) ||
             (_this_code != D_TEST_SUITE_EXIT_PASSED) )
               ? D_TEST_SUITE_EXIT_FAILED
               : D_TEST_SUITE_EXIT_PASSED;
}

/**
 * @brief Runs a spec run's runs, each a suite of its own, until the last or,
 *        hunting a flaky test, the first that fails.
 *
 * @param[in]  _options  the run's options.
 * @param[in]  _out      the report's destination.
 * @param[in]  _modules  the module specs.
 * @param[in]  _count    how many there are.
 * @param[in]  _seed     the first run's seed; 0 for as written.
 * @param[in]  _state    the results remembered between runs, or `NULL`.
 * @param[out] _total    the runs' counts, summed.
 * @param[out] _ran      how many runs ran.
 * @param[out] _failed   how many of them failed.
 * @return the runs' exit code, or -1 when a suite could not be made.
 */
static
int
d_internal_test_suite_runs(
    const struct dj_test_suite_options*      _options,
    const struct dj_test_suite_out*          _out,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count,
    uint32_t                                 _seed,
    struct dj_test_state*                    _state,
    struct dj_test_summary*                  _total,
    size_t*                                  _ran,
    size_t*                                  _failed
)
{
    const size_t runs = (_options->repeat != 0) ? _options->repeat : 1;
    int          code = D_TEST_SUITE_EXIT_PASSED;

    // each run, a suite of its own
    for (size_t run = 0; run < runs; run++)
    {
        struct dj_test_summary summary     = {0};
        bool                   report_lost = false;
        const int              this_code   =
            d_internal_test_suite_run_once(
                _options,
                _out,
                _modules,
                _count,
                run,
                d_internal_test_suite_run_seed(_seed,
                                               run),
                _state,
                &summary,
                &report_lost);

        // allocation failed
        if (this_code < 0)
        {
            return -1;
        }

        // a JUnit report that could not be made is the run's error
        code = d_internal_test_suite_worse(
                   code,
                   (report_lost) ? D_TEST_SUITE_EXIT_ERROR
                                 : D_TEST_SUITE_EXIT_PASSED);
        d_internal_test_suite_add_summary(_total,
                                          &summary);
        (*_ran)++;

        // a failing run, which counts
        if (this_code != D_TEST_SUITE_EXIT_PASSED)
        {
            (*_failed)++;
            code = d_internal_test_suite_worse(code,
                                               this_code);

            // hunting a flaky test ends at its first failing run
            if (_options->repeat_until == D_TEST_SUITE_REPEAT_UNTIL_FAILURE)
            {
                break;
            }
        }
    }

    return code;
}

/**
 * @brief Reads the state file the options name, if they name one.
 *
 * @warning Allocates: the caller frees the state.
 *
 * @param[in]  _options  the run's options.
 * @param[out] _state    receives the state, or `NULL` when none is asked.
 * @return `false` when one was asked and could not be read, which is said
 *         on stderr.
 */
static
bool
d_internal_test_suite_load_state(
    const struct dj_test_suite_options* _options,
    struct dj_test_state**              _state
)
{
    *_state = NULL;

    // none asked
    if (!_options->state)
    {
        return true;
    }

    *_state = d_test_state_load(_options->state);

    // not a state file this run reads, or no memory
    if (!*_state)
    {
        fprintf(stderr,
                "error: could not read '%s' as a state file, so the run "
                "leaves it alone\n",
                _options->state);

        return false;
    }

    return true;
}

/**
 * @brief Writes a run's state file, if it has one, and frees the state.
 *
 * @param[in] _state  the state, or `NULL`.
 * @param[in] _path   its path, for the error.
 * @param[in] _code   the runs' exit code.
 * @return the exit code, an error when the file could not be written whole.
 */
static
int
d_internal_test_suite_save_state(
    struct dj_test_state* _state,
    const char*           _path,
    int                   _code
)
{
    int code = _code;

    // a state that could not be written whole is the run's error
    if ( (_state) &&
         (!d_test_state_save(_state)) )
    {
        fprintf(stderr,
                "error: could not write the state file '%s' whole\n",
                (_path) ? _path : "");
        code = D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_state_free(_state);

    return code;
}

/**
 * @brief A run that lists its probes: their forced answers set as the
 *        options say, each probe's answer printed where the report goes,
 *        and no test run (test_probe.h).
 *
 * @param[in]     _options  the run's options.
 * @param[in,out] _out      the destination, closed here.
 * @param[in]     _state    the state file's results, freed here; may be
 *                          `NULL`.
 * @return D_TEST_SUITE_EXIT_PASSED.
 */
static
int
d_internal_test_suite_probes_listed(
    const struct dj_test_suite_options* _options,
    struct dj_test_suite_out*           _out,
    struct dj_test_state*               _state
)
{
    (void)d_test_probes_configure(_options->assume,
                                  _options->deny,
                                  _options->unknown_probe_fails);
    d_internal_test_suite_list_probes(_out);
    d_test_state_free(_state);
    d_internal_test_suite_out_close(_out);

    return D_TEST_SUITE_EXIT_PASSED;
}

/**
 * @brief A spec run that lists in place of running: the probes, or the
 *        tests the run would run, in its first run's order.
 *
 * @param[in]     _options  the run's options.
 * @param[in,out] _out      the destination, closed when it lists.
 * @param[in]     _state    the results remembered between runs, or `NULL`;
 *                          freed when it lists.
 * @param[in]     _modules  the module specs.
 * @param[in]     _count    how many there are.
 * @param[in]     _seed     the first run's seed; 0 for as written.
 * @return the run's exit code when it is a list; -1 when it is not.
 */
static
int
d_internal_test_suite_listed(
    const struct dj_test_suite_options*      _options,
    struct dj_test_suite_out*                _out,
    struct dj_test_state*                    _state,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count,
    uint32_t                                 _seed
)
{
    // a listing of the probes runs no test either (test_probe.h)
    if (_options->list_probes)
    {
        return d_internal_test_suite_probes_listed(_options,
                                                   _out,
                                                   _state);
    }

    // a list names the tests, in the first run's order, and runs none
    if (_options->list)
    {
        d_internal_test_suite_list_specs(_out,
                                         _options,
                                         _state,
                                         _modules,
                                         _count,
                                         _seed);
        d_test_state_free(_state);

        return D_TEST_SUITE_EXIT_PASSED;
    }

    return -1;
}

/*
d_test_run_modules
  Every module is added even after one fails to record, so the report shows
as much as the suite managed to hold. An output by name is opened here, once,
and the suite writes to it as its stream, so the heading and the report share
the file; one that cannot be opened ends the run before any test, with an
error.
  A repeated run builds a suite per run, each reported in full under its own
heading, then prints the runs' totals: it fails when any run failed, and is
an error when any run was.
  The options start where d_test_suite_options_load says, and the flags go
over them; a refused environment value ends the run with an error, as a
refused flag does.
  A state file is read once, before the first run, and written once, after
the last; one that cannot be read ends the run before any test, with an
error, and is left as it was.
*/
int
d_test_run_modules(
    int                                      _argc,
    char**                                   _argv,
    const char*                              _title,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count
)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_suite_out     out     = {0};
    const int                    early   =
        d_internal_test_suite_prepare(_argc,
                                      _argv,
                                      &options,
                                      &out);

    // --help, or a run that could not start
    if (early >= 0)
    {
        return early;
    }

    // a watch sees what it watches as the run starts, and passes over the
    // report's file, which the run opened by its name (section 26)
    struct dj_test_watch* const watch = d_test_watch_begin(_argc,
                                                           _argv,
                                                           &options);

    d_internal_test_watch_own_name(watch,
                                   out.named);
    const size_t           runs   = (options.repeat != 0) ? options.repeat : 1;
    const uint32_t         seed   = (options.shuffle)
                                        ? d_test_seed(options.seed)
                                        : 0u;
    struct dj_test_summary total  = {0};
    size_t                 ran    = 0;
    size_t                 failed = 0;
    struct dj_test_state*  state  = NULL;

    // a state file that cannot be read is left alone, and ends the run
    if (!d_internal_test_suite_load_state(&options,
                                          &state))
    {
        d_internal_test_suite_out_close(&out);
        d_test_watch_free(watch);

        return D_TEST_SUITE_EXIT_ERROR;
    }

    const int listed = d_internal_test_suite_listed(&options,
                                                    &out,
                                                    state,
                                                    _modules,
                                                    _count,
                                                    seed);

    // a list, of the probes or of the tests, runs no test
    if (listed >= 0)
    {
        return listed;
    }

    // the heading goes where the report goes
    d_internal_test_suite_out_printf(&out,
                                     "== %s ==\n",
                                     (_title) ? _title : "tests");

    const int ran_code = d_internal_test_suite_runs(&options,
                                                    &out,
                                                    _modules,
                                                    _count,
                                                    seed,
                                                    state,
                                                    &total,
                                                    &ran,
                                                    &failed);

    // allocation failed
    if (ran_code < 0)
    {
        d_test_state_free(state);
        d_internal_test_suite_out_close(&out);
        d_test_watch_free(watch);
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    const int code = d_internal_test_suite_save_state(state,
                                                      options.state,
                                                      ran_code);

    // a repeated run's totals
    if (runs > 1)
    {
        d_internal_test_suite_print_runs(&out,
                                         &total,
                                         ran,
                                         failed,
                                         code);
    }

    d_internal_test_suite_out_close(&out);

    // a watch waits for a change, then runs the program again
    return d_test_watch_end(watch,
                            code);
}


//==============================================================================
// 6.  TEXT
//==============================================================================

// D_INTERNAL_TEST_SUITE_TEXT_OK
//   constant: a side of a text check was had.
#define D_INTERNAL_TEST_SUITE_TEXT_OK         0

// D_INTERNAL_TEST_SUITE_TEXT_NONE
//   constant: a side of a text check had no bytes and no path.
#define D_INTERNAL_TEST_SUITE_TEXT_NONE       1

// D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE
//   constant: a side's file could not be read.
#define D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE 2

// D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY
//   constant: a side's file did not fit in memory.
#define D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY  3

// D_INTERNAL_TEST_SUITE_DIFF_NONE
//   constant: a text comparison found every line the same.
#define D_INTERNAL_TEST_SUITE_DIFF_NONE 0

// D_INTERNAL_TEST_SUITE_DIFF_LINE
//   constant: a text comparison found a line that differs.
#define D_INTERNAL_TEST_SUITE_DIFF_LINE 1

// D_INTERNAL_TEST_SUITE_DIFF_ENDS
//   constant: a text comparison found one side ran out of lines first.
#define D_INTERNAL_TEST_SUITE_DIFF_ENDS 2

// D_INTERNAL_TEST_SUITE_TEXT_SHOWN
//   constant: the longest line a note shows whole; a longer one is shown as
// this many bytes around the column.
#define D_INTERNAL_TEST_SUITE_TEXT_SHOWN 120

// D_INTERNAL_TEST_SUITE_TEXT_READ
//   constant: the bytes a file's buffer first holds; it doubles from there.
#define D_INTERNAL_TEST_SUITE_TEXT_READ 4096

// dj_test_suite_side
//   struct: one side of a text check, as it is compared.
struct dj_test_suite_side
{
    const char* bytes;   // the text; NULL when it could not be had
    size_t      length;  // its length
    char*       owned;   // a file's bytes, freed after the check
    int         state;   // D_INTERNAL_TEST_SUITE_TEXT_*
    int         error;   // errno, when a file could not be read
    const char* path;    // the file, for the note
};

// dj_test_suite_line
//   struct: one line of a side: its bytes, without its LF or a CR before it.
struct dj_test_suite_line
{
    size_t start;  // its first byte
    size_t end;    // one past its last
};

// dj_test_suite_diff
//   struct: the first difference between two sides' lines.
struct dj_test_suite_diff
{
    int                       kind;      // D_INTERNAL_TEST_SUITE_DIFF_*
    size_t                    line;      // lines alike before it, plus a
                                         // line that differs
    size_t                    column;    // the first differing byte, from 1
    struct dj_test_suite_line got;       // got's line; or the next line of
                                         // the side that goes on
    struct dj_test_suite_line want;      // want's line
    bool                      got_ends;  // got ran out first, not want
    size_t                    more;      // the lines the other side has left
};

/*
d_test_text_buffer
  A NULL buffer of length 0 is the empty text, as an empty range is; with any
other length it is no text, so the check fails rather than reading nothing.
*/
struct dj_test_text
d_test_text_buffer(
    const char* _text,
    size_t      _length
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    text.text   = ( (!_text) &&
                    (_length == 0) ) ? "" : _text;
    text.length = (text.text) ? _length : 0;

    return text;
}

/*
d_test_text_cstr
  NULL is no text, as d_test_suite_str_equal holds NULL apart from "".
*/
struct dj_test_text
d_test_text_cstr(
    const char* _text
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    // a string up to its NUL; NULL stays no text
    if (_text)
    {
        text.text   = _text;
        text.length = strlen(_text);
    }

    return text;
}

/*
d_test_text_file
  Nothing is read until the check: the file is read whole then, and freed
after it.
*/
struct dj_test_text
d_test_text_file(
    const char* _path
)
{
    struct dj_test_text text = { NULL, 0, NULL };

    text.path = _path;

    return text;
}

/**
 * @brief Reads a side's file whole, in binary.
 *
 * @param[in,out] _side  the side, with its path; receives the bytes, or the
 *                       state and errno of a file that could not be read.
 *
 * Reads until a read gives nothing, so a file whose size is not known in
 * advance (a pipe, a file still growing) is read as far as it goes.
 */
static
void
d_internal_test_suite_read(
    struct dj_test_suite_side* _side
)
{
    errno = 0;

    FILE* const file = d_internal_test_suite_fopen(_side->path,
                                                   "rb");

    // a file that cannot be opened
    if (!file)
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE;
        _side->error = errno;

        return;
    }

    size_t capacity = 0;
    size_t got      = 0;

    // read until a read gives nothing: the end, or an error
    do
    {
        // a full buffer grows: to the first size, then by doubling
        if (_side->length == capacity)
        {
            size_t grown_capacity = D_INTERNAL_TEST_SUITE_TEXT_READ;

            // the doubling must be representable
            if ( (capacity != 0) &&
                 (d_ckd_mul(&grown_capacity,
                            capacity,
                            (size_t)2)) )
            {
                _side->state = D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY;

                break;
            }

            char* const grown = (char*)realloc(_side->owned,
                                               grown_capacity);

            // realloc failed: what was read is freed with the side
            if (!grown)
            {
                _side->state = D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY;

                break;
            }

            _side->owned = grown;
            capacity     = grown_capacity;
        }

        got = fread(_side->owned + _side->length,
                    1,
                    capacity - _side->length,
                    file);
        _side->length += got;
    } while (got != 0);

    // a read that stopped on an error, not at the end
    if ( (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (ferror(file)) )
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE;
        _side->error = errno;
    }

    fclose(file);

    // the bytes, when every one was read
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK)
    {
        _side->bytes = _side->owned;
    }

    return;
}

/**
 * @brief Has one side of a text check: its bytes, or why there are none.
 *
 * @param[out] _side  the side.
 * @param[in]  _text  what the caller gave.
 */
static
void
d_internal_test_suite_side(
    struct dj_test_suite_side* _side,
    struct dj_test_text        _text
)
{
    memset(_side,
           0,
           sizeof(*_side));

    // bytes in memory are compared where they are
    if (_text.text)
    {
        _side->bytes  = _text.text;
        _side->length = _text.length;

        return;
    }

    // no bytes and no file: no text
    if (!_text.path)
    {
        _side->state = D_INTERNAL_TEST_SUITE_TEXT_NONE;

        return;
    }

    _side->path = _text.path;
    d_internal_test_suite_read(_side);

    return;
}

/**
 * @brief Takes the next line of a side.
 *
 * @param[in]     _side  the side.
 * @param[in,out] _at    where the line starts; moved past its LF.
 * @param[out]    _line  the line, without its LF or a CR just before it.
 * @return `true` if there was a line, `false` at the end of the side.
 *
 * A text that ends with an LF has no line after it; one that does not ends
 * with a line that has no LF.
 */
static
bool
d_internal_test_suite_next_line(
    const struct dj_test_suite_side* _side,
    size_t*                          _at,
    struct dj_test_suite_line*       _line
)
{
    // no line left
    if (*_at >= _side->length)
    {
        return false;
    }

    const char* const lf = (const char*)memchr(_side->bytes + *_at,
                                               '\n',
                                               _side->length - *_at);

    _line->start = *_at;

    // the last line, with no LF: it runs to the end
    if (!lf)
    {
        _line->end = _side->length;
        *_at       = _side->length;

        return true;
    }

    _line->end = (size_t)(lf - _side->bytes);
    *_at       = _line->end + 1;

    // a CR just before the LF is not the line's
    if ( (_line->end > _line->start) &&
         (_side->bytes[_line->end - 1] == '\r') )
    {
        _line->end--;
    }

    return true;
}

/**
 * @brief Whether a side ends cleanly: empty, or with an LF.
 *
 * @param[in] _side  the side.
 * @return `true` if it is empty or its last byte is an LF.
 */
static
bool
d_internal_test_suite_ends_clean(
    const struct dj_test_suite_side* _side
)
{
    return ( (_side->length == 0) ||
             (_side->bytes[_side->length - 1] == '\n') );
}

/**
 * @brief Finds the first line in which two sides differ.
 *
 * @param[in]  _got   the actual side.
 * @param[in]  _want  the expected side.
 * @param[out] _diff  what was found.
 *
 * Lines are compared byte for byte; the first that differs gives its column,
 * which is one past the shorter line when one line begins the other. When a
 * side runs out first, the other's remaining lines are counted.
 */
static
void
d_internal_test_suite_compare(
    const struct dj_test_suite_side* _got,
    const struct dj_test_suite_side* _want,
    struct dj_test_suite_diff*       _diff
)
{
    size_t                    at_got  = 0;
    size_t                    at_want = 0;
    struct dj_test_suite_line got     = { 0, 0 };
    struct dj_test_suite_line want    = { 0, 0 };

    memset(_diff,
           0,
           sizeof(*_diff));

    // a line from each side, until they differ or both end
    for (;;)
    {
        const bool has_got  = d_internal_test_suite_next_line(_got,
                                                              &at_got,
                                                              &got);
        const bool has_want = d_internal_test_suite_next_line(_want,
                                                              &at_want,
                                                              &want);

        // both ended together: no line differs
        if ( (!has_got) &&
             (!has_want) )
        {
            return;
        }

        // one ended: the other's next line, and how many it has left
        if ( (!has_got) ||
             (!has_want) )
        {
            const struct dj_test_suite_side* const other =
                (has_got) ? _got : _want;
            size_t                                 at    =
                (has_got) ? at_got : at_want;
            struct dj_test_suite_line              rest  = { 0, 0 };

            _diff->kind     = D_INTERNAL_TEST_SUITE_DIFF_ENDS;
            _diff->got_ends = (!has_got);
            _diff->got      = (has_got) ? got : want;
            _diff->more     = 1;

            // count the rest of the side that goes on
            while (d_internal_test_suite_next_line(other,
                                                   &at,
                                                   &rest))
            {
                _diff->more++;
            }

            return;
        }

        const size_t got_length  = got.end - got.start;
        const size_t want_length = want.end - want.start;
        const size_t shorter     = (got_length < want_length) ? got_length
                                                              : want_length;
        size_t       i           = 0;

        _diff->line++;

        // the bytes the lines share, while they agree
        while ( (i < shorter) &&
                (_got->bytes[got.start + i] == _want->bytes[want.start + i]) )
        {
            i++;
        }

        // a byte that differs, or one line longer than the other
        if ( (i < shorter) ||
             (got_length != want_length) )
        {
            _diff->kind   = D_INTERNAL_TEST_SUITE_DIFF_LINE;
            _diff->column = i + 1;
            _diff->got    = got;
            _diff->want   = want;

            return;
        }
    }

    return;
}

/**
 * @brief Puts one side's line on a note, labelled, quoted, and cut to a
 *        window when it is long.
 *
 * @param[in,out] _note   the note.
 * @param[in]     _label  what precedes the line ("\n  got:  ", ...).
 * @param[in]     _side   the side.
 * @param[in]     _line   the line.
 * @param[in]     _start  the window's first byte, from the line's start.
 */
static
void
d_internal_test_suite_put_line(
    struct dj_test_suite_writer*     _note,
    const char*                      _label,
    const struct dj_test_suite_side* _side,
    struct dj_test_suite_line        _line,
    size_t                           _start
)
{
    const size_t length = _line.end - _line.start;
    size_t       end    = _start + D_INTERNAL_TEST_SUITE_TEXT_SHOWN;

    // a window that reaches past the line stops at its end
    if ( (end > length) ||
         (end < _start) )
    {
        end = length;
    }

    d_internal_test_suite_puts(_note,
                               _label);
    d_internal_test_suite_put_quoted(_note,
                                     _side->bytes + _line.start,
                                     (_start < length) ? _start : length,
                                     end,
                                     length);

    return;
}

/**
 * @brief Where two lines' window starts: 0 when both fit, otherwise the
 *        column's byte less half the window, held inside the longer line.
 *
 * @param[in] _column   the first differing byte, from 1.
 * @param[in] _longest  the longer line's length.
 * @return the first byte shown of each line.
 *
 * Both lines share one window, so the bytes at the column stay level.
 */
static
size_t
d_internal_test_suite_window(
    size_t _column,
    size_t _longest
)
{
    const size_t half  = D_INTERNAL_TEST_SUITE_TEXT_SHOWN / 2;
    size_t       start = 0;

    // lines that fit are shown whole
    if (_longest <= D_INTERNAL_TEST_SUITE_TEXT_SHOWN)
    {
        return 0;
    }

    start = ((_column - 1) > half) ? ((_column - 1) - half) : 0;

    // a window held inside the longer line, never short of its full width
    if (start > (_longest - D_INTERNAL_TEST_SUITE_TEXT_SHOWN))
    {
        start = _longest - D_INTERNAL_TEST_SUITE_TEXT_SHOWN;
    }

    return start;
}

/**
 * @brief Writes the note of two sides that differ.
 *
 * @param[in,out] _note  the note.
 * @param[in]     _name  the check's name.
 * @param[in]     _got   the actual side.
 * @param[in]     _want  the expected side.
 * @param[in]     _diff  the first difference between their lines.
 *
 * The first line says what differs; the lines after it show it. A side that
 * ends without a final newline, when the other does not, is said last.
 */
static
void
d_internal_test_suite_write_diff(
    struct dj_test_suite_writer*     _note,
    const char*                      _name,
    const struct dj_test_suite_side* _got,
    const struct dj_test_suite_side* _want,
    const struct dj_test_suite_diff* _diff
)
{
    const bool got_clean  = d_internal_test_suite_ends_clean(_got);
    const bool want_clean = d_internal_test_suite_ends_clean(_want);

    d_internal_test_suite_puts(_note,
                               _name);
    d_internal_test_suite_puts(_note,
                               ": ");

    // a line that differs, a side that ran out, or only the end
    if (_diff->kind == D_INTERNAL_TEST_SUITE_DIFF_LINE)
    {
        const size_t got_length  = _diff->got.end - _diff->got.start;
        const size_t want_length = _diff->want.end - _diff->want.start;
        const size_t start       =
            d_internal_test_suite_window(_diff->column,
                                         (got_length > want_length)
                                             ? got_length
                                             : want_length);

        d_internal_test_suite_puts(_note,
                                   "line ");
        d_internal_test_suite_put_count(_note,
                                        _diff->line);
        d_internal_test_suite_puts(_note,
                                   " differs, at column ");
        d_internal_test_suite_put_count(_note,
                                        _diff->column);
        d_internal_test_suite_put_line(_note,
                                       "\n  got:  ",
                                       _got,
                                       _diff->got,
                                       start);
        d_internal_test_suite_put_line(_note,
                                       "\n  want: ",
                                       _want,
                                       _diff->want,
                                       start);
    }
    else if (_diff->kind == D_INTERNAL_TEST_SUITE_DIFF_ENDS)
    {
        const char* const ended = (_diff->got_ends) ? "got" : "want";
        const char* const other = (_diff->got_ends) ? "want" : "got";

        d_internal_test_suite_puts(_note,
                                   ended);

        // an empty side has no line to end after
        if (_diff->line == 0)
        {
            d_internal_test_suite_puts(_note,
                                       " is empty, ");
        }
        else
        {
            d_internal_test_suite_puts(_note,
                                       " ends after line ");
            d_internal_test_suite_put_count(_note,
                                            _diff->line);
            d_internal_test_suite_puts(_note,
                                       ", ");
        }

        d_internal_test_suite_puts(_note,
                                   other);
        d_internal_test_suite_puts(_note,
                                   " has ");
        d_internal_test_suite_put_count(_note,
                                        _diff->more);
        d_internal_test_suite_puts(_note,
                                   (_diff->line == 0) ? " line" : " more line");
        d_internal_test_suite_puts(_note,
                                   (_diff->more == 1) ? "" : "s");
        d_internal_test_suite_put_line(_note,
                                       (_diff->got_ends) ? "\n  want: "
                                                         : "\n  got:  ",
                                       (_diff->got_ends) ? _want : _got,
                                       _diff->got,
                                       0);
    }
    else
    {
        d_internal_test_suite_puts(_note,
                                   "only the final newline differs");
    }

    // one side without a final newline, said after any line that differs
    if (got_clean != want_clean)
    {
        d_internal_test_suite_puts(_note,
                                   (got_clean) ? "\n  want: " : "\n  got:  ");
        d_internal_test_suite_puts(_note,
                                   "ends without a final newline");
    }

    return;
}

/**
 * @brief Puts on a note why a side could not be compared, when it could not.
 *
 * @param[in,out] _note   the note.
 * @param[in]     _label  what precedes the reason ("\n  got:  ", ...).
 * @param[in]     _side   the side.
 */
static
void
d_internal_test_suite_put_unread(
    struct dj_test_suite_writer*     _note,
    const char*                      _label,
    const struct dj_test_suite_side* _side
)
{
    // a side that was had says nothing
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_OK)
    {
        return;
    }

    d_internal_test_suite_puts(_note,
                               _label);

    // no text, or a file that could not be read or held
    if (_side->state == D_INTERNAL_TEST_SUITE_TEXT_NONE)
    {
        d_internal_test_suite_puts(_note,
                                   "no text (NULL)");

        return;
    }

    d_internal_test_suite_puts(_note,
                               (_side->state ==
                                D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)
                                   ? "out of memory reading "
                                   : "cannot read ");
    d_internal_test_suite_put_quoted(_note,
                                     _side->path,
                                     0,
                                     strlen(_side->path),
                                     strlen(_side->path));

    // the system's reason, when it gave one
    if ( (_side->state == D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE) &&
         (_side->error != 0) )
    {
        char              reason[128] = {0};
        const char* const text        =
            d_internal_test_suite_reason(_side->error,
                                         reason,
                                         sizeof(reason));

        d_internal_test_suite_puts(_note,
                                   ": ");
        d_internal_test_suite_puts(_note,
                                   text);
    }

    return;
}

/**
 * @brief Places a failed text check's note: beneath the check, in the sink,
 *        or after the check's line on stderr.
 *
 * @param[in,out] _suite  the suite the check went to; `NULL` for the sink
 *                        installed, or stderr when there is none.
 * @param[in,out] _note   the note; a suite that keeps it takes its text.
 */
static
void
d_internal_test_suite_place_note(
    struct dj_test_suite*        _suite,
    struct dj_test_suite_writer* _note
)
{
    // no suite: the sink, or stderr; a suite: the check's test, which is
    // open now
    if ( (!_suite) &&
         (dj_internal_test_suite_sink) )
    {
        // a sink that takes notes
        if (dj_internal_test_suite_sink->note)
        {
            dj_internal_test_suite_sink->note(
                dj_internal_test_suite_sink->context,
                _note->text);
        }
    }
    else if (!_suite)
    {
        fprintf(stderr,
                "%s\n",
                _note->text);
    }
    else if (_suite->open_test != D_INTERNAL_TEST_SUITE_NONE)
    {
        d_internal_test_suite_keep_note(_suite,
                                        _note->text);
        _note->text = NULL;
    }

    return;
}

/**
 * @brief Writes a file whole, as the update mode rewrites an expected text.
 *
 * @param[in] _path    the file.
 * @param[in] _bytes   its new bytes.
 * @param[in] _length  how many.
 * @return 0, or the errno of the open, the write or the close that failed.
 *
 * Binary, so the bytes reach the file as the test produced them, line ends
 * and all.
 */
static
int
d_internal_test_suite_write_file(
    const char* _path,
    const char* _bytes,
    size_t      _length
)
{
    errno = 0;

    FILE* const file = d_internal_test_suite_fopen(_path,
                                                   "wb");

    // a file that cannot be opened
    if (!file)
    {
        return (errno != 0) ? errno : EIO;
    }

    const size_t wrote = (_length != 0) ? fwrite(_bytes,
                                                 1,
                                                 _length,
                                                 file)
                                        : 0;
    int          error = 0;

    // a short write, then a close that could not flush
    if (wrote != _length)
    {
        error = (errno != 0) ? errno : EIO;
    }

    if ( (fclose(file) != 0) &&
         (error == 0) )
    {
        error = (errno != 0) ? errno : EIO;
    }

    return error;
}

/**
 * @brief Counts a check that rewrote its expected text.
 *
 * @param[in,out] _suite  the suite found for the check; `NULL` for the sink
 *                        installed, or stderr when there is none.
 * @param[in]     _name   the check's name.
 * @param[in]     _path   the file rewritten.
 * @param[in]     _file   may be `NULL`.
 * @param[in]     _line   the source line.
 * @return `false`.
 */
static
bool
d_internal_test_suite_count_updated(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _path,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite_writer message = { NULL, 0, 0, false };

    d_internal_test_suite_puts(&message,
                               "updated ");
    d_internal_test_suite_puts(&message,
                               (_path) ? _path : "");

    // a message memory could not hold is the suite's error
    if ( (_suite) &&
         (message.failed) )
    {
        _suite->error = true;
    }

    const size_t kept = (_suite) ? _suite->record_count : 0;

    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      (_name) ? _name : "text",
                                      (message.failed) ? NULL : message.text,
                                      _file,
                                      _line);

    // the record the check kept is marked; with no suite, the count grows
    if (!_suite)
    {
        dj_internal_test_suite_updated++;
    }
    else if (_suite->record_count > kept)
    {
        _suite->records[_suite->record_count - 1].updated = true;
    }

    free(message.text);

    return false;
}

/**
 * @brief Writes up why an expected file could not be rewritten in the update
 *        mode, for the check's note.
 *
 * @param[in,out] _note   the note.
 * @param[in]     _name   the check's name.
 * @param[in]     _path   the expected file.
 * @param[in]     _error  the errno the write ended with.
 */
static
void
d_internal_test_suite_note_unwritten(
    struct dj_test_suite_writer* _note,
    const char*                  _name,
    const char*                  _path,
    int                          _error
)
{
    char reason[128] = {0};

    d_internal_test_suite_puts(_note,
                               _name);
    d_internal_test_suite_puts(_note,
                               ": could not update ");
    d_internal_test_suite_puts(_note,
                               _path);
    d_internal_test_suite_puts(_note,
                               ": ");
    d_internal_test_suite_puts(_note,
                               d_internal_test_suite_reason(_error,
                                                            reason,
                                                            sizeof(reason)));
    d_internal_test_suite_puts(_note,
                               "\n");

    return;
}

/**
 * @brief Writes up a text check that failed: where the two sides differ,
 *        or, when a side could not be had, that they could not be compared
 *        and why.
 *
 * @param[in,out] _note  the note.
 * @param[in]     _name  the check's name.
 * @param[in]     _got   the side the test produced.
 * @param[in]     _want  the side it should have.
 * @param[in]     _diff  what the comparison found, when both sides were had.
 */
static
void
d_internal_test_suite_note_difference(
    struct dj_test_suite_writer*     _note,
    const char*                      _name,
    const struct dj_test_suite_side* _got,
    const struct dj_test_suite_side* _want,
    const struct dj_test_suite_diff* _diff
)
{
    // both sides had: where they differ
    if ( (_got->state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (_want->state == D_INTERNAL_TEST_SUITE_TEXT_OK) )
    {
        d_internal_test_suite_write_diff(_note,
                                         _name,
                                         _got,
                                         _want,
                                         _diff);

        return;
    }

    d_internal_test_suite_puts(_note,
                               _name);
    d_internal_test_suite_puts(_note,
                               ": could not compare");
    d_internal_test_suite_put_unread(_note,
                                     "\n  got:  ",
                                     _got);
    d_internal_test_suite_put_unread(_note,
                                     "\n  want: ",
                                     _want);

    return;
}

/*
d_test_suite_check_text_at
  The note is written before the check is counted and kept after it, so the
report shows the failing check, then where the texts differ. A NULL suite is
the sink installed, or the suite being run; with neither, both go to stderr.
*/
bool
d_test_suite_check_text_at(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (dj_internal_test_suite_sink) ? NULL
                                      : dj_internal_test_suite_current;
    const char* const           name  = (_name) ? _name : "text";
    struct dj_test_suite_writer note  = { NULL, 0, 0, false };
    struct dj_test_suite_side   got   = {0};
    struct dj_test_suite_side   want  = {0};
    struct dj_test_suite_diff   diff  = {0};
    bool                        same  = false;

    d_internal_test_suite_side(&got,
                               _actual);
    d_internal_test_suite_side(&want,
                               _expected);

    // both sides had: compare them; otherwise, say which could not be
    if ( (got.state == D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (want.state == D_INTERNAL_TEST_SUITE_TEXT_OK) )
    {
        d_internal_test_suite_compare(&got,
                                      &want,
                                      &diff);
        same = ( (diff.kind == D_INTERNAL_TEST_SUITE_DIFF_NONE) &&
                 (d_internal_test_suite_ends_clean(&got) ==
                  d_internal_test_suite_ends_clean(&want)) );
    }

    // the update mode: an expected file that differs, or is missing, is
    // rewritten with what the test produced, and the check fails to say so
    if ( (!same)                                               &&
         (got.state == D_INTERNAL_TEST_SUITE_TEXT_OK)          &&
         (!_expected.text)                                     &&
         (_expected.path)                                      &&
         (want.state != D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)  &&
         (d_test_suite_updating(suite)) )
    {
        const int error = d_internal_test_suite_write_file(_expected.path,
                                                           got.bytes,
                                                           got.length);

        // rewritten: counted as updated, with no diff, which git shows
        if (error == 0)
        {
            free(got.owned);
            free(want.owned);

            return d_internal_test_suite_count_updated(suite,
                                                       name,
                                                       _expected.path,
                                                       _file,
                                                       _line);
        }

        // not rewritten: the check fails as it would have, and says why
        d_internal_test_suite_note_unwritten(&note,
                                             name,
                                             _expected.path,
                                             error);
    }

    // the difference written up, or why there is none to write
    if (!same)
    {
        d_internal_test_suite_note_difference(&note,
                                              name,
                                              &got,
                                              &want,
                                              &diff);
    }

    // a file or a note that memory could not hold is the suite's error
    if ( (suite) &&
         ( (got.state == D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)   ||
           (want.state == D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)  ||
           (note.failed) ) )
    {
        suite->error = true;
    }

    const bool result = d_internal_test_suite_count(suite,
                                                    same,
                                                    name,
                                                    NULL,
                                                    _file,
                                                    _line);

    // the note: beneath the check, or after its line on stderr
    if ( (!same)      &&
         (note.text)  &&
         (!note.failed) )
    {
        d_internal_test_suite_place_note(suite,
                                         &note);
    }

    free(note.text);
    free(got.owned);
    free(want.owned);

    return result;
}

/**
 * @brief Puts an element's bytes in hex on a note, sixteen at most.
 *
 * @param[in,out] _out    the note.
 * @param[in]     _bytes  the element.
 * @param[in]     _size   its size.
 */
static
void
d_internal_test_suite_put_hex(
    struct dj_test_suite_writer* _out,
    const unsigned char*         _bytes,
    size_t                       _size
)
{
    char byte[4] = {0};

    const size_t shown = (_size < 16) ? _size : 16;

    for (size_t i = 0; i < shown; i++)
    {
        (void)snprintf(byte,
                       sizeof(byte),
                       (i == 0) ? "%02x" : " %02x",
                       (unsigned)_bytes[i]);
        d_internal_test_suite_puts(_out,
                                   byte);
    }

    if (_size > 16)
    {
        d_internal_test_suite_puts(_out,
                                   " ...");
    }

    return;
}

/**
 * @brief Compares two arrays element by element and writes the first
 *        differences down: each one's index, and both elements in hex.
 *
 * @param[in,out] _note    where the differences go.
 * @param[in]     _a       one array.
 * @param[in]     _b       the other.
 * @param[in]     _count   how many elements each has.
 * @param[in]     _size    each element's size in bytes.
 * @param[in]     _cmp     the comparator, or `NULL` for the bytes.
 * @param[in]     _listed  how many differences are written down.
 * @return how many elements differ.
 */
static
size_t
d_internal_test_suite_array_differences(
    struct dj_test_suite_writer* _note,
    const void*                  _a,
    const void*                  _b,
    size_t                       _count,
    size_t                       _size,
    int                        (*_cmp)(const void*, const void*),
    size_t                       _listed
)
{
    size_t differ = 0;

    for (size_t i = 0; i < _count; i++)
    {
        const unsigned char* const a = (const unsigned char*)_a + (i * _size);
        const unsigned char* const b = (const unsigned char*)_b + (i * _size);
        const bool                 same =
            (_cmp) ? (_cmp(a,
                           b) == 0)
                   : (memcmp(a,
                             b,
                             _size) == 0);

        // an element that differs, written down while there is room
        if ( (!same) &&
             (differ < _listed) )
        {
            char head[32] = {0};

            (void)snprintf(head,
                           sizeof(head),
                           "%s[%lu] ",
                           (differ == 0) ? "" : "; ",
                           (unsigned long)i);
            d_internal_test_suite_puts(_note,
                                       head);
            d_internal_test_suite_put_hex(_note,
                                          a,
                                          _size);
            d_internal_test_suite_puts(_note,
                                       " != ");
            d_internal_test_suite_put_hex(_note,
                                          b,
                                          _size);
        }

        differ += (same) ? 0 : 1;
    }

    return differ;
}

/*
d_test_suite_check_array_at
  The message lists the first array_diffs differences, then how many more.
*/
bool
d_test_suite_check_array_at(
    struct dj_test_suite* _suite,
    const char*           _name,
    const void*           _a,
    const void*           _b,
    size_t                _count,
    size_t                _size,
    int (*_cmp)(const void*, const void*),
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite* const suite  = d_internal_test_suite_which(_suite);
    const size_t                listed =
        (suite) ? suite->options.array_diffs
                : dj_internal_test_suite_array_diffs;
    struct dj_test_suite_writer note     = { NULL, 0, 0, false };
    char                        head[96] = {0};

    // missing arrays are equal to each other, or when there is nothing
    if ( (!_a) ||
         (!_b) )
    {
        const bool same = ( (_a == _b) ||
                            (_count == 0) );

        return d_internal_test_suite_count(suite,
                                           same,
                                           (_name) ? _name : "arrays",
                                           (same) ? NULL
                                                  : "one array is NULL",
                                           _file,
                                           _line);
    }

    // each element; the first differences written down
    const size_t differ = d_internal_test_suite_array_differences(&note,
                                                                  _a,
                                                                  _b,
                                                                  _count,
                                                                  _size,
                                                                  _cmp,
                                                                  listed);

    // equal: nothing to say
    if (differ == 0)
    {
        free(note.text);

        return d_internal_test_suite_count(suite,
                                           true,
                                           (_name) ? _name : "arrays",
                                           NULL,
                                           _file,
                                           _line);
    }

    struct dj_test_suite_writer message = { NULL, 0, 0, false };

    (void)snprintf(head,
                   sizeof(head),
                   "%lu of %lu elements differ: ",
                   (unsigned long)differ,
                   (unsigned long)_count);
    d_internal_test_suite_puts(&message,
                               head);
    d_internal_test_suite_puts(&message,
                               note.text);

    // more differ than are listed
    if (differ > listed)
    {
        d_internal_test_suite_puts(&message,
                                   "; ...");
    }

    free(note.text);

    const bool result =
        d_internal_test_suite_count(suite,
                                    false,
                                    (_name) ? _name : "arrays",
                                    (message.failed) ? NULL : message.text,
                                    _file,
                                    _line);

    free(message.text);

    return result;
}

/*
d_test_suite_updating
  As d_test_suite_check_text finds its suite: a NULL suite is the sink
installed, whose runner set the switch, or the suite a spec run is in.
*/
bool
d_test_suite_updating(
    const struct dj_test_suite* _suite
)
{
    const struct dj_test_suite* const suite =
        (_suite)              ? _suite
      : (dj_internal_test_suite_sink) ? NULL
      : dj_internal_test_suite_current;

    return (suite) ? suite->options.update : dj_internal_test_suite_update;
}

/*
d_test_suite_check_updated
  As d_test_suite_check_text finds its suite.
*/
bool
d_test_suite_check_updated(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _path
)
{
    struct dj_test_suite* const suite = (_suite)              ? _suite
                                      : (dj_internal_test_suite_sink) ? NULL
                                      : dj_internal_test_suite_current;

    return d_internal_test_suite_count_updated(suite,
                                               _name,
                                               _path,
                                               NULL,
                                               0);
}

/*
d_test_suite_set_update_default
  Read by d_test_suite_updating when there is no suite; the mode it replaces
is given back, as d_test_suite_set_check_sink gives back the sink.
*/
bool
d_test_suite_set_update_default(
    bool _update
)
{
    const bool was = dj_internal_test_suite_update;

    // the process's: refused to a worker thread's test beside others
    if (d_test_jobs_refuses("it sets a default of checks made with no suite"))
    {
        return was;
    }

    dj_internal_test_suite_update = _update;

    return was;
}

/*
d_test_suite_set_array_diffs_default
  Read by an arrays-equal check made with no suite; 0 is 1, and above 64 is
64, as the option's range says.
*/
size_t
d_test_suite_set_array_diffs_default(
    size_t _count
)
{
    const size_t was = dj_internal_test_suite_array_diffs;

    // the process's: refused to a worker thread's test beside others
    if (d_test_jobs_refuses("it sets a default of checks made with no suite"))
    {
        return was;
    }

    dj_internal_test_suite_array_diffs = (_count == 0u) ? 1u
                                       : (_count > 64u) ? 64u
                               : _count;

    return was;
}

/*
d_test_suite_set_break_default
  Read by a check made with no suite when it fails; a value no setting has is
never.
*/
int
d_test_suite_set_break_default(
    int _when
)
{
    const int was = dj_internal_test_suite_break;

    // the process's: refused to a worker thread's test beside others
    if (d_test_jobs_refuses("it sets a default of checks made with no suite"))
    {
        return was;
    }

    dj_internal_test_suite_break =
        ( (_when == D_TEST_SUITE_BREAK_ATTACHED) ||
          (_when == D_TEST_SUITE_BREAK_ALWAYS) ) ? _when
                                                 : D_TEST_SUITE_BREAK_NEVER;

    return was;
}

/*
d_test_suite_debugger_attached
  Asked at each failing check under D_TEST_SUITE_BREAK_ATTACHED, never cached:
a debugger may attach while the run goes on.
*/
bool
d_test_suite_debugger_attached(void)
{
#if defined(__linux__)
    char  line[128] = {0};
    bool  traced    = false;
    FILE* status    = fopen("/proc/self/status",
                            "r");

    // no /proc: no way to tell
    if (!status)
    {
        return false;
    }

    // the line "TracerPid:" names the tracer, 0 for none
    while (fgets(line,
                 (int)sizeof(line),
                 status))
    {
        if (strncmp(line,
                    "TracerPid:",
                    10) == 0)
        {
            const char* at = line + 10;

            // past the tab or spaces
            while ( (*at == ' ') ||
                    (*at == '\t') )
            {
                at++;
            }

            traced = ( (*at >= '1') &&
                       (*at <= '9') );

            break;
        }
    }

    (void)fclose(status);

    return traced;
#elif defined(__APPLE__)
    #if D_INTERNAL_TEST_SUITE_ASKS_TRACER
        struct kinfo_proc info    = {0};
        size_t            size    = sizeof(info);
        int               name[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, 0 };

        name[3] = (int)getpid();

        // the process's own record, which says whether it is traced
        if (sysctl(name,
                   4u,
                   &info,
                   &size,
                   NULL,
                   0u) != 0)
        {
            return false;
        }

        return ( (info.kp_proc.p_flag & P_TRACED) != 0 );
    #else
        return false;
    #endif  // D_INTERNAL_TEST_SUITE_ASKS_TRACER
#elif defined(__FreeBSD__)
    #if D_INTERNAL_TEST_SUITE_ASKS_TRACER
        struct kinfo_proc info    = {0};
        size_t            size    = sizeof(info);
        int               name[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, 0 };

        name[3] = (int)getpid();

        // the process's own record, which says whether it is traced
        if (sysctl(name,
                   4u,
                   &info,
                   &size,
                   NULL,
                   0u) != 0)
        {
            return false;
        }

        return ( (info.ki_flag & P_TRACED) != 0 );
    #else
        return false;
    #endif  // D_INTERNAL_TEST_SUITE_ASKS_TRACER
#elif defined(_WIN32)
    return (IsDebuggerPresent() != 0);
#else
    return false;
#endif  // __linux__
}

/*
d_test_suite_check_text
  d_test_suite_check_text_at without a place: the check's name says which it
is.
*/
bool
d_test_suite_check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected
)
{
    return d_test_suite_check_text_at(_suite,
                                      _name,
                                      _actual,
                                      _expected,
                                      NULL,
                                      0);
}


//==============================================================================
// 7.  SHARED WITH THE C++ FACE
//==============================================================================

// dj_test_suite_width_range
//   struct: a run of code points that share a display width.
struct dj_test_suite_width_range
{
    uint32_t first;
    uint32_t last;
};

// dj_internal_zero_width_ranges
//   variable: the code points that take no column: the combining marks of the
// Combining Diacritical Marks blocks and of Hebrew's and Arabic's points, the
// zero-width spaces and joiners, the invisible operators, and the variation
// selectors. In order, for the scan.
static const struct dj_test_suite_width_range dj_internal_zero_width_ranges[] =
{
    { 0x0300u,  0x036Fu  }, { 0x0483u,  0x0489u  }, { 0x0591u,  0x05BDu  },
    { 0x0610u,  0x061Au  }, { 0x064Bu,  0x065Fu  }, { 0x1AB0u,  0x1AFFu  },
    { 0x1DC0u,  0x1DFFu  }, { 0x200Bu,  0x200Fu  }, { 0x2060u,  0x2064u  },
    { 0x20D0u,  0x20FFu  }, { 0xFE00u,  0xFE0Fu  }, { 0xFE20u,  0xFE2Fu  },
    { 0xFEFFu,  0xFEFFu  }, { 0xE0100u, 0xE01EFu }
};

// dj_internal_wide_ranges
//   variable: the code points that take two columns: East Asian wide and
// fullwidth characters (Hangul, the CJK blocks, the fullwidth forms) and the
// emoji shown wide by default. In order, for the scan.
static const struct dj_test_suite_width_range dj_internal_wide_ranges[] =
{
    { 0x1100u,  0x115Fu  }, { 0x231Au,  0x231Bu  }, { 0x2329u,  0x232Au  },
    { 0x23E9u,  0x23ECu  }, { 0x23F0u,  0x23F0u  }, { 0x23F3u,  0x23F3u  },
    { 0x25FDu,  0x25FEu  }, { 0x2614u,  0x2615u  }, { 0x2648u,  0x2653u  },
    { 0x267Fu,  0x267Fu  }, { 0x2693u,  0x2693u  }, { 0x26A1u,  0x26A1u  },
    { 0x26AAu,  0x26ABu  }, { 0x26BDu,  0x26BEu  }, { 0x26C4u,  0x26C5u  },
    { 0x26CEu,  0x26CEu  }, { 0x26D4u,  0x26D4u  }, { 0x26EAu,  0x26EAu  },
    { 0x26F2u,  0x26F3u  }, { 0x26F5u,  0x26F5u  }, { 0x26FAu,  0x26FAu  },
    { 0x26FDu,  0x26FDu  }, { 0x2705u,  0x2705u  }, { 0x270Au,  0x270Bu  },
    { 0x2728u,  0x2728u  }, { 0x274Cu,  0x274Cu  }, { 0x274Eu,  0x274Eu  },
    { 0x2753u,  0x2755u  }, { 0x2757u,  0x2757u  }, { 0x2795u,  0x2797u  },
    { 0x27B0u,  0x27B0u  }, { 0x27BFu,  0x27BFu  }, { 0x2B1Bu,  0x2B1Cu  },
    { 0x2B50u,  0x2B50u  }, { 0x2B55u,  0x2B55u  }, { 0x2E80u,  0x303Eu  },
    { 0x3041u,  0x33FFu  }, { 0x3400u,  0x4DBFu  }, { 0x4E00u,  0x9FFFu  },
    { 0xA000u,  0xA4CFu  }, { 0xA960u,  0xA97Fu  }, { 0xAC00u,  0xD7A3u  },
    { 0xF900u,  0xFAFFu  }, { 0xFE10u,  0xFE19u  }, { 0xFE30u,  0xFE6Fu  },
    { 0xFF00u,  0xFF60u  }, { 0xFFE0u,  0xFFE6u  }, { 0x1F300u, 0x1F64Fu },
    { 0x1F680u, 0x1F6FFu }, { 0x1F900u, 0x1F9FFu }, { 0x20000u, 0x2FFFDu },
    { 0x30000u, 0x3FFFDu }
};

/**
 * @brief Whether a code point lies in one of a table's ranges.
 *
 * @param[in] _table  the ranges, in order.
 * @param[in] _count  how many.
 * @param[in] _code   the code point.
 * @return `true` if it does.
 */
static
bool
d_internal_test_suite_in_ranges(
    const struct dj_test_suite_width_range* _table,
    size_t                                  _count,
    uint32_t                                _code
)
{
    // each range, until one holds the code point or lies beyond it
    for (size_t i = 0; i < _count; i++)
    {
        // past the code point: no later range can hold it
        if (_code < _table[i].first)
        {
            return false;
        }

        // within this range
        if (_code <= _table[i].last)
        {
            return true;
        }
    }

    return false;
}

/*
d_internal_test_suite_display_width
  A terminal shows a byte that begins no valid sequence as one replacement
character, so it is counted as one column and the scan goes on at the next
byte.
*/
size_t
d_internal_test_suite_display_width(
    const char* _text,
    size_t      _length
)
{
    // no text takes no columns
    if (!_text)
    {
        return 0;
    }

    size_t columns = 0;
    size_t i       = 0;

    // each sequence, or each stray byte
    while (i < _length)
    {
        uint32_t     code  = 0;
        const size_t count = d_utf8_decode(_text + i,
                                           _length - i,
                                           &code);

        // a byte that begins no valid sequence: one column, and on
        if (count == 0)
        {
            columns++;
            i++;

            continue;
        }

        i += count;

        // a carriage return and a zero-width point take none; a wide one two
        if ( (code == '\r') ||
             (d_internal_test_suite_in_ranges(
                  dj_internal_zero_width_ranges,
                  sizeof(dj_internal_zero_width_ranges) /
                      sizeof(dj_internal_zero_width_ranges[0]),
                  code)) )
        {
            continue;
        }

        columns += (d_internal_test_suite_in_ranges(
                        dj_internal_wide_ranges,
                        sizeof(dj_internal_wide_ranges) /
                            sizeof(dj_internal_wide_ranges[0]),
                        code)) ? 2 : 1;
    }

    return columns;
}

/*
d_test_suite_color_on
  NO_COLOR is honoured as no-color.org asks: set to anything but the empty
text, it turns colour off. TERM=dumb is a terminal that shows escapes as
text. On Windows a C stream is not asked: a console shows colour only once
its mode allows escapes, which a console ostream sets and says it has.
*/
bool
d_test_suite_color_on(
    int                      _color,
    FILE*                    _stream,
    const struct dj_ostream* _ostream
)
{
    char   term[8] = {0};
    size_t length  = 0;

    // always and never need no asking
    if (_color == D_TEST_SUITE_COLOR_ALWAYS)
    {
        return true;
    }

    if (_color != D_TEST_SUITE_COLOR_AUTO)
    {
        return false;
    }

    // NO_COLOR set to anything, and TERM set to dumb, turn it off
    const int no_color = d_getenv_copy("NO_COLOR",
                                       NULL,
                                       0,
                                       &length);

    if ( ( (no_color == 0) ||
           (no_color == ERANGE) ) &&
         (length != 0) )
    {
        return false;
    }

    if ( (d_getenv_copy("TERM",
                        term,
                        sizeof(term),
                        NULL) == 0) &&
         (strcmp(term,
                 "dumb") == 0) )
    {
        return false;
    }

    // an ostream says what it is; a C stream is asked through c/filesys
    if (_ostream)
    {
        struct dj_ostream_info info = {0};

        return ( (d_ostream_query(_ostream,
                                  &info) != 0)  &&
                 (info.is_terminal != 0)        &&
                 (info.has_vt != 0) );
    }

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    (void)_stream;

    return false;
#else
    return ( (_stream) &&
             (d_file_is_terminal_stream(_stream) == 1) );
#endif  // D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
}

/*
d_test_suite_console
  The knob is read when the library is built, so both faces agree.
*/
FILE*
d_test_suite_console(void)
{
    return D_INTERNAL_TEST_SUITE_CONSOLE;
}

/*
d_test_suite_format_time
  Nanoseconds print whole; the larger units with three decimals, so a column
of times lines up.
*/
size_t
d_test_suite_format_time(
    double _ns,
    int    _unit,
    char*  _buffer,
    size_t _size
)
{
    static const char* const time_unit_names[4]  = { "ns", "us", "ms", "s" };
    static const double      TIME_UNIT_SCALES[4] = { 1.0, 1e3, 1e6, 1e9 };

    // parameter validation: a buffer must be given its room
    if ( (!_buffer) &&
         (_size != 0) )
    {
        return 0;
    }

    const double ns   = (_ns > 0.0) ? _ns : 0.0;
    int          unit = _unit;

    // automatic: the largest unit the time is at least one of
    if ( (unit < D_TEST_SUITE_TIME_NS) ||
         (unit > D_TEST_SUITE_TIME_S) )
    {
        unit = (ns >= 1e9) ? D_TEST_SUITE_TIME_S
             : (ns >= 1e6) ? D_TEST_SUITE_TIME_MS
             : (ns >= 1e3) ? D_TEST_SUITE_TIME_US
             : D_TEST_SUITE_TIME_NS;
    }

    const int length = (unit == D_TEST_SUITE_TIME_NS)
                           ? snprintf(_buffer,
                                      _size,
                                      "%.0f ns",
                                      ns)
                           : snprintf(_buffer,
                                      _size,
                                      "%.3f %s",
                                      ns / TIME_UNIT_SCALES[unit],
                                      time_unit_names[unit]);

    return (length > 0) ? (size_t)length : 0;
}

/*
d_test_suite_updated_count
  Not reset: a runner reads it before and after what it runs.
*/
size_t
d_test_suite_updated_count(void)
{
    return dj_internal_test_suite_updated;
}

/*
d_test_suite_take_stop
  Cleared as it is read, so each stop is taken once.
*/
bool
d_test_suite_take_stop(void)
{
    const bool asked = dj_internal_test_suite_stop_asked;

    dj_internal_test_suite_stop_asked = false;

    return asked;
}


//==============================================================================
// 8.  THE TEST DJIN
//==============================================================================

// the abstract machine, only when a build opts in (test_suite.h, 3.8)
#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // the names each CHOICE variable takes, with their values
    static const struct dj_option_env_name
    dj_internal_show_names[] =
    {
        { "failures", (int64_t)D_TEST_SUITE_SHOW_FAILURES },
        { "tests",    (int64_t)D_TEST_SUITE_SHOW_TESTS },
        { "checks",   (int64_t)D_TEST_SUITE_SHOW_CHECKS }
    };

    static const struct dj_option_env_name
    dj_internal_color_names[] =
    {
        { "auto",   (int64_t)D_TEST_SUITE_COLOR_AUTO },
        { "always", (int64_t)D_TEST_SUITE_COLOR_ALWAYS },
        { "never",  (int64_t)D_TEST_SUITE_COLOR_NEVER }
    };

    static const struct dj_option_env_name
    dj_internal_unit_names[] =
    {
        { "ns",   (int64_t)D_TEST_SUITE_TIME_NS },
        { "us",   (int64_t)D_TEST_SUITE_TIME_US },
        { "ms",   (int64_t)D_TEST_SUITE_TIME_MS },
        { "s",    (int64_t)D_TEST_SUITE_TIME_S },
        { "auto", (int64_t)D_TEST_SUITE_TIME_AUTO }
    };

    static const struct dj_option_env_name
    dj_internal_until_names[] =
    {
        { "all",     (int64_t)D_TEST_SUITE_REPEAT_ALL },
        { "failure", (int64_t)D_TEST_SUITE_REPEAT_UNTIL_FAILURE }
    };

    // the modes built, and the modes ruled but not built here
    static const struct dj_option_env_name
    dj_internal_mode_names[] =
    {
        { "after", (int64_t)D_TEST_SUITE_TIMEOUT_AFTER }
#if D_TEST_SUITE_HAS_WATCHDOG
        , { "watchdog", (int64_t)D_TEST_SUITE_TIMEOUT_WATCHDOG }
#endif  // D_TEST_SUITE_HAS_WATCHDOG
#if D_TEST_SUITE_HAS_ISOLATE
        , { "isolate", (int64_t)D_TEST_SUITE_TIMEOUT_ISOLATE }
#endif  // D_TEST_SUITE_HAS_ISOLATE
    };

#if ( (!D_TEST_SUITE_HAS_WATCHDOG) || (!D_TEST_SUITE_HAS_ISOLATE) )
    static const struct dj_option_env_name
    dj_internal_unbuilt_mode_names[] =
    {
#if !D_TEST_SUITE_HAS_WATCHDOG
        { "watchdog", (int64_t)D_TEST_SUITE_TIMEOUT_WATCHDOG },
#endif  // !D_TEST_SUITE_HAS_WATCHDOG
#if !D_TEST_SUITE_HAS_ISOLATE
        { "isolate", (int64_t)D_TEST_SUITE_TIMEOUT_ISOLATE },
#endif  // !D_TEST_SUITE_HAS_ISOLATE
    };

    // D_INTERNAL_TEST_SUITE_MODE_UNBUILT
    //   constant: the modes ruled but not built here, for the djin's
    // refusal.
    #define D_INTERNAL_TEST_SUITE_MODE_UNBUILT dj_internal_unbuilt_mode_names

    // D_INTERNAL_TEST_SUITE_MODE_UNBUILT_COUNT
    //   constant: how many modes are ruled but not built here.
    #define D_INTERNAL_TEST_SUITE_MODE_UNBUILT_COUNT                           \
        (sizeof(dj_internal_unbuilt_mode_names) /                          \
         sizeof(dj_internal_unbuilt_mode_names[0]))
#else
    // D_INTERNAL_TEST_SUITE_MODE_UNBUILT
    //   constant: every mode is built: none to refuse.
    #define D_INTERNAL_TEST_SUITE_MODE_UNBUILT        NULL

    // D_INTERNAL_TEST_SUITE_MODE_UNBUILT_COUNT
    //   constant: no mode is unbuilt.
    #define D_INTERNAL_TEST_SUITE_MODE_UNBUILT_COUNT  0u
#endif

    static const struct dj_option_env_name
    dj_internal_hook_names[] =
    {
        { "skip", (int64_t)D_TEST_SUITE_HOOK_SKIP },
        { "fail", (int64_t)D_TEST_SUITE_HOOK_FAIL },
        { "stop", (int64_t)D_TEST_SUITE_HOOK_STOP }
    };

    static const struct dj_option_env_name
    dj_internal_paused_names[] =
    {
        { "report", (int64_t)D_TEST_SUITE_PAUSED_REPORT },
        { "omit",   (int64_t)D_TEST_SUITE_PAUSED_OMIT }
    };

    static const struct dj_option_env_name
    dj_internal_break_names[] =
    {
        { "never",    (int64_t)D_TEST_SUITE_BREAK_NEVER },
        { "attached", (int64_t)D_TEST_SUITE_BREAK_ATTACHED },
        { "always",   (int64_t)D_TEST_SUITE_BREAK_ALWAYS }
    };

    static const struct dj_option_env_name
    dj_internal_keep_names[] =
    {
        { "never",  (int64_t)D_TEST_SUITE_KEEP_TEMP_NEVER },
        { "failed", (int64_t)D_TEST_SUITE_KEEP_TEMP_FAILED },
        { "always", (int64_t)D_TEST_SUITE_KEEP_TEMP_ALWAYS }
    };

    static const struct dj_option_env_name
    dj_internal_each_names[] =
    {
        { "loop",  (int64_t)D_TEST_EACH_LOOP },
        { "tests", (int64_t)D_TEST_EACH_TESTS }
    };

    static const struct dj_option_env_name
    dj_internal_snapshot_names[] =
    {
        { "check",   (int64_t)D_TEST_SNAPSHOT_CHECK },
        { "new",     (int64_t)D_TEST_SNAPSHOT_NEW },
        { "pending", (int64_t)D_TEST_SNAPSHOT_PENDING },
        { "rewrite", (int64_t)D_TEST_SNAPSHOT_REWRITE }
    };

    static const struct dj_option_env_name
    dj_internal_jobs_mode_names[] =
    {
        { "auto",   (int64_t)D_TEST_JOBS_AUTO },
        { "child",  (int64_t)D_TEST_JOBS_CHILD },
        { "pool",   (int64_t)D_TEST_JOBS_POOL },
        { "thread", (int64_t)D_TEST_JOBS_THREAD }
    };

    static const struct dj_option_env_name
    dj_internal_jobs_report_names[] =
    {
        { "ended",   (int64_t)D_TEST_JOBS_ENDED },
        { "ordered", (int64_t)D_TEST_JOBS_ORDERED }
    };

    static const struct dj_option_env_name
    dj_internal_jobs_order_names[] =
    {
        { "longest", (int64_t)D_TEST_JOBS_LONGEST },
        { "run",     (int64_t)D_TEST_JOBS_RUN }
    };

    static const struct dj_option_env_name
    dj_internal_progress_names[] =
    {
        { "dots", (int64_t)D_TEST_SUITE_PROGRESS_DOTS },
        { "none", (int64_t)D_TEST_SUITE_PROGRESS_NONE }
    };

    // dj_internal_suite_env_vars
    //   constant: the schema, each default pinned to its knob, in the order
    // of D_TEST_SUITE_ENV_VAR_COUNT's list.
    static const struct dj_option_env_var
    dj_internal_suite_env_vars[D_TEST_SUITE_ENV_VAR_COUNT] =
    {
        D_OPTION_ENV_CHOICE_KNOB("show",
                                 dj_internal_show_names,
                                 D_CFG_TEST_SHOW,
                                 "which tests the report lists"),
        D_OPTION_ENV_BOOL_KNOB("table",
                               D_CFG_TEST_TABLE,
                               "print each module's results table"),
        D_OPTION_ENV_TEXT("filter",
                          NULL,
                          "the tests a run takes: parts of their paths or "
                          "globs, commas between, - before one to leave "
                          "out"),
        D_OPTION_ENV_TEXT("output",
                          NULL,
                          "stdout, stderr, none, or a file's path"),
        D_OPTION_ENV_CHOICE_KNOB("color",
                                 dj_internal_color_names,
                                 D_CFG_TEST_COLOR,
                                 "colour the verdicts and the result"),
        D_OPTION_ENV_BOOL_KNOB("timing",
                               D_CFG_TEST_TIMING,
                               "time each test, each block and the run"),
        D_OPTION_ENV_CHOICE_KNOB("time_unit",
                                 dj_internal_unit_names,
                                 D_CFG_TEST_TIME_UNIT,
                                 "the unit times print in"),
        D_OPTION_ENV_BOOL_KNOB("stop_on_failure",
                               D_CFG_TEST_STOP_ON_FAILURE,
                               "end the run at the first failing test"),
        D_OPTION_ENV_INT_RANGE_KNOB("max_failures",
                                    D_CFG_TEST_MAX_FAILURES,
                                    0,
                                    2147483647,
                                    "end the run once this many tests "
                                    "have failed; 0 for no limit"),
        D_OPTION_ENV_INT_RANGE_KNOB("repeat",
                                    D_CFG_TEST_REPEAT,
                                    1,
                                    1000000,
                                    "how many times to run every test"),
        D_OPTION_ENV_CHOICE_KNOB("repeat_until",
                                 dj_internal_until_names,
                                 D_CFG_TEST_REPEAT_UNTIL,
                                 "run all the times, or until a run fails"),
        D_OPTION_ENV_BOOL_KNOB("update",
                               D_CFG_TEST_UPDATE,
                               "rewrite each expected text read from a "
                               "file that differs"),
        D_OPTION_ENV_INT_RANGE_KNOB("timeout_ms",
                                    D_CFG_TEST_TIMEOUT_MS,
                                    0,
                                    86400000,
                                    "a test's time limit; 0 for none"),
        D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,
                         "timeout_mode",
                         dj_internal_mode_names,
                         sizeof(dj_internal_mode_names) /
                             sizeof(dj_internal_mode_names[0]),
                         D_INTERNAL_TEST_SUITE_MODE_UNBUILT,
                         D_INTERNAL_TEST_SUITE_MODE_UNBUILT_COUNT,
                         NULL,
                         D_CFG_TEST_TIMEOUT_MODE,
                         INT64_MIN,
                         INT64_MAX,
                         0.0,
                         NULL,
                         "D_CFG_TEST_TIMEOUT_MODE",
                         "what a time limit does: after, watchdog or "
                         "isolate"),
        D_OPTION_ENV_BOOL("listeners",
                          1,
                          "tell the run's listeners"),
        D_OPTION_ENV_CHOICE_KNOB("hook_failure",
                                 dj_internal_hook_names,
                                 D_CFG_TEST_HOOK_FAILURE,
                                 "what a failed setup does: skip, fail or "
                                 "stop"),
        D_OPTION_ENV_CHOICE_KNOB("paused_tests",
                                 dj_internal_paused_names,
                                 D_CFG_TEST_PAUSED_TESTS,
                                 "a paused run's tests: report or omit"),
        D_OPTION_ENV_INT_RANGE_KNOB("array_diffs",
                                    D_CFG_TEST_ARRAY_DIFFS,
                                    1,
                                    64,
                                    "differences an arrays-equal failure "
                                    "lists"),
        D_OPTION_ENV_CHOICE_KNOB("break_on",
                                 dj_internal_break_names,
                                 D_CFG_TEST_BREAK,
                                 "stop in a debugger at a failing check: "
                                 "never, attached or always"),
        D_OPTION_ENV_CHOICE_KNOB("keep_temp",
                                 dj_internal_keep_names,
                                 D_CFG_TEST_KEEP_TEMP,
                                 "keep a test's temporary directory: never, "
                                 "failed or always"),
        D_OPTION_ENV_BOOL_KNOB("leak_check",
                               D_CFG_TEST_LEAK_CHECK,
                               "fail a test that leaks memory, where the run "
                               "has a leak checker"),
        D_OPTION_ENV_BOOL("list",
                          0,
                          "name the tests a run would run, and run none"),
        D_OPTION_ENV_BOOL_KNOB("shuffle",
                               D_CFG_TEST_SHUFFLE,
                               "run modules, blocks and tests in a shuffled "
                               "order"),
        D_OPTION_ENV_INT_RANGE_KNOB("seed",
                                    D_CFG_TEST_SEED,
                                    0,
                                    4294967295,
                                    "a shuffled run's seed; 0 for one from "
                                    "the clock"),
        D_OPTION_ENV_TEXT("report_junit",
                          NULL,
                          "a JUnit report's path, or - for stdout"),
        D_OPTION_ENV_TEXT("report_tap",
                          NULL,
                          "a TAP stream's path, or - for stdout"),
        D_OPTION_ENV_TEXT("report_json",
                          NULL,
                          "a JSON stream's path, or - for stdout"),
        D_OPTION_ENV_TEXT("state",
                          NULL,
                          "a state file's path, which keeps each test's "
                          "last result"),
        D_OPTION_ENV_BOOL("rerun_failed",
                          0,
                          "run only the tests that failed last time"),
        D_OPTION_ENV_BOOL_KNOB("failed_first",
                               D_CFG_TEST_FAILED_FIRST,
                               "run the tests that failed last time first"),
        D_OPTION_ENV_INT_RANGE_KNOB("value_width",
                                    D_CFG_TEST_VALUE_WIDTH,
                                    0,
                                    65535,
                                    "how much of a check's value is shown; "
                                    "0 for all"),
        D_OPTION_ENV_BOOL_KNOB("xpass_fails",
                               D_CFG_TEST_XPASS_FAILS,
                               "a test expected to fail that passes fails "
                               "the run"),
        D_OPTION_ENV_CHOICE_KNOB("each",
                                 dj_internal_each_names,
                                 D_CFG_TEST_EACH,
                                 "how a table's cases run: tests, a test a "
                                 "case, or loop, in one test"),
        D_OPTION_ENV_CHOICE_KNOB("snapshot",
                                 dj_internal_snapshot_names,
                                 D_CFG_TEST_SNAPSHOT,
                                 "what a missing or differing snapshot does: "
                                 "check, new, pending or rewrite"),
        D_OPTION_ENV_TEXT_KNOB("snapshot_path",
                               D_CFG_TEST_SNAPSHOT_PATH,
                               "a snapshot's path's template"),
        D_OPTION_ENV_TEXT_KNOB("snapshot_redact",
                               D_CFG_TEST_SNAPSHOT_REDACT,
                               "the rules a snapshot is redacted by, "
                               "PATTERN=REPLACEMENT separated by ';'"),
        D_OPTION_ENV_INT_RANGE_KNOB("retries",
                                    D_CFG_TEST_RETRIES,
                                    0,
                                    100,
                                    "how many more times a failing test "
                                    "runs"),
        D_OPTION_ENV_BOOL_KNOB("flaky_fails",
                               D_CFG_TEST_FLAKY_FAILS,
                               "a test that fails, then passes, fails the "
                               "run"),
        D_OPTION_ENV_TEXT_KNOB("quarantine",
                               D_CFG_TEST_QUARANTINE,
                               "the tests whose failures do not fail the "
                               "run, as a filter's patterns"),
        D_OPTION_ENV_TEXT_KNOB("assume",
                               D_CFG_TEST_ASSUME,
                               "the probes held to hold, names separated "
                               "by commas"),
        D_OPTION_ENV_TEXT_KNOB("deny",
                               D_CFG_TEST_DENY,
                               "the probes held not to hold; it wins over "
                               "assume"),
        D_OPTION_ENV_BOOL_KNOB("unknown_probe_fails",
                               D_CFG_TEST_UNKNOWN_PROBE_FAILS,
                               "a test that asks for a name no probe has "
                               "fails"),
        D_OPTION_ENV_BOOL("list_probes",
                          0,
                          "print every probe's answer and why, and run "
                          "no test"),
        D_OPTION_ENV_INT_RANGE_KNOB("jobs",
                                    D_CFG_TEST_JOBS,
                                    0,
                                    256,
                                    "how many spec tests run at a time; 0 "
                                    "for the machine's cores"),
        D_OPTION_ENV_CHOICE_KNOB("jobs_mode",
                                 dj_internal_jobs_mode_names,
                                 D_CFG_TEST_JOBS_MODE,
                                 "how the jobs run: auto, pool, child or "
                                 "thread"),
        D_OPTION_ENV_CHOICE_KNOB("jobs_report",
                                 dj_internal_jobs_report_names,
                                 D_CFG_TEST_JOBS_REPORT,
                                 "how the jobs are told: ordered, the "
                                 "run's order, or ended, as each ends"),
        D_OPTION_ENV_CHOICE_KNOB("jobs_order",
                                 dj_internal_jobs_order_names,
                                 D_CFG_TEST_JOBS_ORDER,
                                 "the order the jobs are handed out in: "
                                 "longest first, or the run's"),
        D_OPTION_ENV_CHOICE_KNOB("progress",
                                 dj_internal_progress_names,
                                 D_CFG_TEST_PROGRESS,
                                 "what the run shows while it runs: none, "
                                 "or dots, a mark as each test ends"),
        D_OPTION_ENV_INT_RANGE_KNOB("durations",
                                    D_CFG_TEST_DURATIONS,
                                    0,
                                    1000,
                                    "how many of the slowest tests are "
                                    "listed after the report; 0 none"),
        D_OPTION_ENV_BOOL_KNOB("focus_fails",
                               D_CFG_TEST_FOCUS_FAILS,
                               "focus is forbidden: a test tagged focus "
                               "fails the run"),
        D_OPTION_ENV_BOOL_KNOB("watch",
                               D_CFG_TEST_WATCH,
                               "once reported, wait for a change and run "
                               "again"),
        D_OPTION_ENV_TEXT_KNOB("watch_paths",
                               D_CFG_TEST_WATCH_PATHS,
                               "what a watch looks at, separated by "
                               "commas; empty for the program"),
        D_OPTION_ENV_TEXT_KNOB("watch_run",
                               D_CFG_TEST_WATCH_RUN,
                               "a command a watch runs after a change, "
                               "before the program runs again"),
        D_OPTION_ENV_INT_RANGE_KNOB("watch_interval",
                                    D_CFG_TEST_WATCH_INTERVAL,
                                    10,
                                    60000,
                                    "how often a watch looks, in "
                                    "milliseconds")
    };

    // D_INTERNAL_TEST_SUITE_DJIN_ROWS
    //   constant: the djin's rows: the run's, and the counters' four.
    #define D_INTERNAL_TEST_SUITE_DJIN_ROWS                                    \
        (D_TEST_SUITE_ENV_VAR_COUNT + D_TEST_COUNTER_ENV_VAR_COUNT)

    // dj_internal_test_suite_storage
    //   struct: the djin's storage: room for its rows, a binding of each
    // from a few sources, and its texts.
    D_OPTION_ENV_DECLARE(dj_internal_test_suite_storage,
                         4 * D_INTERNAL_TEST_SUITE_DJIN_ROWS,
                         D_INTERNAL_TEST_SUITE_DJIN_ROWS,
                         2048);

    // dj_internal_test_suite_djin_state
    //   struct: the djin: its frame, its storage, whether it is made, and
    // the registry it is in.
    struct dj_internal_test_suite_djin_state
    {
        struct dj_option_env                  frame;
        struct dj_internal_test_suite_storage storage;
        bool                                  made;
        struct dj_option_env_registry*        registry;
    };

    // dj_internal_test_suite_djin
    //   variable: the djin `test`.
    static struct dj_internal_test_suite_djin_state dj_internal_test_suite_djin;

    /**
     * @brief Finds one of the schema's variables in a frame.
     *
     * @param[in]  _env   the frame.
     * @param[in]  _name  the variable's name.
     * @param[out] _var   receives its index.
     * @return `true` when the frame declares it.
     */
    static
    bool
    d_internal_test_suite_env_find(
        const struct dj_option_env* _env,
        const char*                 _name,
        uint32_t*                   _var
    )
    {
        const struct dj_option_result found = d_option_env_find(_env,
                                                                _name,
                                                                strlen(_name));

        // a frame without the schema keeps the knob's default
        if (!found.is_ok)
        {
            return false;
        }

        *_var = found.payload.value;

        return true;
    }

    /**
     * @brief Reads one INT or CHOICE variable, or keeps a default.
     *
     * @param[in] _env      the frame.
     * @param[in] _scope    the scope.
     * @param[in] _name     the variable's name.
     * @param[in] _default  what to give when the frame does not declare it.
     * @return the value in force, or `_default`.
     */
    static
    int64_t
    d_internal_test_suite_env_int(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name,
        int64_t                     _default
    )
    {
        uint32_t var = 0;

        return (d_internal_test_suite_env_find(_env,
                                               _name,
                                               &var))
                   ? d_option_env_int(_env,
                                      _scope,
                                      var)
                   : _default;
    }

    /**
     * @brief Reads one BOOL variable, or keeps a default.
     *
     * @param[in] _env      the frame.
     * @param[in] _scope    the scope.
     * @param[in] _name     the variable's name.
     * @param[in] _default  what to give when the frame does not declare it.
     * @return the value in force, or `_default`.
     */
    static
    bool
    d_internal_test_suite_env_bool(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name,
        bool                        _default
    )
    {
        uint32_t var = 0;

        return (d_internal_test_suite_env_find(_env,
                                               _name,
                                               &var))
                   ? d_option_env_bool(_env,
                                       _scope,
                                       var)
                   : _default;
    }

    /**
     * @brief Reads one TEXT variable: `NULL` when the frame does not declare
     *        it, or its value is empty.
     *
     * @param[in] _env    the frame.
     * @param[in] _scope  the scope.
     * @param[in] _name   the variable's name.
     * @return the frame's text, borrowed, or `NULL`.
     */
    static
    const char*
    d_internal_test_suite_env_text(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name
    )
    {
        uint32_t var = 0;

        // not declared
        if (!d_internal_test_suite_env_find(_env,
                                            _name,
                                            &var))
        {
            return NULL;
        }

        const char* const text = d_option_env_text(_env,
                                                   _scope,
                                                   var);

        return ( (text) &&
                 (text[0] != '\0') ) ? text : NULL;
    }

    /**
     * @brief Reads one TEXT variable, as d_internal_test_suite_env_text,
     *        keeping `_default` where it gives none.
     *
     * @param[in] _env      the frame.
     * @param[in] _scope    the scope.
     * @param[in] _name     the variable's name.
     * @param[in] _default  the value it had.
     * @return the frame's text, borrowed, or `_default`.
     */
    static
    const char*
    d_internal_test_suite_env_text_or(
        const struct dj_option_env* _env,
        uint32_t                    _scope,
        const char*                 _name,
        const char*                 _default
    )
    {
        const char* const text = d_internal_test_suite_env_text(_env,
                                                                _scope,
                                                                _name);

        return (text) ? text : _default;
    }

    /**
     * @brief Reads the developer loop's settings (3.17) from a frame:
     *        progress, the slowest tests, focus and a watch's four.
     *
     * @param[in]     _env    the frame.
     * @param[in]     _scope  the scope.
     * @param[in,out] _out    the options, each kept where the frame does
     *                        not declare it.
     */
    static
    void
    d_internal_test_suite_env_loop(
        const struct dj_option_env*   _env,
        uint32_t                      _scope,
        struct dj_test_suite_options* _out
    )
    {
        _out->progress          = (int)d_internal_test_suite_env_int(
                                      _env,
                                      _scope,
                                      "progress",
                                      (int64_t)_out->progress);
        _out->durations         = (size_t)d_internal_test_suite_env_int(
                                      _env,
                                      _scope,
                                      "durations",
                                      (int64_t)_out->durations);
        _out->focus_fails       = d_internal_test_suite_env_bool(
                                      _env,
                                      _scope,
                                      "focus_fails",
                                      _out->focus_fails);
        _out->watch             = d_internal_test_suite_env_bool(
                                      _env,
                                      _scope,
                                      "watch",
                                      _out->watch);
        _out->watch_paths       = d_internal_test_suite_env_text_or(
                                      _env,
                                      _scope,
                                      "watch_paths",
                                      _out->watch_paths);
        _out->watch_run         = d_internal_test_suite_env_text_or(
                                      _env,
                                      _scope,
                                      "watch_run",
                                      _out->watch_run);
        _out->watch_interval_ms = (unsigned long)d_internal_test_suite_env_int(
                                      _env,
                                      _scope,
                                      "watch_interval",
                                      (int64_t)_out->watch_interval_ms);

        return;
    }

    /*
    d_internal_test_suite_djin_registered
      The registry is kept only while the djin is in it.
    */
    static
    bool
    d_internal_test_suite_djin_registered(void)
    {
        return (dj_internal_test_suite_djin.registry != NULL);
    }

    /*
    d_test_suite_env_vars
      The table is constant, so frames may borrow it for as long as they live.
    */
    const struct dj_option_env_var*
    d_test_suite_env_vars(void)
    {
        return dj_internal_suite_env_vars;
    }

    /*
    d_test_suite_djin
      Made once, over static storage: named, then both schemas declared.
    */
    struct dj_option_env*
    d_test_suite_djin(void)
    {
        struct dj_internal_test_suite_djin_state* const djin =
            &dj_internal_test_suite_djin;
        struct dj_option_result                   r;

        // made before
        if (djin->made)
        {
            return &djin->frame;
        }

        r = D_OPTION_ENV_VIEW(&djin->frame,
                              djin->storage);

        if (r.is_ok)
        {
            r = d_option_env_set_name(&djin->frame,
                                      "test");
        }

        if (r.is_ok)
        {
            r = d_option_env_declare_all(&djin->frame,
                                         dj_internal_suite_env_vars,
                                         D_TEST_SUITE_ENV_VAR_COUNT);
        }

        if (r.is_ok)
        {
            r = d_option_env_declare_all(&djin->frame,
                                         d_test_counter_env_vars(),
                                         D_TEST_COUNTER_ENV_VAR_COUNT);
        }

        djin->made = r.is_ok;

        return (djin->made) ? &djin->frame : NULL;
    }

    /*
    d_test_suite_register
      Makes the djin once and adds it to the registry given, or to the
    process's (d_option_env_registry) for none.
    */
    struct dj_option_result
    d_test_suite_register(
        struct dj_option_env_registry* _registry
    )
    {
        struct dj_internal_test_suite_djin_state* const djin =
            &dj_internal_test_suite_djin;
        struct dj_option_env_registry* const      registry =
            (_registry) ? _registry : d_option_env_registry();
        struct dj_option_env* const               frame = d_test_suite_djin();
        struct dj_option_result                   r     = {0};

        // the djin could not be made
        if (!frame)
        {
            return d_option_fail(D_OPTION_STATUS_INVALID_ARGUMENT);
        }

        r = d_option_env_registry_add(registry,
                                      frame);

        if (r.is_ok)
        {
            djin->registry = registry;
        }

        return r;
    }

    /*
    d_test_suite_unregister
      The registry's remove; KEY_ABSENT when the djin is in none.
    */
    struct dj_option_result
    d_test_suite_unregister(void)
    {
        struct dj_internal_test_suite_djin_state* const djin =
            &dj_internal_test_suite_djin;
        struct dj_option_result                   r;

        // in no registry
        if (!djin->registry)
        {
            return d_option_fail(D_OPTION_STATUS_KEY_ABSENT);
        }

        r = d_option_env_registry_remove(djin->registry,
                                         &djin->frame);
        djin->registry = NULL;

        return r;
    }

    /*
    d_test_suite_options_from_env
      Starts from the knobs (d_test_suite_options_init) and takes each
    variable the frame declares.
    */
    bool
    d_test_suite_options_from_env(
        const struct dj_option_env*   _env,
        uint32_t                      _scope,
        struct dj_test_suite_options* _out
    )
    {
        // parameter validation
        if (!_out)
        {
            return false;
        }

        d_test_suite_options_init(_out);

        // a missing frame reads as the knobs
        if (!_env)
        {
            return true;
        }

        _out->show            = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "show",
                                    (int64_t)_out->show);
        _out->table           = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "table",
                                                               _out->table);
        _out->color           = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "color",
                                    (int64_t)_out->color);
        _out->timing          = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "timing",
                                                               _out->timing);
        _out->time_unit       = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "time_unit",
                                    (int64_t)_out->time_unit);
        _out->stop_on_failure =
            d_internal_test_suite_env_bool(_env,
                                           _scope,
                                           "stop_on_failure",
                                           _out->stop_on_failure);
        _out->max_failures    = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "max_failures",
                                    (int64_t)_out->max_failures);
        _out->repeat          = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "repeat",
                                    (int64_t)_out->repeat);
        _out->repeat_until    = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "repeat_until",
                                    (int64_t)_out->repeat_until);
        _out->update          = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "update",
                                                               _out->update);
        _out->timeout_ms      = (unsigned long)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "timeout_ms",
                                    (int64_t)_out->timeout_ms);
        _out->timeout_mode    = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "timeout_mode",
                                    (int64_t)_out->timeout_mode);
        _out->listeners       = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "listeners",
                                                               _out->listeners);
        _out->hook_failure    = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "hook_failure",
                                    (int64_t)_out->hook_failure);
        _out->paused_tests    = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "paused_tests",
                                    (int64_t)_out->paused_tests);
        _out->array_diffs     = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "array_diffs",
                                    (int64_t)_out->array_diffs);
        _out->break_on        = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "break_on",
                                    (int64_t)_out->break_on);
        _out->keep_temp       = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "keep_temp",
                                    (int64_t)_out->keep_temp);
        _out->leak_check      = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "leak_check",
                                    _out->leak_check);
        _out->list            = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "list",
                                                               _out->list);
        _out->shuffle         = d_internal_test_suite_env_bool(_env,
                                                               _scope,
                                                               "shuffle",
                                                               _out->shuffle);
        _out->seed            = (uint32_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "seed",
                                    (int64_t)_out->seed);
        _out->filter          = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "filter");
        _out->report_junit    = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "report_junit");
        _out->report_tap      = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "report_tap");
        _out->report_json     = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "report_json");
        _out->state           = d_internal_test_suite_env_text(_env,
                                                               _scope,
                                                               "state");
        _out->rerun_failed    = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "rerun_failed",
                                    _out->rerun_failed);
        _out->failed_first    = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "failed_first",
                                    _out->failed_first);
        _out->value_width     = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "value_width",
                                    (int64_t)_out->value_width);
        _out->xpass_fails     = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "xpass_fails",
                                    _out->xpass_fails);
        _out->each            = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "each",
                                    (int64_t)_out->each);
        _out->snapshot        = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "snapshot",
                                    (int64_t)_out->snapshot);
        _out->snapshot_path   = d_internal_test_suite_env_text_or(
                                    _env,
                                    _scope,
                                    "snapshot_path",
                                    _out->snapshot_path);
        _out->snapshot_redact = d_internal_test_suite_env_text_or(
                                    _env,
                                    _scope,
                                    "snapshot_redact",
                                    _out->snapshot_redact);
        _out->retries         = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "retries",
                                    (int64_t)_out->retries);
        _out->flaky_fails     = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "flaky_fails",
                                    _out->flaky_fails);
        _out->quarantine      = d_internal_test_suite_env_text_or(
                                    _env,
                                    _scope,
                                    "quarantine",
                                    _out->quarantine);
        _out->assume          = d_internal_test_suite_env_text_or(
                                    _env,
                                    _scope,
                                    "assume",
                                    _out->assume);
        _out->deny            = d_internal_test_suite_env_text_or(
                                    _env,
                                    _scope,
                                    "deny",
                                    _out->deny);
        _out->unknown_probe_fails = d_internal_test_suite_env_bool(
                                        _env,
                                        _scope,
                                        "unknown_probe_fails",
                                        _out->unknown_probe_fails);
        _out->list_probes     = d_internal_test_suite_env_bool(
                                    _env,
                                    _scope,
                                    "list_probes",
                                    _out->list_probes);
        _out->jobs            = (size_t)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "jobs",
                                    (int64_t)_out->jobs);
        _out->jobs_mode       = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "jobs_mode",
                                    (int64_t)_out->jobs_mode);
        _out->jobs_report     = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "jobs_report",
                                    (int64_t)_out->jobs_report);
        _out->jobs_order      = (int)d_internal_test_suite_env_int(
                                    _env,
                                    _scope,
                                    "jobs_order",
                                    (int64_t)_out->jobs_order);
        d_internal_test_suite_env_loop(_env,
                                       _scope,
                                       _out);

        // a width too narrow for a cut's marks is the narrowest that fits
        if ( (_out->value_width != 0u) &&
             (_out->value_width < 12u) )
        {
            _out->value_width = 12u;
        }

        const char* const output = d_internal_test_suite_env_text(_env,
                                                                  _scope,
                                                                  "output");

        // the output reads as --output does
        if (output)
        {
            (void)d_internal_test_suite_parse_output(_out,
                                                     output);
        }

        return true;
    }

#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64


//==============================================================================
// 9.  A TEST'S SCOPE
//==============================================================================

// D_INTERNAL_TEST_SCOPE_DEFER
//   constant: a change that is a cleanup handed over (d_test_defer).
#define D_INTERNAL_TEST_SCOPE_DEFER  0

// D_INTERNAL_TEST_SCOPE_ENV
//   constant: a change that is an environment variable set or removed.
#define D_INTERNAL_TEST_SCOPE_ENV    1

// D_INTERNAL_TEST_SCOPE_CWD
//   constant: a change that is the working directory moved.
#define D_INTERNAL_TEST_SCOPE_CWD    2

// D_INTERNAL_TEST_SCOPE_CAPTURE
//   constant: a change that is a standard stream captured.
#define D_INTERNAL_TEST_SCOPE_CAPTURE  3

// D_INTERNAL_TEST_SCOPE_NONE
//   constant: no scope, as d_test_scope_open answers when it could not open
// one.
#define D_INTERNAL_TEST_SCOPE_NONE   ((size_t)-1)

// dj_internal_test_scope_change
//   struct: one change a scope holds, and how to undo it.
struct dj_internal_test_scope_change
{
    int             kind;     // D_INTERNAL_TEST_SCOPE_*
    fn_test_cleanup fn;       // a cleanup's function
    void*           context;  // its context
    char*           name;     // a variable's name
    char*           before;   // its value, or the directory, before; or NULL
    int             stream;   // a captured stream: D_TEST_STDOUT or _STDERR
    int             saved;    // its descriptor before, duplicated
    FILE*           file;     // where it goes while captured
};

// dj_internal_test_scope_frame
//   struct: one open scope: where its changes start, its number, which names
// its directory, and the directory once made.
struct dj_internal_test_scope_frame
{
    size_t mark;    // the changes below it are an outer scope's
    size_t number;  // its directory's name in the run's
    char*  dir;     // its directory, once made; or NULL
};

// dj_internal_test_scope
//   variable: the scopes open and their changes, the run's directory once
// made, and the number the next scope takes; each thread's own where worker
// threads run a run's jobs, a worker thread's directory being its own in the
// run's.
static D_INTERNAL_TEST_SUITE_PER_THREAD struct
{
    struct dj_internal_test_scope_change* changes;   // every change, in order
    size_t                                count;     // how many
    size_t                                room;      // room for how many
    struct dj_internal_test_scope_frame*  frames;    // the open scopes
    size_t                                depth;     // how many are open
    size_t                                rooms;     // room for how many
    size_t                                number;    // the last number taken
    char*                                 base;      // the run's directory
    bool                                  kept;      // whether one was kept
    char*                                 named;     // a kept path, given back
} dj_internal_test_scope = { NULL, 0, 0, NULL, 0, 0, 0, NULL, false, NULL };

/**
 * @brief Copies a string for the scope to own.
 *
 * @param[in] _text  the string; may be `NULL`.
 * @return the copy; `NULL` for `NULL`, or when out of memory.
 */
static
char*
d_internal_test_scope_strdup(
    const char* _text
)
{
    // nothing to copy
    if (!_text)
    {
        return NULL;
    }

    const size_t length = strlen(_text) + 1u;
    char* const  copy   = (char*)malloc(length);

    // a copy, when there was room
    if (copy)
    {
        memcpy(copy,
               _text,
               length);
    }

    return copy;
}

/**
 * @brief Adds a change to the open scope.
 *
 * @param[in] _change  the change, whose strings the scope owns once added.
 * @return `true` when it was added; `false` when out of memory, and its
 *         strings are still the caller's.
 */
static
bool
d_internal_test_scope_add(
    struct dj_internal_test_scope_change _change
)
{
    // room for one more, doubled when full
    if (dj_internal_test_scope.count == dj_internal_test_scope.room)
    {
        const size_t room = (dj_internal_test_scope.room == 0u)
                                ? 8u
                                : dj_internal_test_scope.room * 2u;
        struct dj_internal_test_scope_change* const grown =
            (struct dj_internal_test_scope_change*)realloc(
                dj_internal_test_scope.changes,
                room * sizeof(*grown));

        // no room: the change is not kept
        if (!grown)
        {
            return false;
        }

        dj_internal_test_scope.changes = grown;
        dj_internal_test_scope.room    = room;
    }

    dj_internal_test_scope.changes[dj_internal_test_scope.count] = _change;
    dj_internal_test_scope.count++;

    return true;
}

/**
 * @brief The C stream and descriptor of a standard stream.
 *
 * @param[in]  _stream  D_TEST_STDOUT or D_TEST_STDERR.
 * @param[out] _fd      receives its descriptor.
 * @return its C stream.
 */
static
FILE*
d_internal_test_capture_stream(
    int  _stream,
    int* _fd
)
{
    *_fd = (_stream == D_TEST_STDERR) ? 2 : 1;

    return (_stream == D_TEST_STDERR) ? stderr : stdout;
}

/**
 * @brief Gives a captured stream back: flushed into its file, then its
 *        descriptor as it was, and the file closed.
 *
 * @param[in,out] _change  the capture.
 */
static
void
d_internal_test_capture_end(
    struct dj_internal_test_scope_change* _change
)
{
    int         fd     = 1;
    FILE* const stream = d_internal_test_capture_stream(_change->stream,
                                                        &fd);

    (void)fflush(stream);
    (void)d_file_dup2_fd(_change->saved,
                         fd);
    (void)d_file_close_fd(_change->saved);
    (void)fclose(_change->file);
    _change->file  = NULL;
    _change->saved = -1;

    return;
}

/**
 * @brief Undoes one change and frees what it held.
 *
 * @param[in,out] _change  the change.
 */
static
void
d_internal_test_scope_undo(
    struct dj_internal_test_scope_change* _change
)
{
    switch (_change->kind)
    {
        case D_INTERNAL_TEST_SCOPE_DEFER:
            _change->fn(_change->context);
            break;

        case D_INTERNAL_TEST_SCOPE_ENV:
            // its value again, or unset again
            if (_change->before)
            {
                (void)d_setenv(_change->name,
                               _change->before);
            }
            else
            {
                (void)d_unsetenv(_change->name);
            }
            break;

        case D_INTERNAL_TEST_SCOPE_CWD:
            (void)d_dir_set_current(_change->before);
            break;

        case D_INTERNAL_TEST_SCOPE_CAPTURE:
            d_internal_test_capture_end(_change);
            break;

        default:
            break;
    }

    free(_change->name);
    free(_change->before);
    _change->name   = NULL;
    _change->before = NULL;

    return;
}

/**
 * @brief Makes the run's directory, once: dtest- and a number, in the
 *        system's temporary directory.
 *
 * @return `true` when it is there.
 */
static
bool
d_internal_test_scope_base(void)
{
    char where[1024] = {0};

    // made already
    if (dj_internal_test_scope.base)
    {
        return true;
    }

    // the system's temporary directory
    if (!d_dir_temp(where,
                    sizeof(where)))
    {
        return false;
    }

    // a name no other run has, a few tries
    for (unsigned attempt = 0u; attempt < 16u; attempt++)
    {
        char           name[64]   = {0};
        char           path[1100] = {0};
        const uint64_t now        = d_clock_ns();

        (void)snprintf(name,
                       sizeof(name),
                       "dtest-%08lx%04x",
                       (unsigned long)((now / 1000u) & 0xffffffffu),
                       (unsigned)( ((uintptr_t)&dj_internal_test_scope >> 4) +
                                   attempt ) & 0xffffu);

        // the path, then the directory, which must be new
        if (!d_dir_entry_path(path,
                              sizeof(path),
                              where,
                              name))
        {
            return false;
        }

        if (d_dir_create(path,
                         0700u) == 0)
        {
            dj_internal_test_scope.base = d_internal_test_scope_strdup(path);

            // a directory made that cannot be named is removed again
            if (!dj_internal_test_scope.base)
            {
                (void)d_dir_remove_all(path);

                return false;
            }

            return true;
        }

        // anything but a name taken ends the tries
        if (errno != EEXIST)
        {
            return false;
        }
    }

    return false;
}

/**
 * @brief A scope's directory's path: its number, in the run's directory.
 *
 * @param[in]  _frame  the scope.
 * @param[out] _path   receives the path.
 * @param[in]  _size   its size.
 * @return `true` when the run's directory is there and the path fit.
 */
static
bool
d_internal_test_scope_dir_path(
    const struct dj_internal_test_scope_frame* _frame,
    char*                                      _path,
    size_t                                     _size
)
{
    char name[32] = {0};

    // no run's directory: no scope's
    if (!dj_internal_test_scope.base)
    {
        return false;
    }

    (void)snprintf(name,
                   sizeof(name),
                   "%lu",
                   (unsigned long)_frame->number);

    return (d_dir_entry_path(_path,
                             _size,
                             dj_internal_test_scope.base,
                             name) != NULL);
}

/**
 * @brief Ends one scope's directory: removed, or kept and named.
 *
 * @param[in,out] _frame   the scope.
 * @param[in]     _failed  whether what it held failed.
 * @param[in]     _keep    D_TEST_SUITE_KEEP_TEMP_*.
 * @return `true` when the directory was there and kept.
 */
static
bool
d_internal_test_scope_end_dir(
    struct dj_internal_test_scope_frame* _frame,
    bool                                 _failed,
    int                                  _keep
)
{
    char       path[1200] = {0};
    const bool keep       = ( (_keep == D_TEST_SUITE_KEEP_TEMP_ALWAYS) ||
                              ( (_keep == D_TEST_SUITE_KEEP_TEMP_FAILED) &&
                                (_failed) ) );
    bool       kept       = false;

    free(_frame->dir);
    _frame->dir = NULL;

    // the directory, by its name: a child process may have made it
    if ( (d_internal_test_scope_dir_path(_frame,
                                         path,
                                         sizeof(path))) &&
         (d_dir_exists(path)) )
    {
        if (keep)
        {
            free(dj_internal_test_scope.named);
            dj_internal_test_scope.named = d_internal_test_scope_strdup(path);
            dj_internal_test_scope.kept  = true;
            kept                         = true;
        }
        else
        {
            (void)d_dir_remove_all(path);
        }
    }

    return kept;
}

/*
d_test_scope_open
  A scope opens even with no run's directory: the directory is made only when
a test asks for one.
*/
size_t
d_test_scope_open(void)
{
    // room for one more scope
    if (dj_internal_test_scope.depth == dj_internal_test_scope.rooms)
    {
        const size_t rooms = (dj_internal_test_scope.rooms == 0u)
                                 ? 8u
                                 : dj_internal_test_scope.rooms * 2u;
        struct dj_internal_test_scope_frame* const grown =
            (struct dj_internal_test_scope_frame*)realloc(
                dj_internal_test_scope.frames,
                rooms * sizeof(*grown));

        if (!grown)
        {
            return D_INTERNAL_TEST_SCOPE_NONE;
        }

        dj_internal_test_scope.frames = grown;
        dj_internal_test_scope.rooms  = rooms;
    }

    struct dj_internal_test_scope_frame* const frame =
        &dj_internal_test_scope.frames[dj_internal_test_scope.depth];

    dj_internal_test_scope.number++;
    frame->mark   = dj_internal_test_scope.count;
    frame->number = dj_internal_test_scope.number;
    frame->dir    = NULL;

    return dj_internal_test_scope.depth++;
}

/*
d_test_scope_close
  Scopes inside the one closed, left open, close with it, the innermost first,
under the same verdict; only the closed scope's kept path is given back.
*/
const char*
d_test_scope_close(
    size_t _depth,
    bool   _failed,
    int    _keep
)
{
    bool kept = false;

    // no such scope
    if (_depth >= dj_internal_test_scope.depth)
    {
        return NULL;
    }

    // the innermost first, each change undone, the last first
    while (dj_internal_test_scope.depth > _depth)
    {
        struct dj_internal_test_scope_frame* const frame =
            &dj_internal_test_scope.frames[dj_internal_test_scope.depth - 1u];

        while (dj_internal_test_scope.count > frame->mark)
        {
            dj_internal_test_scope.count--;
            d_internal_test_scope_undo(
                &dj_internal_test_scope.changes[dj_internal_test_scope.count]);
        }

        kept = d_internal_test_scope_end_dir(frame,
                                             _failed,
                                             _keep);
        dj_internal_test_scope.depth--;
    }

    // the outermost closed: the run's directory goes, unless one is kept in
    // it; then it goes only if what was kept has gone already
    if (dj_internal_test_scope.depth == 0u)
    {
        if (dj_internal_test_scope.base)
        {
            (void)( (dj_internal_test_scope.kept)
                        ? d_dir_remove(dj_internal_test_scope.base)
                        : d_dir_remove_all(dj_internal_test_scope.base) );
        }

        free(dj_internal_test_scope.base);
        dj_internal_test_scope.base = NULL;
        dj_internal_test_scope.kept = false;
    }

    return (kept) ? dj_internal_test_scope.named : NULL;
}

/*
d_test_scope_changes
  The count of changes every open scope holds together.
*/
size_t
d_test_scope_changes(void)
{
    return dj_internal_test_scope.count;
}

/*
d_test_scope_unwind
  A count above the changes held undoes nothing.
*/
void
d_test_scope_unwind(
    size_t _changes
)
{
    // the last first, down to the count given
    while (dj_internal_test_scope.count > _changes)
    {
        dj_internal_test_scope.count--;
        d_internal_test_scope_undo(
            &dj_internal_test_scope.changes[dj_internal_test_scope.count]);
    }

    return;
}

/*
d_test_scope_before_fork
  The run's directory, made now if a test has not asked for one yet.
*/
bool
d_test_scope_before_fork(void)
{
    return d_internal_test_scope_base();
}

/**
 * @brief A jobs run's worker's directory in the run's: w, then the number of
 *        its process (section 25).
 *
 * @param[in]  _pid   the worker's process.
 * @param[out] _path  receives the path.
 * @param[in]  _size  its size.
 * @return `true` when the run's directory is there and the path fit.
 */
static
bool
d_internal_test_scope_worker_dir(
    long   _pid,
    char*  _path,
    size_t _size
)
{
    char name[32] = {0};

    // no run's directory: no worker's
    if (!dj_internal_test_scope.base)
    {
        return false;
    }

    (void)snprintf(name,
                   sizeof(name),
                   "w%ld",
                   _pid);

    return (d_dir_entry_path(_path,
                             _size,
                             dj_internal_test_scope.base,
                             name) != NULL);
}

/*
d_test_scope_worker_begin
  Its scopes are numbered as its parent's were at the fork, so only their
directory keeps them apart from the other workers'.
*/
bool
d_test_scope_worker_begin(
    long _pid
)
{
    char  path[1200] = {0};
    char* own        = NULL;

    free(dj_internal_test_scope.named);
    dj_internal_test_scope.named = NULL;
    dj_internal_test_scope.kept  = false;

    // the directory, which must be new, and its name kept
    if ( (d_internal_test_scope_worker_dir(_pid,
                                           path,
                                           sizeof(path))) &&
         (d_dir_create(path,
                       0700u) == 0) )
    {
        own = d_internal_test_scope_strdup(path);
    }

    free(dj_internal_test_scope.base);
    dj_internal_test_scope.base = own;

    return (own != NULL);
}

/*
d_test_scope_worker_end
  Its process ends after, so nothing is freed.
*/
void
d_test_scope_worker_end(void)
{
    if (dj_internal_test_scope.base)
    {
        (void)( (dj_internal_test_scope.kept)
                    ? d_dir_remove(dj_internal_test_scope.base)
                    : d_dir_remove_all(dj_internal_test_scope.base) );
    }

    return;
}

/*
d_test_scope_worker_lost
  A kept one marks the run's directory as holding what was kept, so the
run's end leaves it.
*/
char*
d_test_scope_worker_lost(
    long _pid,
    bool _keep
)
{
    char path[1200] = {0};

    // no directory of its own
    if ( (!d_internal_test_scope_worker_dir(_pid,
                                            path,
                                            sizeof(path))) ||
         (!d_dir_exists(path)) )
    {
        return NULL;
    }

    if (!_keep)
    {
        (void)d_dir_remove_all(path);

        return NULL;
    }

    dj_internal_test_scope.kept = true;

    return d_internal_test_scope_strdup(path);
}

/*
d_test_scope_workers_ended
  An empty run's directory goes now, and a test after it makes another.
*/
void
d_test_scope_workers_ended(void)
{
    if (!dj_internal_test_scope.base)
    {
        return;
    }

    if (d_dir_remove(dj_internal_test_scope.base) == 0)
    {
        free(dj_internal_test_scope.base);
        dj_internal_test_scope.base = NULL;
    }
    else
    {
        dj_internal_test_scope.kept = true;
    }

    return;
}

/*
d_test_scope_run_dir
  The calling thread's: a worker thread's is its own, in the run's.
*/
const char*
d_test_scope_run_dir(void)
{
    return dj_internal_test_scope.base;
}

/*
d_test_scope_thread_begin
  A new thread's scopes start from nothing, numbered from one, so only their
directory keeps them apart from the other threads'.
*/
bool
d_test_scope_thread_begin(
    const char* _run_dir,
    long        _number
)
{
    char name[32]   = {0};
    char path[1200] = {0};

    // no run's directory: the thread makes its own when a test asks
    if (!_run_dir)
    {
        return false;
    }

    (void)snprintf(name,
                   sizeof(name),
                   "t%ld",
                   _number);

    // the directory, which must be new, and its name kept
    if ( (!d_dir_entry_path(path,
                            sizeof(path),
                            _run_dir,
                            name)) ||
         (d_dir_create(path,
                       0700u) != 0) )
    {
        return false;
    }

    free(dj_internal_test_scope.base);
    dj_internal_test_scope.base = d_internal_test_scope_strdup(path);

    return (dj_internal_test_scope.base != NULL);
}

/*
d_test_scope_thread_end
  Every open scope is closed first, as at a run's end; then what the thread
held is freed, so its storage leaves nothing behind.
*/
void
d_test_scope_thread_end(void)
{
    // the scopes left open, the outermost too, which takes the directory
    if (dj_internal_test_scope.depth != 0u)
    {
        (void)d_test_scope_close(0u,
                                 false,
                                 D_TEST_SUITE_KEEP_TEMP_NEVER);
    }

    // a directory with nothing open goes, unless it holds one kept
    if (dj_internal_test_scope.base)
    {
        (void)( (dj_internal_test_scope.kept)
                    ? d_dir_remove(dj_internal_test_scope.base)
                    : d_dir_remove_all(dj_internal_test_scope.base) );
    }

    free(dj_internal_test_scope.changes);
    free(dj_internal_test_scope.frames);
    free(dj_internal_test_scope.base);
    free(dj_internal_test_scope.named);
    memset(&dj_internal_test_scope,
           0,
           sizeof(dj_internal_test_scope));

    return;
}

/*
d_test_defer
  The cleanup is the open scope's.
*/
bool
d_test_defer(
    fn_test_cleanup _fn,
    void*           _context
)
{
    struct dj_internal_test_scope_change change =
        { D_INTERNAL_TEST_SCOPE_DEFER, NULL, NULL, NULL, NULL, 0, -1, NULL };

    // outside a run, or no cleanup
    if ( (dj_internal_test_scope.depth == 0u) ||
         (!_fn) )
    {
        return false;
    }

    change.fn      = _fn;
    change.context = _context;

    return d_internal_test_scope_add(change);
}

/*
d_test_temp_dir
  The directory is made at the first call in a scope and its path kept for
the scope's length.
*/
const char*
d_test_temp_dir(void)
{
    char path[1200] = {0};

    // outside a run
    if (dj_internal_test_scope.depth == 0u)
    {
        return NULL;
    }

    struct dj_internal_test_scope_frame* const frame =
        &dj_internal_test_scope.frames[dj_internal_test_scope.depth - 1u];

    // made already
    if (frame->dir)
    {
        return frame->dir;
    }

    // the run's directory, then this scope's in it, made empty; a run's
    // directory removed from under the run is made again, once
    for (unsigned attempt = 0u; attempt < 2u; attempt++)
    {
        if ( (!d_internal_test_scope_base()) ||
             (!d_internal_test_scope_dir_path(frame,
                                              path,
                                              sizeof(path))) )
        {
            return NULL;
        }

        // made, or there already
        if ( (d_dir_create(path,
                           0700u) == 0) ||
             (errno == EEXIST) )
        {
            break;
        }

        // anything but the run's directory gone is a failure
        if ( (errno != ENOENT) ||
             (attempt != 0u) )
        {
            return NULL;
        }

        free(dj_internal_test_scope.base);
        dj_internal_test_scope.base = NULL;
    }

    frame->dir = d_internal_test_scope_strdup(path);

    return frame->dir;
}

/*
d_test_setenv
  The value before is kept as a copy, or as unset, for the scope's end.
*/
bool
d_test_setenv(
    const char* _name,
    const char* _value
)
{
    struct dj_internal_test_scope_change change =
        { D_INTERNAL_TEST_SCOPE_ENV, NULL, NULL, NULL, NULL, 0, -1, NULL };

    // outside a run, or no name; or a worker thread's test beside others,
    // the environment being the process's
    if ( (dj_internal_test_scope.depth == 0u)  ||
         (!_name)                              ||
         (d_test_jobs_refuses("it changes the environment")) )
    {
        return false;
    }

    // the value before: a copy, or none for unset
    const int read = d_getenv_dup(_name,
                                  &change.before);

    if ( (read != 0) &&
         (read != ENOENT) )
    {
        return false;
    }

    change.name = d_internal_test_scope_strdup(_name);

    // the name kept, then the change made
    if (!change.name)
    {
        free(change.before);

        return false;
    }

    const int set = ( (_value) &&
                      (_value[0] != '\0') )
                        ? d_setenv(_name,
                                   _value)
                        : d_unsetenv(_name);

    if (set != 0)
    {
        free(change.name);
        free(change.before);

        return false;
    }

    // a change that cannot be kept is undone at once
    if (!d_internal_test_scope_add(change))
    {
        d_internal_test_scope_undo(&change);

        return false;
    }

    return true;
}

/*
d_test_chdir
  The directory before is read first, so a move is made only when it can be
undone.
*/
bool
d_test_chdir(
    const char* _path
)
{
    struct dj_internal_test_scope_change change =
        { D_INTERNAL_TEST_SCOPE_CWD, NULL, NULL, NULL, NULL, 0, -1, NULL };
    char where[4096] = {0};

    // outside a run, or nowhere to go; or a worker thread's test beside
    // others, the directory being the process's
    if ( (dj_internal_test_scope.depth == 0u)  ||
         (!_path)                              ||
         (d_test_jobs_refuses("it changes the working directory")) )
    {
        return false;
    }

    // where it was, to come back to
    if (!d_dir_get_current(where,
                           sizeof(where)))
    {
        return false;
    }

    change.before = d_internal_test_scope_strdup(where);

    if (!change.before)
    {
        return false;
    }

    // the move, then the way back kept
    if (d_dir_set_current(_path) != 0)
    {
        free(change.before);

        return false;
    }

    if (!d_internal_test_scope_add(change))
    {
        d_internal_test_scope_undo(&change);

        return false;
    }

    return true;
}

/**
 * @brief A temporary file, open for update, removed as it is closed.
 *
 * @return the file, or `NULL`.
 */
static
FILE*
d_internal_test_capture_file(void)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    FILE* file = NULL;

    // tmpfile_s answers with the reason; the file is NULL on failure
    if (tmpfile_s(&file) != 0)
    {
        return NULL;
    }

    return file;
#else
    return tmpfile();
#endif  // D_ENV_COMPILER_MSVC_FAMILY
}

/**
 * @brief The last capture of a stream in the open scopes.
 *
 * @param[in] _stream  D_TEST_STDOUT or D_TEST_STDERR.
 * @return the capture, or `NULL`.
 */
static
struct dj_internal_test_scope_change*
d_internal_test_capture_find(
    int _stream
)
{
    // the last first: an inner scope's capture over an outer's
    for (size_t i = dj_internal_test_scope.count; i > 0u; i--)
    {
        struct dj_internal_test_scope_change* const change =
            &dj_internal_test_scope.changes[i - 1u];

        if ( (change->kind == D_INTERNAL_TEST_SCOPE_CAPTURE) &&
             (change->stream == _stream) )
        {
            return change;
        }
    }

    return NULL;
}

/**
 * @brief Captures one standard stream for the open scope.
 *
 * @param[in] _stream  D_TEST_STDOUT or D_TEST_STDERR.
 * @return `true` when it is captured.
 */
static
bool
d_internal_test_capture_one(
    int _stream
)
{
    struct dj_internal_test_scope_change change =
        { D_INTERNAL_TEST_SCOPE_CAPTURE, NULL, NULL, NULL, NULL, 0, -1, NULL };
    int         fd     = 1;
    FILE* const stream = d_internal_test_capture_stream(_stream,
                                                        &fd);
    const size_t mark  = dj_internal_test_scope.frames[
                             dj_internal_test_scope.depth - 1u].mark;
    const struct dj_internal_test_scope_change* const held =
        d_internal_test_capture_find(_stream);

    // captured in this scope already
    if ( (held) &&
         ( (size_t)(held - dj_internal_test_scope.changes) >= mark ) )
    {
        return true;
    }

    change.stream = _stream;
    change.file   = d_internal_test_capture_file();

    // no file to capture into
    if (!change.file)
    {
        return false;
    }

    (void)fflush(stream);

    // the descriptor kept, then the file's in its place
    change.saved = d_file_dup_fd(fd);

    if ( (change.saved < 0) ||
         (d_file_dup2_fd(d_file_descriptor_stream(change.file),
                         fd) < 0) )
    {
        if (change.saved >= 0)
        {
            (void)d_file_close_fd(change.saved);
        }

        (void)fclose(change.file);

        return false;
    }

    // a capture that cannot be kept is given back at once
    if (!d_internal_test_scope_add(change))
    {
        d_internal_test_capture_end(&change);

        return false;
    }

    return true;
}

/*
d_test_capture
  Each stream asked for in turn; both are tried even when the first fails.
*/
bool
d_test_capture(
    int _streams
)
{
    bool captured = true;

    // outside a run, or no stream asked for; or a worker thread's test
    // beside others, the streams being the process's
    if ( (dj_internal_test_scope.depth == 0u)                   ||
         ( (_streams & (D_TEST_STDOUT | D_TEST_STDERR)) == 0 )  ||
         (d_test_jobs_refuses("it captures the process's output")) )
    {
        return false;
    }

    // each asked for
    if (_streams & D_TEST_STDOUT)
    {
        captured = d_internal_test_capture_one(D_TEST_STDOUT);
    }

    if ( (_streams & D_TEST_STDERR) &&
         (!d_internal_test_capture_one(D_TEST_STDERR)) )
    {
        captured = false;
    }

    return captured;
}

/**
 * @brief Reads a file whole from its start, leaving its position at its end
 *        for what is written next.
 *
 * @param[in]  _file    the file.
 * @param[out] _length  receives how many bytes were read.
 * @return the bytes and a NUL, the caller's to free; or `NULL`.
 */
static
char*
d_internal_test_capture_read(
    FILE*   _file,
    size_t* _length
)
{
    *_length = 0u;

    // its length, from where writes left it
    if (fseek(_file,
              0L,
              SEEK_END) != 0)
    {
        return NULL;
    }

    const long end = ftell(_file);

    if ( (end < 0L) ||
         (fseek(_file,
                0L,
                SEEK_SET) != 0) )
    {
        return NULL;
    }

    char* const bytes = (char*)malloc((size_t)end + 1u);

    // the bytes, then the position back at the end
    if (bytes)
    {
        *_length          = fread(bytes,
                                  1u,
                                  (size_t)end,
                                  _file);
        bytes[*_length] = '\0';
    }

    (void)fseek(_file,
                0L,
                SEEK_END);

    return bytes;
}

/*
d_test_captured
  The bytes are kept in the capture, replaced at each call, and freed with it.
*/
struct dj_test_text
d_test_captured(
    int _stream
)
{
    int                                         fd     = 1;
    struct dj_internal_test_scope_change* const change =
        d_internal_test_capture_find(_stream);

    // not captured: no text
    if (!change)
    {
        return d_test_text_cstr(NULL);
    }

    (void)fflush(d_internal_test_capture_stream(_stream,
                                                &fd));

    size_t      length = 0u;
    char* const bytes  = d_internal_test_capture_read(change->file,
                                                      &length);

    // kept for the caller until the next call or the scope's end
    free(change->before);
    change->before = bytes;

    return (bytes) ? d_test_text_buffer(bytes,
                                        length)
                   : d_test_text_cstr(NULL);
}


//==============================================================================
// 10. ENDINGS
//==============================================================================

// dj_internal_test_ending
//   variable: the ending check under way: its child, the pipe it says it
// returned on, and where its output goes; and the last check's output.
static struct
{
    bool   forked;     // a child was made, and not yet judged
    int    child;      // its process id
    int    said;       // the pipe's reading end, in the parent
    int    tell;       // its writing end, in the child
    int    status;     // how the last child ended, as waitpid gave it
    FILE*  out;        // the child's standard output
    FILE*  err;        // its standard error
    char*  out_text;   // the last check's child's standard output
    size_t out_length;
    char*  err_text;   // its standard error
    size_t err_length;
} dj_internal_test_ending =
    { false, 0, -1, -1, 0, NULL, NULL, NULL, 0u, NULL, 0u };

/*
d_test_ending_fork
  The parent keeps the child and the pipe for d_test_ending_check; the child's
standard output and error go to files the parent reads after.
*/
bool
d_test_ending_fork(void)
{
    dj_internal_test_ending.forked = false;

    // a worker thread's test beside others: a fork would copy them mid-test
    if (d_test_jobs_refuses("it checks an ending, in a child process"))
    {
        return false;
    }

#if defined(_WIN32)
    return false;
#else
    int fds[2] = { -1, -1 };

    dj_internal_test_ending.out = d_internal_test_capture_file();
    dj_internal_test_ending.err = d_internal_test_capture_file();

    // no files, or no pipe: no child
    if ( (!dj_internal_test_ending.out)  ||
         (!dj_internal_test_ending.err)  ||
         (pipe(fds) != 0) )
    {
        if (dj_internal_test_ending.out)
        {
            (void)fclose(dj_internal_test_ending.out);
        }

        if (dj_internal_test_ending.err)
        {
            (void)fclose(dj_internal_test_ending.err);
        }

        dj_internal_test_ending.out = NULL;
        dj_internal_test_ending.err = NULL;

        return false;
    }

    (void)fflush(NULL);

    const pid_t child = fork();

    // no child
    if (child < 0)
    {
        (void)close(fds[0]);
        (void)close(fds[1]);
        (void)fclose(dj_internal_test_ending.out);
        (void)fclose(dj_internal_test_ending.err);
        dj_internal_test_ending.out = NULL;
        dj_internal_test_ending.err = NULL;

        return false;
    }

    // the child: its output to the files, the pipe kept to say it returned
    if (child == 0)
    {
        (void)close(fds[0]);
        (void)d_file_dup2_fd(d_file_descriptor_stream(
                                 dj_internal_test_ending.out),
                             1);
        (void)d_file_dup2_fd(d_file_descriptor_stream(
                                 dj_internal_test_ending.err),
                             2);
        dj_internal_test_ending.tell = fds[1];

        return true;
    }

    (void)close(fds[1]);
    dj_internal_test_ending.forked = true;
    dj_internal_test_ending.child  = (int)child;
    dj_internal_test_ending.said   = fds[0];

    return false;
#endif  // _WIN32
}

#if !defined(_WIN32)
/**
 * @brief Tells the parent how the child's expression went, on the ending's
 *        pipe: 'R' when it returned, 'T' when it threw. A write a signal
 *        cuts short is made again. One the pipe refuses (the expression
 *        closed its descriptor, say) is said on the child's standard error,
 *        which the parent keeps, and the parent judges the child by its end
 *        alone.
 *
 * @param[in] _said  'R' or 'T'.
 */
static
void
d_internal_test_ending_tell(char _said)
{
    static const char untold[] =
        "dtest: the child could not tell its parent how its expression "
        "went\n";
    ssize_t           wrote    = -1;

    // through signals
    while ( ( (wrote = write(dj_internal_test_ending.tell,
                             &_said,
                             1u)) < 0 ) &&
            (errno == EINTR) )
    {
    }

    // refused: said where the parent reads the child's output
    if (wrote != 1)
    {
        while ( ( (wrote = write(2,
                                 untold,
                                 sizeof(untold) - 1u)) < 0 ) &&
                (errno == EINTR) )
        {
        }
    }

    return;
}
#endif  // !_WIN32

/*
d_test_ending_returned
  The child says it returned, then leaves without the parent's exit handlers
or buffers.
*/
bool
d_test_ending_returned(void)
{
#if !defined(_WIN32)
    (void)fflush(NULL);
    d_internal_test_ending_tell('R');
    _exit(0);
#endif  // !_WIN32

    return false;
}

/*
d_test_ending_threw
  As d_test_ending_returned, with 'T' for the parent.
*/
bool
d_test_ending_threw(void)
{
#if !defined(_WIN32)
    (void)fflush(NULL);
    d_internal_test_ending_tell('T');
    _exit(0);
#endif  // !_WIN32

    return false;
}

/**
 * @brief An ending check's text: the expression, and how it should end.
 *
 * @param[out] _text   receives the text.
 * @param[in]  _size   its size.
 * @param[in]  _how    D_TEST_ENDS_EXIT or D_TEST_ENDS_SIGNAL.
 * @param[in]  _value  the code or signal, or D_TEST_ENDS_ANY.
 * @param[in]  _expr   the expression.
 */
static
void
d_internal_test_ending_text(
    char*       _text,
    size_t      _size,
    int         _how,
    int         _value,
    const char* _expr
)
{
    const char* const expr = (_expr) ? _expr : "";

    // by exit, or by a signal; a given one, or any
    if (_how == D_TEST_ENDS_EXIT)
    {
        (void)( (_value == D_TEST_ENDS_ANY)
                    ? snprintf(_text,
                               _size,
                               "%s exits",
                               expr)
                    : snprintf(_text,
                               _size,
                               "%s exits with %d",
                               expr,
                               _value) );
    }
    else
    {
        (void)( (_value == D_TEST_ENDS_ANY)
                    ? snprintf(_text,
                               _size,
                               "%s ends with a signal",
                               expr)
                    : snprintf(_text,
                               _size,
                               "%s ends with signal %d",
                               expr,
                               _value) );
    }

    return;
}

#if ( !defined(_WIN32) ||                                                      \
      (D_INTERNAL_TEST_SUITE_ENDINGS_UNCHECKED != 0) )
/**
 * @brief Records an ending check.
 *
 * @param[in,out] _suite    as for d_test_ending_check.
 * @param[in]     _in_run   as for d_test_ending_check.
 * @param[in]     _held     whether it held.
 * @param[in]     _text     its text.
 * @param[in]     _message  what was found; may be `NULL`.
 * @param[in]     _file     its file.
 * @param[in]     _line     its line.
 * @return `_held`.
 */
static
bool
d_internal_test_ending_record(
    struct dj_test_suite* _suite,
    bool                  _in_run,
    bool                  _held,
    const char*           _text,
    const char*           _message,
    const char*           _file,
    int                   _line
)
{
    return (_in_run) ? d_test_suite_require_msg(_held,
                                                _text,
                                                _message,
                                                _file,
                                                _line)
                     : d_test_suite_check_msg(_suite,
                                              _held,
                                              _text,
                                              _message,
                                              _file,
                                              _line);
}
#endif  // a child, or unchecked endings that fail

#if !defined(_WIN32)
/**
 * @brief Waits for an ending check's child: what it said on the pipe, its
 *        end, and its output, kept for d_test_ending_output.
 *
 * @return 'R' when it said its expression returned, 'T' when it threw, or
 *         0; the child's status is kept for d_internal_test_ending_judge.
 */
static
char
d_internal_test_ending_wait(void)
{
    char    said   = 0;
    ssize_t got    = 0;
    int     status = 0;

    dj_internal_test_ending.forked = false;

    // whether it said how its expression went, until it closes its end
    while ( ( (got = read(dj_internal_test_ending.said,
                          &said,
                          1u)) < 0 ) &&
            (errno == EINTR) )
    {
    }

    (void)close(dj_internal_test_ending.said);

    // its end, waited for through signals
    while ( (waitpid((pid_t)dj_internal_test_ending.child,
                     &status,
                     0) < 0) &&
            (errno == EINTR) )
    {
    }

    dj_internal_test_ending.status = status;

    // its output, kept for d_test_ending_output
    free(dj_internal_test_ending.out_text);
    free(dj_internal_test_ending.err_text);
    dj_internal_test_ending.out_text =
        d_internal_test_capture_read(dj_internal_test_ending.out,
                                     &dj_internal_test_ending.out_length);
    dj_internal_test_ending.err_text =
        d_internal_test_capture_read(dj_internal_test_ending.err,
                                     &dj_internal_test_ending.err_length);
    (void)fclose(dj_internal_test_ending.out);
    (void)fclose(dj_internal_test_ending.err);
    dj_internal_test_ending.out = NULL;
    dj_internal_test_ending.err = NULL;

    return (got == 1) ? said : (char)0;
}

/**
 * @brief Judges how an ending check's child ended against how it should
 *        have, and says how it did.
 *
 * @param[in]  _said     what the child said: 'R', 'T' or 0.
 * @param[in]  _how      D_TEST_ENDS_EXIT or D_TEST_ENDS_SIGNAL.
 * @param[in]  _value    the code or signal, or D_TEST_ENDS_ANY.
 * @param[out] _message  receives how it ended.
 * @param[in]  _size     its size.
 * @return `true` when it ended as asked.
 */
static
bool
d_internal_test_ending_judge(
    char   _said,
    int    _how,
    int    _value,
    char*  _message,
    size_t _size
)
{
    const int status = dj_internal_test_ending.status;
    bool      held   = false;

    // its expression returned or threw, so it ended neither way asked
    if ( (_said == 'R') ||
         (_said == 'T') )
    {
        (void)snprintf(_message,
                       _size,
                       (_said == 'R') ? "it returned"
                                      : "it threw an exception");
    }
    else if (WIFEXITED(status))
    {
        held = ( (_how == D_TEST_ENDS_EXIT) &&
                 ( (_value == D_TEST_ENDS_ANY) ||
                   (WEXITSTATUS(status) == _value) ) );
        (void)snprintf(_message,
                       _size,
                       "it exited with %d",
                       WEXITSTATUS(status));
    }
    else if (WIFSIGNALED(status))
    {
        held = ( (_how == D_TEST_ENDS_SIGNAL) &&
                 ( (_value == D_TEST_ENDS_ANY) ||
                   (WTERMSIG(status) == _value) ) );
        (void)snprintf(_message,
                       _size,
                       "it ended with signal %d",
                       WTERMSIG(status));
    }
    else
    {
        (void)snprintf(_message,
                       _size,
                       "it ended in a way it could not be told");
    }

    return held;
}
#endif  // !_WIN32

/*
d_test_ending_check
  With no child, the check was not run: a note, or a failure, as
D_CFG_TEST_ENDINGS_UNCHECKED says.
*/
bool
d_test_ending_check(
    struct dj_test_suite* _suite,
    bool                  _in_run,
    int                   _how,
    int                   _value,
    const char*           _expr,
    const char*           _file,
    int                   _line
)
{
    char text[1024] = {0};

    d_internal_test_ending_text(text,
                                sizeof(text),
                                _how,
                                _value,
                                _expr);

    // no child: not checked
    if (!dj_internal_test_ending.forked)
    {
#if (D_INTERNAL_TEST_SUITE_ENDINGS_UNCHECKED == 0)
        (void)( (_in_run)
                    ? d_test_suite_note_current("not checked: %s (no child "
                                                "process to run it in)",
                                                text)
                    : d_test_suite_note(_suite,
                                        "not checked: %s (no child "
                                        "process to run it in)",
                                        text) );

        return true;
#else
        return d_internal_test_ending_record(_suite,
                                             _in_run,
                                             false,
                                             text,
                                             "not checked: no child process "
                                             "to run it in",
                                             _file,
                                             _line);
#endif  // D_INTERNAL_TEST_SUITE_ENDINGS_UNCHECKED == 0
    }

#if defined(_WIN32)
    // no child is made here, so none is judged
    (void)_file;
    (void)_line;

    return false;
#else
    char       message[128] = {0};
    const char said         = d_internal_test_ending_wait();
    const bool held         = d_internal_test_ending_judge(said,
                                                           _how,
                                                           _value,
                                                           message,
                                                           sizeof(message));

    return d_internal_test_ending_record(_suite,
                                         _in_run,
                                         held,
                                         text,
                                         (held) ? NULL : message,
                                         _file,
                                         _line);
#endif  // _WIN32
}

/*
d_test_ending_output
  The last check's child's output, kept until the next check; before any, or
where it could not be read, no text.
*/
struct dj_test_text
d_test_ending_output(
    int _stream
)
{
    const char* const text   = (_stream == D_TEST_STDERR)
                                   ? dj_internal_test_ending.err_text
                                   : dj_internal_test_ending.out_text;
    const size_t      length = (_stream == D_TEST_STDERR)
                                   ? dj_internal_test_ending.err_length
                                   : dj_internal_test_ending.out_length;

    return (text) ? d_test_text_buffer(text,
                                       length)
                  : d_test_text_cstr(NULL);
}


//==============================================================================
// 11. LEAKS
//==============================================================================

#if (D_INTERNAL_TEST_SUITE_HAS_LSAN != 0)
    // dj_internal_test_leak_spent
    //   variable: LeakSanitizer found a leak in this process, so it finds the
    // same one in every check after: those are not judged.
    static bool dj_internal_test_leak_spent = false;
#endif  // D_INTERNAL_TEST_SUITE_HAS_LSAN

/*
d_test_leak_checker
  memcheck first: a program under valgrind may be built with a sanitizer's
weak name too, and valgrind's count is the finer.
*/
int
d_test_leak_checker(void)
{
#if D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
    // under valgrind
    if (RUNNING_ON_VALGRIND)
    {
        return D_TEST_LEAK_VALGRIND;
    }
#endif  // D_INTERNAL_TEST_SUITE_HAS_MEMCHECK

#if (D_INTERNAL_TEST_SUITE_HAS_LSAN == 1)
    // linked with the sanitizer
    if (__lsan_do_recoverable_leak_check)
    {
        return D_TEST_LEAK_LSAN;
    }
#elif (D_INTERNAL_TEST_SUITE_HAS_LSAN == 2)
    return D_TEST_LEAK_LSAN;
#endif  // D_INTERNAL_TEST_SUITE_HAS_LSAN

    return D_TEST_LEAK_NONE;
}

#if D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
/**
 * @brief memcheck's count of bytes leaked, definitely or possibly, after a
 *        leak check of the given kind.
 *
 * @param[in]  _added   `true` for a check that reports what is new since
 *                      the last; `false` for a quiet one, that reports
 *                      nothing.
 * @param[out] _blocks  receives the blocks; may be `NULL`.
 * @return the bytes.
 */
static
size_t
d_internal_test_leak_count(
    bool    _added,
    size_t* _blocks
)
{
    unsigned long leaked     = 0ul;
    unsigned long dubious    = 0ul;
    unsigned long reachable  = 0ul;
    unsigned long suppressed = 0ul;

    // a check, reporting what is new or nothing, then its sums
    if (_added)
    {
        VALGRIND_DO_ADDED_LEAK_CHECK;
    }
    else
    {
        VALGRIND_DO_QUICK_LEAK_CHECK;
    }

    // the blocks first, while the bytes are kept for the return
    if (_blocks)
    {
        VALGRIND_COUNT_LEAK_BLOCKS(leaked,
                                   dubious,
                                   reachable,
                                   suppressed);
        *_blocks = (size_t)(leaked + dubious);
    }

    VALGRIND_COUNT_LEAKS(leaked,
                         dubious,
                         reachable,
                         suppressed);
    (void)reachable;
    (void)suppressed;

    return (size_t)(leaked + dubious);
}
#endif  // D_INTERNAL_TEST_SUITE_HAS_MEMCHECK

/*
d_test_leak_mark
  A quiet check, so the mark reports nothing.
*/
size_t
d_test_leak_mark(void)
{
#if D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
    // memcheck's count so far
    if (d_test_leak_checker() == D_TEST_LEAK_VALGRIND)
    {
        return d_internal_test_leak_count(false,
                                          NULL);
    }
#endif  // D_INTERNAL_TEST_SUITE_HAS_MEMCHECK

    return 0u;
}

/*
d_test_leak_found
  memcheck says how many bytes more than the mark; LeakSanitizer whether any,
and prints its own report to stderr.
*/
bool
d_test_leak_found(
    size_t _mark,
    char*  _message,
    size_t _size
)
{
    const int checker = d_test_leak_checker();

    // nothing said yet
    if ( (_message) &&
         (_size > 0u) )
    {
        _message[0] = '\0';
    }

#if D_INTERNAL_TEST_SUITE_HAS_MEMCHECK
    // memcheck: bytes past the mark
    if (checker == D_TEST_LEAK_VALGRIND)
    {
        size_t       blocks = 0u;
        const size_t bytes  = d_internal_test_leak_count(true,
                                                         &blocks);

        // as many as at the mark, or fewer: none of this test's
        if (bytes <= _mark)
        {
            return false;
        }

        // what it leaked
        if (_message)
        {
            (void)snprintf(_message,
                           _size,
                           "it leaked %lu bytes (memcheck's report is above; "
                           "%lu blocks are lost in all)",
                           (unsigned long)(bytes - _mark),
                           (unsigned long)blocks);
        }

        return true;
    }
#endif  // D_INTERNAL_TEST_SUITE_HAS_MEMCHECK

#if (D_INTERNAL_TEST_SUITE_HAS_LSAN != 0)
    // LeakSanitizer: any, until the first
    if ( (checker == D_TEST_LEAK_LSAN)   &&
         (!dj_internal_test_leak_spent)  &&
         (__lsan_do_recoverable_leak_check() != 0) )
    {
        dj_internal_test_leak_spent = true;

        // what it found, and what it cannot find after
        if (_message)
        {
            (void)snprintf(_message,
                           _size,
                           "it leaked memory (LeakSanitizer's report is "
                           "above); the tests after it in this process are "
                           "not checked");
        }

        return true;
    }
#endif  // D_INTERNAL_TEST_SUITE_HAS_LSAN

    (void)checker;
    (void)_mark;

    return false;
}


//==============================================================================
// 12. SELECTION AND ORDER
//==============================================================================

/**
 * @brief Whether a glob matches the whole of a text: '*' any run of
 *        characters, '?' any one, and every other character itself.
 *
 * @param[in] _glob    the glob.
 * @param[in] _length  its length; it need not end at a NUL.
 * @param[in] _text    the text.
 * @return `true` when it matches.
 *
 * One backtrack point, the last '*', is enough: a later '*' can match
 * anything an earlier one gave up.
 */
static
bool
d_internal_test_glob(
    const char* _glob,
    size_t      _length,
    const char* _text
)
{
    size_t      g        = 0;
    const char* t        = _text;
    size_t      star     = (size_t)-1;
    const char* star_hit = NULL;

    // each character of the text
    while (*t != '\0')
    {
        if ( (g < _length)         &&
             ( (_glob[g] == '?') ||
               (_glob[g] == *t) )  &&
             (_glob[g] != '*') )
        {
            g++;
            t++;
        }
        else if ( (g < _length) &&
                  (_glob[g] == '*') )
        {
            star     = g++;
            star_hit = t;
        }
        else if (star != (size_t)-1)
        {
            // the last '*' takes one more character
            g = star + 1;
            t = ++star_hit;
        }
        else
        {
            return false;
        }
    }

    // what is left of the glob can only be stars
    while ( (g < _length) &&
            (_glob[g] == '*') )
    {
        g++;
    }

    return (g == _length);
}

/**
 * @brief Whether one pattern of a filter matches a path: a glob over the
 *        whole path when it holds '*' or '?', else a part of it.
 *
 * @param[in] _pattern  the pattern.
 * @param[in] _length   its length; it ends at a comma or a NUL.
 * @param[in] _path     the path.
 * @return `true` when it matches.
 */
static
bool
d_internal_test_pattern_matches(
    const char* _pattern,
    size_t      _length,
    const char* _path
)
{
    // a glob, over the whole path
    if ( (memchr(_pattern,
                 '*',
                 _length)) ||
         (memchr(_pattern,
                 '?',
                 _length)) )
    {
        return d_internal_test_glob(_pattern,
                                    _length,
                                    _path);
    }

    // a part of the path, wherever it is
    for (const char* p = _path; *p != '\0'; p++)
    {
        if (strncmp(p,
                    _pattern,
                    _length) == 0)
        {
            return true;
        }
    }

    return false;
}

/*
d_test_selects
  An empty pattern, between two commas or after a lone '-', picks and leaves
out nothing, so "a,,b" is "a,b". Without a picking pattern every test not
left out is picked.
*/
bool
d_test_selects(
    const char* _filter,
    const char* _path
)
{
    return d_test_selects_tagged(_filter,
                                 _path,
                                 NULL);
}

/*
d_test_selects_tagged
  A pattern `tag:NAME` matches a test with the tag; any other is a part of
the path, or a glob, as d_test_selects reads it.
*/
bool
d_test_selects_tagged(
    const char* _filter,
    const char* _path,
    const char* _tags
)
{
    const char* const path    = (_path) ? _path : "";
    bool              picking = false;  // a pattern that picks
    bool              picked  = false;  // one of them matched

    // no filter picks every test
    if ( (!_filter) ||
         (_filter[0] == '\0') )
    {
        return true;
    }

    // each pattern, to the next comma
    for (const char* at = _filter; ; )
    {
        const char* const end     = strchr(at,
                                           ',');
        const size_t      length  = (end) ? (size_t)(end - at) : strlen(at);
        const bool        leaving = ( (length != 0) &&
                                      (at[0] == '-') );
        const char* const pattern = (leaving) ? (at + 1) : at;
        const size_t      size    = (leaving) ? (length - 1) : length;

        // an empty pattern says nothing
        if (size != 0)
        {
            const bool is_tag  = ( (size > 4u) &&
                                   (strncmp(pattern,
                                            "tag:",
                                            4u) == 0) );
            const bool matches = (is_tag)
                                     ? d_test_has_tag(_tags,
                                                      pattern + 4,
                                                      size - 4u)
                                     : d_internal_test_pattern_matches(
                                           pattern,
                                           size,
                                           path);

            // a pattern that leaves out is the last word
            if ( (leaving) &&
                 (matches) )
            {
                return false;
            }

            if (!leaving)
            {
                picking = true;
                picked  = ( (picked) ||
                            (matches) );
            }
        }

        // the last pattern
        if (!end)
        {
            break;
        }

        at = end + 1;
    }

    return ( (!picking) ||
             (picked) );
}

/**
 * @brief The next number of a shuffled order: mulberry32, a 32-bit mixer
 *        whose every state gives the next.
 *
 * @param[in,out] _state  the state.
 * @return the number.
 */
static
uint32_t
d_internal_test_order_next(
    uint32_t* _state
)
{
    uint32_t z = (*_state += 0x6D2B79F5u);

    z = (z ^ (z >> 15)) * (z | 1u);
    z ^= z + ((z ^ (z >> 7)) * (z | 61u));

    return (z ^ (z >> 14));
}

/*
d_test_order
  The state is the seed mixed with the scope's FNV-1a hash, and the order a
Fisher-Yates shuffle from the end, so a scope's order is the same in both
faces and whatever else the run holds. The modulo's bias, under 1 in 2^25 for
the counts a block holds, does not matter to a test order.
*/
void
d_test_order(
    size_t*     _order,
    size_t      _count,
    uint32_t    _seed,
    const char* _scope
)
{
    uint32_t state = 2166136261u;

    // parameter validation
    if (!_order)
    {
        return;
    }

    // as written, first
    for (size_t i = 0; i < _count; i++)
    {
        _order[i] = i;
    }

    // no seed, no shuffle
    if (_seed == 0u)
    {
        return;
    }

    // the scope's hash, then the seed
    for (const char* c = (_scope) ? _scope : ""; *c != '\0'; c++)
    {
        state = (state ^ (uint32_t)(unsigned char)*c) * 16777619u;
    }

    state ^= _seed;

    // each place from the end takes one of those before it, itself included
    for (size_t i = _count; i > 1; i--)
    {
        const size_t j    = (size_t)(d_internal_test_order_next(&state) %
                                     (uint32_t)i);
        const size_t kept = _order[i - 1];

        _order[i - 1] = _order[j];
        _order[j]     = kept;
    }

    return;
}

/*
d_test_seed
  From the clock's nanoseconds, mixed, so two runs a moment apart differ; kept
under 100000 so the seed is short enough to read and type.
*/
uint32_t
d_test_seed(
    uint32_t _seed
)
{
    uint64_t now   = 0;
    uint32_t state = 0;

    // the options' own seed
    if (_seed != 0u)
    {
        return _seed;
    }

    now   = d_clock_ns();
    state = (uint32_t)(now ^ (now >> 32));

    return (d_internal_test_order_next(&state) % 99999u) + 1u;
}


//==============================================================================
// 13. MEMORY BETWEEN RUNS
//==============================================================================

// D_INTERNAL_TEST_STATE_HEADER
//   constant: a state file's first line, which names its format's version.
#define D_INTERNAL_TEST_STATE_HEADER  "djinterp-test-state 2"

// D_INTERNAL_TEST_STATE_HEADER_1
//   constant: the first version's line, which a file may still begin with:
// the same, without the word "flaky".
#define D_INTERNAL_TEST_STATE_HEADER_1  "djinterp-test-state 1"

// dj_internal_test_state_entry
//   struct: one test's line: its result and time as the file held them, and
// as the run leaves them.
struct dj_internal_test_state_entry
{
    char*  path;    // module/block/test; owned
    int    was;     // D_TEST_STATE_*, as read; NONE for a new test
    double was_ns;  // its time, as read
    int    now;     // as the run leaves it
    double now_ns;  // and its time
    bool   told;    // the run gave it a result
};

// dj_test_state
//   struct: the tests' lines, sorted by path, so the tests beneath a path
// sit together.
struct dj_test_state
{
    char*                                path;      // the file; owned
    struct dj_internal_test_state_entry* entries;
    size_t                               count;
    size_t                               capacity;
    size_t                               failures;  // as read
    bool                                 lost;      // a result not kept
};

/**
 * @brief Where a path's line is, or would go, in a state's sorted lines.
 *
 * @param[in]  _state  the state.
 * @param[in]  _path   the path.
 * @param[out] _found  `true` when the line is there.
 * @return the line's place, or the place it would take.
 */
static
size_t
d_internal_test_state_find(
    const struct dj_test_state* _state,
    const char*                 _path,
    bool*                       _found
)
{
    size_t low  = 0;
    size_t high = _state->count;

    // the first line not before the path
    while (low < high)
    {
        const size_t mid = low + ((high - low) / 2u);

        if (strcmp(_state->entries[mid].path,
                   _path) < 0)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    *_found = ( (low < _state->count) &&
                (strcmp(_state->entries[low].path,
                        _path) == 0) );

    return low;
}

/**
 * @brief Puts a new line in a state at its place, with no result yet.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _at     its place (d_internal_test_state_find).
 * @param[in]     _path   its path, which the state takes and frees.
 * @return the line, or `NULL` when there was no memory, the path freed.
 */
static
struct dj_internal_test_state_entry*
d_internal_test_state_insert(
    struct dj_test_state* _state,
    size_t                _at,
    char*                 _path
)
{
    struct dj_internal_test_state_entry* entry = NULL;

    // room for one more
    if (_state->count == _state->capacity)
    {
        const size_t                         capacity =
            (_state->capacity != 0u) ? (_state->capacity * 2u) : 64u;
        struct dj_internal_test_state_entry* entries  =
            (struct dj_internal_test_state_entry*)realloc(
                _state->entries,
                capacity * sizeof(*entries));

        if (!entries)
        {
            free(_path);

            return NULL;
        }

        _state->entries  = entries;
        _state->capacity = capacity;
    }

    memmove(&_state->entries[_at + 1u],
            &_state->entries[_at],
            (_state->count - _at) * sizeof(*entry));
    _state->count++;
    entry         = &_state->entries[_at];
    entry->path   = _path;
    entry->was    = D_TEST_STATE_NONE;
    entry->was_ns = 0.0;
    entry->now    = D_TEST_STATE_NONE;
    entry->now_ns = 0.0;
    entry->told   = false;

    return entry;
}

/**
 * @brief A result's word in a state file.
 *
 * @param[in] _result  D_TEST_STATE_*.
 * @return "passed", "failed", "skipped" or "flaky"; `NULL` for none.
 */
static
const char*
d_internal_test_state_word(
    int _result
)
{
    return (_result == D_TEST_STATE_PASSED)  ? "passed"
         : (_result == D_TEST_STATE_FAILED)  ? "failed"
         : (_result == D_TEST_STATE_SKIPPED) ? "skipped"
         : (_result == D_TEST_STATE_FLAKY)   ? "flaky"
                                             : NULL;
}

/**
 * @brief A state file's path, unescaped: "\\" a backslash, "\n" a line
 *        feed and "\r" a return.
 *
 * @warning Allocates: the caller frees the result.
 *
 * @param[in] _at   the path's first byte.
 * @param[in] _end  past its last.
 * @return the path, or `NULL` when there was no memory.
 */
static
char*
d_internal_test_state_unescape(
    const char* _at,
    const char* _end
)
{
    char* const path = (char*)malloc((size_t)(_end - _at) + 1u);
    size_t      n    = 0;

    if (!path)
    {
        return NULL;
    }

    // each byte, a backslash and the one after it as one
    for (const char* at = _at; at < _end; at++)
    {
        if ( (*at == '\\') &&
             (at + 1 < _end) )
        {
            at++;
            path[n++] = (*at == 'n') ? '\n'
                      : (*at == 'r') ? '\r'
                                     : *at;
        }
        else
        {
            path[n++] = *at;
        }
    }

    path[n] = '\0';

    return path;
}

/**
 * @brief Reads a state file's line: its result, its time and its path,
 *        unescaped, into the state.
 *
 * @param[in,out] _state   the state.
 * @param[in]     _line    the line, its line break gone.
 * @param[in]     _length  its length.
 * @return `false` for a line that is not a state file's, or no memory.
 */
static
bool
d_internal_test_state_line(
    struct dj_test_state* _state,
    const char*           _line,
    size_t                _length
)
{
    static const char* const words[4] =
    {
        "passed",
        "failed",
        "skipped",
        "flaky"
    };
    const char* const        end      = _line + _length;
    const char*              at       = _line;
    int                      result   = D_TEST_STATE_NONE;
    double                   ns       = 0.0;

    // the result's word, and a space
    for (int i = 0; i < 4; i++)
    {
        const size_t length = strlen(words[i]);

        if ( (_length > length)     &&
             (memcmp(_line,
                     words[i],
                     length) == 0)  &&
             (_line[length] == ' ') )
        {
            result = i + 1;
            at     = _line + length + 1u;
        }
    }

    if (result == D_TEST_STATE_NONE)
    {
        return false;
    }

    // the time's digits, and a space
    if ( (at >= end)  ||
         (*at < '0')  ||
         (*at > '9') )
    {
        return false;
    }

    while ( (at < end)    &&
            (*at >= '0')  &&
            (*at <= '9') )
    {
        ns = (ns * 10.0) + (double)(*at - '0');
        at++;
    }

    if ( (at >= end)   ||
         (*at != ' ')  ||
         (at + 1 >= end) )
    {
        return false;
    }

    char* const path = d_internal_test_state_unescape(at + 1,
                                                      end);

    if (!path)
    {
        return false;
    }

    bool                                 found = false;
    const size_t                         place = d_internal_test_state_find(
                                                     _state,
                                                     path,
                                                     &found);
    struct dj_internal_test_state_entry* entry =
        (found) ? &_state->entries[place]
                : d_internal_test_state_insert(_state,
                                               place,
                                               path);

    // a line given twice: the last holds
    if (found)
    {
        free(path);
        _state->failures -= (entry->was == D_TEST_STATE_FAILED) ? 1u : 0u;
    }

    if (!entry)
    {
        return false;
    }

    entry->was        = result;
    entry->was_ns     = ns;
    entry->now        = result;
    entry->now_ns     = ns;
    _state->failures += (result == D_TEST_STATE_FAILED) ? 1u : 0u;

    return true;
}

/**
 * @brief Reads a whole file into memory, a NUL after it.
 *
 * @param[in]  _file    the file, open for reading.
 * @param[out] _length  receives its length.
 * @return the bytes, which the caller frees, or `NULL` when they could not
 *         be read or kept.
 */
static
char*
d_internal_test_state_slurp(
    FILE*   _file,
    size_t* _length
)
{
    size_t capacity = 4096u;
    size_t length   = 0u;
    char*  text     = (char*)malloc(capacity);

    // each piece, until the end or an error
    while (text)
    {
        const size_t got = fread(text + length,
                                 1u,
                                 capacity - length - 1u,
                                 _file);

        length += got;

        if (length + 1u < capacity)
        {
            break;
        }

        char* const grown = (char*)realloc(text,
                                           capacity * 2u);

        if (!grown)
        {
            free(text);

            return NULL;
        }

        text      = grown;
        capacity *= 2u;
    }

    if ( (!text) ||
         (ferror(_file)) )
    {
        free(text);

        return NULL;
    }

    text[length] = '\0';
    *_length     = length;

    return text;
}

/**
 * @brief Reads a state file's text into a state: its first line, then a
 *        test a line.
 *
 * @param[in,out] _state   the state, empty.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length; 0 for an empty file, which holds no
 *                         test.
 * @return `false` when the text is not a state file this version reads.
 */
static
bool
d_internal_test_state_parse(
    struct dj_test_state* _state,
    const char*           _text,
    size_t                _length
)
{
    const char* const end   = _text + _length;
    const char*       line  = _text;
    bool              first = true;

    // each line, a CR before its LF dropped; an empty one is skipped
    while (line < end)
    {
        const char* const feed   = (const char*)memchr(line,
                                                       '\n',
                                                       (size_t)(end - line));
        const char* const stop   = (feed) ? feed : end;
        size_t            length = (size_t)(stop - line);

        if ( (length != 0u) &&
             (line[length - 1u] == '\r') )
        {
            length--;
        }

        if (first)
        {
            const bool now  = ( (length ==
                                    strlen(D_INTERNAL_TEST_STATE_HEADER)) &&
                                (memcmp(line,
                                        D_INTERNAL_TEST_STATE_HEADER,
                                        length) == 0) );
            const bool once = ( (length ==
                                    strlen(D_INTERNAL_TEST_STATE_HEADER_1)) &&
                                (memcmp(line,
                                        D_INTERNAL_TEST_STATE_HEADER_1,
                                        length) == 0) );

            // the format's name and version, exactly: this one, or the first
            if ( (!now) &&
                 (!once) )
            {
                return false;
            }

            first = false;
        }
        else if ( (length != 0u) &&
                  (!d_internal_test_state_line(_state,
                                               line,
                                               length)) )
        {
            return false;
        }

        line = (feed) ? (feed + 1) : end;
    }

    return true;
}

/*
d_test_state_load
  A file that does not exist is a new state, as an empty one is: the run
writes it when it ends.
*/
struct dj_test_state*
d_test_state_load(
    const char* _path
)
{
    struct dj_test_state* state  = NULL;
    FILE*                 file   = NULL;
    char*                 text   = NULL;
    size_t                length = 0u;
    bool                  good   = true;

    // parameter validation
    if ( (!_path) ||
         (_path[0] == '\0') )
    {
        return NULL;
    }

    state = (struct dj_test_state*)calloc(1u,
                                          sizeof(*state));

    if (!state)
    {
        return NULL;
    }

    state->path = d_internal_test_suite_junit_copy(_path);
    errno       = 0;
    file        = (state->path) ? d_internal_test_suite_fopen(_path,
                                                              "rb")
                                : NULL;

    // no file yet is a new state; any other failure leaves the file alone
    if (!file)
    {
        good = ( (state->path) &&
                 (errno == ENOENT) );
    }
    else
    {
        text = d_internal_test_state_slurp(file,
                                           &length);
        fclose(file);
        good = ( (text) &&
                 (d_internal_test_state_parse(state,
                                              text,
                                              length)) );
        free(text);
    }

    if (!good)
    {
        d_test_state_free(state);

        return NULL;
    }

    return state;
}

/**
 * @brief Writes a path as a state file's line ends it: a backslash as two,
 *        a line feed as "\n" and a return as "\r".
 *
 * @param[in] _file  the file.
 * @param[in] _path  the path.
 */
static
void
d_internal_test_state_put_path(
    FILE*       _file,
    const char* _path
)
{
    for (const char* c = _path; *c != '\0'; c++)
    {
        if (*c == '\\')
        {
            fputs("\\\\",
                  _file);
        }
        else if (*c == '\n')
        {
            fputs("\\n",
                  _file);
        }
        else if (*c == '\r')
        {
            fputs("\\r",
                  _file);
        }
        else
        {
            fputc(*c,
                  _file);
        }
    }

    fputc('\n',
          _file);

    return;
}

/*
d_test_state_save
  The lines go out sorted by path, as they are kept. A file beside the state
file takes them, then replaces it (d_file_rename, atomic within a
filesystem); a write that fails removes it and leaves the state file as it
was.
*/
bool
d_test_state_save(
    const struct dj_test_state* _state
)
{
    // parameter validation
    if ( (!_state) ||
         (!_state->path) )
    {
        return false;
    }

    const size_t length = strlen(_state->path);
    char* const  temp   = (char*)malloc(length + 5u);
    FILE*        file   = NULL;
    bool         good   = false;

    if (!temp)
    {
        return false;
    }

    memcpy(temp,
           _state->path,
           length);
    memcpy(temp + length,
           ".tmp",
           5u);
    file = d_internal_test_suite_fopen(temp,
                                       "wb");

    // each test with a result, after the format's line
    if (file)
    {
        fputs(D_INTERNAL_TEST_STATE_HEADER "\n",
              file);

        for (size_t i = 0; i < _state->count; i++)
        {
            const struct dj_internal_test_state_entry* const entry =
                &_state->entries[i];
            const char* const                                word  =
                d_internal_test_state_word(entry->now);

            if (word)
            {
                fprintf(file,
                        "%s %.0f ",
                        word,
                        (entry->now_ns > 0.0) ? entry->now_ns : 0.0);
                d_internal_test_state_put_path(file,
                                               entry->path);
            }
        }

        good = (!ferror(file));
        good = ( (fclose(file) == 0) &&
                 (good) );
        good = ( (good) &&
                 (d_file_rename(temp,
                                _state->path,
                                1) == 0) );

        // a file half written, or not moved, goes
        if (!good)
        {
            (void)d_file_remove(temp);
        }
    }

    free(temp);

    return ( (good) &&
             (!_state->lost) );
}

/*
d_test_state_free
  The file is left as it is.
*/
void
d_test_state_free(
    struct dj_test_state* _state
)
{
    if (!_state)
    {
        return;
    }

    for (size_t i = 0; i < _state->count; i++)
    {
        free(_state->entries[i].path);
    }

    free(_state->entries);
    free(_state->path);
    free(_state);

    return;
}

/*
d_test_state_record
  A test new to the state takes a line, which a first read never had; one
that had failed in the run keeps its failure, as a repeated run's test does
that failed in any run. A line that cannot be kept marks the state, which
then says on saving that it could not keep everything.
*/
void
d_test_state_record(
    struct dj_test_state* _state,
    const char*           _path,
    int                   _result,
    double                _elapsed_ns
)
{
    // parameter validation
    if ( (!_state)  ||
         (!_path)   ||
         (!d_internal_test_state_word(_result)) )
    {
        return;
    }

    bool                                 found = false;
    const size_t                         place = d_internal_test_state_find(
                                                     _state,
                                                     _path,
                                                     &found);
    struct dj_internal_test_state_entry* entry =
        (found) ? &_state->entries[place]
                : d_internal_test_state_insert(
                      _state,
                      place,
                      d_internal_test_suite_junit_copy(_path));

    // no memory for a new line
    if ( (!entry) ||
         (!entry->path) )
    {
        if ( (entry) &&
             (!entry->path) )
        {
            memmove(&_state->entries[place],
                    &_state->entries[place + 1u],
                    (_state->count - place - 1u) * sizeof(*entry));
            _state->count--;
        }

        _state->lost = true;

        return;
    }

    // a failure in the run holds, and flakiness against a pass or a skip
    if ( (!entry->told) ||
         ( (entry->now != D_TEST_STATE_FAILED) &&
           ( (entry->now != D_TEST_STATE_FLAKY) ||
             (_result == D_TEST_STATE_FAILED) ) ) )
    {
        entry->now = _result;
    }

    // an untimed test keeps the time it had
    if (_elapsed_ns > 0.0)
    {
        entry->now_ns = _elapsed_ns;
    }

    entry->told = true;

    return;
}

/*
d_test_state_last
  The line as it was read; a line the run added has none.
*/
int
d_test_state_last(
    const struct dj_test_state* _state,
    const char*                 _path,
    double*                     _elapsed_ns
)
{
    bool found = false;

    if (_elapsed_ns)
    {
        *_elapsed_ns = 0.0;
    }

    // parameter validation
    if ( (!_state) ||
         (!_path) )
    {
        return D_TEST_STATE_NONE;
    }

    const size_t place = d_internal_test_state_find(_state,
                                                    _path,
                                                    &found);

    if (!found)
    {
        return D_TEST_STATE_NONE;
    }

    if (_elapsed_ns)
    {
        *_elapsed_ns = _state->entries[place].was_ns;
    }

    return _state->entries[place].was;
}

/*
d_test_state_failed_at
  The tests beneath a path sit after it, sorted, from the first line not
before it: each line from there that starts with the path, followed by
nothing or by '/', is the path's own or beneath it.
*/
bool
d_test_state_failed_at(
    const struct dj_test_state* _state,
    const char*                 _path
)
{
    bool found = false;

    // parameter validation
    if ( (!_state)  ||
         (!_path)   ||
         (_state->failures == 0u) )
    {
        return false;
    }

    const size_t length = strlen(_path);

    // each line starting with the path
    for (size_t i = d_internal_test_state_find(_state,
                                               _path,
                                               &found);
         ( (i < _state->count) &&
           (strncmp(_state->entries[i].path,
                    _path,
                    length) == 0) );
         i++)
    {
        const char next = _state->entries[i].path[length];

        if ( ( (next == '\0') ||
               (next == '/') ) &&
             (_state->entries[i].was == D_TEST_STATE_FAILED) )
        {
            return true;
        }
    }

    return false;
}

/*
d_test_state_failures
  As read: the run's own results do not change it.
*/
size_t
d_test_state_failures(
    const struct dj_test_state* _state
)
{
    return (_state) ? _state->failures : 0u;
}

/*
d_test_state_listen
  A test's result is the streams': skipped, failed (a failed check, or none
at all) or passed. A test the run stopped before is told as skipped, "not
run", and keeps its line.
*/
int
d_test_state_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    struct dj_test_state* const                  state =
        (struct dj_test_state*)_context;
    const struct dj_test_suite_event_node* const node  =
        (_payload) ? (const struct dj_test_suite_event_node*)_payload->context
                   : NULL;

    // a test's end, which it reached
    if ( (!state)                                   ||
         (!node)                                    ||
         (_payload->kind != D_TEST_EVENT_TEST_END)  ||
         (node->not_run) )
    {
        return D_TEST_VERDICT_PASS;
    }

    const char* const module = (node->module) ? node->module : "";
    const char* const block  = (node->block) ? node->block : "";
    const char* const name   = (node->name) ? node->name : "";
    const size_t      length = strlen(module) + strlen(block) +
                               strlen(name) + 3u;
    char* const       path   = (char*)malloc(length);

    // no memory: the result is lost, and the state says so
    if (!path)
    {
        state->lost = true;

        return D_TEST_VERDICT_PASS;
    }

    (void)snprintf(path,
                   length,
                   "%s/%s/%s",
                   module,
                   block,
                   name);
    d_test_state_record(state,
                        path,
                        (node->skipped) ? D_TEST_STATE_SKIPPED
                        : ( (node->checks_failed != 0u) ||
                            (node->checks == 0u) ) ? D_TEST_STATE_FAILED
                        : (node->outcome == D_TEST_OUTCOME_FLAKY)
                                                   ? D_TEST_STATE_FLAKY
                                                   : D_TEST_STATE_PASSED,
                        node->elapsed_ns);
    free(path);

    return D_TEST_VERDICT_PASS;
}

/*
d_test_suite_remember
  The state's listener is the suite's own, as the JUnit report's is, so a
quiet run keeps its results too.
*/
bool
d_test_suite_remember(
    struct dj_test_suite* _suite,
    struct dj_test_state* _state
)
{
    // parameter validation; one state a suite
    if ( (!_suite)  ||
         (!_state)  ||
         (_suite->state) )
    {
        return false;
    }

    const size_t on = d_test_suite_on(_suite,
                                      D_TEST_EVENT_TEST_END,
                                      d_test_state_listen,
                                      _state);

    // no listeners to bind it by
    if (on == 0u)
    {
        return false;
    }

    _suite->listeners[on - 1u].own = true;
    _suite->state                  = _state;

    return true;
}


//==============================================================================
// 14. REGISTERED TESTS
//==============================================================================

// dj_internal_test_handed
//   variable: the records constructors handed over, the last first.
static struct dj_test_registration* dj_internal_test_handed = NULL;

/*
d_test_register
  A record handed over twice is found on the list and left; the list is
walked once a record, before main, which is cheap beside the run.
*/
void
d_test_register(
    struct dj_test_registration* _record
)
{
    // parameter validation
    if (!_record)
    {
        return;
    }

    // a record handed over already
    for (const struct dj_test_registration* r = dj_internal_test_handed;
         r != NULL;
         r = r->next)
    {
        if (r == _record)
        {
            return;
        }
    }

    _record->next           = dj_internal_test_handed;
    dj_internal_test_handed = _record;

    return;
}

/*
d_test_registered_module
  "D_TEST_MODULE" is the stringized macro's own name: the file defined none.
*/
char*
d_test_registered_module(
    const char* _module,
    const char* _program,
    char*       _out,
    size_t      _size
)
{
    const char* text   = (_module) ? _module : "";
    size_t      length = strlen(text);

    // parameter validation
    if ( (!_out) ||
         (_size == 0u) )
    {
        return _out;
    }

    // none defined: the program's
    if ( (strcmp(text,
                 "D_TEST_MODULE") == 0) &&
         (_program) )
    {
        text   = _program;
        length = strlen(text);
    }
    // a module written in quotes loses them
    else if ( (length >= 2u)    &&
              (text[0] == '"')  &&
              (text[length - 1u] == '"') )
    {
        text   += 1;
        length -= 2u;
    }

    if (length >= _size)
    {
        length = _size - 1u;
    }

    memcpy(_out,
           text,
           length);
    _out[length] = '\0';

    return _out;
}

/*
d_test_program_name
  Both kinds of separator are folders' ends, so a Windows path reads the
same on any platform; a leading dot is not an extension.
*/
char*
d_test_program_name(
    const char* _argv0,
    char*       _out,
    size_t      _size
)
{
    const char* base   = (_argv0) ? _argv0 : "";
    size_t      length = 0u;

    // parameter validation
    if ( (!_out) ||
         (_size == 0u) )
    {
        return _out;
    }

    // after the last folder
    for (const char* c = base; *c != '\0'; c++)
    {
        if ( (*c == '/') ||
             (*c == '\\') )
        {
            base = c + 1;
        }
    }

    length = strlen(base);

    // before the extension
    for (size_t i = length; i > 1u; i--)
    {
        if (base[i - 1u] == '.')
        {
            length = i - 1u;

            break;
        }
    }

    // nothing left: a name of its own
    if (length == 0u)
    {
        base   = "tests";
        length = 5u;
    }

    if (length >= _size)
    {
        length = _size - 1u;
    }

    memcpy(_out,
           base,
           length);
    _out[length] = '\0';

    return _out;
}

// dj_internal_test_sorted
//   struct: a record with the module it runs in, for the sort.
struct dj_internal_test_sorted
{
    struct dj_test_registration* record;
    char                         module[128];
};

/**
 * @brief A file's name, its folders dropped.
 *
 * @param[in] _path  the path; may be `NULL`.
 * @return its name.
 */
static
const char*
d_internal_test_file_base(
    const char* _path
)
{
    const char* base = (_path) ? _path : "";

    for (const char* c = base; *c != '\0'; c++)
    {
        if ( (*c == '/') ||
             (*c == '\\') )
        {
            base = c + 1;
        }
    }

    return base;
}

/**
 * @brief The run's order of two records: module, block, file's name, file's
 *        path, line, then name.
 *
 * @param[in] _a  one, a dj_internal_test_sorted.
 * @param[in] _b  the other.
 * @return below, at or above 0, as qsort reads it.
 */
static
int
d_internal_test_sorted_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_test_sorted* const a =
        (const struct dj_internal_test_sorted*)_a;
    const struct dj_internal_test_sorted* const b =
        (const struct dj_internal_test_sorted*)_b;
    int                                         order = strcmp(a->module,
                                                               b->module);

    // each key in turn, while they tie
    if (order == 0)
    {
        order = strcmp((a->record->block) ? a->record->block : "",
                       (b->record->block) ? b->record->block : "");
    }

    if (order == 0)
    {
        order = strcmp(d_internal_test_file_base(a->record->file),
                       d_internal_test_file_base(b->record->file));
    }

    if (order == 0)
    {
        order = strcmp((a->record->file) ? a->record->file : "",
                       (b->record->file) ? b->record->file : "");
    }

    if (order == 0)
    {
        order = (a->record->line > b->record->line) -
                (a->record->line < b->record->line);
    }

    if (order == 0)
    {
        order = strcmp((a->record->name) ? a->record->name : "",
                       (b->record->name) ? b->record->name : "");
    }

    return order;
}

/*
d_test_registered
  The section's pointers come first, then the list's; sorted, a record
there twice is kept once.
*/
struct dj_test_registration**
d_test_registered(
    struct dj_test_registration* const* _begin,
    struct dj_test_registration* const* _end,
    const char*                         _program,
    size_t*                             _count
)
{
    size_t                          total  = 0u;
    size_t                          kept   = 0u;
    struct dj_internal_test_sorted* sorted = NULL;
    struct dj_test_registration**   out    = NULL;

    if (_count)
    {
        *_count = 0u;
    }

    // how many there are
    for (struct dj_test_registration* const* p = _begin;
         ( (_begin) && (_end) && (p < _end) );
         p++)
    {
        total += (*p != NULL) ? 1u : 0u;
    }

    for (const struct dj_test_registration* r = dj_internal_test_handed;
         r != NULL;
         r = r->next)
    {
        total++;
    }

    if (total == 0u)
    {
        return NULL;
    }

    sorted = (struct dj_internal_test_sorted*)malloc(total * sizeof(*sorted));
    out    = (struct dj_test_registration**)malloc(total * sizeof(*out));

    // no memory: none
    if ( (!sorted) ||
         (!out) )
    {
        free(sorted);
        free(out);

        return NULL;
    }

    // each with its module, then in the run's order
    for (struct dj_test_registration* const* p = _begin;
         ( (_begin) && (_end) && (p < _end) );
         p++)
    {
        if (*p)
        {
            sorted[kept++].record = *p;
        }
    }

    for (struct dj_test_registration* r = dj_internal_test_handed;
         r != NULL;
         r = r->next)
    {
        sorted[kept++].record = r;
    }

    for (size_t i = 0u; i < kept; i++)
    {
        (void)d_test_registered_module(sorted[i].record->module,
                                       _program,
                                       sorted[i].module,
                                       sizeof(sorted[i].module));
    }

    qsort(sorted,
          kept,
          sizeof(*sorted),
          d_internal_test_sorted_compare);
    total = 0u;

    for (size_t i = 0u; i < kept; i++)
    {
        if ( (total == 0u) ||
             (out[total - 1u] != sorted[i].record) )
        {
            out[total++] = sorted[i].record;
        }
    }

    free(sorted);

    if (_count)
    {
        *_count = total;
    }

    return out;
}

// dj_internal_test_tree
//   struct: the spec trees made from a run's records, and what they point
// into, freed together.
struct dj_internal_test_tree
{
    struct dj_test_module_spec*        modules;
    const struct dj_test_module_spec** pointers;
    struct dj_test_block_spec*         blocks;
    struct dj_test_case_spec*          cases;
    char*                              names;     // each module's, 128 a
                                                  // module
    size_t                             count;     // modules
};

/**
 * @brief Frees a tree's parts.
 *
 * @param[in,out] _tree  the tree.
 */
static
void
d_internal_test_tree_free(
    struct dj_internal_test_tree* _tree
)
{
    free(_tree->modules);
    free(_tree->pointers);
    free(_tree->blocks);
    free(_tree->cases);
    free(_tree->names);

    return;
}

/**
 * @brief Makes the module and block specs sorted records run as: a module
 *        a module name, a block a block name within it, a row a record.
 *
 * @warning Allocates: free with d_internal_test_tree_free.
 *
 * @param[out] _tree     the tree.
 * @param[in]  _records  the records, sorted (d_test_registered).
 * @param[in]  _count    how many.
 * @param[in]  _program  the program's name.
 * @return `false` when there was no memory.
 */
static
bool
d_internal_test_tree_make(
    struct dj_internal_test_tree*             _tree,
    struct dj_test_registration* const*       _records,
    size_t                                    _count,
    const char*                               _program
)
{
    char   module[128] = {0};
    size_t m           = 0u;
    size_t b           = 0u;

    memset(_tree,
           0,
           sizeof(*_tree));

    if (_count == 0u)
    {
        return true;
    }

    // as many modules and blocks as records, at most
    _tree->modules  = (struct dj_test_module_spec*)calloc(
                          _count,
                          sizeof(*_tree->modules));
    _tree->pointers = (const struct dj_test_module_spec**)calloc(
                          _count,
                          sizeof(*_tree->pointers));
    _tree->blocks   = (struct dj_test_block_spec*)calloc(
                          _count,
                          sizeof(*_tree->blocks));
    _tree->cases    = (struct dj_test_case_spec*)calloc(
                          _count,
                          sizeof(*_tree->cases));
    _tree->names    = (char*)calloc(_count,
                                    128u);

    if ( (!_tree->modules) || (!_tree->pointers) || (!_tree->blocks) ||
         (!_tree->cases)   || (!_tree->names) )
    {
        d_internal_test_tree_free(_tree);

        return false;
    }

    // each record a row; a new module or block where the name changes
    for (size_t i = 0u; i < _count; i++)
    {
        const struct dj_test_registration* const r = _records[i];

        (void)d_test_registered_module(r->module,
                                       _program,
                                       module,
                                       sizeof(module));

        if ( (m == 0u) ||
             (strcmp(_tree->modules[m - 1u].name,
                     module) != 0) )
        {
            char* const name = _tree->names + (m * 128u);

            memcpy(name,
                   module,
                   strlen(module) + 1u);
            _tree->modules[m].name       = name;
            _tree->modules[m].descriptor = name;
            _tree->modules[m].blocks     = &_tree->blocks[b];
            _tree->pointers[m]           = &_tree->modules[m];
            m++;
            b++;
            _tree->blocks[b - 1u].name       = r->block;
            _tree->blocks[b - 1u].descriptor = r->block;
            _tree->blocks[b - 1u].tests      = &_tree->cases[i];
            _tree->modules[m - 1u].count     = 1u;
        }
        else if (strcmp(_tree->blocks[b - 1u].name,
                        r->block) != 0)
        {
            _tree->blocks[b].name       = r->block;
            _tree->blocks[b].descriptor = r->block;
            _tree->blocks[b].tests      = &_tree->cases[i];
            b++;
            _tree->modules[m - 1u].count++;
        }

        _tree->cases[i].name       = r->name;
        _tree->cases[i].descriptor = r->descriptor;
        _tree->cases[i].fn         = r->fn;
        _tree->cases[i].timeout_ms = r->timeout_ms;
        _tree->cases[i].tags       = r->tags;
        _tree->cases[i].each       = r->each;
        _tree->blocks[b - 1u].count++;
    }

    _tree->count = m;

    return true;
}

/*
d_test_run_registered
  The program's name titles the run and names the modules of files that
define none.
*/
int
d_test_run_registered(
    int                                 _argc,
    char**                              _argv,
    struct dj_test_registration* const* _begin,
    struct dj_test_registration* const* _end
)
{
    char                          program[128] = {0};
    size_t                        count        = 0u;
    struct dj_internal_test_tree  tree         = {0};
    struct dj_test_registration** records      = NULL;
    int                           code         = 0;

    (void)d_test_program_name( ( (_argc > 0) && (_argv) ) ? _argv[0] : NULL,
                              program,
                              sizeof(program));
    records = d_test_registered(_begin,
                                _end,
                                program,
                                &count);

    // nothing registered, and why where the build says so
    if (count == 0u)
    {
        fprintf(stderr,
                "note: no test is registered%s\n",
                (D_INTERNAL_TEST_SUITE_REGISTER == 0)
                    ? " (D_CFG_TEST_REGISTER 0 registers none)"
                    : "");
    }

    if (!d_internal_test_tree_make(&tree,
                                   records,
                                   count,
                                   program))
    {
        free(records);
        fprintf(stderr,
                "fatal: could not make the registered tests' specs\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    code = d_test_run_modules(_argc,
                              _argv,
                              program,
                              tree.pointers,
                              tree.count);
    d_internal_test_tree_free(&tree);
    free(records);

    return code;
}


//==============================================================================
// 15. COMPARISONS
//==============================================================================

// D_INTERNAL_TEST_CUT_MARK
//   constant: what stands for the text a cut leaves out, at either end.
#define D_INTERNAL_TEST_CUT_MARK  "..."

/**
 * @brief Whether a kind of value is text, whose two sides are always shown
 *        and lined up.
 *
 * @param[in] _kind  D_TEST_VALUE_*.
 * @return `true` for a string, bytes or C++'s text.
 */
static
bool
d_internal_test_value_is_text(
    int _kind
)
{
    return ( (_kind == D_TEST_VALUE_STR)  ||
             (_kind == D_TEST_VALUE_MEM)  ||
             (_kind == D_TEST_VALUE_TEXT) );
}

/**
 * @brief Where two texts first differ.
 *
 * @param[in] _a  a text.
 * @param[in] _b  another; `NULL` differs at once.
 * @return the index of the first byte that differs, or the shorter's
 *         length.
 */
static
size_t
d_internal_test_values_differ(
    const char* _a,
    const char* _b
)
{
    size_t at = 0u;

    // one side alone differs from the start
    if ( (!_a) ||
         (!_b) )
    {
        return 0u;
    }

    while ( (_a[at] != '\0') &&
            (_a[at] == _b[at]) )
    {
        at++;
    }

    return at;
}

/**
 * @brief The part of a text a cut keeps: from `_start`, at most `_width`
 *        bytes, the marks of a cut counted, and never a UTF-8 sequence
 *        split.
 *
 * @param[in]  _text    the text.
 * @param[in]  _start   where the kept part begins.
 * @param[in]  _width   the most it may be, marks included; at least 12.
 * @param[out] _out     where to write it; may be `NULL` to measure.
 * @return its length.
 */
static
size_t
d_internal_test_values_piece(
    const char* _text,
    size_t      _start,
    size_t      _width,
    char*       _out
)
{
    const size_t length = strlen(_text);
    const size_t mark   = sizeof(D_INTERNAL_TEST_CUT_MARK) - 1u;
    size_t       start  = (_start < length) ? _start : length;
    size_t       room   = 0u;
    size_t       end    = 0u;
    size_t       at     = 0u;

    // the whole text fits
    if (length <= _width)
    {
        if (_out)
        {
            memcpy(_out,
                   _text,
                   length);
        }

        return length;
    }

    // a start inside a UTF-8 sequence moves back to its first byte
    while ( (start > 0u) &&
            ((((unsigned char)_text[start]) & 0xC0u) == 0x80u) )
    {
        start--;
    }

    room = _width - ( (start > 0u) ? mark : 0u );
    end  = ( (length - start) <= room ) ? length
                                        : (start + room - mark);

    // an end inside a UTF-8 sequence moves back too
    while ( (end > start)   &&
            (end < length)  &&
            ((((unsigned char)_text[end]) & 0xC0u) == 0x80u) )
    {
        end--;
    }

    if (_out)
    {
        if (start > 0u)
        {
            memcpy(_out,
                   D_INTERNAL_TEST_CUT_MARK,
                   mark);
            at += mark;
        }

        memcpy(_out + at,
               _text + start,
               end - start);
        at += end - start;

        if (end < length)
        {
            memcpy(_out + at,
                   D_INTERNAL_TEST_CUT_MARK,
                   mark);
        }
    }

    return ( (start > 0u) ? mark : 0u ) + (end - start) +
           ( (end < length) ? mark : 0u );
}

/**
 * @brief Writes a value, cut or whole, and its NUL, where a copy keeps it.
 *
 * @param[out] _at     where.
 * @param[in]  _text   the value.
 * @param[in]  _start  where a cut begins.
 * @param[in]  _width  the cut's width; 0 for the value whole.
 * @param[in]  _size   the bytes it takes, NUL included.
 * @return `_at`.
 */
static
char*
d_internal_test_values_place(
    char*       _at,
    const char* _text,
    size_t      _start,
    size_t      _width,
    size_t      _size
)
{
    // cut, or whole
    if (_width != 0u)
    {
        (void)d_internal_test_values_piece(_text,
                                           _start,
                                           _width,
                                           _at);
    }
    else
    {
        memcpy(_at,
               _text,
               _size - 1u);
    }

    _at[_size - 1u] = '\0';

    return _at;
}

/*
d_internal_test_values_copy
  One block holds the struct and its four texts, so one free releases it. A
cut starts a third of the width before the first difference, the same on
both sides, so the two line up beneath each other.
*/
static
struct dj_test_check_values*
d_internal_test_values_copy(
    const struct dj_test_check_values* _values,
    size_t                             _width
)
{
    const char* const left   = (_values->left) ? _values->left : "";
    const char* const right  = _values->right;
    const size_t      width  = ( (_width != 0u) &&
                                 (_width < 12u) ) ? 12u : _width;
    const size_t      differ = d_internal_test_values_differ(left,
                                                             right);
    const size_t      start  = (differ > (width / 3u)) ? differ - (width / 3u)
                                                       : 0u;
    size_t            sizes[4] = { 0u, 0u, 0u, 0u };
    size_t            total    = sizeof(struct dj_test_check_values);

    // each text's length, a value's as cut
    sizes[0] = (_values->left_text) ? strlen(_values->left_text) + 1u : 0u;
    sizes[1] = (_values->right_text) ? strlen(_values->right_text) + 1u : 0u;
    sizes[2] = ( (width != 0u) ? d_internal_test_values_piece(left,
                                                              start,
                                                              width,
                                                              NULL)
                               : strlen(left) ) + 1u;
    sizes[3] = (!right) ? 0u
             : ( (width != 0u) ? d_internal_test_values_piece(right,
                                                              start,
                                                              width,
                                                              NULL)
                               : strlen(right) ) + 1u;

    for (size_t i = 0u; i < 4u; i++)
    {
        total += sizes[i];
    }

    struct dj_test_check_values* const copy =
        (struct dj_test_check_values*)malloc(total);

    // no memory: the check goes on without its values
    if (!copy)
    {
        return NULL;
    }

    char* at = (char*)(copy + 1);

    copy->op         = _values->op;
    copy->kind       = _values->kind;
    copy->left_text  = NULL;
    copy->right_text = NULL;
    copy->right      = NULL;

    // the sides as written, whole
    if (sizes[0])
    {
        memcpy(at,
               _values->left_text,
               sizes[0]);
        copy->left_text = at;
        at             += sizes[0];
    }

    if (sizes[1])
    {
        memcpy(at,
               _values->right_text,
               sizes[1]);
        copy->right_text = at;
        at              += sizes[1];
    }

    // the values, cut
    copy->left = d_internal_test_values_place(at,
                                              left,
                                              start,
                                              width,
                                              sizes[2]);
    at        += sizes[2];

    if (right)
    {
        copy->right = d_internal_test_values_place(at,
                                                   right,
                                                   start,
                                                   width,
                                                   sizes[3]);
    }

    return copy;
}

/*
d_internal_test_values_lines
  A side whose value reads as it is written is a literal, and its line says
nothing the check's text does not; a text's two sides are shown whatever
they are, so the caret beneath them has both to point between.
*/
static
char*
d_internal_test_values_lines(
    const struct dj_test_check_values* _values,
    const char*                        _indent
)
{
    struct dj_test_suite_writer out = { NULL, 0, 0, false };
    const bool  is_text   = d_internal_test_value_is_text(_values->kind);
    const char* labels[2] = { (_values->left_text) ? _values->left_text
                                                   : "left",
                              (_values->right_text) ? _values->right_text
                                                    : "right" };
    const char* sides[2]  = { (_values->left) ? _values->left : "",
                              _values->right };
    bool        shown[2]  = { false, false };
    size_t      width     = 0u;

    // which sides say something
    for (size_t i = 0u; i < 2u; i++)
    {
        shown[i] = ( (sides[i] != NULL) &&
                     ( (is_text) ||
                       (strcmp(sides[i],
                               labels[i]) != 0) ) );

        if ( (shown[i]) &&
             (strlen(labels[i]) > width) )
        {
            width = strlen(labels[i]);
        }
    }

    // each shown side, its label padded to the longer
    for (size_t i = 0u; i < 2u; i++)
    {
        if (!shown[i])
        {
            continue;
        }

        d_internal_test_suite_puts(&out,
                                   _indent);
        d_internal_test_suite_puts(&out,
                                   labels[i]);
        d_internal_test_suite_puts(&out,
                                   ":");

        for (size_t pad = strlen(labels[i]); pad < width; pad++)
        {
            d_internal_test_suite_puts(&out,
                                       " ");
        }

        d_internal_test_suite_puts(&out,
                                   " ");
        d_internal_test_suite_puts(&out,
                                   sides[i]);
        d_internal_test_suite_puts(&out,
                                   "\n");
    }

    // a caret beneath the first place two texts differ
    if ( (is_text)   &&
         (shown[0])  &&
         (shown[1])  &&
         (strcmp(sides[0],
                 sides[1]) != 0) )
    {
        const size_t differ = d_internal_test_values_differ(sides[0],
                                                            sides[1]);

        d_internal_test_suite_puts(&out,
                                   _indent);

        for (size_t pad = 0u; pad < (width + 2u + differ); pad++)
        {
            d_internal_test_suite_puts(&out,
                                       " ");
        }

        d_internal_test_suite_puts(&out,
                                   "^\n");
    }

    // nothing to say is an empty text, not a lost one
    if ( (!out.failed) &&
         (!out.text) )
    {
        out.text = (char*)calloc(1u,
                                 1u);
    }

    if (out.failed)
    {
        free(out.text);

        return NULL;
    }

    return out.text;
}

/**
 * @brief Puts one byte on a text being written as snprintf writes.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _byte    the byte.
 */
static
void
d_internal_test_value_put(
    char*   _buffer,
    size_t  _size,
    size_t* _at,
    char    _byte
)
{
    // room for it and the NUL
    if ( (_buffer) &&
         ((*_at + 1u) < _size) )
    {
        _buffer[*_at] = _byte;
    }

    (*_at)++;

    return;
}

/**
 * @brief Puts a text on a text being written as snprintf writes.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _text    the text.
 */
static
void
d_internal_test_value_puts(
    char*       _buffer,
    size_t      _size,
    size_t*     _at,
    const char* _text
)
{
    for (const char* c = _text; *c != '\0'; c++)
    {
        d_internal_test_value_put(_buffer,
                                  _size,
                                  _at,
                                  *c);
    }

    return;
}

/**
 * @brief Puts an unsigned number in a base on a text being written.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _value   the number.
 * @param[in]     _base    10 or 16.
 */
static
void
d_internal_test_value_number(
    char*                _buffer,
    size_t               _size,
    size_t*              _at,
    D_INTERNAL_TEST_UINT _value,
    unsigned             _base
)
{
    char   digits[72] = {0};
    size_t count      = 0u;

    // the digits, last first
    do
    {
        digits[count++] = "0123456789abcdef"[_value % _base];
        _value         /= _base;
    } while ( (_value != 0u) &&
              (count < sizeof(digits)) );

    while (count > 0u)
    {
        d_internal_test_value_put(_buffer,
                                  _size,
                                  _at,
                                  digits[--count]);
    }

    return;
}

/**
 * @brief Puts a string quoted, with C's escapes, on a text being written.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _string  the string.
 */
static
void
d_internal_test_value_string(
    char*       _buffer,
    size_t      _size,
    size_t*     _at,
    const char* _string
)
{
    d_internal_test_value_put(_buffer,
                              _size,
                              _at,
                              '"');

    for (const unsigned char* c = (const unsigned char*)_string;
         *c != '\0';
         c++)
    {
        const char* escape = (*c == '"')  ? "\\\""
                           : (*c == '\\') ? "\\\\"
                           : (*c == '\n') ? "\\n"
                           : (*c == '\r') ? "\\r"
                           : (*c == '\t') ? "\\t"
                           : NULL;

        // an escape of its own, a control byte in hexadecimal, or the byte
        if (escape)
        {
            d_internal_test_value_puts(_buffer,
                                       _size,
                                       _at,
                                       escape);
        }
        else if ( (*c < 0x20u) ||
                  (*c == 0x7Fu) )
        {
            d_internal_test_value_puts(_buffer,
                                       _size,
                                       _at,
                                       "\\x");
            d_internal_test_value_put(_buffer,
                                      _size,
                                      _at,
                                      "0123456789abcdef"[*c >> 4]);
            d_internal_test_value_put(_buffer,
                                      _size,
                                      _at,
                                      "0123456789abcdef"[*c & 15u]);
        }
        else
        {
            d_internal_test_value_put(_buffer,
                                      _size,
                                      _at,
                                      (char)*c);
        }
    }

    d_internal_test_value_put(_buffer,
                              _size,
                              _at,
                              '"');

    return;
}

/**
 * @brief Puts bytes in hexadecimal, two digits each, spaced, on a text
 *        being written.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _count   how many.
 */
static
void
d_internal_test_value_bytes(
    char*                _buffer,
    size_t               _size,
    size_t*              _at,
    const unsigned char* _bytes,
    size_t               _count
)
{
    for (size_t i = 0u; i < _count; i++)
    {
        // a space between two bytes
        if (i > 0u)
        {
            d_internal_test_value_put(_buffer,
                                      _size,
                                      _at,
                                      ' ');
        }

        d_internal_test_value_put(_buffer,
                                  _size,
                                  _at,
                                  "0123456789abcdef"[_bytes[i] >> 4]);
        d_internal_test_value_put(_buffer,
                                  _size,
                                  _at,
                                  "0123456789abcdef"[_bytes[i] & 15u]);
    }

    return;
}

/**
 * @brief Puts a number on a text being written: a signed one in decimal, an
 *        unsigned one too, and above 255 in hexadecimal as well; a double by
 *        the fewest digits, up to 17, that strtod reads back as it.
 *
 * @param[out]    _buffer  the text; may be `NULL` when `_size` is 0.
 * @param[in]     _size    its bytes, NUL included.
 * @param[in,out] _at      the length so far, written or not.
 * @param[in]     _value   an _INT, _UINT, _SIZE or _DBL operand.
 *
 * A NaN or an infinity is as %g writes it, which no count of digits reads
 * back.
 */
static
void
d_internal_test_value_numeric(
    char*                         _buffer,
    size_t                        _size,
    size_t*                       _at,
    const struct dj_test_operand* _value
)
{
    char                 number[64] = {0};
    D_INTERNAL_TEST_UINT magnitude  = _value->as.u;

    // a double, by its fewest digits
    if (_value->kind == D_TEST_VALUE_DBL)
    {
        for (int digits = 1; digits <= 17; digits++)
        {
            (void)snprintf(number,
                           sizeof(number),
                           "%.*g",
                           digits,
                           _value->as.d);

            if ( (_value->as.d != _value->as.d) ||
                 (strtod(number,
                         NULL) == _value->as.d) )
            {
                break;
            }
        }

        d_internal_test_value_puts(_buffer,
                                   _size,
                                   _at,
                                   number);

        return;
    }

    // a negative number's magnitude, the most negative's too
    if (_value->kind == D_TEST_VALUE_INT)
    {
        magnitude = (D_INTERNAL_TEST_UINT)_value->as.i;

        if (_value->as.i < 0)
        {
            d_internal_test_value_put(_buffer,
                                      _size,
                                      _at,
                                      '-');
            magnitude = (D_INTERNAL_TEST_UINT)0u - magnitude;
        }
    }

    d_internal_test_value_number(_buffer,
                                 _size,
                                 _at,
                                 magnitude,
                                 10u);

    // above a byte, an unsigned number's bits read better in hexadecimal
    if ( (_value->kind != D_TEST_VALUE_INT) &&
         (magnitude > 255u) )
    {
        d_internal_test_value_puts(_buffer,
                                   _size,
                                   _at,
                                   " (0x");
        d_internal_test_value_number(_buffer,
                                     _size,
                                     _at,
                                     magnitude,
                                     16u);
        d_internal_test_value_put(_buffer,
                                  _size,
                                  _at,
                                  ')');
    }

    return;
}

/*
d_test_value_text
  Each kind by its helper; NULL by name wherever a pointer may be one.
*/
int
d_test_value_text(
    const struct dj_test_operand* _value,
    char*                         _buffer,
    size_t                        _size
)
{
    char   pointer[64] = {0};
    size_t at          = 0u;

    // parameter validation
    if ( (!_value) ||
         ( (!_buffer) &&
           (_size != 0u) ) )
    {
        return -1;
    }

    switch (_value->kind)
    {
        case D_TEST_VALUE_INT:
        case D_TEST_VALUE_UINT:
        case D_TEST_VALUE_SIZE:
        case D_TEST_VALUE_DBL:
            d_internal_test_value_numeric(_buffer,
                                          _size,
                                          &at,
                                          _value);
            break;

        case D_TEST_VALUE_PTR:
            (void)snprintf(pointer,
                           sizeof(pointer),
                           "%p",
                           _value->as.p);
            d_internal_test_value_puts(_buffer,
                                       _size,
                                       &at,
                                       (_value->as.p) ? pointer : "NULL");
            break;

        case D_TEST_VALUE_STR:
            if (_value->as.s)
            {
                d_internal_test_value_string(_buffer,
                                             _size,
                                             &at,
                                             _value->as.s);
            }
            else
            {
                d_internal_test_value_puts(_buffer,
                                           _size,
                                           &at,
                                           "NULL");
            }

            break;

        case D_TEST_VALUE_BOOL:
            d_internal_test_value_puts(_buffer,
                                       _size,
                                       &at,
                                       (_value->as.b) ? "true" : "false");
            break;

        case D_TEST_VALUE_MEM:
            if (_value->as.p)
            {
                d_internal_test_value_bytes(
                    _buffer,
                    _size,
                    &at,
                    (const unsigned char*)_value->as.p,
                    _value->size);
            }
            else
            {
                d_internal_test_value_puts(_buffer,
                                           _size,
                                           &at,
                                           "NULL");
            }

            break;

        case D_TEST_VALUE_TEXT:
            d_internal_test_value_puts(_buffer,
                                       _size,
                                       &at,
                                       (_value->as.s) ? _value->as.s : "NULL");
            break;

        default:
            return -1;
    }

    // the NUL, where there is room
    if (_size != 0u)
    {
        _buffer[(at < _size) ? at : (_size - 1u)] = '\0';
    }

    return (int)at;
}

/**
 * @brief Shows a value by the suite's formatter, or d_test_value_text.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _suite  the suite whose options name a formatter, or `NULL`.
 * @param[in] _value  the value.
 * @return the text, or `NULL` for no memory.
 */
static
char*
d_internal_test_value_show(
    const struct dj_test_suite*   _suite,
    const struct dj_test_operand* _value
)
{
    const dj_test_format_fn format =
        (_suite) ? _suite->options.value_format : NULL;
    char  first[128] = {0};
    int   length     = -1;

    // the run's formatter first, then the default
    if (format)
    {
        length = format(_suite->options.value_context,
                        _value,
                        first,
                        sizeof(first));
    }

    if (length < 0)
    {
        length = d_test_value_text(_value,
                                   first,
                                   sizeof(first));
    }

    if (length < 0)
    {
        length = 0;
    }

    char* const text = (char*)malloc((size_t)length + 1u);

    // no memory: the check goes on without its values
    if (!text)
    {
        return NULL;
    }

    // it fit the first time
    if ((size_t)length < sizeof(first))
    {
        memcpy(text,
               first,
               (size_t)length + 1u);

        return text;
    }

    // again, with room for all of it
    if ( (!format) ||
         (format(_suite->options.value_context,
                 _value,
                 text,
                 (size_t)length + 1u) < 0) )
    {
        (void)d_test_value_text(_value,
                                text,
                                (size_t)length + 1u);
    }

    text[length] = '\0';

    return text;
}

/**
 * @brief Compares two values of one kind.
 *
 * @param[in] _left   the left side.
 * @param[in] _right  the right side.
 * @param[in] _op     D_TEST_OP_EQ to D_TEST_OP_GE.
 * @return whether `_left` stands in `_op` to `_right`.
 */
static
bool
d_internal_test_compare_values(
    const struct dj_test_operand* _left,
    const struct dj_test_operand* _right,
    int                           _op
)
{
    int order = 0;

    switch (_left->kind)
    {
        case D_TEST_VALUE_INT:
            order = (_left->as.i < _right->as.i) ? -1
                  : (_left->as.i > _right->as.i) ? 1
                  : 0;
            break;

        case D_TEST_VALUE_UINT:
        case D_TEST_VALUE_SIZE:
            order = (_left->as.u < _right->as.u) ? -1
                  : (_left->as.u > _right->as.u) ? 1
                  : 0;
            break;

        case D_TEST_VALUE_PTR:
        {
            // by address, as the numbers the pointers convert to
            const D_INTERNAL_TEST_UINT a = (D_INTERNAL_TEST_UINT)(size_t)
                                               _left->as.p;
            const D_INTERNAL_TEST_UINT b = (D_INTERNAL_TEST_UINT)(size_t)
                                               _right->as.p;

            order = (a < b) ? -1
                  : (a > b) ? 1
                  : 0;
            break;
        }

        case D_TEST_VALUE_STR:
        case D_TEST_VALUE_TEXT:
            // NULL before any string, and equal to another NULL
            if ( (!_left->as.s) ||
                 (!_right->as.s) )
            {
                order = (_left->as.s == _right->as.s) ? 0
                      : (!_left->as.s) ? -1
                      : 1;
            }
            else
            {
                order = strcmp(_left->as.s,
                               _right->as.s);
            }

            break;

        case D_TEST_VALUE_BOOL:
            order = (int)_left->as.b - (int)_right->as.b;
            break;

        case D_TEST_VALUE_DBL:
            // a NaN is unordered: only != holds
            if ( (_left->as.d != _left->as.d) ||
                 (_right->as.d != _right->as.d) )
            {
                return (_op == D_TEST_OP_NE);
            }

            order = (_left->as.d < _right->as.d) ? -1
                  : (_left->as.d > _right->as.d) ? 1
                  : 0;
            break;

        case D_TEST_VALUE_MEM:
            // no bytes are equal; NULL bytes before any
            if ( (_left->size == 0u) ||
                 (_left->as.p == _right->as.p) )
            {
                order = 0;
            }
            else if ( (!_left->as.p) ||
                      (!_right->as.p) )
            {
                order = (!_left->as.p) ? -1 : 1;
            }
            else
            {
                order = memcmp(_left->as.p,
                               _right->as.p,
                               _left->size);
            }

            break;

        default:
            return false;
    }

    return (_op == D_TEST_OP_EQ) ? (order == 0)
         : (_op == D_TEST_OP_NE) ? (order != 0)
         : (_op == D_TEST_OP_LT) ? (order < 0)
         : (_op == D_TEST_OP_LE) ? (order <= 0)
         : (_op == D_TEST_OP_GT) ? (order > 0)
         : (_op == D_TEST_OP_GE) ? (order >= 0)
         : false;
}

/*
d_test_op_text
  The operators in D_TEST_OP_* order.
*/
const char*
d_test_op_text(
    int _op
)
{
    static const char* const ops[6] = { "==", "!=", "<", "<=", ">", ">=" };

    return ( (_op >= D_TEST_OP_EQ) &&
             (_op <= D_TEST_OP_GE) ) ? ops[_op]
                                     : "";
}

/*
d_test_compare
  A passing check's values are shown only where they are kept: at --checks,
in a suite. Its text, "left OP right", is built on the stack when it fits.
*/
bool
d_test_compare(
    struct dj_test_suite*         _suite,
    int                           _op,
    const struct dj_test_operand* _left,
    const struct dj_test_operand* _right,
    const char*                   _left_text,
    const char*                   _right_text,
    const char*                   _file,
    int                           _line
)
{
    struct dj_test_suite* const suite  = d_internal_test_suite_which(_suite);
    const char* const           a      = (_left_text) ? _left_text : "left";
    const char* const           b      = (_right_text) ? _right_text
                                                       : "right";
    const char* const           op     = d_test_op_text(_op);
    char                        here[256] = {0};
    char*                       text      = here;
    bool                        result    = false;

    // parameter validation: two sides of one kind, an operator listed
    if ( (_left)                        &&
         (_right)                       &&
         (_left->kind == _right->kind)  &&
         (op[0] != '\0') )
    {
        result = d_internal_test_compare_values(_left,
                                                _right,
                                                _op);
    }

    // the check's text
    {
        const size_t length = strlen(a) + strlen(op) + strlen(b) + 3u;

        if (length > sizeof(here))
        {
            text = (char*)malloc(length);
        }

        if (text)
        {
            (void)snprintf(text,
                           length,
                           "%s %s %s",
                           a,
                           op,
                           b);
        }
    }

    // the values, where they will be kept or told
    if ( (_left)   &&
         (_right)  &&
         ( (!result) ||
           ( (suite) &&
             (suite->options.show == D_TEST_SUITE_SHOW_CHECKS) ) ) )
    {
        char* const left  = d_internal_test_value_show(suite,
                                                       _left);
        char* const right = d_internal_test_value_show(suite,
                                                       _right);
        const struct dj_test_check_values values =
        {
            _op,
            _left->kind,
            a,
            b,
            left,
            right
        };

        (void)d_internal_test_suite_count_values(
                  suite,
                  result,
                  (text) ? text : a,
                  NULL,
                  ( (left) && (right) ) ? &values : NULL,
                  _file,
                  _line);
        free(left);
        free(right);
    }
    else
    {
        (void)d_internal_test_suite_count(suite,
                                          result,
                                          (text) ? text : a,
                                          NULL,
                                          _file,
                                          _line);
    }

    if (text != here)
    {
        free(text);
    }

    return result;
}

/*
d_test_compare_int
  The sides as values of their kind; d_test_compare does the rest.
*/
bool
d_test_compare_int(
    struct dj_test_suite* _suite,
    int                   _op,
    D_INTERNAL_TEST_INT   _left,
    D_INTERNAL_TEST_INT   _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_INT;
    left.as.i   = _left;
    right.kind  = D_TEST_VALUE_INT;
    right.as.i  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_uint
  As d_test_compare_int.
*/
bool
d_test_compare_uint(
    struct dj_test_suite* _suite,
    int                   _op,
    D_INTERNAL_TEST_UINT  _left,
    D_INTERNAL_TEST_UINT  _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_UINT;
    left.as.u   = _left;
    right.kind  = D_TEST_VALUE_UINT;
    right.as.u  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_size
  As d_test_compare_int.
*/
bool
d_test_compare_size(
    struct dj_test_suite* _suite,
    int                   _op,
    size_t                _left,
    size_t                _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_SIZE;
    left.as.u   = (D_INTERNAL_TEST_UINT)_left;
    right.kind  = D_TEST_VALUE_SIZE;
    right.as.u  = (D_INTERNAL_TEST_UINT)_right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_ptr
  As d_test_compare_int.
*/
bool
d_test_compare_ptr(
    struct dj_test_suite* _suite,
    int                   _op,
    const void*           _left,
    const void*           _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_PTR;
    left.as.p   = _left;
    right.kind  = D_TEST_VALUE_PTR;
    right.as.p  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_str
  As d_test_compare_int.
*/
bool
d_test_compare_str(
    struct dj_test_suite* _suite,
    int                   _op,
    const char*           _left,
    const char*           _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_STR;
    left.as.s   = _left;
    right.kind  = D_TEST_VALUE_STR;
    right.as.s  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_bool
  As d_test_compare_int.
*/
bool
d_test_compare_bool(
    struct dj_test_suite* _suite,
    int                   _op,
    bool                  _left,
    bool                  _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_BOOL;
    left.as.b   = _left;
    right.kind  = D_TEST_VALUE_BOOL;
    right.as.b  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_dbl
  As d_test_compare_int.
*/
bool
d_test_compare_dbl(
    struct dj_test_suite* _suite,
    int                   _op,
    double                _left,
    double                _right,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_DBL;
    left.as.d   = _left;
    right.kind  = D_TEST_VALUE_DBL;
    right.as.d  = _right;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_compare_mem
  Both sides take the one size.
*/
bool
d_test_compare_mem(
    struct dj_test_suite* _suite,
    int                   _op,
    const void*           _left,
    const void*           _right,
    size_t                _size,
    const char*           _left_text,
    const char*           _right_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand left  = {0};
    struct dj_test_operand right = {0};

    left.kind   = D_TEST_VALUE_MEM;
    left.as.p   = _left;
    left.size   = _size;
    right.kind  = D_TEST_VALUE_MEM;
    right.as.p  = _right;
    right.size  = _size;

    return d_test_compare(_suite,
                          _op,
                          &left,
                          &right,
                          _left_text,
                          _right_text,
                          _file,
                          _line);
}

/*
d_test_suite_check_values
  A suite given, or the one being run, keeps the values cut to its width; a
sink, or stderr, takes them cut to the default.
*/
bool
d_test_suite_check_values(
    struct dj_test_suite*              _suite,
    bool                               _result,
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    return d_internal_test_suite_count_values(
               d_internal_test_suite_which(_suite),
               _result,
               (_text) ? _text : "",
               NULL,
               _values,
               _file,
               _line);
}

/*
d_test_suite_set_value_width_default
  Read by a check made with no suite; a width under 12 but not 0 is 12, so
the marks of a cut fit.
*/
size_t
d_test_suite_set_value_width_default(
    size_t _width
)
{
    const size_t was = dj_internal_test_suite_value_width;

    // the process's: refused to a worker thread's test beside others
    if (d_test_jobs_refuses("it sets a default of checks made with no suite"))
    {
        return was;
    }

    dj_internal_test_suite_value_width = ( (_width != 0u) &&
                                           (_width < 12u) ) ? 12u : _width;

    return was;
}

/*
d_test_suite_wants_values
  As d_test_compare decides for its own values.
*/
bool
d_test_suite_wants_values(
    struct dj_test_suite* _suite,
    bool                  _result
)
{
    const struct dj_test_suite* const suite =
        d_internal_test_suite_which(_suite);

    return ( (!_result) ||
             ( (suite) &&
               (suite->options.show == D_TEST_SUITE_SHOW_CHECKS) ) );
}

/*
d_test_values_lines
  The report's own lines, for a face or a listener that prints its own.
*/
char*
d_test_values_lines(
    const struct dj_test_check_values* _values,
    const char*                        _indent
)
{
    // parameter validation
    if (!_values)
    {
        return NULL;
    }

    return d_internal_test_values_lines(_values,
                                        (_indent) ? _indent : "");
}


//==============================================================================
// 16. THE ASSERTION KIT
//==============================================================================

/*
d_test_poll_start
  The clock is the monotonic one the run's times are read from.
*/
void
d_test_poll_start(
    struct dj_test_poll* _poll,
    unsigned long        _limit_ms
)
{
    // parameter validation
    if (!_poll)
    {
        return;
    }

    _poll->started_ns = d_clock_ns();
    _poll->limit_ms   = _limit_ms;
    _poll->tries      = 0u;

    return;
}

/*
d_test_poll_again
  The last wait is cut to the time left, so the last look falls at the
limit, not past it.
*/
bool
d_test_poll_again(
    struct dj_test_poll* _poll
)
{
    // parameter validation
    if (!_poll)
    {
        return false;
    }

    _poll->tries++;

    const uint64_t now     = d_clock_ns();
    const uint64_t elapsed = (now > _poll->started_ns)
                                 ? (now - _poll->started_ns) / 1000000u
                                 : 0u;

    // the time is out: no more looks
    if (elapsed >= (uint64_t)_poll->limit_ms)
    {
        return false;
    }

    const uint64_t left = (uint64_t)_poll->limit_ms - elapsed;

    (void)d_sleep_ms((unsigned long)
                         ( (left < (uint64_t)D_INTERNAL_TEST_SUITE_POLL_MS)
                               ? left
                               : (uint64_t)D_INTERNAL_TEST_SUITE_POLL_MS ));

    return true;
}

/*
d_test_poll_check
  The looks are the tries that failed, and the last one, which held.
*/
bool
d_test_poll_check(
    struct dj_test_suite*      _suite,
    const struct dj_test_poll* _poll,
    bool                       _held,
    const char*                _expr,
    const char*                _file,
    int                        _line
)
{
    char*         text        = NULL;
    char          message[96] = {0};
    const char*   expr        = (_expr) ? _expr : "";
    const size_t  length      = strlen(expr) + 40u;
    unsigned long limit       = (_poll) ? _poll->limit_ms : 0u;

    text = (char*)malloc(length);

    // the text, "EXPR, within N ms"; no memory, the expression alone
    if (text)
    {
        (void)snprintf(text,
                       length,
                       "%s, within %lu ms",
                       expr,
                       limit);
    }

    (void)snprintf(message,
                   sizeof(message),
                   "still false after %lu ms, looked %lu times",
                   limit,
                   (unsigned long)( (_poll) ? _poll->tries : 0u ));

    (void)d_internal_test_suite_count(d_internal_test_suite_which(_suite),
                                      _held,
                                      (text) ? text : expr,
                                      (_held) ? NULL : message,
                                      _file,
                                      _line);
    free(text);

    return _held;
}

/*
d_test_suite_plan
  A sink that takes plans takes it in place of a suite; one that does not
drops it, and the plan is not kept.
*/
bool
d_test_suite_plan(
    struct dj_test_suite* _suite,
    size_t                _count
)
{
    struct dj_test_suite* const suite = d_internal_test_suite_which(_suite);

    // no suite: the sink's, when it takes plans
    if (!suite)
    {
        if ( (dj_internal_test_suite_sink) &&
             (dj_internal_test_suite_sink->plan) )
        {
            dj_internal_test_suite_sink->plan(
                dj_internal_test_suite_sink->context,
                _count);

            return true;
        }

        return false;
    }

    // no test open to plan
    if (suite->open_test == D_INTERNAL_TEST_SUITE_NONE)
    {
        return false;
    }

    suite->nodes[suite->open_test].planned = true;
    suite->nodes[suite->open_test].plan    = _count;

    return true;
}

/*
d_test_changed_by
  The change is the second reading less the first, computed unsigned, so a
change past the type's range wraps as two's complement does rather than
overflowing.
*/
bool
d_test_changed_by(
    struct dj_test_suite* _suite,
    D_INTERNAL_TEST_INT   _before,
    D_INTERNAL_TEST_INT   _after,
    D_INTERNAL_TEST_INT   _by,
    const char*           _value_text,
    const char*           _by_text,
    const char*           _action_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand      side    = {0};
    char                        change[160] = {0};
    char                        by[40]      = {0};
    char                        start[40]   = {0};
    char                        end[40]     = {0};
    const char* const           value   = (_value_text) ? _value_text : "";
    const char* const           action  = (_action_text) ? _action_text : "";
    const size_t                length  = strlen(value) + strlen(action) +
                                          ( (_by_text) ? strlen(_by_text)
                                                       : 0u ) + 40u;
    char* const                 text    = (char*)malloc(length);
    const D_INTERNAL_TEST_INT   moved   = (D_INTERNAL_TEST_INT)(
                                              (D_INTERNAL_TEST_UINT)_after -
                                              (D_INTERNAL_TEST_UINT)_before);
    const bool                  result  = (moved == _by);

    // the text: "VALUE changes by BY over ACTION", or "is unchanged"
    if (text)
    {
        (void)snprintf(text,
                       length,
                       (_by_text) ? "%s changes by %s over %s"
                                  : "%s is unchanged over %s%s",
                       value,
                       (_by_text) ? _by_text : action,
                       (_by_text) ? action : "");
    }

    // the change, with both readings, and the change asked for
    side.kind = D_TEST_VALUE_INT;
    side.as.i = moved;
    (void)d_test_value_text(&side, change, 40u);
    side.as.i = _before;
    (void)d_test_value_text(&side, start, sizeof(start));
    side.as.i = _after;
    (void)d_test_value_text(&side, end, sizeof(end));
    side.as.i = _by;
    (void)d_test_value_text(&side, by, sizeof(by));
    (void)snprintf(change + strlen(change),
                   sizeof(change) - strlen(change),
                   ", from %s to %s",
                   start,
                   end);

    {
        const struct dj_test_check_values values =
        {
            D_TEST_OP_EQ,
            D_TEST_VALUE_INT,
            "change",
            (_by_text) ? _by_text : "0",
            change,
            by
        };

        (void)d_test_suite_check_values(_suite,
                                        result,
                                        (text) ? text : value,
                                        (d_test_suite_wants_values(_suite,
                                                                   result))
                                            ? &values
                                            : NULL,
                                        _file,
                                        _line);
    }

    free(text);

    return result;
}


//==============================================================================
// 17. MARKS AND TAGS
//==============================================================================

/**
 * @brief Marks the open test unresolved (test_fixture.h): skipped, its
 *        reason the fixture's, or failed, stopping the run with stop, as the
 *        options' hook_failure says of a hook; the first reason holds.
 *
 * @param[in,out] _suite   the suite, with a test open.
 * @param[in]     _reason  why; copied; may be `NULL`.
 * @return `true` when marked.
 */
static
bool
d_internal_test_suite_unresolve(
    struct dj_test_suite* _suite,
    const char*           _reason
)
{
    struct dj_test_suite_node* const test = &_suite->nodes[_suite->open_test];

    // the first reason holds
    if (test->unresolved)
    {
        return true;
    }

    char* const text = d_internal_test_suite_join(_suite,
                                                  "unresolved:",
                                                  (_reason)
                                                      ? _reason
                                                      : "a fixture");

    test->unresolved = true;

    // skipped, naming the fixture
    if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_SKIP)
    {
        test->skipped = true;
        free(test->skip_reason);
        test->skip_reason = text;

        return (text != NULL);
    }

    // failed with it, and with stop, the run ends
    (void)d_internal_test_suite_count(_suite,
                                      false,
                                      (text) ? text : "unresolved",
                                      NULL,
                                      NULL,
                                      0);
    free(text);

    if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_STOP)
    {
        _suite->stopped = true;
    }

    return true;
}

/**
 * @brief Hands a mark to the suite being run's open test, or to the sink.
 *
 * @param[in,out] _suite   the suite, or `NULL` for the one being run or the
 *                         sink installed.
 * @param[in]     _mark    D_TEST_MARK_*.
 * @param[in]     _reason  why; copied; may be `NULL`.
 * @return `true` when a test, or a sink, took it.
 */
static
bool
d_internal_test_suite_mark(
    struct dj_test_suite* _suite,
    int                   _mark,
    const char*           _reason
)
{
    struct dj_test_suite* const suite = d_internal_test_suite_which(_suite);
    struct dj_test_suite_node*  test  = NULL;
    char*                       text  = NULL;

    // no suite: the sink's, when it takes marks
    if (!suite)
    {
        if ( (dj_internal_test_suite_sink) &&
             (dj_internal_test_suite_sink->mark) )
        {
            dj_internal_test_suite_sink->mark(
                dj_internal_test_suite_sink->context,
                _mark,
                _reason);

            return true;
        }

        return false;
    }

    // no test open to mark
    if (suite->open_test == D_INTERNAL_TEST_SUITE_NONE)
    {
        return false;
    }

    test = &suite->nodes[suite->open_test];

    // unresolved: a fixture it asked for could not be up (test_fixture.h)
    if (_mark == D_TEST_MARK_UNRESOLVED)
    {
        return d_internal_test_suite_unresolve(suite,
                                               _reason);
    }

    // expected to fail: settled as the test ends
    if (_mark == D_TEST_MARK_XFAIL)
    {
        test->xfail = true;
        free(test->xfail_reason);
        test->xfail_reason = d_internal_test_suite_strdup(suite,
                                                          _reason);

        return true;
    }

    // not applying here: skipped now, its reason said so
    text = d_internal_test_suite_join(suite,
                                      "unsupported:",
                                      (_reason) ? _reason
                                                : "no reason given");
    test->unsupported = true;
    test->skipped     = true;
    free(test->skip_reason);
    test->skip_reason = text;

    return (text != NULL);
}

/*
d_test_suite_xfail
  A second mark replaces the first's reason.
*/
bool
d_test_suite_xfail(
    struct dj_test_suite* _suite,
    const char*           _reason
)
{
    return d_internal_test_suite_mark(_suite,
                                      D_TEST_MARK_XFAIL,
                                      _reason);
}

/*
d_test_suite_unsupported
  The test is skipped at once; it is counted apart when it ends.
*/
bool
d_test_suite_unsupported(
    struct dj_test_suite* _suite,
    const char*           _why
)
{
    return d_internal_test_suite_mark(_suite,
                                      D_TEST_MARK_UNSUPPORTED,
                                      _why);
}

/*
d_test_suite_tags
  The node's tags grow; a node opened later inherits them as they then are.
*/
bool
d_test_suite_tags(
    struct dj_test_suite* _suite,
    const char*           _tags
)
{
    struct dj_test_suite_node* node   = NULL;
    char*                      joined = NULL;

    // parameter validation; a node to tag
    if ( (!_suite)                                          ||
         (_suite->open_last == D_INTERNAL_TEST_SUITE_NONE)  ||
         (_suite->open_last >= _suite->node_count) )
    {
        return false;
    }

    // no tags is nothing to add
    if ( (!_tags) ||
         (_tags[0] == '\0') )
    {
        return true;
    }

    node   = &_suite->nodes[_suite->open_last];
    joined = d_internal_test_suite_join(_suite,
                                        node->tags,
                                        _tags);

    // no memory: the node keeps the tags it had
    if (!joined)
    {
        return false;
    }

    free(node->tags);
    node->tags = joined;

    return true;
}

/*
d_test_has_tag
  Words are separated by spaces, commas and tabs; a word matches only whole.
*/
bool
d_test_has_tag(
    const char* _tags,
    const char* _name,
    size_t      _length
)
{
    const char* at = _tags;

    // parameter validation
    if ( (!_tags)  ||
         (!_name)  ||
         (_length == 0u) )
    {
        return false;
    }

    // each word
    while (*at != '\0')
    {
        size_t length = 0u;

        // the separators before it
        while ( (*at == ' ')  ||
                (*at == ',')  ||
                (*at == '\t') )
        {
            at++;
        }

        // its length, to the next separator
        while ( (at[length] != '\0')  &&
                (at[length] != ' ')   &&
                (at[length] != ',')   &&
                (at[length] != '\t') )
        {
            length++;
        }

        if ( (length == _length) &&
             (strncmp(at,
                      _name,
                      _length) == 0) )
        {
            return true;
        }

        at += length;
    }

    return false;
}


//==============================================================================
// 18. CASES FROM A TABLE
//==============================================================================

// dj_internal_test_each_now
//   variable: the cursor whose case is entered, the innermost; NULL outside
// every case. A cursor gives back the one it found when it closes.
static D_INTERNAL_TEST_SUITE_PER_THREAD const struct dj_test_each_cursor*
    dj_internal_test_each_now = NULL;

// D_INTERNAL_TEST_EACH_PART
//   constant: the scratch bytes each part of a product keeps for its case.
#define D_INTERNAL_TEST_EACH_PART  32u

// D_INTERNAL_TEST_EACH_HEAD
//   constant: the scratch bytes a product's case, its parts' pointers, takes
// before its parts' own room.
#define D_INTERNAL_TEST_EACH_HEAD                                              \
    (D_TEST_EACH_PARTS_MAX * sizeof(const void*))

/*
d_test_each_count
  A source counted when the run starts counts itself.
*/
size_t
d_test_each_count(
    const struct dj_test_each* _each
)
{
    // no source, no case
    if (!_each)
    {
        return 0u;
    }

    return (_each->count_of) ? _each->count_of(_each->source)
                             : _each->count;
}

/*
d_test_each_at
  A table's case is its element; any other source's, what its `at` gives.
*/
const void*
d_test_each_at(
    const struct dj_test_each* _each,
    size_t                     _index,
    void*                      _scratch,
    size_t                     _size
)
{
    // no source, no case
    if ( (!_each) ||
         (!_each->source) )
    {
        return NULL;
    }

    // a source that gives its cases
    if (_each->at)
    {
        return _each->at(_each->source,
                         _index,
                         _scratch,
                         _size);
    }

    // a table's element, within it
    if (_index >= _each->count)
    {
        return NULL;
    }

    return (const void*)((const unsigned char*)_each->source +
                         (_index * _each->size));
}

/*
d_test_each_case_name
  A name the source's function cannot give is the case's index.
*/
size_t
d_test_each_case_name(
    const struct dj_test_each* _each,
    const void*                _case,
    size_t                     _index,
    char*                      _buffer,
    size_t                     _size
)
{
    // no room
    if ( (!_buffer) ||
         (_size == 0u) )
    {
        return 0u;
    }

    _buffer[0] = '\0';

    // the source's own name for it
    if ( (_each)        &&
         (_each->name)  &&
         (_case)        &&
         (_each->name(_each->source,
                      _case,
                      _index,
                      _buffer,
                      _size) >= 0) )
    {
        _buffer[_size - 1u] = '\0';

        return strlen(_buffer);
    }

    (void)snprintf(_buffer,
                   _size,
                   "%lu",
                   (unsigned long)_index);

    return strlen(_buffer);
}

/*
d_test_each_range_at
  The value is worked in unsigned arithmetic, so a range that runs past the
type wraps rather than overflowing.
*/
const void*
d_test_each_range_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
)
{
    const struct dj_test_range* const range =
        (const struct dj_test_range*)_source;
    dj_test_int                       value = 0;

    // no range, or no room
    if ( (!range)     ||
         (!_scratch)  ||
         (_size < sizeof(value)) )
    {
        return NULL;
    }

    value = (dj_test_int)((dj_test_uint)range->first +
                          ((dj_test_uint)range->step *
                           (dj_test_uint)_index));
    memcpy(_scratch,
           &value,
           sizeof(value));

    return _scratch;
}

/*
d_test_each_range_name
  A value in decimal.
*/
int
d_test_each_range_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
)
{
    dj_test_int value = 0;

    (void)_source;
    (void)_index;

    // nothing to name, or no room
    if ( (!_case)    ||
         (!_buffer)  ||
         (_size == 0u) )
    {
        return -1;
    }

    memcpy(&value,
           _case,
           sizeof(value));

    return snprintf(_buffer,
                    _size,
                    "%lld",
                    (long long)value);
}

/*
d_test_each_product_count
  The parts' counts multiplied, checked, so a product too large to count is
none at all.
*/
size_t
d_test_each_product_count(
    const void* _source
)
{
    const struct dj_test_product* const product =
        (const struct dj_test_product*)_source;
    size_t                              count   = 1u;

    // no product, or too many parts
    if ( (!product)              ||
         (!product->parts)       ||
         (product->count == 0u)  ||
         (product->count > D_TEST_EACH_PARTS_MAX) )
    {
        return 0u;
    }

    // each part's count, multiplied
    for (size_t k = 0; k < product->count; k++)
    {
        size_t       next = 0;
        const size_t part = d_test_each_count(product->parts[k]);

        // a part with no case, or a count past size_t
        if ( (part == 0u) ||
             (d_ckd_mul(&next,
                        count,
                        part)) )
        {
            return 0u;
        }

        count = next;
    }

    return count;
}

/*
d_test_each_product_at
  The index read as one digit a part, the last part's changing fastest; each
part's case made in its own slice of the room after the pointers.
*/
const void*
d_test_each_product_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
)
{
    const struct dj_test_product* const product =
        (const struct dj_test_product*)_source;
    size_t                              rest    = _index;

    // no product, too many parts, or too little room
    if ( (!product)                                ||
         (!product->parts)                         ||
         (!_scratch)                               ||
         (product->count == 0u)                    ||
         (product->count > D_TEST_EACH_PARTS_MAX)  ||
         (_size < D_INTERNAL_TEST_EACH_HEAD +
                  (product->count * D_INTERNAL_TEST_EACH_PART)) )
    {
        return NULL;
    }

    const void** const   tuple = (const void**)_scratch;
    unsigned char* const room  = (unsigned char*)_scratch +
                                 D_INTERNAL_TEST_EACH_HEAD;

    // each part's case, the last part first
    for (size_t k = product->count; k-- > 0u; )
    {
        const size_t count = d_test_each_count(product->parts[k]);

        // a part with no case
        if (count == 0u)
        {
            return NULL;
        }

        tuple[k] = d_test_each_at(product->parts[k],
                                  rest % count,
                                  room + (k * D_INTERNAL_TEST_EACH_PART),
                                  D_INTERNAL_TEST_EACH_PART);
        rest    /= count;

        // a part without its case
        if (!tuple[k])
        {
            return NULL;
        }
    }

    // past the product's last case
    return (rest == 0u) ? _scratch : NULL;
}

/*
d_test_each_product_name
  Each part's name, as the part names its case, joined with '-'.
*/
int
d_test_each_product_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
)
{
    const struct dj_test_product* const product =
        (const struct dj_test_product*)_source;
    const void* const* const            tuple   = (const void* const*)_case;
    size_t                              digits[D_TEST_EACH_PARTS_MAX];
    size_t                              rest    = _index;
    size_t                              at      = 0;

    // nothing to name, or no room
    if ( (!product)              ||
         (!tuple)                ||
         (!_buffer)              ||
         (_size == 0u)           ||
         (product->count == 0u)  ||
         (product->count > D_TEST_EACH_PARTS_MAX) )
    {
        return -1;
    }

    // each part's index, the last part's changing fastest
    for (size_t k = product->count; k-- > 0u; )
    {
        const size_t count = d_test_each_count(product->parts[k]);

        digits[k] = (count != 0u) ? (rest % count) : 0u;
        rest      = (count != 0u) ? (rest / count) : 0u;
    }

    _buffer[0] = '\0';

    // each part's name, joined
    for (size_t k = 0; k < product->count; k++)
    {
        char part[D_TEST_EACH_NAME_MAX] = {0};

        (void)d_test_each_case_name(product->parts[k],
                                    tuple[k],
                                    digits[k],
                                    part,
                                    sizeof(part));

        at += (size_t)snprintf(_buffer + at,
                               (at < _size) ? (_size - at) : 0u,
                               (k == 0u) ? "%s" : "-%s",
                               part);

        // the rest would not fit
        if (at >= _size)
        {
            _buffer[_size - 1u] = '\0';

            return (int)at;
        }
    }

    return (int)at;
}

/*
d_test_each_cursor
  A cursor before its first case; it keeps the case entered now, to give it
back.
*/
struct dj_test_each_cursor
d_test_each_cursor(
    const struct dj_test_each* _each,
    bool                       _labelled
)
{
    struct dj_test_each_cursor cursor;

    memset(&cursor,
           0,
           sizeof(cursor));
    cursor.each     = _each;
    cursor.count    = d_test_each_count(_each);
    cursor.labelled = _labelled;
    cursor.outer    = dj_internal_test_each_now;

    return cursor;
}

/*
d_test_each_seek
  The case is made in the cursor's scratch where the source makes it, named,
and entered.
*/
bool
d_test_each_seek(
    struct dj_test_each_cursor* _cursor,
    size_t                      _index
)
{
    // no cursor, no source, or no such case
    if ( (!_cursor)        ||
         (!_cursor->each)  ||
         (_index >= _cursor->count) )
    {
        return false;
    }

    const void* const item = d_test_each_at(_cursor->each,
                                            _index,
                                            _cursor->scratch.bytes,
                                            sizeof(_cursor->scratch.bytes));

    // a source without the case
    if (!item)
    {
        return false;
    }

    _cursor->index   = _index;
    _cursor->item    = item;
    _cursor->entered = true;
    (void)d_test_each_case_name(_cursor->each,
                                item,
                                _index,
                                _cursor->name,
                                sizeof(_cursor->name));
    dj_internal_test_each_now = _cursor;

    return true;
}

/*
d_test_each_next
  Past the last case, the cursor closes, and the case it found is entered
again.
*/
bool
d_test_each_next(
    struct dj_test_each_cursor* _cursor
)
{
    // no cursor
    if (!_cursor)
    {
        return false;
    }

    // the next case, or the end
    if (!d_test_each_seek(_cursor,
                          (_cursor->entered) ? (_cursor->index + 1u) : 0u))
    {
        d_test_each_close(_cursor);

        return false;
    }

    return true;
}

/*
d_test_each_resume
  A test that returns from inside a loop of its own leaves the loop's case
entered; the runner's cursor takes its place back.
*/
void
d_test_each_resume(
    const struct dj_test_each_cursor* _cursor
)
{
    // no cursor
    if (!_cursor)
    {
        return;
    }

    dj_internal_test_each_now = (_cursor->entered) ? _cursor
                                                   : _cursor->outer;

    return;
}

/*
d_test_each_close
  The case found when the cursor was made is entered again.
*/
void
d_test_each_close(
    struct dj_test_each_cursor* _cursor
)
{
    // no cursor
    if (!_cursor)
    {
        return;
    }

    _cursor->entered          = false;
    _cursor->item             = NULL;
    dj_internal_test_each_now = _cursor->outer;

    return;
}

/*
d_test_each_label
  The labelled cases entered, from the innermost out, written outermost
first.
*/
size_t
d_test_each_label(
    char*  _buffer,
    size_t _size
)
{
    const struct dj_test_each_cursor* chain[16];
    size_t                            count = 0;
    size_t                            at    = 0;

    // no room
    if ( (!_buffer) ||
         (_size == 0u) )
    {
        return 0u;
    }

    _buffer[0] = '\0';

    // the labelled cases entered, innermost first
    for (const struct dj_test_each_cursor* c = dj_internal_test_each_now;
         ( (c) &&
           (count < 16u) );
         c = c->outer)
    {
        if ( (c->labelled) &&
             (c->entered) )
        {
            chain[count++] = c;
        }
    }

    // none
    if (count == 0u)
    {
        return 0u;
    }

    at = (size_t)snprintf(_buffer,
                          _size,
                          "case ");

    // outermost first, joined with '/'
    for (size_t k = count; ( (k-- > 0u) &&
                             (at < _size) ); )
    {
        at += (size_t)snprintf(_buffer + at,
                               _size - at,
                               ((k + 1u) == count) ? "%s" : "/%s",
                               chain[k]->name);
    }

    _buffer[_size - 1u] = '\0';

    return strlen(_buffer);
}

/*
d_test_param
  The case of the cursor entered last.
*/
const void*
d_test_param(void)
{
    return (dj_internal_test_each_now) ? dj_internal_test_each_now->item
                                       : NULL;
}

/*
d_test_param_index
  Its index.
*/
size_t
d_test_param_index(void)
{
    return (dj_internal_test_each_now) ? dj_internal_test_each_now->index
                                       : 0u;
}

/*
d_test_param_name
  Its name.
*/
const char*
d_test_param_name(void)
{
    return (dj_internal_test_each_now) ? dj_internal_test_each_now->name
                                       : "";
}

/*
d_test_param_part
  A part of a product's case: the pointer the product made for it.
*/
const void*
d_test_param_part(
    size_t _part
)
{
    const struct dj_test_each_cursor* const now = dj_internal_test_each_now;

    // not a product's case
    if ( (!now)                                      ||
         (!now->item)                                ||
         (!now->each)                                ||
         (now->each->at != &d_test_each_product_at)  ||
         (_part >= ((const struct dj_test_product*)
                    now->each->source)->count) )
    {
        return NULL;
    }

    return ((const void* const*)now->item)[_part];
}

/*
d_test_param_int
  A range's case: its value.
*/
dj_test_int
d_test_param_int(void)
{
    const struct dj_test_each_cursor* const now   = dj_internal_test_each_now;
    dj_test_int                             value = 0;

    // a range's case
    if ( (now)        &&
         (now->item)  &&
         (now->each)  &&
         (now->each->at == &d_test_each_range_at) )
    {
        memcpy(&value,
               now->item,
               sizeof(value));
    }

    return value;
}

/*
d_test_param_part_int
  A part of a product's case that is a range's: its value.
*/
dj_test_int
d_test_param_part_int(
    size_t _part
)
{
    const void* const                   item    = d_test_param_part(_part);
    const struct dj_test_product* const product =
        (item) ? (const struct dj_test_product*)
                     dj_internal_test_each_now->each->source
               : NULL;
    dj_test_int                         value   = 0;

    // a range's part
    if ( (product) &&
         (product->parts[_part]->at == &d_test_each_range_at) )
    {
        memcpy(&value,
               item,
               sizeof(value));
    }

    return value;
}

/**
 * @brief Runs a spec row's function for its cases: once, for a row with no
 *        table; for the one case its test runs, a test a case; for every
 *        case in turn, each case's checks labelled with it, in a run of one
 *        test a row.
 *
 * @param[in,out] _suite  the suite, its test open; its row_case is the case
 *                        a test a case runs, or NONE.
 * @param[in]     _case   the row.
 * @return what the function returned; for every case in turn, `true`, a case
 *         that returned false having failed with a check of its own.
 *
 * The case found is entered again after, should the test have returned from
 * inside a loop of its own. A row whose table has no case is skipped.
 */
static
bool
d_internal_test_suite_cases(
    struct dj_test_suite*           _suite,
    const struct dj_test_case_spec* _case
)
{
    struct dj_test_each_cursor cursor =
        d_test_each_cursor(_case->each,
                           (_suite->row_case == D_INTERNAL_TEST_SUITE_NONE));
    bool                       returned = true;

    // a test run once, or one case of the row's
    if ( (!_case->each) ||
         (_suite->row_case != D_INTERNAL_TEST_SUITE_NONE) )
    {
        returned = ( (!_case->each) ||
                     (d_test_each_seek(&cursor,
                                       _suite->row_case)) ) ? _case->fn()
                                                            : false;
        d_test_each_close(&cursor);

        return returned;
    }

    // a table with no case
    if (cursor.count == 0u)
    {
        (void)d_test_suite_skip(_suite,
                                "no cases");

        return true;
    }

    // every case in turn, each labelled
    while (d_test_each_next(&cursor))
    {
        const size_t failed  =
            _suite->nodes[_suite->open_test].checks_failed;
        const bool   held    = _case->fn();

        d_test_each_resume(&cursor);

        // a case that returned false, with no failed check to say so
        if ( (!held) &&
             (_suite->nodes[_suite->open_test].checks_failed == failed) )
        {
            (void)d_internal_test_suite_count(_suite,
                                              false,
                                              "the case returned false",
                                              NULL,
                                              NULL,
                                              0);
        }
    }

    return true;
}


//==============================================================================
// 19. SNAPSHOTS
//==============================================================================

// dj_internal_test_snapshot_mode
//   variable: the snapshot mode of checks made with no suite.
static int dj_internal_test_snapshot_mode = D_INTERNAL_TEST_SUITE_SNAPSHOT;

// dj_internal_test_snapshot_template
//   variable: their paths' template; NULL is D_CFG_TEST_SNAPSHOT_PATH.
static const char* dj_internal_test_snapshot_template = NULL;

// dj_internal_test_snapshot_rules
//   variable: their rules; borrowed.
static const char* dj_internal_test_snapshot_rules =
    D_CFG_TEST_SNAPSHOT_REDACT;

// dj_internal_test_snapshot_rule
//   struct: a rule d_test_snapshot_redact added: its pattern and
// replacement, owned.
struct dj_internal_test_snapshot_rule
{
    char* pattern;
    char* replacement;
};

// dj_internal_test_snapshot_added
//   variable: the rules d_test_snapshot_redact added, and how many.
static struct dj_internal_test_snapshot_rule
    dj_internal_test_snapshot_added[D_TEST_SNAPSHOT_RULES_MAX];
static size_t dj_internal_test_snapshot_added_count = 0;

/*
d_internal_test_suite_snapshot_mode
  The mode's name: check, new, pending or rewrite.
*/
static
int
d_internal_test_suite_snapshot_mode(
    const char* _name
)
{
    static const char* const names[] = { "check", "new", "pending",
                                         "rewrite" };

    // each name, in D_TEST_SNAPSHOT_* order
    for (size_t i = 0; i < (sizeof(names) / sizeof(names[0])); i++)
    {
        if (strcmp(_name,
                   names[i]) == 0)
        {
            return (int)i;
        }
    }

    return -1;
}

/**
 * @brief Whether a character is a decimal or, with `_hex`, a hex digit.
 */
static
bool
d_internal_test_snapshot_digit(
    char _c,
    bool _hex
)
{
    return ( ( (_c >= '0') &&
               (_c <= '9') )   ||
             ( (_hex)          &&
               ( ( (_c >= 'a') &&
                   (_c <= 'f') ) ||
                 ( (_c >= 'A') &&
                   (_c <= 'F') ) ) ) );
}

/**
 * @brief Matches a redaction pattern at a place in a text.
 *
 * @param[in]  _pattern  the pattern, to its end or `_stop`.
 * @param[in]  _stop     where the pattern ends: its rule's separator.
 * @param[in]  _text     the place.
 * @param[out] _length   receives the match's length.
 * @return `true` when the pattern matches there.
 *
 * # takes every digit there is, @ every hex digit, ? one character but a
 * line's end, * the shortest run within the line that lets the rest match,
 * and \ makes the next character itself.
 */
static
bool
d_internal_test_snapshot_match(
    const char* _pattern,
    const char* _stop,
    const char* _text,
    size_t*     _length
)
{
    const char* p = _pattern;
    const char* s = _text;

    // each piece of the pattern
    while (p < _stop)
    {
        const char c = *p;

        // a run of the shortest length that lets the rest match
        if (c == '*')
        {
            for (const char* t = s; ; t++)
            {
                size_t rest = 0;

                if (d_internal_test_snapshot_match(p + 1,
                                                   _stop,
                                                   t,
                                                   &rest))
                {
                    *_length = (size_t)(t - _text) + rest;

                    return true;
                }

                // the line's end, the text's: no match
                if ( (*t == '\0') ||
                     (*t == '\n') )
                {
                    return false;
                }
            }
        }

        // every digit there is, decimal or hex
        if ( (c == '#') ||
             (c == '@') )
        {
            if (!d_internal_test_snapshot_digit(*s,
                                                (c == '@')))
            {
                return false;
            }

            while (d_internal_test_snapshot_digit(*s,
                                                  (c == '@')))
            {
                s++;
            }

            p++;

            continue;
        }

        // one character, the next one itself, or this one itself
        if ( (c == '?')    &&
             (*s != '\0')  &&
             (*s != '\n') )
        {
            s++;
            p++;

            continue;
        }

        p += ( (c == '\\') &&
               ((p + 1) < _stop) ) ? 1 : 0;

        if ( (c == '?')    ||
             (*s == '\0')  ||
             (*s != *p) )
        {
            return false;
        }

        s++;
        p++;
    }

    *_length = (size_t)(s - _text);

    return true;
}

/**
 * @brief Applies one rule to a text: each match replaced, left to right.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _text         the text.
 * @param[in] _pattern      the pattern, to `_stop`.
 * @param[in] _stop         its end.
 * @param[in] _replacement  the replacement, as written: \ makes the next
 *                          character itself.
 * @param[in] _end          its end.
 * @return the text after, or `NULL` with no memory.
 */
static
char*
d_internal_test_snapshot_apply(
    const char* _text,
    const char* _pattern,
    const char* _stop,
    const char* _replacement,
    const char* _end
)
{
    struct dj_test_suite_writer out = { NULL, 0, 0, false };

    // each place in the text
    for (const char* s = _text; *s != '\0'; )
    {
        size_t length = 0;

        // a match: its replacement, unescaped
        if ( (d_internal_test_snapshot_match(_pattern,
                                             _stop,
                                             s,
                                             &length)) &&
             (length != 0u) )
        {
            for (const char* r = _replacement; r < _end; r++)
            {
                r += ( (*r == '\\') &&
                       ((r + 1) < _end) ) ? 1 : 0;
                d_internal_test_suite_put(&out,
                                          r,
                                          1u);
            }

            s += length;

            continue;
        }

        d_internal_test_suite_put(&out,
                                  s,
                                  1u);
        s++;
    }

    d_internal_test_suite_put(&out,
                              "",
                              1u);

    // memory ran out
    if (out.failed)
    {
        free(out.text);

        return NULL;
    }

    return out.text;
}

/**
 * @brief Finds a rule's pieces in rules' text: its pattern to the first '='
 *        not after a \, its replacement to the next ';' or newline not after
 *        one.
 *
 * @param[in]  _at           where the rule starts.
 * @param[out] _stop         receives its pattern's end.
 * @param[out] _replacement  receives its replacement's start; `NULL` for a
 *                           rule with no '='.
 * @return where the rule ends: its separator, or the text's end.
 */
static
const char*
d_internal_test_snapshot_rule(
    const char*  _at,
    const char** _stop,
    const char** _replacement
)
{
    const char* s = _at;

    *_stop        = NULL;
    *_replacement = NULL;

    // to the rule's end, the '=' within it found
    while ( (*s != '\0')  &&
            (*s != ';')   &&
            (*s != '\n') )
    {
        if ( (*s == '\\') &&
             (s[1] != '\0') )
        {
            s += 2;

            continue;
        }

        if ( (*s == '=') &&
             (!*_replacement) )
        {
            *_stop        = s;
            *_replacement = s + 1;
        }

        s++;
    }

    return s;
}

/*
d_test_snapshot_redacted
  The text's rules first, in order, then those added; a rule with no '=' or
no pattern is passed over.
*/
char*
d_test_snapshot_redacted(
    const char* _text,
    const char* _rules
)
{
    // no text
    if (!_text)
    {
        return NULL;
    }

    const size_t size = strlen(_text) + 1u;
    char*        text = (char*)malloc(size);

    // no memory
    if (!text)
    {
        return NULL;
    }

    memcpy(text,
           _text,
           size);

    // each rule of the text's
    for (const char* at = (_rules) ? _rules : "";
         ( (text) &&
           (*at != '\0') ); )
    {
        const char*       stop        = NULL;
        const char*       replacement = NULL;
        const char* const end         = d_internal_test_snapshot_rule(
                                            at,
                                            &stop,
                                            &replacement);

        // a rule with a pattern
        if ( (replacement) &&
             (stop > at) )
        {
            char* const next = d_internal_test_snapshot_apply(text,
                                                              at,
                                                              stop,
                                                              replacement,
                                                              end);

            free(text);
            text = next;
        }

        at = (*end != '\0') ? (end + 1) : end;
    }

    // each rule added
    for (size_t i = 0; ( (text) &&
                         (i < dj_internal_test_snapshot_added_count) ); i++)
    {
        const struct dj_internal_test_snapshot_rule* const rule =
            &dj_internal_test_snapshot_added[i];
        char* const next = d_internal_test_snapshot_apply(
                               text,
                               rule->pattern,
                               rule->pattern + strlen(rule->pattern),
                               rule->replacement,
                               rule->replacement + strlen(rule->replacement));

        free(text);
        text = next;
    }

    return text;
}

/*
d_test_snapshot_redact
  Copies of both, kept until cleared. The rules are the process's, so a
worker thread's test beside others is refused them.
*/
bool
d_test_snapshot_redact(
    const char* _pattern,
    const char* _replacement
)
{
    // no pattern, or no room
    if ( (!_pattern)            ||
         (_pattern[0] == '\0')  ||
         (dj_internal_test_snapshot_added_count >= D_TEST_SNAPSHOT_RULES_MAX) )
    {
        return false;
    }

    // a worker thread's test beside others
    if (d_test_jobs_refuses("it adds a snapshot redaction"))
    {
        return false;
    }

    const char* const replacement = (_replacement) ? _replacement : "";
    char* const       pattern     = (char*)malloc(strlen(_pattern) + 1u);
    char* const       copy        = (char*)malloc(strlen(replacement) + 1u);

    // no memory
    if ( (!pattern) ||
         (!copy) )
    {
        free(pattern);
        free(copy);

        return false;
    }

    memcpy(pattern,
           _pattern,
           strlen(_pattern) + 1u);
    memcpy(copy,
           replacement,
           strlen(replacement) + 1u);
    dj_internal_test_snapshot_added[dj_internal_test_snapshot_added_count]
        .pattern = pattern;
    dj_internal_test_snapshot_added[dj_internal_test_snapshot_added_count]
        .replacement = copy;
    dj_internal_test_snapshot_added_count++;

    return true;
}

/*
d_test_snapshot_redact_clear
  Every added rule freed; refused, as d_test_snapshot_redact is, to a worker
thread's test beside others.
*/
void
d_test_snapshot_redact_clear(void)
{
    // a worker thread's test beside others
    if (d_test_jobs_refuses("it clears the snapshot redactions"))
    {
        return;
    }

    for (size_t i = 0; i < dj_internal_test_snapshot_added_count; i++)
    {
        free(dj_internal_test_snapshot_added[i].pattern);
        free(dj_internal_test_snapshot_added[i].replacement);
    }

    dj_internal_test_snapshot_added_count = 0;

    return;
}

/**
 * @brief Puts a name on a path, each character a file name cannot hold made
 *        '_'.
 *
 * @param[in,out] _out    the path.
 * @param[in]     _bytes  the name.
 * @param[in]     _count  its length.
 */
static
void
d_internal_test_snapshot_put_name(
    struct dj_test_suite_writer* _out,
    const char*                  _bytes,
    size_t                       _count
)
{
    // each character, or '_' in its place
    for (size_t i = 0; i < _count; i++)
    {
        const char c   = _bytes[i];
        const char put = ( ((unsigned char)c < 0x20u) ||
                           (strchr("<>:\"/\\|?*",
                                   c)) ) ? '_' : c;

        d_internal_test_suite_put(_out,
                                  &put,
                                  1u);
    }

    return;
}

/**
 * @brief Puts one placeholder's value on a path.
 *
 * @param[in,out] _out    the path.
 * @param[in]     _key    the placeholder, without its braces.
 * @param[in]     _size   its length.
 * @param[in]     _file   the source file; may be `NULL`.
 * @param[in]     _names  the module's, the block's, the test's and the
 *                        snapshot's names; none `NULL`.
 * @return `false` for a placeholder it does not know, put as written.
 */
static
bool
d_internal_test_snapshot_put_key(
    struct dj_test_suite_writer* _out,
    const char*                  _key,
    size_t                       _size,
    const char*                  _file,
    const char* const*           _names
)
{
    static const char* const keys[] = { "module", "block", "test", "name" };
    const char* const        file   = (_file) ? _file : "";
    const char*              base   = file;

    // the source's directory and name start after its last separator
    for (const char* s = file; *s != '\0'; s++)
    {
        base = ( (*s == '/') ||
                 (*s == '\\') ) ? (s + 1) : base;
    }

    // {dir}: the source's directory, or "."
    if ( (_size == 3u) &&
         (strncmp(_key, "dir", 3u) == 0) )
    {
        d_internal_test_suite_put(_out,
                                  (base > file) ? file : ".",
                                  (base > file) ? (size_t)(base - file - 1)
                                                : 1u);

        return true;
    }

    // {file}: the source's name, without its extension
    if ( (_size == 4u) &&
         (strncmp(_key, "file", 4u) == 0) )
    {
        const char* const dot = strrchr(base,
                                        '.');

        d_internal_test_snapshot_put_name(_out,
                                          base,
                                          (dot) ? (size_t)(dot - base)
                                                : strlen(base));

        return true;
    }

    // a name, made safe
    for (size_t i = 0; i < (sizeof(keys) / sizeof(keys[0])); i++)
    {
        if ( (strlen(keys[i]) == _size) &&
             (strncmp(_key,
                      keys[i],
                      _size) == 0) )
        {
            d_internal_test_snapshot_put_name(_out,
                                              _names[i],
                                              strlen(_names[i]));

            return true;
        }
    }

    return false;
}

/*
d_test_snapshot_path
  A placeholder it does not know is kept as written, braces and all.
*/
size_t
d_test_snapshot_path(
    const char* _template,
    const char* _file,
    const char* _module,
    const char* _block,
    const char* _test,
    const char* _name,
    char*       _out,
    size_t      _size
)
{
    struct dj_test_suite_writer out      = { NULL, 0, 0, false };
    const char* const           test     = (_test) ? _test : "";
    const char* const           names[4] = { (_module) ? _module : "",
                                             (_block) ? _block : "",
                                             test,
                                             (_name) ? _name : test };

    // no room
    if ( (!_out) ||
         (_size == 0u) )
    {
        return 0u;
    }

    _out[0] = '\0';

    // the template, its placeholders replaced
    for (const char* s = (_template) ? _template : D_CFG_TEST_SNAPSHOT_PATH;
         *s != '\0';
         s++)
    {
        const char* const close = (*s == '{') ? strchr(s, '}') : NULL;

        if ( (close) &&
             (d_internal_test_snapshot_put_key(&out,
                                               s + 1,
                                               (size_t)(close - s - 1),
                                               _file,
                                               names)) )
        {
            s = close;

            continue;
        }

        d_internal_test_suite_put(&out,
                                  s,
                                  1u);
    }

    const size_t length = out.length;

    // it fits, or it does not
    if ( (out.failed) ||
         (length >= _size) )
    {
        free(out.text);

        return 0u;
    }

    memcpy(_out,
           out.text,
           length);
    _out[length] = '\0';
    free(out.text);

    return length;
}

/*
d_test_suite_set_snapshot_default
  Borrowed, as the C++ face's runner keeps its options for the run.
*/
void
d_test_suite_set_snapshot_default(
    int         _mode,
    const char* _template,
    const char* _rules
)
{
    // the process's: refused to a worker thread's test beside others
    if (d_test_jobs_refuses("it sets a default of checks made with no suite"))
    {
        return;
    }

    dj_internal_test_snapshot_mode     = _mode;
    dj_internal_test_snapshot_template = _template;
    dj_internal_test_snapshot_rules    = _rules;

    return;
}

/*
d_test_suite_snapshot_default
  The mode.
*/
int
d_test_suite_snapshot_default(void)
{
    return dj_internal_test_snapshot_mode;
}

/*
d_test_suite_snapshot_path_default
  The template.
*/
const char*
d_test_suite_snapshot_path_default(void)
{
    return dj_internal_test_snapshot_template;
}

/*
d_test_suite_snapshot_redact_default
  The rules.
*/
const char*
d_test_suite_snapshot_redact_default(void)
{
    return dj_internal_test_snapshot_rules;
}

/**
 * @brief The names a snapshot's path is made from: the test's module,
 *        block and name, from the suite's open test or the sink's, and the
 *        snapshot's own, given or the test's, -2 and on for the second
 *        unnamed and after.
 *
 * @param[in,out] _suite  the suite, or `NULL` for the sink.
 * @param[in]     _name   the snapshot's name, or `NULL`.
 * @param[out]    _names  receives the module's, block's and test's names.
 * @param[out]    _own    receives the snapshot's name.
 * @param[in]     _size   its room.
 */
static
void
d_internal_test_snapshot_names(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char**          _names,
    char*                 _own,
    size_t                _size
)
{
    const struct dj_test_check_sink* const sink   =
        (_suite) ? NULL : dj_internal_test_suite_sink;
    size_t                                 number = 1u;

    _names[0] = "";
    _names[1] = "";
    _names[2] = "snapshot";

    // a suite's open test, its block and module
    if ( (_suite) &&
         (_suite->open_test != D_INTERNAL_TEST_SUITE_NONE) )
    {
        struct dj_test_suite_node* const test =
            &_suite->nodes[_suite->open_test];

        number    = (_name) ? 1u : ++test->snapshots;
        _names[2] = test->name;
        _names[1] = (_suite->open_block != D_INTERNAL_TEST_SUITE_NONE)
                        ? _suite->nodes[_suite->open_block].name
                        : "";
        _names[0] = (_suite->open_module != D_INTERNAL_TEST_SUITE_NONE)
                        ? _suite->nodes[_suite->open_module].name
                        : "";
    }
    // the sink's test, as listeners see it
    else if ( (sink) &&
              (sink->snapshot) )
    {
        const struct dj_test_suite_event_node* const node =
            sink->snapshot(sink->context,
                           (_name) ? NULL : &number);

        if (node)
        {
            _names[0] = (node->module) ? node->module : "";
            _names[1] = (node->block) ? node->block : "";
            _names[2] = (node->name) ? node->name : "";
        }
    }

    // the snapshot's own name
    if ( (_name) ||
         (number <= 1u) )
    {
        (void)snprintf(_own,
                       _size,
                       "%s",
                       (_name) ? _name : _names[2]);
    }
    else
    {
        (void)snprintf(_own,
                       _size,
                       "%s-%lu",
                       _names[2],
                       (unsigned long)number);
    }

    return;
}

/**
 * @brief Writes a snapshot, its directory made first.
 *
 * @param[in] _path   the file.
 * @param[in] _bytes  the text.
 * @param[in] _size   its length.
 * @return 0, or the errno of what failed.
 */
static
int
d_internal_test_snapshot_write(
    const char* _path,
    const char* _bytes,
    size_t      _size
)
{
    char         directory[1024] = {0};
    const char*  last            = NULL;

    // its directory: to the last separator
    for (const char* s = _path; *s != '\0'; s++)
    {
        last = ( (*s == '/') ||
                 (*s == '\\') ) ? s : last;
    }

    if ( (last)          &&
         (last > _path)  &&
         ((size_t)(last - _path) < sizeof(directory)) )
    {
        memcpy(directory,
               _path,
               (size_t)(last - _path));

        if (d_dir_create_parents(directory,
                                 0777u) != 0)
        {
            return (errno != 0) ? errno : EIO;
        }
    }

    return d_internal_test_suite_write_file(_path,
                                            _bytes,
                                            _size);
}

/**
 * @brief Whether a text is a snapshot, line for line, as a text check
 *        compares them: a line's CR before its LF is no difference.
 *
 * @param[in] _text    the text, redacted.
 * @param[in] _stored  the snapshot, read.
 * @return `true` when they are the same.
 */
static
bool
d_internal_test_snapshot_same(
    const char*                      _text,
    const struct dj_test_suite_side* _stored
)
{
    struct dj_test_suite_side got  = {0};
    struct dj_test_suite_diff diff = {0};

    d_internal_test_suite_side(&got,
                               d_test_text_cstr(_text));
    d_internal_test_suite_compare(&got,
                                  _stored,
                                  &diff);

    const bool same = ( (diff.kind == D_INTERNAL_TEST_SUITE_DIFF_NONE) &&
                        (d_internal_test_suite_ends_clean(&got) ==
                         d_internal_test_suite_ends_clean(_stored)) );

    free(got.owned);

    return same;
}

/**
 * @brief Settles a snapshot whose file is missing or differs, as the mode
 *        says: written in place, beside it for review, or not at all.
 *
 * @param[in,out] _suite     the suite, or `NULL` for the sink.
 * @param[in]     _label     the check's name.
 * @param[in]     _path      the snapshot.
 * @param[in]     _text      the text, redacted.
 * @param[in]     _stored    the snapshot as read; `NULL` when missing.
 * @param[in]     _mode      D_TEST_SNAPSHOT_*.
 * @param[in]     _file      the check's file.
 * @param[in]     _line      its line.
 * @return the check's result.
 */
static
bool
d_internal_test_snapshot_settle(
    struct dj_test_suite*            _suite,
    const char*                      _label,
    const char*                      _path,
    const char*                      _text,
    const struct dj_test_suite_side* _stored,
    int                              _mode,
    const char*                      _file,
    int                              _line
)
{
    char       pending[1110] = {0};  // "pending ", the path and ".new"
    const bool written       = ( ( (_mode == D_TEST_SNAPSHOT_REWRITE) ||
                                   ( (_mode == D_TEST_SNAPSHOT_NEW) &&
                                     (!_stored) ) ) &&
                                 (d_internal_test_snapshot_write(
                                      _path,
                                      _text,
                                      strlen(_text)) == 0) );

    // rewritten in place: counted as updated
    if ( (written) &&
         (_mode == D_TEST_SNAPSHOT_REWRITE) )
    {
        return d_internal_test_suite_count_updated(_suite,
                                                   _label,
                                                   _path,
                                                   _file,
                                                   _line);
    }

    // a new snapshot written: the check holds
    if (written)
    {
        return d_internal_test_suite_count(_suite,
                                           true,
                                           _label,
                                           "written",
                                           _file,
                                           _line);
    }

    // beside it, for review
    (void)snprintf(pending,
                   sizeof(pending),
                   "pending %s.new",
                   _path);

    const bool waits = ( (_mode == D_TEST_SNAPSHOT_PENDING) &&
                         (d_internal_test_snapshot_write(pending + 8,
                                                         _text,
                                                         strlen(_text)) ==
                          0) );

    // missing: fails, saying how to have one
    if (!_stored)
    {
        return d_internal_test_suite_count(
                   _suite,
                   false,
                   _label,
                   (waits) ? "no snapshot yet: pending review as NAME.new"
                           : "no snapshot yet: --snapshot=new or pending "
                             "writes one",
                   _file,
                   _line);
    }

    // differs: fails with where, the new text pending where asked
    return d_test_suite_check_text_at(_suite,
                                      (waits) ? pending : _label,
                                      d_test_text_cstr(_text),
                                      d_test_text_buffer(_stored->bytes,
                                                         _stored->length),
                                      _file,
                                      _line);
}

/**
 * @brief Compares a text, redacted, with its snapshot, and settles one that
 *        is missing or differs as the mode says.
 *
 * @param[in,out] _suite  the suite, or `NULL` for the sink.
 * @param[in]     _label  the check's name.
 * @param[in]     _path   the snapshot.
 * @param[in]     _text   the text; `NULL` fails the check.
 * @param[in]     _rules  the rules it is redacted by; may be `NULL`.
 * @param[in]     _mode   D_TEST_SNAPSHOT_*.
 * @param[in]     _file   the check's file.
 * @param[in]     _line   its line.
 * @return the check's result.
 */
static
bool
d_internal_test_snapshot_compare(
    struct dj_test_suite* _suite,
    const char*           _label,
    const char*           _path,
    const char*           _text,
    const char*           _rules,
    int                   _mode,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite_side stored = {0};
    char* const               text   = d_test_snapshot_redacted(_text,
                                                                _rules);

    // no text, or no memory for it
    if (!text)
    {
        return d_internal_test_suite_count(_suite,
                                           false,
                                           _label,
                                           (_text) ? "no memory" : "no text",
                                           _file,
                                           _line);
    }

    d_internal_test_suite_side(&stored,
                               d_test_text_file(_path));

    const bool missing    =
        ( (stored.state == D_INTERNAL_TEST_SUITE_TEXT_UNREADABLE) &&
          (stored.error == ENOENT) );
    char       reason[96] = {0};
    bool       result     = false;

    // a snapshot that could not be read, for a reason other than its
    // absence: the check fails, and says why
    if ( (stored.state != D_INTERNAL_TEST_SUITE_TEXT_OK) &&
         (!missing) )
    {
        result = d_internal_test_suite_count(
                     _suite,
                     false,
                     _label,
                     (stored.state == D_INTERNAL_TEST_SUITE_TEXT_NO_MEMORY)
                         ? "no memory"
                         : d_internal_test_suite_reason(stored.error,
                                                        reason,
                                                        sizeof(reason)),
                     _file,
                     _line);
    }
    // the same: the check holds
    else if ( (!missing) &&
              (d_internal_test_snapshot_same(text,
                                             &stored)) )
    {
        result = d_internal_test_suite_count(_suite,
                                             true,
                                             _label,
                                             NULL,
                                             _file,
                                             _line);
    }
    // missing or differing: as the mode says
    else
    {
        result = d_internal_test_snapshot_settle(_suite,
                                                 _label,
                                                 _path,
                                                 text,
                                                 (missing) ? NULL : &stored,
                                                 _mode,
                                                 _file,
                                                 _line);
    }

    free(stored.owned);
    free(text);

    return result;
}

/*
d_test_suite_check_snapshot
  The text is redacted, then compared with the snapshot read whole; a
missing or differing one is settled as the mode says, --update making a
check a rewrite.
*/
bool
d_test_suite_check_snapshot(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_suite* const suite =
        (_suite) ? _suite
        : (dj_internal_test_suite_sink) ? NULL
        : dj_internal_test_suite_current;
    const char*                 names[3]    = { NULL };
    char                        own[256]    = {0};
    char                        path[1024]  = {0};
    char                        label[1040] = {0};
    int                         mode        =
        (suite) ? suite->options.snapshot : dj_internal_test_snapshot_mode;

    d_internal_test_snapshot_names(suite,
                                   _name,
                                   names,
                                   own,
                                   sizeof(own));
    mode = ( (mode == D_TEST_SNAPSHOT_CHECK) &&
             (d_test_suite_updating(suite)) ) ? D_TEST_SNAPSHOT_REWRITE
                                              : mode;

    // its path, from the run's template
    if (d_test_snapshot_path((suite) ? suite->options.snapshot_path
                                     : dj_internal_test_snapshot_template,
                             _file,
                             names[0],
                             names[1],
                             names[2],
                             own,
                             path,
                             sizeof(path)) == 0u)
    {
        return d_internal_test_suite_count(suite,
                                           false,
                                           "snapshot",
                                           "its path is too long",
                                           _file,
                                           _line);
    }

    (void)snprintf(label,
                   sizeof(label),
                   "snapshot %s",
                   path);

    return d_internal_test_snapshot_compare(
               suite,
               label,
               path,
               _text,
               (suite) ? suite->options.snapshot_redact
                       : dj_internal_test_snapshot_rules,
               mode,
               _file,
               _line);
}


//==============================================================================
// 20. TOLERANCES AND MATCHERS
//==============================================================================

/*
d_test_ulps_dbl
  Each double's bits made an unsigned key that orders as the doubles do, the
negatives below the positives; the count is the keys' distance.
*/
dj_test_uint
d_test_ulps_dbl(
    double _a,
    double _b
)
{
    const uint64_t sign = (uint64_t)1u << 63;
    uint64_t       a    = 0;
    uint64_t       b    = 0;

    // a NaN is no count from anything; equal values, +0 and -0, none
    if ( (_a != _a) ||
         (_b != _b) )
    {
        return (dj_test_uint)-1;
    }

    if (_a == _b)
    {
        return 0u;
    }

    memcpy(&a,
           &_a,
           sizeof(a));
    memcpy(&b,
           &_b,
           sizeof(b));
    a = (a & sign) ? ~a : (a | sign);
    b = (b & sign) ? ~b : (b | sign);

    return (dj_test_uint)((a > b) ? (a - b) : (b - a));
}

/*
d_test_ulps_flt
  As d_test_ulps_dbl, over floats' bits.
*/
dj_test_uint
d_test_ulps_flt(
    float _a,
    float _b
)
{
    const uint32_t sign = (uint32_t)1u << 31;
    uint32_t       a    = 0;
    uint32_t       b    = 0;

    // a NaN is no count from anything; equal values, +0 and -0, none
    if ( (_a != _a) ||
         (_b != _b) )
    {
        return (dj_test_uint)-1;
    }

    if (_a == _b)
    {
        return 0u;
    }

    memcpy(&a,
           &_a,
           sizeof(a));
    memcpy(&b,
           &_b,
           sizeof(b));
    a = (a & sign) ? ~a : (a | sign);
    b = (b & sign) ? ~b : (b | sign);

    return (dj_test_uint)((a > b) ? (a - b) : (b - a));
}

/**
 * @brief A double's magnitude, without math.h.
 */
static
double
d_internal_test_match_abs(
    double _value
)
{
    return (_value < 0.0) ? -_value : _value;
}

/*
d_test_is_near
  Equal values are near at any tolerance, infinities of one sign included; a
NaN is near nothing.
*/
bool
d_test_is_near(
    int    _how,
    double _a,
    double _b,
    double _tolerance
)
{
    // a NaN, or equal values
    if ( (_a != _a) ||
         (_b != _b) )
    {
        return false;
    }

    if (_a == _b)
    {
        return true;
    }

    const double apart = d_internal_test_match_abs(_a - _b);

    // a count of doubles apart
    if (_how == D_TEST_NEAR_ULP)
    {
        return ( (_tolerance >= 0.0) &&
                 ((double)d_test_ulps_dbl(_a, _b) <= _tolerance) );
    }

    // relative to the larger magnitude
    if (_how == D_TEST_NEAR_REL)
    {
        const double a     = d_internal_test_match_abs(_a);
        const double b     = d_internal_test_match_abs(_b);
        const double large = (a > b) ? a : b;

        return (apart <= (_tolerance * large));
    }

    return (apart <= _tolerance);
}

/**
 * @brief Records a check with two values shown, as test_compare.h's
 *        checks show them: each value's text as written and as shown,
 *        the run's formatter first.
 *
 * @param[in,out] _suite       the suite given, or `NULL`.
 * @param[in]     _result      whether it held.
 * @param[in]     _text        the check's text.
 * @param[in]     _op          D_TEST_OP_*, or D_TEST_OP_NONE.
 * @param[in]     _left        the left value.
 * @param[in]     _right       the right value.
 * @param[in]     _left_text   the left, as written.
 * @param[in]     _right_text  the right, as written.
 * @param[in]     _file        the source file.
 * @param[in]     _line        the source line.
 * @return `_result`.
 */
static
bool
d_internal_test_match_record(
    struct dj_test_suite*         _suite,
    bool                          _result,
    const char*                   _text,
    int                           _op,
    const struct dj_test_operand* _left,
    const struct dj_test_operand* _right,
    const char*                   _left_text,
    const char*                   _right_text,
    const char*                   _file,
    int                           _line
)
{
    struct dj_test_suite* const suite = d_internal_test_suite_which(_suite);

    // values the run would throw away are not shown
    if (!d_test_suite_wants_values(suite,
                                   _result))
    {
        return d_internal_test_suite_count_values(suite,
                                                  _result,
                                                  _text,
                                                  NULL,
                                                  NULL,
                                                  _file,
                                                  _line);
    }

    char* const                       left   = d_internal_test_value_show(
                                                   suite,
                                                   _left);
    char* const                       right  = d_internal_test_value_show(
                                                   suite,
                                                   _right);
    const struct dj_test_check_values values =
    {
        _op,
        _left->kind,
        (_left_text) ? _left_text : "left",
        (_right_text) ? _right_text : "right",
        left,
        right
    };

    (void)d_internal_test_suite_count_values(suite,
                                             _result,
                                             _text,
                                             NULL,
                                             (left && right) ? &values : NULL,
                                             _file,
                                             _line);
    free(left);
    free(right);

    return _result;
}

/**
 * @brief Records a check that two doubles are near: its text says how near,
 *        and how far apart they were when they were not.
 *
 * @param[in,out] _suite      the suite given, or `NULL`.
 * @param[in]     _how        D_TEST_NEAR_*.
 * @param[in]     _result     whether they are near.
 * @param[in]     _a          one value.
 * @param[in]     _b          the other.
 * @param[in]     _tolerance  the tolerance.
 * @param[in]     _ulps       how many values apart, for D_TEST_NEAR_ULP.
 * @param[in]     _a_text     `_a` as written.
 * @param[in]     _b_text     `_b` as written.
 * @param[in]     _file       the source file.
 * @param[in]     _line       the source line.
 * @return `_result`.
 */
static
bool
d_internal_test_near_record(
    struct dj_test_suite* _suite,
    int                   _how,
    bool                  _result,
    double                _a,
    double                _b,
    double                _tolerance,
    dj_test_uint          _ulps,
    const char*           _a_text,
    const char*           _b_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand a        = {0};
    struct dj_test_operand b        = {0};
    char                   text[512] = {0};
    const char* const      x         = (_a_text) ? _a_text : "a";
    const char* const      y         = (_b_text) ? _b_text : "b";

    a.kind = D_TEST_VALUE_DBL;
    a.as.d = _a;
    b.kind = D_TEST_VALUE_DBL;
    b.as.d = _b;

    // how near, and how far apart a failure was
    if (_how == D_TEST_NEAR_ULP)
    {
        (void)snprintf(text,
                       sizeof(text),
                       (_result) ? "%s near %s within %g ulps"
                                 : "%s near %s within %g ulps (%llu apart)",
                       x,
                       y,
                       _tolerance,
                       (unsigned long long)_ulps);
    }
    else
    {
        (void)snprintf(text,
                       sizeof(text),
                       (_result) ? "%s near %s within %g%s"
                                 : "%s near %s within %g%s (off by %g)",
                       x,
                       y,
                       _tolerance,
                       (_how == D_TEST_NEAR_REL) ? " relative" : "",
                       d_internal_test_match_abs(_a - _b));
    }

    return d_internal_test_match_record(_suite,
                                        _result,
                                        text,
                                        D_TEST_OP_NONE,
                                        &a,
                                        &b,
                                        x,
                                        y,
                                        _file,
                                        _line);
}

/*
d_test_near_dbl
  Recorded with both values, and the tolerance in the check's text.
*/
bool
d_test_near_dbl(
    struct dj_test_suite* _suite,
    int                   _how,
    double                _a,
    double                _b,
    double                _tolerance,
    const char*           _a_text,
    const char*           _b_text,
    const char*           _file,
    int                   _line
)
{
    return d_internal_test_near_record(_suite,
                                       _how,
                                       d_test_is_near(_how,
                                                      _a,
                                                      _b,
                                                      _tolerance),
                                       _a,
                                       _b,
                                       _tolerance,
                                       d_test_ulps_dbl(_a,
                                                       _b),
                                       _a_text,
                                       _b_text,
                                       _file,
                                       _line);
}

/*
d_test_near_flt
  A count of floats for D_TEST_NEAR_ULP; otherwise as doubles.
*/
bool
d_test_near_flt(
    struct dj_test_suite* _suite,
    int                   _how,
    float                 _a,
    float                 _b,
    double                _tolerance,
    const char*           _a_text,
    const char*           _b_text,
    const char*           _file,
    int                   _line
)
{
    const dj_test_uint ulps   = d_test_ulps_flt(_a,
                                                _b);
    const bool         result =
        (_how == D_TEST_NEAR_ULP)
            ? ( (_a == _a)           &&
                (_b == _b)           &&
                (_tolerance >= 0.0)  &&
                ((double)ulps <= _tolerance) )
            : d_test_is_near(_how,
                             (double)_a,
                             (double)_b,
                             _tolerance);

    return d_internal_test_near_record(_suite,
                                       _how,
                                       result,
                                       (double)_a,
                                       (double)_b,
                                       _tolerance,
                                       ulps,
                                       _a_text,
                                       _b_text,
                                       _file,
                                       _line);
}

/**
 * @brief Records a check that a value is in a range: a failure shows the
 *        bound it crossed beside it, a pass the low bound.
 *
 * @param[in,out] _suite   the suite given, or `NULL`.
 * @param[in]     _result  whether it is in the range.
 * @param[in]     _high    whether it crossed the high bound.
 * @param[in]     _value   the value.
 * @param[in]     _low     the low bound.
 * @param[in]     _top     the high bound.
 * @param[in]     _texts   the value's, the low's and the high's texts.
 * @param[in]     _file    the source file.
 * @param[in]     _line    the source line.
 * @return `_result`.
 */
static
bool
d_internal_test_range_record(
    struct dj_test_suite*         _suite,
    bool                          _result,
    bool                          _high,
    const struct dj_test_operand* _value,
    const struct dj_test_operand* _low,
    const struct dj_test_operand* _top,
    const char* const*            _texts,
    const char*                   _file,
    int                           _line
)
{
    char              text[512] = {0};
    const char* const v         = (_texts[0]) ? _texts[0] : "value";
    const char* const lo        = (_texts[1]) ? _texts[1] : "low";
    const char* const hi        = (_texts[2]) ? _texts[2] : "high";

    (void)snprintf(text,
                   sizeof(text),
                   "%s in [%s, %s]",
                   v,
                   lo,
                   hi);

    return d_internal_test_match_record(_suite,
                                        _result,
                                        text,
                                        (_high) ? D_TEST_OP_LE : D_TEST_OP_GE,
                                        _value,
                                        (_high) ? _top : _low,
                                        v,
                                        (_high) ? hi : lo,
                                        _file,
                                        _line);
}

/*
d_test_in_range_int
  Both bounds included.
*/
bool
d_test_in_range_int(
    struct dj_test_suite* _suite,
    dj_test_int           _value,
    dj_test_int           _low,
    dj_test_int           _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand  v        = {0};
    struct dj_test_operand  lo       = {0};
    struct dj_test_operand  hi       = {0};
    const char* const       texts[3] = { _value_text, _low_text, _high_text };

    v.kind  = D_TEST_VALUE_INT;
    v.as.i  = _value;
    lo.kind = D_TEST_VALUE_INT;
    lo.as.i = _low;
    hi.kind = D_TEST_VALUE_INT;
    hi.as.i = _high;

    return d_internal_test_range_record(_suite,
                                        ( (_value >= _low) &&
                                          (_value <= _high) ),
                                        (_value > _high),
                                        &v,
                                        &lo,
                                        &hi,
                                        texts,
                                        _file,
                                        _line);
}

/*
d_test_in_range_uint
  Both bounds included.
*/
bool
d_test_in_range_uint(
    struct dj_test_suite* _suite,
    dj_test_uint          _value,
    dj_test_uint          _low,
    dj_test_uint          _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand  v        = {0};
    struct dj_test_operand  lo       = {0};
    struct dj_test_operand  hi       = {0};
    const char* const       texts[3] = { _value_text, _low_text, _high_text };

    v.kind  = D_TEST_VALUE_UINT;
    v.as.u  = _value;
    lo.kind = D_TEST_VALUE_UINT;
    lo.as.u = _low;
    hi.kind = D_TEST_VALUE_UINT;
    hi.as.u = _high;

    return d_internal_test_range_record(_suite,
                                        ( (_value >= _low) &&
                                          (_value <= _high) ),
                                        (_value > _high),
                                        &v,
                                        &lo,
                                        &hi,
                                        texts,
                                        _file,
                                        _line);
}

/*
d_test_in_range_dbl
  Both bounds included; a NaN is in no range, and shows the low bound.
*/
bool
d_test_in_range_dbl(
    struct dj_test_suite* _suite,
    double                _value,
    double                _low,
    double                _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
)
{
    struct dj_test_operand  v        = {0};
    struct dj_test_operand  lo       = {0};
    struct dj_test_operand  hi       = {0};
    const char* const       texts[3] = { _value_text, _low_text, _high_text };

    v.kind  = D_TEST_VALUE_DBL;
    v.as.d  = _value;
    lo.kind = D_TEST_VALUE_DBL;
    lo.as.d = _low;
    hi.kind = D_TEST_VALUE_DBL;
    hi.as.d = _high;

    return d_internal_test_range_record(_suite,
                                        ( (_value >= _low) &&
                                          (_value <= _high) ),
                                        (_value > _high),
                                        &v,
                                        &lo,
                                        &hi,
                                        texts,
                                        _file,
                                        _line);
}

/*
d_test_glob
  Backtracking only to the last *: the shortest run it takes is grown one
character at a time, which is enough for a glob.
*/
bool
d_test_glob(
    const char* _text,
    const char* _pattern
)
{
    const char* s     = _text;
    const char* p     = _pattern;
    const char* star  = NULL;
    const char* after = NULL;

    // nothing matches nothing
    if ( (!s) ||
         (!p) )
    {
        return false;
    }

    // each character of the text
    while (*s != '\0')
    {
        // a run: remember where, and take none of it yet
        if (*p == '*')
        {
            star  = ++p;
            after = s;

            continue;
        }

        // one character, or the next one itself
        if ( ( (*p == '?')       ||
               ( (*p == '\\')    &&
                 (p[1] != '\0')  &&
                 (p[1] == *s) )  ||
               ( (*p != '\\') &&
                 (*p == *s) ) ) &&
             (*p != '\0') )
        {
            p += (*p == '\\') ? 2 : 1;
            s++;

            continue;
        }

        // a mismatch after a run: the run takes one character more
        if (star)
        {
            p = star;
            s = ++after;

            continue;
        }

        return false;
    }

    // only runs may be left of the pattern
    while (*p == '*')
    {
        p++;
    }

    return (*p == '\0');
}

/*
d_test_str_is
  Contains by strstr; starts and ends by their lengths.
*/
bool
d_test_str_is(
    int         _how,
    const char* _text,
    const char* _pattern
)
{
    // nothing matches nothing
    if ( (!_text) ||
         (!_pattern) )
    {
        return false;
    }

    const size_t text    = strlen(_text);
    const size_t pattern = strlen(_pattern);

    switch (_how)
    {
        case D_TEST_STR_CONTAINS:
        {
            return (strstr(_text,
                           _pattern) != NULL);
        }

        case D_TEST_STR_STARTS:
        {
            return ( (pattern <= text) &&
                     (strncmp(_text,
                              _pattern,
                              pattern) == 0) );
        }

        case D_TEST_STR_ENDS:
        {
            return ( (pattern <= text) &&
                     (strcmp(_text + (text - pattern),
                             _pattern) == 0) );
        }

        case D_TEST_STR_GLOB:
        {
            return d_test_glob(_text,
                               _pattern);
        }

        default:
        {
            return false;
        }
    }
}

/*
d_test_str_match
  Recorded with both strings shown, the condition in the check's text.
*/
bool
d_test_str_match(
    struct dj_test_suite* _suite,
    int                   _how,
    const char*           _text,
    const char*           _pattern,
    const char*           _text_text,
    const char*           _pattern_text,
    const char*           _file,
    int                   _line
)
{
    static const char* const verbs[] = { "contains", "starts with",
                                         "ends with", "matches" };
    struct dj_test_operand   s         = {0};
    struct dj_test_operand   p         = {0};
    char                     text[512] = {0};
    const char* const        x         = (_text_text) ? _text_text : "text";
    const char* const        y         = (_pattern_text) ? _pattern_text
                                                         : "pattern";

    s.kind = D_TEST_VALUE_STR;
    s.as.s = _text;
    p.kind = D_TEST_VALUE_STR;
    p.as.s = _pattern;
    (void)snprintf(text,
                   sizeof(text),
                   "%s %s %s",
                   x,
                   ( (_how >= 0) &&
                     (_how <= D_TEST_STR_GLOB) ) ? verbs[_how] : "matches",
                   y);

    return d_internal_test_match_record(_suite,
                                        d_test_str_is(_how,
                                                      _text,
                                                      _pattern),
                                        text,
                                        D_TEST_OP_NONE,
                                        &s,
                                        &p,
                                        x,
                                        y,
                                        _file,
                                        _line);
}


//==============================================================================
// 21. RETRIES AND QUARANTINE
//==============================================================================

/**
 * @brief Whether a test's attempt ran past its time limit, as its end would
 *        hold it: a test held in a child process is held there.
 *
 * @param[in] _suite  the suite.
 * @param[in] _index  the test.
 * @return `true` when its time since its attempt started is over its limit.
 */
static
bool
d_internal_test_suite_over_limit(
    const struct dj_test_suite* _suite,
    size_t                      _index
)
{
    const struct dj_test_suite_node* const test = &_suite->nodes[_index];

    // unlimited, or held in its child
    if ( (test->limit_ms == 0)  ||
         (!test->clocked)       ||
         (_suite->options.timeout_mode == D_TEST_SUITE_TIMEOUT_ISOLATE) )
    {
        return false;
    }

    const uint64_t now = d_clock_ns();

    return ( (now >= test->started_ns) &&
             ( (now - test->started_ns) >
               ((uint64_t)test->limit_ms * 1000000u) ) );
}

/**
 * @brief Whether a test's attempt failed: a failed check of its own, or a
 *        return past its time limit; a skip is no failure.
 *
 * @param[in] _suite  the suite.
 * @param[in] _index  the test.
 * @param[in] _at     where the test stood before its first attempt.
 * @return `true` when the attempt failed.
 */
static
bool
d_internal_test_suite_attempt_failed(
    const struct dj_test_suite*                  _suite,
    size_t                                       _index,
    const struct dj_internal_test_suite_attempt* _at
)
{
    const struct dj_test_suite_node* const test = &_suite->nodes[_index];

    return ( (!test->skipped) &&
             ( (test->checks_failed > _at->checks_failed) ||
               (d_internal_test_suite_over_limit(_suite,
                                                 _index)) ) );
}

/**
 * @brief Keeps a test's first failure, for the note a flaky test gets: its
 *        attempt's first failed check, "TEXT at FILE:LINE", or its time
 *        limit.
 *
 * @param[in]     _suite  the suite.
 * @param[in,out] _at     where the test stood; its first failure is kept.
 */
static
void
d_internal_test_suite_first_failure(
    const struct dj_test_suite*            _suite,
    struct dj_internal_test_suite_attempt* _at
)
{
    // each of the attempt's records, to its first failed check
    for (size_t i = _at->records; i < _suite->record_count; i++)
    {
        const struct dj_test_suite_record* const record = &_suite->records[i];

        if ( (record->note) ||
             (record->result) )
        {
            continue;
        }

        // where it was made, when the macro knew
        if (record->file)
        {
            (void)snprintf(_at->first,
                           sizeof(_at->first),
                           "%s at %s:%d",
                           (record->text) ? record->text : "",
                           record->file,
                           record->line);
        }
        else
        {
            (void)snprintf(_at->first,
                           sizeof(_at->first),
                           "%s",
                           (record->text) ? record->text : "");
        }

        return;
    }

    (void)snprintf(_at->first,
                   sizeof(_at->first),
                   "%s",
                   "its time limit");

    return;
}

/**
 * @brief Drops the records a failed attempt made, from its first on.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _from   the attempt's first record.
 */
static
void
d_internal_test_suite_drop_records(
    struct dj_test_suite* _suite,
    size_t                _from
)
{
    // each record's own memory
    for (size_t i = _from; i < _suite->record_count; i++)
    {
        free(_suite->records[i].text);
        free(_suite->records[i].message);
        free(_suite->records[i].file);
        free(_suite->records[i].values);
    }

    _suite->record_count = (_from < _suite->record_count)
                               ? _from
                               : _suite->record_count;

    return;
}

/**
 * @brief Ends a failed attempt's scope and opens the next one's (test_scope.h),
 *        with every fake as new and a new leak mark, as the test's start did:
 *        what the next attempt changes and leaks is its own.
 *
 * @warning Allocates: free the result.
 *
 * @param[in,out] _suite  the suite, with the test open.
 * @param[in]     _index  the test.
 * @return the failed attempt's directory, when the run kept it; `NULL` for
 *         none.
 */
static
char*
d_internal_test_suite_rescope(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    struct dj_test_suite_node* const test = &_suite->nodes[_index];
    char*                            kept = NULL;

    // the failed attempt's fixtures, then its scope, its directory kept as
    // a failure's is
    d_test_fixtures_end(D_TEST_FIXTURE_TEST);

    if (test->scoped)
    {
        const char* const dir = d_test_scope_close(test->scope,
                                                   true,
                                                   _suite->options.keep_temp);

        kept         = d_internal_test_suite_strdup(_suite,
                                                    dir);
        test->scoped = false;
    }

    d_test_fakes_reset_for_test();
    test->leak_mark = (_suite->options.leak_check) ? d_test_leak_mark() : 0u;
    test->scope     = d_test_scope_open();
    test->scoped    = (test->scope != D_INTERNAL_TEST_SUITE_NONE);

    return kept;
}

/**
 * @brief Notes a hook that failed between a test's attempts: the retries
 *        end there, and its last attempt's failure stands.
 *
 * @param[in,out] _suite    the suite, with the test open.
 * @param[in]     _index    the test.
 * @param[in]     _what     "after_each" or "before_each".
 * @param[in]     _attempt  the attempt it came before or after, from 1.
 */
static
void
d_internal_test_suite_retry_hook_failed(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _what,
    size_t                _attempt
)
{
    char* const text = d_internal_test_suite_hook_text(
                           _suite,
                           _what,
                           "block",
                           d_internal_test_suite_block_name(_suite));

    // its after_each has run, and is not run again as the test ends
    _suite->nodes[_index].after_each_done = true;

    // a failed after_each is a failed check of the test's; a failed
    // before_each, a note, as no attempt followed it
    if (strcmp(_what,
               "after_each") == 0)
    {
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          (text) ? text : "after_each failed",
                                          NULL,
                                          NULL,
                                          0);
    }
    else
    {
        (void)d_test_suite_note(_suite,
                                "%s before attempt %lu: the test's failure "
                                "stands",
                                (text) ? text : "before_each failed",
                                (unsigned long)(_attempt + 1u));

        // with stop, the run ends
        if (_suite->options.hook_failure == D_TEST_SUITE_HOOK_STOP)
        {
            _suite->stopped = true;
        }
    }

    free(text);

    return;
}

/*
d_internal_test_suite_retry
  Between a failed attempt and the next: the failed one's after_each, its
scope ended and the next one's opened, the next one's before_each; and only
then is the test put back as it stood, so a hook that fails leaves the last
attempt's failure standing.
*/
static
bool
d_internal_test_suite_retry(
    struct dj_test_suite*                  _suite,
    struct dj_internal_test_suite_attempt* _at
)
{
    const size_t               index = _suite->open_test;
    struct dj_test_suite_node* test  = &_suite->nodes[index];

    // a pass, a skip or a guard, an expected failure, no retry left, or a
    // run that has stopped
    if ( (!d_internal_test_suite_attempt_failed(_suite,
                                                index,
                                                _at))  ||
         (test->guarded)                               ||
         (test->xfail)                                 ||
         (test->attempts >= _suite->options.retries)   ||
         (_suite->stopped) )
    {
        return false;
    }

    // the first failure, for a flaky test's note
    if (_at->first[0] == '\0')
    {
        d_internal_test_suite_first_failure(_suite,
                                            _at);
    }

    // the failed attempt's after_each
    if (!d_internal_test_suite_hook(_suite->block_hooks.after_each))
    {
        d_internal_test_suite_retry_hook_failed(_suite,
                                                index,
                                                "after_each",
                                                test->attempts + 1u);

        return false;
    }

    char* const kept = d_internal_test_suite_rescope(_suite,
                                                     index);

    // the next attempt's before_each
    if (!d_internal_test_suite_hook(_suite->block_hooks.before_each))
    {
        test = &_suite->nodes[index];
        d_internal_test_suite_retry_hook_failed(_suite,
                                                index,
                                                "before_each",
                                                test->attempts + 1u);

        // the directory kept, named
        if (kept)
        {
            (void)d_test_suite_note(_suite,
                                    "kept its temporary directory: %s",
                                    kept);
        }

        free(kept);

        return false;
    }

    // the test as it stood before its first attempt
    d_internal_test_suite_drop_records(_suite,
                                       _at->records);
    test                = &_suite->nodes[index];
    test->checks        = _at->checks;
    test->checks_failed = _at->checks_failed;
    test->snapshots     = _at->snapshots;
    test->planned       = _at->planned;
    test->plan          = _at->plan;
    test->attempts++;

    // the failed attempt's directory, named in a note the next retries keep
    if (kept)
    {
        (void)d_test_suite_note(_suite,
                                "attempt %lu kept its temporary directory: %s",
                                (unsigned long)test->attempts,
                                kept);
        _at->records = _suite->record_count;
        free(kept);
    }

    // its time, and its watch, start again
    test = &_suite->nodes[index];

    if (test->clocked)
    {
        test->started_ns = d_clock_ns();
    }

    d_internal_test_suite_watch(_suite,
                                index);

    return true;
}

/*
d_internal_test_suite_settle_flaky
  A test that ran more than once and passes at last: with flaky_fails, a
failed check says so, naming its first failure as its message; without, a
note. One that failed each time says so in a note, as its report shows its
last attempt alone.
*/
static
void
d_internal_test_suite_settle_flaky(
    struct dj_test_suite*                        _suite,
    const struct dj_internal_test_suite_attempt* _at
)
{
    const size_t               index    = _suite->open_test;
    struct dj_test_suite_node* test     = &_suite->nodes[index];
    char                       text[96] = {0};

    // run once, or skipped or guarded
    if ( (test->attempts == 0u)  ||
         (test->skipped)         ||
         (test->guarded) )
    {
        return;
    }

    // failing still: each attempt failed
    if ( (test->checks_failed != 0u)  ||
         (d_internal_test_suite_over_limit(_suite,
                                           index)) )
    {
        (void)d_test_suite_note(_suite,
                                "failed on each of its %lu attempts; its "
                                "first failure: %s",
                                (unsigned long)(test->attempts + 1u),
                                (_at->first[0] != '\0') ? _at->first
                                                        : "its first attempt");

        return;
    }

    test->outcome = D_TEST_OUTCOME_FLAKY;
    (void)snprintf(text,
                   sizeof(text),
                   "the test failed, then passed on attempt %lu of %lu",
                   (unsigned long)(test->attempts + 1u),
                   (unsigned long)(_suite->options.retries + 1u));

    // a flaky test fails the run, when the options say
    if (_suite->options.flaky_fails)
    {
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          text,
                                          (_at->first[0] != '\0') ? _at->first
                                                                  : NULL,
                                          NULL,
                                          0);

        return;
    }

    (void)d_test_suite_note(_suite,
                            "flaky: %s; its first failure: %s",
                            text,
                            (_at->first[0] != '\0') ? _at->first
                                                    : "its first attempt");

    return;
}

/**
 * @brief Whether the options' quarantine names a test: its path,
 *        module/block/test, as a filter's patterns pick it, tags and all.
 *
 * @param[in] _suite  the suite.
 * @param[in] _index  the test.
 * @return `true` when the test is in quarantine.
 */
static
bool
d_internal_test_suite_in_quarantine(
    const struct dj_test_suite* _suite,
    size_t                      _index
)
{
    const char* const list = _suite->options.quarantine;

    // no quarantine
    if ( (!list) ||
         (list[0] == '\0') )
    {
        return false;
    }

    return d_internal_test_suite_selected(
               list,
               NULL,
               d_internal_test_suite_above(_suite,
                                           _index,
                                           D_INTERNAL_TEST_SUITE_KIND_MODULE),
               d_internal_test_suite_above(_suite,
                                           _index,
                                           D_INTERNAL_TEST_SUITE_KIND_BLOCK),
               _suite->nodes[_index].name,
               _suite->nodes[_index].tags);
}

/*
d_internal_test_suite_settle_quarantine
  A failure in quarantine is told as skipped, its reason naming its first
failed check; its checks stay, so the report shows them.
*/
static
bool
d_internal_test_suite_settle_quarantine(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    // not in quarantine
    if (!d_internal_test_suite_in_quarantine(_suite,
                                             _index))
    {
        return false;
    }

    struct dj_internal_test_suite_attempt at;

    memset(&at,
           0,
           sizeof(at));

    // the test's records are the last: its first failed check names it, and
    // a test with none failed for want of a check
    at.records = _suite->record_count;

    while ( (at.records > 0u) &&
            (_suite->records[at.records - 1u].node == _index) )
    {
        at.records--;
    }

    d_internal_test_suite_first_failure(_suite,
                                        &at);

    struct dj_test_suite_node* const test = &_suite->nodes[_index];
    char* const                      reason = d_internal_test_suite_join(
        _suite,
        "quarantined:",
        (test->checks == 0u) ? "the test made no check" : at.first);

    test->skipped = true;
    test->outcome = D_TEST_OUTCOME_QUARANTINED;
    free(test->skip_reason);
    test->skip_reason = reason;

    return true;
}


//==============================================================================
// 22. FAKES
//==============================================================================

// dj_internal_test_fake_first
//   variable: the fakes the run holds, the last entered first.
static struct dj_test_fake_entry* dj_internal_test_fake_first = NULL;

// dj_internal_test_fake_order
//   variable: the fakes that took the calls, in order, while there is room.
static const struct dj_test_fake_entry*
dj_internal_test_fake_order[D_CFG_NORM(D_CFG_TEST_FAKE_CALL_HISTORY)];

// dj_internal_test_fake_order_count
//   variable: the calls the fakes took since the last reset of every fake.
static size_t dj_internal_test_fake_order_count = 0u;

/*
d_test_fake_enter
  A fake is entered at the head of the list, once: a constructor and a
first call may both ask.
*/
void
d_test_fake_enter(
    struct dj_test_fake_entry* _entry
)
{
    // parameter validation; or held already
    if ( (!_entry) ||
         (_entry->entered) )
    {
        return;
    }

    _entry->next                = dj_internal_test_fake_first;
    _entry->entered             = true;
    dj_internal_test_fake_first = _entry;

    return;
}

/*
d_test_fake_called
  The order keeps a call while it has room, and counts every one.
*/
void
d_test_fake_called(
    struct dj_test_fake_entry* _entry
)
{
    // parameter validation
    if (!_entry)
    {
        return;
    }

    // a worker thread's test beside others: a fake is the whole program's
    (void)d_test_jobs_refuses("it calls a fake");
    d_test_fake_enter(_entry);

    // kept, while there is room
    if (dj_internal_test_fake_order_count <
        (size_t)D_CFG_NORM(D_CFG_TEST_FAKE_CALL_HISTORY))
    {
        dj_internal_test_fake_order[dj_internal_test_fake_order_count] =
            _entry;
    }

    dj_internal_test_fake_order_count++;

    return;
}

/*
d_test_fake_calls
  Every call since the last reset of every fake, kept or not.
*/
size_t
d_test_fake_calls(void)
{
    return dj_internal_test_fake_order_count;
}

/*
d_test_fake_call
  A call past those taken, or past the order's room, has no fake.
*/
const struct dj_test_fake_entry*
d_test_fake_call(
    size_t _index
)
{
    return ( (_index < dj_internal_test_fake_order_count) &&
             (_index < (size_t)D_CFG_NORM(D_CFG_TEST_FAKE_CALL_HISTORY)) )
               ? dj_internal_test_fake_order[_index]
               : NULL;
}

/*
d_test_fake_reset
  The record zeroed whole: what the fake returns, and its custom function,
too.
*/
void
d_test_fake_reset(
    struct dj_test_fake_entry* _entry
)
{
    // parameter validation
    if ( (!_entry) ||
         (!_entry->record) )
    {
        return;
    }

    memset(_entry->record,
           0,
           _entry->size);

    return;
}

/*
d_test_fakes_reset
  Each fake held, and the order.
*/
void
d_test_fakes_reset(void)
{
    // each fake the run holds
    for (struct dj_test_fake_entry* at = dj_internal_test_fake_first;
         at;
         at = at->next)
    {
        d_test_fake_reset(at);
    }

    dj_internal_test_fake_order_count = 0u;

    return;
}

/*
d_test_fakes_reset_for_test
  Every test, a suite's run inside another test's too: the fakes are the
program's, and each test is promised them new.
*/
void
d_test_fakes_reset_for_test(void)
{
#if (D_INTERNAL_TEST_SUITE_FAKE_RESET != 0)
    // a worker thread's test beside others uses no fake, and resets none
    // under another's feet
    if (d_test_jobs_thread() != D_TEST_JOBS_BESIDE)
    {
        d_test_fakes_reset();
    }
#endif  // D_INTERNAL_TEST_SUITE_FAKE_RESET

    return;
}


//==============================================================================
// 23. FIXTURES
//==============================================================================

// D_INTERNAL_TEST_FIXTURE_*
//   constants: a fixture's state in its scope: down, setting up (its setup
// running), up, or failed (its setup did not hold).
#define D_INTERNAL_TEST_FIXTURE_DOWN     0
#define D_INTERNAL_TEST_FIXTURE_SETTING  1
#define D_INTERNAL_TEST_FIXTURE_UP       2
#define D_INTERNAL_TEST_FIXTURE_FAILED   3

// dj_internal_test_fixture_first
//   variable: the fixtures the run holds, the last entered first.
static struct dj_test_fixture* dj_internal_test_fixture_first = NULL;

// dj_internal_test_fixture_top
//   variable: the fixtures up or failed in their scopes, the last set up
// first, each `below` the next.
static D_INTERNAL_TEST_SUITE_PER_THREAD struct dj_test_fixture*
    dj_internal_test_fixture_top = NULL;

// dj_internal_test_fixture_setting
//   variable: the fixture whose setup is running, the innermost; or none.
static D_INTERNAL_TEST_SUITE_PER_THREAD struct dj_test_fixture*
    dj_internal_test_fixture_setting = NULL;

/**
 * @brief A scope's word.
 *
 * @param[in] _scope  D_TEST_FIXTURE_*.
 * @return "test", "block", "module" or "run".
 */
static
const char*
d_internal_test_fixture_scope_word(
    int _scope
)
{
    return (_scope == D_TEST_FIXTURE_TEST)   ? "test"
         : (_scope == D_TEST_FIXTURE_BLOCK)  ? "block"
         : (_scope == D_TEST_FIXTURE_MODULE) ? "module"
                                             : "run";
}

/**
 * @brief Marks the test being run unresolved, for a fixture that could not
 *        be up, and says so.
 *
 * @param[in] _why  why, the fixture named.
 * @return `false`, always: what an ask that failed returns.
 */
static
bool
d_internal_test_fixture_unresolved(
    const char* _why
)
{
    (void)d_internal_test_suite_mark(NULL,
                                     D_TEST_MARK_UNRESOLVED,
                                     _why);

    return false;
}

/**
 * @brief Tears a fixture down when it is up, and leaves it down.
 *
 * @param[in,out] _fixture  the fixture, out of the stack of those up.
 */
static
void
d_internal_test_fixture_down(
    struct dj_test_fixture* _fixture
)
{
    // its value back, when it was up
    if ( (_fixture->state == D_INTERNAL_TEST_FIXTURE_UP) &&
         (_fixture->teardown) )
    {
        _fixture->teardown(_fixture->value,
                           _fixture->context);
    }

    _fixture->state = D_INTERNAL_TEST_FIXTURE_DOWN;
    _fixture->value = NULL;
    _fixture->below = NULL;

    return;
}

/*
d_test_fixture_add
  A fixture entered twice, by its constructor and its maker, is held once;
another of the same name is refused.
*/
bool
d_test_fixture_add(
    struct dj_test_fixture* _fixture
)
{
    // parameter validation
    if ( (!_fixture)                              ||
         (!_fixture->name)                        ||
         (_fixture->name[0] == '\0')              ||
         (_fixture->scope < D_TEST_FIXTURE_TEST)  ||
         (_fixture->scope > D_TEST_FIXTURE_RUN) )
    {
        return false;
    }

    // held already, or its name another's
    if (_fixture->entered)
    {
        return true;
    }

    if (d_test_fixture_find(_fixture->name))
    {
        return false;
    }

    _fixture->next                 = dj_internal_test_fixture_first;
    _fixture->below                = NULL;
    _fixture->value                = NULL;
    _fixture->state                = D_INTERNAL_TEST_FIXTURE_DOWN;
    _fixture->entered              = true;
    dj_internal_test_fixture_first = _fixture;

    return true;
}

/*
d_test_fixture_find
  By the whole name.
*/
struct dj_test_fixture*
d_test_fixture_find(
    const char* _name
)
{
    // parameter validation
    if (!_name)
    {
        return NULL;
    }

    // each fixture the run holds
    for (struct dj_test_fixture* at = dj_internal_test_fixture_first;
         at;
         at = at->next)
    {
        if (strcmp(at->name,
                   _name) == 0)
        {
            return at;
        }
    }

    return NULL;
}

/*
d_test_fixture_use
  The scope rule comes first, so a fixture up already is still refused to
a wider one's setup; a failure is remembered on the stack, as a fixture up
is, until its scope ends.
*/
bool
d_test_fixture_use(
    const char* _name,
    void**      _value
)
{
    struct dj_test_fixture* const fixture = d_test_fixture_find(_name);
    struct dj_test_fixture* const asker   = dj_internal_test_fixture_setting;
    char                          why[192] = {0};

    if (_value)
    {
        *_value = NULL;
    }

    // a worker thread's test beside others: a fixture's value is the
    // process's
    if (d_test_jobs_refuses("it uses a fixture"))
    {
        return false;
    }

    // no fixture of the name
    if (!fixture)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "no fixture named %s",
                       (_name) ? _name : "(none)");

        return d_internal_test_fixture_unresolved(why);
    }

    // a narrower fixture, for a wider one's setup
    if ( (asker) &&
         (fixture->scope < asker->scope) )
    {
        (void)snprintf(why,
                       sizeof(why),
                       "the %s fixture %s cannot use the %s fixture %s",
                       d_internal_test_fixture_scope_word(asker->scope),
                       asker->name,
                       d_internal_test_fixture_scope_word(fixture->scope),
                       fixture->name);

        return d_internal_test_fixture_unresolved(why);
    }

    // up already in its scope
    if (fixture->state == D_INTERNAL_TEST_FIXTURE_UP)
    {
        if (_value)
        {
            *_value = fixture->value;
        }

        return true;
    }

    // failed already in its scope, or asked for by its own setup
    if (fixture->state != D_INTERNAL_TEST_FIXTURE_DOWN)
    {
        (void)snprintf(why,
                       sizeof(why),
                       (fixture->state == D_INTERNAL_TEST_FIXTURE_SETTING)
                           ? "fixture %s needs itself"
                           : "fixture %s's setup failed",
                       fixture->name);

        return d_internal_test_fixture_unresolved(why);
    }

    // set up now, its setup the innermost
    fixture->state                   = D_INTERNAL_TEST_FIXTURE_SETTING;
    fixture->value                   = NULL;
    dj_internal_test_fixture_setting = fixture;

    const bool held = (fixture->setup)
                          ? fixture->setup(&fixture->value,
                                           fixture->context)
                          : true;

    dj_internal_test_fixture_setting = asker;
    fixture->state                   = (held) ? D_INTERNAL_TEST_FIXTURE_UP
                                              : D_INTERNAL_TEST_FIXTURE_FAILED;
    fixture->value                   = (held) ? fixture->value : NULL;
    fixture->below                   = dj_internal_test_fixture_top;
    dj_internal_test_fixture_top     = fixture;

    // a setup that did not hold
    if (!held)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "fixture %s's setup failed",
                       fixture->name);

        return d_internal_test_fixture_unresolved(why);
    }

    if (_value)
    {
        *_value = fixture->value;
    }

    return true;
}

/*
d_test_fixture_value
  Only an up fixture has a value.
*/
void*
d_test_fixture_value(
    const char* _name
)
{
    const struct dj_test_fixture* const fixture = d_test_fixture_find(_name);

    return ( (fixture) &&
             (fixture->state == D_INTERNAL_TEST_FIXTURE_UP) )
               ? fixture->value
               : NULL;
}

/*
d_test_fixtures_end
  The stack holds fixtures of every scope in the order they were set up, so
a scope's are taken from anywhere in it, the last first, and the rest kept.
*/
void
d_test_fixtures_end(
    int _scope
)
{
    struct dj_test_fixture** at = &dj_internal_test_fixture_top;

    // each fixture up or failed, the last set up first
    while (*at)
    {
        struct dj_test_fixture* const one = *at;

        // of a wider scope: kept
        if (one->scope > _scope)
        {
            at = &one->below;

            continue;
        }

        *at = one->below;
        d_internal_test_fixture_down(one);
    }

    return;
}

/*
d_test_fixtures_top
  The stack's top, a mark to unwind to.
*/
struct dj_test_fixture*
d_test_fixtures_top(void)
{
    return dj_internal_test_fixture_top;
}

/*
d_test_fixtures_unwind
  What a child set up sits above the mark taken before it ran.
*/
void
d_test_fixtures_unwind(
    struct dj_test_fixture* _top
)
{
    // each fixture set up since the mark, the last first
    while ( (dj_internal_test_fixture_top) &&
            (dj_internal_test_fixture_top != _top) )
    {
        struct dj_test_fixture* const one = dj_internal_test_fixture_top;

        dj_internal_test_fixture_top = one->below;
        d_internal_test_fixture_down(one);
    }

    return;
}


//==============================================================================
// 24. CAPABILITY PROBES
//==============================================================================

// dj_internal_test_probe_first, dj_internal_test_probe_last
//   variables: the probes the run holds, in the order they were entered.
static struct dj_test_probe* dj_internal_test_probe_first = NULL;
static struct dj_test_probe* dj_internal_test_probe_last  = NULL;

// dj_internal_test_probe_assume, dj_internal_test_probe_deny
//   variables: the run's forced answers, copied; NULL for none.
static char* dj_internal_test_probe_assume = NULL;
static char* dj_internal_test_probe_deny   = NULL;

// dj_internal_test_probe_unknown_fails
//   variable: whether a test that asks for an unknown name fails.
static bool dj_internal_test_probe_unknown_fails =
    (D_INTERNAL_TEST_SUITE_UNKNOWN_PROBE_FAILS != 0);

// dj_internal_test_probe_unknown
//   variable: the reason of the last answer to a name no probe has.
static D_INTERNAL_TEST_SUITE_PER_THREAD char
    dj_internal_test_probe_unknown[D_TEST_PROBE_WHY_SIZE] = {0};

// D_INTERNAL_TEST_PROBE_NAME_MAX
//   constant: the longest name a probe may have.
#define D_INTERNAL_TEST_PROBE_NAME_MAX  63u

// dj_internal_test_probe_fixed
//   struct: a built-in probe whose answer the build fixes: whether it holds,
// and what each answer says.
struct dj_internal_test_probe_fixed
{
    bool        holds;
    const char* yes;
    const char* no;
};

/**
 * @brief Writes a probe's reason, cut to its room.
 *
 * @param[out] _why   the room.
 * @param[in]  _size  its size.
 * @param[in]  _text  the reason.
 */
static
void
d_internal_test_probe_say(
    char*       _why,
    size_t      _size,
    const char* _text
)
{
    // no room to write in
    if ( (!_why) ||
         (_size == 0u) )
    {
        return;
    }

    (void)snprintf(_why,
                   _size,
                   "%s",
                   (_text) ? _text : "");

    return;
}

/**
 * @brief Writes a probe's reason for a call that failed: the call and what
 *        errno says.
 *
 * @param[out] _why    the room.
 * @param[in]  _size   its size.
 * @param[in]  _call   the call, as "bind".
 * @param[in]  _error  errno, as the call left it.
 */
static
void
d_internal_test_probe_failed(
    char*       _why,
    size_t      _size,
    const char* _call,
    int         _error
)
{
    char reason[96] = {0};

    d_internal_test_suite_reason(_error,
                                 reason,
                                 sizeof(reason));
    (void)snprintf(_why,
                   _size,
                   "%s: %s",
                   _call,
                   reason);

    return;
}

/**
 * @brief A built-in probe the build answers: its context's.
 *
 * @param[in]  _context  its struct dj_internal_test_probe_fixed.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it holds.
 */
static
bool
d_internal_test_probe_fixed(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const struct dj_internal_test_probe_fixed* const fixed =
        (const struct dj_internal_test_probe_fixed*)_context;

    d_internal_test_probe_say(_why,
                              _size,
                              (fixed->holds) ? fixed->yes : fixed->no);

    return fixed->holds;
}

#if D_TEST_SUITE_HAS_WATCHDOG
    /**
     * @brief The thread the threads probe starts: it returns at once.
     *
     * @param[in] _arg  nothing.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    d_internal_test_probe_thread(
        void* _arg
    )
    {
        (void)_arg;

        return D_THREAD_SUCCESS;
    }
#endif  // D_TEST_SUITE_HAS_WATCHDOG

/**
 * @brief The threads probe: a thread starts and is joined, where the build
 *        has the watchdog's threads; else what the platform says.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether a thread can be started.
 */
static
bool
d_internal_test_probe_threads(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    (void)_context;

#if D_TEST_SUITE_HAS_WATCHDOG
    dj_thread_t thread;

    // one started, then joined
    if (d_thread_create(&thread,
                        d_internal_test_probe_thread,
                        NULL) != 0)
    {
        d_internal_test_probe_say(_why,
                                  _size,
                                  "d_thread_create could not start one");

        return false;
    }

    (void)d_thread_join(thread,
                        NULL);
    d_internal_test_probe_say(_why,
                              _size,
                              "a thread started and was joined");

    return true;
#else
    d_internal_test_probe_say(_why,
                              _size,
                              (D_INTERNAL_TEST_PROBE_THREADS)
                                  ? "the platform has threads"
                                  : "the platform has no threads");

    return (D_INTERNAL_TEST_PROBE_THREADS != 0);
#endif  // D_TEST_SUITE_HAS_WATCHDOG
}

#if D_INTERNAL_TEST_PROBE_WIN32
    // fn_test_probe_wsa_startup, ..._cleanup, ..._socket, ..._bind,
    // ..._close, ..._error
    //   function pointers: Winsock's calls, taken from ws2_32.dll as a probe
    // asks, so no program links it.
    typedef int    (WSAAPI* fn_test_probe_wsa_startup)(WORD, LPWSADATA);
    typedef int    (WSAAPI* fn_test_probe_wsa_cleanup)(void);
    typedef SOCKET (WSAAPI* fn_test_probe_wsa_socket)(int, int, int);
    typedef int    (WSAAPI* fn_test_probe_wsa_bind)(SOCKET,
                                                    const struct sockaddr*,
                                                    int);
    typedef int    (WSAAPI* fn_test_probe_wsa_close)(SOCKET);
    typedef int    (WSAAPI* fn_test_probe_wsa_error)(void);

    /**
     * @brief Binds a TCP socket of a family to its loopback address, through
     *        Winsock loaded for the ask.
     *
     * @param[in]  _family   AF_INET or AF_INET6.
     * @param[in]  _address  the address, its family's sockaddr.
     * @param[in]  _length   its size.
     * @param[out] _why      receives the reason.
     * @param[in]  _size     the room at `_why`.
     * @return whether it bound.
     */
    static
    bool
    d_internal_test_probe_bind_at(
        int                    _family,
        const struct sockaddr* _address,
        int                    _length,
        char*                  _why,
        size_t                 _size
    )
    {
        HMODULE const ws   = LoadLibraryA("ws2_32.dll");
        bool          held = false;

        // no Winsock
        if (!ws)
        {
            d_internal_test_probe_say(_why,
                                      _size,
                                      "ws2_32.dll could not be loaded");

            return false;
        }

        const fn_test_probe_wsa_startup startup =
            (fn_test_probe_wsa_startup)(void (*)(void))GetProcAddress(
                ws, "WSAStartup");
        const fn_test_probe_wsa_cleanup cleanup =
            (fn_test_probe_wsa_cleanup)(void (*)(void))GetProcAddress(
                ws, "WSACleanup");
        const fn_test_probe_wsa_socket make =
            (fn_test_probe_wsa_socket)(void (*)(void))GetProcAddress(
                ws, "socket");
        const fn_test_probe_wsa_bind bind_to =
            (fn_test_probe_wsa_bind)(void (*)(void))GetProcAddress(
                ws, "bind");
        const fn_test_probe_wsa_close close_one =
            (fn_test_probe_wsa_close)(void (*)(void))GetProcAddress(
                ws, "closesocket");
        const fn_test_probe_wsa_error error =
            (fn_test_probe_wsa_error)(void (*)(void))GetProcAddress(
                ws, "WSAGetLastError");
        WSADATA data;

        // every call found, and Winsock started
        if ( (startup)    &&
             (cleanup)    &&
             (make)       &&
             (bind_to)    &&
             (close_one)  &&
             (error)      &&
             (startup(MAKEWORD(2, 2), &data) == 0) )
        {
            const SOCKET one = make(_family, SOCK_STREAM, 0);

            held = ( (one != INVALID_SOCKET) &&
                     (bind_to(one, _address, _length) == 0) );

            // bound, or Winsock's error
            if (held)
            {
                d_internal_test_probe_say(_why,
                                          _size,
                                          "a TCP socket bound its loopback "
                                          "address");
            }
            else
            {
                (void)snprintf(_why,
                               _size,
                               "socket or bind failed: WSA error %d",
                               error());
            }

            // the socket, then Winsock
            if (one != INVALID_SOCKET)
            {
                (void)close_one(one);
            }

            (void)cleanup();
        }
        else
        {
            d_internal_test_probe_say(_why,
                                      _size,
                                      "Winsock could not be started");
        }

        (void)FreeLibrary(ws);

        return held;
    }
#elif D_INTERNAL_TEST_PROBE_POSIX
    /**
     * @brief Binds a TCP socket of a family to its loopback address.
     *
     * @param[in]  _family   AF_INET or AF_INET6.
     * @param[in]  _address  the address, its family's sockaddr.
     * @param[in]  _length   its size.
     * @param[out] _why      receives the reason.
     * @param[in]  _size     the room at `_why`.
     * @return whether it bound.
     */
    static
    bool
    d_internal_test_probe_bind_at(
        int                    _family,
        const struct sockaddr* _address,
        int                    _length,
        char*                  _why,
        size_t                 _size
    )
    {
        const int one = socket(_family,
                               SOCK_STREAM,
                               0);

        // no socket of the family
        if (one < 0)
        {
            d_internal_test_probe_failed(_why,
                                         _size,
                                         "socket",
                                         errno);

            return false;
        }

        const int bound = bind(one,
                               _address,
                               (socklen_t)_length);
        const int error = errno;

        (void)d_file_close_fd(one);

        // the address taken, or refused
        if (bound != 0)
        {
            d_internal_test_probe_failed(_why,
                                         _size,
                                         "bind",
                                         error);

            return false;
        }

        d_internal_test_probe_say(_why,
                                  _size,
                                  "a TCP socket bound its loopback address");

        return true;
    }
#endif  // the sockets

/**
 * @brief The ipv4 and ipv6 probes: a TCP socket binds to 127.0.0.1, or to
 *        ::1, at a port the system picks.
 *
 * @param[in]  _context  a pointer to its family's flag: 6 for IPv6.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it bound.
 */
static
bool
d_internal_test_probe_loopback(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const bool six = (*(const int*)_context == 6);

#if ( D_INTERNAL_TEST_PROBE_WIN32 || D_INTERNAL_TEST_PROBE_POSIX )
    // IPv6's ::1
    if (six)
    {
        struct sockaddr_in6 at;

        memset(&at,
               0,
               sizeof(at));
        at.sin6_family           = AF_INET6;
        at.sin6_addr.s6_addr[15] = 1u;

        return d_internal_test_probe_bind_at(AF_INET6,
                                             (const struct sockaddr*)&at,
                                             (int)sizeof(at),
                                             _why,
                                             _size);
    }

    struct sockaddr_in at;

    // IPv4's 127.0.0.1, written byte by byte, in network order
    memset(&at,
           0,
           sizeof(at));
    at.sin_family                     = AF_INET;
    ((unsigned char*)&at.sin_addr)[0] = 127u;
    ((unsigned char*)&at.sin_addr)[3] = 1u;

    return d_internal_test_probe_bind_at(AF_INET,
                                         (const struct sockaddr*)&at,
                                         (int)sizeof(at),
                                         _why,
                                         _size);
#else
    (void)six;
    d_internal_test_probe_say(_why,
                              _size,
                              "the build has no sockets");

    return false;
#endif  // the sockets
}

/**
 * @brief A path in the temporary directory, its name made from `_name` and
 *        six characters a new file takes: the file made, then closed.
 *
 * @param[out] _path  receives the path.
 * @param[in]  _size  its room.
 * @param[in]  _name  the name's start.
 * @param[out] _why   receives the reason when no file could be made.
 * @param[in]  _room  the room at `_why`.
 * @return `true` when the file was made; the caller removes it.
 */
static
bool
d_internal_test_probe_temp_file(
    char*       _path,
    size_t      _size,
    const char* _name,
    char*       _why,
    size_t      _room
)
{
    char dir[512]  = {0};
    char name[64]  = {0};

    // the directory
    if (!d_dir_temp(dir,
                    sizeof(dir)))
    {
        d_internal_test_probe_failed(_why,
                                     _room,
                                     "d_dir_temp",
                                     errno);

        return false;
    }

    (void)snprintf(name,
                   sizeof(name),
                   "%sXXXXXX",
                   _name);

    // the path, then the file
    if (!d_dir_entry_path(_path,
                          _size,
                          dir,
                          name))
    {
        d_internal_test_probe_failed(_why,
                                     _room,
                                     "d_dir_entry_path",
                                     errno);

        return false;
    }

    const int fd = d_file_temp_create(_path);

    // no file made
    if (fd < 0)
    {
        d_internal_test_probe_failed(_why,
                                     _room,
                                     "d_file_temp_create",
                                     errno);

        return false;
    }

    (void)d_file_close_fd(fd);

    return true;
}

/**
 * @brief The temp_dir probe: a file can be made, and removed, in the
 *        temporary directory.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it could.
 */
static
bool
d_internal_test_probe_temp_dir(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    char path[600] = {0};

    (void)_context;

    // a file made, then removed
    if (!d_internal_test_probe_temp_file(path,
                                         sizeof(path),
                                         "dtest_probe_",
                                         _why,
                                         _size))
    {
        return false;
    }

    (void)d_file_remove(path);
    d_internal_test_probe_say(_why,
                              _size,
                              "a file was made in the temporary directory");

    return true;
}

/**
 * @brief The case_sensitive_fs probe: a file made in the temporary
 *        directory is not found under its name in capitals.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether the names differ.
 */
static
bool
d_internal_test_probe_case(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    char         path[600]  = {0};
    char         upper[600] = {0};
    const size_t fixed      = strlen("dtest_probe_case_");
    size_t       start      = 0u;

    (void)_context;

    // a file to look for
    if (!d_internal_test_probe_temp_file(path,
                                         sizeof(path),
                                         "dtest_probe_case_",
                                         _why,
                                         _size))
    {
        return false;
    }

    memcpy(upper,
           path,
           sizeof(path));
    start = strlen(upper) - 6u - fixed;

    // its name's fixed part in capitals; the suffix has no capitals
    for (size_t i = start; i < start + fixed; i++)
    {
        upper[i] = ( (upper[i] >= 'a') &&
                     (upper[i] <= 'z') )
                       ? (char)(upper[i] - 'a' + 'A')
                       : upper[i];
    }

    const bool found = (d_file_exists(upper) != 0);

    (void)d_file_remove(path);
    d_internal_test_probe_say(_why,
                              _size,
                              (found) ? "a name in capitals finds the same file"
                                      : "a name in capitals finds no file");

    return !found;
}

/**
 * @brief The symlinks probe: a symbolic link to a file can be made in the
 *        temporary directory.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it could.
 */
static
bool
d_internal_test_probe_symlinks(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    (void)_context;

#if D_FILE_LINK_IS_AVAILABLE
    char path[600] = {0};
    char link[610] = {0};

    // a file to point at
    if (!d_internal_test_probe_temp_file(path,
                                         sizeof(path),
                                         "dtest_probe_link_",
                                         _why,
                                         _size))
    {
        return false;
    }

    (void)snprintf(link,
                   sizeof(link),
                   "%s.lnk",
                   path);

    const bool made  = (d_file_symlink(path,
                                       link) == 0);
    const int  error = errno;
    const bool is    = ( (made) &&
                         (d_file_is_symlink(link) != 0) );

    // the link, then the file
    if (made)
    {
        (void)d_file_remove(link);
    }

    (void)d_file_remove(path);

    // made, or refused
    if (!made)
    {
        d_internal_test_probe_failed(_why,
                                     _size,
                                     "d_file_symlink",
                                     error);

        return false;
    }

    d_internal_test_probe_say(_why,
                              _size,
                              (is) ? "a link was made and read as one"
                                   : "a link was made but is not read as one");

    return is;
#else
    d_internal_test_probe_say(_why,
                              _size,
                              "the build has no symbolic links");

    return false;
#endif  // D_FILE_LINK_IS_AVAILABLE
}

#if D_INTERNAL_TEST_PROBE_WIN32
    // fn_test_probe_open_token, fn_test_probe_token_info
    //   function pointers: advapi32's calls, taken as the root probe asks.
    typedef BOOL (WINAPI* fn_test_probe_open_token)(HANDLE, DWORD, PHANDLE);
    typedef BOOL (WINAPI* fn_test_probe_token_info)(HANDLE,
                                                    TOKEN_INFORMATION_CLASS,
                                                    LPVOID,
                                                    DWORD,
                                                    PDWORD);
#endif  // D_INTERNAL_TEST_PROBE_WIN32

/**
 * @brief The root probe: the process runs as root (its effective user id is
 *        0), or, on Windows, with an elevated token.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it does.
 */
static
bool
d_internal_test_probe_root(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    bool root = false;

    (void)_context;

#if D_INTERNAL_TEST_PROBE_WIN32
    HMODULE const    advapi = LoadLibraryA("advapi32.dll");
    HANDLE           token  = NULL;
    TOKEN_ELEVATION  raised;
    DWORD            got    = 0;

    // the token's elevation, asked through advapi32
    if (advapi)
    {
        const fn_test_probe_open_token open_token =
            (fn_test_probe_open_token)(void (*)(void))GetProcAddress(
                advapi, "OpenProcessToken");
        const fn_test_probe_token_info token_info =
            (fn_test_probe_token_info)(void (*)(void))GetProcAddress(
                advapi, "GetTokenInformation");

        memset(&raised,
               0,
               sizeof(raised));

        if ( (open_token)  &&
             (token_info)  &&
             (open_token(GetCurrentProcess(), TOKEN_QUERY, &token)) )
        {
            root = ( (token_info(token,
                                 TokenElevation,
                                 &raised,
                                 (DWORD)sizeof(raised),
                                 &got)) &&
                     (raised.TokenIsElevated != 0) );
            (void)CloseHandle(token);
        }

        (void)FreeLibrary(advapi);
    }

    d_internal_test_probe_say(_why,
                              _size,
                              (root) ? "the process's token is elevated"
                                     : "the process's token is not elevated");
#elif D_INTERNAL_TEST_PROBE_POSIX
    root = (geteuid() == 0);
    d_internal_test_probe_say(_why,
                              _size,
                              (root) ? "the effective user id is 0"
                                     : "the effective user id is not 0");
#else
    d_internal_test_probe_say(_why,
                              _size,
                              "the build cannot ask who runs it");
#endif  // the platform

    return root;
}

/**
 * @brief The terminal probe: the standard output is a terminal, as
 *        d_file_is_terminal says.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether it is.
 */
static
bool
d_internal_test_probe_terminal(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const bool is = (d_file_is_terminal(1) == 1);

    (void)_context;
    d_internal_test_probe_say(_why,
                              _size,
                              (is) ? "the standard output is a terminal"
                                   : "the standard output is not a terminal");

    return is;
}

/**
 * @brief The debugger probe: a debugger is attached, as
 *        d_test_suite_debugger_attached says.
 *
 * @param[in]  _context  nothing.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether one is.
 */
static
bool
d_internal_test_probe_debugger(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const bool is = d_test_suite_debugger_attached();

    (void)_context;
    d_internal_test_probe_say(_why,
                              _size,
                              (is) ? "a debugger is attached"
                                   : "no debugger is attached");

    return is;
}

/**
 * @brief The 32bit and 64bit probes: a pointer's width.
 *
 * @param[in]  _context  a pointer to the width asked, in bits.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether a pointer is that wide.
 */
static
bool
d_internal_test_probe_bits(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const size_t bits = sizeof(void*) * 8u;

    (void)snprintf(_why,
                   _size,
                   "pointers are %lu bits",
                   (unsigned long)bits);

    return (bits == (size_t)*(const int*)_context);
}

/**
 * @brief The little_endian and big_endian probes: the order of a word's
 *        bytes in memory.
 *
 * @param[in]  _context  a pointer to 1 for little-endian, 2 for big-endian.
 * @param[out] _why      receives its reason.
 * @param[in]  _size     the room at `_why`.
 * @return whether the processor's order is the one asked.
 */
static
bool
d_internal_test_probe_endian(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    const unsigned int  word  = 1u;
    const unsigned char first = *(const unsigned char*)&word;
    const int           order = (first == 1u) ? 1 : 2;

    d_internal_test_probe_say(_why,
                              _size,
                              (order == 1) ? "the low byte comes first"
                                           : "the high byte comes first");

    return (order == *(const int*)_context);
}

// the built-in probes' contexts: the build's facts, and the widths, orders
// and families asked
static struct dj_internal_test_probe_fixed dj_internal_test_probe_fork =
    { (D_INTERNAL_TEST_PROBE_FORK != 0),
      "the platform has fork", "the platform has no fork" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_isolate =
    { (D_TEST_SUITE_HAS_ISOLATE != 0),
      "the isolate mode is built", "the isolate mode is not built" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_windows =
    { (D_INTERNAL_TEST_PROBE_IS_WINDOWS != 0),
      "the build is for Windows", "the build is not for Windows" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_posix =
    { (D_INTERNAL_TEST_PROBE_POSIX != 0),
      "the build is for a POSIX system", "the build is not for POSIX" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_linux =
    { (D_INTERNAL_TEST_PROBE_IS_LINUX != 0),
      "the build is for Linux", "the build is not for Linux" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_macos =
    { (D_INTERNAL_TEST_PROBE_IS_MACOS != 0),
      "the build is for macOS", "the build is not for macOS" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_bsd =
    { (D_INTERNAL_TEST_PROBE_IS_BSD != 0),
      "the build is for a BSD", "the build is not for a BSD" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_gcc =
    { (D_INTERNAL_TEST_PROBE_IS_GCC != 0),
      "GCC compiled it", "GCC did not compile it" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_clang =
    { (D_INTERNAL_TEST_PROBE_IS_CLANG != 0),
      "Clang compiled it", "Clang did not compile it" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_msvc =
    { (D_INTERNAL_TEST_PROBE_IS_MSVC != 0),
      "MSVC compiled it", "MSVC did not compile it" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_x86 =
    { (D_INTERNAL_TEST_PROBE_IS_X86 != 0),
      "the build is for 32-bit x86", "the build is not for 32-bit x86" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_x86_64 =
    { (D_INTERNAL_TEST_PROBE_IS_X86_64 != 0),
      "the build is for x86-64", "the build is not for x86-64" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_arm =
    { (D_INTERNAL_TEST_PROBE_IS_ARM != 0),
      "the build is for 32-bit ARM", "the build is not for 32-bit ARM" };
static struct dj_internal_test_probe_fixed dj_internal_test_probe_arm64 =
    { (D_INTERNAL_TEST_PROBE_IS_ARM64 != 0),
      "the build is for ARM64", "the build is not for ARM64" };
static int dj_internal_test_probe_four  = 4;
static int dj_internal_test_probe_six   = 6;
static int dj_internal_test_probe_32    = 32;
static int dj_internal_test_probe_64    = 64;
static int dj_internal_test_probe_low   = 1;
static int dj_internal_test_probe_high  = 2;

// D_INTERNAL_TEST_PROBE_ROW
//   macro: a built-in probe's row: its name, what it tells, its question
// and its context.
#define D_INTERNAL_TEST_PROBE_ROW(_name, _brief, _fn, _context)               \
    { (_name), (_brief), (_fn), (_context), NULL, D_TEST_PROBE_UNASKED,       \
      D_TEST_PROBE_ASKED, { 0 }, true }

// dj_internal_test_probes
//   variable: DTest's own probes, test_probe.h's section 1.4.
static struct dj_test_probe dj_internal_test_probes[] =
{
    D_INTERNAL_TEST_PROBE_ROW("threads",
                              "a thread can be started",
                              d_internal_test_probe_threads, NULL),
    D_INTERNAL_TEST_PROBE_ROW("fork",
                              "a process can fork",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_fork),
    D_INTERNAL_TEST_PROBE_ROW("isolate",
                              "the isolate mode is built",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_isolate),
    D_INTERNAL_TEST_PROBE_ROW("ipv4",
                              "a TCP socket binds to 127.0.0.1",
                              d_internal_test_probe_loopback,
                              &dj_internal_test_probe_four),
    D_INTERNAL_TEST_PROBE_ROW("ipv6",
                              "a TCP socket binds to ::1",
                              d_internal_test_probe_loopback,
                              &dj_internal_test_probe_six),
    D_INTERNAL_TEST_PROBE_ROW("symlinks",
                              "a symbolic link can be made",
                              d_internal_test_probe_symlinks, NULL),
    D_INTERNAL_TEST_PROBE_ROW("case_sensitive_fs",
                              "the temporary directory tells case apart",
                              d_internal_test_probe_case, NULL),
    D_INTERNAL_TEST_PROBE_ROW("temp_dir",
                              "a file can be made in the temporary directory",
                              d_internal_test_probe_temp_dir, NULL),
    D_INTERNAL_TEST_PROBE_ROW("root",
                              "the process runs as root or an elevated "
                              "administrator",
                              d_internal_test_probe_root, NULL),
    D_INTERNAL_TEST_PROBE_ROW("terminal",
                              "the standard output is a terminal",
                              d_internal_test_probe_terminal, NULL),
    D_INTERNAL_TEST_PROBE_ROW("debugger",
                              "a debugger is attached",
                              d_internal_test_probe_debugger, NULL),
    D_INTERNAL_TEST_PROBE_ROW("windows",
                              "the build is for Windows",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_windows),
    D_INTERNAL_TEST_PROBE_ROW("posix",
                              "the build is for a POSIX system",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_posix),
    D_INTERNAL_TEST_PROBE_ROW("linux",
                              "the build is for Linux",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_linux),
    D_INTERNAL_TEST_PROBE_ROW("macos",
                              "the build is for macOS",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_macos),
    D_INTERNAL_TEST_PROBE_ROW("bsd",
                              "the build is for a BSD",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_bsd),
    D_INTERNAL_TEST_PROBE_ROW("gcc",
                              "GCC compiled it",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_gcc),
    D_INTERNAL_TEST_PROBE_ROW("clang",
                              "Clang compiled it",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_clang),
    D_INTERNAL_TEST_PROBE_ROW("msvc",
                              "MSVC compiled it",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_msvc),
    D_INTERNAL_TEST_PROBE_ROW("x86",
                              "the processor is 32-bit x86",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_x86),
    D_INTERNAL_TEST_PROBE_ROW("x86_64",
                              "the processor is x86-64",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_x86_64),
    D_INTERNAL_TEST_PROBE_ROW("arm",
                              "the processor is 32-bit ARM",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_arm),
    D_INTERNAL_TEST_PROBE_ROW("arm64",
                              "the processor is ARM64",
                              d_internal_test_probe_fixed,
                              &dj_internal_test_probe_arm64),
    D_INTERNAL_TEST_PROBE_ROW("32bit",
                              "pointers are 32 bits",
                              d_internal_test_probe_bits,
                              &dj_internal_test_probe_32),
    D_INTERNAL_TEST_PROBE_ROW("64bit",
                              "pointers are 64 bits",
                              d_internal_test_probe_bits,
                              &dj_internal_test_probe_64),
    D_INTERNAL_TEST_PROBE_ROW("little_endian",
                              "the processor is little-endian",
                              d_internal_test_probe_endian,
                              &dj_internal_test_probe_low),
    D_INTERNAL_TEST_PROBE_ROW("big_endian",
                              "the processor is big-endian",
                              d_internal_test_probe_endian,
                              &dj_internal_test_probe_high)
};

// D_INTERNAL_TEST_PROBE_BUILT_IN
//   constant: how many probes DTest has of its own.
#define D_INTERNAL_TEST_PROBE_BUILT_IN                                         \
    (sizeof(dj_internal_test_probes) / sizeof(dj_internal_test_probes[0]))

/**
 * @brief Whether a text is a probe's name: 1 to 63 letters, digits, '_',
 *        '-' and '.'.
 *
 * @param[in] _name  the text; may be `NULL`.
 * @return `true` when it is one.
 */
static
bool
d_internal_test_probe_named(
    const char* _name
)
{
    size_t length = 0u;

    // nothing
    if ( (!_name) ||
         (_name[0] == '\0') )
    {
        return false;
    }

    // each character one a name may hold
    for (length = 0u; _name[length] != '\0'; length++)
    {
        const char c = _name[length];

        if ( (!( (c >= 'a') && (c <= 'z') ))  &&
             (!( (c >= 'A') && (c <= 'Z') ))  &&
             (!( (c >= '0') && (c <= '9') ))  &&
             (c != '_')                       &&
             (c != '-')                       &&
             (c != '.') )
        {
            return false;
        }
    }

    return (length <= D_INTERNAL_TEST_PROBE_NAME_MAX);
}

/*
d_test_probe_add
  A probe entered twice is held once; a second probe of a name is refused.
*/
bool
d_test_probe_add(
    struct dj_test_probe* _probe
)
{
    // parameter validation
    if ( (!_probe) ||
         (!d_internal_test_probe_named(_probe->name)) )
    {
        return false;
    }

    // already held
    if (_probe->entered)
    {
        return true;
    }

    // a name another probe has
    if (d_test_probe_find(_probe->name))
    {
        return false;
    }

    _probe->next    = NULL;
    _probe->answer  = D_TEST_PROBE_UNASKED;
    _probe->source  = D_TEST_PROBE_ASKED;
    _probe->why[0]  = '\0';
    _probe->entered = true;

    // last in the run's order
    if (dj_internal_test_probe_last)
    {
        dj_internal_test_probe_last->next = _probe;
    }
    else
    {
        dj_internal_test_probe_first = _probe;
    }

    dj_internal_test_probe_last = _probe;

    return true;
}

/*
d_test_probe_find
  DTest's own first, so a test's probe cannot hide one of them.
*/
struct dj_test_probe*
d_test_probe_find(
    const char* _name
)
{
    // parameter validation
    if (!_name)
    {
        return NULL;
    }

    // DTest's own
    for (size_t i = 0u; i < D_INTERNAL_TEST_PROBE_BUILT_IN; i++)
    {
        if (strcmp(dj_internal_test_probes[i].name,
                   _name) == 0)
        {
            return &dj_internal_test_probes[i];
        }
    }

    // the run's, as entered
    for (struct dj_test_probe* one = dj_internal_test_probe_first;
         one;
         one = one->next)
    {
        if (strcmp(one->name,
                   _name) == 0)
        {
            return one;
        }
    }

    return NULL;
}

/*
d_test_probe_next
  DTest's own are an array; the run's a list after them.
*/
struct dj_test_probe*
d_test_probe_next(
    const struct dj_test_probe* _after
)
{
    const struct dj_test_probe* const first = &dj_internal_test_probes[0];
    const struct dj_test_probe* const last  =
        &dj_internal_test_probes[D_INTERNAL_TEST_PROBE_BUILT_IN - 1u];

    // the first of DTest's own
    if (!_after)
    {
        return &dj_internal_test_probes[0];
    }

    // within DTest's own: the next, or the run's first
    if ( (_after >= first) &&
         (_after <= last) )
    {
        return (_after < last)
                   ? &dj_internal_test_probes[(size_t)(_after - first) + 1u]
                   : dj_internal_test_probe_first;
    }

    return _after->next;
}

/**
 * @brief Answers a probe, once: the run's lists first, the deny list over
 *        the assume list; else its question.
 *
 * @param[in,out] _probe  the probe, unasked.
 */
static
void
d_internal_test_probe_ask(
    struct dj_test_probe* _probe
)
{
    const size_t length = strlen(_probe->name);

    // denied, or assumed
    if (d_test_has_tag(dj_internal_test_probe_deny,
                       _probe->name,
                       length))
    {
        _probe->answer = D_TEST_PROBE_NO;
        _probe->source = D_TEST_PROBE_DENIED;
        d_internal_test_probe_say(_probe->why,
                                  sizeof(_probe->why),
                                  "--deny names it");

        return;
    }

    if (d_test_has_tag(dj_internal_test_probe_assume,
                       _probe->name,
                       length))
    {
        _probe->answer = D_TEST_PROBE_YES;
        _probe->source = D_TEST_PROBE_ASSUMED;
        d_internal_test_probe_say(_probe->why,
                                  sizeof(_probe->why),
                                  "--assume names it");

        return;
    }

    _probe->why[0] = '\0';

    const bool holds = (_probe->probe)
                           ? _probe->probe(_probe->context,
                                           _probe->why,
                                           sizeof(_probe->why))
                           : false;

    _probe->why[sizeof(_probe->why) - 1u] = '\0';
    _probe->answer = (holds) ? D_TEST_PROBE_YES : D_TEST_PROBE_NO;
    _probe->source = D_TEST_PROBE_ASKED;

    // a question that said nothing
    if (_probe->why[0] == '\0')
    {
        d_internal_test_probe_say(_probe->why,
                                  sizeof(_probe->why),
                                  (holds) ? "it holds" : "it does not hold");
    }

    return;
}

/*
d_test_probe_answer
  A name no probe has is answered each time it is asked, from the lists.
*/
int
d_test_probe_answer(
    const char*  _name,
    const char** _why
)
{
    struct dj_test_probe* const probe = d_test_probe_find(_name);

    // a name no probe has: the lists', else no
    if (!probe)
    {
        const size_t length  = (_name) ? strlen(_name) : 0u;
        const bool   denied  = d_test_has_tag(dj_internal_test_probe_deny,
                                              _name,
                                              length);
        const bool   assumed = ( (!denied) &&
                                 (d_test_has_tag(dj_internal_test_probe_assume,
                                                 _name,
                                                 length)) );

        d_internal_test_probe_say(dj_internal_test_probe_unknown,
                                  sizeof(dj_internal_test_probe_unknown),
                                  (denied)    ? "--deny names it"
                                  : (assumed) ? "--assume names it"
                                              : "no probe of that name");

        if (_why)
        {
            *_why = dj_internal_test_probe_unknown;
        }

        return (assumed) ? D_TEST_PROBE_YES : D_TEST_PROBE_NO;
    }

    // asked at its first ask in the run, by one thread at a time
    d_internal_test_jobs_hold(true);

    if (probe->answer == D_TEST_PROBE_UNASKED)
    {
        d_internal_test_probe_ask(probe);
    }

    const int answer = probe->answer;

    d_internal_test_jobs_hold(false);

    if (_why)
    {
        *_why = probe->why;
    }

    return answer;
}

/**
 * @brief Whether one ask holds, as a `requires:` tag or
 *        D_TEST_REQUIRES_PROBE puts it: a name, or "!" and a name.
 *
 * @param[in]  _ask     the ask, not terminated.
 * @param[in]  _length  its length.
 * @param[out] _why     receives, when it does not hold, "requires ASK: "
 *                      and the probe's reason; may be `NULL`.
 * @param[in]  _size    the room at `_why`.
 * @param[out] _fails   receives whether the test is to fail: a name no
 *                      probe has, where the run says so.
 * @return `true` when it holds.
 */
static
bool
d_internal_test_probe_met(
    const char* _ask,
    size_t      _length,
    char*       _why,
    size_t      _size,
    bool*       _fails
)
{
    const bool   negated = ( (_length > 0u) &&
                             (_ask[0] == '!') );
    const size_t start   = (negated) ? 1u : 0u;
    char         name[D_INTERNAL_TEST_PROBE_NAME_MAX + 2u] = {0};
    const char*  reason  = NULL;

    *_fails = false;

    // a name too long to be one is no probe's
    if (_length - start > D_INTERNAL_TEST_PROBE_NAME_MAX + 1u)
    {
        _length = start + D_INTERNAL_TEST_PROBE_NAME_MAX + 1u;
    }

    memcpy(name,
           _ask + start,
           _length - start);

    const int  answer = d_test_probe_answer(name,
                                            &reason);
    const bool known  = ( (d_test_probe_find(name) != NULL)  ||
                          (d_test_has_tag(dj_internal_test_probe_assume,
                                          name,
                                          strlen(name)))     ||
                          (d_test_has_tag(dj_internal_test_probe_deny,
                                          name,
                                          strlen(name))) );
    const bool holds  = (negated) ? (answer != D_TEST_PROBE_YES)
                                  : (answer == D_TEST_PROBE_YES);

    // held, and asked of a name the run knows or need not
    if ( (holds) &&
         ( (known) ||
           (!dj_internal_test_probe_unknown_fails) ) )
    {
        return true;
    }

    *_fails = ( (!known) &&
                (dj_internal_test_probe_unknown_fails) );

    if ( (_why) &&
         (_size != 0u) )
    {
        (void)snprintf(_why,
                       _size,
                       "requires %s%s: %s",
                       (negated) ? "!" : "",
                       name,
                       (holds) ? "no probe of that name"
                               : reason);
    }

    return false;
}

/*
d_test_probe_holds
  "!name" is whether the probe does not hold.
*/
bool
d_test_probe_holds(
    const char* _name
)
{
    bool fails = false;

    return ( (_name) &&
             (d_internal_test_probe_met(_name,
                                        strlen(_name),
                                        NULL,
                                        0u,
                                        &fails)) );
}

/*
d_test_probe_require
  An unknown name fails the test where the run says so; else, unsupported.
*/
bool
d_test_probe_require(
    const char* _name
)
{
    char why[D_TEST_PROBE_WHY_SIZE + D_INTERNAL_TEST_PROBE_NAME_MAX + 16u] =
        {0};
    bool fails = false;

    // held
    if ( (_name) &&
         (d_internal_test_probe_met(_name,
                                    strlen(_name),
                                    why,
                                    sizeof(why),
                                    &fails)) )
    {
        return true;
    }

    // failed, a name no probe has; or unsupported
    if (fails)
    {
        (void)d_internal_test_suite_count(dj_internal_test_suite_current,
                                          false,
                                          why,
                                          NULL,
                                          NULL,
                                          0);
    }
    else
    {
        (void)d_test_suite_unsupported(NULL,
                                       (_name) ? why : "requires no probe");
    }

    return false;
}

/*
d_test_probes_forget
  Every probe is asked again at its next ask.
*/
void
d_test_probes_forget(void)
{
    // each probe, DTest's own and the run's
    for (struct dj_test_probe* one = d_test_probe_next(NULL);
         one;
         one = d_test_probe_next(one))
    {
        one->answer = D_TEST_PROBE_UNASKED;
        one->source = D_TEST_PROBE_ASKED;
        one->why[0] = '\0';
    }

    return;
}

/**
 * @brief A copy of a run's list, or `NULL` for an empty one.
 *
 * @warning Allocates: free the result.
 *
 * @param[in]  _list  the list; may be `NULL`.
 * @param[out] _lost  set when the list was not empty and no memory was had.
 * @return the copy, or `NULL`.
 */
static
char*
d_internal_test_probe_copy(
    const char* _list,
    bool*       _lost
)
{
    // nothing to keep
    if ( (!_list) ||
         (_list[0] == '\0') )
    {
        return NULL;
    }

    const size_t length = strlen(_list);
    char* const  copy   = (char*)malloc(length + 1u);

    // no memory
    if (!copy)
    {
        *_lost = true;

        return NULL;
    }

    memcpy(copy,
           _list,
           length + 1u);

    return copy;
}

/**
 * @brief Whether a run's list is the one held: both empty, or the same.
 *
 * @param[in] _held  the list held; may be `NULL`.
 * @param[in] _list  the run's; may be `NULL`.
 * @return `true` when they are the same.
 */
static
bool
d_internal_test_probe_same(
    const char* _held,
    const char* _list
)
{
    const char* const held = (_held) ? _held : "";
    const char* const list = (_list) ? _list : "";

    return (strcmp(held,
                   list) == 0);
}

/*
d_test_probes_configure
  The same lists keep the answers, so a run built again for each repeat asks
each probe once.
*/
bool
d_test_probes_configure(
    const char* _assume,
    const char* _deny,
    bool        _unknown_fails
)
{
    // written only when it changes, so threads that ask leave it as it is
    if (dj_internal_test_probe_unknown_fails != _unknown_fails)
    {
        dj_internal_test_probe_unknown_fails = _unknown_fails;
    }

    // the same lists: the answers stand
    if ( (d_internal_test_probe_same(dj_internal_test_probe_assume,
                                     _assume)) &&
         (d_internal_test_probe_same(dj_internal_test_probe_deny,
                                     _deny)) )
    {
        return true;
    }

    bool lost = false;

    free(dj_internal_test_probe_assume);
    free(dj_internal_test_probe_deny);
    dj_internal_test_probe_assume = d_internal_test_probe_copy(_assume,
                                                               &lost);
    dj_internal_test_probe_deny   = d_internal_test_probe_copy(_deny,
                                                               &lost);
    d_test_probes_forget();

    // a list given that could not be kept: none forced
    if (lost)
    {
        free(dj_internal_test_probe_assume);
        free(dj_internal_test_probe_deny);
        dj_internal_test_probe_assume = NULL;
        dj_internal_test_probe_deny   = NULL;

        return false;
    }

    return true;
}

/*
d_test_probes_met
  Each word of the tags that starts "requires:" is an ask; the first that
does not hold answers.
*/
bool
d_test_probes_met(
    const char* _tags,
    char*       _why,
    size_t      _size,
    bool*       _fails
)
{
    const char* at    = _tags;
    bool        fails = false;

    if (_fails)
    {
        *_fails = false;
    }

    // no tags
    if (!at)
    {
        return true;
    }

    // each word, between spaces and commas
    while (*at != '\0')
    {
        const char* end = at;

        while ( (*end != '\0')  &&
                (*end != ' ')   &&
                (*end != ',') )
        {
            end++;
        }

        const size_t length = (size_t)(end - at);

        // an ask that does not hold
        if ( (length > 9u)      &&
             (strncmp(at,
                      "requires:",
                      9) == 0)  &&
             (!d_internal_test_probe_met(at + 9,
                                         length - 9u,
                                         _why,
                                         _size,
                                         &fails)) )
        {
            if (_fails)
            {
                *_fails = fails;
            }

            return false;
        }

        at = (*end != '\0') ? end + 1 : end;
    }

    return true;
}

/*
d_internal_test_suite_probes_met
  The test is told as it starts, and runs nothing; its later checks count
nothing, so an imperative test's code, which runs regardless, says nothing.
*/
static
bool
d_internal_test_suite_probes_met(
    struct dj_test_suite* _suite,
    size_t                _index
)
{
    char why[D_TEST_PROBE_WHY_SIZE + D_INTERNAL_TEST_PROBE_NAME_MAX + 16u] =
        {0};
    bool fails = false;

    // every ask holds, or there is none
    if (d_test_probes_met(_suite->nodes[_index].tags,
                          why,
                          sizeof(why),
                          &fails))
    {
        return true;
    }

    // unsupported, its reason the probe's
    if (!fails)
    {
        (void)d_internal_test_suite_mark(_suite,
                                         D_TEST_MARK_UNSUPPORTED,
                                         why);
    }

    d_internal_test_suite_fire_node(_suite,
                                    D_TEST_EVENT_TEST_START,
                                    _index);

    // or failed: a name no probe has, where the run says so
    if (fails)
    {
        (void)d_internal_test_suite_count(_suite,
                                          false,
                                          why,
                                          NULL,
                                          NULL,
                                          0);
    }

    _suite->nodes[_index].unmet = true;

    return false;
}

/**
 * @brief Prints one probe's answer: its name, its answer, and why.
 *
 * @param[in] _out     the destination.
 * @param[in] _name    the name.
 * @param[in] _answer  "yes", "no", "assumed" or "denied".
 * @param[in] _why     why.
 */
static
void
d_internal_test_suite_probe_line(
    const struct dj_test_suite_out* _out,
    const char*                     _name,
    const char*                     _answer,
    const char*                     _why
)
{
    d_internal_test_suite_out_printf(_out,
                                     "%-18s %-8s %s\n",
                                     _name,
                                     _answer,
                                     (_why) ? _why : "");

    return;
}

/**
 * @brief Prints the names a run's list holds that no probe has.
 *
 * @param[in] _out     the destination.
 * @param[in] _list    the list; may be `NULL`.
 * @param[in] _answer  "assumed" or "denied".
 * @param[in] _skip    a list whose names are printed already; may be `NULL`.
 */
static
void
d_internal_test_suite_probe_listed(
    const struct dj_test_suite_out* _out,
    const char*                     _list,
    const char*                     _answer,
    const char*                     _skip
)
{
    const char* at = _list;

    // each word of the list
    while ( (at) &&
            (*at != '\0') )
    {
        const char* end = at;
        char        name[D_INTERNAL_TEST_PROBE_NAME_MAX + 1u] = {0};

        while ( (*end != '\0')  &&
                (*end != ' ')   &&
                (*end != ',') )
        {
            end++;
        }

        const size_t length = (size_t)(end - at);

        // a name, no probe's, not printed already
        if ( (length > 0u)                                   &&
             (length <= D_INTERNAL_TEST_PROBE_NAME_MAX) )
        {
            memcpy(name,
                   at,
                   length);

            if ( (!d_test_probe_find(name)) &&
                 (!d_test_has_tag(_skip,
                                  name,
                                  length)) )
            {
                d_internal_test_suite_probe_line(_out,
                                                 name,
                                                 _answer,
                                                 "no probe of that name");
            }
        }

        at = (*end != '\0') ? end + 1 : end;
    }

    return;
}

/*
d_internal_test_suite_list_probes
  Every probe is asked, as a test asking it would ask it.
*/
static
void
d_internal_test_suite_list_probes(
    const struct dj_test_suite_out* _out
)
{
    d_internal_test_suite_out_printf(_out,
                                     "== probes ==\n");

    // each probe, DTest's own first
    for (struct dj_test_probe* one = d_test_probe_next(NULL);
         one;
         one = d_test_probe_next(one))
    {
        const char* why    = NULL;
        const int   answer = d_test_probe_answer(one->name,
                                                 &why);

        d_internal_test_suite_probe_line(
            _out,
            one->name,
            (one->source == D_TEST_PROBE_DENIED)    ? "denied"
            : (one->source == D_TEST_PROBE_ASSUMED) ? "assumed"
            : (answer == D_TEST_PROBE_YES)          ? "yes"
                                                    : "no",
            why);
    }

    // the lists' names no probe has, the deny list's over the other's
    d_internal_test_suite_probe_listed(_out,
                                       dj_internal_test_probe_deny,
                                       "denied",
                                       NULL);
    d_internal_test_suite_probe_listed(_out,
                                       dj_internal_test_probe_assume,
                                       "assumed",
                                       dj_internal_test_probe_deny);

    return;
}


//==============================================================================
// 25. JOBS
//==============================================================================

// 25.1   How many, and how
//------------------------------------------------------------------------------

/*
d_test_cores
  The processors online, as the platform counts them; 1 where it cannot.
*/
size_t
d_test_cores(
    void
)
{
#if defined(_WIN32)
    SYSTEM_INFO info;

    GetSystemInfo(&info);

    return (info.dwNumberOfProcessors > 0)
               ? (size_t)info.dwNumberOfProcessors
               : 1u;
#elif defined(_SC_NPROCESSORS_ONLN)
    const long online = sysconf(_SC_NPROCESSORS_ONLN);

    return (online > 0) ? (size_t)online : 1u;
#else
    return 1u;
#endif  // the platform's count
}

// D_INTERNAL_TEST_SUITE_NO_JOBS
//   constant: why this build has no worker processes; "" where it has them.
#if D_TEST_SUITE_HAS_JOBS
    #define D_INTERNAL_TEST_SUITE_NO_JOBS ""
#elif (D_INTERNAL_TEST_SUITE_JOBS_PROCESSES == 0)
    #define D_INTERNAL_TEST_SUITE_NO_JOBS                                     \
        "this build leaves worker processes out (D_CFG_TEST_JOBS_PROCESSES)"
#elif !D_ENV_IS_OS_POSIX_LIKE_OR_ANDROID(D_ENV_OS_ID)
    #define D_INTERNAL_TEST_SUITE_NO_JOBS                                     \
        "this platform cannot fork workers"
#else
    #define D_INTERNAL_TEST_SUITE_NO_JOBS                                     \
        "this build names no POSIX level for workers (_XOPEN_SOURCE=700)"
#endif  // D_TEST_SUITE_HAS_JOBS

// D_INTERNAL_TEST_SUITE_STARTS_THREADS
//   constant: 1 when a run's worker threads can be started: they are built,
// and c/sync starts threads on this system.
// D_INTERNAL_TEST_SUITE_NO_THREADS
//   constant: why they cannot; "" where they can.
#if D_TEST_SUITE_HAS_JOB_THREADS
    #if ( D_MUTEX_HAS_C11_THREADS || D_MUTEX_HAS_PTHREAD ||                   \
          D_MUTEX_HAS_WINDOWS_THREADS )
        #define D_INTERNAL_TEST_SUITE_STARTS_THREADS  1
        #define D_INTERNAL_TEST_SUITE_NO_THREADS      ""
    #else
        #define D_INTERNAL_TEST_SUITE_STARTS_THREADS  0
        #define D_INTERNAL_TEST_SUITE_NO_THREADS                              \
            "c/sync starts no thread on this system"
    #endif  // c/sync's threads
#elif (D_INTERNAL_TEST_SUITE_JOBS_THREADS == 0)
    #define D_INTERNAL_TEST_SUITE_STARTS_THREADS  0
    #define D_INTERNAL_TEST_SUITE_NO_THREADS                                  \
        "this build has no threads for jobs (D_CFG_TEST_JOBS_THREADS)"
#else
    #define D_INTERNAL_TEST_SUITE_STARTS_THREADS  0
    #define D_INTERNAL_TEST_SUITE_NO_THREADS                                  \
        "this compiler keeps no variable a thread's own (D_THREAD_LOCAL)"
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/**
 * @brief Says why a run takes one job, when it does.
 *
 * @param[out] _why   the reason; may be `NULL`.
 * @param[in]  _size  its room.
 * @param[in]  _text  the reason.
 * @return 1, the jobs such a run takes.
 */
static
size_t
d_internal_test_suite_one_job(
    char*       _why,
    size_t      _size,
    const char* _text
)
{
    // the reason, when the caller has room for it
    if ( (_why) &&
         (_size != 0u) )
    {
        (void)snprintf(_why,
                       _size,
                       "%s",
                       _text);
    }

    return 1u;
}

/**
 * @brief The rules for a run that asks for threads: one job where they
 *        cannot start; worker processes, where they are built, for what
 *        threads cannot keep apart, which is the whole process's; else one
 *        job. Each said. LeakSanitizer is the whole process's too: it
 *        checks a child process, such as an ending check's, as a process of
 *        one thread, so it would count what the other threads hold as
 *        leaked, and change the child's exit code.
 *
 * @param[in]  _options  the run's options.
 * @param[out] _mode     receives the mode it takes; may be `NULL`.
 * @param[out] _why      the reason; may be `NULL`.
 * @param[in]  _size     its room.
 * @param[in]  _jobs     the jobs it asks for.
 * @return the jobs it takes.
 */
static
size_t
d_internal_test_suite_jobs_threads(
    const struct dj_test_suite_options* _options,
    int*                                _mode,
    char*                               _why,
    size_t                              _size,
    size_t                              _jobs
)
{
    // a mode this build leaves out, or one that cannot start them
    if (!D_INTERNAL_TEST_SUITE_STARTS_THREADS)
    {
        return d_internal_test_suite_one_job(_why,
                                             _size,
                                             D_INTERNAL_TEST_SUITE_NO_THREADS);
    }

    const char* const whole =
        (_options->leak_check)
            ? "leak checks count the whole process"
        : (_options->timeout_mode == D_TEST_SUITE_TIMEOUT_ISOLATE)
            ? "isolation forks each test"
        : (d_test_leak_checker() == D_TEST_LEAK_LSAN)
            ? "LeakSanitizer checks the whole process"
            : NULL;

    // nothing the process holds whole: threads
    if (!whole)
    {
        return _jobs;
    }

    (void)d_internal_test_suite_one_job(_why,
                                        _size,
                                        whole);

    // worker processes where they are built, else one job
    if (D_TEST_SUITE_HAS_JOBS)
    {
        if (_mode)
        {
            *_mode = D_TEST_JOBS_POOL;
        }

        return _jobs;
    }

    return 1u;
}

/*
d_test_jobs
  One job, with a reason, for a listing, a run that stops in a debugger, and
a mode this build leaves out; one with none for a run that asks for one.
*/
size_t
d_test_jobs(
    const struct dj_test_suite_options* _options,
    int*                                _mode,
    char*                               _why,
    size_t                              _size
)
{
    // no reason yet
    if ( (_why) &&
         (_size != 0u) )
    {
        _why[0] = '\0';
    }

    // no options: one job
    if (!_options)
    {
        return 1u;
    }

    size_t    jobs = (_options->jobs == D_TEST_JOBS_CORES) ? d_test_cores()
                                                           : _options->jobs;
    const int mode = (_options->jobs_mode == D_TEST_JOBS_AUTO)
                         ? D_TEST_JOBS_POOL
                         : _options->jobs_mode;

    jobs = (jobs > (size_t)D_TEST_JOBS_MAX) ? (size_t)D_TEST_JOBS_MAX : jobs;

    if (_mode)
    {
        *_mode = mode;
    }

    // one asked for, or one core
    if (jobs <= 1u)
    {
        return 1u;
    }

    // a run that lists, or stops in a debugger, runs one job
    if ( (_options->list) ||
         (_options->list_probes) )
    {
        return d_internal_test_suite_one_job(_why,
                                             _size,
                                             "a listing runs no test");
    }

    if (_options->break_on != D_TEST_SUITE_BREAK_NEVER)
    {
        return d_internal_test_suite_one_job(_why,
                                             _size,
                                             "--break stops one test in a "
                                             "debugger");
    }

    // threads: their own rules
    if (mode == D_TEST_JOBS_THREAD)
    {
        return d_internal_test_suite_jobs_threads(_options,
                                                  _mode,
                                                  _why,
                                                  _size,
                                                  jobs);
    }

    if ( ( (mode == D_TEST_JOBS_POOL) ||
           (mode == D_TEST_JOBS_CHILD) ) &&
         (!D_TEST_SUITE_HAS_JOBS) )
    {
        return d_internal_test_suite_one_job(_why,
                                             _size,
                                             D_INTERNAL_TEST_SUITE_NO_JOBS);
    }

    return jobs;
}

#if D_INTERNAL_TEST_SUITE_ANY_JOBS
    // worker processes are fork's, so never Windows': their calls sit in
    // branches of their own, which say so again where check_crt_calls reads
    // it; worker threads are c/sync's, on every system

// 25.2   A run's tasks
//------------------------------------------------------------------------------

// D_INTERNAL_TEST_SUITE_TASK_WAITING
//   constant: a task not handed out.
#define D_INTERNAL_TEST_SUITE_TASK_WAITING  0

// D_INTERNAL_TEST_SUITE_TASK_OUT
//   constant: a task a worker runs.
#define D_INTERNAL_TEST_SUITE_TASK_OUT      1

// D_INTERNAL_TEST_SUITE_TASK_DONE
//   constant: a task whose result is in, a teardown after it still to come.
#define D_INTERNAL_TEST_SUITE_TASK_DONE     2

// D_INTERNAL_TEST_SUITE_TASK_FINAL
//   constant: a task nothing more will change.
#define D_INTERNAL_TEST_SUITE_TASK_FINAL    3

// D_INTERNAL_TEST_SUITE_JOB_TASK
//   constant: a message to a worker: a task.
#define D_INTERNAL_TEST_SUITE_JOB_TASK      1

// D_INTERNAL_TEST_SUITE_JOB_END
//   constant: a message to a worker: no more tasks.
#define D_INTERNAL_TEST_SUITE_JOB_END       2

// D_INTERNAL_TEST_SUITE_JOB_BEGUN
//   constant: a worker's message: its test's function, or an attempt of
// it, began, and its limit with it.
#define D_INTERNAL_TEST_SUITE_JOB_BEGUN     3

// D_INTERNAL_TEST_SUITE_JOB_ENDED
//   constant: a worker's message: its test's function returned.
#define D_INTERNAL_TEST_SUITE_JOB_ENDED     4

// D_INTERNAL_TEST_SUITE_JOB_RESULT
//   constant: a worker's message: a test's result.
#define D_INTERNAL_TEST_SUITE_JOB_RESULT    5

// D_INTERNAL_TEST_SUITE_JOB_LATE
//   constant: a worker's message: what the teardowns after a test added to
// it, once the worker left its block.
#define D_INTERNAL_TEST_SUITE_JOB_LATE      6

/**
 * @brief Collects a test of a jobs run, in place of opening and running it.
 *
 * @param[in,out] _suite   the suite, whose plan takes it.
 * @param[in]     _module  its module.
 * @param[in]     _block   its block.
 * @param[in]     _test    its row.
 * @param[in]     _name    its name.
 * @param[in]     _case    its case, or NONE.
 * @param[in]     _tags    its tags, its block's and its module's; may be
 *                         `NULL`.
 * @return `false` when there was no memory for it.
 */
static
bool
d_internal_test_suite_jobs_plan(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module,
    const struct dj_test_block_spec*  _block,
    const struct dj_test_case_spec*   _test,
    const char*                       _name,
    size_t                            _case,
    const char*                       _tags
)
{
    struct dj_internal_test_suite_plan* const plan =
        (struct dj_internal_test_suite_plan*)_suite->jobs_plan;
    void* tasks = plan->tasks;

    // room for one more
    if (!d_internal_test_suite_reserve(_suite,
                                       &tasks,
                                       plan->count,
                                       &plan->capacity,
                                       sizeof(*plan->tasks)))
    {
        return false;
    }

    plan->tasks = (struct dj_internal_test_suite_task*)tasks;

    struct dj_internal_test_suite_task* const task =
        &plan->tasks[plan->count];
    char path[512] = {0};

    memset(task,
           0,
           sizeof(*task));
    task->module = _module;
    task->block  = _block;
    task->row    = _test;
    task->each   = _case;
    task->name   = d_internal_test_suite_strdup(_suite,
                                                _name);
    task->serial = d_test_has_tag(_tags,
                                  D_TEST_JOBS_SERIAL,
                                  sizeof(D_TEST_JOBS_SERIAL) - 1u);

    // no memory for its name
    if (!task->name)
    {
        return false;
    }

    // its last time, for the longest first
    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s/%s",
                   (_module->name) ? _module->name : "",
                   (_block->name) ? _block->name : "",
                   _name);
    (void)d_test_state_last(_suite->state,
                            path,
                            &task->last_ns);
    plan->count++;

    return true;
}

/**
 * @brief Frees a plan's tasks.
 *
 * @param[in,out] _plan  the plan.
 */
static
void
d_internal_test_suite_plan_free(
    struct dj_internal_test_suite_plan* _plan
)
{
    for (size_t i = 0; i < _plan->count; i++)
    {
        free(_plan->tasks[i].name);
        free(_plan->tasks[i].result);
        free(_plan->tasks[i].late);
        free(_plan->tasks[i].kept);
    }

    free(_plan->tasks);
    memset(_plan,
           0,
           sizeof(*_plan));

    return;
}

/**
 * @brief Says whether two tasks are under the same block of the same
 *        module.
 *
 * @param[in] _a  a task.
 * @param[in] _b  another.
 * @return `true` when they are.
 */
static
bool
d_internal_test_suite_same_block(
    const struct dj_internal_test_suite_task* _a,
    const struct dj_internal_test_suite_task* _b
)
{
    return ( (_a->module == _b->module) &&
             (_a->block == _b->block) );
}

/**
 * @brief The order a jobs run hands its tasks out in: a block at a time, in
 *        the run's order, the longest of each first where the run asks and
 *        the state file has their times.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _plan   the plan.
 * @param[in] _order  D_TEST_JOBS_LONGEST or D_TEST_JOBS_RUN.
 * @return the order, or `NULL` when there was no memory.
 */
static
size_t*
d_internal_test_suite_hand_order(
    const struct dj_internal_test_suite_plan* _plan,
    int                                       _order
)
{
    size_t* const order = (size_t*)malloc((_plan->count + 1u) *
                                          sizeof(*order));

    // no memory
    if (!order)
    {
        return NULL;
    }

    for (size_t i = 0; i < _plan->count; i++)
    {
        order[i] = i;
    }

    // as the run orders them
    if (_order != D_TEST_JOBS_LONGEST)
    {
        return order;
    }

    size_t first = 0;

    // each block's run of tasks, the longest first, ties as they were
    while (first < _plan->count)
    {
        size_t last = first + 1u;

        while ( (last < _plan->count) &&
                (d_internal_test_suite_same_block(&_plan->tasks[first],
                                                  &_plan->tasks[last])) )
        {
            last++;
        }

        // an insertion sort, which keeps equal times in order
        for (size_t i = first + 1u; i < last; i++)
        {
            const size_t one = order[i];
            size_t       at  = i;

            while ( (at > first) &&
                    (_plan->tasks[order[at - 1u]].last_ns <
                     _plan->tasks[one].last_ns) )
            {
                order[at] = order[at - 1u];
                at--;
            }

            order[at] = one;
        }

        first = last;
    }

    return order;
}

// 25.3   The messages
//------------------------------------------------------------------------------

// dj_internal_test_suite_line
//   struct: one way between a jobs run's parent and a worker: a pipe's end,
// for a worker process; or a worker thread's mailbox, both ways of which the
// run's lock guards.
struct dj_internal_test_suite_line
{
    int                                 fd;    // a pipe's end; -1 for a
                                               // thread's
    struct dj_internal_test_suite_mail* mail;  // a thread's; NULL for a pipe
    bool                                up;    // the worker's way to its
                                               // parent
};

#if D_TEST_SUITE_HAS_JOB_THREADS
// dj_internal_test_suite_post
//   struct: a run of worker threads' lock, which every mailbox's messages are
// put and taken under, and the parent's wake.
struct dj_internal_test_suite_post
{
    dj_mutex_t lock;
    dj_cond_t  wake;
};

// dj_internal_test_suite_mail
//   struct: a worker thread's messages, both ways; its wake; its end; and
// what it starts from.
struct dj_internal_test_suite_mail
{
    struct dj_internal_test_suite_post* post;     // the run's
    struct dj_test_suite_writer         down;     // to the worker
    size_t                              taken;    // of `down`, taken
    struct dj_test_suite_writer         up;       // to the parent, not taken
    dj_cond_t                           wake;     // the worker waits on it
    bool                                left;     // its thread has ended
    dj_thread_t                         thread;
    const struct dj_test_suite*         parent;   // the parent's suite
    char*                               run_dir;  // the run's directory; owned
    long                                number;   // its own directory's, t1 on
};
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
/**
 * @brief Reads all of a buffer from a descriptor.
 *
 * @param[in]  _fd      the descriptor.
 * @param[out] _bytes   the buffer.
 * @param[in]  _length  how many.
 * @return `true` when all were read; `false` at the end of the stream or on
 *         an error.
 */
static
bool
d_internal_test_suite_read_all(
    int    _fd,
    void*  _bytes,
    size_t _length
)
{
    char* at = (char*)_bytes;

    // until every byte is read, or the descriptor ends or fails
    while (_length != 0)
    {
        const ssize_t got = read(_fd,
                                 at,
                                 _length);

        if (got < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return false;
        }

        // the other end closed
        if (got == 0)
        {
            return false;
        }

        at      += got;
        _length -= (size_t)got;
    }

    return true;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

/**
 * @brief Writes a message's bytes down a line: to a pipe, or into a worker
 *        thread's mailbox, its reader woken.
 *
 * @param[in] _line    the line.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return `true` when they were written whole.
 */
static
bool
d_internal_test_suite_line_write(
    const struct dj_internal_test_suite_line* _line,
    const char*                               _bytes,
    size_t                                    _length
)
{
#if D_TEST_SUITE_HAS_JOB_THREADS
    // a thread's: put whole, under the run's lock
    if (_line->mail)
    {
        struct dj_internal_test_suite_mail* const mail = _line->mail;
        struct dj_test_suite_writer* const        box  =
            (_line->up) ? &mail->up : &mail->down;
        bool                                      put  = false;

        (void)d_mutex_lock(&mail->post->lock);
        d_internal_test_suite_put(box,
                                  _bytes,
                                  _length);
        put = (!box->failed);
        (void)d_cond_signal((_line->up) ? &mail->post->wake : &mail->wake);
        (void)d_mutex_unlock(&mail->post->lock);

        return put;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    return d_internal_test_suite_write_all(_line->fd,
                                           _bytes,
                                           _length);
#endif  // !defined(_WIN32)
#else
    (void)_bytes;
    (void)_length;

    return false;
#endif  // D_TEST_SUITE_HAS_JOBS
}

/**
 * @brief Reads a message's bytes off a line: from a pipe, or from a worker
 *        thread's mailbox, waiting until they are all in.
 *
 * @param[in]  _line    the line.
 * @param[out] _bytes   the buffer.
 * @param[in]  _length  how many.
 * @return `true` when they were all read; `false` at the end of the pipe,
 *         or when the parent's messages could not be kept.
 */
static
bool
d_internal_test_suite_line_read(
    const struct dj_internal_test_suite_line* _line,
    void*                                     _bytes,
    size_t                                    _length
)
{
#if D_TEST_SUITE_HAS_JOB_THREADS
    // a thread's: once they are all in, under the run's lock
    if (_line->mail)
    {
        struct dj_internal_test_suite_mail* const mail  = _line->mail;
        bool                                      whole = false;

        (void)d_mutex_lock(&mail->post->lock);

        while ( (!mail->down.failed) &&
                ( (mail->down.length - mail->taken) < _length ) )
        {
            (void)d_cond_wait(&mail->wake,
                              &mail->post->lock);
        }

        if ( (mail->down.length - mail->taken) >= _length )
        {
            if (_length != 0u)
            {
                memcpy(_bytes,
                       mail->down.text + mail->taken,
                       _length);
            }

            mail->taken += _length;
            whole        = true;

            // all taken: the box starts again
            if (mail->taken == mail->down.length)
            {
                mail->down.length = 0u;
                mail->taken       = 0u;
            }
        }

        (void)d_mutex_unlock(&mail->post->lock);

        return whole;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    return d_internal_test_suite_read_all(_line->fd,
                                          _bytes,
                                          _length);
#endif  // !defined(_WIN32)
#else
    (void)_bytes;
    (void)_length;

    return false;
#endif  // D_TEST_SUITE_HAS_JOBS
}

/**
 * @brief Sends one message of a jobs run: its kind, its task and its
 *        length, then its bytes.
 *
 * @param[in] _line    the line.
 * @param[in] _kind    D_INTERNAL_TEST_SUITE_JOB_*.
 * @param[in] _task    the task it is about.
 * @param[in] _bytes   its bytes; may be `NULL` with no length.
 * @param[in] _length  how many.
 * @return `true` when it was sent whole.
 */
static
bool
d_internal_test_suite_job_send(
    const struct dj_internal_test_suite_line* _line,
    int32_t                                   _kind,
    int32_t                                   _task,
    const char*                               _bytes,
    size_t                                    _length
)
{
    struct dj_test_suite_writer out       = { NULL, 0, 0, false };
    const int32_t               header[3] =
    {
        _kind,
        _task,
        (int32_t)_length
    };

    d_internal_test_suite_put(&out,
                              (const char*)header,
                              sizeof(header));

    if (_length != 0u)
    {
        d_internal_test_suite_put(&out,
                                  _bytes,
                                  _length);
    }

    const bool sent = ( (!out.failed) &&
                        (d_internal_test_suite_line_write(_line,
                                                          out.text,
                                                          out.length)) );

    free(out.text);

    return sent;
}

/*
d_internal_test_suite_jobs_watch
  A worker's test tells its parent each time its function, or an attempt of
it, starts, with its limit, and when it returns, so the parent holds it to
its limit and leaves its hooks out of it.
*/
static
void
d_internal_test_suite_jobs_watch(
    const struct dj_test_suite* _suite,
    size_t                      _index
)
{
    const int32_t limit = (_index == D_INTERNAL_TEST_SUITE_NONE)
                              ? 0
                              : (int32_t)_suite->nodes[_index].limit_ms;

    (void)d_internal_test_suite_job_send(
              _suite->jobs_line,
              (_index == D_INTERNAL_TEST_SUITE_NONE)
                  ? D_INTERNAL_TEST_SUITE_JOB_ENDED
                  : D_INTERNAL_TEST_SUITE_JOB_BEGUN,
              _suite->jobs_task,
              (const char*)&limit,
              sizeof(limit));

    return;
}

/**
 * @brief Puts a worker's test on its result: what the parent tells of it
 *        and reports, and the records it made from `_records` on.
 *
 * @param[in,out] _out      the message.
 * @param[in]     _suite    the worker's suite.
 * @param[in]     _index    the test.
 * @param[in]     _records  its first record.
 */
static
void
d_internal_test_suite_put_result(
    struct dj_test_suite_writer* _out,
    const struct dj_test_suite*  _suite,
    size_t                       _index,
    size_t                       _records
)
{
    const struct dj_test_suite_node* const test    = &_suite->nodes[_index];
    const uint64_t                         elapsed = test->elapsed_ns;
    const int32_t                          fields[14] =
    {
        0x4454534A,                           // "DTSJ"
        (int32_t)test->checks,
        (int32_t)test->checks_failed,
        (test->skipped) ? 1 : 0,
        (test->not_run) ? 1 : 0,
        (test->guarded) ? 1 : 0,
        (test->unmet) ? 1 : 0,
        ( (test->xfail) ? 1 : 0 ) | ( (test->unsupported) ? 2 : 0 ) |
            ( (test->unresolved) ? 4 : 0 ),
        (int32_t)test->outcome,
        (int32_t)test->attempts,
        (test->timed) ? 1 : 0,
        (_suite->stopped) ? 1 : 0,
        (int32_t)(_suite->record_count - _records),
        (int32_t)test->snapshots
    };

    d_internal_test_suite_put(_out,
                              (const char*)fields,
                              sizeof(fields));
    d_internal_test_suite_put(_out,
                              (const char*)&elapsed,
                              sizeof(elapsed));
    d_internal_test_suite_put_text(_out,
                                   (test->skipped) ? test->skip_reason : NULL);
    d_internal_test_suite_put_text(_out,
                                   test->xfail_reason);

    // each record the test made, and those its module's and block's opening
    // made in this worker before it
    for (size_t r = _records; r < _suite->record_count; r++)
    {
        d_internal_test_suite_put_record(_out,
                                         &_suite->records[r]);
    }

    return;
}

/**
 * @brief Applies a worker's result to the parent's open test, as if it had
 *        run here: its counts, its skip, its marks and outcome, its time,
 *        and its records, each failure told.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _index   the test.
 * @param[in]     _bytes   the result.
 * @param[in]     _length  its length.
 * @return `true` when the result was whole.
 */
static
bool
d_internal_test_suite_apply_result(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _bytes,
    size_t                _length
)
{
    const char* at         = _bytes;
    const char* end        = _bytes + _length;
    int32_t     fields[14] = {0};
    uint64_t    elapsed    = 0u;
    char*       reason     = NULL;
    char*       xfail      = NULL;

    // its fields, its time, its skip's reason and its expected failure's
    for (size_t i = 0; i < 14; i++)
    {
        if (!d_internal_test_suite_take_int(&at,
                                            end,
                                            &fields[i]))
        {
            return false;
        }
    }

    if ( (fields[0] != 0x4454534A)                    ||
         ((size_t)(end - at) < sizeof(elapsed)) )
    {
        return false;
    }

    memcpy(&elapsed,
           at,
           sizeof(elapsed));
    at += sizeof(elapsed);

    if (!d_internal_test_suite_take_text(_suite,
                                         &at,
                                         end,
                                         &reason))
    {
        return false;
    }

    if (!d_internal_test_suite_take_text(_suite,
                                         &at,
                                         end,
                                         &xfail))
    {
        free(reason);

        return false;
    }

    struct dj_test_suite_node* const test = &_suite->nodes[_index];

    test->checks        += (size_t)fields[1];
    test->checks_failed += (size_t)fields[2];
    test->skipped        = (fields[3] != 0);
    test->not_run        = (fields[4] != 0);
    test->guarded        = (fields[5] != 0);
    test->unmet          = (fields[6] != 0);
    test->xfail          = ((fields[7] & 1) != 0);
    test->unsupported    = ((fields[7] & 2) != 0);
    test->unresolved     = ((fields[7] & 4) != 0);
    test->outcome        = (int)fields[8];
    test->attempts       = (size_t)fields[9];
    test->timed          = (fields[10] != 0);
    test->elapsed_ns     = elapsed;
    test->snapshots      = (size_t)fields[13];
    free(test->skip_reason);
    test->skip_reason    = reason;
    free(test->xfail_reason);
    test->xfail_reason   = xfail;

    // each record, kept as the worker kept it, a failure told
    for (int32_t r = 0; r < fields[12]; r++)
    {
        if (!d_internal_test_suite_apply_record(_suite,
                                                _index,
                                                &at,
                                                end))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Applies what a worker's teardowns added to a test, after it, to
 *        the parent's open test.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _index   the test.
 * @param[in]     _bytes   the late bytes.
 * @param[in]     _length  their length.
 * @return `true` when they were whole.
 */
static
bool
d_internal_test_suite_apply_late(
    struct dj_test_suite* _suite,
    size_t                _index,
    const char*           _bytes,
    size_t                _length
)
{
    const char* at        = _bytes;
    const char* end       = _bytes + _length;
    int32_t     fields[4] = {0};

    // the checks and failures the teardowns added, and their records
    for (size_t i = 0; i < 4; i++)
    {
        if (!d_internal_test_suite_take_int(&at,
                                            end,
                                            &fields[i]))
        {
            return false;
        }
    }

    if (fields[0] != 0x4454534C)                     // "DTSL"
    {
        return false;
    }

    _suite->nodes[_index].checks        += (size_t)fields[1];
    _suite->nodes[_index].checks_failed += (size_t)fields[2];

    for (int32_t r = 0; r < fields[3]; r++)
    {
        if (!d_internal_test_suite_apply_record(_suite,
                                                _index,
                                                &at,
                                                end))
        {
            return false;
        }
    }

    return true;
}

// 25.4   A worker
//------------------------------------------------------------------------------

// dj_internal_test_suite_job
//   struct: a task as a worker takes it.
struct dj_internal_test_suite_job
{
    int32_t                           kind;    // _JOB_TASK or _JOB_END
    int32_t                           task;    // its index in the plan
    int32_t                           each;    // its case, or -1
    int32_t                           serial;  // 1 when it runs alone
    const struct dj_test_module_spec* module;
    const struct dj_test_block_spec*  block;
    const struct dj_test_case_spec*   row;
    char*                             name;    // owned
};

/**
 * @brief Sends a task to a worker: where its test is, as the parent's
 *        pointers, which a fork copies and a thread shares, whether it runs
 *        alone, and its name.
 *
 * @param[in] _line  the line to the worker.
 * @param[in] _plan  the plan.
 * @param[in] _task  the task.
 * @return `true` when it was sent whole.
 */
static
bool
d_internal_test_suite_job_hand(
    const struct dj_internal_test_suite_line* _line,
    const struct dj_internal_test_suite_plan* _plan,
    size_t                                    _task
)
{
    const struct dj_internal_test_suite_task* const task =
        &_plan->tasks[_task];
    struct dj_test_suite_writer out    = { NULL, 0, 0, false };
    const int32_t               each   =
        (task->each == D_INTERNAL_TEST_SUITE_NONE) ? -1
                                                   : (int32_t)task->each;
    const int32_t               serial = (task->serial) ? 1 : 0;

    d_internal_test_suite_put(&out,
                              (const char*)&each,
                              sizeof(each));
    d_internal_test_suite_put(&out,
                              (const char*)&serial,
                              sizeof(serial));
    d_internal_test_suite_put(&out,
                              (const char*)&task->module,
                              sizeof(task->module));
    d_internal_test_suite_put(&out,
                              (const char*)&task->block,
                              sizeof(task->block));
    d_internal_test_suite_put(&out,
                              (const char*)&task->row,
                              sizeof(task->row));
    d_internal_test_suite_put_text(&out,
                                   task->name);

    const bool sent = ( (!out.failed) &&
                        (d_internal_test_suite_job_send(
                             _line,
                             D_INTERNAL_TEST_SUITE_JOB_TASK,
                             (int32_t)_task,
                             out.text,
                             out.length)) );

    free(out.text);

    return sent;
}

/**
 * @brief Takes a worker's next task off its line.
 *
 * @param[in]  _line   the line from the parent.
 * @param[in]  _suite  the worker's suite, which owns the name's copy.
 * @param[out] _job    the task.
 * @return `false` when the line ended, or the task came cut short.
 */
static
bool
d_internal_test_suite_job_take(
    const struct dj_internal_test_suite_line* _line,
    struct dj_test_suite*                     _suite,
    struct dj_internal_test_suite_job*        _job
)
{
    int32_t header[3] = { 0, 0, 0 };

    memset(_job,
           0,
           sizeof(*_job));

    // its kind, its task and its length
    if ( (!d_internal_test_suite_line_read(_line,
                                           header,
                                           sizeof(header))) ||
         (header[2] < 0) )
    {
        return false;
    }

    _job->kind = header[0];
    _job->task = header[1];

    // no more tasks
    if (_job->kind != D_INTERNAL_TEST_SUITE_JOB_TASK)
    {
        return true;
    }

    char* const bytes = (char*)malloc((size_t)header[2] + 1u);
    bool        whole = ( (bytes) &&
                          (d_internal_test_suite_line_read(
                               _line,
                               bytes,
                               (size_t)header[2])) );
    const char* at    = bytes;
    const char* end   = (bytes) ? bytes + header[2] : NULL;
    const size_t room = sizeof(_job->module) + sizeof(_job->block) +
                        sizeof(_job->row);

    // its case, whether it runs alone, the three places, its name
    whole = ( (whole)                                          &&
              (d_internal_test_suite_take_int(&at,
                                              end,
                                              &_job->each))    &&
              (d_internal_test_suite_take_int(&at,
                                              end,
                                              &_job->serial))  &&
              ((size_t)(end - at) >= room) );

    if (whole)
    {
        memcpy(&_job->module,
               at,
               sizeof(_job->module));
        at += sizeof(_job->module);
        memcpy(&_job->block,
               at,
               sizeof(_job->block));
        at += sizeof(_job->block);
        memcpy(&_job->row,
               at,
               sizeof(_job->row));
        at += sizeof(_job->row);
        whole = d_internal_test_suite_take_text(_suite,
                                                &at,
                                                end,
                                                &_job->name);
    }

    free(bytes);

    return ( (whole) &&
             (_job->name) );
}

/**
 * @brief A worker leaves its block, or its module, before a task under
 *        another or at its end: their teardowns run, and what they added to
 *        the last test it ran goes to the parent.
 *
 * @param[in,out] _suite   the worker's suite.
 * @param[in]     _module  whether it leaves the module too.
 * @param[in]     _test    the last test it ran.
 * @param[in]     _task    that test's task.
 * @param[in]     _line    the line to the parent.
 */
static
void
d_internal_test_suite_worker_leave(
    struct dj_test_suite*                     _suite,
    bool                                      _module,
    size_t                                    _test,
    int32_t                                   _task,
    const struct dj_internal_test_suite_line* _line
)
{
    const size_t checks  = _suite->nodes[_test].checks;
    const size_t failed  = _suite->nodes[_test].checks_failed;
    const size_t records = _suite->record_count;

    d_internal_test_suite_close_test(_suite);

    if (_module)
    {
        d_internal_test_suite_close_module(_suite);
    }
    else
    {
        d_internal_test_suite_close_block(_suite);
    }

    struct dj_test_suite_writer out       = { NULL, 0, 0, false };
    const int32_t               fields[4] =
    {
        0x4454534C,                           // "DTSL"
        (int32_t)(_suite->nodes[_test].checks - checks),
        (int32_t)(_suite->nodes[_test].checks_failed - failed),
        (int32_t)(_suite->record_count - records)
    };

    d_internal_test_suite_put(&out,
                              (const char*)fields,
                              sizeof(fields));

    for (size_t r = records; r < _suite->record_count; r++)
    {
        d_internal_test_suite_put_record(&out,
                                         &_suite->records[r]);
    }

    (void)d_internal_test_suite_job_send(_line,
                                         D_INTERNAL_TEST_SUITE_JOB_LATE,
                                         _task,
                                         out.text,
                                         (out.failed) ? 0u : out.length);
    free(out.text);

    return;
}

/**
 * @brief Sends a worker's result for a task: its test, or, when the test
 *        could not even be opened, a failure that says so.
 *
 * @param[in] _suite    the worker's suite.
 * @param[in] _held     whether the test's node opened.
 * @param[in] _records  the records before the task.
 * @param[in] _task     the task.
 * @param[in] _line     the line to the parent.
 */
static
void
d_internal_test_suite_worker_result(
    const struct dj_test_suite*               _suite,
    bool                                      _held,
    size_t                                    _records,
    int32_t                                   _task,
    const struct dj_internal_test_suite_line* _line
)
{
    struct dj_test_suite_writer out = { NULL, 0, 0, false };

    // no node, so nothing to send but its kind: the parent says so
    if ( (_held) &&
         (_suite->open_test != D_INTERNAL_TEST_SUITE_NONE) )
    {
        d_internal_test_suite_put_result(&out,
                                         _suite,
                                         _suite->open_test,
                                         _records);
    }

    (void)d_internal_test_suite_job_send(_line,
                                         D_INTERNAL_TEST_SUITE_JOB_RESULT,
                                         _task,
                                         out.text,
                                         (out.failed) ? 0u : out.length);
    free(out.text);

    return;
}

/**
 * @brief A worker's suite: the run's options, but quiet, the parent choosing
 *        the tests and reporting them, and holding a worker process's to
 *        their limits. A worker thread's test, which no one can kill, fails
 *        past its limit when it returns, or ends the run there where the run
 *        keeps a watchdog.
 *
 * @param[in] _parent  the parent's suite: as the fork copied it, or as a
 *                     worker thread reads it.
 * @param[in] _out     the line the worker sends its results down.
 * @return the suite, or `NULL`.
 */
static
struct dj_test_suite*
d_internal_test_suite_worker_suite(
    const struct dj_test_suite*               _parent,
    const struct dj_internal_test_suite_line* _out
)
{
    struct dj_test_suite* const  suite   = d_test_suite_new();
    struct dj_test_suite_options options = _parent->options;

    if (!suite)
    {
        return NULL;
    }

    options.filter       = NULL;
    options.listeners    = false;
    options.timeout_mode = ( (_out->mail) &&
                             (_parent->options.timeout_mode ==
                              D_TEST_SUITE_TIMEOUT_WATCHDOG) )
                               ? D_TEST_SUITE_TIMEOUT_WATCHDOG
                               : D_TEST_SUITE_TIMEOUT_AFTER;
    options.jobs         = 1u;
    options.rerun_failed = false;
    options.failed_first = false;
    options.state        = NULL;
    options.report_junit = NULL;
    options.report_tap   = NULL;
    options.report_json  = NULL;
    options.progress     = D_TEST_SUITE_PROGRESS_NONE;
    options.durations    = 0u;
    options.watch        = false;
    d_test_suite_set_options(suite,
                             &options);
    suite->jobs_line = _out;
    suite->spec_open = true;

    return suite;
}

/**
 * @brief A worker's work: a suite of its own, with the run's options but
 *        quiet, takes each task as the spec walk would, its module's and
 *        block's hooks as it reaches them, and sends what came of it; at its
 *        end, the run's fixtures it set up end with it (test_fixture.h). A
 *        worker thread knows, for each task, whether its test runs alone.
 *
 * @param[in] _parent  the parent's suite: as the fork copied it, or as a
 *                     worker thread reads it.
 * @param[in] _in      the line it takes its tasks from.
 * @param[in] _out     the line it sends its results down.
 * @return its suite, for its caller to keep or free; `NULL` when it could
 *         make none.
 */
static
struct dj_test_suite*
d_internal_test_suite_worker_loop(
    const struct dj_test_suite*               _parent,
    const struct dj_internal_test_suite_line* _in,
    const struct dj_internal_test_suite_line* _out
)
{
    struct dj_test_suite* const suite =
        d_internal_test_suite_worker_suite(_parent,
                                           _out);
    const struct dj_test_module_spec* module      = NULL;
    const struct dj_test_block_spec*  block       = NULL;
    bool                              module_open = false;
    bool                              block_open  = false;
    size_t                            last_test   = D_INTERNAL_TEST_SUITE_NONE;
    int32_t                           last_task   = -1;

    // no suite: the parent fails the task it hands
    if (!suite)
    {
        return NULL;
    }

    for (;;)
    {
        struct dj_internal_test_suite_job job;
        const bool got  = d_internal_test_suite_job_take(_in,
                                                         suite,
                                                         &job);
        const bool done = ( (!got) ||
                            (job.kind != D_INTERNAL_TEST_SUITE_JOB_TASK) );
        const bool away = ( (done) ||
                            (job.module != module) );

        // a block or a module left: its teardown, before the next test
        if ( (last_task >= 0) &&
             ( (away) ||
               (job.block != block) ) )
        {
            d_internal_test_suite_worker_leave(suite,
                                               away,
                                               last_test,
                                               last_task,
                                               _out);
            module_open = ( (module_open) &&
                            (!away) );
            block_open  = false;
            last_task   = -1;
        }

        // no more tasks
        if (done)
        {
            free(job.name);

            break;
        }

        module           = job.module;
        block            = job.block;
        suite->jobs_task = job.task;

        // a worker thread's test alone, or beside others (test_jobs.h)
        if (d_test_jobs_thread() != D_TEST_JOBS_NO_THREAD)
        {
            (void)d_test_jobs_thread_set((job.serial) ? D_TEST_JOBS_ALONE
                                                      : D_TEST_JOBS_BESIDE);
        }

        const size_t records = suite->record_count;
        const bool   held    = d_internal_test_suite_add_test(
                                   suite,
                                   job.module,
                                   job.block,
                                   job.row,
                                   job.name,
                                   (job.each < 0)
                                       ? D_INTERNAL_TEST_SUITE_NONE
                                       : (size_t)job.each,
                                   &block_open,
                                   &module_open);

        d_internal_test_suite_close_test(suite);
        d_internal_test_suite_worker_result(suite,
                                            held,
                                            records,
                                            job.task,
                                            _out);
        last_task = (held) ? job.task : -1;
        last_test = suite->open_test;
        free(job.name);
    }

    // the run's fixtures this worker set up end with it (test_fixture.h)
    d_test_fixtures_end(D_TEST_FIXTURE_RUN);

    return suite;
}

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
/**
 * @brief A worker process's life: the worker's work, then its directory,
 *        unless it kept one in it (test_scope.h), and its end. Its suite is
 *        the process's to the end.
 *
 * @param[in] _parent  the parent's suite, as the fork copied it.
 * @param[in] _in      the pipe it takes its tasks from.
 * @param[in] _out     the pipe it sends its results down.
 */
static
void
d_internal_test_suite_worker(
    const struct dj_test_suite* _parent,
    int                         _in,
    int                         _out
)
{
    const struct dj_internal_test_suite_line in  = { _in, NULL, false };
    const struct dj_internal_test_suite_line out = { _out, NULL, true };

    // no suite: the parent fails the task it hands
    if (!d_internal_test_suite_worker_loop(_parent,
                                           &in,
                                           &out))
    {
        _exit(3);
    }

    d_test_scope_worker_end();
    fflush(NULL);
    _exit(0);

    return;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
/**
 * @brief A worker thread's life: a worker thread, its own directory in the
 *        run's (test_scope.h), the worker's work, then its suite freed and
 *        its directory gone, unless it kept one in it; its end told to the
 *        parent, which joins it.
 *
 * @param[in] _arg  its mailbox.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_test_suite_thread(
    void* _arg
)
{
    struct dj_internal_test_suite_mail* const mail =
        (struct dj_internal_test_suite_mail*)_arg;
    const struct dj_internal_test_suite_line  in   = { -1, mail, false };
    const struct dj_internal_test_suite_line  out  = { -1, mail, true };

    (void)d_test_jobs_thread_set(D_TEST_JOBS_BESIDE);
    (void)d_test_scope_thread_begin(mail->run_dir,
                                    mail->number);
    d_test_suite_free(d_internal_test_suite_worker_loop(mail->parent,
                                                        &in,
                                                        &out));
    d_test_scope_thread_end();
    (void)d_test_jobs_thread_set(D_TEST_JOBS_NO_THREAD);

    // its end, for the parent to join
    (void)d_mutex_lock(&mail->post->lock);
    mail->left = true;
    (void)d_cond_signal(&mail->post->wake);
    (void)d_mutex_unlock(&mail->post->lock);

    return D_THREAD_SUCCESS;
}
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

// 25.5   The parent
//------------------------------------------------------------------------------

// dj_internal_test_suite_worker_slot
//   struct: a worker as the parent keeps it: a process or a thread.
struct dj_internal_test_suite_worker_slot
{
    bool                        alive;     // a worker is in the slot
    long                        pid;       // a process's; 0 for a thread's
    struct dj_internal_test_suite_line
                                to;        // its tasks' line
    int                         results;   // a process's results' pipe end
    struct dj_internal_test_suite_mail*
                                mail;      // a thread's mailbox; NULL
                                           // for a process
    size_t                      task;      // the task it runs, or NONE
    size_t                      last;      // a task whose late bytes it owes,
                                           // or NONE
    bool                        ending;    // told there are no more tasks
    bool                        begun;     // its test's function runs
    uint64_t                    begun_ns;  // since then
    unsigned long               limit_ms;  // that function's limit; 0 none
    struct dj_test_suite_writer in;        // what it sent, not yet taken
};

// dj_internal_test_suite_jobs
//   struct: a jobs run in the parent: its plan, its workers, and how far it
// has come.
struct dj_internal_test_suite_jobs
{
    struct dj_test_suite*                      suite;
    struct dj_internal_test_suite_plan*        plan;
    size_t*                                    order;     // the hand-out order
    struct dj_internal_test_suite_worker_slot* workers;
    size_t                                     count;     // how many slots
    int                                        mode;      // D_TEST_JOBS_*
    size_t                                     next;      // in order[]
    size_t                                     applied;   // in the run's order
    size_t                                     serial;    // a serial task out,
                                                          // or NONE
    bool                                       stopping;  // hand out no more
    size_t                                     failures;  // results that failed
    const struct dj_test_module_spec*          module;    // the parent's open
    const struct dj_test_block_spec*           block;     // module and block
    bool                                       module_open;
    bool                                       block_open;
    size_t                                     started;   // threads started
    struct dj_internal_test_suite_post*        post;      // threads' lock and
                                                          // wake; NULL for
                                                          // processes
};

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
/**
 * @brief Starts a worker process in a slot: two pipes and a fork.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _slot  the slot, with no worker.
 * @return `true` when the worker started.
 */
static
bool
d_internal_test_suite_worker_start(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot
)
{
    struct dj_internal_test_suite_worker_slot* const slot =
        &_jobs->workers[_slot];
    int tasks[2]   = { -1, -1 };
    int results[2] = { -1, -1 };

    // the run's directory first, so each worker's own is in it, where this
    // process finds what a lost worker left (test_scope.h)
    (void)d_test_scope_before_fork();
    fflush(NULL);

    if (pipe(tasks) != 0)
    {
        return false;
    }

    if (pipe(results) != 0)
    {
        close(tasks[0]);
        close(tasks[1]);

        return false;
    }

    const pid_t pid = fork();

    // no worker
    if (pid < 0)
    {
        close(tasks[0]);
        close(tasks[1]);
        close(results[0]);
        close(results[1]);

        return false;
    }

    // the worker: none of the other workers' pipes, then its life
    if (pid == 0)
    {
        for (size_t i = 0; i < _jobs->count; i++)
        {
            if (_jobs->workers[i].pid != 0)
            {
                close(_jobs->workers[i].to.fd);
                close(_jobs->workers[i].results);
            }
        }

        close(tasks[1]);
        close(results[0]);
        (void)d_test_scope_worker_begin((long)getpid());
        d_internal_test_suite_worker(_jobs->suite,
                                     tasks[0],
                                     results[1]);
    }

    close(tasks[0]);
    close(results[1]);
    memset(slot,
           0,
           sizeof(*slot));
    slot->alive   = true;
    slot->pid     = (long)pid;
    slot->to.fd   = tasks[1];
    slot->to.mail = NULL;
    slot->to.up   = false;
    slot->results = results[0];
    slot->task    = D_INTERNAL_TEST_SUITE_NONE;
    slot->last    = D_INTERNAL_TEST_SUITE_NONE;

    return true;
}

/**
 * @brief Ends a worker's slot: its pipes closed and its process reaped.
 *
 * @param[in,out] _slot  the slot.
 * @param[in]     _kill  whether the worker is killed first.
 * @return the worker's status, as waitpid gives it.
 */
static
int
d_internal_test_suite_worker_end(
    struct dj_internal_test_suite_worker_slot* _slot,
    bool                                       _kill
)
{
    int status = 0;

    close(_slot->to.fd);
    close(_slot->results);

    if (_kill)
    {
        (void)kill((pid_t)_slot->pid,
                   SIGKILL);
    }

    // the worker, waiting again when interrupted
    while ( (waitpid((pid_t)_slot->pid,
                     &status,
                     0) < 0) &&
            (errno == EINTR) )
    {
    }

    free(_slot->in.text);
    memset(_slot,
           0,
           sizeof(*_slot));
    _slot->task = D_INTERNAL_TEST_SUITE_NONE;
    _slot->last = D_INTERNAL_TEST_SUITE_NONE;

    return status;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
/**
 * @brief Starts a worker thread in a slot: a mailbox, and a thread, which
 *        takes its own directory in the run's (test_scope.h).
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _slot  the slot, with no worker.
 * @return `true` when the thread started.
 */
static
bool
d_internal_test_suite_thread_start(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot
)
{
    struct dj_internal_test_suite_worker_slot* const slot =
        &_jobs->workers[_slot];
    struct dj_internal_test_suite_mail* const        mail =
        (struct dj_internal_test_suite_mail*)calloc(1,
                                                    sizeof(*mail));

    // no mailbox, or no wake for it
    if ( (!mail) ||
         (d_cond_init(&mail->wake) != D_MUTEX_SUCCESS) )
    {
        free(mail);

        return false;
    }

    // the run's directory first, so each thread's own is in it
    mail->post    = _jobs->post;
    mail->parent  = _jobs->suite;
    mail->number  = (long)++_jobs->started;
    mail->run_dir = (d_test_scope_before_fork())
                        ? d_internal_test_scope_strdup(d_test_scope_run_dir())
                        : NULL;

    if (d_thread_create(&mail->thread,
                        &d_internal_test_suite_thread,
                        mail) != D_MUTEX_SUCCESS)
    {
        (void)d_cond_destroy(&mail->wake);
        free(mail->run_dir);
        free(mail);

        return false;
    }

    memset(slot,
           0,
           sizeof(*slot));
    slot->alive   = true;
    slot->to.fd   = -1;
    slot->to.mail = mail;
    slot->to.up   = false;
    slot->results = -1;
    slot->mail    = mail;
    slot->task    = D_INTERNAL_TEST_SUITE_NONE;
    slot->last    = D_INTERNAL_TEST_SUITE_NONE;

    return true;
}

/**
 * @brief Ends a worker thread's slot: the thread joined, once it has told
 *        its end, and its mailbox freed.
 *
 * @param[in,out] _slot  the slot.
 */
static
void
d_internal_test_suite_thread_end(
    struct dj_internal_test_suite_worker_slot* _slot
)
{
    struct dj_internal_test_suite_mail* const mail = _slot->mail;

    if (mail)
    {
        (void)d_thread_join(mail->thread,
                            NULL);
        (void)d_cond_destroy(&mail->wake);
        free(mail->down.text);
        free(mail->up.text);
        free(mail->run_dir);
        free(mail);
    }

    free(_slot->in.text);
    memset(_slot,
           0,
           sizeof(*_slot));
    _slot->task = D_INTERNAL_TEST_SUITE_NONE;
    _slot->last = D_INTERNAL_TEST_SUITE_NONE;

    return;
}
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/**
 * @brief Starts a worker in a slot, as the run's mode makes them: a thread,
 *        or a process.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _slot  the slot, with no worker.
 * @return `true` when the worker started.
 */
static
bool
d_internal_test_suite_slot_start(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot
)
{
#if D_TEST_SUITE_HAS_JOB_THREADS
    if (_jobs->mode == D_TEST_JOBS_THREAD)
    {
        return d_internal_test_suite_thread_start(_jobs,
                                                  _slot);
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    return d_internal_test_suite_worker_start(_jobs,
                                              _slot);
#endif  // !defined(_WIN32)
#else
    (void)_jobs;
    (void)_slot;

    return false;
#endif  // D_TEST_SUITE_HAS_JOBS
}

/**
 * @brief Says whether a worker's result failed its test, for the run's
 *        stop: a failed check, or none, and not skipped; and whether the
 *        worker's run stopped.
 *
 * @param[in]  _bytes    the result.
 * @param[in]  _length   its length.
 * @param[out] _stopped  whether the worker's run stopped.
 * @return `true` when the test failed.
 */
static
bool
d_internal_test_suite_result_failed(
    const char* _bytes,
    size_t      _length,
    bool*       _stopped
)
{
    int32_t fields[14] = {0};

    *_stopped = false;

    // a result cut short fails its test
    if (_length < sizeof(fields))
    {
        return true;
    }

    memcpy(fields,
           _bytes,
           sizeof(fields));
    *_stopped = (fields[11] != 0);

    return ( (fields[3] == 0)  &&
             (fields[4] == 0)  &&
             ( (fields[1] == 0) ||
               (fields[2] != 0) ) );
}

/**
 * @brief Takes a worker's result for its task: kept for the report, and
 *        counted toward the run's stop.
 *
 * @param[in,out] _jobs    the run.
 * @param[in]     _slot    the worker's slot.
 * @param[in]     _task    the task.
 * @param[in]     _bytes   the result.
 * @param[in]     _length  its length.
 */
static
void
d_internal_test_suite_jobs_result(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot,
    size_t                              _task,
    const char*                         _bytes,
    size_t                              _length
)
{
    struct dj_internal_test_suite_worker_slot* const slot =
        &_jobs->workers[_slot];
    struct dj_internal_test_suite_task* const task =
        &_jobs->plan->tasks[_task];
    const struct dj_test_suite_options* const options =
        &_jobs->suite->options;
    bool stopped = false;

    task->state  = D_INTERNAL_TEST_SUITE_TASK_DONE;
    task->result = (char*)malloc(_length + 1u);

    // no memory for it, or an empty one: the worker could not open its test
    if ( (!task->result) ||
         (_length == 0u) )
    {
        (void)snprintf(task->lost,
                       sizeof(task->lost),
                       "%s",
                       (task->result) ? "the worker could not open the test"
                                      : "no memory for the worker's result");
    }
    else
    {
        memcpy(task->result,
               _bytes,
               _length);
        task->result_length = _length;
    }

    // a failure counts toward the run's stop, which hands out no more
    if (d_internal_test_suite_result_failed(_bytes,
                                            _length,
                                            &stopped))
    {
        _jobs->failures++;
        _jobs->stopping = ( (_jobs->stopping)           ||
                            (options->stop_on_failure)  ||
                            ( (options->max_failures != 0u) &&
                              (_jobs->failures >=
                               options->max_failures) ) );
    }

    _jobs->stopping = ( (_jobs->stopping) ||
                        (stopped) );
    slot->task      = D_INTERNAL_TEST_SUITE_NONE;
    slot->begun     = false;
    slot->last      = _task;

    // a serial test's end lets the others go on
    if (_jobs->serial == _task)
    {
        _jobs->serial = D_INTERNAL_TEST_SUITE_NONE;
    }

    // a child for each test: its one test done, it leaves, its late bytes
    // to come
    if (_jobs->mode == D_TEST_JOBS_CHILD)
    {
        slot->ending = d_internal_test_suite_job_send(
                           &slot->to,
                           D_INTERNAL_TEST_SUITE_JOB_END,
                           -1,
                           NULL,
                           0u);
    }

    return;
}

/**
 * @brief Takes each whole message a worker has sent.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _slot  the worker's slot.
 */
static
void
d_internal_test_suite_jobs_take(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot
)
{
    struct dj_internal_test_suite_worker_slot* const slot =
        &_jobs->workers[_slot];
    size_t taken = 0;

    // each message whose bytes are all in
    for (;;)
    {
        const char* at        = slot->in.text + taken;
        const char* end       = slot->in.text + slot->in.length;
        int32_t     header[3] = { 0, 0, 0 };

        if ( (!slot->in.text)                                         ||
             (!d_internal_test_suite_take_int(&at, end, &header[0]))  ||
             (!d_internal_test_suite_take_int(&at, end, &header[1]))  ||
             (!d_internal_test_suite_take_int(&at, end, &header[2]))  ||
             (header[2] < 0)                                          ||
             ((size_t)(end - at) < (size_t)header[2]) )
        {
            break;
        }

        const size_t task = (size_t)header[1];
        const bool   ours = ( (header[1] >= 0) &&
                              (task < _jobs->plan->count) );

        // the test's function began, with its limit, or returned
        if (header[0] == D_INTERNAL_TEST_SUITE_JOB_BEGUN)
        {
            int32_t limit = 0;

            (void)d_internal_test_suite_take_int(&at,
                                                 end,
                                                 &limit);
            at             -= sizeof(limit);
            slot->begun     = true;
            slot->begun_ns  = d_clock_ns();
            slot->limit_ms  = (limit > 0) ? (unsigned long)limit : 0ul;
        }
        else if (header[0] == D_INTERNAL_TEST_SUITE_JOB_ENDED)
        {
            slot->begun = false;
        }
        else if ( (header[0] == D_INTERNAL_TEST_SUITE_JOB_RESULT) &&
                  (ours) )
        {
            d_internal_test_suite_jobs_result(_jobs,
                                              _slot,
                                              task,
                                              at,
                                              (size_t)header[2]);
        }
        else if ( (header[0] == D_INTERNAL_TEST_SUITE_JOB_LATE) &&
                  (ours) )
        {
            struct dj_internal_test_suite_task* const one =
                &_jobs->plan->tasks[task];

            one->late = (char*)malloc((size_t)header[2] + 1u);

            if (one->late)
            {
                memcpy(one->late,
                       at,
                       (size_t)header[2]);
                one->late_length = (size_t)header[2];
            }

            one->state = D_INTERNAL_TEST_SUITE_TASK_FINAL;

            if (slot->last == task)
            {
                slot->last = D_INTERNAL_TEST_SUITE_NONE;
            }
        }

        taken = (size_t)((at + header[2]) - slot->in.text);
    }

    // what was taken leaves the buffer
    if (taken != 0u)
    {
        memmove(slot->in.text,
                slot->in.text + taken,
                slot->in.length - taken);
        slot->in.length -= taken;
    }

    return;
}

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
/**
 * @brief Says how a worker process ended, as a lost test's failure says it.
 *
 * @param[in]  _status  how it ended, as waitpid gave it.
 * @param[out] _how     receives the words.
 * @param[in]  _size    their room.
 */
static
void
d_internal_test_suite_jobs_ended(
    int    _status,
    char*  _how,
    size_t _size
)
{
    if (WIFSIGNALED(_status))
    {
        (void)snprintf(_how,
                       _size,
                       "crashed: signal %d",
                       WTERMSIG(_status));
    }
    else
    {
        (void)snprintf(_how,
                       _size,
                       "its worker ended without its result");
    }

    return;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

/**
 * @brief A worker's tests when it is gone: the one it ran fails as lost,
 *        saying how, with the directory it kept; the one whose late bytes it
 *        owed is final as it is.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _task  the task it ran, or NONE.
 * @param[in]     _last  the task whose late bytes it owed, or NONE.
 * @param[in]     _how   how it was lost.
 * @param[in]     _kept  its kept directory, owned; or `NULL`.
 */
static
void
d_internal_test_suite_jobs_lose(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _task,
    size_t                              _last,
    const char*                         _how,
    char*                               _kept
)
{
    // the test it ran fails: past its limit, a crash, or no result
    if (_task != D_INTERNAL_TEST_SUITE_NONE)
    {
        struct dj_internal_test_suite_task* const one =
            &_jobs->plan->tasks[_task];

        (void)snprintf(one->lost,
                       sizeof(one->lost),
                       "%s",
                       _how);
        free(one->kept);
        one->kept  = _kept;
        one->state = D_INTERNAL_TEST_SUITE_TASK_FINAL;
        _jobs->failures++;
        _jobs->stopping = ( (_jobs->stopping)                        ||
                            (_jobs->suite->options.stop_on_failure)  ||
                            ( (_jobs->suite->options.max_failures != 0u) &&
                              (_jobs->failures >=
                               _jobs->suite->options.max_failures) ) );

        if (_jobs->serial == _task)
        {
            _jobs->serial = D_INTERNAL_TEST_SUITE_NONE;
        }
    }
    else
    {
        free(_kept);
    }

    // a test whose teardowns did not get to say more is final as it is
    if ( (_last != D_INTERNAL_TEST_SUITE_NONE) &&
         (_jobs->plan->tasks[_last].state != D_INTERNAL_TEST_SUITE_TASK_FINAL) )
    {
        _jobs->plan->tasks[_last].state = D_INTERNAL_TEST_SUITE_TASK_FINAL;
    }

    return;
}

/**
 * @brief A worker gone: a process by a crash, a kill or its end, or a thread
 *        by its end; what it ran is lost, said as it was.
 *
 * @param[in,out] _jobs     the run.
 * @param[in]     _slot     the worker's slot.
 * @param[in]     _timeout  whether it was killed at its test's limit.
 */
static
void
d_internal_test_suite_jobs_gone(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _slot,
    bool                                _timeout
)
{
    struct dj_internal_test_suite_worker_slot* const slot =
        &_jobs->workers[_slot];
    const size_t task = slot->task;
    const size_t last = slot->last;

#if D_TEST_SUITE_HAS_JOB_THREADS
    // a thread: joined; it ends only once it has told what it ran
    if (slot->mail)
    {
        d_internal_test_suite_thread_end(slot);
        d_internal_test_suite_jobs_lose(_jobs,
                                        task,
                                        last,
                                        "its worker ended without its result",
                                        NULL);

        return;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    const unsigned long limit  = slot->limit_ms;
    const long          pid    = slot->pid;
    const int           status = d_internal_test_suite_worker_end(slot,
                                                                  _timeout);
    const bool          keep   = (_jobs->suite->options.keep_temp !=
                                  D_TEST_SUITE_KEEP_TEMP_NEVER);
    char                how[96] = {0};

    if (_timeout)
    {
        (void)snprintf(how,
                       sizeof(how),
                       "timed out: killed at its %lu ms limit",
                       limit);
    }
    else
    {
        d_internal_test_suite_jobs_ended(status,
                                         how,
                                         sizeof(how));
    }

    d_internal_test_suite_jobs_lose(_jobs,
                                    task,
                                    last,
                                    how,
                                    d_test_scope_worker_lost(pid,
                                                             keep));
#endif  // !defined(_WIN32)
#else
    (void)_timeout;
    d_internal_test_suite_jobs_lose(_jobs,
                                    task,
                                    last,
                                    "its worker ended without its result",
                                    NULL);
#endif  // D_TEST_SUITE_HAS_JOBS

    return;
}

/**
 * @brief Says whether any worker runs a test.
 *
 * @param[in] _jobs  the run.
 * @return `true` when one does.
 */
static
bool
d_internal_test_suite_jobs_busy(
    const struct dj_internal_test_suite_jobs* _jobs
)
{
    for (size_t i = 0; i < _jobs->count; i++)
    {
        if ( (_jobs->workers[i].alive) &&
             (_jobs->workers[i].task != D_INTERNAL_TEST_SUITE_NONE) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Hands out what it can: a task to each worker without one, in the
 *        hand-out order; a serial task waits until none runs, and runs alone.
 *        A child for each test takes one and leaves; a worker with nothing
 *        left to take is told so.
 *
 * @param[in,out] _jobs  the run.
 */
static
void
d_internal_test_suite_jobs_hand(
    struct dj_internal_test_suite_jobs* _jobs
)
{
    struct dj_internal_test_suite_plan* const plan = _jobs->plan;

    for (size_t i = 0; i < _jobs->count; i++)
    {
        struct dj_internal_test_suite_worker_slot* const slot =
            &_jobs->workers[i];
        const bool left = ( (_jobs->stopping) ||
                            (_jobs->next >= plan->count) );

        // a worker that runs a test, or is leaving
        if ( ( (slot->alive) &&
               ( (slot->task != D_INTERNAL_TEST_SUITE_NONE) ||
                 (slot->ending) ) ) )
        {
            continue;
        }

        // nothing left to hand out: a worker is told, and leaves
        if (left)
        {
            if (slot->alive)
            {
                slot->ending = d_internal_test_suite_job_send(
                                   &slot->to,
                                   D_INTERNAL_TEST_SUITE_JOB_END,
                                   -1,
                                   NULL,
                                   0u);
            }

            continue;
        }

        const size_t task = _jobs->order[_jobs->next];

        // a serial test running, or one waiting for the others to end
        if ( (_jobs->serial != D_INTERNAL_TEST_SUITE_NONE) ||
             ( (plan->tasks[task].serial) &&
               (d_internal_test_suite_jobs_busy(_jobs)) ) )
        {
            return;
        }

        // a worker for the slot: the first, a new one after a loss, or a
        // child for each test
        if ( (!slot->alive) &&
             (!d_internal_test_suite_slot_start(_jobs,
                                                i)) )
        {
            (void)snprintf(plan->tasks[task].lost,
                           sizeof(plan->tasks[task].lost),
                           "no worker could be started for it");
            plan->tasks[task].state = D_INTERNAL_TEST_SUITE_TASK_FINAL;
            _jobs->next++;

            continue;
        }

        // the worker's last test is final now if this one is under its block;
        // otherwise its late bytes come as the worker leaves the block
        if ( (slot->last != D_INTERNAL_TEST_SUITE_NONE) &&
             (d_internal_test_suite_same_block(&plan->tasks[slot->last],
                                               &plan->tasks[task])) )
        {
            plan->tasks[slot->last].state = D_INTERNAL_TEST_SUITE_TASK_FINAL;
            slot->last = D_INTERNAL_TEST_SUITE_NONE;
        }

        // a task the line would not take is lost with its worker
        if (!d_internal_test_suite_job_hand(&slot->to,
                                            plan,
                                            task))
        {
            slot->task = task;
            d_internal_test_suite_jobs_gone(_jobs,
                                            i,
                                            false);
            _jobs->next++;

            continue;
        }

        plan->tasks[task].state = D_INTERNAL_TEST_SUITE_TASK_OUT;
        slot->task              = task;
        slot->begun             = false;
        _jobs->next++;

        // a serial test runs alone
        if (plan->tasks[task].serial)
        {
            _jobs->serial = task;

            return;
        }
    }

    return;
}

/**
 * @brief Opens a task's module and block in the parent's report as they
 *        change, without their hooks, which ran in the workers.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _task  the task.
 * @return `true` when its block is open.
 */
static
bool
d_internal_test_suite_jobs_open(
    struct dj_internal_test_suite_jobs*       _jobs,
    const struct dj_internal_test_suite_task* _task
)
{
    struct dj_test_suite* const suite = _jobs->suite;

    // a new module, or a new block, opens here
    if (_task->module != _jobs->module)
    {
        _jobs->module_open = false;
        _jobs->block_open  = false;
    }
    else if (_task->block != _jobs->block)
    {
        _jobs->block_open = false;
    }

    _jobs->module = _task->module;
    _jobs->block  = _task->block;

    if (!_jobs->module_open)
    {
        suite->next_setup    = NULL;
        suite->next_teardown = NULL;
        suite->row_tags      = _task->module->tags;
        _jobs->module_open   =
            d_internal_test_suite_open(suite,
                                       D_INTERNAL_TEST_SUITE_KIND_MODULE,
                                       _task->module->name,
                                       _task->module->descriptor);
    }

    if ( (_jobs->module_open) &&
         (!_jobs->block_open) )
    {
        memset(&suite->pending,
               0,
               sizeof(suite->pending));
        suite->row_tags   = _task->block->tags;
        _jobs->block_open =
            d_internal_test_suite_open(suite,
                                       D_INTERNAL_TEST_SUITE_KIND_BLOCK,
                                       _task->block->name,
                                       _task->block->descriptor);
    }

    return _jobs->block_open;
}

/**
 * @brief Tells the parent's report of one task: its module and block opened
 *        here as they change, without their hooks, which ran in the workers,
 *        then its test, filled in from what its worker sent, or failed as
 *        lost, or not run, and ended.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _task  the task.
 */
static
void
d_internal_test_suite_jobs_tell(
    struct dj_internal_test_suite_jobs* _jobs,
    size_t                              _task
)
{
    struct dj_test_suite* const               suite = _jobs->suite;
    const struct dj_internal_test_suite_task* task  =
        &_jobs->plan->tasks[_task];
    const bool                                open  =
        d_internal_test_suite_jobs_open(_jobs,
                                        task);

    // its test: opened and ended as a worker's, so only told
    suite->row_tags = task->row->tags;
    suite->remote   = true;

    if ( (open) &&
         (d_internal_test_suite_open(suite,
                                     D_INTERNAL_TEST_SUITE_KIND_TEST,
                                     task->name,
                                     task->row->descriptor)) )
    {
        const size_t index = suite->open_test;

        // never handed out: the run stopped first
        if (task->state == D_INTERNAL_TEST_SUITE_TASK_WAITING)
        {
            suite->nodes[index].not_run = true;
        }
        else if (task->lost[0] != '\0')
        {
            (void)d_internal_test_suite_count(suite,
                                              false,
                                              task->lost,
                                              NULL,
                                              NULL,
                                              0);

            // its worker's directory, kept with it (test_scope.h)
            if (task->kept)
            {
                (void)d_test_suite_note(suite,
                                        "kept its temporary directory: %s",
                                        task->kept);
            }
        }
        else if ( (!d_internal_test_suite_apply_result(suite,
                                                       index,
                                                       task->result,
                                                       task->result_length)) ||
                  ( (task->late) &&
                    (!d_internal_test_suite_apply_late(suite,
                                                       index,
                                                       task->late,
                                                       task->late_length)) ) )
        {
            (void)d_internal_test_suite_count(suite,
                                              false,
                                              "its worker's result came cut "
                                              "short",
                                              NULL,
                                              NULL,
                                              0);
        }

        d_internal_test_suite_close_test(suite);
    }

    suite->remote   = false;
    suite->row_tags = NULL;

    return;
}

/**
 * @brief Tells what is ready: in the run's order, each task once those
 *        before it are told; or each as it becomes final. A task never
 *        handed out is told once the run will hand out no more.
 *
 * @param[in,out] _jobs  the run.
 * @param[in]     _all   whether every task is told now, the run being over.
 */
static
void
d_internal_test_suite_jobs_report(
    struct dj_internal_test_suite_jobs* _jobs,
    bool                                _all
)
{
    struct dj_internal_test_suite_plan* const plan = _jobs->plan;

    // in the order they end: each final one not yet told
    if (_jobs->suite->options.jobs_report == D_TEST_JOBS_ENDED)
    {
        for (size_t i = 0; i < plan->count; i++)
        {
            struct dj_internal_test_suite_task* const task = &plan->tasks[i];

            if ( (task->state == D_INTERNAL_TEST_SUITE_TASK_FINAL) ||
                 ( (_all) &&
                   (task->state != D_INTERNAL_TEST_SUITE_TASK_FINAL + 1) ) )
            {
                d_internal_test_suite_jobs_tell(_jobs,
                                                i);
                task->state = D_INTERNAL_TEST_SUITE_TASK_FINAL + 1;
            }
        }

        return;
    }

    // in the run's order
    while (_jobs->applied < plan->count)
    {
        struct dj_internal_test_suite_task* const task =
            &plan->tasks[_jobs->applied];
        const int  state = task->state;
        const bool ready = ( (state == D_INTERNAL_TEST_SUITE_TASK_FINAL)  ||
                             ( (state == D_INTERNAL_TEST_SUITE_TASK_WAITING) &&
                               (_jobs->stopping) )                        ||
                             (_all) );

        if (!ready)
        {
            return;
        }

        d_internal_test_suite_jobs_tell(_jobs,
                                        _jobs->applied);
        _jobs->applied++;
    }

    return;
}

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
/**
 * @brief Reads what the workers sent, or their ends, once poll says.
 *
 * @param[in,out] _jobs   the run.
 * @param[in]     _waits  the pipes poll watched, with what it saw.
 * @param[in]     _slots  each pipe's worker.
 * @param[in]     _count  how many.
 */
static
void
d_internal_test_suite_jobs_read(
    struct dj_internal_test_suite_jobs* _jobs,
    const struct pollfd*                _waits,
    const size_t*                       _slots,
    size_t                              _count
)
{
    for (size_t w = 0; w < _count; w++)
    {
        const size_t i = _slots[w];

        if (_waits[w].revents == 0)
        {
            continue;
        }

        char          buffer[65536];
        const ssize_t got = read(_waits[w].fd,
                                 buffer,
                                 sizeof(buffer));

        // interrupted: read again next time
        if ( (got < 0) &&
             (errno == EINTR) )
        {
            continue;
        }

        // its end: gone, or left
        if (got <= 0)
        {
            d_internal_test_suite_jobs_gone(_jobs,
                                            i,
                                            false);

            continue;
        }

        d_internal_test_suite_put(&_jobs->workers[i].in,
                                  buffer,
                                  (size_t)got);
        d_internal_test_suite_jobs_take(_jobs,
                                        i);
    }

    return;
}

/**
 * @brief Waits for the worker processes: what they send, a worker gone, or
 *        a test at its limit, then takes what came.
 *
 * @param[in,out] _jobs  the run.
 * @return `false` when no worker is left to wait for.
 */
static
bool
d_internal_test_suite_jobs_wait_processes(
    struct dj_internal_test_suite_jobs* _jobs
)
{
    struct pollfd  waits[D_TEST_JOBS_MAX];
    size_t         slots[D_TEST_JOBS_MAX];
    size_t         count   = 0;
    int            wait_ms = -1;
    const uint64_t now     = d_clock_ns();

    // each live worker; the nearest limit bounds the wait
    for (size_t i = 0; i < _jobs->count; i++)
    {
        struct dj_internal_test_suite_worker_slot* const slot =
            &_jobs->workers[i];

        if (!slot->alive)
        {
            continue;
        }

        // a test at its limit: killed with its worker
        if ( (slot->begun)          &&
             (slot->limit_ms != 0) )
        {
            const uint64_t spent = (now - slot->begun_ns) / 1000000u;

            if (spent >= (uint64_t)slot->limit_ms)
            {
                d_internal_test_suite_jobs_gone(_jobs,
                                                i,
                                                true);

                continue;
            }

            const int left = (int)((uint64_t)slot->limit_ms - spent);

            wait_ms = ( (wait_ms < 0) ||
                        (left < wait_ms) ) ? left : wait_ms;
        }

        waits[count].fd      = slot->results;
        waits[count].events  = POLLIN;
        waits[count].revents = 0;
        slots[count]         = i;
        count++;
    }

    // no worker left
    if (count == 0u)
    {
        return false;
    }

    const int ready = poll(waits,
                           (nfds_t)count,
                           wait_ms);

    // interrupted, or a limit reached: the next wait sees to it
    if (ready <= 0)
    {
        return true;
    }

    // what each worker sent, or its end
    d_internal_test_suite_jobs_read(_jobs,
                                    waits,
                                    slots,
                                    count);

    return true;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
/**
 * @brief Waits for the worker threads: what they put in their mailboxes, or
 *        their ends, then takes what came. A thread is never killed, so a
 *        limit bounds no wait: a test past it fails as it returns, or its
 *        thread's watchdog ends the run.
 *
 * @param[in,out] _jobs  the run.
 * @return `false` when no worker is left to wait for.
 */
static
bool
d_internal_test_suite_jobs_wait_threads(
    struct dj_internal_test_suite_jobs* _jobs
)
{
    bool   live = false;
    bool   came = false;
    bool   left[D_TEST_JOBS_MAX];

    (void)d_mutex_lock(&_jobs->post->lock);

    // until a live worker has said something, or ended
    for (;;)
    {
        live = false;
        came = false;

        for (size_t i = 0; i < _jobs->count; i++)
        {
            struct dj_internal_test_suite_worker_slot* const slot =
                &_jobs->workers[i];

            left[i] = false;

            if (!slot->alive)
            {
                continue;
            }

            live = true;

            // what it said, moved to the slot to be taken outside the lock
            if (slot->mail->up.length != 0u)
            {
                d_internal_test_suite_put(&slot->in,
                                          slot->mail->up.text,
                                          slot->mail->up.length);
                slot->mail->up.length = 0u;
                came                  = true;
            }

            if (slot->mail->left)
            {
                left[i] = true;
                came    = true;
            }
        }

        if ( (!live) ||
             (came) )
        {
            break;
        }

        (void)d_cond_wait(&_jobs->post->wake,
                          &_jobs->post->lock);
    }

    (void)d_mutex_unlock(&_jobs->post->lock);

    // no worker left
    if (!live)
    {
        return false;
    }

    // what each said, then each end
    for (size_t i = 0; i < _jobs->count; i++)
    {
        if ( (_jobs->workers[i].alive) &&
             (_jobs->workers[i].in.length != 0u) )
        {
            d_internal_test_suite_jobs_take(_jobs,
                                            i);
        }

        if (left[i])
        {
            d_internal_test_suite_jobs_gone(_jobs,
                                            i,
                                            false);
        }
    }

    return true;
}
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/**
 * @brief Waits for the workers, as the run's mode makes them.
 *
 * @param[in,out] _jobs  the run.
 * @return `false` when no worker is left to wait for.
 */
static
bool
d_internal_test_suite_jobs_wait(
    struct dj_internal_test_suite_jobs* _jobs
)
{
#if D_TEST_SUITE_HAS_JOB_THREADS
    if (_jobs->post)
    {
        return d_internal_test_suite_jobs_wait_threads(_jobs);
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    return d_internal_test_suite_jobs_wait_processes(_jobs);
#endif  // !defined(_WIN32)
#else
    (void)_jobs;

    return false;
#endif  // D_TEST_SUITE_HAS_JOBS
}

#if D_TEST_SUITE_HAS_JOB_THREADS
/**
 * @brief Makes a run of worker threads' lock and wake.
 *
 * @return them, or `NULL` when they could not be made.
 */
static
struct dj_internal_test_suite_post*
d_internal_test_suite_post_new(void)
{
    struct dj_internal_test_suite_post* const post =
        (struct dj_internal_test_suite_post*)calloc(1,
                                                    sizeof(*post));

    if (!post)
    {
        return NULL;
    }

    if (d_mutex_init(&post->lock) != D_MUTEX_SUCCESS)
    {
        free(post);

        return NULL;
    }

    if (d_cond_init(&post->wake) != D_MUTEX_SUCCESS)
    {
        (void)d_mutex_destroy(&post->lock);
        free(post);

        return NULL;
    }

    return post;
}

/**
 * @brief Frees a run of worker threads' lock and wake, every thread joined.
 *
 * @param[in] _post  them; may be `NULL`.
 */
static
void
d_internal_test_suite_post_free(
    struct dj_internal_test_suite_post* _post
)
{
    if (_post)
    {
        (void)d_cond_destroy(&_post->wake);
        (void)d_mutex_destroy(&_post->lock);
        free(_post);
    }

    return;
}
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/**
 * @brief The run's loop: hand out, tell, wait, until no worker is left; then
 *        every task told.
 *
 * @param[in,out] _jobs  the run.
 */
static
void
d_internal_test_suite_jobs_loop(
    struct dj_internal_test_suite_jobs* _jobs
)
{
    // hand out, wait, tell, until no worker is left
    do
    {
        d_internal_test_suite_jobs_hand(_jobs);
        d_internal_test_suite_jobs_report(_jobs,
                                          false);
    }
    while (d_internal_test_suite_jobs_wait(_jobs));

    d_internal_test_suite_jobs_report(_jobs,
                                      true);

    return;
}

/*
d_internal_test_suite_jobs_run
  A jobs run: its tasks handed out a block at a time, its workers waited on,
and each told to the parent's report in the run's order or as it ends; then
the tasks it never reached, not run, and its workers reaped or joined. A
broken pipe is a worker process's end, not the run's.
*/
static
void
d_internal_test_suite_jobs_run(
    struct dj_test_suite*               _suite,
    struct dj_internal_test_suite_plan* _plan,
    size_t                              _jobs,
    int                                 _mode
)
{
    struct dj_internal_test_suite_jobs jobs;

    memset(&jobs,
           0,
           sizeof(jobs));
    jobs.suite   = _suite;
    jobs.plan    = _plan;
    jobs.mode    = _mode;
    jobs.count   = (_jobs < _plan->count) ? _jobs : _plan->count;
    jobs.serial  = D_INTERNAL_TEST_SUITE_NONE;
    jobs.order   = d_internal_test_suite_hand_order(_plan,
                                                    _suite->options.jobs_order);
    jobs.workers = (struct dj_internal_test_suite_worker_slot*)calloc(
                       (jobs.count != 0u) ? jobs.count : 1u,
                       sizeof(*jobs.workers));
#if D_TEST_SUITE_HAS_JOB_THREADS
    jobs.post    = (_mode == D_TEST_JOBS_THREAD)
                       ? d_internal_test_suite_post_new()
                       : NULL;
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    // no memory: every task lost, and said so
    if ( (!jobs.order)    ||
         (!jobs.workers)  ||
         ( (_mode == D_TEST_JOBS_THREAD) &&
           (!jobs.post) ) )
    {
        for (size_t i = 0; i < _plan->count; i++)
        {
            (void)snprintf(_plan->tasks[i].lost,
                           sizeof(_plan->tasks[i].lost),
                           "no memory to hand the run's tests out");
            _plan->tasks[i].state = D_INTERNAL_TEST_SUITE_TASK_FINAL;
        }

        d_internal_test_suite_jobs_report(&jobs,
                                          true);
#if D_TEST_SUITE_HAS_JOB_THREADS
        d_internal_test_suite_post_free(jobs.post);
#endif  // D_TEST_SUITE_HAS_JOB_THREADS
        free(jobs.order);
        free(jobs.workers);

        return;
    }

    for (size_t i = 0; i < jobs.count; i++)
    {
        jobs.workers[i].task = D_INTERNAL_TEST_SUITE_NONE;
        jobs.workers[i].last = D_INTERNAL_TEST_SUITE_NONE;
    }

#if D_TEST_SUITE_HAS_JOB_THREADS
    // worker threads: the probes' lists set before any starts, then their
    // run, every one joined by its end
    if (jobs.post)
    {
        (void)d_test_probes_configure(_suite->options.assume,
                                      _suite->options.deny,
                                      _suite->options.unknown_probe_fails);
        _suite->probes_set = true;
        d_internal_test_suite_jobs_loop(&jobs);
        d_internal_test_suite_post_free(jobs.post);
        jobs.post = NULL;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    // worker processes: a worker's end is read, not a signal that ends the
    // run
    if (_mode != D_TEST_JOBS_THREAD)
    {
        struct sigaction quiet;
        struct sigaction before;

        memset(&quiet,
               0,
               sizeof(quiet));
        quiet.sa_handler = SIG_IGN;
        sigemptyset(&quiet.sa_mask);
        (void)sigaction(SIGPIPE,
                        &quiet,
                        &before);
        d_internal_test_suite_jobs_loop(&jobs);
        (void)sigaction(SIGPIPE,
                        &before,
                        NULL);
    }
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

    // what the workers kept stays after the run (test_scope.h)
    d_test_scope_workers_ended();
    free(jobs.order);
    free(jobs.workers);

    return;
}

#endif  // D_INTERNAL_TEST_SUITE_ANY_JOBS


//==============================================================================
// 26. THE DEVELOPER LOOP
//==============================================================================

// D_INTERNAL_TEST_PROGRESS_LINE
//   constant: the marks a line of progress holds before it ends with its
// count.
#define D_INTERNAL_TEST_PROGRESS_LINE  64u

/**
 * @brief Writes text to a line of marks, then flushes it, so a mark shows as
 *        its test ends.
 *
 * @param[in] _progress  the line, which has somewhere to go.
 * @param[in] _text      the text.
 */
static
void
d_internal_test_progress_put(
    const struct dj_test_progress* _progress,
    const char*                    _text
)
{
    const size_t length = strlen(_text);

    // the ostream wins over the file
    if (_progress->ostream)
    {
        (void)d_ostream_write(_progress->ostream,
                              _text,
                              length);
        (void)d_ostream_flush(_progress->ostream);
    }
    else if (_progress->file)
    {
        (void)fwrite(_text,
                     1,
                     length,
                     _progress->file);
        (void)fflush(_progress->file);
    }

    return;
}

/*
d_test_progress_begin
  The marks go before the report, where it goes. A run with no report has
none, and so has a suite that opens its report's file only as it reports;
d_test_run_modules opens the file as the run starts, so its marks are there.
*/
void
d_test_progress_begin(
    struct dj_test_progress*            _progress,
    const struct dj_test_suite_options* _options
)
{
    // parameter validation
    if (!_progress)
    {
        return;
    }

    memset(_progress,
           0,
           sizeof(*_progress));

    // no marks asked; or an output by name, nowhere or a file opened late
    if ( (!_options)                                         ||
         (_options->progress != D_TEST_SUITE_PROGRESS_DOTS)  ||
         (_options->output) )
    {
        return;
    }

    // where the report goes: the ostream, the stream, or the console
    if (_options->ostream)
    {
        _progress->ostream = _options->ostream;
    }
    else
    {
        _progress->file = (_options->stream) ? _options->stream
                                             : D_INTERNAL_TEST_SUITE_CONSOLE;
    }

    _progress->color = d_test_suite_color_on(_options->color,
                                             _progress->file,
                                             _progress->ostream);

    return;
}

/*
d_test_progress_mark
  A line ends as its last mark is made, so a run that stops between tests
leaves whole lines; a pass is green, a failure red, the rest as a skip.
*/
void
d_test_progress_mark(
    struct dj_test_progress* _progress,
    char                     _mark,
    bool                     _counted
)
{
    char   text[48] = {0};
    size_t at       = 0u;

    // parameter validation; no mark, or nowhere to make it
    if ( (!_progress)     ||
         (_mark == '\0')  ||
         ( (!_progress->file) &&
           (!_progress->ostream) ) )
    {
        return;
    }

    const char* const sgr = (!_progress->color) ? ""
                          : (_mark == '.')      ? D_TEST_SUITE_SGR_PASS
                          : (_mark == 'F')      ? D_TEST_SUITE_SGR_FAIL
                                                : D_TEST_SUITE_SGR_SKIP;

    _progress->tests  += (_counted) ? 1u : 0u;
    _progress->column += 1u;
    at = (size_t)snprintf(text,
                          sizeof(text),
                          "%s%c%s",
                          sgr,
                          _mark,
                          (_progress->color) ? D_TEST_SUITE_SGR_RESET : "");

    // a full line ends with how many tests have ended
    if ( (_progress->column >= D_INTERNAL_TEST_PROGRESS_LINE) &&
         (at < sizeof(text)) )
    {
        (void)snprintf(text + at,
                       sizeof(text) - at,
                       "  %lu\n",
                       (unsigned long)_progress->tests);
        _progress->column = 0u;
    }

    d_internal_test_progress_put(_progress,
                                 text);

    return;
}

/*
d_test_progress_end
  A line not full is filled out with spaces, so its count stands where a full
line's does.
*/
void
d_test_progress_end(
    struct dj_test_progress* _progress
)
{
    char text[96] = {0};

    // parameter validation; a line with no mark on it
    if ( (!_progress) ||
         (_progress->column == 0u) )
    {
        return;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "%*s  %lu\n",
                   (int)(D_INTERNAL_TEST_PROGRESS_LINE - _progress->column),
                   "",
                   (unsigned long)_progress->tests);
    _progress->column = 0u;
    d_internal_test_progress_put(_progress,
                                 text);

    return;
}

/*
d_test_progress_mark_of
  As the report's verdict goes (d_internal_test_suite_verdict), so both
faces mark a test as their reports name it.
*/
char
d_test_progress_mark_of(
    const struct dj_test_suite_event_node* _node
)
{
    // nothing, or a test the run did not reach
    if ( (!_node) ||
         (_node->not_run) )
    {
        return '\0';
    }

    // a skip; an expected failure, one in quarantine and an unresolved test
    // say so
    if (_node->skipped)
    {
        return (_node->outcome == D_TEST_OUTCOME_XFAIL)       ? 'x'
             : (_node->outcome == D_TEST_OUTCOME_QUARANTINED) ? 'q'
             : (_node->outcome == D_TEST_OUTCOME_UNRESOLVED)  ? 'u'
                                                              : 's';
    }

    // a failed check, or none at all
    if ( (_node->checks_failed != 0u) ||
         (_node->checks == 0u) )
    {
        return 'F';
    }

    return (_node->outcome == D_TEST_OUTCOME_XPASS) ? 'X'
         : (_node->outcome == D_TEST_OUTCOME_FLAKY) ? 'f'
                                                    : '.';
}

/**
 * @brief Marks a test as its end is told (--progress=dots): its verdict's
 *        mark, none for a test the run did not reach; or, for a teardown that
 *        fails it after its mark, an 'F' that is not counted.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _index    the test.
 * @param[in]     _counted  `false` for the teardown's 'F'.
 */
static
void
d_internal_test_suite_progress(
    struct dj_test_suite* _suite,
    size_t                _index,
    bool                  _counted
)
{
    const struct dj_test_suite_node* const node = &_suite->nodes[_index];
    struct dj_test_suite_event_node        view;

    // no line to mark
    if ( (!_suite->progress.file) &&
         (!_suite->progress.ostream) )
    {
        return;
    }

    memset(&view,
           0,
           sizeof(view));
    view.checks        = node->checks;
    view.checks_failed = node->checks_failed;
    view.skipped       = ( (node->skipped) ||
                           (node->not_run) );
    view.not_run       = node->not_run;
    view.outcome       = node->outcome;
    d_test_progress_mark(&_suite->progress,
                         (_counted) ? d_test_progress_mark_of(&view) : 'F',
                         _counted);

    return;
}

/**
 * @brief Whether tags hold the focus tag (D_TEST_SUITE_FOCUS_TAG).
 *
 * @param[in] _tags  the tags; `NULL` holds none.
 * @return `true` when they do.
 */
static
bool
d_internal_test_suite_focused(
    const char* _tags
)
{
    return ( (_tags) &&
             (d_test_has_tag(_tags,
                             D_TEST_SUITE_FOCUS_TAG,
                             sizeof(D_TEST_SUITE_FOCUS_TAG) - 1u)) );
}

/**
 * @brief How many of the tests a spec run picks are tagged focus: by its
 *        filter and a rerun, each case of a row run as tests of their own
 *        counted apart.
 *
 * @param[in] _options  the run's options.
 * @param[in] _rerun    a rerun's state, or `NULL`.
 * @param[in] _modules  the module specs.
 * @param[in] _count    how many there are.
 * @return how many.
 */
static
size_t
d_internal_test_suite_focus_count(
    const struct dj_test_suite_options*      _options,
    const struct dj_test_state*              _rerun,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count
)
{
    const bool each  = (_options->each == D_TEST_EACH_TESTS);
    size_t     found = 0u;

    // each module's blocks' rows
    for (size_t m = 0; ( (_modules) && (m < _count) ); m++)
    {
        const struct dj_test_module_spec* const module = _modules[m];

        for (size_t b = 0; ( (module) && (b < module->count) ); b++)
        {
            const struct dj_test_block_spec* const block = &module->blocks[b];

            for (size_t t = 0; t < block->count; t++)
            {
                found += d_internal_test_suite_list_row(NULL,
                                                        _options->filter,
                                                        _rerun,
                                                        each,
                                                        true,
                                                        module,
                                                        block,
                                                        &block->tests[t]);
            }
        }
    }

    return found;
}

// dj_internal_test_slow
//   struct: a test the slowest list weighs: its time, its place in the run,
// and its path's parts.
struct dj_internal_test_slow
{
    double      ns;
    size_t      order;
    const char* module;
    const char* block;
    const char* name;
};

/**
 * @brief Orders tests slowest first, the run's order breaking ties.
 *
 * @param[in] _a  a dj_internal_test_slow.
 * @param[in] _b  another.
 * @return below 0 when `_a` comes first, above 0 when `_b` does.
 */
static
int
d_internal_test_suite_slower(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_test_slow* const a =
        (const struct dj_internal_test_slow*)_a;
    const struct dj_internal_test_slow* const b =
        (const struct dj_internal_test_slow*)_b;

    // the slower first
    if (a->ns != b->ns)
    {
        return (a->ns > b->ns) ? -1 : 1;
    }

    return (a->order < b->order) ? -1
         : (a->order > b->order) ? 1
                                 : 0;
}

/*
d_internal_test_suite_print_slowest
  Only the tests the run timed are weighed: one it did not reach, and one it
left out of its report, has no time to give.
*/
static
void
d_internal_test_suite_print_slowest(
    const struct dj_test_suite*     _suite,
    const struct dj_test_suite_out* _out
)
{
    struct dj_internal_test_slow* const slow =
        (struct dj_internal_test_slow*)malloc(
            ( (_suite->node_count != 0u) ? _suite->node_count : 1u ) *
            sizeof(struct dj_internal_test_slow));
    const char* module = "";
    const char* block  = "";
    size_t      count  = 0u;

    // no memory: no list, rather than a wrong one
    if (!slow)
    {
        return;
    }

    // each timed test, with the headings above it
    for (size_t i = 0; i < _suite->node_count; i++)
    {
        const struct dj_test_suite_node* const node = &_suite->nodes[i];
        const char* const name = (node->name) ? node->name : "";

        if (node->kind == D_INTERNAL_TEST_SUITE_KIND_MODULE)
        {
            module = name;
            block  = "";
        }
        else if (node->kind == D_INTERNAL_TEST_SUITE_KIND_BLOCK)
        {
            block = name;
        }
        else if ( (node->timed)     &&
                  (!node->omitted)  &&
                  (!node->not_run) )
        {
            slow[count].ns     = d_internal_test_suite_elapsed(node,
                                                               _out->now_ns);
            slow[count].order  = i;
            slow[count].module = module;
            slow[count].block  = block;
            slow[count].name   = name;
            count++;
        }
    }

    qsort(slow,
          count,
          sizeof(*slow),
          d_internal_test_suite_slower);

    const size_t listed = (count < _suite->options.durations)
                              ? count
                              : _suite->options.durations;

    d_internal_test_suite_out_printf(_out,
                                     "\n-- slowest %lu --\n",
                                     (unsigned long)listed);

    // each, its time in a column
    for (size_t i = 0; i < listed; i++)
    {
        char time[48] = {0};

        (void)d_test_suite_format_time(slow[i].ns,
                                       _out->time_unit,
                                       time,
                                       sizeof(time));
        d_internal_test_suite_out_printf(_out,
                                         "  %12s  %s/%s/%s\n",
                                         time,
                                         slow[i].module,
                                         slow[i].block,
                                         slow[i].name);
    }

    free(slow);

    return;
}

// D_INTERNAL_TEST_WATCH_FILES
//   constant: the most files a watch looks at, under all its paths.
#define D_INTERNAL_TEST_WATCH_FILES  100000u

// D_INTERNAL_TEST_WATCH_DEPTH
//   constant: how far beneath a directory it watches a watch looks.
#define D_INTERNAL_TEST_WATCH_DEPTH  32u

// D_INTERNAL_TEST_WATCH_OWN
//   constant: the run's own files a watch passes over: its report, its three
// streams, its state file and the file a state is written to first.
#define D_INTERNAL_TEST_WATCH_OWN    6u

// D_INTERNAL_TEST_WATCH_NOT_HERE
//   constant: why a watch cannot be had where D_TEST_SUITE_HAS_WATCH is 0;
// the watcher script, which watches from outside, is named after it.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #define D_INTERNAL_TEST_WATCH_NOT_HERE                                    \
        "not on Windows: a running program's file cannot be written there"
#elif !D_ENV_IS_OS_POSIX_LIKE_OR_ANDROID(D_ENV_OS_ID)
    #define D_INTERNAL_TEST_WATCH_NOT_HERE                                    \
        "not here: this system cannot run a program again in its place"
#else
    #define D_INTERNAL_TEST_WATCH_NOT_HERE                                    \
        "not in this build: it names no POSIX level (_XOPEN_SOURCE=700)"
#endif  // D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// dj_internal_test_watch_look
//   struct: what a watch saw in one look: the sum of each file's own hash,
// so the order a directory gives its names in does not count, and how many.
struct dj_internal_test_watch_look
{
    uint64_t sum;
    size_t   files;
};

// dj_test_watch
//   struct: a watch (test_suite.h, 3.17), from before a run to after it.
struct dj_test_watch
{
    char**        argv;         // the program's arguments, the watch's after
                                // them, then NULL; the array owned
    char*         added[2];     // the arguments it added; owned
    char*         self;         // the program's own file; owned
    char**        paths;        // what it watches, made absolute; owned
    size_t        path_count;
    bool          watches_self; // whether that is the program's own file
    char*         own[D_INTERNAL_TEST_WATCH_OWN];  // the run's own; owned
    size_t        own_count;
    uint64_t      own_dev[D_INTERNAL_TEST_WATCH_OWN];  // as a look found them
    uint64_t      own_ino[D_INTERNAL_TEST_WATCH_OWN];
    bool          own_there[D_INTERNAL_TEST_WATCH_OWN];
    char*         state;        // the state file it gave the run; owned
    char*         command;      // run before the program runs again; owned
    char*         said;         // what it says it watches; owned
    unsigned long interval_ms;  // how often it looks
    bool          full;         // a look stopped at its most files
    struct dj_internal_test_watch_look seen;  // as the run began
    char          path[D_FILE_PATH_MAX];      // a look's path
};

/**
 * @brief Frees a watch and what it owns.
 *
 * @param[in] _watch  the watch; `NULL` is ignored.
 */
void
d_test_watch_free(
    struct dj_test_watch* _watch
)
{
    // parameter validation
    if (!_watch)
    {
        return;
    }

    free(_watch->argv);
    free(_watch->added[0]);
    free(_watch->added[1]);
    free(_watch->self);

    // each path, then the list
    for (size_t i = 0; i < _watch->path_count; i++)
    {
        free(_watch->paths[i]);
    }

    free(_watch->paths);

    // each of the run's own files
    for (size_t i = 0; i < _watch->own_count; i++)
    {
        free(_watch->own[i]);
    }

    free(_watch->state);
    free(_watch->command);
    free(_watch->said);
    free(_watch);

    return;
}

#if D_TEST_SUITE_HAS_WATCH
#if !defined(_WIN32)
/**
 * @brief Copies part of a string.
 *
 * @param[in] _text    the string.
 * @param[in] _length  how many bytes of it.
 * @return the copy, the caller's to free; or `NULL` when memory ran out.
 */
static
char*
d_internal_test_watch_copy(
    const char* _text,
    size_t      _length
)
{
    char* const copy = (char*)malloc(_length + 1u);

    // allocation failed
    if (!copy)
    {
        return NULL;
    }

    memcpy(copy,
           _text,
           _length);
    copy[_length] = '\0';

    return copy;
}

/**
 * @brief Makes a path absolute against the current directory, which a test
 *        may move.
 *
 * @param[in] _path  the path.
 * @return the absolute path, the caller's to free; or `NULL`.
 */
static
char*
d_internal_test_watch_absolute(
    const char* _path
)
{
    char here[D_FILE_PATH_MAX];
    char joined[D_FILE_PATH_MAX];

    // absolute already
    if (d_path_is_absolute(_path))
    {
        return d_internal_test_watch_copy(_path,
                                          strlen(_path));
    }

    // the current directory, then the path beneath it
    if ( (!d_dir_get_current(here,
                             sizeof(here))) ||
         (!d_dir_entry_path(joined,
                            sizeof(joined),
                            here,
                            _path)) )
    {
        return NULL;
    }

    return d_internal_test_watch_copy(joined,
                                      strlen(joined));
}

/**
 * @brief Finds a program by its name along PATH, as a shell would.
 *
 * @param[in] _name  the name, with no separator in it.
 * @return its file, made absolute, the caller's to free; or `NULL`.
 */
static
char*
d_internal_test_watch_on_path(
    const char* _name
)
{
    char  candidate[D_FILE_PATH_MAX];
    char* list  = NULL;
    char* found = NULL;

    // no PATH: nowhere to look
    if (d_getenv_dup("PATH",
                     &list) != 0)
    {
        return NULL;
    }

    // each directory on it, in order; an empty one is the current
    for (char* start = list; ( (start) && (!found) ); )
    {
        char* const colon = strchr(start,
                                   ':');
        uint32_t    mode  = 0u;

        if (colon)
        {
            *colon = '\0';
        }

        // a regular file that may be run
        if ( (d_dir_entry_path(candidate,
                               sizeof(candidate),
                               (start[0] != '\0') ? start : ".",
                               _name))  &&
             (d_file_mode(candidate,
                          &mode) == 0)  &&
             (S_ISREG(mode))            &&
             (d_file_access(candidate,
                            X_OK) == 0) )
        {
            found = d_internal_test_watch_absolute(candidate);
        }

        start = (colon) ? (colon + 1) : NULL;
    }

    free(list);

    return found;
}

/**
 * @brief Finds the program's own file: the system's own word for it where it
 *        has one, else its name, a path, or a name along PATH.
 *
 * @param[in] _argv0  the program's name as it was run; may be `NULL`.
 * @return its file, absolute, the caller's to free; or `NULL`.
 */
static
char*
d_internal_test_watch_self(
    const char* _argv0
)
{
    char found[D_FILE_PATH_MAX];

#if defined(__linux__)
    // the link the system keeps to it
    if (d_path_resolve("/proc/self/exe",
                       found,
                       sizeof(found)))
    {
        return d_internal_test_watch_copy(found,
                                          strlen(found));
    }
#elif defined(__APPLE__)
    {
        char     named[D_FILE_PATH_MAX];
        uint32_t size = (uint32_t)sizeof(named);

        // the name the system gives, resolved
        if ( (_NSGetExecutablePath(named,
                                   &size) == 0)  &&
             (d_path_resolve(named,
                             found,
                             sizeof(found))) )
        {
            return d_internal_test_watch_copy(found,
                                              strlen(found));
        }
    }
#endif  // the system's own word

    (void)found;

    // no name to go by
    if ( (!_argv0) ||
         (_argv0[0] == '\0') )
    {
        return NULL;
    }

    return (strchr(_argv0,
                   '/')) ? d_internal_test_watch_absolute(_argv0)
                         : d_internal_test_watch_on_path(_argv0);
}

/**
 * @brief Takes what a watch watches: each path of a list separated by
 *        commas, made absolute, its spaces at either end trimmed; or, for an
 *        empty list, the program's own file.
 *
 * @param[in,out] _watch  the watch, its own file found.
 * @param[in]     _list   the list; `NULL` or "" for the program's file.
 * @return `false` when memory ran out, or the list named nothing.
 */
static
bool
d_internal_test_watch_paths(
    struct dj_test_watch* _watch,
    const char*           _list
)
{
    size_t room = 1u;

    // none given: the program's own file
    if ( (!_list) ||
         (_list[0] == '\0') )
    {
        _watch->watches_self = true;
        _watch->paths        = (char**)calloc(1u,
                                              sizeof(char*));
        _watch->said         = d_internal_test_watch_copy(_watch->self,
                                                          strlen(_watch->self));

        if ( (!_watch->paths) ||
             (!_watch->said) )
        {
            return false;
        }

        _watch->paths[0]   = d_internal_test_watch_copy(_watch->self,
                                                        strlen(_watch->self));
        _watch->path_count = (_watch->paths[0]) ? 1u : 0u;

        return (_watch->path_count == 1u);
    }

    // a path a comma, at most
    for (const char* at = _list; *at != '\0'; at++)
    {
        room += (*at == ',') ? 1u : 0u;
    }

    _watch->paths = (char**)calloc(room,
                                   sizeof(char*));
    _watch->said  = d_internal_test_watch_copy(_list,
                                               strlen(_list));

    if ( (!_watch->paths) ||
         (!_watch->said) )
    {
        return false;
    }

    // each, trimmed; an empty one passed over
    for (const char* start = _list; start; )
    {
        const char* const comma = strchr(start,
                                         ',');
        const char*       end   = (comma) ? comma : (start + strlen(start));

        while ( (start < end) &&
                (*start == ' ') )
        {
            start++;
        }

        while ( (end > start) &&
                (end[-1] == ' ') )
        {
            end--;
        }

        if (end > start)
        {
            char* const one = d_internal_test_watch_copy(start,
                                                         (size_t)(end - start));

            _watch->paths[_watch->path_count] =
                (one) ? d_internal_test_watch_absolute(one) : NULL;
            free(one);

            if (!_watch->paths[_watch->path_count])
            {
                return false;
            }

            _watch->path_count++;
        }

        start = (comma) ? (comma + 1) : NULL;
    }

    return (_watch->path_count != 0u);
}

/**
 * @brief Takes the files a run writes itself, which a watch passes over: its
 *        report, its streams, and its state file and the file the state is
 *        written to first.
 *
 * @param[in,out] _watch    the watch.
 * @param[in]     _options  the run's options, its state file set.
 * @return `false` when memory ran out.
 */
static
bool
d_internal_test_watch_own(
    struct dj_test_watch*               _watch,
    const struct dj_test_suite_options* _options
)
{
    const char* const named[5] =
    {
        _options->output,
        _options->report_junit,
        _options->report_tap,
        _options->report_json,
        _options->state
    };

    // each a file by name: not the console, nor nowhere
    for (size_t i = 0; i < 5u; i++)
    {
        const char* const name = named[i];

        if ( (!name)                   ||
             (name[0] == '\0')         ||
             (strcmp(name, "-") == 0)  ||
             (strcmp(name, D_TEST_SUITE_OUTPUT_NONE) == 0) )
        {
            continue;
        }

        _watch->own[_watch->own_count] = d_internal_test_watch_absolute(name);

        if (!_watch->own[_watch->own_count])
        {
            return false;
        }

        _watch->own_count++;

        // the state's first file, beside it (d_test_state_save)
        if (i == 4u)
        {
            const char* const state  = _watch->own[_watch->own_count - 1u];
            const size_t      length = strlen(state);
            char* const       first  = (char*)malloc(length + 5u);

            if (!first)
            {
                return false;
            }

            memcpy(first,
                   state,
                   length);
            memcpy(first + length,
                   ".tmp",
                   5u);
            _watch->own[_watch->own_count] = first;
            _watch->own_count++;
        }
    }

    return true;
}

/**
 * @brief Gives a run a state file when it names none, the watch's own in the
 *        temporary directory, and last time's failures first unless its
 *        arguments say not; then the arguments it runs again with.
 *
 * @param[in,out] _watch    the watch.
 * @param[in]     _argc     the program's argument count.
 * @param[in]     _argv     its arguments.
 * @param[in,out] _options  the run's options.
 * @return `false` when memory ran out, or the temporary directory could not
 *         be named.
 */
static
bool
d_internal_test_watch_argv(
    struct dj_test_watch*         _watch,
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options
)
{
    const size_t count = ( (_argc > 0) &&
                           (_argv) ) ? (size_t)_argc : 0u;
    bool         first = !_options->failed_first;
    size_t       at    = 0u;

    // a state file of the watch's own, when the run names none
    if (!_options->state)
    {
        char dir[D_FILE_PATH_MAX];
        char name[64];
        char path[D_FILE_PATH_MAX];

        (void)snprintf(name,
                       sizeof(name),
                       "dtest-watch-%lu.state",
                       (unsigned long)getpid());

        if ( (!d_dir_temp(dir,
                          sizeof(dir)))  ||
             (!d_dir_entry_path(path,
                                sizeof(path),
                                dir,
                                name)) )
        {
            return false;
        }

        _watch->state    = d_internal_test_watch_copy(path,
                                                      strlen(path));
        _watch->added[0] = (char*)malloc(strlen(path) + 9u);

        if ( (!_watch->state) ||
             (!_watch->added[0]) )
        {
            return false;
        }

        (void)snprintf(_watch->added[0],
                       strlen(path) + 9u,
                       "--state=%s",
                       path);
        _options->state = _watch->state;
    }

    // last time's failures first, unless the arguments said not
    for (size_t i = 1u; ( (first) && (i < count) ); i++)
    {
        first = ( (!_argv[i]) ||
                  (strcmp(_argv[i],
                          "--no-failed-first") != 0) );
    }

    if (first)
    {
        _watch->added[1] = d_internal_test_watch_copy("--failed-first",
                                                      14u);

        if (!_watch->added[1])
        {
            return false;
        }

        _options->failed_first = true;
    }

    _watch->argv = (char**)calloc(count + 3u,
                                  sizeof(char*));

    if (!_watch->argv)
    {
        return false;
    }

    // its name first, the program's file when it gave none; then the rest
    _watch->argv[at++] = (count != 0u) ? _argv[0] : _watch->self;

    for (size_t i = 1u; i < count; i++)
    {
        _watch->argv[at++] = _argv[i];
    }

    for (size_t i = 0u; i < 2u; i++)
    {
        if (_watch->added[i])
        {
            _watch->argv[at++] = _watch->added[i];
        }
    }

    _watch->argv[at] = NULL;

    return true;
}

/**
 * @brief Folds bytes into a hash (FNV-1a, 64 bits).
 *
 * @param[in] _hash    the hash so far.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return the hash.
 */
static
uint64_t
d_internal_test_watch_fold(
    uint64_t    _hash,
    const void* _bytes,
    size_t      _length
)
{
    const unsigned char* const bytes = (const unsigned char*)_bytes;
    uint64_t                   hash  = _hash;

    for (size_t i = 0; i < _length; i++)
    {
        hash ^= (uint64_t)bytes[i];
        hash *= (uint64_t)0x100000001b3ULL;
    }

    return hash;
}

/**
 * @brief Folds a number into a hash, a byte at a time, the lowest first, so
 *        the hash is the same on every byte order.
 *
 * @param[in] _hash   the hash so far.
 * @param[in] _value  the number.
 * @return the hash.
 */
static
uint64_t
d_internal_test_watch_fold_number(
    uint64_t _hash,
    uint64_t _value
)
{
    unsigned char bytes[8];

    for (size_t i = 0; i < 8u; i++)
    {
        bytes[i] = (unsigned char)((_value >> (8u * i)) & 0xffu);
    }

    return d_internal_test_watch_fold(_hash,
                                      bytes,
                                      sizeof(bytes));
}

/**
 * @brief Counts one file of a look: its path and what the system says of
 *        it, or that it is not there; a directory, its path.
 *
 * @param[in,out] _look    the look.
 * @param[in]     _path    the path.
 * @param[in]     _status  what the system says of it; `NULL` for not there.
 */
static
void
d_internal_test_watch_count(
    struct dj_internal_test_watch_look* _look,
    const char*                         _path,
    const struct dj_stat_t*             _status
)
{
    uint64_t hash = d_internal_test_watch_fold((uint64_t)0xcbf29ce484222325ULL,
                                               _path,
                                               strlen(_path) + 1u);

    // not there, so its coming is a change; a directory by its name alone,
    // since what is in it is counted itself, and its own times change as
    // the run's own files come and go
    if (!_status)
    {
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)0xffu);
    }
    else if (S_ISDIR(_status->st_mode))
    {
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)0xfeu);
    }
    else
    {
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)_status->st_size);
        hash = d_internal_test_watch_fold_number(
                   hash,
                   (uint64_t)_status->st_modified);
        hash = d_internal_test_watch_fold_number(
                   hash,
                   (uint64_t)_status->st_modified_nsec);
        hash = d_internal_test_watch_fold_number(
                   hash,
                   (uint64_t)_status->st_changed);
        hash = d_internal_test_watch_fold_number(
                   hash,
                   (uint64_t)_status->st_changed_nsec);
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)_status->st_mode);
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)_status->st_ino);
        hash = d_internal_test_watch_fold_number(hash,
                                                 (uint64_t)_status->st_dev);
    }

    _look->sum += hash;
    _look->files++;

    return;
}

/**
 * @brief Whether a file is one of the run's own, as the look found them.
 *
 * @param[in] _watch   the watch.
 * @param[in] _status  the file.
 * @return `true` when it is.
 */
static
bool
d_internal_test_watch_is_own(
    const struct dj_test_watch* _watch,
    const struct dj_stat_t*     _status
)
{
    for (size_t i = 0; i < _watch->own_count; i++)
    {
        if ( (_watch->own_there[i])                             &&
             (_watch->own_dev[i] == (uint64_t)_status->st_dev)  &&
             (_watch->own_ino[i] == (uint64_t)_status->st_ino) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Looks at the path in the watch's buffer, and, for a directory,
 *        beneath it: a name that begins with a dot is passed over, and so is
 *        a link to a directory, which is not followed.
 *
 * @param[in,out] _watch   the watch, its path in its buffer.
 * @param[in]     _length  the path's length.
 * @param[in]     _depth   how far beneath a watched path it is.
 * @param[in,out] _look    the look.
 */
static
void
d_internal_test_watch_walk(
    struct dj_test_watch*               _watch,
    size_t                              _length,
    size_t                              _depth,
    struct dj_internal_test_watch_look* _look
)
{
    struct dj_stat_t status;

    memset(&status,
           0,
           sizeof(status));

    // a watched path is followed where it is a link; beneath it, nothing is
    if ( ( (_depth == 0u) ? d_file_stat(_watch->path,
                                        &status)
                          : d_file_stat_nofollow(_watch->path,
                                                 &status) ) != 0 )
    {
        d_internal_test_watch_count(_look,
                                    _watch->path,
                                    NULL);

        return;
    }

    // the run's own, which it writes as it runs
    if (d_internal_test_watch_is_own(_watch,
                                     &status))
    {
        return;
    }

    d_internal_test_watch_count(_look,
                                _watch->path,
                                &status);

    // a file, or as deep as a watch goes
    if ( (!S_ISDIR(status.st_mode)) ||
         (_depth >= D_INTERNAL_TEST_WATCH_DEPTH) )
    {
        return;
    }

    struct dj_dir_t* const dir = d_dir_open(_watch->path);

    // a directory that cannot be read counts as it is
    if (!dir)
    {
        return;
    }

    // each name beneath it, but those beginning with a dot
    for (;;)
    {
        const char* const name = d_dir_read_name(dir,
                                                 NULL);

        if (!name)
        {
            break;
        }

        // as many files as a watch looks at
        if (_look->files >= D_INTERNAL_TEST_WATCH_FILES)
        {
            _watch->full = true;

            break;
        }

        if (name[0] == '.')
        {
            continue;
        }

        _watch->path[_length] = '\0';

        if (d_dir_entry_path(_watch->path,
                             sizeof(_watch->path),
                             _watch->path,
                             name))
        {
            d_internal_test_watch_walk(_watch,
                                       strlen(_watch->path),
                                       _depth + 1u,
                                       _look);
        }
    }

    _watch->path[_length] = '\0';
    (void)d_dir_close(dir);

    return;
}

/**
 * @brief Looks at what a watch watches, the run's own files as they are now
 *        passed over.
 *
 * @param[in,out] _watch  the watch.
 * @param[out]    _look   the look.
 */
static
void
d_internal_test_watch_look(
    struct dj_test_watch*               _watch,
    struct dj_internal_test_watch_look* _look
)
{
    const bool full = _watch->full;

    _look->sum   = 0u;
    _look->files = 0u;

    // the run's own files, as they are now
    for (size_t i = 0; i < _watch->own_count; i++)
    {
        struct dj_stat_t status;

        memset(&status,
               0,
               sizeof(status));
        _watch->own_there[i] = (d_file_stat(_watch->own[i],
                                            &status) == 0);
        _watch->own_dev[i]   = (uint64_t)status.st_dev;
        _watch->own_ino[i]   = (uint64_t)status.st_ino;
    }

    // each path, and what is beneath it
    for (size_t p = 0; p < _watch->path_count; p++)
    {
        const size_t length = strlen(_watch->paths[p]);

        if (length < sizeof(_watch->path))
        {
            memcpy(_watch->path,
                   _watch->paths[p],
                   length + 1u);
            d_internal_test_watch_walk(_watch,
                                       length,
                                       0u,
                                       _look);
        }
    }

    // said once: the files past the most a watch looks at
    if ( (_watch->full) &&
         (!full) )
    {
        fprintf(D_INTERNAL_TEST_SUITE_CONSOLE,
                "watch:   more than %lu files: those past them are not "
                "watched\n",
                (unsigned long)D_INTERNAL_TEST_WATCH_FILES);
    }

    return;
}

/**
 * @brief Waits until what a watch watches changes, then until the change has
 *        stood still for one look, so a build still writing the program is
 *        not run half written.
 *
 * @param[in,out] _watch  the watch; what it saw becomes what it sees now.
 */
static
void
d_internal_test_watch_wait(
    struct dj_test_watch* _watch
)
{
    FILE* const                        console = D_INTERNAL_TEST_SUITE_CONSOLE;
    struct dj_internal_test_watch_look now     = { 0u, 0u };
    struct dj_internal_test_watch_look next    = { 0u, 0u };
    bool                               told    = false;

    // a look an interval until something changed
    for (;;)
    {
        d_internal_test_watch_look(_watch,
                                   &now);

        if ( (now.sum != _watch->seen.sum) ||
             (now.files != _watch->seen.files) )
        {
            break;
        }

        // said once, as the watch begins to wait
        if (!told)
        {
            fprintf(console,
                    "\nwatch:   waiting for a change to %s (Ctrl-C ends "
                    "the watch)\n",
                    _watch->said);
            (void)fflush(console);
            told = true;
        }

        d_sleep_ms(_watch->interval_ms);
    }

    // then until it stands still
    for (;;)
    {
        d_sleep_ms(_watch->interval_ms);
        d_internal_test_watch_look(_watch,
                                   &next);

        if ( (next.sum == now.sum) &&
             (next.files == now.files) )
        {
            break;
        }

        now = next;
    }

    _watch->seen = now;

    return;
}

/**
 * @brief Runs a watch's command, when it has one, after a change.
 *
 * @param[in] _watch  the watch.
 * @return `true` when it has none, or it succeeded.
 */
static
bool
d_internal_test_watch_command(
    const struct dj_test_watch* _watch
)
{
    FILE* const console = D_INTERNAL_TEST_SUITE_CONSOLE;

    // none to run
    if (!_watch->command)
    {
        return true;
    }

    fprintf(console,
            "watch:   a change: running %s\n",
            _watch->command);
    (void)fflush(NULL);

    const int status = system(_watch->command);

    // a command that failed: the program waits for the next change
    if (status != 0)
    {
        fprintf(console,
                "watch:   %s did not succeed (%s %d): waiting for the next "
                "change\n",
                _watch->command,
                (status == -1)         ? "error"
                : (WIFEXITED(status))  ? "exit"
                : (WIFSIGNALED(status)) ? "signal"
                                       : "status",
                (status == -1)          ? errno
                : (WIFEXITED(status))   ? WEXITSTATUS(status)
                : (WIFSIGNALED(status)) ? WTERMSIG(status)
                                        : status);
        (void)fflush(console);

        return false;
    }

    return true;
}

/**
 * @brief Runs the program again in this one's place, with the arguments the
 *        watch keeps; back here only when it could not.
 *
 * @param[in] _watch  the watch.
 */
static
void
d_internal_test_watch_again(
    const struct dj_test_watch* _watch
)
{
    FILE* const console     = D_INTERNAL_TEST_SUITE_CONSOLE;
    char        reason[128] = {0};

    // a program a build left unfinished, or took away
    if (d_file_access(_watch->self,
                      X_OK) != 0)
    {
        fprintf(console,
                "watch:   %s cannot be run: waiting for the next change\n",
                _watch->self);
        (void)fflush(console);

        return;
    }

    fprintf(console,
            "watch:   a change: the run starts again\n\n");
    (void)fflush(NULL);
    (void)execv(_watch->self,
                _watch->argv);

    // here only when it could not
    fprintf(console,
            "watch:   could not run %s again: %s; waiting for the next "
            "change\n",
            _watch->self,
            d_internal_test_suite_reason(errno,
                                         reason,
                                         sizeof(reason)));
    (void)fflush(console);

    return;
}

/**
 * @brief Makes a watch: the program's own file, what it watches, its
 *        command, the run's state file and arguments, and the run's own
 *        files; then its first look.
 *
 * @param[in]     _argc     the program's argument count.
 * @param[in]     _argv     its arguments.
 * @param[in,out] _options  the run's options.
 * @return the watch, or `NULL`, said on the console stream.
 */
static
struct dj_test_watch*
d_internal_test_watch_make(
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options
)
{
    FILE* const                 console = D_INTERNAL_TEST_SUITE_CONSOLE;
    struct dj_test_watch* const watch   =
        (struct dj_test_watch*)calloc(1u,
                                      sizeof(struct dj_test_watch));
    const char* const           argv0   = ( (_argc > 0) &&
                                            (_argv) ) ? _argv[0] : NULL;

    // allocation failed
    if (!watch)
    {
        fprintf(console,
                "watch:   no memory for a watch: the run goes on once\n");

        return NULL;
    }

    watch->interval_ms = (_options->watch_interval_ms != 0u)
                             ? _options->watch_interval_ms
                             : 500u;
    watch->self        = d_internal_test_watch_self(argv0);

    // the program's own file, which it runs again
    if (!watch->self)
    {
        fprintf(console,
                "watch:   the program's own file could not be found: the "
                "run goes on once\n");
        d_test_watch_free(watch);

        return NULL;
    }

    watch->command = ( (_options->watch_run) &&
                       (_options->watch_run[0] != '\0') )
                         ? d_internal_test_watch_copy(
                               _options->watch_run,
                               strlen(_options->watch_run))
                         : NULL;

    // what it watches, the arguments it runs again with, and the files the
    // run writes itself
    if ( ( (_options->watch_run)             &&
           (_options->watch_run[0] != '\0')  &&
           (!watch->command) )                                  ||
         (!d_internal_test_watch_paths(watch,
                                       _options->watch_paths))  ||
         (!d_internal_test_watch_argv(watch,
                                      _argc,
                                      _argv,
                                      _options))                ||
         (!d_internal_test_watch_own(watch,
                                     _options)) )
    {
        fprintf(console,
                "watch:   no memory, or no temporary directory, for a "
                "watch: the run goes on once\n");
        d_test_watch_free(watch);

        return NULL;
    }

    d_internal_test_watch_look(watch,
                               &watch->seen);

    return watch;
}
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_WATCH

/**
 * @brief Gives a watch one more file of the run's own to pass over: the
 *        report's, which a spec run opened by its name before the watch
 *        began; then the watch looks again, as without it.
 *
 * @param[in,out] _watch  the watch; `NULL` takes nothing.
 * @param[in]     _name   the file's name; `NULL` names none.
 */
static
void
d_internal_test_watch_own_name(
    struct dj_test_watch* _watch,
    const char*           _name
)
{
    (void)_watch;
    (void)_name;

#if D_TEST_SUITE_HAS_WATCH
#if !defined(_WIN32)
    // a watch, a name, and room for it
    if ( (_watch)  &&
         (_name)   &&
         (_watch->own_count < D_INTERNAL_TEST_WATCH_OWN) )
    {
        _watch->own[_watch->own_count] = d_internal_test_watch_absolute(_name);

        if (_watch->own[_watch->own_count])
        {
            _watch->own_count++;
            d_internal_test_watch_look(_watch,
                                       &_watch->seen);
        }
    }
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_WATCH

    return;
}

/*
d_test_watch_begin
  What a watch watches is seen before the run, so a change made while the
tests run counts; each path is made absolute first, since a test may move
the process's current directory.
*/
struct dj_test_watch*
d_test_watch_begin(
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options
)
{
    // none asked, a list, or a run inside another run's test
    if ( (!_options)                       ||
         (!_options->watch)                ||
         (_options->list)                  ||
         (_options->list_probes)           ||
         (dj_internal_test_suite_current)  ||
         (dj_internal_test_suite_sink) )
    {
        return NULL;
    }

#if D_TEST_SUITE_HAS_WATCH
#if !defined(_WIN32)
    return d_internal_test_watch_make(_argc,
                                      _argv,
                                      _options);
#endif  // !defined(_WIN32)
#else
    (void)_argc;
    (void)_argv;
    fprintf(D_INTERNAL_TEST_SUITE_CONSOLE,
            "watch:   %s\n"
            "         the run goes on once; scripts/dtest/dtest_watch.py "
            "watches from outside\n",
            D_INTERNAL_TEST_WATCH_NOT_HERE);

    return NULL;
#endif  // D_TEST_SUITE_HAS_WATCH
}

/*
d_test_watch_end
  A command that fails, or a program that cannot be run again, waits for
the next change: the watch looks again from what it sees then.
*/
int
d_test_watch_end(
    struct dj_test_watch* _watch,
    int                   _code
)
{
    // no watch: the run's own code
    if (!_watch)
    {
        return _code;
    }

#if D_TEST_SUITE_HAS_WATCH
#if !defined(_WIN32)
    // each change, until the program runs again
    for (;;)
    {
        d_internal_test_watch_wait(_watch);

        if (d_internal_test_watch_command(_watch))
        {
            d_internal_test_watch_again(_watch);
        }

        d_internal_test_watch_look(_watch,
                                   &_watch->seen);
    }
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_WATCH

    d_test_watch_free(_watch);

    return _code;
}
