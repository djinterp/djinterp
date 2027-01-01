/*******************************************************************************
* djinterp [meta]                                  type_info_c_tests_constants.c
*
* The type_info_c suite, blocks "constants" and "setters": the 21 constants
* read against D_TYPE_PRIMITIVE_X and D_TYPE_COMPOUND_X, the tables they stand
* for, and the six setters.
*
*
* requires:  C17
* path:      /tests/djinterp/c/meta/type_info_c_tests_constants.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./type_info_c_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t


// dj_internal_type_constant
//   struct: a constant beside what the table it stands for says of it.
struct dj_internal_type_constant
{
    dj_type_info16 value;
    unsigned int   id;
    unsigned int   is_signed;
};

// D_INTERNAL_TYPE_PRIMITIVE_ROW
//   macro: a primitive's constant beside its row of D_TYPE_PRIMITIVE_X.
#define D_INTERNAL_TYPE_PRIMITIVE_ROW(name, id, type, size, is_signed)         \
    { D_TYPE_C_##name, id, is_signed },

// dj_internal_primitives
//   constant: the sixteen primitives' constants.
static const struct dj_internal_type_constant dj_internal_primitives[] =
{
    D_TYPE_PRIMITIVE_X(D_INTERNAL_TYPE_PRIMITIVE_ROW)
};

// dj_internal_compounds
//   constant: the five compound kinds' constants.
static const struct dj_internal_type_constant dj_internal_compounds[] =
{
    { D_TYPE_C_STRUCT, D_TYPE_STRUCT, 0u },
    { D_TYPE_C_UNION, D_TYPE_UNION, 0u },
    { D_TYPE_C_ENUM, D_TYPE_ENUM, 0u },
    { D_TYPE_C_FUNCTION, D_TYPE_FUNCTION, 0u },
    { D_TYPE_C_CUSTOM, D_TYPE_CUSTOM, 0u }
};

/*
d_tests_type_constants_primitive
  The primitives' constants.
  Tests the following:
  - there is one for each of the table's sixteen rows
  - each is a primitive, has its row's id, and is signed as its row says
*/
bool
d_tests_type_constants_primitive(void)
{
    bool ok = (D_ARRAY_COUNT(dj_internal_primitives) == D_TYPE_PRIM_COUNT);

    for (size_t i = 0; i < D_ARRAY_COUNT(dj_internal_primitives); ++i)
    {
        const struct dj_internal_type_constant* const row =
            &dj_internal_primitives[i];

        ok = D_TYPE_IS_PRIMITIVE(row->value) && ok;
        ok = (D_TYPE_GET_PRIM(row->value) == row->id) && ok;
        ok = ((D_TYPE_IS_SIGNED(row->value) != 0) ==
              (row->is_signed != 0u)) && ok;
        ok = (row->value == D_TYPE_MAKE_PRIM(row->id)) && ok;
    }

    return ok;
}

/*
d_tests_type_constants_compound
  The compound kinds' constants.
  Tests the following:
  - each has its kind's id, and is no primitive
*/
bool
d_tests_type_constants_compound(void)
{
    bool ok = true;

    for (size_t i = 0; i < D_ARRAY_COUNT(dj_internal_compounds); ++i)
    {
        const struct dj_internal_type_constant* const row =
            &dj_internal_compounds[i];

        ok = (!D_TYPE_IS_PRIMITIVE(row->value)) && ok;
        ok = (D_TYPE_GET_COMPOUND(row->value) == row->id) && ok;
        ok = (row->value == D_TYPE_MAKE_COMPOUND(row->id)) && ok;
    }

    return ok;
}

/*
d_tests_type_constants_distinct
  The constants against each other.
  Tests the following:
  - no two of the 21 have one value
*/
bool
d_tests_type_constants_distinct(void)
{
    const size_t   primitives = D_ARRAY_COUNT(dj_internal_primitives);
    const size_t   compounds  = D_ARRAY_COUNT(dj_internal_compounds);
    dj_type_info16 values[D_ARRAY_COUNT(dj_internal_primitives) +
                          D_ARRAY_COUNT(dj_internal_compounds)] = {0};
    bool           ok         = true;

    for (size_t i = 0; i < primitives; ++i)
    {
        values[i] = dj_internal_primitives[i].value;
    }

    for (size_t i = 0; i < compounds; ++i)
    {
        values[primitives + i] = dj_internal_compounds[i].value;
    }

    for (size_t i = 0; i < D_ARRAY_COUNT(values); ++i)
    {
        for (size_t j = i + 1u; j < D_ARRAY_COUNT(values); ++j)
        {
            ok = (values[i] != values[j]) && ok;
        }
    }

    return ok;
}

