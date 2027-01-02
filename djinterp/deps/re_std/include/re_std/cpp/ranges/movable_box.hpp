/*******************************************************************************
* re_std [ranges]                                                movable_box.hpp
*
* movable_box header:
*   Provides the C++20/23 exposition-only "movable-box" utility.
* A movable_box<T> wraps a T and provides the operations a view's
* member type needs (default construction, copy/move construction,
* copy/move assignment) even when T itself is missing some of these
* operations.
*
*   The classical example: a view stores a callable (lambda or
* function object) supplied at construction. Many lambdas have no
* user-provided assignment operator, so storing one directly makes
* the view non-assignable, violating the view concept. movable_box
* simulates assignment by destroying and reconstructing the held T.
*
*   APPLICATIONS IN RE_STD:
*   - Future repeat_view enhancement: wrap the stored value in
*     movable_box<T> so the view can be default-constructed even
*     when T isn't default-constructible (the box's default state
*     is "empty"; the user must populate before iterating).
*   - Future transform_view / filter_view / take_while_view /
*     drop_while_view enhancement: wrap the stored callable in
*     movable_box for proper assignability semantics.
*
*   PORTABILITY:
*   - C++11+; depends on re_std::optional (shipped).
*   - Simplified relative to the C++23 spec: the spec uses different
*     paths for is_copy_assignable etc. for efficiency; re_std takes
*     the destroy-and-reconstruct path uniformly.
*
* HOW TO USE
* ----------
*   Include this header for re_std::movable_box, part of re_std's <ranges>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/movable_box.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MOVABLE_BOX
    -----------
*/

#ifndef RE_STD_RANGES_MOVABLE_BOX_HPP
#define RE_STD_RANGES_MOVABLE_BOX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../optional/optional.hpp"        // optional
#include "../type_traits/type_traits.hpp"  // enable_if,
                                           // is_default_constructible,
                                           // is_nothrow_move_constructible


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  MOVABLE_BOX
//==============================================================================

// movable_box<T>
//   class: holds an optional T. Provides default ctor, copy/move
// ctor, and copy/move assignment by destroying and reconstructing
// the held value as needed.
template<typename T>
class movable_box
{
public:
    // -------- ctors --------

    /**
     * @brief Constructs the box holding a value-initialized T where T is
     *        default-constructible, and empty where it is not.
     *
     * @note Constexpr from C++14 only: a C++11 constexpr constructor must have
     *       an empty body, and this one calls m_default_init().
     */
    RE_STD_CONSTEXPR_CPP14
    movable_box()
        : m_value()
    {
        m_default_init(0);
    }

    /**
     * @brief Constructs the box holding a copy of _t.
     *
     * @param[in] _t  the value to hold.
     */
    RE_STD_CONSTEXPR
    movable_box(
        T const& _t
    )
        : m_value(_t)
    {}

    /**
     * @brief Constructs the box holding _t, moved.
     *
     * @param[in] _t  the value to hold, moved from.
     */
    RE_STD_CONSTEXPR
    movable_box(
        T&& _t
    )
        : m_value(static_cast<T&&>(_t))
    {}

    /**
     * @brief Constructs the box holding a copy of _other's value, or empty if
     *        _other is.
     *
     * @param[in] _other  the box to copy.
     */
    RE_STD_CONSTEXPR
    movable_box(
        movable_box const& _other
    )
        : m_value(_other.m_value)
    {}

    /**
     * @brief Constructs the box holding _other's value, moved, or empty if
     *        _other is.
     *
     * @param[in,out] _other  the box moved from.
     */
    movable_box(
        movable_box&& _other
    ) RE_STD_NOEXCEPT_IF(is_nothrow_move_constructible<T>::value)
        : m_value(static_cast<optional<T>&&>(_other.m_value))
    {}

    // -------- assignment via destroy + reconstruct --------

    /**
     * @brief Replaces the value with a copy of _other's, or empties the box if
     *        _other is.
     *
     * @note The new value is constructed in place, not assigned, so a T that
     *       cannot be assigned still makes a box that can.
     *
     * @param[in] _other  the box to copy.
     * @return *this.
     */
    movable_box& operator=(
        movable_box const& _other
    )
    {
        // self-assignment leaves the box as it is
        if (this != &_other)
        {
            // copy the value in, or empty the box
            if (_other.m_value.has_value())
            {
                m_value.emplace(*_other.m_value);
            }
            else
            {
                m_value.reset();
            }
        }

        return *this;
    }

    /**
     * @brief Replaces the value with _other's, moved, or empties the box if
     *        _other is.
     *
     * @note As for the copy, the value is constructed in place.
     *
     * @param[in,out] _other  the box moved from.
     * @return *this.
     */
    movable_box& operator=(
        movable_box&& _other
    ) RE_STD_NOEXCEPT_IF(is_nothrow_move_constructible<T>::value)
    {
        // self-assignment leaves the box as it is
        if (this != &_other)
        {
            // move the value in, or empty the box
            if (_other.m_value.has_value())
            {
                m_value.emplace(static_cast<T&&>(*_other.m_value));
            }
            else
            {
                m_value.reset();
            }
        }

        return *this;
    }

    /**
     * @brief Tests whether the box holds a value.
     *
     * @return true when it does.
     */
    RE_STD_CONSTEXPR
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_value.has_value();
    }

    /**
     * @brief Returns the held value, which must be there.
     *
     * @return a reference to it.
     */
    T& operator*() RE_STD_NOEXCEPT
    {
        return *m_value;
    }

    /**
     * @brief Returns the held value, which must be there.
     *
     * @return a const reference to it.
     */
    T const& operator*() const RE_STD_NOEXCEPT
    {
        return *m_value;
    }

    /**
     * @brief Constructs the held value from _a1, replacing any it held.
     *
     * @param[in] _a1  the constructor argument, forwarded.
     * @return a reference to the new value.
     */
    template<typename A1>
    T& emplace(
        A1&& _a1
    )
    {
        m_value.emplace(static_cast<A1&&>(_a1));

        return *m_value;
    }

    /**
     * @brief Value-initializes the held value, replacing any it held.
     *
     * @return a reference to the new value.
     */
    T& emplace()
    {
        m_value.emplace();

        return *m_value;
    }

    /**
     * @brief Empties the box.
     */
    void reset() RE_STD_NOEXCEPT
    {
        m_value.reset();

        return;
    }

private:
    /**
     * @brief Value-initializes the held T. The overload taken where U is
     *        default-constructible.
     *
     * @return nothing: enable_if only chooses the overload.
     */
    template<typename U>
    typename enable_if<is_default_constructible<U>::value>::type m_default_init_impl()
    {
        m_value.emplace();
    }

    /**
     * @brief Leaves the box empty. The overload taken where U is not
     *        default-constructible.
     *
     * @return nothing: enable_if only chooses the overload.
     */
    template<typename U>
    typename enable_if<!is_default_constructible<U>::value>::type m_default_init_impl()
    {
        // leave empty
    }

    /**
     * @brief Value-initializes the held T if T is default-constructible, and
     *        does nothing if not.
     */
    void m_default_init(
        int
    )
    {
        m_default_init_impl<T>();

        return;
    }

    optional<T> m_value;
};

}  // internal
}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_MOVABLE_BOX_HPP
