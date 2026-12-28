/*******************************************************************************
* djinterp [test]                                                   test_fault.h
*
* A test's faults: failures the test arms in djinterp's I/O, so the code's
* error paths run on cue - a refused open, a full disk, a short read or
* write, a rename that fails - in every run and on every platform.
*   A test arms a fault for an operation (D_IO_OP_OPEN, D_IO_OP_WRITE and the
* rest, dio.h), on the paths a glob matches or on every file, at the Nth
* matching call, from the Nth on, or every time: the call fails with the
* errno the fault gives, or a read or a write is short. A call on a
* descriptor, a stream or a directory matches by the path it was opened with,
* where it was opened after the test armed its first fault; a rename, a copy
* or a link matches by either of its paths. Each test's faults are disarmed
* when it ends, before its block's after_each, and the test is told, as a
* note, of each fault it armed: what it was, how many calls it matched and
* how many it failed.
*   The faults are the thread's (D_TEST_FAULT_THREAD, the default), so tests
* side by side in threads keep apart; or, by d_test_faults_scope or the tag
* faults:process, the whole process's (D_TEST_FAULT_PROCESS), for code that
* does its I/O in threads of its own. A test whose faults are the process's
* runs alone under jobs: beside others, it fails, as a test that changes
* anything else of the process's does (test_jobs.h).
*   The faults reach the code through dio's fault hook (dio.h, section 5):
* every operation of c/filesys, and dio's stream calls, ask it. The C
* library's own calls reach it where a program links DTest's wrappers
* (test_wrap.h). DTest's own output goes past every test's faults
* (d_test_faults_bypass).
*
* HOW TO USE
* ----------
*     D_TEST(save, full_disk, "a save that runs out of room keeps the old")
*     {
*         D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_WRITE,
*                                           "*settings.cfg",
*                                           ENOSPC) >= 0);
*         D_TEST_EXPECT(!settings_save(path, &settings));
*         D_TEST_EXPECT(settings_load(path, &loaded));
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A test arms its own
* faults, and the tag faults:process takes them to the whole process.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_FAULT_MAX (16) is how many faults one test may arm
* (cfg_test_suite.h). D_CFG_TEST_FAULTS 0 (dio.h) builds the fault points out
* of c/filesys and dio, and every arm here is refused.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_fault.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  D_TEST_FAULT_THREAD
    2.  D_TEST_FAULT_PROCESS
    3.  D_TEST_FAULT_PROCESS_TAG
    4.  D_TEST_FAULT_EVERY
    5.  D_TEST_FAULT_NOT_SHORT
    6.  dj_test_fault
    7.  fn_test_fault_note
2.  FUNCTIONS
    ---------
    1.  Arming
    2.  What fired
    3.  Disarming
    4.  Scope
    5.  DTest's own I/O
    6.  A test's end
*/

#ifndef DJINTERP_C_TEST_FAULT_H
#define DJINTERP_C_TEST_FAULT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "../../../c/dio.h"       // D_IO_OP_*, the fault hook


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1
// D_TEST_FAULT_THREAD
//   constant: a test's faults are its thread's: the I/O it does in that
// thread meets them, and other threads' does not.
#define D_TEST_FAULT_THREAD 0

// 1.2
// D_TEST_FAULT_PROCESS
//   constant: a test's faults are the whole process's: every thread without
// a fault hook of its own meets them.
#define D_TEST_FAULT_PROCESS 1

// 1.3
// D_TEST_FAULT_PROCESS_TAG
//   constant: the tag that gives a test's faults to the whole process.
#define D_TEST_FAULT_PROCESS_TAG "faults:process"

// 1.4
// D_TEST_FAULT_EVERY
//   constant: a fault's count that fails every matching call from its first
// on.
#define D_TEST_FAULT_EVERY 0u

// 1.5
// D_TEST_FAULT_NOT_SHORT
//   constant: a fault's size when it fails its calls rather than shortening
// them.
#define D_TEST_FAULT_NOT_SHORT ((size_t)-1)

