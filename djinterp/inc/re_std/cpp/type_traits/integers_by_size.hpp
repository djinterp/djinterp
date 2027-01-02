/*******************************************************************************
* djinterp [re_std]                                         integers_by_size.hpp
*
* Integers by their size:
*   make_signed and make_unsigned map an enumeration and a character type to
* the integer type of the same size, the one of smallest rank. This header has
* the two maps, and the names of the compiler's 128-bit integers, where it has
* them: they are integer types like any other to re_std's traits.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <type_traits> instead, or
* make_signed.hpp, make_unsigned.hpp or is_integral.hpp.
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
* path:      /inc/re_std/cpp/type_traits/integers_by_size.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_INTEGERS_BY_SIZE_HPP
#define RE_STD_TYPE_TRAITS_INTEGERS_BY_SIZE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"   // RE_STD_* configuration
#include "./conditional.hpp"  // conditional
#include "./is_enum.hpp"      // is_enum
#include "./true_type.hpp"    // true_type


namespace re_std
{

namespace internal
{

    #if defined(__SIZEOF_INT128__)
        // int128
        //   type: the compiler's signed integer of 128 bits.
        __extension__ typedef __int128 int128;

        // uint128
        //   type: the unsigned one.
        __extension__ typedef unsigned __int128 uint128;
    #endif

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // widest_signed
        //   type: the standard's widest signed integer at this level.
        typedef long long widest_signed;

        // widest_unsigned
        //   type: the unsigned one.
        typedef unsigned long long widest_unsigned;
    #else
        // widest_signed
        //   type: the standard's widest signed integer at this level.
        typedef long widest_signed;

        // widest_unsigned
        //   type: the unsigned one.
        typedef unsigned long widest_unsigned;
    #endif

    // widest_of_size
    //   trait: of the two widest integers, the standard's and the compiler's
    // of 128 bits, the one of Size bytes; the standard's for any other Size.
    template<std::size_t Size,
             bool        IsSigned>
    struct widest_of_size
    {
        // type
        //   type: widest_signed or widest_unsigned.
        typedef typename conditional<
            IsSigned,
            widest_signed,
            widest_unsigned>::type type;
    };

    #if defined(__SIZEOF_INT128__)
        // widest_of_size<16, IsSigned>
        //   trait: the compiler's integers of 128 bits.
        template<bool IsSigned>
        struct widest_of_size<16, IsSigned>
        {
            // type
            //   type: int128 or uint128.
            typedef typename conditional<IsSigned, int128, uint128>::type type;
        };
    #endif

    // signed_of_size
    //   trait: the signed integer type of Size bytes, the one of smallest rank.
    template<std::size_t Size>
    struct signed_of_size
    {
        // type
        //   type: signed char, short, int, long or a wider one.
        typedef typename conditional<
            (Size == sizeof(signed char)),
            signed char,
            typename conditional<
                (Size == sizeof(short)),
                short,
                typename conditional<
                    (Size == sizeof(int)),
                    int,
                    typename conditional<
                        (Size == sizeof(long)),
                        long,
                        typename widest_of_size<Size, true>::type
                        >::type>::type>::type>::type type;
    };

    // unsigned_of_size
    //   trait: the unsigned integer type of Size bytes, the one of smallest
    // rank.
    template<std::size_t Size>
    struct unsigned_of_size
    {
        // type
        //   type: unsigned char, short, int, long or a wider one.
        typedef typename conditional<
            (Size == sizeof(unsigned char)),
            unsigned char,
            typename conditional<
                (Size == sizeof(unsigned short)),
                unsigned short,
                typename conditional<
                    (Size == sizeof(unsigned int)),
                    unsigned int,
                    typename conditional<
                        (Size == sizeof(unsigned long)),
                        unsigned long,
                        typename widest_of_size<Size, false>::type
                        >::type>::type>::type>::type type;
    };

    // goes_by_size
    //   trait: whether make_signed and make_unsigned go by a type's size: an
    // enumeration, or a character type that is neither signed nor unsigned.
    template<typename Type>
    struct goes_by_size
        : is_enum<Type>
    {};

    // goes_by_size<wchar_t>
    //   trait: wchar_t goes by its size.
    template<>
    struct goes_by_size<wchar_t> : true_type {};

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // goes_by_size<char16_t>
        //   trait: char16_t goes by its size.
        template<>
        struct goes_by_size<char16_t> : true_type {};

        // goes_by_size<char32_t>
        //   trait: char32_t goes by its size.
        template<>
        struct goes_by_size<char32_t> : true_type {};
    #endif

    #if defined(__cpp_char8_t)
        // goes_by_size<char8_t>
        //   trait: char8_t goes by its size.
        template<>
        struct goes_by_size<char8_t> : true_type {};
    #endif

    // signed_by_size
    //   trait: no type, for what does not go by its size.
    template<typename Type,
             bool     GoesBySize>
    struct signed_by_size
    {};

    // signed_by_size<Type, true>
    //   trait: the signed integer of Type's size.
    template<typename Type>
    struct signed_by_size<Type, true>
        : signed_of_size<sizeof(Type)>
    {};

    // unsigned_by_size
    //   trait: no type, for what does not go by its size.
    template<typename Type,
             bool     GoesBySize>
    struct unsigned_by_size
    {};

    // unsigned_by_size<Type, true>
    //   trait: the unsigned integer of Type's size.
    template<typename Type>
    struct unsigned_by_size<Type, true>
        : unsigned_of_size<sizeof(Type)>
    {};

}  // internal

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_INTEGERS_BY_SIZE_HPP