/*
d_tests_type_constants_expression
  The constants where the language asks for a constant expression.
  Tests the following:
  - a primitive's and a compound kind's in a static assertion
  - each as a case's label, all in one switch, which refuses two alike
*/
bool
d_tests_type_constants_expression(void)
{
    D_STATIC_ASSERT(D_TYPE_C_INT != D_TYPE_C_UINT,
                    "int and unsigned int have one constant");
    D_STATIC_ASSERT(D_TYPE_C_STRUCT != D_TYPE_C_UNION,
                    "a struct and a union have one constant");

    const dj_type_info16 asked = dj_internal_compounds[4].value;
    bool                 found = false;

    switch (asked)
    {
        case D_TYPE_C_VOID:
        case D_TYPE_C_BOOL:
        case D_TYPE_C_CHAR:
        case D_TYPE_C_SCHAR:
        case D_TYPE_C_UCHAR:
        case D_TYPE_C_SHORT:
        case D_TYPE_C_USHORT:
        case D_TYPE_C_INT:
        case D_TYPE_C_UINT:
        case D_TYPE_C_LONG:
        case D_TYPE_C_ULONG:
        case D_TYPE_C_LLONG:
        case D_TYPE_C_ULLONG:
        case D_TYPE_C_FLOAT:
        case D_TYPE_C_DOUBLE:
        case D_TYPE_C_LDOUBLE:
        case D_TYPE_C_STRUCT:
        case D_TYPE_C_UNION:
        case D_TYPE_C_ENUM:
        case D_TYPE_C_FUNCTION:
            found = false;
            break;

        case D_TYPE_C_CUSTOM:
            found = true;
            break;

        default:
            found = false;
            break;
    }

    return found;
}

/*
d_tests_type_setters_bits
  Each setter alone.
  Tests the following:
  - it sets its own bit, and leaves the rest of the descriptor as it was
  - set twice, the bit is set
*/
bool
d_tests_type_setters_bits(void)
{
    const dj_type_info_ex info = (dj_type_info_ex)D_TYPE_C_INT;
    bool                  ok   = true;

    ok = (D_TYPE_SET_RESTRICT(info) == (info | D_TYPE_RESTRICT_BIT)) && ok;
    ok = (D_TYPE_SET_ATOMIC(info) == (info | D_TYPE_ATOMIC_BIT)) && ok;
    ok = (D_TYPE_SET_STATIC(info) == (info | D_TYPE_STATIC_BIT)) && ok;
    ok = (D_TYPE_SET_EXTERN(info) == (info | D_TYPE_EXTERN_BIT)) && ok;
    ok = (D_TYPE_SET_INLINE(info) == (info | D_TYPE_INLINE_BIT)) && ok;
    ok = (D_TYPE_SET_NORETURN(info) == (info | D_TYPE_NORETURN_BIT)) && ok;
    ok = (D_TYPE_SET_STATIC(D_TYPE_SET_STATIC(info)) ==
          D_TYPE_SET_STATIC(info)) && ok;

    return ok;
}

/*
d_tests_type_setters_together
  The setters one over another.
  Tests the following:
  - the six set bits 24 to 29, and those alone
  - in the other order they give the same
*/
bool
d_tests_type_setters_together(void)
{
    const dj_type_info_ex info = (dj_type_info_ex)D_TYPE_C_FUNCTION;

    dj_type_info_ex up = D_TYPE_SET_RESTRICT(info);
    up = D_TYPE_SET_ATOMIC(up);
    up = D_TYPE_SET_STATIC(up);
    up = D_TYPE_SET_EXTERN(up);
    up = D_TYPE_SET_INLINE(up);
    up = D_TYPE_SET_NORETURN(up);

    dj_type_info_ex down = D_TYPE_SET_NORETURN(info);
    down = D_TYPE_SET_INLINE(down);
    down = D_TYPE_SET_EXTERN(down);
    down = D_TYPE_SET_STATIC(down);
    down = D_TYPE_SET_ATOMIC(down);
    down = D_TYPE_SET_RESTRICT(down);

    return ( (up == down) &&
             (up == (info | (dj_type_info_ex)0x3F000000u)) );
}