// D_INTERNAL_TEST_FAULT_EVERY_THREAD
//   constant: what a test does that takes faults to the whole process, as a
// refusal beside other tests in threads names it (test_jobs.h).
#define D_INTERNAL_TEST_FAULT_EVERY_THREAD                                     \
    "it arms faults for every thread"

// D_INTERNAL_TEST_FAULT_REFUSED
//   constant: the failure of a test whose tag gives its faults to the whole
// process beside other tests in threads, as d_test_jobs_refuses words it.
#define D_INTERNAL_TEST_FAULT_REFUSED                                          \
    D_INTERNAL_TEST_FAULT_EVERY_THREAD ", which are the whole process's: in " \
    "a run of worker threads, a test that does so is tagged serial"

// 1.6
// dj_test_fault
//   struct: one fault, as a test arms it: the operation it fails, the paths
// it matches, which of the matching calls it fails, and how.
struct dj_test_fault
{
    int         op;       // one of D_IO_OP_*
    const char* pattern;  // a glob ('*' any run, '?' any one character)
                          // over the path, or NULL for every file
    unsigned    first;    // the first matching call it fails, from 1
    unsigned    count;    // how many from there; D_TEST_FAULT_EVERY for all
    int         error;    // the errno value a call fails with, or 0 to
                          // count the calls and fail none; for a short
                          // fault, what a call that cannot be short fails
                          // with, 0 for ENOSPC (a write) or EIO (a read)
    size_t      size;     // a short fault's most bytes a read or a write
                          // moves, or D_TEST_FAULT_NOT_SHORT
};

// 1.7
// fn_test_fault_note
//   function pointer: takes one line of a test's report of its faults, as a
// runner attaches it to the test (d_test_faults_close).
typedef void (*fn_test_fault_note)(void* _context, const char* _text);

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Arming
//------------------------------------------------------------------------------
/**
 * @brief Arms a fault for the rest of the calling test.
 *
 * @note The test's first fault sets its fault hook in front of the thread's
 *       I/O, or the process's (d_test_faults_scope); the files opened from
 *       then on are followed by their paths.
 *
 * @param[in] _fault  the fault; its pattern is copied.
 * @return the fault's handle, 0 and up, for d_test_fault_fired and
 *         d_test_fault_disarm; or -1 when it is refused: a NULL fault, an
 *         operation out of range, a first call of 0, a test that has armed
 *         D_CFG_TEST_FAULT_MAX already, faults the process's beside other
 *         tests in threads, or fault points built out (D_CFG_TEST_FAULTS 0).
 */
int
d_test_fault_arm(
    const struct dj_test_fault* _fault
);

/**
 * @brief Arms a fault that fails the Nth matching call alone.
 *
 * @param[in] _op       one of D_IO_OP_*.
 * @param[in] _pattern  the paths it matches, or `NULL` for every file.
 * @param[in] _nth      the call, from 1.
 * @param[in] _error    the errno value it fails with, or 0 to count the
 *                      calls and fail none.
 * @return as d_test_fault_arm().
 */
int
d_test_fault(
    int         _op,
    const char* _pattern,
    unsigned    _nth,
    int         _error
);

/**
 * @brief Arms a fault that fails every matching call from the Nth on.
 *
 * @param[in] _op       one of D_IO_OP_*.
 * @param[in] _pattern  the paths it matches, or `NULL` for every file.
 * @param[in] _nth      the first call it fails, from 1.
 * @param[in] _error    the errno value it fails with, or 0 to count the
 *                      calls and fail none.
 * @return as d_test_fault_arm().
 */
int
d_test_fault_from(
    int         _op,
    const char* _pattern,
    unsigned    _nth,
    int         _error
);

/**
 * @brief Arms a fault that fails every matching call.
 *
 * @param[in] _op       one of D_IO_OP_*.
 * @param[in] _pattern  the paths it matches, or `NULL` for every file.
 * @param[in] _error    the errno value it fails with, or 0 to count the
 *                      calls and fail none.
 * @return as d_test_fault_arm().
 */
