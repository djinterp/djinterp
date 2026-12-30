/*******************************************************************************
* djinterp [option]                                          t_option_schema.cpp
*
*   option's C face in C++ (cpp/option/option_schema.hpp), at every level from
* C++98: one schema, expanded here and by a C unit, gives the same set, cell
* for cell and byte for byte; a static table's cells are C's too; a type's
* descriptor and alignment are those C gives it; and the macros read, write
* and walk as they do in C.
*   A standalone program: it prints a line per failed check, ends with "N
* checks, M failed", and exits 0 only when nothing failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/cpp/option/t_option_schema.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <cstdio>   // std::printf
#include <cstring>  // std::memcmp, std::strcmp
// djinterp
#include "../../../../inc/djinterp/cpp/option/option_schema.hpp"  // under test
#include "../../../djinterp/c/option/option_schema_table.h"       // the schema

#if RE_STD_HAS_INT64


// D_TESTS_SCHEMA_CHECK
//   macro: one check: counts it, and prints its expression and line when it
// fails.
#define D_TESTS_SCHEMA_CHECK(expr)                                             \
    d_internal_schema_check(((expr) ? true : false),                           \
                            #expr,                                             \
                            __LINE__)

// D_TESTS_SCHEMA_TYPE_IS
//   macro: checks a type's descriptor against a primitive's.
#define D_TESTS_SCHEMA_TYPE_IS(T, id)                                          \
    D_TESTS_SCHEMA_CHECK(D_OPTION_TYPE(T) == D_TYPE_MAKE_PRIM(id))

namespace
{

unsigned int dj_internal_schema_checks   = 0u;
unsigned int dj_internal_schema_failures = 0u;

// dj_tests_schema_signed
//   enum: an enumeration with a constant below 0, so its integer type is
// signed.
enum dj_tests_schema_signed
{
    D_TESTS_SCHEMA_BELOW = -1,
    D_TESTS_SCHEMA_ABOVE = 1
};

// DTestsSchemaOwn
//   struct: a type of the program's own, to which it gives a descriptor,
// wider than its alignment.
struct DTestsSchemaOwn
{
    int held[3];
};

/**
 * @brief Counts one check, and reports it when it failed.
 *
 * @param[in] _ok    the check's outcome.
 * @param[in] _what  its expression.
 * @param[in] _line  its line.
 */
void
d_internal_schema_check(
    bool        _ok,
    const char* _what,
    int         _line
)
{
    ++dj_internal_schema_checks;

    // report a failure
    if (!_ok)
    {
        ++dj_internal_schema_failures;
        std::printf("  FAIL line %d: %s\n",
                    _line,
                    _what);
    }

    return;
}

}   // namespace

NS_DJINTERP

    // option_type_info<DTestsSchemaOwn>
    //   trait: the program's own descriptor for its own type.
    template<>
    struct option_type_info<DTestsSchemaOwn>
    {
        // value
        //   constant: the descriptor.
        static const dj_type_info16 value = (dj_type_info16)0x1234;
    };

NS_END  // djinterp

