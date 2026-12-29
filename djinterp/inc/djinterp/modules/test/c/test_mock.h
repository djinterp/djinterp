/*******************************************************************************
* djinterp [test]                                                    test_mock.h
*
* Mocks of functions: fakes (test_fake.h) told beforehand which calls to
* expect. An expectation names a fake and says what each of its arguments
* must be, how many calls it takes, where it stands in an order beside
* others, and what each call does: return a value, set what an argument
* points to, or call a function of the fake's kind. A call that meets an
* expectation answers as it says; a call to a fake with expectations that
* meets none of them fails the test there; and as the test's function
* returns, each expectation that took fewer calls than it wants fails the
* test, at the line it was made.
*   A mock is one or more fakes taken as one interface: D_TEST_MOCK makes
* one of a fake, D_TEST_MOCK_ADD adds another to it, and an expectation on a
* fake in no mock makes a mock of that fake alone. A call to one of a mock's
* fakes that has no expectation at all is uninteresting: noted on the test
* by default (D_TEST_MOCK_CALLS_NOTE), passed quietly (_ALLOW) or failed
* (_FAIL), as the mock chooses (D_TEST_MOCK_NAGGY, _NICE, _STRICT), else as
* the run does (--mock-calls=, the option mock_calls, D_CFG_TEST_MOCK_CALLS).
* A fake in no mock answers as a fake always has.
*   An argument meets its matcher, any value where none is set, when it is
* a value compared as a kind of value (an integer, an unsigned, a size, a
* pointer, a string, a bool, a double; D_TEST_OP_*, test_compare.h), a
* string that holds, starts with, ends with or matches a pattern
* (D_TEST_STR_*, test_match.h), a double near another (D_TEST_NEAR_*), the
* same bytes as given, or a pointer to them, or what a function of the
* test's says. The argument is read as its matcher's kind, by its size: an
* integer of 1, 2, 4 or 8 bytes, a float or a double; an argument of
* another size meets no such matcher.
*   Of the expectations a call meets, the last made answers it; past its
* most calls, the call fails the test. Each takes exactly one call unless
* told (D_TEST_MOCK_TIMES and its kin), or as many as it was given results
* (D_TEST_MOCK_RETURNS), its last result again past them. In a sequence
* (D_TEST_MOCK_SEQUENCE, D_TEST_MOCK_IN), a call that meets an expectation
* before the ones ahead of it took their least fails the test, and once a
* later one has met a call, the earlier ones meet no more; an expectation
* in several sequences comes after the ones ahead of it in each.
*   Each test's mocks are its own: both runners open a frame of them as a
* test's function begins and close it as the function returns, so a suite
* run inside a test sees none of the outer test's, which come back when it
* ends. An imperative suite's test checks its own with D_TEST_MOCK_VERIFY.
* Mocks are the program's, as fakes are: a test that makes one beside other
* tests in worker threads fails (test_jobs.h), and the code under test's
* own threads meet them as the test's does.
*   The C++ face's mock classes (cpp/test_mock.hpp) watch the same frames,
* each method checked as the frame it took an expectation in closes
* (d_test_mocks_watch).
*
* HOW TO USE
* ----------
*     D_TEST_FAKE_VALUE(int, uart_send, const char*, size_t)
*
*     static bool
*     tests_report_sends_its_line(void)
*     {
*         struct dj_test_mock_expect* const sent =
*             D_TEST_MOCK_EXPECT(uart_send);
*
*         D_TEST_MOCK_ARG_STR(sent, 0, "ready");
*         D_TEST_MOCK_ARG_SIZE(sent, 1, D_TEST_OP_EQ, 5u);
*         D_TEST_MOCK_RETURNS(sent, int, 0);
*         D_TEST_EXPECT(report_ready() == 0);
*
*         return true;
*     }
*
* OPTIONS
* -------
*   mock_calls (--mock-calls=note|allow|fail) says what an uninteresting call
* does in a mock that has not chosen: note it, by default; allow it; or fail
* the test.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_MOCK_CALLS (cfg_test_suite.h) is the option's default: 0 note,
* 1 allow, 2 fail.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_mock.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  D_TEST_MOCK_CALLS_NOTE
    2.  D_TEST_MOCK_CALLS_ALLOW
    3.  D_TEST_MOCK_CALLS_FAIL
    4.  D_TEST_MOCK_CALLS_RUN
    5.  D_TEST_MOCK_MANY
    6.  dj_test_mock
    7.  dj_test_mock_expect
    8.  dj_test_mock_sequence
    9.  fn_test_mock_arg
    10. fn_test_mock_watch
2.  FUNCTIONS
    ---------
    1.  Mocks
    2.  Expectations
    3.  Arguments
    4.  Counts and answers
    5.  Sequences
    6.  A test's mocks
3.  MACROS
    ------
    1.  Mocks
    2.  Expectations
    3.  Arguments
    4.  Counts and answers
    5.  Sequences and checks
*/

