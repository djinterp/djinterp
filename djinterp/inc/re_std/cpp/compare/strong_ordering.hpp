/*******************************************************************************
* djinterp [re_std]                                          strong_ordering.hpp
*
* strong_ordering class header:
*   The strongest C++20 comparison category. Represents a total
* ordering where equivalent values are also substitutable in every
* observable way (i.e. there is no observable distinction between
* equivalent and equal). Built-in integer comparison returns this
* category; std::string operator<=> returns this category.
*
*     strong_ordering::less
*     strong_ordering::equal        (same value as equivalent below)
*     strong_ordering::equivalent
*     strong_ordering::greater
*
*   The `equal` and `equivalent` instances compare bitwise-equal —
* strong ordering treats them as the same outcome (when an ordering
* is strong, equivalence implies equality).
*
*   IMPLICIT CONVERSIONS:
*   strong_ordering converts to weak_ordering and to partial_ordering
* (both weaker categories), mapping less / equal / greater to the
* corresponding states in the target category.
*
*   IMPLEMENTATION:
*   Stores a single signed-char value:
*     -1 : less
*      0 : equal / equivalent
*     +1 : greater
*
*   FROM C++20 IT IS STD'S:
*   The language's own <=> gives std::strong_ordering, and no other class of the
* name can stand for it, so there re_std::strong_ordering is that class, by a
* using-declaration, as re_std::initializer_list is std's. Below C++20, where
* the language gives none, it is the class this header defines.
*
*   PORTABILITY:
*   C++11+ (constexpr ctors and static members). Conversions to
* weak_ordering and partial_ordering require their complete types,
* which this header includes.
*
* HOW TO USE
* ----------
*   Include this header for re_std::strong_ordering and re_std::internal, part
* of re_std's <compare>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/compare/strong_ordering.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRONG_ORDERING
    ---------------
*/

#ifndef RE_STD_COMPARE_STRONG_ORDERING_HPP
#define RE_STD_COMPARE_STRONG_ORDERING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // strong_ordering


namespace re_std
{

    // strong_ordering
    //   type: std's own class: from C++20 the built-in <=> gives it, and so
    // does every <=> a program or std writes.
    using ::std::strong_ordering;

}  // re_std

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./literal_zero_helper.hpp"  // literal_zero_helper
#include "./partial_ordering.hpp"     // partial_ordering, internal
#include "./weak_ordering.hpp"        // weak_ordering, internal

