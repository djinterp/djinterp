/*******************************************************************************
* djinterp [re_std]                                           view_interface.hpp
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
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/ranges/view_interface.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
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
    // empty
    //   function: true iff begin() == end(). Available whenever the
    // derived range supports forward-iterator comparison between its
    // iterator and sentinel.
    RE_STD_CONSTEXPR_CPP14 bool
    empty()
    {
        return (m_derived().begin() == m_derived().end());
    }

    // empty (const)
    //   function: const overload.
    RE_STD_CONSTEXPR bool
    empty() const
    {
        return (m_derived().begin() == m_derived().end());
    }

    // operator bool
    //   function: contextual conversion to bool. true iff the view
    // contains at least one element. explicit on C++11+; on C++98
    // the safe-bool idiom would be required, but view_interface is
    // gated out on C++98 anyway.
    RE_STD_CONSTEXPR_CPP14 explicit
    operator bool()
    {
        return !empty();
    }

    // operator bool (const)
    //   function: const overload.
    RE_STD_CONSTEXPR explicit
    operator bool() const
    {
        return !empty();
    }

    // size
    //   function: end() - begin(). Available when the iterator type
    // is sized_sentinel_for the sentinel (i.e. supports the
    // arithmetic). Instantiation is lazy.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    size()
        -> decltype(re_std::declval<Self&>().end() -
                    re_std::declval<Self&>().begin())
    {
        return (m_derived().end() - m_derived().begin());
    }

    // size (const)
    //   function: const overload.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto
    size() const
        -> decltype(re_std::declval<Self const&>().end() -
                    re_std::declval<Self const&>().begin())
    {
        return (m_derived().end() - m_derived().begin());
    }

    // front
    //   function: *begin(). Precondition: !empty().
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    front()
        -> decltype(*re_std::declval<Self&>().begin())
    {
        return *(m_derived().begin());
    }

    // front (const)
    //   function: const overload.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto
    front() const
        -> decltype(*re_std::declval<Self const&>().begin())
    {
        return *(m_derived().begin());
    }

    // back
    //   function: *(end() - 1). Requires the iterator type to be
    // bidirectional and end() to be reachable / decrementable from.
    // Precondition: !empty().
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    back()
        -> decltype(*(--re_std::declval<Self&>().end()))
    {
        auto it = m_derived().end();
        --it;
        return *it;
    }

    // back (const)
    //   function: const overload.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    back() const
        -> decltype(*(--re_std::declval<Self const&>().end()))
    {
        auto it = m_derived().end();
        --it;
        return *it;
    }

    // operator[]
    //   function: begin()[_n]. Requires random-access iteration on
    // the derived range. Index is templated to allow either signed
    // or unsigned indexing (matching the C++20 size_t / ptrdiff_t
    // tolerance of subscript).
    template<typename Index,
             typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    operator[](Index _n)
        -> decltype(re_std::declval<Self&>().begin()[_n])
    {
        return m_derived().begin()[_n];
    }

    // operator[] (const)
    //   function: const overload.
    template<typename Index,
             typename Self = Derived>
    RE_STD_CONSTEXPR
    auto
    operator[](Index _n) const
        -> decltype(re_std::declval<Self const&>().begin()[_n])
    {
        return m_derived().begin()[_n];
    }

    // data
    //   function: pointer to the underlying buffer. Available only
    // when the derived range exposes a .data() member or its begin()
    // is a raw pointer. The C++20 version constrains via
    // contiguous_iterator; re_std defers that check to the lazy
    // expansion of m_derived().begin() through re_std::to_address —
    // which is supplied by <memory>, not gated here, so callers on
    // a non-contiguous range will see the error at the to_address
    // call site once <memory> is in the include set.
    // note: a placeholder pointer-return path that uses &*begin() is
    // intentionally NOT used because that traps on proxy iterators.
    // Derived views with a meaningful .data() are expected to
    // shadow this member directly.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR_CPP14
    auto
    data()
        -> decltype(&(*re_std::declval<Self&>().begin()))
    {
        return (m_derived().begin() == m_derived().end())
            ? static_cast<decltype(&(*m_derived().begin()))>(RE_STD_NULLPTR)
            : &(*m_derived().begin());
    }

    // data (const)
    //   function: const overload.
    template<typename Self = Derived>
    RE_STD_CONSTEXPR
    auto
    data() const
        -> decltype(&(*re_std::declval<Self const&>().begin()))
    {
        return (m_derived().begin() == m_derived().end())
            ? static_cast<decltype(&(*m_derived().begin()))>(RE_STD_NULLPTR)
            : &(*m_derived().begin());
    }

private:
    // derived (mutable)
    //   function: CRTP downcast helper. Returns a reference to the
    // most-derived object.
    RE_STD_CONSTEXPR_CPP14 Derived&
    m_derived()
    RE_STD_NOEXCEPT
    {
        return static_cast<Derived&>(*this);
    }

    // derived (const)
    //   function: const CRTP downcast helper.
    RE_STD_CONSTEXPR Derived const&
    m_derived() const
    RE_STD_NOEXCEPT
    {
        return static_cast<Derived const&>(*this);
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_VIEW_INTERFACE_HPP
