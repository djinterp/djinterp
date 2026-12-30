/*******************************************************************************
* djinterp [option]                                            t_option_schema.c
*
*   option's C face, option.h and option_set.h, each macro held to its
* header's words, at every C from C99: a type's descriptor, size and
* alignment; cells built one by one and in a static table; a schema's count,
* enumerators, names and room; a set made from it, with its defaults, its
* order and its pristine mark; reading and writing through a typed lvalue,
* each failure with its status; and the loop, which break leaves.
*   A standalone program: it prints a line per failed check, ends with "N
* checks, M failed", and exits 0 only when nothing failed.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/option/t_option_schema.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./option_schema_table.h"  // the schema

// std
#include <stddef.h>  // NULL, offsetof
#include <stdio.h>   // printf
#include <string.h>  // strcmp


//==============================================================================
// 1.  CHECKS AND FIXTURES
//==============================================================================

static unsigned int dj_internal_schema_checks   = 0u;
static unsigned int dj_internal_schema_failures = 0u;

// D_TESTS_SCHEMA_CHECK
//   macro: one check: counts it, and prints its expression and line when it
// fails.
#define D_TESTS_SCHEMA_CHECK(expr)                                             \
    d_internal_schema_check((expr) ? 1 : 0,                                    \
                            #expr,                                             \
                            __LINE__)

// D_TESTS_SCHEMA_KNOWS
//   constant: 1 where a type's descriptor can be asked for by its name: C11's
// _Generic, or GCC's and Clang's test of two types.
#if ( (D_ENV_LANG_IS_C11_OR_HIGHER)  ||                                        \
      defined(D_ENV_COMPILER_GCC)    ||                                        \
      defined(D_ENV_COMPILER_CLANG) )
    #define D_TESTS_SCHEMA_KNOWS 1
#else
    #define D_TESTS_SCHEMA_KNOWS 0
#endif

// D_TESTS_SCHEMA_TYPE_IS
//   macro: checks a type's descriptor against a primitive's, or against 0
// where none can be known.
#define D_TESTS_SCHEMA_TYPE_IS(T, id)                                          \
    D_TESTS_SCHEMA_CHECK(D_OPTION_TYPE(T) ==                                   \
                         ((D_TESTS_SCHEMA_KNOWS != 0)                          \
                              ? D_TYPE_MAKE_PRIM(id)                           \
                              : (dj_type_info16)0))

// D_TESTS_SCHEMA_ALIGN_IS
//   macro: checks a type's alignment against where a member of it goes after
// one byte, in the struct named.
#define D_TESTS_SCHEMA_ALIGN_IS(T, probe)                                      \
    D_TESTS_SCHEMA_CHECK( (D_OPTION_ALIGN(T) ==                                \
                           (uint32_t)offsetof(struct probe,                    \
                                              value)) &&                       \
                          (D_OPTION_SIZE(T) == (uint32_t)sizeof(T)) )

// dj_tests_schema_after_int32, dj_tests_schema_after_double,
// dj_tests_schema_after_pointer, dj_tests_schema_after_ldouble
//   struct: a value after one byte.
struct dj_tests_schema_after_int32   { char lead; int32_t     value; };
struct dj_tests_schema_after_double  { char lead; double      value; };
struct dj_tests_schema_after_pointer { char lead; const char* value; };
struct dj_tests_schema_after_ldouble { char lead; long double value; };

// dj_tests_schema_three
//   struct: a type wider than its alignment.
struct dj_tests_schema_three { int32_t part[3]; };

// dj_tests_schema_name
//   enum: the schema's enumerators, D_OPTION_KEY_<name>, and one after them.
enum dj_tests_schema_name
{
    D_TESTS_SCHEMA(D_OPTION_SCHEMA_ENUM_ROW)
    D_TESTS_SCHEMA_NAME_END
};

// D_TESTS_SCHEMA_PAIR
//   x-macro: two rows of a schema, X(name, key, key's type, value's type,
// default, flags): a byte, then the widest real, whose alignment takes the
// most room; their keys are n and a hundred more.
#define D_TESTS_SCHEMA_PAIR(X, n)                                              \
    X(lead, (n), int, char, 'a', D_OPTION_FLAG_NONE)                           \
    X(wide, (n) + 100, int, long double, 0.25L, D_OPTION_FLAG_NONE)

// D_TESTS_SCHEMA_PAIRS
//   x-macro: twelve such pairs: 24 rows whose slots each need all their slack.
#define D_TESTS_SCHEMA_PAIRS(X)                                                \
    D_TESTS_SCHEMA_PAIR(X, 1)   D_TESTS_SCHEMA_PAIR(X, 2)                      \
    D_TESTS_SCHEMA_PAIR(X, 3)   D_TESTS_SCHEMA_PAIR(X, 4)                      \
    D_TESTS_SCHEMA_PAIR(X, 5)   D_TESTS_SCHEMA_PAIR(X, 6)                      \
    D_TESTS_SCHEMA_PAIR(X, 7)   D_TESTS_SCHEMA_PAIR(X, 8)                      \
    D_TESTS_SCHEMA_PAIR(X, 9)   D_TESTS_SCHEMA_PAIR(X, 10)                     \
    D_TESTS_SCHEMA_PAIR(X, 11)  D_TESTS_SCHEMA_PAIR(X, 12)

// dj_tests_schema_pairs
//   struct: storage for a set of the pairs.
D_OPTION_SET_DECLARE_SCHEMA(dj_tests_schema_pairs,
                            D_TESTS_SCHEMA_PAIRS);

// D_TESTS_SCHEMA_CLASH
//   x-macro: four rows of a schema, X(name, key, key's type, value's type,
// default, flags), of which a set refuses two: a key an earlier row has, and a
// key of another type than the first's.
#define D_TESTS_SCHEMA_CLASH(X)                                                \
    X(first, 1, int, int32_t, 10, D_OPTION_FLAG_NONE)                          \
    X(again, 1, int, int32_t, 20, D_OPTION_FLAG_NONE)                          \
    X(other, 2, double, int32_t, 30, D_OPTION_FLAG_NONE)                       \
    X(last, 3, int, int32_t, 40, D_OPTION_FLAG_NONE)

// dj_tests_schema_clash
//   struct: storage for a set of the clashing rows.
D_OPTION_SET_DECLARE_SCHEMA(dj_tests_schema_clash,
                            D_TESTS_SCHEMA_CLASH);

/**
 * @brief Counts one check, and reports it when it failed.
 *
 * @param[in] _ok    the check's outcome.
 * @param[in] _what  its expression.
 * @param[in] _line  its line.
 */