namespace re_std
{

// forward declarations
class strong_ordering;  // defined in 1; below C++17 its values name it


//==============================================================================
// 1.  STRONG_ORDERING
//==============================================================================

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace internal
{

    // strong_ordering_values
    //   struct: the values of strong_ordering - less, equal, equivalent and
    // greater - for C++11 and C++14, as static data members of a class
    // template that strong_ordering inherits from. strong_ordering's own static
    // members need out-of-class definitions, which a header can only give as
    // inline variables, a C++17 feature; a class template's static members may
    // be defined in a header at any tier. The cost is that below C++17 the
    // values are not usable in constant expressions.
    template<typename Unused = void>
    struct strong_ordering_values
    {
        static const strong_ordering less;
        static const strong_ordering equal;
        static const strong_ordering equivalent;
        static const strong_ordering greater;
    };

}  // internal

#endif  // !RE_STD_LANG_IS_CPP17_OR_HIGHER

// strong_ordering
//   class: the result of a three-way comparison: less, equal or greater, where
// equal values are substitutable.
class strong_ordering
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    : public internal::strong_ordering_values<>
#endif
{
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    // the values are built with the private constructor
    template<typename>
    friend struct internal::strong_ordering_values;
#endif

private:
    // value_type
    //   type: signed char, the type of the stored value.
    typedef signed char value_type;

    // m_value encoding:
    //   -1: less
    //    0: equal / equivalent (same outcome for strong ordering)
    //   +1: greater
    value_type m_value;

    /**
     * @brief Makes an ordering from its encoded value; private, as the
     *        constants are the only instances.
     *
     * @param[in] _v  -1, 0 or 1.
     */
    explicit RE_STD_CONSTEXPR
    strong_ordering(
        value_type _v
    ) RE_STD_NOEXCEPT
        : m_value(_v)
    {}

public:
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    static const strong_ordering less;
    static const strong_ordering equal;
    static const strong_ordering equivalent;
    static const strong_ordering greater;
#endif  // below C++17 they are inherited; see strong_ordering_values

    // ---------------------------------------------------------------
    // conversions to weaker categories
    // ---------------------------------------------------------------
    //   per [cmp.strongord.conv]: strong_ordering converts to both
    // weak_ordering and partial_ordering, preserving the ordering
    // state. The conversion is implicit.

    /**
     * @brief Converts to weak_ordering: less, equivalent or greater.
     *
     * @return the weak ordering.
     */
    RE_STD_CONSTEXPR
    operator weak_ordering() const RE_STD_NOEXCEPT
    {
        return (m_value < 0)  ? weak_ordering::less
             : (m_value == 0) ? weak_ordering::equivalent
                              : weak_ordering::greater;
    }

    /**
     * @brief Converts to partial_ordering: less, equivalent or greater.
     *
     * @return the partial ordering.
     */
    RE_STD_CONSTEXPR
    operator partial_ordering() const RE_STD_NOEXCEPT
    {
        return (m_value < 0)  ? partial_ordering::less
             : (m_value == 0) ? partial_ordering::equivalent
                              : partial_ordering::greater;
    }

    // ---------------------------------------------------------------
    // comparison vs literal 0
    // ---------------------------------------------------------------

    /**
     * @brief Compares an ordering with the literal 0: _v == 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator==(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value == 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v != 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is not equivalent: less, greater.
     */
    friend RE_STD_CONSTEXPR
    bool operator!=(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value != 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v < 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less.
     */
    friend RE_STD_CONSTEXPR
    bool operator<(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value < 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v <= 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator<=(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value <= 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v > 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater.
     */
    friend RE_STD_CONSTEXPR
    bool operator>(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value > 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v >= 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator>=(
        strong_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return (_v.m_value >= 0);
    }

    // reversed-direction overloads.

    /**
     * @brief Compares the literal 0 with an ordering: 0 == _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator==(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 == _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 != _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is not equivalent: less, greater.
     */
    friend RE_STD_CONSTEXPR
    bool operator!=(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 != _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 < _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater.
     */
    friend RE_STD_CONSTEXPR
    bool operator<(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 < _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 <= _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator<=(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 <= _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 > _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less.
     */
    friend RE_STD_CONSTEXPR
    bool operator>(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 > _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 >= _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator>=(
        internal::literal_zero_helper,
        strong_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 >= _v.m_value);
    }
};

// the values: inline constexpr from C++17, so usable in constant
// expressions; below it, static members of strong_ordering_values, which a
// header may define at any tier
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const strong_ordering
strong_ordering::less = strong_ordering(-1);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const strong_ordering
strong_ordering::equal = strong_ordering(0);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const strong_ordering
strong_ordering::equivalent = strong_ordering(0);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const strong_ordering
strong_ordering::greater = strong_ordering(1);
#else
template<typename Unused>
const strong_ordering
internal::strong_ordering_values<Unused>::less = strong_ordering(-1);
template<typename Unused>
const strong_ordering
internal::strong_ordering_values<Unused>::equal = strong_ordering(0);
template<typename Unused>
const strong_ordering
internal::strong_ordering_values<Unused>::equivalent = strong_ordering(0);
template<typename Unused>
const strong_ordering
internal::strong_ordering_values<Unused>::greater = strong_ordering(1);
#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER, RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_STRONG_ORDERING_HPP