int
d_test_fault_every(
    int         _op,
    const char* _pattern,
    int         _error
);

/**
 * @brief Arms a fault that makes the Nth matching read or write short: it
 *        moves no more than `_size` bytes, and a call that may move fewer
 *        than it was asked to returns what it moved. A call that must move
 *        everything (d_file_write_all and its kin) fails at its fault point
 *        instead, with ENOSPC for a write and EIO for a read.
 *
 * @param[in] _op       D_IO_OP_READ or D_IO_OP_WRITE.
 * @param[in] _pattern  the paths it matches, or `NULL` for every file.
 * @param[in] _nth      the call, from 1.
 * @param[in] _size     the most bytes the call moves; 0 is a read's end of
 *                      file, or a write that takes nothing.
 * @return as d_test_fault_arm().
 */
int
d_test_fault_short(
    int         _op,
    const char* _pattern,
    unsigned    _nth,
    size_t      _size
);

// 2.2    What fired
//------------------------------------------------------------------------------
/**
 * @brief How many calls a fault of the calling test's has failed or made
 *        short.
 *
 * @param[in] _handle  what d_test_fault_arm() returned.
 * @return the count; 0 for a handle that is not one.
 */
size_t
d_test_fault_fired(
    int _handle
);

/**
 * @brief How many calls a fault of the calling test's has matched, failed
 *        or not.
 *
 * @param[in] _handle  what d_test_fault_arm() returned.
 * @return the count; 0 for a handle that is not one.
 */
size_t
d_test_fault_calls(
    int _handle
);

/**
 * @brief How many calls all of the calling test's faults have failed or
 *        made short.
 *
 * @return the count.
 */
size_t
d_test_faults_fired(void);

// 2.3    Disarming
//------------------------------------------------------------------------------
/**
 * @brief Disarms one fault of the calling test's: it matches nothing more,
 *        and its counts stay for the test's report.
 *
 * @param[in] _handle  what d_test_fault_arm() returned.
 * @return `true` when it was armed.
 */
bool
d_test_fault_disarm(
    int _handle
);

/**
 * @brief Disarms every fault of the calling test's; their counts stay for
 *        the test's report.
 */
void
d_test_faults_disarm(void);

// 2.4    Scope
//------------------------------------------------------------------------------
/**
 * @brief Chooses whose the calling test's faults are, before it arms the
 *        first.
 *
 * @param[in] _scope  D_TEST_FAULT_THREAD or D_TEST_FAULT_PROCESS.
 * @return `true` when chosen; `false` for a scope it does not know, a test
 *         that has armed a fault already in the other scope, or the
 *         process's beside other tests in threads, which fails the test
 *         where its checks go.
 */
bool
d_test_faults_scope(
    int _scope
);

/**
 * @brief Whether the build has its fault points (D_CFG_TEST_FAULTS, dio.h),
 *        so that a fault armed is one the code can meet.
 *
 * @return `true` when it has.
 */
bool
d_test_faults_available(void);

// 2.5    DTest's own I/O
//------------------------------------------------------------------------------
/**
 * @brief Takes the calling thread's I/O past every test's faults, or brings
 *        it back: what DTest does around its own output, and its own
 *        threads for their lives.
 *
 * @param[in] _on  `true` to go past, `false` to come back; they nest.
 */
void
d_test_faults_bypass(
    bool _on
);

// 2.6    A test's end
//------------------------------------------------------------------------------
/**
 * @brief Ends the calling test's faults, as its runner does when the test
 *        ends: one line of report for each fault it armed, then every fault
 *        disarmed and the fault hook it set taken away.
 *
 * @param[in] _note     takes each line, or `NULL` for none.
 * @param[in] _context  given to `_note`.
 * @return how many faults the test had armed.
 */
size_t
d_test_faults_close(
    fn_test_fault_note _note,
    void*              _context
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_FAULT_H
