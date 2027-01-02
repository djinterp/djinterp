/*******************************************************************************
* djinterp [test]                                                    test_each.h
*
* Tests that take their cases from a table: one function, run for each case.
*   A dj_test_each says where the cases come from: a table (D_TEST_TABLE), a
* range of integers (D_TEST_RANGE), the product of other sources, every case
* of each with every case of the rest (D_TEST_PRODUCT), or, in C++, any
* container (cpp/test_each.hpp). A spec row takes one by D_TEST_CASE_EACH, a
* registered test by D_TEST_EACH, and the test reads its case by
* D_TEST_PARAM.
*   By default each case is a test of its own, named after the row and the
* case, name[3], and listed, filtered, timed and reported alone. A run that
* asks for it (--each=loop, D_CFG_TEST_EACH 0) runs the cases inside one
* test instead, each failed check saying which case it failed in. A test may
* also loop over cases itself, D_TEST_FOR_EACH, its checks labelled the same
* way.
*   A case is named by the source's name function where it has one, else by
* its index; a range's cases by their values, a product's by its parts'
* names joined with '-'.
*   In C++, a typed test's source holds types (cpp/test_each.hpp,
* D_TEST_TYPED): each case is the test's body for one type, a
* dj_test_type_case, named for its type, or by its index where the run asks.
*
* HOW TO USE
* ----------
*     struct add_case { int a; int b; int sum; };
*
*     static const struct add_case add_cases[] =
*     {
*         { 1, 2, 3 }, { 2, 2, 4 }, { -1, 1, 0 }
*     };
*
*     D_TEST_TABLE(adds, add_cases);
*     D_TEST_RANGE(widths, 1, 64, 1);
*
*     D_TEST_EACH(math, add, "adds each pair", adds)
*     {
*         const struct add_case* const c = D_TEST_PARAM(struct add_case);
*
*         D_TEST_REQUIRE_EQ_INT(add(c->a, c->b), c->sum);
*
*         return true;
*     }
*
*     static bool
*     tests_widths(void)
*     {
*         D_TEST_FOR_EACH(dj_test_int, w, widths)
*         {
*             D_TEST_EXPECT(fits(*w));
*         }
*
*         return true;
*     }
*
* OPTIONS
* -------
*   dj_test_suite_options' each (--each=tests|loop): D_TEST_EACH_TESTS runs
* each case of a row as a test of its own; D_TEST_EACH_LOOP runs a row's
* cases in one test, its failed checks labelled with their case.
*   type_names (--type-names, --no-type-names): whether a typed test's cases
* are named for their types, or by their index.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_EACH, in modules/test/config/c/cfg_test_suite.h: the default
* each, D_TEST_EACH_TESTS.
*   D_CFG_TEST_TYPE_NAMES, there too: the default type_names, 1, a typed
* test's cases named for their types.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_each.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_EACH_*
2.  TYPES
    -----
    1.  Sources
    2.  dj_test_each_cursor
3.  FUNCTIONS
    ---------
    1.  Sources
    2.  Cursors
    3.  The case being run
    4.  Type names
4.  MACROS
    ------
    1.  Sources
    2.  Rows and registered tests
    3.  The case being run
    4.  D_TEST_FOR_EACH
*/

#ifndef DJINTERP_C_TEST_EACH_H
#define DJINTERP_C_TEST_EACH_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "../../../env/env.h"     // D_ENV_LANG_*
#include "./test_common.h"        // dj_test_int


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_EACH_*
//------------------------------------------------------------------------------
// D_TEST_EACH_LOOP
//   constant: the options' each: a row's cases run in one test, each failed
// check labelled with its case.
#define D_TEST_EACH_LOOP       0

// D_TEST_EACH_TESTS
//   constant: the options' each: each case of a row is a test of its own,
// name[case]. The default.
#define D_TEST_EACH_TESTS      1

