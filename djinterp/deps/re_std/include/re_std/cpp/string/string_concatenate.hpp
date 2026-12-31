/*******************************************************************************
* re_std [string]                                         string_concatenate.hpp
*
* Strings one after the other:
*   operator+ of a string with a string, a null-terminated one, a character, or
* what converts to a view; the last is C++26's, at every level here.
*
*   A STRING THAT GOES AWAY GIVES ITS ROOM, from C++11: first + second + third
* makes one string and appends to it.
*
* HOW TO USE
* ----------
*   Include this header for the operator + of re_std::basic_string, part of
* re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_concatenate.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TWO STRINGS THAT STAY
    ---------------------
2.  A STRING THAT GOES
    ------------------
*/

#ifndef RE_STD_STRING_CONCATENATE_HPP
#define RE_STD_STRING_CONCATENATE_HPP 1

// re_std
#include "../../config.hpp"                        // RE_STD_* configuration
#include "./basic_string.hpp"                      // basic_string
#include "../memory/container_memory.hpp"  // container_memory
#include "../string_view/string_view_compare.hpp"  // sv_identity

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../utility/move.hpp"  // move
#endif

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  TWO STRINGS THAT STAY
//==============================================================================

namespace internal
{

    /**
     * @brief Puts two runs of characters one after the other in a new string.
     *
     * @param[in] _first         the first run.
     * @param[in] _first_count   how many characters it has.
     * @param[in] _second        the second run.
     * @param[in] _second_count  how many characters it has.
     * @param[in] _allocator     the allocator of the string that one of them is
     *                           of.
     * @return the string.
     */
    template<typename Traits,
             typename CharT,
             typename Allocator>
    RE_STD_CONSTEXPR_CPP20
    basic_string<CharT, Traits, Allocator>
    string_join(
        const CharT*     _first,
        std::size_t      _first_count,
        const CharT*     _second,
        std::size_t      _second_count,
        const Allocator& _allocator
    )
    {
        typedef typename basic_string<CharT, Traits, Allocator>::size_type
            size_type;

        basic_string<CharT, Traits, Allocator> joined(
            internal::container_memory<Allocator>::for_copy(_allocator));

        joined.reserve(static_cast<size_type>(_first_count + _second_count));
        joined.append(_first,
                      static_cast<size_type>(_first_count));
        joined.append(_second,
                      static_cast<size_type>(_second_count));

        return joined;
    }

}  // internal

