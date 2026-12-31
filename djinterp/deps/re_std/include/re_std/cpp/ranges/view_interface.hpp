/*******************************************************************************
* re_std [ranges]                                             view_interface.hpp
*
* view_interface CRTP base header:
*   Provides the C++20 CRTP base class that supplies a uniform set of
* range-member operations (empty, size, front, back, operator bool,
* operator[], data) derived from the begin/end pair on the derived
* type. Subclasses that publicly inherit view_interface<D> obtain
* these members for free.
*
*   PORTABILITY:
*   - Requires CRTP + decltype + trailing return types. Available
*     C++11+ only. The class is omitted under C++98/03.
*   - Each member is a template parameterised on the derived type so
*     instantiation is lazy: a member that uses an operation the
*     derived range does not support is only ill-formed when actually
*     called, never at class-template instantiation time.
*   - Inherits view_base publicly, opting derived classes into the
*     default enable_view specialisation.
*
* HOW TO USE
* ----------
*   Include this header for re_std::view_interface, part of re_std's <ranges>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/view_interface.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VIEW_INTERFACE
    --------------
*/

#ifndef RE_STD_RANGES_VIEW_INTERFACE_HPP
#define RE_STD_RANGES_VIEW_INTERFACE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../utility/declval.hpp"  // declval
#include "./view_base.hpp"         // view_base


namespace re_std
{


//==============================================================================
// 1.  VIEW_INTERFACE
//==============================================================================

// view_interface<Derived>
//   class: CRTP base supplying empty / operator bool / size /
// front / back / operator[] / data in terms of begin() and end()
// on the most-derived type.
// note: the public derivation from view_base ensures
// enable_view<Derived>::value is true under the default trait
// specialisation. Users who want enable_view to be false should
// either skip view_interface or specialise enable_view explicitly.
template<typename Derived>
class view_interface : public view_base
{
public:
    /**
     * @brief Tests whether the derived view is empty: whether its begin()
     *        equals its end().
     *
     * @return true when the view has no elements.
     */
    RE_STD_CONSTEXPR_CPP14
    bool empty()
    {
        return (m_derived().begin() == m_derived().end());
    }

    /**
     * @brief Tests whether the derived view is empty: whether its begin()
     *        equals its end().
     *
     * @return true when the view has no elements.
     */
    RE_STD_CONSTEXPR
    bool empty() const
    {
        return (m_derived().begin() == m_derived().end());
    }

    /**
     * @brief Tests whether the derived view has an element; explicit, so it
     *        converts only in a condition.
     *
     * @return true when the view is not empty.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    operator bool()
    {
        return !empty();
    }

    /**
     * @brief Tests whether the derived view has an element; explicit, so it
     *        converts only in a condition.
     *
     * @return true when the view is not empty.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const
    {
        return !empty();
    }

    /**
     * @brief Returns the derived view's end() minus its begin().
     *
     * @note A template on the derived class, so that it is checked only when
     *       called: it exists where the sentinel can be subtracted from the
     *       iterator.
     *
     * @return the element count.
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto size()
        -> decltype(re_std::declval<Self&>().end() -
                    re_std::declval<Self&>().begin())
    {
        return (m_derived().end() - m_derived().begin());
    }

    /**
     * @brief Returns the derived view's end() minus its begin().
     *
     * @return the element count.
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto size() const
        -> decltype(re_std::declval<Self const&>().end() -
                    re_std::declval<Self const&>().begin())
    {
        return (m_derived().end() - m_derived().begin());
    }

    /**
     * @brief Returns the derived view's first element. The view must not be
     *        empty.
     *
     * @return *begin().
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto front() -> decltype(*re_std::declval<Self&>().begin())
    {
        return *(m_derived().begin());
    }

    /**
     * @brief Returns the derived view's first element. The view must not be
     *        empty.
     *
     * @return *begin().
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto front() const -> decltype(*re_std::declval<Self const&>().begin())
    {
        return *(m_derived().begin());
    }

    /**
     * @brief Returns the derived view's last element. The view must not be
     *        empty, and its end() must be an iterator that can step back.
     *
     * @return the element before end().
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto back() -> decltype(*(--re_std::declval<Self&>().end()))
    {
        auto it = m_derived().end();
        --it;

        return *it;
    }

    /**
     * @brief Returns the derived view's last element. The view must not be
     *        empty, and its end() must be an iterator that can step back.
     *
     * @return the element before end().
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto back() const -> decltype(*(--re_std::declval<Self const&>().end()))
    {
        auto it = m_derived().end();
        --it;

        return *it;
    }

    /**
     * @brief Returns the derived view's element at _n, through a random-access
     *        begin().
     *
     * @note The index is a template, so that a signed or an unsigned one
     *       serves, as in C++20.
     *
     * @param[in] _n  the index, from 0.
     * @return begin()[_n].
     */
    template<typename Index,
             typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto operator[](
        Index _n
    ) -> decltype(re_std::declval<Self&>().begin()[_n])
    {
        return m_derived().begin()[_n];
    }

    /**
     * @brief Returns the derived view's element at _n, through a random-access
     *        begin().
     *
     * @param[in] _n  the index, from 0.
     * @return begin()[_n].
     */
    template<typename Index,
             typename Self = Derived>
    RE_STD_CONSTEXPR
    auto operator[](
        Index _n
    ) const -> decltype(re_std::declval<Self const&>().begin()[_n])
    {
        return m_derived().begin()[_n];
    }

    /**
     * @brief Returns the address of the derived view's first element, or a null
     *        pointer if it is empty.
     *
     * @note It is meant for contiguous views; a view whose elements are not in
     *       one block, or whose iterator gives proxies, should hide it with a
     *       data() of its own.
     *
     * @return &*begin(), or a null pointer.
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto data() -> decltype(&(*re_std::declval<Self&>().begin()))
    {
        return (m_derived().begin() == m_derived().end())
            ? static_cast<decltype(&(*m_derived().begin()))>(RE_STD_NULLPTR)
            : &(*m_derived().begin());
    }

    /**
     * @brief Returns the address of the derived view's first element, or a null
     *        pointer if it is empty.
     *
     * @return &*begin(), or a null pointer.
     */
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto data() const -> decltype(&(*re_std::declval<Self const&>().begin()))
    {
        return (m_derived().begin() == m_derived().end())
            ? static_cast<decltype(&(*m_derived().begin()))>(RE_STD_NULLPTR)
            : &(*m_derived().begin());
    }

private:
    /**
     * @brief Returns this object as the derived view it is the base of.
     *
     * @return a reference to the derived object.
     */
    RE_STD_CONSTEXPR_CPP14
    Derived& m_derived() RE_STD_NOEXCEPT
    {
        return static_cast<Derived&>(*this);
    }

    /**
     * @brief Returns this object as the derived view it is the base of.
     *
     * @return a const reference to the derived object.
     */
    RE_STD_CONSTEXPR
    Derived const& m_derived() const RE_STD_NOEXCEPT
    {
        return static_cast<Derived const&>(*this);
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEW_INTERFACE_HPP