namespace
{

/*
d_tests_schema_types
  option_type_info and option_alignment, by D_OPTION_TYPE and D_OPTION_ALIGN.
  Tests the following:
  - each primitive's descriptor, a qualified one's with it
  - an enumeration's is its underlying type's; a pointer and wchar_t have none
  - a program's own specialisation is the one read
  - an alignment is a member's, and both are constant expressions
*/
void
d_tests_schema_types()
{
    static const dj_type_info16 constant[D_OPTION_ALIGN(char)] =
    {
        D_OPTION_TYPE(int)
    };

    D_TESTS_SCHEMA_TYPE_IS(bool, D_TYPE_PRIM_BOOL);
    D_TESTS_SCHEMA_TYPE_IS(char, D_TYPE_PRIM_CHAR);
    D_TESTS_SCHEMA_TYPE_IS(signed char, D_TYPE_PRIM_SCHAR);
    D_TESTS_SCHEMA_TYPE_IS(unsigned char, D_TYPE_PRIM_UCHAR);
    D_TESTS_SCHEMA_TYPE_IS(short, D_TYPE_PRIM_SHORT);
    D_TESTS_SCHEMA_TYPE_IS(unsigned short, D_TYPE_PRIM_USHORT);
    D_TESTS_SCHEMA_TYPE_IS(int, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_TYPE_IS(unsigned int, D_TYPE_PRIM_UINT);
    D_TESTS_SCHEMA_TYPE_IS(long, D_TYPE_PRIM_LONG);
    D_TESTS_SCHEMA_TYPE_IS(unsigned long, D_TYPE_PRIM_ULONG);
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_TESTS_SCHEMA_TYPE_IS(long long, D_TYPE_PRIM_LLONG);
    D_TESTS_SCHEMA_TYPE_IS(unsigned long long, D_TYPE_PRIM_ULLONG);
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_TESTS_SCHEMA_TYPE_IS(float, D_TYPE_PRIM_FLOAT);
    D_TESTS_SCHEMA_TYPE_IS(double, D_TYPE_PRIM_DOUBLE);
    D_TESTS_SCHEMA_TYPE_IS(long double, D_TYPE_PRIM_LDOUBLE);
    D_TESTS_SCHEMA_TYPE_IS(const int, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_TYPE_IS(volatile int, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_TYPE_IS(const volatile int, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_TYPE_IS(dj_tests_schema_signed, D_TYPE_PRIM_INT);
    D_TESTS_SCHEMA_CHECK( (D_OPTION_TYPE(const char*) == 0)  &&
                          (D_OPTION_TYPE(void*) == 0)        &&
                          (D_OPTION_TYPE(wchar_t) == 0) );
    D_TESTS_SCHEMA_CHECK(D_OPTION_TYPE(DTestsSchemaOwn) == 0x1234);
    D_TESTS_SCHEMA_CHECK( (sizeof(constant) == sizeof(dj_type_info16)) &&
                          (constant[0] == D_OPTION_TYPE(int)) );
    D_TESTS_SCHEMA_CHECK( (D_OPTION_ALIGN(char) == 1u)                    &&
                          (D_OPTION_ALIGN(short) == sizeof(short))        &&
                          (D_OPTION_ALIGN(int32_t) == 4u)                 &&
                          (D_OPTION_ALIGN(const int32_t) == 4u)           &&
                          (D_OPTION_ALIGN(const char*) == sizeof(char*))  &&
                          (D_OPTION_ALIGN(DTestsSchemaOwn) ==
                           D_OPTION_ALIGN(int)) );

    return;
}

/*
d_tests_schema_same
  One schema in both languages.
  Tests the following:
  - the set made here and the one C made: the same cells, their types among
    them, and the same values, so they are equal and take as many bytes
  - a static table's cells are C's, each
*/
void
d_tests_schema_same()
{
    static const struct dj_option cells[D_TESTS_SCHEMA_CELLS] =
    {
        D_OPTION_CELL(D_TESTS_SCHEMA_KEY_WIDTH,
                      enum dj_tests_schema_key,
                      int32_t,
                      8u),
        D_OPTION_CELL(D_TESTS_SCHEMA_KEY_SCALE,
                      enum dj_tests_schema_key,
                      double,
                      16u),
        D_OPTION_CELL_UNARY(D_TESTS_SCHEMA_KEY_VISIBLE,
                            enum dj_tests_schema_key)
    };
    dj_tests_schema_storage here   = D_OPTION_SET_STORAGE_INIT;
    dj_tests_schema_storage there  = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set    ours   = D_OPTION_SET_VIEW(here);
    struct dj_option_set    theirs = d_tests_schema_c_set(&there);

    D_OPTION_SET_INIT_SCHEMA(&ours,
                             D_TESTS_SCHEMA);
    D_TESTS_SCHEMA_CHECK( (ours.count == D_TESTS_SCHEMA_ROWS)  &&
                          (theirs.count == ours.count)         &&
                          (theirs.value_used == ours.value_used) );
    D_TESTS_SCHEMA_CHECK(std::memcmp(ours.options,
                                     theirs.options,
                                     sizeof(cells[0]) * ours.count) == 0);
    D_TESTS_SCHEMA_CHECK(d_option_set_equal(&ours,
                                            &theirs,
                                            NULL,
                                            NULL,
                                            NULL));
    D_TESTS_SCHEMA_CHECK(std::memcmp(cells,
                                     dj_tests_schema_cells,
                                     sizeof(cells)) == 0);

    return;
}

/*
d_tests_schema_macros
  The macros' reading, writing and walking.
  Tests the following:
  - D_OPTION_GET, D_OPTION_SET_VALUE and D_OPTION_GET_OR through a lvalue of
    the value's type, and the fallback for a key no row has
  - a name table and a count from the schema
  - D_OPTION_SET_FOREACH walks in order, and break leaves it
*/
void
d_tests_schema_macros()
{
    static const char* const names[D_OPTION_SCHEMA_COUNT(D_TESTS_SCHEMA)] =
    {
        D_TESTS_SCHEMA(D_OPTION_SCHEMA_NAME_ROW)
    };
    dj_tests_schema_storage raw   = D_OPTION_SET_STORAGE_INIT;
    struct dj_option_set    set   = D_OPTION_SET_VIEW(raw);
    double                  scale = 0.0;
    int32_t                 width = 0;
    unsigned int            turns = 0u;

    D_OPTION_SET_INIT_SCHEMA(&set,
                             D_TESTS_SCHEMA);
    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET(&set,
                                        D_TESTS_SCHEMA_KEY_SCALE,
                                        scale).is_ok) &&
                          (scale == 1.5) );
    width = 12;
    D_TESTS_SCHEMA_CHECK(D_OPTION_SET_VALUE(&set,
                                            D_TESTS_SCHEMA_KEY_WIDTH,
                                            width).is_ok);
    width = 0;
    D_TESTS_SCHEMA_CHECK( (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_WIDTH,
                                           width,
                                           -1) == 12) &&
                          (D_OPTION_GET_OR(&set,
                                           D_TESTS_SCHEMA_KEY_ABSENT,
                                           width,
                                           -1) == -1) );
    D_TESTS_SCHEMA_CHECK( (std::strcmp(names[0],
                                       "title") == 0) &&
                          (std::strcmp(names[6],
                                       "mode") == 0) );

    // as far as the third cell
    D_OPTION_SET_FOREACH(&set, cell, i)
    {
        ++turns;

        if ( (cell->key == 30u) &&
             (i == 2u) )
        {
            break;
        }
    }

    D_TESTS_SCHEMA_CHECK(turns == 3u);

    return;
}

}   // namespace

/*
main
  Each test in turn; the exit status is 1 when any check failed.
*/
int
main()
{
    d_tests_schema_types();
    d_tests_schema_same();
    d_tests_schema_macros();
    std::printf("t_option_schema: %u checks, %u failed\n",
                dj_internal_schema_checks,
                dj_internal_schema_failures);

    return (dj_internal_schema_failures == 0u) ? 0 : 1;
}

#else

/*
main
  This build has no 64-bit integer, so it has no option module to test.
*/
int
main()
{
    std::printf("t_option_schema: no 64-bit integer, 0 checks, 0 failed\n");

    return 0;
}


#endif  // RE_STD_HAS_INT64