// D_TEST_EACH_NAME_MAX
//   constant: the room for a case's name, its terminator counted; a longer
// name is cut.
#define D_TEST_EACH_NAME_MAX   64

// D_TEST_EACH_LABEL_MAX
//   constant: the room for a check's label, "case " and the names of the
// cases it runs in, outermost first, joined with '/'.
#define D_TEST_EACH_LABEL_MAX  256

// D_TEST_EACH_SCRATCH
//   constant: the bytes a cursor keeps for a case a source makes rather than
// points at: a range's value, a product's parts.
#define D_TEST_EACH_SCRATCH    512

// D_TEST_EACH_PARTS_MAX
//   constant: the most parts a product has; each part keeps 32 bytes of the
// cursor's scratch for its own case.
#define D_TEST_EACH_PARTS_MAX  8


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Sources
//------------------------------------------------------------------------------
// fn_test_each_at
//   type: gives case `_index` of `_source`: a pointer into the source, or one
// into `_scratch` (`_size` bytes, suitably aligned) where it makes the case;
// NULL when there is no such case or no room.
typedef const void* (*fn_test_each_at)(const void* _source,
                                       size_t      _index,
                                       void*       _scratch,
                                       size_t      _size);

// fn_test_each_name
//   type: writes a case's name into `_buffer` (`_size` bytes, terminated), as
// snprintf does: the length it wanted, or negative on an error, after which
// the case is named by its index.
typedef int (*fn_test_each_name)(const void* _source,
                                 const void* _case,
                                 size_t      _index,
                                 char*       _buffer,
                                 size_t      _size);

// fn_test_each_count
//   type: counts a source's cases when it runs, for a source whose count is
// not known when it is written: a product, a C++ container.
typedef size_t (*fn_test_each_count)(const void* _source);

// dj_test_each
//   struct: where a test's cases come from. A table: `source` its first
// element, `count` its cases, `size` an element's bytes, the rest NULL. A
// source of any other kind gives its cases by `at`, and `size` is 0; a
// `count_of` counts them when the run starts, in place of `count`. `name`,
// where given, names each case; else its index does.
struct dj_test_each
{
    const void*        source;    // the table, range, product or container
    size_t             count;     // the cases, where count_of is NULL
    size_t             size;      // a table's element size; 0 for `at`
    fn_test_each_at    at;        // gives a case; NULL for a table
    fn_test_each_name  name;      // names a case; NULL for its index
    fn_test_each_count count_of;  // counts the cases; NULL for `count`
};

// dj_test_type_case
//   struct: one case of a typed test's source (cpp/test_each.hpp): the
// test's body for one type, and that type's name, as its name trait gives
// it. A source of them is a table, its cases named by d_test_each_type_name
// and run by d_test_each_type_run.
struct dj_test_type_case
{
    const char* (*name)(void);  // the type's name; NULL, or one giving NULL,
                                // for its index
    bool        (*run)(void);   // the body, for the type
};

// dj_test_range
//   struct: a range's first value and step, dj_test_ints (test_common.h);
// its count is its each's.
struct dj_test_range
{
    dj_test_int first;
    dj_test_int step;
};

// dj_test_product
//   struct: a product's parts, every case of each with every case of the
// rest, the last part changing fastest.
struct dj_test_product
{
    const struct dj_test_each* const* parts;
    size_t                            count;
};

