/*******************************************************************************
* djinterp [re_std]                                            weak_ordering.hpp
*
* weak_ordering class header:
*   The middle C++20 comparison category. Represents a total ordering
* where distinct elements may compare equivalent without being equal
* (e.g. case-insensitive string compare: "Foo" and "foo" are
* equivalent but not identical).
*
*     weak_ordering::less
*     weak_ordering::equivalent
*     weak_ordering::greater
*
*   No `unordered` state, so all relational operators vs 0 produce
* a real boolean result (in contrast to partial_ordering).
*
*   IMPLICIT CONVERSION:
*   weak_ordering converts implicitly to partial_ordering (the
* weaker category), mapping less → less, equivalent → equivalent,
* greater → greater. Never produces partial_ordering::unordered.
*
*   IMPLEMENTATION:
*   Stores a single signed-char value:
*     -1 : less
*      0 : equivalent
*     +1 : greater
*
*   FROM C++20 IT IS STD'S:
*   The language's own <=> gives std::weak_ordering, and no other class of the
* name can stand for it, so there re_std::weak_ordering is that class, by a
* using-declaration, as re_std::initializer_list is std's. Below C++20, where
* the language gives none, it is the class this header defines.
*
*   PORTABILITY:
*   C++11+ (constexpr ctors and static members). The conversion to
* partial_ordering requires partial_ordering's complete type, which
* this header includes.
*
* HOW TO USE
* ----------
*   Include this header for re_std::weak_ordering and re_std::internal, part of
* re_std's <compare>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/compare/weak_ordering.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WEAK_ORDERING
    -------------
*/

#ifndef RE_STD_COMPARE_WEAK_ORDERING_HPP
#define RE_STD_COMPARE_WEAK_ORDERING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // weak_ordering


namespace re_std
{

    // weak_ordering
    //   type: std's own class: from C++20 the built-in <=> gives it, and so
    // does every <=> a program or std writes.
    using ::std::weak_ordering;

}  // re_std

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./literal_zero_helper.hpp"  // literal_zero_helper
#include "./partial_ordering.hpp"     // partial_ordering, internal

namespace re_std
{

// forward declarations
class weak_ordering;  // defined in 1; below C++17 its values name it


//==============================================================================
// 1.  WEAK_ORDERING
//==============================================================================

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace internal
{

    // weak_ordering_values
    //   struct: the values of weak_ordering - less, equivalent and greater -
    // for C++11 and C++14, as static data members of a class template that
    // weak_ordering inherits from. weak_ordering's own static members need
    // out-of-class definitions, which a header can only give as inline
    // variables, a C++17 feature; a class template's static members may be
    // defined in a header at any tier. The cost is that below C++17 the values
    // are not usable in constant expressions.
    template<typename Unused = void>
    struct weak_ordering_values
    {
        static const weak_ordering less;
        static const weak_ordering equivalent;
        static const weak_ordering greater;
    };

}  // internal

#endif  // !RE_STD_LANG_IS_CPP17_OR_HIGHER

// weak_ordering
//   class: the result of a three-way comparison: less, equivalent or greater.
class weak_ordering
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    : public internal::weak_ordering_values<>
#endif
{
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    // the values are built with the private constructor
    template<typename>
    friend struct internal::weak_ordering_values;
#endif

private:
    // value_type
    //   type: signed char, the type of the stored value.
    typedef signed char value_type;

    // m_value encoding:
    //   -1: less
    //    0: equivalent
    //   +1: greater
    value_type m_value;

    /**
     * @brief Makes an ordering from its encoded value; private, as the three
     *        constants are the only instances.
     *
     * @param[in] _v  -1, 0 or 1.
     */
    explicit RE_STD_CONSTEXPR
    weak_ordering(
        value_type _v
    ) RE_STD_NOEXCEPT
        : m_value(_v)
    {}

public:
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    static const weak_ordering less;
    static const weak_ordering equivalent;
    static const weak_ordering greater;
#endif  // below C++17 they are inherited; see weak_ordering_values

    // ---------------------------------------------------------------
    // conversion to partial_ordering (the weaker category)
    // ---------------------------------------------------------------
    //   per [cmp.weakord.conv]: weak_ordering converts to
    // partial_ordering, mapping less / equivalent / greater to
    // their same-named counterparts. Never yields unordered.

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
        weak_ordering _v,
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
        weak_ordering _v,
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
        weak_ordering _v,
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
        weak_ordering _v,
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
        weak_ordering _v,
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
        weak_ordering _v,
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
        weak_ordering _v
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
        weak_ordering _v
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
        weak_ordering _v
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
        weak_ordering _v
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
        weak_ordering _v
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
        weak_ordering _v
    ) RE_STD_NOEXCEPT
    {
        return (0 >= _v.m_value);
    }
};

// the values: inline constexpr from C++17, so usable in constant
// expressions; below it, static members of weak_ordering_values, which a
// header may define at any tier
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const weak_ordering
weak_ordering::less = weak_ordering(-1);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const weak_ordering
weak_ordering::equivalent = weak_ordering(0);
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const weak_ordering
weak_ordering::greater = weak_ordering(1);
#else
template<typename Unused>
const weak_ordering
internal::weak_ordering_values<Unused>::less = weak_ordering(-1);
template<typename Unused>
const weak_ordering
internal::weak_ordering_values<Unused>::equivalent = weak_ordering(0);
template<typename Unused>
const weak_ordering
internal::weak_ordering_values<Unused>::greater = weak_ordering(1);
#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER, RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_WEAK_ORDERING_HPP