#ifndef DJINTERP_C_TEST_MOCK_H
#define DJINTERP_C_TEST_MOCK_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./test_compare.h"       // dj_test_operand, D_TEST_OP_*
#include "./test_fake.h"          // dj_test_fake_entry
#include "./test_match.h"         // D_TEST_STR_*, D_TEST_NEAR_*


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1
// D_TEST_MOCK_CALLS_NOTE
//   constant: an uninteresting call is allowed, and noted on the test.
#define D_TEST_MOCK_CALLS_NOTE   0

// 1.2
// D_TEST_MOCK_CALLS_ALLOW
//   constant: an uninteresting call is allowed quietly.
#define D_TEST_MOCK_CALLS_ALLOW  1

// 1.3
// D_TEST_MOCK_CALLS_FAIL
//   constant: an uninteresting call fails the test.
#define D_TEST_MOCK_CALLS_FAIL   2

// 1.4
// D_TEST_MOCK_CALLS_RUN
//   constant: a mock that has not chosen: the run's choice is its own.
#define D_TEST_MOCK_CALLS_RUN    (-1)

// 1.5
// D_TEST_MOCK_MANY
//   constant: an expectation's most calls, where it has no most.
#define D_TEST_MOCK_MANY  ((size_t)-1)

// 1.6
// dj_test_mock
//   struct: a mock: one or more fakes taken as one interface, and what an
// uninteresting call to them does; opaque.
struct dj_test_mock;

// 1.7
// dj_test_mock_expect
//   struct: an expectation of a fake's calls: its arguments' matchers, its
// least and most calls, its answers, and its place in a sequence; opaque.
struct dj_test_mock_expect;

// 1.8
// dj_test_mock_sequence
//   struct: an order expectations are met in; opaque.
struct dj_test_mock_sequence;

// 1.9
// fn_test_mock_arg
//   function type: a test's own matcher of an argument, given where the
// argument is, its size, and the context the test gave.
typedef bool (*fn_test_mock_arg)(const void* _arg,
                                 size_t      _size,
                                 void*       _context);

// 1.10
// fn_test_mock_watch
//   function type: what a frame calls of what watches it as it closes, with
// the context it was given: a C++ mock method's check of its expectations
// (cpp/test_mock.hpp).
typedef void (*fn_test_mock_watch)(void* _context);

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Mocks
//------------------------------------------------------------------------------
/**
 * @brief Makes a mock of a fake, in the test's frame; beside other tests in
 *        worker threads, the test fails, and none is made.
 *
 * @param[in] _fake  the fake.
 * @param[in] _file  where the mock is made, as __FILE__ gives it.
 * @param[in] _line  the line, as __LINE__ gives it.
 * @return the mock, which the frame owns; `NULL` when none was made.
 */
struct dj_test_mock*
d_test_mock_new(
    struct dj_test_fake_entry* _fake,
    const char*                _file,
    int                        _line
);