// 2.2    dj_test_each_cursor
//------------------------------------------------------------------------------
// dj_test_each_cursor
//   struct: a walk over a source's cases, entering each in turn: the case
// D_TEST_PARAM reads, and, where labelled, the label of every check made in
// it. Cursors nest: one entered inside another's case gives the outer case
// back when it closes. Runners and D_TEST_FOR_EACH keep one on the stack.
struct dj_test_each_cursor
{
    const struct dj_test_each*        each;      // the source; NULL for none
    size_t                            index;     // the case entered
    size_t                            count;     // the cases
    const void*                       item;      // the case entered, or NULL
    bool                              labelled;  // whether checks say which
    bool                              entered;   // whether a case is entered
    const struct dj_test_each_cursor* outer;     // the cursor entered before
    char                              name[D_TEST_EACH_NAME_MAX];
    union
    {
        dj_test_int   i;
        double        d;
        const void*   p;
        unsigned char bytes[D_TEST_EACH_SCRATCH];
    }                                 scratch;   // a case made, not pointed at
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Sources
//------------------------------------------------------------------------------
/**
 * @brief Counts a source's cases.
 *
 * @param[in] _each  the source; may be `NULL`.
 * @return its count_of's count where it has one, else its count; 0 for
 *         `NULL`.
 */
size_t
d_test_each_count(
    const struct dj_test_each* _each
);

/**
 * @brief Gives case `_index` of a source.
 *
 * @param[in]  _each     the source.
 * @param[in]  _index    the case.
 * @param[out] _scratch  room for a case the source makes; may be `NULL` for a
 *                       table.
 * @param[in]  _size     its bytes.
 * @return the case, or `NULL` when there is none.
 */
const void*
d_test_each_at(
    const struct dj_test_each* _each,
    size_t                     _index,
    void*                      _scratch,
    size_t                     _size
);

/**
 * @brief Names a case: the source's name function, else the index.
 *
 * @param[in]  _each    the source.
 * @param[in]  _case    the case, as d_test_each_at gave it.
 * @param[in]  _index   its index.
 * @param[out] _buffer  receives the name, terminated, cut to fit.
 * @param[in]  _size    its room; 0 writes nothing.
 * @return the name's length as written.
 */
size_t
d_test_each_case_name(
    const struct dj_test_each* _each,
    const void*                _case,
    size_t                     _index,
    char*                      _buffer,
    size_t                     _size
);

/**
 * @brief A range's case: its first value and `_index` steps, in `_scratch`.
 *
 * @param[in]  _source   a dj_test_range.
 * @param[in]  _index    the case.
 * @param[out] _scratch  receives the value, a dj_test_int.
 * @param[in]  _size     its room.
 * @return `_scratch`, or `NULL` for no room.
 */
const void*
d_test_each_range_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
);

/**
 * @brief A range's case's name: its value, in decimal.
 *
 * @param[in]  _source  a dj_test_range, unused.
 * @param[in]  _case    the case, a dj_test_int.
 * @param[in]  _index   its index, unused.
 * @param[out] _buffer  receives the name, terminated, cut to fit.
 * @param[in]  _size    its room.
 * @return the name's length, or negative for no case or no room.
 */
int
d_test_each_range_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
);

/**
 * @brief A product's case: its parts' cases, as an array of pointers, one a
 *        part, at the start of `_scratch`, each part's own case made in the
 *        room after them.
 *
 * @param[in]  _source   a dj_test_product.
 * @param[in]  _index    the case: the last part's index changes fastest.
 * @param[out] _scratch  the room.
 * @param[in]  _size     its bytes.
 * @return `_scratch`, or `NULL` for too many parts, no room or a part
 *         without the case.
 */
const void*
d_test_each_product_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
);

/**
 * @brief A product's case's name: its parts' names, joined with '-'.
 *
 * @param[in]  _source  a dj_test_product.
 * @param[in]  _case    the case, its parts' cases.
 * @param[in]  _index   its index, which gives each part's.
 * @param[out] _buffer  receives the name, terminated, cut to fit.
 * @param[in]  _size    its room.
 * @return the name's length, or negative for no case, no part or no room.
 */
int
d_test_each_product_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
);

/**
 * @brief A product's count: its parts' counts multiplied; 0 when a part has
 *        none, or for too many parts, or when the count would overflow.
 *
 * @param[in] _source  a dj_test_product.
 * @return the count.
 */
size_t
d_test_each_product_count(
    const void* _source
);

