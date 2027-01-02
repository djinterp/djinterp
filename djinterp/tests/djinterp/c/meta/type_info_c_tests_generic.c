/*******************************************************************************
* djinterp [meta]                                    type_info_c_tests_generic.c
*
* The type_info_c suite, block "generic": D_TYPE_OF_EXPR and D_TYPE_OF_TYPE,
* which C11's _Generic gives.
*
*
* requires:  C17
* path:      /tests/djinterp/c/meta/type_info_c_tests_generic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./type_info_c_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL


/*
d_tests_type_generic_expression
  D_TYPE_OF_EXPR.
  Tests the following:
  - an object of each listed type gives that type's constant
  - an expression gives its own type's: two chars add up to an int
*/
bool
d_tests_type_generic_expression(void)
{
    const _Bool              a_bool     = false;
    const char               a_char     = 'a';
    const signed char        a_schar    = -1;
    const unsigned char      a_uchar    = 1u;
    const short              a_short    = -2;
    const unsigned short     a_ushort   = 2u;
    const int                an_int     = -3;
    const unsigned int       a_uint     = 3u;
    const long               a_long     = -4L;
    const unsigned long      a_ulong    = 4uL;
    const long long          an_llong   = -5LL;
    const unsigned long long a_ullong   = 5uLL;
    const float              a_float    = 0.5f;
    const double             a_double   = 0.25;
    const long double        an_ldouble = 0.125L;
    bool                     ok         = true;

    ok = (D_TYPE_OF_EXPR(a_bool) == D_TYPE_C_BOOL) && ok;
    ok = (D_TYPE_OF_EXPR(a_char) == D_TYPE_C_CHAR) && ok;
    ok = (D_TYPE_OF_EXPR(a_schar) == D_TYPE_C_SCHAR) && ok;
    ok = (D_TYPE_OF_EXPR(a_uchar) == D_TYPE_C_UCHAR) && ok;
    ok = (D_TYPE_OF_EXPR(a_short) == D_TYPE_C_SHORT) && ok;
    ok = (D_TYPE_OF_EXPR(a_ushort) == D_TYPE_C_USHORT) && ok;
    ok = (D_TYPE_OF_EXPR(an_int) == D_TYPE_C_INT) && ok;
    ok = (D_TYPE_OF_EXPR(a_uint) == D_TYPE_C_UINT) && ok;
    ok = (D_TYPE_OF_EXPR(a_long) == D_TYPE_C_LONG) && ok;
    ok = (D_TYPE_OF_EXPR(a_ulong) == D_TYPE_C_ULONG) && ok;
    ok = (D_TYPE_OF_EXPR(an_llong) == D_TYPE_C_LLONG) && ok;
    ok = (D_TYPE_OF_EXPR(a_ullong) == D_TYPE_C_ULLONG) && ok;
    ok = (D_TYPE_OF_EXPR(a_float) == D_TYPE_C_FLOAT) && ok;
    ok = (D_TYPE_OF_EXPR(a_double) == D_TYPE_C_DOUBLE) && ok;
    ok = (D_TYPE_OF_EXPR(an_ldouble) == D_TYPE_C_LDOUBLE) && ok;
    ok = (D_TYPE_OF_EXPR(a_char + a_char) == D_TYPE_C_INT) && ok;

    return ok;
}

/*
d_tests_type_generic_name
  D_TYPE_OF_TYPE.
  Tests the following:
  - each listed type's name gives its constant
*/
bool
d_tests_type_generic_name(void)
{
    bool ok = true;

    ok = (D_TYPE_OF_TYPE(_Bool) == D_TYPE_C_BOOL) && ok;
    ok = (D_TYPE_OF_TYPE(char) == D_TYPE_C_CHAR) && ok;
    ok = (D_TYPE_OF_TYPE(signed char) == D_TYPE_C_SCHAR) && ok;
    ok = (D_TYPE_OF_TYPE(unsigned char) == D_TYPE_C_UCHAR) && ok;
    ok = (D_TYPE_OF_TYPE(short) == D_TYPE_C_SHORT) && ok;
    ok = (D_TYPE_OF_TYPE(unsigned short) == D_TYPE_C_USHORT) && ok;
    ok = (D_TYPE_OF_TYPE(int) == D_TYPE_C_INT) && ok;
    ok = (D_TYPE_OF_TYPE(unsigned int) == D_TYPE_C_UINT) && ok;
    ok = (D_TYPE_OF_TYPE(long) == D_TYPE_C_LONG) && ok;
    ok = (D_TYPE_OF_TYPE(unsigned long) == D_TYPE_C_ULONG) && ok;
    ok = (D_TYPE_OF_TYPE(long long) == D_TYPE_C_LLONG) && ok;
    ok = (D_TYPE_OF_TYPE(unsigned long long) == D_TYPE_C_ULLONG) && ok;
    ok = (D_TYPE_OF_TYPE(float) == D_TYPE_C_FLOAT) && ok;
    ok = (D_TYPE_OF_TYPE(double) == D_TYPE_C_DOUBLE) && ok;
    ok = (D_TYPE_OF_TYPE(long double) == D_TYPE_C_LDOUBLE) && ok;

    return ok;
}

/*
d_tests_type_generic_unlisted
  Types with no constant of their own.
  Tests the following:
  - a pointer, and a struct, give 0
*/
bool
d_tests_type_generic_unlisted(void)
{
    const struct dj_test_case_spec row  = {0};
    const int* const               none = NULL;

    return ( (D_TYPE_OF_EXPR(none) == 0u) &&
             (D_TYPE_OF_EXPR(row) == 0u) );
}

/*
d_tests_type_generic_constant
  What _Generic gives where the language asks for a constant expression.
  Tests the following:
  - in a static assertion
  - as a case's label
*/
bool
d_tests_type_generic_constant(void)
{
    D_STATIC_ASSERT(D_TYPE_OF_TYPE(long) == D_TYPE_C_LONG,
                    "long's name does not give long's constant");

    const dj_type_info16 asked = D_TYPE_C_DOUBLE;
    bool                 found = false;

    switch (asked)
    {
        case D_TYPE_OF_TYPE(double):
            found = true;
            break;

        default:
            break;
    }

    return found;
}
