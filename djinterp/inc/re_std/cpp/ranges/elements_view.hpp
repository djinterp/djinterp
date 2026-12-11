/*******************************************************************************
* djinterp [re_std]                                            elements_view.hpp
*
* elements_view view header:
*   elements_view<V, N> - projects each tuple-like element onto its N'th
* member.  keys_view and values_view are the N=0 and N=1 spellings.
*
*   WHY IT IS NOT JUST transform_view WITH A LAMBDA.
*   `r | transform([](auto& p){ return get<0>(p); })` returns by VALUE, which
* copies every key and makes the result read-only.  elements_view yields a
* REFERENCE into the underlying element, so `for (auto& k : keys(m)) k = ...`
* modifies the map's elements in place and no copy is made.  Preserving the
* reference is the entire reason this adaptor exists as its own type rather
* than as a convenience alias over transform.
*
*   THE REFERENCE TYPE IS COMPUTED, NOT ASSUMED.  It is whatever
* `get<N>(*base_iterator)` yields - which for a pair<const K, V>& is
* `const K&` for N=0 and `V&` for N=1, asymmetrically.  Hard-coding either
* would break the other, so the iterator derives it with decltype rather than
* naming a type.
*
*   STD IS C++20 (keys/values C++20, elements C++20); re_std IS C++11.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::elements_view, re_std::keys_view_of and
* re_std::values_view_of, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/elements_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_ELEMENTS_VIEW_HPP
#define RE_STD_RANGES_ELEMENTS_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"      // remove_cv, remove_reference
#include "../tuple/tuple.hpp"                  // tuple
#include "../tuple/tuple_get.hpp"              // get
#include "../utility/utility.hpp"              // operator
#include "./view_interface.hpp"                // view_interface
#include "../iterator/input_iterator_tag.hpp"  // input_iterator_tag
#include "./ranges_access.hpp"                 // begin, end
#include "./iterator_t.hpp"                    // iterator_t
#include "./sentinel_t.hpp"                    // sentinel_t


namespace re_std
{
namespace ranges
{

// elements_view
//   class: projects each element onto its N'th tuple member.
template<typename View, size_t Index>
class elements_view : public view_interface<elements_view<View, Index> >
{
    typedef iterator_t<View> base_iterator;
    typedef sentinel_t<View> base_sentinel;

public:
    class sentinel
    {
    public:
        sentinel() : m_end() {}

        explicit sentinel(const base_sentinel& _e) : m_end(_e) {}

        const base_sentinel& base() const { return m_end; }

    private:
        base_sentinel m_end;
    };

    class iterator
    {
    public:
        //   derived, not named: get<0> of a pair<const K,V>& is const K&
        // while get<1> is V&, so no single spelling covers both.
        typedef decltype(re_std::get<Index>(*declval<base_iterator&>())) reference;

        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

        typedef ptrdiff_t          difference_type;
        typedef void               pointer;
        typedef input_iterator_tag iterator_category;

        iterator() : m_it() {}

        explicit iterator(const base_iterator& _it) : m_it(_it) {}

        const base_iterator& base() const { return m_it; }

        reference operator*() const { return re_std::get<Index>(*m_it); }

        iterator& operator++() { ++m_it; return *this; }

        iterator  operator++(int) { iterator t = *this; ++(*this); return t; }

        friend bool operator==(const iterator& _a, const iterator& _b)
        { return _a.m_it == _b.m_it; }

        friend bool operator!=(const iterator& _a, const iterator& _b)
        { return !(_a.m_it == _b.m_it); }

        friend bool operator==(const iterator& _a, const sentinel& _s)
        { return _a.m_it == _s.base(); }

        friend bool operator==(const sentinel& _s, const iterator& _a)
        { return _a.m_it == _s.base(); }

        friend bool operator!=(const iterator& _a, const sentinel& _s)
        { return !(_a.m_it == _s.base()); }

        friend bool operator!=(const sentinel& _s, const iterator& _a)
        { return !(_a.m_it == _s.base()); }

    private:
        base_iterator m_it;
    };

    elements_view() : m_base() {}

    explicit elements_view(View _base) : m_base(static_cast<View&&>(_base)) {}

    iterator begin() { return iterator(ranges::begin(m_base)); }

    sentinel end()   { return sentinel(ranges::end(m_base)); }

private:
    View m_base;
};

//   keys_view / values_view are spellings, not separate types.
template<typename View> struct keys_view_of   { typedef elements_view<View, 0> type; };
template<typename View> struct values_view_of { typedef elements_view<View, 1> type; };

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_ELEMENTS_VIEW_HPP