/**
 * @brief Adds a fake to a mock. A fake is in one mock of a frame: adding it
 *        again, to this one or another, changes nothing.
 *
 * @param[in,out] _mock  the mock; `NULL` is ignored.
 * @param[in]     _fake  the fake.
 * @return `true` when the mock holds it.
 */
bool
d_test_mock_add(
    struct dj_test_mock*       _mock,
    struct dj_test_fake_entry* _fake
);

/**
 * @brief What an uninteresting call to a mock's fakes does.
 *
 * @param[in,out] _mock  the mock; `NULL` is ignored.
 * @param[in]     _how   D_TEST_MOCK_CALLS_NOTE, _ALLOW, _FAIL, or _RUN for
 *                       the run's choice.
 */
void
d_test_mock_calls(
    struct dj_test_mock* _mock,
    int                  _how
);

// 2.2    Expectations
//------------------------------------------------------------------------------
/**
 * @brief Expects a call of a fake, in the test's frame: any arguments,
 *        exactly once, answered as the fake would answer it, until told
 *        otherwise. A fake in no mock is made a mock of its own.
 *
 * @param[in] _fake  the fake.
 * @param[in] _file  where the expectation is made, as __FILE__ gives it.
 * @param[in] _line  the line, as __LINE__ gives it.
 * @return the expectation, which the frame owns; `NULL` when none was made,
 *         which each call here takes and ignores.
 */
struct dj_test_mock_expect*
d_test_mock_expect(
    struct dj_test_fake_entry* _fake,
    const char*                _file,
    int                        _line
);

// 2.3    Arguments
//------------------------------------------------------------------------------
//   Each sets the matcher of the argument at `_index`, from 0, replacing any
// set before; `_text` is the matcher's value as written, which a failure
// shows. Each takes a `NULL` expectation and ignores it, and an index past
// the most parameters a fake takes fails the test.

/**
 * @brief Any value meets it, as an argument with no matcher does.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 */
void
d_test_mock_arg_any(
    struct dj_test_mock_expect* _expect,
    size_t                      _index
);

/**
 * @brief The argument compared to `_value` as `_value`'s kind of value, by
 *        `_op` (test_compare.h): a string by strcmp, bytes by memcmp over
 *        `_value`'s size.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to, copied; `NULL` is ignored.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_value(
    struct dj_test_mock_expect*   _expect,
    size_t                        _index,
    int                           _op,
    const struct dj_test_operand* _value,
    const char*                   _text
);

/**
 * @brief The argument, a signed integer, compared to `_value` by `_op`.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_int(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    dj_test_int                 _value,
    const char*                 _text
);

/**
 * @brief The argument, an unsigned integer, compared to `_value` by `_op`.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_uint(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    dj_test_uint                _value,
    const char*                 _text
);

/**
 * @brief The argument, a size, compared to `_value` by `_op`.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_size(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    size_t                      _value,
    const char*                 _text
);

/**
 * @brief The argument, a pointer, compared to `_value` by `_op`: its
 *        address.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   the address it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_ptr(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    const void*                 _value,
    const char*                 _text
);

/**
 * @brief The argument, a string, compared to `_value` by `_op`, by strcmp;
 *        `NULL` before every string and equal to `NULL`. The string is
 *        copied.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   the string it is compared to; may be `NULL`.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_str(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    const char*                 _value,
    const char*                 _text
);

/**
 * @brief The argument, a bool, compared to `_value` by `_op`.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_bool(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    bool                        _value,
    const char*                 _text
);

/**
 * @brief The argument, a float or a double, compared to `_value` by `_op`.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument, from 0.
 * @param[in]     _op      D_TEST_OP_*, as in `argument _op _value`.
 * @param[in]     _value   what it is compared to.
 * @param[in]     _text    the value as written, for a failure; copied.
 */
