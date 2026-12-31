/*******************************************************************************
* re_std [ranges]                                                single_view.hpp
*
* single_view header:
*   Provides the C++20 single-element view. single_view<T> wraps one
* value of T and presents it as a range of size 1. Useful for
* injecting a scalar into a range pipeline, or as a unit element in
* concatenations.
*
*   PORTABILITY:
*   - Requires CRTP + view_interface, available C++11+.
*   - Stores the wrapped value by direct member rather than the C++20
*     'movable-box' wrapper. The movable-box exists to satisfy the
*     C++20 'movable' requirement on view types that may contain
*     non-default-constructible objects; re_std's view trait already
*     simplifies the movable/default-init checks, so the direct-
*     storage form is consistent with the rest of the back-port.
*   - Does NOT specialise enable_borrowed_range — single_view owns
*     its element and dereferencing an iterator into a destroyed
*     single_view would be a use-after-free.
*
*   COLOCATED:
*   re_std::views::single(t) — function template returning
* single_view<decay_t<T>>{static_cast<T&&>(t)}. Mirrors C++20
* std::views::single as a constructor function.
*
* HOW TO USE
* ----------
*   Include this header for re_std::single_view and re_std::views::single, part
* of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/single_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SINGLE_VIEW
    -----------
2.  VIEWS::SINGLE (COLOCATED CPO-LIKE HELPER)
    -----------------------------------------
*/

#ifndef RE_STD_RANGES_SINGLE_VIEW_HPP
#define RE_STD_RANGES_SINGLE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t

#include "../type_traits/type_traits.hpp"  // decay
#include "./view_interface.hpp"            // view_interface


namespace re_std
{


//==============================================================================
// 1.  SINGLE_VIEW
//==============================================================================

// single_view<Type>
//   class: holds one Type by value and exposes the standard range
// interface over it. Type must be a non-reference, non-cv object
// type — same constraint as the C++20 std::ranges::single_view.
template<typename Type>
class single_view : public view_interface<single_view<Type> >
{
public:
    /**
     * @brief Constructs the view holding a value-initialized Type, which must
     *        be default-constructible.
     */
    RE_STD_CONSTEXPR
    single_view()
        : m_value()
    {}

    /**
     * @brief Constructs the view holding a copy of _t.
     *
     * @param[in] _t  the value to hold.
     */
    RE_STD_CONSTEXPR
    single_view(
        Type const& _t
    )
        : m_value(_t)
    {}

    // value ctor (&&)
    //   function: moves _t into the held value.
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    /**
     * @brief Constructs the view holding _t, moved. Where the language has
     *        rvalue references.
     *
     * @param[in] _t  the value to hold, moved from.
     */
    RE_STD_CONSTEXPR
    single_view(
        Type&& _t
    )
        : m_value(static_cast<Type&&>(_t))
    {}
#endif

    /**
     * @brief Returns a pointer to the held value.
     *
     * @return the address of the value.
     */
    RE_STD_CONSTEXPR_CPP14
    Type* begin() RE_STD_NOEXCEPT
    {
        return &m_value;
    }

    /**
     * @brief Returns a pointer to the held value.
     *
     * @return the address of the value.
     */
    RE_STD_CONSTEXPR
    Type const* begin() const RE_STD_NOEXCEPT
    {
        return &m_value;
    }

    /**
     * @brief Returns a pointer one past the held value.
     *
     * @return the address of the value, plus one.
     */
    RE_STD_CONSTEXPR_CPP14
    Type* end() RE_STD_NOEXCEPT
    {
        return (&m_value) + 1;
    }

    /**
     * @brief Returns a pointer one past the held value.
     *
     * @return the address of the value, plus one.
     */
    RE_STD_CONSTEXPR
    Type const* end() const RE_STD_NOEXCEPT
    {
        return (&m_value) + 1;
    }

    /**
     * @brief Returns a pointer to the held value.
     *
     * @return the address of the value.
     */
    RE_STD_CONSTEXPR_CPP14
    Type* data() RE_STD_NOEXCEPT
    {
        return &m_value;
    }

    /**
     * @brief Returns a pointer to the held value.
     *
     * @return the address of the value.
     */
    RE_STD_CONSTEXPR
    Type const* data() const RE_STD_NOEXCEPT
    {
        return &m_value;
    }

    /**
     * @brief Returns 1. Static: no instance is needed.
     *
     * @return 1.
     */
    static RE_STD_CONSTEXPR
    std::size_t size() RE_STD_NOEXCEPT
    {
        return 1;
    }

    /**
     * @brief Returns false. Hides view_interface's empty() with the constant
     *        answer.
     *
     * @return false.
     */
    static RE_STD_CONSTEXPR
    bool empty() RE_STD_NOEXCEPT
    {
        return false;
    }

private:
    Type m_value;
};


//==============================================================================
// 2.  VIEWS::SINGLE (COLOCATED CPO-LIKE HELPER)
//==============================================================================

namespace views
{
    /**
     * @brief Returns a view of the one element _t, as views::single does.
     *
     * @note The element type is _t's, decayed: references and cv go, and arrays
     *       and functions become pointers, so the view holds a plain object.
     *
     * @param[in] _t  the value, copied or moved into the view.
     * @return a single_view holding _t.
     */
    template<typename T>
    RE_STD_CONSTEXPR_INLINE
    single_view<typename decay<T>::type>
    single(
        T&& _t
    )
    {
        return single_view<typename decay<T>::type>(
            static_cast<T&&>(_t)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SINGLE_VIEW_HPP
