/*******************************************************************************
* djinterp [test]                                                 test_compare.h
*
* Checks that keep both values.
*   D_TEST_REQUIRE_EQ(count, 3) fails as D_TEST_REQUIRE(count == 3) does, and
* says what each side held as well: "count: 4". There are six operators,
* _EQ, _NE, _LT, _LE, _GT and _GE, each in the three forms the other checks
* have: D_TEST_REQUIRE_* returns false from the test when it fails;
* D_TEST_EXPECT_* gives the check's result and goes on; D_TEST_CHECK_*(suite,
* ...) records in the suite given, or, given NULL, as the first two do. Each
* side is evaluated once.
*
*   A typed name says how both sides are compared and shown: _INT (signed),
* _UINT (unsigned), _SIZE, _PTR, _STR (by strcmp, NULL before any string),
* _BOOL, _DBL and _MEM, which takes a count of bytes after the two sides and
* compares them by memcmp. In C11 the untyped name, D_TEST_REQUIRE_EQ(a, b),
* chooses by the type of the two sides together, as `1 ? a : b` has it: a
* signed or unsigned integer, a floating type, a string, a bool, else a
* pointer. In C++11 the untyped name compares with the operator itself and
* shows each side by to_test_text (cpp/test_compare.hpp), which also gives C++
* D_TEST_REQUIRE_THAT(a == b), the same check read from one comparison.
*
*   The values are kept as data on the check, apart from its words: the
* operator, each side as written and each side's value as text. The report
* prints a side's value beneath the check, unless the value reads as the
* side is written (a literal); the JUnit report, the TAP and JSON streams and
* a listener's check_failed event carry them too. A value longer than the
* run's value_width is cut around the first place the two differ, the same
* way on both sides, so the difference stays in view.
*
*   A value is shown by the run's value_format, when the options give one,
* or by d_test_value_text: an integer in decimal (an unsigned one above 255
* in hexadecimal too), a pointer as %p or NULL, a string quoted with C's
* escapes, a double by the fewest digits that read back as it, and bytes in
* hexadecimal.
*
* HOW TO USE
* ----------
*     static bool
*     tests_parse_count(void)
*     {
*         const char* end = NULL;
*
*         D_TEST_REQUIRE_EQ_INT(parse_count("42", &end), 42);
*         D_TEST_REQUIRE_EQ_STR(end, "");
*         D_TEST_EXPECT_LT_SIZE(strlen(buffer), sizeof(buffer));
*
*         return true;
*     }
*
*   When D_TEST_REQUIRE_EQ_INT fails, the report shows
*
*           FAIL tests.c:12: parse_count("42", &end) == 42
*                parse_count("42", &end): 4
*
* OPTIONS
* -------
*   dj_test_suite_options' value_width (--value-width=N): how much of a value
* is shown; 0 is all of it. Its value_format and value_context: a
* function that shows a value in place of d_test_value_text.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_VALUE_WIDTH, in modules/test/config/c/cfg_test_suite.h: the
* default value_width, 72.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_compare.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_OP_*
    2.  D_TEST_VALUE_*
2.  TYPES
    -----
    1.  dj_test_operand
    2.  dj_test_check_values
    3.  dj_test_format_fn
3.  FUNCTIONS
    ---------
    1.  Comparing
    2.  Values as text
    3.  Recording
4.  CHECK MACROS
    ------------
    1.  The checks, D_TEST_CHECK_<OP>_<TYPE>
    2.  The expectations, D_TEST_EXPECT_<OP>_<TYPE>
    3.  The requirements, D_TEST_REQUIRE_<OP>_<TYPE>
    4.  The untyped names, D_TEST_<FORM>_<OP>
*/

#ifndef DJINTERP_C_TEST_COMPARE_H
#define DJINTERP_C_TEST_COMPARE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"                   // framework root
#include "../../../env/env.h"                      // D_ENV_LANG_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_OP_*
//------------------------------------------------------------------------------
// D_TEST_OP_EQ
//   constant: the check holds when the left side equals the right.
#define D_TEST_OP_EQ    0

// D_TEST_OP_NE
//   constant: when the two differ.
#define D_TEST_OP_NE    1

// D_TEST_OP_LT
//   constant: when the left is less than the right.
#define D_TEST_OP_LT    2

// D_TEST_OP_LE
//   constant: when the left is at most the right.
#define D_TEST_OP_LE    3

// D_TEST_OP_GT
//   constant: when the left is greater than the right.
#define D_TEST_OP_GT    4

// D_TEST_OP_GE
//   constant: when the left is at least the right.
#define D_TEST_OP_GE    5

// D_TEST_OP_NONE
//   constant: one value, no operator: C++'s D_TEST_REQUIRE_THAT(x), which
// holds when x converts to true.
#define D_TEST_OP_NONE  6

// 1.2    D_TEST_VALUE_*
//------------------------------------------------------------------------------
// D_TEST_VALUE_INT
//   constant: a signed integer, as.i.
#define D_TEST_VALUE_INT   0

// D_TEST_VALUE_UINT
//   constant: an unsigned integer, as.u.
#define D_TEST_VALUE_UINT  1