void
d_test_mock_arg_dbl(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _op,
    double                      _value,
    const char*                 _text
);

/**
 * @brief The argument, a string, holds, starts with, ends with or matches
 *        `_pattern`, as `_how` says (D_TEST_STR_*, test_match.h). The
 *        pattern is copied.
 *
 * @param[in,out] _expect   the expectation; `NULL` is ignored.
 * @param[in]     _index    the argument, from 0.
 * @param[in]     _how      D_TEST_STR_*: what of the pattern the string is held
 *                          to.
 * @param[in]     _pattern  the pattern.
 * @param[in]     _text     the pattern as written, for a failure; copied.
 */
void
d_test_mock_arg_str_is(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _how,
    const char*                 _pattern,
    const char*                 _text
);

/**
 * @brief The argument, a float or a double, is near `_value`, as `_how`
 *        says (D_TEST_NEAR_*, test_match.h), within `_tolerance`.
 *
 * @param[in,out] _expect     the expectation; `NULL` is ignored.
 * @param[in]     _index      the argument, from 0.
 * @param[in]     _how        D_TEST_NEAR_*: what the tolerance measures.
 * @param[in]     _value      what it is to be near.
 * @param[in]     _tolerance  how near.
 * @param[in]     _text       the value as written, for a failure; copied.
 */
void
d_test_mock_arg_near(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    int                         _how,
    double                      _value,
    double                      _tolerance,
    const char*                 _text
);

/**
 * @brief The argument's own bytes are `_size` of `_bytes`, copied: a
 *        structure passed by value; or, with `_pointed`, the argument is a
 *        pointer to such bytes.
 *
 * @param[in,out] _expect   the expectation; `NULL` is ignored.
 * @param[in]     _index    the argument, from 0.
 * @param[in]     _bytes    the bytes.
 * @param[in]     _size     how many.
 * @param[in]     _pointed  whether the argument points to such bytes, rather
 *                          than being them.
 * @param[in]     _text     the value as written, for a failure; copied.
 */
void
d_test_mock_arg_bytes(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    const void*                 _bytes,
    size_t                      _size,
    bool                        _pointed,
    const char*                 _text
);

/**
 * @brief The test's own matcher decides.
 *
 * @param[in,out] _expect   the expectation; `NULL` is ignored.
 * @param[in]     _index    the argument, from 0.
 * @param[in]     _that     the matcher: `true` when the argument meets it.
 * @param[in]     _context  what it is called with; may be `NULL`.
 * @param[in]     _text     the matcher as written, for a failure; copied.
 */
void
d_test_mock_arg_that(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    fn_test_mock_arg            _that,
    void*                       _context,
    const char*                 _text
);

// 2.4    Counts and answers
//------------------------------------------------------------------------------
/**
 * @brief How many calls the expectation takes: at least `_least`, at most
 *        `_most` (D_TEST_MOCK_MANY for no most).
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _least   its least.
 * @param[in]     _most    its most, `_least` or more.
 */
void
d_test_mock_times(
    struct dj_test_mock_expect* _expect,
    size_t                      _least,
    size_t                      _most
);

/**
 * @brief Adds a result the calls it meets return in turn, the last again
 *        past them; it replaces a function given (d_test_mock_does). The
 *        bytes are copied, sized as the fake's result; a result of another
 *        size than the first, or one with no memory to keep it, fails the
 *        test at the expectation's line.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _bytes   the result's bytes.
 * @param[in]     _size    their size, the fake's result's.
 * @return `true` when it was kept.
 */
bool
d_test_mock_returns(
    struct dj_test_mock_expect* _expect,
    const void*                 _bytes,
    size_t                      _size
);

/**
 * @brief A function the calls it meets call with their arguments, a value
 *        fake returning its result; of the fake's own kind, cast to
 *        void (*)(void). It replaces any results given.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _action  the function; `NULL` for none.
 */
void
d_test_mock_does(
    struct dj_test_mock_expect* _expect,
    void                      (*_action)(void)
);