/**
 * @brief A typed test's case's name: its type's, as the case's name
 *        function gives it, each comma in it written ';' with the space
 *        after it dropped, so a filter's pattern can name the case; where
 *        the run names typed cases by their index
 *        (d_test_each_set_type_names), or the type has no name, none, and
 *        the case is named by its index.
 *
 * @param[in]  _source  the source's table, unused.
 * @param[in]  _case    the case, a struct dj_test_type_case.
 * @param[in]  _index   its index, unused.
 * @param[out] _buffer  receives the name.
 * @param[in]  _size    its room.
 * @return the name's length, or -1 for the index.
 */
int
d_test_each_type_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
);

/**
 * @brief Runs the case being run of a typed test: its body for its type.
 *
 * @return what the body returned; `false` outside a typed test's case.
 */
bool
d_test_each_type_run(void);

// 3.2    Cursors
//------------------------------------------------------------------------------
/**
 * @brief A cursor over a source's cases, before its first.
 *
 * @param[in] _each      the source; `NULL` makes a cursor with no case,
 *                       which a runner uses to put back the case it found.
 * @param[in] _labelled  whether each case's checks are labelled with it.
 * @return the cursor, whose outer is the case entered now.
 */
struct dj_test_each_cursor
d_test_each_cursor(
    const struct dj_test_each* _each,
    bool                       _labelled
);

/**
 * @brief Enters the cursor's next case: the first, the first time.
 *
 * @param[in,out] _cursor  the cursor.
 * @return `true` with a case entered; `false` past the last, the cursor
 *         closed (d_test_each_close).
 */
bool
d_test_each_next(
    struct dj_test_each_cursor* _cursor
);

/**
 * @brief Enters case `_index` alone.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _index   the case.
 * @return `true` with it entered; `false` when there is no such case.
 */
bool
d_test_each_seek(
    struct dj_test_each_cursor* _cursor,
    size_t                      _index
);

/**
 * @brief Makes the cursor's case the one entered again, after a test that
 *        returned from inside a loop of its own left that loop's case
 *        entered.
 *
 * @param[in] _cursor  the cursor; one with no case entered puts back its
 *                     outer.
 */
void
d_test_each_resume(
    const struct dj_test_each_cursor* _cursor
);

/**
 * @brief Leaves the cursor's case: the case entered when it was made is
 *        entered again.
 *
 * @param[in,out] _cursor  the cursor.
 */
void
d_test_each_close(
    struct dj_test_each_cursor* _cursor
);

/**
 * @brief The label of a check made now: "case " and the names of the
 *        labelled cases entered, outermost first, joined with '/'.
 *
 * @param[out] _buffer  receives it, terminated, cut to fit.
 * @param[in]  _size    its room.
 * @return its length; 0, and an empty text, when no labelled case is
 *         entered.
 */
size_t
d_test_each_label(
    char*  _buffer,
    size_t _size
);

// 3.3    The case being run
//------------------------------------------------------------------------------
/**
 * @brief The case being run: a runner's, or D_TEST_FOR_EACH's innermost.
 *
 * @return the case, or `NULL` outside one.
 */
const void*
d_test_param(void);

/**
 * @brief The index of the case being run; 0 outside one.
 *
 * @return the index.
 */
size_t
d_test_param_index(void);

/**
 * @brief The name of the case being run; "" outside one.
 *
 * @return the name.
 */
const char*
d_test_param_name(void);

/**
 * @brief Part `_part` of the case being run, a product's.
 *
 * @param[in] _part  the part, from 0.
 * @return its case, or `NULL` outside a product's case or past its parts.
 */
const void*
d_test_param_part(
    size_t _part
);

/**
 * @brief The case being run, a range's value.
 *
 * @return the value; 0 outside a case.
 */
dj_test_int
d_test_param_int(void);

/**
 * @brief Part `_part` of the case being run, a range's value.
 *
 * @param[in] _part  the part, from 0.
 * @return the value; 0 outside a product's case or past its parts.
 */
dj_test_int
d_test_param_part_int(
    size_t _part
);

