/*******************************************************************************
* djinterp [re_std]                                       zip_transform_view.hpp
*
* zip_transform_view view header:
*   zip_transform_view - walks N ranges in lockstep and yields f(a, b, ...)
* rather than the tuple.
*
*   IT IS NOT zip | transform, AND THE DIFFERENCE IS THE CALL SHAPE.
*   Layering transform over zip would hand the callable ONE tuple argument, so
*   every user would have to write `[](auto t){ return get<0>(t)+get<1>(t); }`
*   and unpack by hand.  std specifies the callable as taking the elements as
*   SEPARATE arguments - `[](int a, int b){ return a+b; }` - which is what
*   people actually want and what makes it composable with ordinary binary
*   functions like plus<>.  Implementing it directly rather than as a
*   composition is what preserves that.
*
*   The result is therefore invoke_result over the PACK of references, not
*   over a tuple - which is also why the reference type may legitimately be a
*   prvalue: f may return by value, and usually does.
*
*   SHORTEST-RANGE RULE, as zip - the sentinel test is "ANY component at its
*   end".  See zip_view.hpp.
*
*   STD IS C++23; re_std IS C++11.
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::zip_transform_view, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/zip_transform_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP
#define RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // remove_cv, remove_reference
#include "../utility/utility.hpp"  // index_sequence, operator
#include "../tuple/tuple.hpp"  // tuple
#include "../functional/invoke.hpp"  // invoke
#include "../utility/declval.hpp"  // declval
#include "./view_interface.hpp"  // view_interface
#include "./zip_view.hpp"  // iterator_tuple, sentinel_tuple, zip_ops, ops


namespace re_std
{
namespace ranges
{

// zip_transform_view
//   class: f applied to the lockstep elements of N ranges.
template<typename Func, typename... Views>
class zip_transform_view
    : public view_interface<zip_transform_view<Func, Views...> >
{
    typedef tuple<iterator_t<Views>...> iterator_tuple;
    typedef tuple<sentinel_t<Views>...> sentinel_tuple;
    typedef internal::zip_ops<0, sizeof...(Views)> ops;
    typedef make_index_sequence<sizeof...(Views)>  indices;

public:
    class sentinel
    {
    public:
        sentinel() : m_ends() {}

        explicit sentinel(const sentinel_tuple& _e) : m_ends(_e) {}

        const sentinel_tuple& ends() const { return m_ends; }

    private:
        sentinel_tuple m_ends;
    };

    class iterator
    {
    public:
        //   elements as SEPARATE arguments, not one tuple - see the header.
        typedef decltype(re_std::invoke(
            declval<const Func&>(),
            declval<range_reference_t<Views> >()...)) reference;

        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

        typedef ptrdiff_t          difference_type;
        typedef void               pointer;
        typedef input_iterator_tag iterator_category;

        iterator() : m_func(0), m_its() {}

        iterator(const Func& _f, const iterator_tuple& _its)
            : m_func(&_f), m_its(_its) {}

        const iterator_tuple& iters() const { return m_its; }

        reference operator*() const
        { return m_call(make_index_sequence<sizeof...(Views)>()); }

        iterator& operator++() { ops::advance(m_its); return *this; }

        iterator  operator++(int) { iterator t = *this; ++(*this); return t; }

        friend bool operator==(const iterator& _a, const iterator& _b)
        { return _a.m_its == _b.m_its; }

        friend bool operator!=(const iterator& _a, const iterator& _b)
        { return !(_a.m_its == _b.m_its); }

        friend bool operator==(const iterator& _it, const sentinel& _s)
        { return ops::any_at_end(_it.m_its, _s.ends()); }

        friend bool operator==(const sentinel& _s, const iterator& _it)
        { return ops::any_at_end(_it.m_its, _s.ends()); }

        friend bool operator!=(const iterator& _it, const sentinel& _s)
        { return !ops::any_at_end(_it.m_its, _s.ends()); }

        friend bool operator!=(const sentinel& _s, const iterator& _it)
        { return !ops::any_at_end(_it.m_its, _s.ends()); }

    private:
        template<size_t... I>
        auto m_call(index_sequence<I...>) const
            -> decltype(re_std::invoke(re_std::declval<Func const&>(),
                                        *re_std::get<I>(re_std::declval<iterator_tuple const&>())...))
        { return re_std::invoke(*m_func, *re_std::get<I>(m_its)...); }

        const Func* m_func;
        iterator_tuple   m_its;
    };

    zip_transform_view() : m_func(), m_views() {}

    zip_transform_view(Func _f, Views... _views)
        : m_func(static_cast<Func&&>(_f)),
          m_views(static_cast<Views&&>(_views)...) {}

    iterator begin() { return iterator(m_func, m_make_begin(indices())); }

    sentinel end()   { return sentinel(m_make_end(indices())); }

private:
    template<size_t... I>
    iterator_tuple m_make_begin(index_sequence<I...>)
    { return iterator_tuple(ranges::begin(re_std::get<I>(m_views))...); }

    template<size_t... I>
    sentinel_tuple m_make_end(index_sequence<I...>)
    { return sentinel_tuple(ranges::end(re_std::get<I>(m_views))...); }

    Func            m_func;
    tuple<Views...> m_views;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_ZIP_TRANSFORM_VIEW_HPP
