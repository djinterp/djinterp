/*******************************************************************************
* re_std [complex]                                               complex_get.hpp
*
* get for complex:
*   get<0>(z) is the real part and get<1>(z) the imaginary one, by reference,
* which real() and imag() cannot give: get<1>(z) = 2.0 changes one part.
* C++26's; here from C++98, and for an rvalue from C++11.
*
*   A STRUCTURED BINDING asks std::tuple_size, which re_std does not specialize
* for its types, so auto [re, im] = z does not compile, as for re_std::tuple.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get<Index> of a re_std::complex, part of
* re_std's <complex>.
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
* path:      /include/re_std/cpp/complex/complex_get.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARTS THEMSELVES
    --------------------
2.  GET
    ---
*/

#ifndef RE_STD_COMPLEX_GET_HPP
#define RE_STD_COMPLEX_GET_HPP 1

// re_std
#include "../../config.hpp"           // RE_STD_* configuration
#include "../utility/pair_param.hpp"  // internal::given_with
#include "./complex.hpp"              // complex

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE PARTS THEMSELVES
//==============================================================================

    // complex_access
    //   struct: complex's friend, which gives references to its parts.
    struct complex_access
    {
        /**
         * @brief Refers to a part.
         *
         * @param[in,out] _z  the number.
         * @pre    Index < 2, checked at compile time.
         * @return the part.
         */
        template<std::size_t Index,
                 typename Type>
        RE_STD_CONSTEXPR_CPP14
        static Type&
        part(
            complex<Type>& _z
        ) RE_STD_NOEXCEPT
        {
            RE_STD_STATIC_ASSERT(
                Index < 2,
                "re_std::get: a complex number has two parts");

            return _z.m_part[Index];
        }

        /**
         * @brief Refers to a part of a const number.
         *
         * @param[in] _z  the number.
         * @pre    Index < 2, checked by the array's bound.
         * @return the part.
         */
        template<std::size_t Index,
                 typename Type>
        RE_STD_CONSTEXPR
        static const Type&
        part(
            const complex<Type>& _z
        ) RE_STD_NOEXCEPT
        {
            return _z.m_part[Index];
        }
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // complex_piece
    //   struct: gives a part for a pair to be made of or assigned, as
    // ../utility/pair_param.hpp asks for it.
    template<std::size_t At>
    struct complex_piece
    {
        /**
         * @brief Gives it.
         *
         * @param[in,out] _z  the number, forwarded.
         * @return the part, as get gives it of such a number.
         */
        template<typename Number>
        static RE_STD_CONSTEXPR
        typename given_with<
            Number&&,
            typename remove_cvref<Number>::type::value_type>::type
        of(
            Number&& _z
        ) RE_STD_NOEXCEPT
        {
            return static_cast<
                typename given_with<
                    Number&&,
                    typename remove_cvref<Number>::type::value_type>::type>(
                        complex_access::part<At>(_z));
        }
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal


//==============================================================================
// 2.  GET
//==============================================================================

/**
 * @brief Refers to a part.
 *
 * @param[in,out] _z  the number.
 * @pre    Index < 2, checked at compile time.
 * @return the real part for 0, the imaginary one for 1.
 */
template<std::size_t Index,
         typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
Type&
get(
    complex<Type>& _z
) RE_STD_NOEXCEPT
{
    return internal::complex_access::part<Index>(_z);
}

/**
 * @brief Refers to a part of a const number.
 *
 * @param[in] _z  the number.
 * @pre    Index < 2, checked at compile time.
 * @return the real part for 0, the imaginary one for 1.
 */
template<std::size_t Index,
         typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR
const Type&
get(
    const complex<Type>& _z
) RE_STD_NOEXCEPT
{
    return internal::complex_access::part<Index>(_z);
}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

/**
 * @brief Refers to a part of an rvalue.
 *
 * @param[in] _z  the number.
 * @pre    Index < 2, checked at compile time.
 * @return the part, as an rvalue.
 */
template<std::size_t Index,
         typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
Type&&
get(
    complex<Type>&& _z
) RE_STD_NOEXCEPT
{
    return static_cast<Type&&>(
        internal::complex_access::part<Index>(_z));
}

/**
 * @brief Refers to a part of a const rvalue.
 *
 * @param[in] _z  the number.
 * @pre    Index < 2, checked at compile time.
 * @return the part, as a const rvalue.
 */
template<std::size_t Index,
         typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
const Type&&
get(
    const complex<Type>&& _z
) RE_STD_NOEXCEPT
{
    return static_cast<const Type&&>(
        internal::complex_access::part<Index>(_z));
}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

}  // re_std


#endif  // RE_STD_COMPLEX_GET_HPP