// 3.4    Type names
//------------------------------------------------------------------------------
/**
 * @brief Sets whether a typed test's cases are named for their types or by
 *        their index, for the calling thread, as a runner does from its
 *        options' type_names while it names its cases.
 *
 * @param[in] _named  `true` for their types' names.
 * @return the setting before.
 */
bool
d_test_each_set_type_names(
    bool _named
);

/**
 * @brief Whether a typed test's cases are named for their types: the
 *        calling thread's setting, D_CFG_TEST_TYPE_NAMES until one is set.
 *
 * @return `true` when they are.
 */
bool
d_test_each_type_names(void);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// 4.1    Sources
//------------------------------------------------------------------------------
// D_TEST_TABLE
//   macro: a source over a table, an array: static const struct
// dj_test_each _name, its cases named by their index.
#define D_TEST_TABLE(_name, _table)                                           \
    static const struct dj_test_each _name =                                  \
    {                                                                         \
        (_table),                                                             \
        sizeof(_table) / sizeof((_table)[0]),                                 \
        sizeof((_table)[0]),                                                  \
        NULL,                                                                 \
        NULL,                                                                 \
        NULL                                                                  \
    }

// D_TEST_TABLE_NAMED
//   macro: D_TEST_TABLE with a function (fn_test_each_name) naming its cases.
#define D_TEST_TABLE_NAMED(_name, _table, _namer)                             \
    static const struct dj_test_each _name =                                  \
    {                                                                         \
        (_table),                                                             \
        sizeof(_table) / sizeof((_table)[0]),                                 \
        sizeof((_table)[0]),                                                  \
        NULL,                                                                 \
        &_namer,                                                              \
        NULL                                                                  \
    }

// D_INTERNAL_TEST_RANGE_COUNT
//   macro: a range's count, a constant: from _first to _last, both counted,
// by _step; 0 when the step does not lead from one to the other.
#define D_INTERNAL_TEST_RANGE_COUNT(_first, _last, _step)                     \
    ( ( ((_step) > 0) &&                                                      \
        ((_last) >= (_first)) )                                               \
          ? (size_t)(((_last) - (_first)) / (_step)) + 1u                     \
    : ( ((_step) < 0) &&                                                      \
        ((_last) <= (_first)) )                                               \
          ? (size_t)(((_first) - (_last)) / -(_step)) + 1u                    \
          : (size_t)0u )

// D_TEST_RANGE
//   macro: a source over the integers from _first to _last, both counted, by
// _step, each case a dj_test_int named by its value: static const struct
// dj_test_each _name, with _name##_range beside it.
#define D_TEST_RANGE(_name, _first, _last, _step)                             \
    static const struct dj_test_range _name##_range =                         \
    {                                                                         \
        (dj_test_int)(_first),                                                \
        (dj_test_int)(_step)                                                  \
    };                                                                        \
    static const struct dj_test_each _name =                                  \
    {                                                                         \
        &_name##_range,                                                       \
        D_INTERNAL_TEST_RANGE_COUNT(_first, _last, _step),                    \
        0u,                                                                   \
        &d_test_each_range_at,                                                \
        &d_test_each_range_name,                                              \
        NULL                                                                  \
    }

// D_TEST_PRODUCT
//   macro: a source over every case of each source in _parts, an array of
// const struct dj_test_each*, with every case of the rest, the last part
// changing fastest; each case its parts' cases (D_TEST_PARAM_PART): static
// const struct dj_test_each _name, with _name##_product beside it. A part is
// a table, a range or a container, at most D_TEST_EACH_PARTS_MAX of them.
#define D_TEST_PRODUCT(_name, _parts)                                         \
    static const struct dj_test_product _name##_product =                     \
    {                                                                         \
        (_parts),                                                             \
        sizeof(_parts) / sizeof((_parts)[0])                                  \
    };                                                                        \
    static const struct dj_test_each _name =                                  \
    {                                                                         \
        &_name##_product,                                                     \
        0u,                                                                   \
        0u,                                                                   \
        &d_test_each_product_at,                                              \
        &d_test_each_product_name,                                            \
        &d_test_each_product_count                                            \
    }