// D_TEST_VALUE_SIZE
//   constant: a size, as.u.
#define D_TEST_VALUE_SIZE  2

// D_TEST_VALUE_PTR
//   constant: a pointer, as.p.
#define D_TEST_VALUE_PTR   3

// D_TEST_VALUE_STR
//   constant: a string, as.s, which may be NULL.
#define D_TEST_VALUE_STR   4

// D_TEST_VALUE_BOOL
//   constant: a bool, as.b.
#define D_TEST_VALUE_BOOL  5

// D_TEST_VALUE_DBL
//   constant: a double, as.d.
#define D_TEST_VALUE_DBL   6

// D_TEST_VALUE_MEM
//   constant: size bytes at as.p, which may be NULL when size is 0.
#define D_TEST_VALUE_MEM   7

// D_TEST_VALUE_TEXT
//   constant: a value shown already, as.s: what C++'s to_test_text gave.
#define D_TEST_VALUE_TEXT  8


//==============================================================================
// 2.  TYPES
//==============================================================================

// D_INTERNAL_TEST_INT
//   type: the widest signed integer a check keeps: int64_t where the build
// has it, else long.
// D_INTERNAL_TEST_UINT
//   type: its unsigned twin.
#if RE_STD_HAS_INT64
    #define D_INTERNAL_TEST_INT   int64_t
    #define D_INTERNAL_TEST_UINT  uint64_t
#else
    #define D_INTERNAL_TEST_INT   long
    #define D_INTERNAL_TEST_UINT  unsigned long
#endif  // RE_STD_HAS_INT64

// 2.1    dj_test_operand
//------------------------------------------------------------------------------
// dj_test_operand
//   struct: one side of a check, as the check had it, for a formatter.
struct dj_test_operand
{
    int kind;  // D_TEST_VALUE_*
    union
    {
        D_INTERNAL_TEST_INT  i;  // _INT
        D_INTERNAL_TEST_UINT u;  // _UINT and _SIZE
        double               d;  // _DBL
        const void*          p;  // _PTR, and _MEM's bytes
        const char*          s;  // _STR and _TEXT
        bool                 b;  // _BOOL
    } as;
    size_t size;  // _MEM's count of bytes
};

// 2.2    dj_test_check_values
//------------------------------------------------------------------------------
// dj_test_check_values
//   struct: what a check that keeps its values kept: the operator, each side
// as written and each side's value as text. Every text is borrowed, for the
// call's length or the record's.
struct dj_test_check_values
{
    int         op;          // D_TEST_OP_*
    int         kind;        // the sides' D_TEST_VALUE_*
    const char* left_text;   // the left side, as written
    const char* right_text;  // the right, as written; NULL for one value
    const char* left;        // the left's value, as text
    const char* right;       // the right's; NULL for one value
};

// 2.3    dj_test_format_fn
//------------------------------------------------------------------------------
// dj_test_format_fn
//   type: a function that shows a value in place of d_test_value_text, as
// snprintf writes: at most _size bytes, NUL included, into _buffer, and
// returns the length the whole text needs; or a negative number for the
// default. It is called again with a buffer large enough when the first was
// not.
typedef int (*dj_test_format_fn)(void*                         _context,
                                 const struct dj_test_operand* _value,
                                 char*                         _buffer,
                                 size_t                        _size);

// dj_test_suite
//   struct: test_suite.h's suite, opaque here.
struct dj_test_suite;

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Comparing
//------------------------------------------------------------------------------

/**
 * @brief Records a check that `_left` stands in `_op` to `_right`, keeping
 *        both values, in `_suite`, or, given `NULL`, in the suite being run
 *        or the check sink installed, as D_TEST_EXPECT does.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side; its kind says how both compare.
 * @param[in]     _right       the right side, of the same kind.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held; `false` for an operator or kind not
 *         listed, or a `NULL` side.
 *
 * Strings compare by strcmp, a `NULL` before any string and equal to
 * another `NULL`; bytes by memcmp over the left's size, `NULL` bytes before
 * any and equal to others when the size is 0; pointers by their address.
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
);

/**
 * @brief d_test_compare for signed integers.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for unsigned integers.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for sizes.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for pointers, by address.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for strings, by strcmp.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for bools.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for doubles.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side.
 * @param[in]     _right       the right side.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

/**
 * @brief d_test_compare for `_size` bytes, by memcmp.
 *
 * @param[in,out] _suite       the suite, or `NULL`.
 * @param[in]     _op          D_TEST_OP_EQ to D_TEST_OP_GE.
 * @param[in]     _left        the left side's bytes.
 * @param[in]     _right       the right side's.
 * @param[in]     _size        how many of each.
 * @param[in]     _left_text   the left side, as written.
 * @param[in]     _right_text  the right side, as written.
 * @param[in]     _file        the source file; may be `NULL`.
 * @param[in]     _line        the source line.
 * @return whether the check held.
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
);

// 3.2    Values as text
//------------------------------------------------------------------------------

/**
 * @brief An operator as C writes it.
 *
 * @param[in] _op  D_TEST_OP_*.
 * @return "==", "!=", "<", "<=", ">" or ">="; "" for D_TEST_OP_NONE or one
 *         not listed.
 */