static
void
d_internal_schema_check(
    int         _ok,
    const char* _what,
    int         _line
)
{
    ++dj_internal_schema_checks;

    // report a failure
    if (_ok == 0)
    {
        ++dj_internal_schema_failures;
        printf("  FAIL line %d: %s\n",
               _line,
               _what);
    }

    return;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_schema_types
  D_OPTION_TYPE, D_OPTION_SIZE and D_OPTION_ALIGN.
  Tests the following:
  - each primitive's descriptor, by the type's name
  - an enumeration has its integer type's, a qualified type its own type's,
    and a pointer has none
  - a size is sizeof's, and an alignment is where the compiler puts the type
    after a byte
*/
static
void
d_tests_schema_types(void)
{
    // a constant expression, all of them
    static const dj_type_info16 constant[2] =
    {
        D_OPTION_TYPE(int), D_OPTION_TYPE(const char*)
    };

    D_TESTS_SCHEMA_TYPE_IS(_Bool, D_TYPE_PRIM_BOOL);
    D_TESTS_SCHEMA_TYPE_IS(char, D_TYPE_PRIM_CHAR);
    D_TESTS_SCHEMA_TYPE_IS(signed char, D_TYPE_PRIM_SCHAR);
    D_TESTS_SCHEMA_TYPE_IS(unsigned char, D_TYPE_PRIM_UCHAR);
    D_TESTS_SCHEMA_TYPE_IS(short, D_TYPE_PRIM_SHORT);
    D_TESTS_SCHEMA_TYPE_IS(unsigned short, D_TYPE_PRIM_USHORT);
    D_TESTS_SCHEMA_TYPE_IS(int, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_TYPE_IS(unsigned int, D_TYPE_PRIM_UINT);
    D_TESTS_SCHEMA_TYPE_IS(long, D_TYPE_PRIM_LONG);
    D_TESTS_SCHEMA_TYPE_IS(unsigned long, D_TYPE_PRIM_ULONG);
    D_TESTS_SCHEMA_TYPE_IS(long long, D_TYPE_PRIM_LLONG);
    D_TESTS_SCHEMA_TYPE_IS(unsigned long long, D_TYPE_PRIM_ULLONG);
    D_TESTS_SCHEMA_TYPE_IS(float, D_TYPE_PRIM_FLOAT);
    D_TESTS_SCHEMA_TYPE_IS(double, D_TYPE_PRIM_DOUBLE);
    D_TESTS_SCHEMA_TYPE_IS(long double, D_TYPE_PRIM_LDOUBLE);
    D_TESTS_SCHEMA_TYPE_IS(const double, D_TYPE_PRIM_DOUBLE);
    D_TESTS_SCHEMA_CHECK( (D_OPTION_TYPE(enum dj_tests_schema_key) ==
                           D_OPTION_TYPE(int)) ||
                          (D_OPTION_TYPE(enum dj_tests_schema_key) ==
                           D_OPTION_TYPE(unsigned int)) );
    D_TESTS_SCHEMA_CHECK( (constant[0] == D_OPTION_TYPE(int)) &&
                          (constant[1] == (dj_type_info16)0) );

    D_TESTS_SCHEMA_CHECK( (D_OPTION_ALIGN(char) == 1u) &&
                          (D_OPTION_SIZE(char) == 1u) );
    D_TESTS_SCHEMA_ALIGN_IS(int32_t, dj_tests_schema_after_int32);
    D_TESTS_SCHEMA_ALIGN_IS(double, dj_tests_schema_after_double);
    D_TESTS_SCHEMA_ALIGN_IS(const char*, dj_tests_schema_after_pointer);
    D_TESTS_SCHEMA_ALIGN_IS(long double, dj_tests_schema_after_ldouble);
    D_TESTS_SCHEMA_CHECK( (D_OPTION_ALIGN(struct dj_tests_schema_three) ==
                           D_OPTION_ALIGN(int32_t)) &&
                          (D_OPTION_SIZE(struct dj_tests_schema_three) ==
                           12u) );

    return;
}

/*
d_tests_schema_cells
  D_OPTION_CELL, D_OPTION_CELL_UNARY, D_OPTION_KEY, and at C11
D_OPTION_CELL_OF and D_OPTION_TYPE_OF.
  Tests the following:
  - a static table's cells: the key widened, the two types, the offset given,
    the width of the value's type, and no flag
  - a cell with no value: no type, no offset, no width, and its flag
  - at C11, a cell deduced from two expressions is the one the types' names
    give
*/
static
void
d_tests_schema_cells(void)
{
    const struct dj_option* const width = &dj_tests_schema_cells[0];
    const struct dj_option* const scale = &dj_tests_schema_cells[1];
    const struct dj_option* const shown = &dj_tests_schema_cells[2];

    D_TESTS_SCHEMA_CHECK(D_OPTION_KEY(D_TESTS_SCHEMA_KEY_AREA) == 60u);
    D_TESTS_SCHEMA_CHECK(sizeof(D_OPTION_KEY(1)) == sizeof(uint64_t));
    D_TESTS_SCHEMA_CHECK( (width->key == 10u)                            &&
                          (width->value_offset == 8u)                    &&
                          (width->value_size == 4u)                      &&
                          (width->value_type == D_OPTION_TYPE(int32_t))  &&
                          (width->key_type ==
                           D_OPTION_TYPE(enum dj_tests_schema_key))      &&
                          (width->flags == D_OPTION_FLAG_NONE)           &&
                          (d_option_is_valid(width)) );
    D_TESTS_SCHEMA_CHECK( (scale->value_offset == 16u)                     &&
                          (scale->value_size == (uint32_t)sizeof(double))  &&
                          (scale->value_type == D_OPTION_TYPE(double)) );
    D_TESTS_SCHEMA_CHECK( (shown->key == 50u)                       &&
                          (shown->value_offset == 0u)               &&
                          (shown->value_size == 0u)                 &&
                          (shown->value_type == (dj_type_info16)0)  &&
                          (shown->flags == D_OPTION_FLAG_UNARY)     &&
                          (d_option_is_valid(shown)) );

#if D_ENV_LANG_IS_C11_OR_HIGHER
    {
        const enum dj_tests_schema_key key   = D_TESTS_SCHEMA_KEY_SCALE;
        const double                   value = 2.0;
        const struct dj_option         cell  =
            D_OPTION_CELL_OF(D_TESTS_SCHEMA_KEY_SCALE,
                             key,
                             value,
                             16u);

        D_TESTS_SCHEMA_CHECK(memcmp(&cell,
                                    scale,
                                    sizeof(cell)) == 0);
        D_TESTS_SCHEMA_CHECK(D_OPTION_TYPE_OF(1.0f) == D_OPTION_TYPE(float));
    }
#endif  // D_ENV_LANG_IS_C11_OR_HIGHER

    return;
}

/*
d_tests_schema_tables
  D_OPTION_SCHEMA_COUNT, _ENUM_ROW, _NAME_ROW, _IS_UNARY and _VALUE_BYTES.
  Tests the following:
  - the count is the rows', a constant expression
  - an enumerator is its row's key, under its row's name
  - the names are in the rows' order
  - the flags column makes a row unary, beside any other flag
  - a set of rows that each need all their slack has room for every one, and
    never more than a byte short of an alignment too much for each
*/
static
void
d_tests_schema_tables(void)
{
    static const char* const names[D_OPTION_SCHEMA_COUNT(D_TESTS_SCHEMA)] =
    {
        D_TESTS_SCHEMA(D_OPTION_SCHEMA_NAME_ROW)
    };
    struct dj_tests_schema_pairs raw  = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set         set  = D_OPTION_SET_VIEW(raw);
    long double                  wide = 0.0L;

    D_TESTS_SCHEMA_CHECK(D_OPTION_SCHEMA_COUNT(D_TESTS_SCHEMA) ==
                         D_TESTS_SCHEMA_ROWS);
    D_TESTS_SCHEMA_CHECK( (D_OPTION_KEY_title == 40)    &&
                          (D_OPTION_KEY_visible == 50)  &&
                          (D_OPTION_KEY_mode == 70)     &&
                          (D_TESTS_SCHEMA_NAME_END == 71) );
    D_TESTS_SCHEMA_CHECK( (strcmp(names[0],
                                  "title") == 0)    &&
                          (strcmp(names[4],
                                  "visible") == 0)  &&
                          (strcmp(names[6],
                                  "mode") == 0) );
    D_TESTS_SCHEMA_CHECK( (!D_OPTION_SCHEMA_IS_UNARY(D_OPTION_FLAG_NONE))  &&
                          (D_OPTION_SCHEMA_IS_UNARY(D_OPTION_FLAG_UNARY))  &&
                          (D_OPTION_SCHEMA_IS_UNARY(
                               D_OPTION_FLAG_UNARY |
                               D_OPTION_FLAG_ASSIGNED))                    &&
                          (!D_OPTION_SCHEMA_IS_UNARY(
                               D_OPTION_FLAG_ASSIGNED)) );

    D_OPTION_SET_INIT_SCHEMA(&set,
                             D_TESTS_SCHEMA_PAIRS);
    D_TESTS_SCHEMA_CHECK( (d_option_set_size(&set) == 24u) &&
                          (D_OPTION_SCHEMA_COUNT(D_TESTS_SCHEMA_PAIRS) ==
                           24u) );
    D_TESTS_SCHEMA_CHECK( (d_option_result_status_of(
                               D_OPTION_GET(&set,
                                            112,
                                            wide)) ==
                           (int32_t)D_OPTION_STATUS_OK) &&
                          (wide == 0.25L) );
    D_TESTS_SCHEMA_CHECK(D_OPTION_SCHEMA_VALUE_BYTES(D_TESTS_SCHEMA_PAIRS) ==
                         (12u * (1u + D_OPTION_SIZE(long double) +
                                 (D_OPTION_ALIGN(long double) - 1u))));

    return;
}

/*
d_tests_schema_init
  D_OPTION_SET_DECLARE_SCHEMA and D_OPTION_SET_INIT_SCHEMA.
  Tests the following:
  - a set made from the schema has a cell for each row, in the rows' order,
    each with its row's types and width
  - it is pristine; a value written ends that, and made again, the set has its
    defaults and is pristine, and nothing it held besides
  - a row whose key an earlier one has, and one whose key has another type,
    are left out, and the rows after them are not
*/
static
void
d_tests_schema_init(void)
{
    static const uint64_t keys[D_TESTS_SCHEMA_ROWS] =
    {
        40u, 10u, 30u, 20u, 50u, 60u, 70u
    };
    struct dj_tests_schema_storage raw     = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set           set     = d_tests_schema_c_set(&raw);
    struct dj_tests_schema_clash   two     = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set           clash   = D_OPTION_SET_VIEW(two);
    int32_t                        width   = 0;
    uint32_t                       ordered = 0u;

    // each cell, against its row's key
    for (uint32_t i = 0u; i < d_option_set_size(&set); ++i)
    {
        ordered += (d_option_set_at_const(&set,
                                          i)->key == keys[i]) ? 1u : 0u;
    }

    D_TESTS_SCHEMA_CHECK( (d_option_set_size(&set) == D_TESTS_SCHEMA_ROWS) &&
                          (ordered == D_TESTS_SCHEMA_ROWS) );
    D_TESTS_SCHEMA_CHECK(d_option_set_is_valid(&set));
    D_TESTS_SCHEMA_CHECK( (d_option_set_at_const(&set,
                                                 3u)->value_type ==
                           D_OPTION_TYPE(double)) &&
                          (d_option_set_at_const(&set,
                                                 3u)->value_size == 8u) );
    D_TESTS_SCHEMA_CHECK(d_option_is_unary(d_option_set_at_const(&set,
                                                                 4u)));
    D_TESTS_SCHEMA_CHECK(d_option_set_is_pristine(&set));

    // a write, then the schema again
    width = 5;
    (void)D_OPTION_SET_VALUE(&set,
                             D_TESTS_SCHEMA_KEY_WIDTH,
                             width);
    D_TESTS_SCHEMA_CHECK(!d_option_set_is_pristine(&set));
    D_OPTION_SET_INIT_SCHEMA(&set,
                             D_TESTS_SCHEMA);
    D_TESTS_SCHEMA_CHECK( (d_option_set_is_pristine(&set))                  &&
                          (d_option_set_size(&set) == D_TESTS_SCHEMA_ROWS)  &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_WIDTH,
                                           width,
                                           0) == -800) );

    // rows a set refuses; a key's type is known only where it can be asked.
    // What the set held before goes
    (void)d_option_set_add_unary(&clash,
                                 9u,
                                 D_OPTION_TYPE(int));
    D_OPTION_SET_INIT_SCHEMA(&clash,
                             D_TESTS_SCHEMA_CLASH);
    D_TESTS_SCHEMA_CHECK(!d_option_set_contains(&clash,
                                                9u));
    D_TESTS_SCHEMA_CHECK(d_option_set_size(&clash) ==
                         ((D_TESTS_SCHEMA_KNOWS != 0) ? 2u : 3u));
    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET_OR(&clash,
                                           3,
                                           width,
                                           0) == 40) &&
                          (D_OPTION_GET_OR(&clash,
                                           1,
                                           width,
                                           0) != 0) );

    return;
}