/**
 * @brief What the argument at `_index`, a pointer, points to is given
 *        `_size` of `_bytes`, copied, by each call it meets, before the
 *        call returns; an index past a fake's most parameters, or bytes
 *        with no memory to keep them, fails the test.
 *
 * @param[in,out] _expect  the expectation; `NULL` is ignored.
 * @param[in]     _index   the argument.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _size    how many.
 * @return `true` when it was kept.
 */
bool
d_test_mock_sets(
    struct dj_test_mock_expect* _expect,
    size_t                      _index,
    const void*                 _bytes,
    size_t                      _size
);

// 2.5    Sequences
//------------------------------------------------------------------------------
/**
 * @brief A new sequence, in the test's frame; with no memory for it, the
 *        test fails at `_file` and `_line`.
 *
 * @param[in] _file  where it is made.
 * @param[in] _line  the line.
 * @return the sequence, which the frame owns; `NULL` beside other tests in
 *         worker threads, or with no memory.
 */
struct dj_test_mock_sequence*
d_test_mock_sequence(
    const char* _file,
    int         _line
);

/**
 * @brief Puts an expectation next in a sequence: it meets a call only once
 *        the ones put in before it took their least. An expectation may be
 *        in several sequences, which orders it after the ones ahead of it in
 *        each; putting it in one again changes nothing.
 *
 * @param[in,out] _expect    the expectation; `NULL` is ignored.
 * @param[in,out] _sequence  the sequence; `NULL` is ignored.
 */
void
d_test_mock_in(
    struct dj_test_mock_expect*   _expect,
    struct dj_test_mock_sequence* _sequence
);

// 2.6    A test's mocks
//------------------------------------------------------------------------------
/**
 * @brief What a runner calls as a test's function begins: a frame of
 *        mocks, the run's choice for an uninteresting call given. Beside
 *        other tests in worker threads, it opens none and gives 0.
 *
 * @param[in] _calls  the run's D_TEST_MOCK_CALLS_*.
 * @return the frame, from 1, for d_test_mocks_close; 0 for none.
 */
size_t
d_test_mocks_open(
    int _calls
);

/**
 * @brief What a runner calls as a test's function returns: each
 *        expectation of the frame, and of any frame opened inside it, that
 *        took fewer calls than its least fails the test, at the line it was
 *        made; then they and their mocks and sequences are gone.
 *
 * @param[in] _frame  the frame d_test_mocks_open gave; 0 does nothing.
 * @return how many expectations failed.
 */
size_t
d_test_mocks_close(
    size_t _frame
);

/**
 * @brief Checks the innermost frame's expectations now, as its close
 *        would, and lets them and their mocks go: what an imperative
 *        suite's test calls. The frame stays open.
 *
 * @return how many expectations failed.
 */
size_t
d_test_mocks_verify(void);

/**
 * @brief The choice an uninteresting call takes in a mock that has not
 *        chosen, in the innermost frame: the run's.
 *
 * @return D_TEST_MOCK_CALLS_NOTE, _ALLOW or _FAIL.
 */
int
d_test_mocks_calls(void);

/**
 * @brief Has the innermost frame call `_watch` with `_context` as it
 *        closes (or a verify checks it), then forget it: how a C++ mock
 *        method's expectations are checked as the test's body returns.
 *        Watching it there already, it changes nothing.
 *
 * @param[in] _watch    what the frame calls.
 * @param[in] _context  what it is given.
 * @return the frame watched, from 1; 0 for none open, beside other tests in
 *         worker threads, or with no memory.
 */
size_t
d_test_mocks_watch(
    fn_test_mock_watch _watch,
    void*              _context
);

/**
 * @brief Forgets `_watch` with `_context` in every frame, as what it
 *        checks goes.
 *
 * @param[in] _watch    what a frame was to call.
 * @param[in] _context  what it was to be given.
 */
