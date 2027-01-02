/*******************************************************************************
* djinterp [option]                                            option_schema.hpp
*
*   The C++ half of option's C face: what option.h's macros need to know of a
* type and cannot ask in C++, its descriptor and its alignment. With it, a C++
* file expands a schema table (option.h section 3) as a C file does, into the
* same set: D_OPTION_TYPE and D_OPTION_ALIGN read the two traits here, where C
* has _Generic and _Alignof.
*   A descriptor is the one C gives the type: a primitive its own, an
* enumeration its underlying type's, and 0, not known, to a pointer and to a
* type C does not have, such as wchar_t, which in C is another type's name.
*
* HOW TO USE
* ----------
*   Include option_schema.hpp in a C++ file that uses option.h's or
* option_set.h's macros, and use them as in C:
*
*     D_OPTION_SET_DECLARE_SCHEMA(window_storage, WINDOW_OPTIONS);
*     window_storage       raw = D_OPTION_SET_STORAGE_INIT;
*     struct dj_option_set set = D_OPTION_SET_VIEW(raw);
*     D_OPTION_SET_INIT_SCHEMA(&set, WINDOW_OPTIONS);
*
*   A program with a type of its own that C has too, another integer say,
* gives it a descriptor by specialising option_type_info.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/option/option_schema.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A TYPE'S DESCRIPTOR
    -------------------
    1.  option_type_info
2.  A TYPE'S ALIGNMENT
    ------------------
    1.  option_alignment
*/

#ifndef DJINTERP_OPTION_SCHEMA_HPP
#define DJINTERP_OPTION_SCHEMA_HPP 1

// djinterp
#include "../djinterp.hpp"              // framework root
#include "../../c/meta/type_info.h"     // dj_type_info16, D_TYPE_MAKE_PRIM
#include "../../c/option/option_set.h"  // the macros this header completes
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"              // uint32_t
#include "../../../re_std/cpp/type_traits/is_enum.hpp"          // is_enum
#include "../../../re_std/cpp/type_traits/remove_cv.hpp"        // remove_cv
#include "../../../re_std/cpp/type_traits/underlying_type.hpp"  // enum's type


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one, as option.h does.
#if RE_STD_HAS_INT64

NS_DJINTERP


//==============================================================================
// 1.  A TYPE'S DESCRIPTOR
//==============================================================================

NS_INTERNAL

    // option_primitive_info
    //   trait: a primitive's descriptor; 0, not known, for any other type.
    template<typename Type>
    struct option_primitive_info
    {
        // value
        //   constant: the descriptor.
        static const dj_type_info16 value = (dj_type_info16)0;
    };

    // D_INTERNAL_OPTION_PRIMITIVE_INFO
    //   macro (internal): option_primitive_info of one primitive, by its number
    // in type_info_common.h's table.
#define D_INTERNAL_OPTION_PRIMITIVE_INFO(Type_,                                \
                                         id_)                                  \
    template<>                                                                 \
    struct option_primitive_info<Type_>                                        \
    {                                                                          \
        static const dj_type_info16 value = D_TYPE_MAKE_PRIM(id_);             \
    }

    D_INTERNAL_OPTION_PRIMITIVE_INFO(bool,           D_TYPE_PRIM_BOOL);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(char,           D_TYPE_PRIM_CHAR);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(signed char,    D_TYPE_PRIM_SCHAR);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(unsigned char,  D_TYPE_PRIM_UCHAR);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(short,          D_TYPE_PRIM_SHORT);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(unsigned short, D_TYPE_PRIM_USHORT);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(int,            D_TYPE_PRIM_INT);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(unsigned int,   D_TYPE_PRIM_UINT);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(long,           D_TYPE_PRIM_LONG);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(unsigned long,  D_TYPE_PRIM_ULONG);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(float,          D_TYPE_PRIM_FLOAT);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(double,         D_TYPE_PRIM_DOUBLE);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(long double,    D_TYPE_PRIM_LDOUBLE);

    //   long long, where the build has it (an extension below C++11), with its
    // diagnostic bracketed
#if D_ENV_HAS_LONG_LONG
    D_LONG_LONG_DIAG_PUSH
    D_INTERNAL_OPTION_PRIMITIVE_INFO(long long, D_TYPE_PRIM_LLONG);
    D_INTERNAL_OPTION_PRIMITIVE_INFO(unsigned long long, D_TYPE_PRIM_ULLONG);
    D_LONG_LONG_DIAG_POP
#endif  // D_ENV_HAS_LONG_LONG

#undef D_INTERNAL_OPTION_PRIMITIVE_INFO

    // option_integer_of
    //   trait: the type whose descriptor a type has: itself.
    template<typename Type,
             bool     IsEnumeration>
    struct option_integer_of
    {
        // type
        //   type: the type itself.
        typedef Type type;
    };

#if RE_STD_HAS_UNDERLYING_TYPE
    // option_integer_of<Type, true>
    //   trait: an enumeration's: its underlying type, which is the integer
    // type C's compilers give the enumeration too.
    template<typename Type>
    struct option_integer_of<Type, true>
    {
        // type
        //   type: the enumeration's underlying type.
        typedef typename re_std::underlying_type<Type>::type type;
    };
#endif  // RE_STD_HAS_UNDERLYING_TYPE

NS_END  // internal

// 1.1
// option_type_info
//   trait: the descriptor D_OPTION_TYPE gives a type in C++, the one it gives
// in C: a primitive's, or an enumeration's underlying type's; 0, not known,
// for any other. `const` and `volatile` are no part of it, as in C.
template<typename Type>
struct option_type_info
{
    // value
    //   constant: the descriptor.
    static const dj_type_info16 value = internal::option_primitive_info<
        typename internal::option_integer_of<
            typename re_std::remove_cv<Type>::type,
            re_std::is_enum<Type>::value>::type>::value;
};


//==============================================================================
// 2.  A TYPE'S ALIGNMENT
//==============================================================================

NS_INTERNAL

    // option_alignment_probe
    //   struct: a type behind one byte, so that what the compiler puts between
    // the two is one byte short of the type's alignment.
    template<typename Type>
    struct option_alignment_probe
    {
        char lead;   // the byte before
        Type value;  // the type
    };

NS_END  // internal

// 2.1
// option_alignment
//   trait: the alignment D_OPTION_ALIGN gives a type in C++, its alignment as a
// member, which is what a slot in a set's value block needs.
template<typename Type>
struct option_alignment
{
    // value
    //   constant: the alignment, in bytes.
    static const uint32_t value =
        (uint32_t)(sizeof(internal::option_alignment_probe<
                              typename re_std::remove_cv<Type>::type>) -
                   sizeof(Type));
};

NS_END  // djinterp

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_OPTION_SCHEMA_HPP
