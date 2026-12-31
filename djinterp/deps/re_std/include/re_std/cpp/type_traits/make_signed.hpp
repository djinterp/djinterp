/*******************************************************************************
* re_std [type_traits]                                           make_signed.hpp
*
* make_signed trait header:
*   Yields the signed integral type corresponding to Type. Per
* [meta.trans.sign]:
*   - if Type is a signed integer, Type is yielded;
*   - if Type is an unsigned integer, the corresponding signed type;
*   - if Type is char or bool, the corresponding signed integer type
*     of the same size;
*   - cv-qualifiers on the input are preserved on the output.
*
*     make_signed<unsigned int>::type     -> int
*     make_signed<int>::type              -> int            (idempotent)
*     make_signed<char>::type             -> signed char
*     make_signed<unsigned long>::type    -> long
*     make_signed<const unsigned int>::type -> const int
*
*   PORTABILITY:
*   Implementation maps the standard unsigned integers to their signed
* counterparts via internal explicit specializations. Floating-point
* types and bool are not handled (per the standard, applying make_signed
* to them is ill-formed; this implementation simply provides no `type`
* member in those cases, causing a substitution failure suitable for
* SFINAE).
*   Enumeration types are not handled here. The standard requires
* yielding the underlying integer type's signed counterpart; that path
* depends on the `__underlying_type` intrinsic (see underlying_type.hpp)
* and is left to a future refinement.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_signed and re_std::make_signed_t, part
* of re_std's <type_traits>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/type_traits/make_signed.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_SIGNED
    -----------
2.  MAKE_SIGNED_T (C++11+ alias)
    ----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_MAKE_SIGNED_HPP
#define RE_STD_TYPE_TRAITS_MAKE_SIGNED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  MAKE_SIGNED
//==============================================================================

namespace internal
{

    // make_signed_unqualified
    //   trait: maps the unqualified integral type. No primary template
    // body, so non-integrals trigger SFINAE.
    template<typename Type>
    struct make_signed_unqualified;

    // make_signed_unqualified<signed char>
    //   trait: signed char is signed already; it maps to itself.
    template<>
    struct make_signed_unqualified<signed char>
    {
        // type
        //   type: signed char.
        typedef signed char type;
    };

    // make_signed_unqualified<short>
    //   trait: short is signed already; it maps to itself.
    template<>
    struct make_signed_unqualified<short>
    {
        // type
        //   type: short.
        typedef short type;
    };

    // make_signed_unqualified<int>
    //   trait: int is signed already; it maps to itself.
    template<>
    struct make_signed_unqualified<int>
    {
        // type
        //   type: int.
        typedef int type;
    };

    // make_signed_unqualified<long>
    //   trait: long is signed already; it maps to itself.
    template<>
    struct make_signed_unqualified<long>
    {
        // type
        //   type: long.
        typedef long type;
    };

    // make_signed_unqualified<unsigned char>
    //   trait: maps unsigned char to signed char, dropping the unsigned.
    template<>
    struct make_signed_unqualified<unsigned char>
    {
        // type
        //   type: signed char.
        typedef signed char type;
    };

    // make_signed_unqualified<unsigned short>
    //   trait: maps unsigned short to short, dropping the unsigned.
    template<>
    struct make_signed_unqualified<unsigned short>
    {
        // type
        //   type: short.
        typedef short type;
    };

    // make_signed_unqualified<unsigned int>
    //   trait: maps unsigned int to int, dropping the unsigned.
    template<>
    struct make_signed_unqualified<unsigned int>
    {
        // type
        //   type: int.
        typedef int type;
    };

    // make_signed_unqualified<unsigned long>
    //   trait: maps unsigned long to long, dropping the unsigned.
    template<>
    struct make_signed_unqualified<unsigned long>
    {
        // type
        //   type: long.
        typedef long type;
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // make_signed_unqualified<long long>
    //   trait: long long is signed already; it maps to itself.
    template<>
    struct make_signed_unqualified<long long>
    {
        // type
        //   type: long long.
        typedef long long type;
    };

    // make_signed_unqualified<unsigned long long>
    //   trait: maps unsigned long long to long long, dropping the unsigned.
    template<>
    struct make_signed_unqualified<unsigned long long>
    {
        // type
        //   type: long long.
        typedef long long type;
    };
#endif

    // make_signed_unqualified<char>
    //   trait: plain char's signedness is implementation-defined; it maps to
    // signed char.
    template<>
    struct make_signed_unqualified<char>
    {
        // type
        //   type: signed char.
        typedef signed char type;
    };

}  // internal

// make_signed
//   trait: dispatches by stripping cv on the input, mapping via the
// internal helper, and re-applying cv. The four cv-flavors are handled
// by explicit specialization on the trait itself rather than by a
// remove_cv / add_cv composition (cleaner SFINAE, and avoids depending
// on add_cv's full machinery).
template<typename Type>
struct make_signed
{
    // type
    //   type: the signed counterpart of Type.
    typedef typename internal::make_signed_unqualified<Type>::type type;
};

// make_signed<const Type>
//   trait: make_signed for a const Type: its counterpart, const kept.
template<typename Type>
struct make_signed<const Type>
{
    // type
    //   type: the signed counterpart of Type, const.
    typedef const typename internal::make_signed_unqualified<Type>::type type;
};

// make_signed<volatile Type>
//   trait: make_signed for a volatile Type: its counterpart, volatile kept.
template<typename Type>
struct make_signed<volatile Type>
{
    // type
    //   type: the signed counterpart of Type, volatile.
    typedef volatile typename internal::make_signed_unqualified<Type>::type type;
};

// make_signed<const volatile Type>
//   trait: make_signed for a const volatile Type: its counterpart, const
// volatile kept.
template<typename Type>
struct make_signed<const volatile Type>
{
    // type
    //   type: the signed counterpart of Type, const volatile.
    typedef const volatile
        typename internal::make_signed_unqualified<Type>::type type;
};


//==============================================================================
// 2.  MAKE_SIGNED_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // make_signed_t
    //   alias: convenience alias for make_signed<Type>::type.
    template<typename Type>
    using make_signed_t = typename make_signed<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_MAKE_SIGNED_HPP
