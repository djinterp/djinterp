/*******************************************************************************
* djinterp [re_std]                                            make_unsigned.hpp
*
* make_unsigned trait header:
*   Yields the unsigned integral type corresponding to Type. Per
* [meta.trans.sign]:
*   - if Type is unsigned, Type is yielded (idempotent);
*   - if Type is signed, the corresponding unsigned type;
*   - if Type is an enumeration, char, wchar_t, char8_t, char16_t or
*     char32_t, the unsigned integer type of the same size, the one of
*     smallest rank;
*   - cv-qualifiers on the input are preserved on the output.
*
*     make_unsigned<int>::type           -> unsigned int
*     make_unsigned<unsigned int>::type  -> unsigned int  (idempotent)
*     make_unsigned<long>::type          -> unsigned long
*     make_unsigned<const int>::type     -> const unsigned int
*
*   PORTABILITY:
*   See make_signed, which this trait mirrors: bool and the floating-point
* types have no counterpart.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_unsigned and re_std::make_unsigned_t,
* part of re_std's <type_traits>.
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
* path:      /inc/re_std/cpp/type_traits/make_unsigned.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_UNSIGNED
    -------------
2.  MAKE_UNSIGNED_T (C++11+ alias)
    ------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_MAKE_UNSIGNED_HPP
#define RE_STD_TYPE_TRAITS_MAKE_UNSIGNED_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./integers_by_size.hpp"  // internal::unsigned_by_size


namespace re_std
{


//==============================================================================
// 1.  MAKE_UNSIGNED
//==============================================================================

namespace internal
{

    // make_unsigned_unqualified
    //   trait: maps the unqualified integral type. An enumeration and a
    // character type go by their size; for what has no counterpart there is no
    // type.
    template<typename Type>
    struct make_unsigned_unqualified
        : unsigned_by_size<Type, goes_by_size<Type>::value>
    {};

    // make_unsigned_unqualified<signed char>
    //   trait: maps signed char to unsigned char.
    template<>
    struct make_unsigned_unqualified<signed char>
    {
        // type
        //   type: unsigned char.
        typedef unsigned char type;
    };

    // make_unsigned_unqualified<short>
    //   trait: maps short to unsigned short.
    template<>
    struct make_unsigned_unqualified<short>
    {
        // type
        //   type: unsigned short.
        typedef unsigned short type;
    };

    // make_unsigned_unqualified<int>
    //   trait: maps int to unsigned int.
    template<>
    struct make_unsigned_unqualified<int>
    {
        // type
        //   type: unsigned int.
        typedef unsigned int type;
    };

    // make_unsigned_unqualified<long>
    //   trait: maps long to unsigned long.
    template<>
    struct make_unsigned_unqualified<long>
    {
        // type
        //   type: unsigned long.
        typedef unsigned long type;
    };

    // make_unsigned_unqualified<unsigned char>
    //   trait: unsigned char is unsigned already; it maps to itself.
    template<>
    struct make_unsigned_unqualified<unsigned char>
    {
        // type
        //   type: unsigned char.
        typedef unsigned char type;
    };

    // make_unsigned_unqualified<unsigned short>
    //   trait: unsigned short is unsigned already; it maps to itself.
    template<>
    struct make_unsigned_unqualified<unsigned short>
    {
        // type
        //   type: unsigned short.
        typedef unsigned short type;
    };

    // make_unsigned_unqualified<unsigned int>
    //   trait: unsigned int is unsigned already; it maps to itself.
    template<>
    struct make_unsigned_unqualified<unsigned int>
    {
        // type
        //   type: unsigned int.
        typedef unsigned int type;
    };

    // make_unsigned_unqualified<unsigned long>
    //   trait: unsigned long is unsigned already; it maps to itself.
    template<>
    struct make_unsigned_unqualified<unsigned long>
    {
        // type
        //   type: unsigned long.
        typedef unsigned long type;
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // make_unsigned_unqualified<long long>
    //   trait: maps long long to unsigned long long.
    template<>
    struct make_unsigned_unqualified<long long>
    {
        // type
        //   type: unsigned long long.
        typedef unsigned long long type;
    };

    // make_unsigned_unqualified<unsigned long long>
    //   trait: unsigned long long is unsigned already; it maps to itself.
    template<>
    struct make_unsigned_unqualified<unsigned long long>
    {
        // type
        //   type: unsigned long long.
        typedef unsigned long long type;
    };
#endif

    // make_unsigned_unqualified<char>
    //   trait: plain char maps to unsigned char.
    template<>
    struct make_unsigned_unqualified<char>
    {
        // type
        //   type: unsigned char.
        typedef unsigned char type;
    };

    #if defined(__SIZEOF_INT128__)
        // make_unsigned_unqualified<int128>
        //   trait: maps the compiler's signed integer of 128 bits.
        template<>
        struct make_unsigned_unqualified<int128>
        {
            // type
            //   type: uint128.
            typedef uint128 type;
        };

        // make_unsigned_unqualified<uint128>
        //   trait: maps the compiler's unsigned integer of 128 bits.
        template<>
        struct make_unsigned_unqualified<uint128>
        {
            // type
            //   type: uint128.
            typedef uint128 type;
        };
    #endif

}  // internal

// make_unsigned
//   trait: dispatches via cv-pattern specialization onto the internal
// mapping helper.
template<typename Type>
struct make_unsigned
{
    // type
    //   type: the unsigned counterpart of Type.
    typedef typename internal::make_unsigned_unqualified<Type>::type type;
};

// make_unsigned<const Type>
//   trait: make_unsigned for a const Type: its counterpart, const kept.
template<typename Type>
struct make_unsigned<const Type>
{
    // type
    //   type: the unsigned counterpart of Type, const.
    typedef const typename internal::make_unsigned_unqualified<Type>::type type;
};

// make_unsigned<volatile Type>
//   trait: make_unsigned for a volatile Type: its counterpart, volatile kept.
template<typename Type>
struct make_unsigned<volatile Type>
{
    // type
    //   type: the unsigned counterpart of Type, volatile.
    typedef volatile
        typename internal::make_unsigned_unqualified<Type>::type type;
};

// make_unsigned<const volatile Type>
//   trait: make_unsigned for a const volatile Type: its counterpart, const
// volatile kept.
template<typename Type>
struct make_unsigned<const volatile Type>
{
    // type
    //   type: the unsigned counterpart of Type, const volatile.
    typedef const volatile
        typename internal::make_unsigned_unqualified<Type>::type type;
};


//==============================================================================
// 2.  MAKE_UNSIGNED_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // make_unsigned_t
    //   alias: convenience alias for make_unsigned<Type>::type.
    template<typename Type>
    using make_unsigned_t = typename make_unsigned<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_MAKE_UNSIGNED_HPP