/**
 * @brief Puts two strings one after the other.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return internal::string_join<Traits>(_lhs.data(),
                                         _lhs.size(),
                                         _rhs.data(),
                                         _rhs.size(),
                                         _lhs.get_allocator());
}

/**
 * @brief Puts a null-terminated string and a string one after the other.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return internal::string_join<Traits>(_lhs,
                                         Traits::length(_lhs),
                                         _rhs.data(),
                                         _rhs.size(),
                                         _rhs.get_allocator());
}

/**
 * @brief Puts a character before a string.
 *
 * @param[in] _lhs  the character.
 * @param[in] _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    CharT                                         _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return internal::string_join<Traits>(&_lhs,
                                         1,
                                         _rhs.data(),
                                         _rhs.size(),
                                         _rhs.get_allocator());
}

/**
 * @brief Puts a string and a null-terminated one one after the other.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return internal::string_join<Traits>(_lhs.data(),
                                         _lhs.size(),
                                         _rhs,
                                         Traits::length(_rhs),
                                         _lhs.get_allocator());
}

/**
 * @brief Puts a character after a string.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the character.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    CharT                                         _rhs
)
{
    return internal::string_join<Traits>(_lhs.data(),
                                         _lhs.size(),
                                         &_rhs,
                                         1,
                                         _lhs.get_allocator());
}

/**
 * @brief Puts a string and what converts to a view one after the other (C++26).
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
)
{
    return internal::string_join<Traits>(_lhs.data(),
                                         _lhs.size(),
                                         _rhs.data(),
                                         _rhs.size(),
                                         _lhs.get_allocator());
}

/**
 * @brief Puts what converts to a view and a string one after the other (C++26).
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return internal::string_join<Traits>(_lhs.data(),
                                         _lhs.size(),
                                         _rhs.data(),
                                         _rhs.size(),
                                         _rhs.get_allocator());
}


//==============================================================================
// 2.  A STRING THAT GOES
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Appends a string to one that goes away.
 *
 * @param[in,out] _lhs  the first; its room is used.
 * @param[in]     _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    basic_string<CharT, Traits, Allocator>&& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return re_std::move(_lhs.append(_rhs));
}

/**
 * @brief Puts a string before one that goes away.
 *
 * @param[in]     _lhs  the first.
 * @param[in,out] _rhs  the second; its room is used.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    basic_string<CharT, Traits, Allocator>&& _rhs
)
{
    return re_std::move(_rhs.insert(0, _lhs));
}

/**
 * @brief Puts two strings that go away one after the other, in the room of the
 *        one that has enough.
 *
 * @param[in,out] _lhs  the first; its room is used.
 * @param[in,out] _rhs  the second; its room is used.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    basic_string<CharT, Traits, Allocator>&& _lhs,
    basic_string<CharT, Traits, Allocator>&& _rhs
)
{
    if ( ((_lhs.capacity() - _lhs.size()) < _rhs.size())   &&
         ((_rhs.capacity() - _rhs.size()) >= _lhs.size())  &&
         (_lhs.get_allocator() == _rhs.get_allocator()) )
    {
        return re_std::move(_rhs.insert(0, _lhs));
    }

    return re_std::move(_lhs.append(_rhs));
}

/**
 * @brief Puts a null-terminated string before one that goes away.
 *
 * @param[in]     _lhs  the first, null-terminated.
 * @param[in,out] _rhs  the second; its room is used.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    const CharT*                             _lhs,
    basic_string<CharT, Traits, Allocator>&& _rhs
)
{
    return re_std::move(_rhs.insert(0, _lhs));
}

/**
 * @brief Puts a character before a string that goes away.
 *
 * @param[in]     _lhs  the character.
 * @param[in,out] _rhs  the second; its room is used.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    CharT                                    _lhs,
    basic_string<CharT, Traits, Allocator>&& _rhs
)
{
    return re_std::move(_rhs.insert(0, 1, _lhs));
}

/**
 * @brief Appends a null-terminated string to one that goes away.
 *
 * @param[in,out] _lhs  the first; its room is used.
 * @param[in]     _rhs  the second, null-terminated.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    basic_string<CharT, Traits, Allocator>&& _lhs,
    const CharT*                             _rhs
)
{
    return re_std::move(_lhs.append(_rhs));
}

/**
 * @brief Appends a character to a string that goes away.
 *
 * @param[in,out] _lhs  the first; its room is used.
 * @param[in]     _rhs  the character.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    basic_string<CharT, Traits, Allocator>&& _lhs,
    CharT                                    _rhs
)
{
    return re_std::move(_lhs.append(1, _rhs));
}

/**
 * @brief Appends what converts to a view to a string that goes away (C++26).
 *
 * @param[in,out] _lhs  the first; its room is used.
 * @param[in]     _rhs  the second.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    basic_string<CharT, Traits, Allocator>&& _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
)
{
    return re_std::move(_lhs.append(_rhs));
}

/**
 * @brief Puts what converts to a view before a string that goes away (C++26).
 *
 * @param[in]     _lhs  the first.
 * @param[in,out] _rhs  the second; its room is used.
 * @return the string.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
basic_string<CharT, Traits, Allocator>
operator+(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string<CharT, Traits, Allocator>&& _rhs
)
{
    return re_std::move(_rhs.insert(0, _lhs));
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_CONCATENATE_HPP