void
d_test_mocks_unwatch(
    fn_test_mock_watch _watch,
    void*              _context
);

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================

// 3.1    Mocks
//------------------------------------------------------------------------------
// D_TEST_MOCK
//   macro: a mock of the fake `_name`, made here.
#define D_TEST_MOCK(_name)                                                     \
    d_test_mock_new(&_name##_fake_entry,                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_MOCK_ADD
//   macro: adds the fake `_name` to a mock.
#define D_TEST_MOCK_ADD(_mock, _name)                                          \
    d_test_mock_add((_mock),                                                   \
                    &_name##_fake_entry)

// D_TEST_MOCK_NAGGY
//   macro: a mock whose uninteresting calls are noted.
#define D_TEST_MOCK_NAGGY(_mock)                                               \
    d_test_mock_calls((_mock),                                                 \
                      D_TEST_MOCK_CALLS_NOTE)

// D_TEST_MOCK_NICE
//   macro: a mock whose uninteresting calls are allowed quietly.
#define D_TEST_MOCK_NICE(_mock)                                                \
    d_test_mock_calls((_mock),                                                 \
                      D_TEST_MOCK_CALLS_ALLOW)

// D_TEST_MOCK_STRICT
//   macro: a mock whose uninteresting calls fail the test.
#define D_TEST_MOCK_STRICT(_mock)                                              \
    d_test_mock_calls((_mock),                                                 \
                      D_TEST_MOCK_CALLS_FAIL)

// 3.2    Expectations
//------------------------------------------------------------------------------
// D_TEST_MOCK_EXPECT
//   macro: an expectation of a call of the fake `_name`, made here.
#define D_TEST_MOCK_EXPECT(_name)                                              \
    d_test_mock_expect(&_name##_fake_entry,                                    \
                       __FILE__,                                               \
                       __LINE__)

// 3.3    Arguments
//------------------------------------------------------------------------------
// D_TEST_MOCK_ARG_ANY
//   macro: any value of the argument at `_index` meets it.
#define D_TEST_MOCK_ARG_ANY(_expect, _index)                                   \
    d_test_mock_arg_any((_expect),                                             \
                        (size_t)(_index))

// D_TEST_MOCK_ARG_INT
//   macro: the argument, a signed integer, compared by `_op`.
#define D_TEST_MOCK_ARG_INT(_expect, _index, _op, _value)                      \
    d_test_mock_arg_int((_expect),                                             \
                        (size_t)(_index),                                      \
                        (_op),                                                 \
                        (dj_test_int)(_value),                                 \
                        #_value)

// D_TEST_MOCK_ARG_UINT
//   macro: the argument, an unsigned integer, compared by `_op`.
#define D_TEST_MOCK_ARG_UINT(_expect, _index, _op, _value)                     \
    d_test_mock_arg_uint((_expect),                                            \
                         (size_t)(_index),                                     \
                         (_op),                                                \
                         (dj_test_uint)(_value),                               \
                         #_value)

// D_TEST_MOCK_ARG_SIZE
//   macro: the argument, a size, compared by `_op`.
#define D_TEST_MOCK_ARG_SIZE(_expect, _index, _op, _value)                     \
    d_test_mock_arg_size((_expect),                                            \
                         (size_t)(_index),                                     \
                         (_op),                                                \
                         (size_t)(_value),                                     \
                         #_value)

// D_TEST_MOCK_ARG_PTR
//   macro: the argument, a pointer, compared by `_op`.
#define D_TEST_MOCK_ARG_PTR(_expect, _index, _op, _value)                      \
    d_test_mock_arg_ptr((_expect),                                             \
                        (size_t)(_index),                                      \
                        (_op),                                                 \
                        (const void*)(_value),                                 \
                        #_value)

// D_TEST_MOCK_ARG_NULL
//   macro: the argument, a pointer, is NULL.
#define D_TEST_MOCK_ARG_NULL(_expect, _index)                                  \
    d_test_mock_arg_ptr((_expect),                                             \
                        (size_t)(_index),                                      \
                        D_TEST_OP_EQ,                                          \
                        NULL,                                                  \
                        "NULL")

// D_TEST_MOCK_ARG_NOT_NULL
//   macro: the argument, a pointer, is not NULL.
#define D_TEST_MOCK_ARG_NOT_NULL(_expect, _index)                              \
    d_test_mock_arg_ptr((_expect),                                             \
                        (size_t)(_index),                                      \
                        D_TEST_OP_NE,                                          \
                        NULL,                                                  \
                        "NULL")

// D_TEST_MOCK_ARG_STR
//   macro: the argument, a string, equals `_value`.
#define D_TEST_MOCK_ARG_STR(_expect, _index, _value)                           \
    d_test_mock_arg_str((_expect),                                             \
                        (size_t)(_index),                                      \
                        D_TEST_OP_EQ,                                          \
                        (_value),                                              \
                        #_value)

// D_TEST_MOCK_ARG_STR_IS
//   macro: the argument, a string, holds, starts with, ends with or matches
// `_pattern`, as `_how` says (D_TEST_STR_*).
#define D_TEST_MOCK_ARG_STR_IS(_expect, _index, _how, _pattern)                \
    d_test_mock_arg_str_is((_expect),                                          \
                           (size_t)(_index),                                   \
                           (_how),                                             \
                           (_pattern),                                         \
                           #_pattern)

// D_TEST_MOCK_ARG_BOOL
//   macro: the argument, a bool, compared by `_op`.
#define D_TEST_MOCK_ARG_BOOL(_expect, _index, _op, _value)                     \
    d_test_mock_arg_bool((_expect),                                            \
                         (size_t)(_index),                                     \
                         (_op),                                                \
                         ((_value) ? true : false),                            \
                         #_value)

// D_TEST_MOCK_ARG_DBL
//   macro: the argument, a float or a double, compared by `_op`.
#define D_TEST_MOCK_ARG_DBL(_expect, _index, _op, _value)                      \
    d_test_mock_arg_dbl((_expect),                                             \
                        (size_t)(_index),                                      \
                        (_op),                                                 \
                        (double)(_value),                                      \
                        #_value)

// D_TEST_MOCK_ARG_NEAR
//   macro: the argument, a float or a double, within `_tolerance` of
// `_value`.
#define D_TEST_MOCK_ARG_NEAR(_expect, _index, _value, _tolerance)              \
    d_test_mock_arg_near((_expect),                                            \
                         (size_t)(_index),                                     \
                         D_TEST_NEAR_ABS,                                      \
                         (double)(_value),                                     \
                         (double)(_tolerance),                                 \
                         #_value)

// D_TEST_MOCK_ARG_BYTES
//   macro: the argument's own bytes, a structure passed by value, are
// `_size` of `_bytes`.
#define D_TEST_MOCK_ARG_BYTES(_expect, _index, _bytes, _size)                  \
    d_test_mock_arg_bytes((_expect),                                           \
                          (size_t)(_index),                                    \
                          (_bytes),                                            \
                          (size_t)(_size),                                     \
                          false,                                               \
                          #_bytes)

// D_TEST_MOCK_ARG_MEM
//   macro: the argument, a pointer, points to `_size` of `_bytes`.
#define D_TEST_MOCK_ARG_MEM(_expect, _index, _bytes, _size)                    \
    d_test_mock_arg_bytes((_expect),                                           \
                          (size_t)(_index),                                    \
                          (_bytes),                                            \
                          (size_t)(_size),                                     \
                          true,                                                \
                          #_bytes)

// D_TEST_MOCK_ARG_THAT
//   macro: the test's own matcher `_that` decides, given `_context`.
#define D_TEST_MOCK_ARG_THAT(_expect, _index, _that, _context)                 \
    d_test_mock_arg_that((_expect),                                            \
                         (size_t)(_index),                                     \
                         (_that),                                              \
                         (_context),                                           \
                         #_that)

// 3.4    Counts and answers
//------------------------------------------------------------------------------
// D_TEST_MOCK_TIMES
//   macro: the expectation takes exactly `_count` calls.
#define D_TEST_MOCK_TIMES(_expect, _count)                                     \
    d_test_mock_times((_expect),                                               \
                      (size_t)(_count),                                        \
                      (size_t)(_count))

// D_TEST_MOCK_AT_LEAST
//   macro: the expectation takes `_count` calls or more.
#define D_TEST_MOCK_AT_LEAST(_expect, _count)                                  \
    d_test_mock_times((_expect),                                               \
                      (size_t)(_count),                                        \
                      D_TEST_MOCK_MANY)

// D_TEST_MOCK_AT_MOST
//   macro: the expectation takes `_count` calls or fewer, none included.
#define D_TEST_MOCK_AT_MOST(_expect, _count)                                   \
    d_test_mock_times((_expect),                                               \
                      0u,                                                      \
                      (size_t)(_count))

// D_TEST_MOCK_BETWEEN
//   macro: the expectation takes `_least` to `_most` calls.
#define D_TEST_MOCK_BETWEEN(_expect, _least, _most)                            \
    d_test_mock_times((_expect),                                               \
                      (size_t)(_least),                                        \
                      (size_t)(_most))

// D_TEST_MOCK_ANY_TIMES
//   macro: the expectation takes any number of calls, none included.
#define D_TEST_MOCK_ANY_TIMES(_expect)                                         \
    d_test_mock_times((_expect),                                               \
                      0u,                                                      \
                      D_TEST_MOCK_MANY)

// D_TEST_MOCK_RETURNS
//   macro: a result of `_type`, `_value`, that the calls it meets return in
// turn; a statement.
#define D_TEST_MOCK_RETURNS(_expect, _type, _value)                            \
    do                                                                         \
    {                                                                          \
        _type d_internal_test_mock_result = (_value);                          \
                                                                               \
        (void)d_test_mock_returns((_expect),                                   \
                                  &d_internal_test_mock_result,                \
                                  sizeof(d_internal_test_mock_result));        \
    } while (0)

// D_TEST_MOCK_SETS
//   macro: what the argument at `_index`, a pointer to `_type`, points to is
// given `_value` by the calls it meets; a statement.
#define D_TEST_MOCK_SETS(_expect, _index, _type, _value)                       \
    do                                                                         \
    {                                                                          \
        _type d_internal_test_mock_value = (_value);                           \
                                                                               \
        (void)d_test_mock_sets((_expect),                                      \
                               (size_t)(_index),                               \
                               &d_internal_test_mock_value,                    \
                               sizeof(d_internal_test_mock_value));            \
    } while (0)

// D_TEST_MOCK_DOES
//   macro: a function of the fake's kind that the calls it meets call.
#define D_TEST_MOCK_DOES(_expect, _action)                                     \
    d_test_mock_does((_expect),                                                \
                     (void (*)(void))(_action))

// 3.5    Sequences and checks
//------------------------------------------------------------------------------
// D_TEST_MOCK_SEQUENCE
//   macro: a new sequence.
#define D_TEST_MOCK_SEQUENCE()                                                 \
    d_test_mock_sequence(__FILE__,                                             \
                         __LINE__)

// D_TEST_MOCK_IN
//   macro: an expectation next in a sequence.
#define D_TEST_MOCK_IN(_expect, _sequence)                                     \
    d_test_mock_in((_expect),                                                  \
                   (_sequence))

// D_TEST_MOCK_VERIFY
//   macro: the innermost frame's expectations checked now, and let go.
#define D_TEST_MOCK_VERIFY()  d_test_mocks_verify()


#endif  // DJINTERP_C_TEST_MOCK_H