/*
d_tests_schema_access
  D_OPTION_GET, D_OPTION_SET_VALUE and D_OPTION_GET_OR.
  Tests the following:
  - each default is read back through a lvalue of its type
  - a write is read back, and marks its cell
  - no such key, a key with no value, and a lvalue of another width each fail
    with their status, and leave the lvalue as it was
  - D_OPTION_GET_OR is the value, or for each of the three the fallback
*/
static
void
d_tests_schema_access(void)
{
    struct dj_tests_schema_storage raw   = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set           set   = d_tests_schema_c_set(&raw);
    const char*                    title = NULL;
    int32_t                        width = 0;
    unsigned char                  small = 0u;
    double                         scale = 0.0;
    uint64_t                       area  = 0u;
    enum dj_tests_schema_key       mode  = D_TESTS_SCHEMA_KEY_ABSENT;
    int32_t                        kept  = 77;

    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET(&set,
                                        D_TESTS_SCHEMA_KEY_TITLE,
                                        title).is_ok) &&
                          (title == dj_tests_schema_title) );
    (void)D_OPTION_GET(&set, D_TESTS_SCHEMA_KEY_WIDTH, width);
    (void)D_OPTION_GET(&set, D_TESTS_SCHEMA_KEY_SMALL, small);
    (void)D_OPTION_GET(&set, D_TESTS_SCHEMA_KEY_SCALE, scale);
    (void)D_OPTION_GET(&set, D_TESTS_SCHEMA_KEY_AREA, area);
    (void)D_OPTION_GET(&set, D_TESTS_SCHEMA_KEY_MODE, mode);
    D_TESTS_SCHEMA_CHECK( (width == -800)    &&
                          (small == 7u)      &&
                          (scale == 1.5)     &&
                          (area == 480000u)  &&
                          (mode == D_TESTS_SCHEMA_KEY_WIDTH) );

    // a write
    scale = 2.25;
    D_TESTS_SCHEMA_CHECK(D_OPTION_SET_VALUE(&set,
                                            D_TESTS_SCHEMA_KEY_SCALE,
                                            scale).is_ok);
    scale = 0.0;
    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET(&set,
                                        D_TESTS_SCHEMA_KEY_SCALE,
                                        scale).is_ok)       &&
                          (scale == 2.25)                   &&
                          (d_option_is_assigned(
                               d_option_set_at_const(&set,
                                                     3u)))  &&
                          (!d_option_is_assigned(
                               d_option_set_at_const(&set,
                                                     1u))) );

    // each failure, by its status
    D_TESTS_SCHEMA_CHECK( (d_option_result_status_of(
                               D_OPTION_GET(&set,
                                            D_TESTS_SCHEMA_KEY_ABSENT,
                                            kept)) ==
                           (int32_t)D_OPTION_STATUS_KEY_ABSENT)           &&
                          (d_option_result_status_of(
                               D_OPTION_GET(&set,
                                            D_TESTS_SCHEMA_KEY_VISIBLE,
                                            kept)) ==
                           (int32_t)D_OPTION_STATUS_NO_VALUE)             &&
                          (d_option_result_status_of(
                               D_OPTION_GET(&set,
                                            D_TESTS_SCHEMA_KEY_AREA,
                                            kept)) ==
                           (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH)  &&
                          (kept == 77) );
    D_TESTS_SCHEMA_CHECK( (d_option_result_status_of(
                               D_OPTION_SET_VALUE(&set,
                                                  D_TESTS_SCHEMA_KEY_AREA,
                                                  kept)) ==
                           (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH) &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_AREA,
                                           area,
                                           0u) == 480000u) );
    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_WIDTH,
                                           width,
                                           -1) == -800)  &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_ABSENT,
                                           width,
                                           -1) == -1)    &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_VISIBLE,
                                           width,
                                           -2) == -2)    &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_AREA,
                                           width,
                                           -3) == -3) );

    return;
}

