/*******************************************************************************
* djinterp [re_std]                                                 zip_view.hpp
*
* zip_view view header:
*   zip_view - walks N ranges in lockstep, yielding a tuple of references.
*
*   IT ENDS AT THE SHORTEST RANGE, and that single rule is most of the design.
* The sentinel comparison is therefore "is ANY component at its end", not
* "are ALL components at their ends" - the second would run off the end of
* every range shorter than the longest one, which is undefined behaviour
* rather than a wrong answer.  There is a test for exactly this with ranges of
* differing length.
*
*   DEREFERENCING YIELDS A TUPLE OF REFERENCES, not of values, so writing
* through a zipped element mutates the underlying range.  That is what makes
* `zip(a, b)` usable as an output range and what makes zip + sort work.  It
* also means value_type and reference are DIFFERENT types - tuple<T...> versus
* tuple<T&...> - which is why the iterator declares both rather than deriving
* one from the other.
*
*   COMPONENT ITERATORS ARE ADVANCED IN LOCKSTEP by a recursive helper rather
* than an index_sequence fold, because a fold expression is C++17 and this
* header reaches C++11.
*
*   STD IS C++23; re_std IS C++11 - a twelve-year back-port. The adaptor needs
* variadic templates and a tuple, both C++11; std was late because <ranges>
* itself was.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::zip_view, part of re_std's <ranges>; it
* needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/zip_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_ZIP_VIEW_HPP
#define RE_STD_RANGES_ZIP_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"        // remove_reference
#include "../utility/utility.hpp"                // index_sequence, operator
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../tuple/tuple.hpp"                    // tuple
#include "../tuple/tuple_get.hpp"                // get
#include "./view_interface.hpp"                  // view_interface
#include "../iterator/input_iterator_tag.hpp"    // input_iterator_tag
#include "./ranges_access.hpp"                   // begin, end
#include "./iterator_t.hpp"                      // iterator_t
#include "./range_reference_t.hpp"               // range_reference_t
#include "./sentinel_t.hpp"                      // sentinel_t


namespace re_std
{
namespace ranges
{

namespace internal
{

    // zip_ops
    //   struct: lockstep operations over a tuple of component iterators.
    // Recursive rather than a fold expression, which would need C++17.
    template<size_t Index, size_t Count>
    struct zip_ops
    {
        template<typename Its, typename Sents>
        static bool any_at_end(const Its& _its, const Sents& _sents)
        {
            //   ANY, not all - see the header note.
            return (re_std::get<Index>(_its) == re_std::get<Index>(_sents))
                || zip_ops<Index + 1, Count>::any_at_end(_its, _sents);
        }

        template<typename Its>
        static void advance(Its& _its)
        {
            ++re_std::get<Index>(_its);
            zip_ops<Index + 1, Count>::advance(_its);
        }
    };

    template<size_t Count>
    struct zip_ops<Count, Count>
    {
        template<typename Its, typename Sents>
        static bool any_at_end(const Its&, const Sents&) { return false; }

        template<typename Its>
        static void advance(Its&) { return; }
    };

}  // internal

// zip_view
//   class: N ranges walked in lockstep.
template<typename... Views>
class zip_view : public view_interface<zip_view<Views...> >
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

        explicit sentinel(const sentinel_tuple& _ends) : m_ends(_ends) {}

        const sentinel_tuple& ends() const { return m_ends; }

    private:
        sentinel_tuple m_ends;
    };

    class iterator
    {
    public:
        //   value_type and reference DIFFER - tuple of values versus tuple of
        // references. Declaring both is what lets algorithms copy an element
        // out while still writing through the iterator.
        typedef tuple<typename remove_reference<
                    range_reference_t<Views> >::type...> value_type;

        typedef tuple<range_reference_t<Views>...>       reference;
        typedef ptrdiff_t                                 difference_type;
        typedef void                                      pointer;
        typedef input_iterator_tag                        iterator_category;

        iterator() : m_its() {}

        explicit iterator(const iterator_tuple& _its) : m_its(_its) {}

        const iterator_tuple& iters() const { return m_its; }

        reference operator*() const
        { return m_deref(make_index_sequence<sizeof...(Views)>()); }

        iterator& operator++() { ops::advance(m_its); return *this; }

        iterator  operator++(int) { iterator t = *this; ++(*this); return t; }

        //   HIDDEN FRIENDS, not namespace-scope templates. A non-member
        // template taking `typename zip_view<Views...>::iterator` puts
        // Views in a NON-DEDUCED context, so it can never be called - the
        // first draft did exactly that and silently had no comparison
        // operators at all. Defining them inside the class sidesteps
        // deduction entirely and keeps them findable by ADL.
        friend bool operator==(const iterator& _a, const iterator& _b)
        { return _a.m_its == _b.m_its; }

        friend bool operator!=(const iterator& _a, const iterator& _b)
        { return !(_a.m_its == _b.m_its); }

        //   the shortest-range rule.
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
        tuple<range_reference_t<Views>...> m_deref(index_sequence<I...>) const
        { return tuple<range_reference_t<Views>...>(*re_std::get<I>(m_its)...); }

        iterator_tuple m_its;
    };

    zip_view() : m_views() {}

    explicit zip_view(Views... _views)
        : m_views(static_cast<Views&&>(_views)...) {}

    iterator begin() { return iterator(m_make_begin(indices())); }

    sentinel end()   { return sentinel(m_make_end(indices())); }

private:
    template<size_t... I>
    iterator_tuple m_make_begin(index_sequence<I...>)
    { return iterator_tuple(ranges::begin(re_std::get<I>(m_views))...); }

    template<size_t... I>
    sentinel_tuple m_make_end(index_sequence<I...>)
    { return sentinel_tuple(ranges::end(re_std::get<I>(m_views))...); }

    tuple<Views...> m_views;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_ZIP_VIEW_HPP
