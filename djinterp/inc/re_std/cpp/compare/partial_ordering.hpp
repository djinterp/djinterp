/*******************************************************************************
* djinterp [re_std]                                         partial_ordering.hpp
*
* partial_ordering class header:
*   The weakest of the three C++20 comparison categories. Represents
* the result of a three-way comparison where some pairs of values
* may be incomparable (the `unordered` state). Floating-point
* operator<=> returns this category because NaN is unordered with
* respect to every value including itself.
*
*     partial_ordering::less
*     partial_ordering::equivalent
*     partial_ordering::greater
*     partial_ordering::unordered
*
*   COMPARISON-VS-LITERAL-0:
*   The C++20 idiom for inspecting an ordering value is comparison
* against the literal 0:
*     (cmp == 0)  // ordering is "equivalent"
*     (cmp <  0)  // ordering is "less"
*     (cmp >  0)  // ordering is "greater"
*     (cmp != 0)  // ordering is "less", "greater", or "unordered"
* For partial_ordering specifically, ALL four relational operators
* against 0 return false when the value is `unordered`.
*
*   IMPLEMENTATION:
*   Stores a single signed-char value:
*     -1 : less
*      0 : equivalent
*     +1 : greater
*     +2 : unordered  (encoded specially; both < 0 and > 0 yield false)
*
*   FROM C++20 IT IS STD'S:
*   The language's own <=> gives std::partial_ordering, and no other class of the
* name can stand for it, so there re_std::partial_ordering is that class, by a
* using-declaration, as re_std::initializer_list is std's. Below C++20, where
* the language gives none, it is the class this header defines.
*
*   PORTABILITY:
*   C++11+ (constexpr ctors and static members).
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_ordering and re_std::internal, part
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
* path:      /inc/re_std/cpp/compare/partial_ordering.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTIAL_ORDERING
    ----------------
*/

#ifndef RE_STD_COMPARE_PARTIAL_ORDERING_HPP
#define RE_STD_COMPARE_PARTIAL_ORDERING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // partial_ordering


namespace re_std
{

    // partial_ordering
    //   type: std's own class: from C++20 the built-in <=> gives it, and so
    // does every <=> a program or std writes.
    using ::std::partial_ordering;

}  // re_std

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./literal_zero_helper.hpp"  // literal_zero_helper

namespace re_std
{

// forward declarations
class partial_ordering;  // defined in 1; below C++17 its values name it


//==============================================================================
// 1.  PARTIAL_ORDERING
//==============================================================================

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace internal
{

    // partial_ordering_values
    //   struct: the values of partial_ordering - less, equivalent, greater and
    // unordered - for C++11 and C++14, as static data members of a class
    // template that partial_ordering inherits from. partial_ordering's own
    // static members need out-of-class definitions, which a header can only
    // give as inline variables, a C++17 feature; a class template's static
    // members may be defined in a header at any tier. The cost is that below
    // C++17 the values are not usable in constant expressions.
    template<typename Unused = void>
    struct partial_ordering_values
    {
        static const partial_ordering less;
        static const partial_ordering equivalent;
        static const partial_ordering greater;
        static const partial_ordering unordered;
    };

}  // internal

#endif  // !RE_STD_LANG_IS_CPP17_OR_HIGHER

// partial_ordering
//   class: the result of a three-way comparison: less, equivalent, greater or
// unordered.
class partial_ordering
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    : public internal::partial_ordering_values<>
#endif
{
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    // the values are built with the private constructor
    template<typename>
    friend struct internal::partial_ordering_values;
#endif

private:
    // value_type
    //   type: signed char, the type of the stored value.
    typedef signed char value_type;

    // m_value encoding:
    //   -1: less
    //    0: equivalent
    //   +1: greater
    //   +2: unordered (sentinel)
    value_type m_value;

    /**
     * @brief Makes an ordering from its encoded value; private, as the four
     *        constants are the only instances.
     *
     * @param[in] _v  -1, 0 or 1, or 2 for unordered.
     */
    explicit RE_STD_CONSTEXPR
    partial_ordering(
        value_type _v
    ) RE_STD_NOEXCEPT
        : m_value(_v)
    {}

    /**
     * @brief Tests whether the value is less, equivalent or greater.
     *
     * @return false for unordered.
     */
    RE_STD_CONSTEXPR
    bool m_is_ordered() const RE_STD_NOEXCEPT
    {
        return (m_value != 2);
    }

public:
    // the values: static members, defined inline constexpr below the class
    // from C++17; inherited from internal::partial_ordering_values below it
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    static const partial_ordering less;
    static const partial_ordering equivalent;
    static const partial_ordering greater;
    static const partial_ordering unordered;
#endif  // below C++17 they are inherited; see partial_ordering_values

    // ---------------------------------------------------------------
    // comparison vs literal 0
    // ---------------------------------------------------------------
    // each operator is provided in both directions (cmp OP 0 and
    // 0 OP cmp) per [cmp.partialord] and [cmp.alg] requirements.

    /**
     * @brief Compares an ordering with the literal 0: _v == 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator==(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (_v.m_value == 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v != 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is not equivalent: less, greater or unordered.
     */
    friend RE_STD_CONSTEXPR
    bool operator!=(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        // !(v == 0): true if v is less / greater / unordered.
        return !(_v.m_is_ordered() && (_v.m_value == 0));
    }

    /**
     * @brief Compares an ordering with the literal 0: _v < 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less.
     */
    friend RE_STD_CONSTEXPR
    bool operator<(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (_v.m_value < 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v <= 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is less or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator<=(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (_v.m_value <= 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v > 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater.
     */
    friend RE_STD_CONSTEXPR
    bool operator>(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (_v.m_value > 0);
    }

    /**
     * @brief Compares an ordering with the literal 0: _v >= 0.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is greater or equivalent.
     */
    friend RE_STD_CONSTEXPR
    bool operator>=(
        partial_ordering _v,
        internal::literal_zero_helper
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (_v.m_value >= 0);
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
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (0 == _v.m_value);
    }

    /**
     * @brief Compares the literal 0 with an ordering: 0 != _v.
     *
     * @param[in] _v  the ordering.
     * @return true when _v is not equivalent: less, greater or unordered.
     */
    friend RE_STD_CONSTEXPR
    bool operator!=(
        internal::literal_zero_helper,
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return !(_v.m_is_ordered() && (0 == _v.m_value));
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
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        // 0 < v  iff  v > 0  iff  v.m_value > 0
        return _v.m_is_ordered() && (0 < _v.m_value);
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
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (0 <= _v.m_value);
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
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (0 > _v.m_value);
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
        partial_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return _v.m_is_ordered() && (0 >= _v.m_value);
    }
};

// the values: inline constexpr from C++17, so usable in constant
// expressions; below it, static members of partial_ordering_values, which a
// header may define at any tier
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const partial_ordering
partial_ordering::less = partial_ordering(-1);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const partial_ordering
partial_ordering::equivalent = partial_ordering(0);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const partial_ordering
partial_ordering::greater = partial_ordering(1);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const partial_ordering
partial_ordering::unordered = partial_ordering(2);
#else
template<typename Unused>
const partial_ordering
internal::partial_ordering_values<Unused>::less = partial_ordering(-1);
template<typename Unused>
const partial_ordering
internal::partial_ordering_values<Unused>::equivalent = partial_ordering(0);
template<typename Unused>
const partial_ordering
internal::partial_ordering_values<Unused>::greater = partial_ordering(1);
template<typename Unused>
const partial_ordering
internal::partial_ordering_values<Unused>::unordered = partial_ordering(2);
#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER, RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_PARTIAL_ORDERING_HPP
