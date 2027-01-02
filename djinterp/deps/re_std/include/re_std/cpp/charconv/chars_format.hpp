/*******************************************************************************
* re_std [charconv]                                             chars_format.hpp
*
* The enumeration chars_format:
*   Which notation a floating-point number is written in or read from. general
* is fixed and scientific together: a value is written in the shorter or the
* usual one of the two, and read from either.
*
*   AT C++98 IT IS A CLASS around an enumeration, so that chars_format::fixed is
* written there as it is above. The operators of a set of flags work on both.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chars_format alone, part of re_std's
* <charconv>.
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
* path:      /include/re_std/cpp/charconv/chars_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_CHARCONV_CHARS_FORMAT_HPP
#define RE_STD_CHARCONV_CHARS_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// chars_format
//   enum: the notations, a bit each.
enum class chars_format
{
    scientific = 1,
    fixed      = 2,
    hex        = 4,
    general    = 3
};

namespace internal
{

    // charconv_flags
    //   type: what the operators below take.
    typedef chars_format charconv_flags;

}  // internal

#else

// chars_format
//   class: the notations, a bit each, as C++98 can write them.
class chars_format
{
public:
    // flags
    //   enum: the notations.
    enum flags
    {
        scientific = 1,
        fixed      = 2,
        hex        = 4,
        general    = 3
    };

    /**
     * @brief Makes a set of no notation.
     */
    chars_format()
        : m_flags(static_cast<flags>(0))
    {}

    /**
     * @brief Makes a set of notations.
     *
     * @param[in] _flags  the notations.
     */
    chars_format(
        flags _flags
    )
        : m_flags(_flags)
    {}

    /**
     * @brief Gives the notations.
     *
     * @return the notations.
     */
    operator flags() const
    {
        return m_flags;
    }

private:
    flags m_flags;
};

namespace internal
{

    // charconv_flags
    //   type: what the operators below take.
    typedef chars_format::flags charconv_flags;

}  // internal

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Finds what two sets of notations share.
 *
 * @param[in] _left   one.
 * @param[in] _right  the other.
 * @return the result.
 */
RE_STD_NODISCARD RE_STD_CONSTEXPR_INLINE
chars_format
operator&(
    internal::charconv_flags _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    return static_cast<internal::charconv_flags>(
               static_cast<int>(_left) & static_cast<int>(_right));
}

/**
 * @brief Joins two sets of notations.
 *
 * @param[in] _left   one.
 * @param[in] _right  the other.
 * @return the result.
 */
RE_STD_NODISCARD RE_STD_CONSTEXPR_INLINE
chars_format
operator|(
    internal::charconv_flags _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    return static_cast<internal::charconv_flags>(
               static_cast<int>(_left) | static_cast<int>(_right));
}

/**
 * @brief Finds what just one of two sets of notations has.
 *
 * @param[in] _left   one.
 * @param[in] _right  the other.
 * @return the result.
 */
RE_STD_NODISCARD RE_STD_CONSTEXPR_INLINE
chars_format
operator^(
    internal::charconv_flags _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    return static_cast<internal::charconv_flags>(
               static_cast<int>(_left) ^ static_cast<int>(_right));
}

/**
 * @brief Finds what a set of notations has not.
 *
 * @param[in] _flags  the set.
 * @return the others.
 */
RE_STD_NODISCARD RE_STD_CONSTEXPR_INLINE
chars_format
operator~(
    internal::charconv_flags _flags
) RE_STD_NOEXCEPT
{
    return static_cast<internal::charconv_flags>(7 ^ static_cast<int>(_flags));
}

/**
 * @brief Leaves of a set of notations what another has.
 *
 * @param[in,out] _left   the set.
 * @param[in]     _right  the other.
 * @return _left.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
chars_format&
operator&=(
    chars_format&            _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    _left = _left & _right;

    return _left;
}

/**
 * @brief Adds notations to a set.
 *
 * @param[in,out] _left   the set.
 * @param[in]     _right  the other.
 * @return _left.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
chars_format&
operator|=(
    chars_format&            _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    _left = _left | _right;

    return _left;
}

/**
 * @brief Turns notations of a set round.
 *
 * @param[in,out] _left   the set.
 * @param[in]     _right  the other.
 * @return _left.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
chars_format&
operator^=(
    chars_format&            _left,
    internal::charconv_flags _right
) RE_STD_NOEXCEPT
{
    _left = _left ^ _right;

    return _left;
}

}  // re_std


#endif  // RE_STD_CHARCONV_CHARS_FORMAT_HPP