const char*
d_test_op_text(
    int _op
);

/**
 * @brief Shows a value as a check does by default, as snprintf writes.
 *
 * @param[in]  _value   the value.
 * @param[out] _buffer  where; may be `NULL` when `_size` is 0.
 * @param[in]  _size    its bytes, NUL included.
 * @return the length the whole text needs, NUL not counted; -1 for a
 *         `NULL` value or a kind not listed.
 *
 * An integer in decimal, and an unsigned one above 255 in hexadecimal too,
 * "300 (0x12c)"; a pointer as %p, or NULL; a string quoted, with C's
 * escapes for a quote, a backslash and the control bytes, or NULL; a bool as
 * true or false; a double by the fewest digits, up to 17, that read back as
 * it; bytes in hexadecimal, two digits each, spaced; a _TEXT value as it is.
 */
int
d_test_value_text(
    const struct dj_test_operand* _value,
    char*                         _buffer,
    size_t                        _size
);

/**
 * @brief A check's values as the report shows them beneath the check: a
 *        line each side, its label the side as written; a side that reads as
 *        it is written, a literal, is left out, but a text's two sides never
 *        are, and a caret beneath them marks where they first differ.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _values  the values.
 * @param[in] _indent  what each line starts with.
 * @return the lines, each ending in a newline, or "" for none; `NULL` for
 *         `NULL` values or no memory.
 */
char*
d_test_values_lines(
    const struct dj_test_check_values* _values,
    const char*                        _indent
);

// 3.3    Recording
//------------------------------------------------------------------------------

/**
 * @brief Records a check with its values, shown already: what each check
 *        here calls, and C++'s to_test_text checks too.
 *
 * @param[in,out] _suite    the suite, or `NULL` for the suite being run or
 *                          the check sink installed.
 * @param[in]     _result   whether the check held.
 * @param[in]     _text     the check's text, as "left == right".
 * @param[in]     _values   its values; `NULL` records it as a plain check.
 * @param[in]     _file     the source file; may be `NULL`.
 * @param[in]     _line     the source line.
 * @return `_result`.
 *
 * Each value longer than the run's value_width is cut first, around the
 * place the two first differ.
 */
bool
d_test_suite_check_values(
    struct dj_test_suite*              _suite,
    bool                               _result,
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
);

/**
 * @brief Whether a check with this result keeps or tells its values: a
 *        failing one always; a passing one in a suite listing every check.
 *        A face that shows its own values asks first, and shows none it
 *        would throw away.
 *
 * @param[in] _suite   the suite, or `NULL` for the suite being run or the
 *                     check sink installed.
 * @param[in] _result  the check's result.
 * @return `true` when d_test_suite_check_values would use its values.
 */
bool
d_test_suite_wants_values(
    struct dj_test_suite* _suite,
    bool                  _result
);

/**
 * @brief Sets the value_width of checks made with no suite, as the C++
 *        face's runs are.
 *
 * @param[in] _width  how much of a value to show; 0 is all of it.
 * @return the width it replaced; D_CFG_TEST_VALUE_WIDTH until a run sets
 *         one.
 *
 * The default is the whole process's: a worker thread's test beside others
 * is refused it, and fails, saying why (test_jobs.h).
 */
size_t
d_test_suite_set_value_width_default(
    size_t _width
);

D_EXTERN_C_END


//==============================================================================
// 4.  CHECK MACROS
//==============================================================================

// D_INTERNAL_TEST_CMP
//   macro: calls the comparison for _type: _op is a D_TEST_OP_ suffix, and
// _ta and _tb the sides as written, stringized by the public macro so a side
// reads as the test wrote it.
#define D_INTERNAL_TEST_CMP(_type, _suite, _op, _a, _b, _ta, _tb)              \
    d_test_compare_##_type((_suite),                                           \
                           D_TEST_OP_##_op,                                    \
                           (_a),                                               \
                           (_b),                                               \
                           (_ta),                                              \
                           (_tb),                                              \
                           __FILE__,                                           \
                           __LINE__)

// D_INTERNAL_TEST_CMP_MEM
//   macro: D_INTERNAL_TEST_CMP for _n bytes.
#define D_INTERNAL_TEST_CMP_MEM(_suite, _op, _a, _b, _n, _ta, _tb)             \
    d_test_compare_mem((_suite),                                               \
                       D_TEST_OP_##_op,                                        \
                       (_a),                                                   \
                       (_b),                                                   \
                       (_n),                                                   \
                       (_ta),                                                  \
                       (_tb),                                                  \
                       __FILE__,                                               \
                       __LINE__)

// D_INTERNAL_TEST_REQUIRED
//   macro: returns false from the test when `_check`, evaluated once, fails.
#define D_INTERNAL_TEST_REQUIRED(_check)                                       \
    do                                                                         \
    {                                                                          \
        if (!(_check))                                                         \
        {                                                                      \
            return false;                                                      \
        }                                                                      \
    } while (0)