// 4.2    Rows and registered tests
//------------------------------------------------------------------------------
// D_TEST_CASE_EACH
//   macro: a spec row run for each case of _each, a struct dj_test_each: as
// D_TEST_CASE, its cases tests of their own, name[case], or one test, as the
// run's each says.
#define D_TEST_CASE_EACH(_fn, _descriptor, _each)                             \
    { #_fn, (_descriptor), &_fn, 0u, NULL, &(_each), __FILE__, __LINE__ }

// D_TEST_CASE_EACH_TAGS
//   macro: D_TEST_CASE_EACH with the row's tags (test_marks.h).
#define D_TEST_CASE_EACH_TAGS(_fn, _descriptor, _each, _tags)                 \
    { #_fn, (_descriptor), &_fn, 0u, (_tags), &(_each), __FILE__, __LINE__ }

// D_TEST_CASE_TYPED
//   macro: a spec row of a typed test, _name, whose source of types
// D_TEST_TYPED_DEFINE (cpp/test_each.hpp) made: each case the body for one
// type, name[type], or by its index where the run asks.
#define D_TEST_CASE_TYPED(_name, _descriptor)                                 \
    { #_name, (_descriptor), &d_test_each_type_run, 0u, NULL,                 \
      &_name##_types, __FILE__, __LINE__ }

// 4.3    The case being run
//------------------------------------------------------------------------------
// D_TEST_PARAM
//   macro: the case being run, as a pointer to const _type. The const
// follows _type, so a pointer type, `const char*`, gives `const char*
// const*`.
#define D_TEST_PARAM(_type)                                                   \
    ((_type const*)d_test_param())

// D_TEST_PARAM_PART
//   macro: part _part of the case being run, a product's, as a pointer to
// const _type.
#define D_TEST_PARAM_PART(_part, _type)                                       \
    ((_type const*)d_test_param_part(_part))

// 4.4    D_TEST_FOR_EACH
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_EACH_CAT2
// D_INTERNAL_TEST_EACH_CAT
//   macros: two tokens as one, each expanded first by the second.
#define D_INTERNAL_TEST_EACH_CAT2(_a, _b)  _a##_b
#define D_INTERNAL_TEST_EACH_CAT(_a, _b)   D_INTERNAL_TEST_EACH_CAT2(_a, _b)

// D_INTERNAL_TEST_EACH_ID
//   macro: a loop's cursor's name, after its line.
#define D_INTERNAL_TEST_EACH_ID                                               \
    D_INTERNAL_TEST_EACH_CAT(dj_internal_test_each_cursor_, __LINE__)

// D_TEST_FOR_EACH
//   macro: a loop over each case of _each, a struct dj_test_each, inside one
// test: _var, a `_type const*`, points at the case, and each check made in
// it is labelled with the case, "case NAME". A return ends the test; break
// and continue go on to the next case.
#define D_TEST_FOR_EACH(_type, _var, _each)                                   \
    for (struct dj_test_each_cursor D_INTERNAL_TEST_EACH_ID =                 \
             d_test_each_cursor(&(_each),                                     \
                                true);                                        \
         d_test_each_next(&D_INTERNAL_TEST_EACH_ID);                          \
         )                                                                    \
        for (_type const* _var = (_type const*)D_INTERNAL_TEST_EACH_ID.item;  \
             _var != NULL;                                                    \
             _var = NULL)

// C++11: any container or array as a source, and the case as a reference
#if ( defined(__cplusplus) &&                                                 \
      D_ENV_LANG_IS_CPP11_OR_HIGHER )
    #include "../cpp/test_each.hpp"  // test_each_of, test_param
#endif  // C++11


#endif  // DJINTERP_C_TEST_EACH_H