/*
d_tests_schema_loop
  D_OPTION_SET_FOREACH.
  Tests the following:
  - every cell in its order, with its index
  - break leaves the loop at once, and continue goes to the next cell
  - one loop inside another, each with its own cell and index
  - an empty set, and no set, are no turns
*/
static
void
d_tests_schema_loop(void)
{
    struct dj_tests_schema_storage raw    = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set           set    = d_tests_schema_c_set(&raw);
    struct dj_tests_schema_storage room   = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set           empty  = D_OPTION_SET_VIEW(room);
    const struct dj_option_set*    none   = NULL;
    uint32_t                       turns  = 0u;
    uint32_t                       right  = 0u;
    uint64_t                       sum    = 0u;

    D_OPTION_SET_FOREACH(&set, cell, i)
    {
        ++turns;
        right += (cell == d_option_set_at_const(&set,
                                                i)) ? 1u : 0u;
    }

    D_TESTS_SCHEMA_CHECK( (turns == D_TESTS_SCHEMA_ROWS) &&
                          (right == D_TESTS_SCHEMA_ROWS) );

    // up to the third cell and no further, the second left out
    turns = 0u;
    D_OPTION_SET_FOREACH(&set, cell, i)
    {
        ++turns;

        // the second
        if (cell->key == 10u)
        {
            continue;
        }

        sum += cell->key;

        // the third
        if (i == 2u)
        {
            break;
        }
    }

    D_TESTS_SCHEMA_CHECK( (turns == 3u) &&
                          (sum == 70u) );

    // each cell against those before it
    turns = 0u;
    D_OPTION_SET_FOREACH(&set, outer, i)
    {
        D_OPTION_SET_FOREACH(&set, inner, j)
        {
            if (inner == outer)
            {
                break;
            }

            turns += (j < i) ? 1u : 100u;
        }
    }

    D_TESTS_SCHEMA_CHECK(turns == 21u);

    // nothing to walk
    turns = 0u;
    D_OPTION_SET_FOREACH(&empty, cell, i)
    {
        turns += (cell != NULL) ? (1u + i) : 1u;
    }

    D_OPTION_SET_FOREACH(none, cell, i)
    {
        turns += (cell != NULL) ? (1u + i) : 1u;
    }

    D_TESTS_SCHEMA_CHECK(turns == 0u);

    return;
}

/*
main
  Each test in turn; the exit status is 1 when any check failed.
*/
int
main(void)
{
    d_tests_schema_types();
    d_tests_schema_cells();
    d_tests_schema_tables();
    d_tests_schema_init();
    d_tests_schema_access();
    d_tests_schema_loop();
    printf("t_option_schema: %u checks, %u failed\n",
           dj_internal_schema_checks,
           dj_internal_schema_failures);

    return (dj_internal_schema_failures == 0u) ? 0 : 1;
}