// 4.1    The checks
//------------------------------------------------------------------------------
// D_TEST_CHECK_EQ_INT
//   macro: records in _suite whether _a == _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_EQ_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_INT
//   macro: records in _suite whether _a != _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_NE_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_INT
//   macro: records in _suite whether _a < _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_LT_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_INT
//   macro: records in _suite whether _a <= _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_LE_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_INT
//   macro: records in _suite whether _a > _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_GT_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_INT
//   macro: records in _suite whether _a >= _b, as signed integers; its value is
// the result.
#define D_TEST_CHECK_GE_INT(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(int, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_UINT
//   macro: records in _suite whether _a == _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_EQ_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_UINT
//   macro: records in _suite whether _a != _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_NE_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_UINT
//   macro: records in _suite whether _a < _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_LT_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_UINT
//   macro: records in _suite whether _a <= _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_LE_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_UINT
//   macro: records in _suite whether _a > _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_GT_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_UINT
//   macro: records in _suite whether _a >= _b, as unsigned integers; its value
// is the result.
#define D_TEST_CHECK_GE_UINT(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(uint, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_SIZE
//   macro: records in _suite whether _a == _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_EQ_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_SIZE
//   macro: records in _suite whether _a != _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_NE_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_SIZE
//   macro: records in _suite whether _a < _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_LT_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_SIZE
//   macro: records in _suite whether _a <= _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_LE_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_SIZE
//   macro: records in _suite whether _a > _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_GT_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_SIZE
//   macro: records in _suite whether _a >= _b, as sizes; its value is the
// result.
#define D_TEST_CHECK_GE_SIZE(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(size, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_PTR
//   macro: records in _suite whether _a == _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_EQ_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_PTR
//   macro: records in _suite whether _a != _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_NE_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_PTR
//   macro: records in _suite whether _a < _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_LT_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_PTR
//   macro: records in _suite whether _a <= _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_LE_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_PTR
//   macro: records in _suite whether _a > _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_GT_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_PTR
//   macro: records in _suite whether _a >= _b, as pointers; its value is the
// result.
#define D_TEST_CHECK_GE_PTR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(ptr, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_STR
//   macro: records in _suite whether _a == _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_EQ_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_STR
//   macro: records in _suite whether _a != _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_NE_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_STR
//   macro: records in _suite whether _a < _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_LT_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_STR
//   macro: records in _suite whether _a <= _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_LE_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_STR
//   macro: records in _suite whether _a > _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_GT_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_STR
//   macro: records in _suite whether _a >= _b, as strings, by strcmp; its value
// is the result.
#define D_TEST_CHECK_GE_STR(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(str, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_BOOL
//   macro: records in _suite whether _a == _b, as bools; its value is the
// result.
#define D_TEST_CHECK_EQ_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_BOOL
//   macro: records in _suite whether _a != _b, as bools; its value is the
// result.
#define D_TEST_CHECK_NE_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_BOOL
//   macro: records in _suite whether _a < _b, as bools; its value is the
// result.
#define D_TEST_CHECK_LT_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_BOOL
//   macro: records in _suite whether _a <= _b, as bools; its value is the
// result.
#define D_TEST_CHECK_LE_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_BOOL
//   macro: records in _suite whether _a > _b, as bools; its value is the
// result.
#define D_TEST_CHECK_GT_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_BOOL
//   macro: records in _suite whether _a >= _b, as bools; its value is the
// result.
#define D_TEST_CHECK_GE_BOOL(_suite, _a, _b)                                   \
    D_INTERNAL_TEST_CMP(bool, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_DBL
//   macro: records in _suite whether _a == _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_EQ_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), EQ, _a, _b, #_a, #_b)

// D_TEST_CHECK_NE_DBL
//   macro: records in _suite whether _a != _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_NE_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), NE, _a, _b, #_a, #_b)

// D_TEST_CHECK_LT_DBL
//   macro: records in _suite whether _a < _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_LT_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), LT, _a, _b, #_a, #_b)

// D_TEST_CHECK_LE_DBL
//   macro: records in _suite whether _a <= _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_LE_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), LE, _a, _b, #_a, #_b)

// D_TEST_CHECK_GT_DBL
//   macro: records in _suite whether _a > _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_GT_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), GT, _a, _b, #_a, #_b)

// D_TEST_CHECK_GE_DBL
//   macro: records in _suite whether _a >= _b, as doubles; its value is the
// result.
#define D_TEST_CHECK_GE_DBL(_suite, _a, _b)                                    \
    D_INTERNAL_TEST_CMP(dbl, (_suite), GE, _a, _b, #_a, #_b)

// D_TEST_CHECK_EQ_MEM
//   macro: records in _suite whether _a == _b, as _n bytes, by memcmp; its
// value is the result.
#define D_TEST_CHECK_EQ_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), EQ, _a, _b, _n, #_a, #_b)

// D_TEST_CHECK_NE_MEM
//   macro: records in _suite whether _a != _b, as _n bytes, by memcmp; its
// value is the result.
#define D_TEST_CHECK_NE_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), NE, _a, _b, _n, #_a, #_b)

// D_TEST_CHECK_LT_MEM
//   macro: records in _suite whether _a < _b, as _n bytes, by memcmp; its value
// is the result.
#define D_TEST_CHECK_LT_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), LT, _a, _b, _n, #_a, #_b)

// D_TEST_CHECK_LE_MEM
//   macro: records in _suite whether _a <= _b, as _n bytes, by memcmp; its
// value is the result.
#define D_TEST_CHECK_LE_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), LE, _a, _b, _n, #_a, #_b)

// D_TEST_CHECK_GT_MEM
//   macro: records in _suite whether _a > _b, as _n bytes, by memcmp; its value
// is the result.
#define D_TEST_CHECK_GT_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), GT, _a, _b, _n, #_a, #_b)

// D_TEST_CHECK_GE_MEM
//   macro: records in _suite whether _a >= _b, as _n bytes, by memcmp; its
// value is the result.
#define D_TEST_CHECK_GE_MEM(_suite, _a, _b, _n)                                \
    D_INTERNAL_TEST_CMP_MEM((_suite), GE, _a, _b, _n, #_a, #_b)

// 4.2    The expectations
//------------------------------------------------------------------------------
// D_TEST_EXPECT_EQ_INT
//   macro: D_TEST_EXPECT of _a == _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_EQ_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_INT
//   macro: D_TEST_EXPECT of _a != _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_NE_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_INT
//   macro: D_TEST_EXPECT of _a < _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_LT_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_INT
//   macro: D_TEST_EXPECT of _a <= _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_LE_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_INT
//   macro: D_TEST_EXPECT of _a > _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_GT_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_INT
//   macro: D_TEST_EXPECT of _a >= _b, as signed integers, keeping both values.
#define D_TEST_EXPECT_GE_INT(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(int, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_UINT
//   macro: D_TEST_EXPECT of _a == _b, as unsigned integers, keeping both
// values.
#define D_TEST_EXPECT_EQ_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_UINT
//   macro: D_TEST_EXPECT of _a != _b, as unsigned integers, keeping both
// values.
#define D_TEST_EXPECT_NE_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_UINT
//   macro: D_TEST_EXPECT of _a < _b, as unsigned integers, keeping both values.
#define D_TEST_EXPECT_LT_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_UINT
//   macro: D_TEST_EXPECT of _a <= _b, as unsigned integers, keeping both
// values.
#define D_TEST_EXPECT_LE_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_UINT
//   macro: D_TEST_EXPECT of _a > _b, as unsigned integers, keeping both values.
#define D_TEST_EXPECT_GT_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_UINT
//   macro: D_TEST_EXPECT of _a >= _b, as unsigned integers, keeping both
// values.
#define D_TEST_EXPECT_GE_UINT(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(uint, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_SIZE
//   macro: D_TEST_EXPECT of _a == _b, as sizes, keeping both values.
#define D_TEST_EXPECT_EQ_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_SIZE
//   macro: D_TEST_EXPECT of _a != _b, as sizes, keeping both values.
#define D_TEST_EXPECT_NE_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_SIZE
//   macro: D_TEST_EXPECT of _a < _b, as sizes, keeping both values.
#define D_TEST_EXPECT_LT_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_SIZE
//   macro: D_TEST_EXPECT of _a <= _b, as sizes, keeping both values.
#define D_TEST_EXPECT_LE_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_SIZE
//   macro: D_TEST_EXPECT of _a > _b, as sizes, keeping both values.
#define D_TEST_EXPECT_GT_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_SIZE
//   macro: D_TEST_EXPECT of _a >= _b, as sizes, keeping both values.
#define D_TEST_EXPECT_GE_SIZE(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(size, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_PTR
//   macro: D_TEST_EXPECT of _a == _b, as pointers, keeping both values.
#define D_TEST_EXPECT_EQ_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_PTR
//   macro: D_TEST_EXPECT of _a != _b, as pointers, keeping both values.
#define D_TEST_EXPECT_NE_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_PTR
//   macro: D_TEST_EXPECT of _a < _b, as pointers, keeping both values.
#define D_TEST_EXPECT_LT_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_PTR
//   macro: D_TEST_EXPECT of _a <= _b, as pointers, keeping both values.
#define D_TEST_EXPECT_LE_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_PTR
//   macro: D_TEST_EXPECT of _a > _b, as pointers, keeping both values.
#define D_TEST_EXPECT_GT_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_PTR
//   macro: D_TEST_EXPECT of _a >= _b, as pointers, keeping both values.
#define D_TEST_EXPECT_GE_PTR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(ptr, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_STR
//   macro: D_TEST_EXPECT of _a == _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_EQ_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_STR
//   macro: D_TEST_EXPECT of _a != _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_NE_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_STR
//   macro: D_TEST_EXPECT of _a < _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_LT_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_STR
//   macro: D_TEST_EXPECT of _a <= _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_LE_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_STR
//   macro: D_TEST_EXPECT of _a > _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_GT_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_STR
//   macro: D_TEST_EXPECT of _a >= _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_EXPECT_GE_STR(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(str, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_BOOL
//   macro: D_TEST_EXPECT of _a == _b, as bools, keeping both values.
#define D_TEST_EXPECT_EQ_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_BOOL
//   macro: D_TEST_EXPECT of _a != _b, as bools, keeping both values.
#define D_TEST_EXPECT_NE_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_BOOL
//   macro: D_TEST_EXPECT of _a < _b, as bools, keeping both values.
#define D_TEST_EXPECT_LT_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_BOOL
//   macro: D_TEST_EXPECT of _a <= _b, as bools, keeping both values.
#define D_TEST_EXPECT_LE_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_BOOL
//   macro: D_TEST_EXPECT of _a > _b, as bools, keeping both values.
#define D_TEST_EXPECT_GT_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_BOOL
//   macro: D_TEST_EXPECT of _a >= _b, as bools, keeping both values.
#define D_TEST_EXPECT_GE_BOOL(_a, _b)                                          \
    D_INTERNAL_TEST_CMP(bool, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_DBL
//   macro: D_TEST_EXPECT of _a == _b, as doubles, keeping both values.
#define D_TEST_EXPECT_EQ_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, EQ, _a, _b, #_a, #_b)

// D_TEST_EXPECT_NE_DBL
//   macro: D_TEST_EXPECT of _a != _b, as doubles, keeping both values.
#define D_TEST_EXPECT_NE_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, NE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LT_DBL
//   macro: D_TEST_EXPECT of _a < _b, as doubles, keeping both values.
#define D_TEST_EXPECT_LT_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, LT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_LE_DBL
//   macro: D_TEST_EXPECT of _a <= _b, as doubles, keeping both values.
#define D_TEST_EXPECT_LE_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, LE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GT_DBL
//   macro: D_TEST_EXPECT of _a > _b, as doubles, keeping both values.
#define D_TEST_EXPECT_GT_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, GT, _a, _b, #_a, #_b)

// D_TEST_EXPECT_GE_DBL
//   macro: D_TEST_EXPECT of _a >= _b, as doubles, keeping both values.
#define D_TEST_EXPECT_GE_DBL(_a, _b)                                           \
    D_INTERNAL_TEST_CMP(dbl, NULL, GE, _a, _b, #_a, #_b)

// D_TEST_EXPECT_EQ_MEM
//   macro: D_TEST_EXPECT of _a == _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_EQ_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, EQ, _a, _b, _n, #_a, #_b)

// D_TEST_EXPECT_NE_MEM
//   macro: D_TEST_EXPECT of _a != _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_NE_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, NE, _a, _b, _n, #_a, #_b)

// D_TEST_EXPECT_LT_MEM
//   macro: D_TEST_EXPECT of _a < _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_LT_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, LT, _a, _b, _n, #_a, #_b)

// D_TEST_EXPECT_LE_MEM
//   macro: D_TEST_EXPECT of _a <= _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_LE_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, LE, _a, _b, _n, #_a, #_b)

// D_TEST_EXPECT_GT_MEM
//   macro: D_TEST_EXPECT of _a > _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_GT_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, GT, _a, _b, _n, #_a, #_b)

// D_TEST_EXPECT_GE_MEM
//   macro: D_TEST_EXPECT of _a >= _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_EXPECT_GE_MEM(_a, _b, _n)                                       \
    D_INTERNAL_TEST_CMP_MEM(NULL, GE, _a, _b, _n, #_a, #_b)

// 4.3    The requirements
//------------------------------------------------------------------------------
// D_TEST_REQUIRE_EQ_INT
//   macro: D_TEST_REQUIRE of _a == _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_EQ_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_INT
//   macro: D_TEST_REQUIRE of _a != _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_NE_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_INT
//   macro: D_TEST_REQUIRE of _a < _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_LT_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_INT
//   macro: D_TEST_REQUIRE of _a <= _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_LE_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_INT
//   macro: D_TEST_REQUIRE of _a > _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_GT_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_INT
//   macro: D_TEST_REQUIRE of _a >= _b, as signed integers, keeping both values.
#define D_TEST_REQUIRE_GE_INT(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(int, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_UINT
//   macro: D_TEST_REQUIRE of _a == _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_EQ_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_UINT
//   macro: D_TEST_REQUIRE of _a != _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_NE_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_UINT
//   macro: D_TEST_REQUIRE of _a < _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_LT_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_UINT
//   macro: D_TEST_REQUIRE of _a <= _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_LE_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_UINT
//   macro: D_TEST_REQUIRE of _a > _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_GT_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_UINT
//   macro: D_TEST_REQUIRE of _a >= _b, as unsigned integers, keeping both
// values.
#define D_TEST_REQUIRE_GE_UINT(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(uint, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_SIZE
//   macro: D_TEST_REQUIRE of _a == _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_EQ_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_SIZE
//   macro: D_TEST_REQUIRE of _a != _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_NE_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_SIZE
//   macro: D_TEST_REQUIRE of _a < _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_LT_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_SIZE
//   macro: D_TEST_REQUIRE of _a <= _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_LE_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_SIZE
//   macro: D_TEST_REQUIRE of _a > _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_GT_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_SIZE
//   macro: D_TEST_REQUIRE of _a >= _b, as sizes, keeping both values.
#define D_TEST_REQUIRE_GE_SIZE(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(size, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_PTR
//   macro: D_TEST_REQUIRE of _a == _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_EQ_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_PTR
//   macro: D_TEST_REQUIRE of _a != _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_NE_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_PTR
//   macro: D_TEST_REQUIRE of _a < _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_LT_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_PTR
//   macro: D_TEST_REQUIRE of _a <= _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_LE_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_PTR
//   macro: D_TEST_REQUIRE of _a > _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_GT_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_PTR
//   macro: D_TEST_REQUIRE of _a >= _b, as pointers, keeping both values.
#define D_TEST_REQUIRE_GE_PTR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(ptr, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_STR
//   macro: D_TEST_REQUIRE of _a == _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_EQ_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_STR
//   macro: D_TEST_REQUIRE of _a != _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_NE_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_STR
//   macro: D_TEST_REQUIRE of _a < _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_LT_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_STR
//   macro: D_TEST_REQUIRE of _a <= _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_LE_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_STR
//   macro: D_TEST_REQUIRE of _a > _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_GT_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_STR
//   macro: D_TEST_REQUIRE of _a >= _b, as strings, by strcmp, keeping both
// values.
#define D_TEST_REQUIRE_GE_STR(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(str, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_BOOL
//   macro: D_TEST_REQUIRE of _a == _b, as bools, keeping both values.
#define D_TEST_REQUIRE_EQ_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_BOOL
//   macro: D_TEST_REQUIRE of _a != _b, as bools, keeping both values.
#define D_TEST_REQUIRE_NE_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_BOOL
//   macro: D_TEST_REQUIRE of _a < _b, as bools, keeping both values.
#define D_TEST_REQUIRE_LT_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_BOOL
//   macro: D_TEST_REQUIRE of _a <= _b, as bools, keeping both values.
#define D_TEST_REQUIRE_LE_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_BOOL
//   macro: D_TEST_REQUIRE of _a > _b, as bools, keeping both values.
#define D_TEST_REQUIRE_GT_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_BOOL
//   macro: D_TEST_REQUIRE of _a >= _b, as bools, keeping both values.
#define D_TEST_REQUIRE_GE_BOOL(_a, _b)                                         \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(bool, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_DBL
//   macro: D_TEST_REQUIRE of _a == _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_EQ_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, EQ, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_NE_DBL
//   macro: D_TEST_REQUIRE of _a != _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_NE_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, NE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LT_DBL
//   macro: D_TEST_REQUIRE of _a < _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_LT_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, LT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_LE_DBL
//   macro: D_TEST_REQUIRE of _a <= _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_LE_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, LE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GT_DBL
//   macro: D_TEST_REQUIRE of _a > _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_GT_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, GT, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_GE_DBL
//   macro: D_TEST_REQUIRE of _a >= _b, as doubles, keeping both values.
#define D_TEST_REQUIRE_GE_DBL(_a, _b)                                          \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP(dbl, NULL, GE, _a, _b, #_a, #_b))

// D_TEST_REQUIRE_EQ_MEM
//   macro: D_TEST_REQUIRE of _a == _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_EQ_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, EQ, _a, _b, _n, #_a, #_b))

// D_TEST_REQUIRE_NE_MEM
//   macro: D_TEST_REQUIRE of _a != _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_NE_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, NE, _a, _b, _n, #_a, #_b))

// D_TEST_REQUIRE_LT_MEM
//   macro: D_TEST_REQUIRE of _a < _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_LT_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, LT, _a, _b, _n, #_a, #_b))

// D_TEST_REQUIRE_LE_MEM
//   macro: D_TEST_REQUIRE of _a <= _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_LE_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, LE, _a, _b, _n, #_a, #_b))

// D_TEST_REQUIRE_GT_MEM
//   macro: D_TEST_REQUIRE of _a > _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_GT_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, GT, _a, _b, _n, #_a, #_b))

// D_TEST_REQUIRE_GE_MEM
//   macro: D_TEST_REQUIRE of _a >= _b, as _n bytes, by memcmp, keeping both
// values.
#define D_TEST_REQUIRE_GE_MEM(_a, _b, _n)                                      \
    D_INTERNAL_TEST_REQUIRED(                                                  \
        D_INTERNAL_TEST_CMP_MEM(NULL, GE, _a, _b, _n, #_a, #_b))

// 4.4    The untyped names
//------------------------------------------------------------------------------
// In C11 the untyped name chooses a typed check by the type `1 ? a : b` has,
// unevaluated: the usual arithmetic conversions for numbers, the composite
// pointer type for pointers, so a string compared with NULL stays a string.
// A bool on the left is a bool, whatever the right is. In C++11 the names
// are defined by cpp/test_compare.hpp, which this header includes. Below
// C11, and below C++11, only the typed names are defined.
#if ( !defined(__cplusplus) && D_ENV_LANG_IS_C11_OR_HIGHER )
    // D_INTERNAL_TEST_COMPARE_FN
    //   macro: the typed comparison for `_a` and `_b`.
    #define D_INTERNAL_TEST_COMPARE_FN(_a, _b)                                 \
        _Generic((_a),                                                         \
            _Bool:   d_test_compare_bool,                                      \
            default: _Generic((1 ? (_a) : (_b)),                               \
                _Bool:              d_test_compare_bool,                       \
                char:               d_test_compare_int,                        \
                signed char:        d_test_compare_int,                        \
                short:              d_test_compare_int,                        \
                int:                d_test_compare_int,                        \
                long:               d_test_compare_int,                        \
                long long:          d_test_compare_int,                        \
                unsigned char:      d_test_compare_uint,                       \
                unsigned short:     d_test_compare_uint,                       \
                unsigned int:       d_test_compare_uint,                       \
                unsigned long:      d_test_compare_uint,                       \
                unsigned long long: d_test_compare_uint,                       \
                float:              d_test_compare_dbl,                        \
                double:             d_test_compare_dbl,                        \
                long double:        d_test_compare_dbl,                        \
                char*:              d_test_compare_str,                        \
                const char*:        d_test_compare_str,                        \
                default:            d_test_compare_ptr))

    // D_INTERNAL_TEST_COMPARE
    //   macro: the typed comparison for `_a` and `_b`, called; _op is a
    // D_TEST_OP_ suffix, and _ta and _tb the sides as written.
    #define D_INTERNAL_TEST_COMPARE(_suite, _op, _a, _b, _ta, _tb)             \
        D_INTERNAL_TEST_COMPARE_FN(_a, _b)((_suite),                           \
                                           D_TEST_OP_##_op,                    \
                                           (_a),                               \
                                           (_b),                               \
                                           (_ta),                              \
                                           (_tb),                              \
                                           __FILE__,                           \
                                           __LINE__)
#endif  // !__cplusplus && D_ENV_LANG_IS_C11_OR_HIGHER

#if ( ( !defined(__cplusplus) && D_ENV_LANG_IS_C11_OR_HIGHER ) ||              \
      ( defined(__cplusplus) && D_ENV_LANG_IS_CPP11_OR_HIGHER ) )
    // D_TEST_CHECK_EQ
    //   macro: records in _suite whether _a == _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_EQ(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), EQ, _a, _b, #_a, #_b)

    // D_TEST_CHECK_NE
    //   macro: records in _suite whether _a != _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_NE(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), NE, _a, _b, #_a, #_b)

    // D_TEST_CHECK_LT
    //   macro: records in _suite whether _a < _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_LT(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), LT, _a, _b, #_a, #_b)

    // D_TEST_CHECK_LE
    //   macro: records in _suite whether _a <= _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_LE(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), LE, _a, _b, #_a, #_b)

    // D_TEST_CHECK_GT
    //   macro: records in _suite whether _a > _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_GT(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), GT, _a, _b, #_a, #_b)

    // D_TEST_CHECK_GE
    //   macro: records in _suite whether _a >= _b, compared as their type says;
    // its value is the result.
    #define D_TEST_CHECK_GE(_suite, _a, _b)                                    \
        D_INTERNAL_TEST_COMPARE((_suite), GE, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_EQ
    //   macro: D_TEST_EXPECT of _a == _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_EQ(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, EQ, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_NE
    //   macro: D_TEST_EXPECT of _a != _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_NE(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, NE, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_LT
    //   macro: D_TEST_EXPECT of _a < _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_LT(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, LT, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_LE
    //   macro: D_TEST_EXPECT of _a <= _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_LE(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, LE, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_GT
    //   macro: D_TEST_EXPECT of _a > _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_GT(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, GT, _a, _b, #_a, #_b)

    // D_TEST_EXPECT_GE
    //   macro: D_TEST_EXPECT of _a >= _b, compared as their type says, keeping
    // both values.
    #define D_TEST_EXPECT_GE(_a, _b)                                           \
        D_INTERNAL_TEST_COMPARE(NULL, GE, _a, _b, #_a, #_b)

    // D_TEST_REQUIRE_EQ
    //   macro: D_TEST_REQUIRE of _a == _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_EQ(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, EQ, _a, _b, #_a, #_b))

    // D_TEST_REQUIRE_NE
    //   macro: D_TEST_REQUIRE of _a != _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_NE(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, NE, _a, _b, #_a, #_b))

    // D_TEST_REQUIRE_LT
    //   macro: D_TEST_REQUIRE of _a < _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_LT(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, LT, _a, _b, #_a, #_b))

    // D_TEST_REQUIRE_LE
    //   macro: D_TEST_REQUIRE of _a <= _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_LE(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, LE, _a, _b, #_a, #_b))

    // D_TEST_REQUIRE_GT
    //   macro: D_TEST_REQUIRE of _a > _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_GT(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, GT, _a, _b, #_a, #_b))

    // D_TEST_REQUIRE_GE
    //   macro: D_TEST_REQUIRE of _a >= _b, compared as their type says, keeping
    // both values.
    #define D_TEST_REQUIRE_GE(_a, _b)                                          \
        D_INTERNAL_TEST_REQUIRED(                                              \
            D_INTERNAL_TEST_COMPARE(NULL, GE, _a, _b, #_a, #_b))

#endif  // C11 or C++11

// C++11: the untyped names by templates, and D_TEST_REQUIRE_THAT
#if ( defined(__cplusplus) && D_ENV_LANG_IS_CPP11_OR_HIGHER )
    #include "../cpp/test_compare.hpp"  // the untyped names, by templates
#endif  // __cplusplus && D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_C_TEST_COMPARE_H
