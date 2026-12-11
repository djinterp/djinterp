/*******************************************************************************
* djinterp [re_std]                                            adjacent_view.hpp
*
* adjacent_view view header:
*   adjacent_view<V, N> - every window of N consecutive elements of ONE range.
* adjacent_transform_view applies a callable to each window.
*
*   IT IS NOT zip OF A RANGE WITH ITSELF, and the difference is what makes it
* a separate type.  zip holds N iterators into N ranges, advanced in lockstep
* from a common start.  adjacent holds N iterators into ONE range, STAGGERED -
* the k'th starts k positions in - and advanced together.  The shapes look
* alike and the end conditions do not.
*
*   A RANGE SHORTER THAN N YIELDS NOTHING AT ALL.  Constructing begin() has to
* walk the last iterator N-1 positions forward, and if it hits the end on the
* way the view is empty.  That is checked during construction rather than
* inferred later, because for an input range there is no way to ask "how many
* are left" without consuming them.  A naive implementation that only compared
* the FIRST iterator against the end would happily yield a window running past
* the end of the range - undefined behaviour, not a wrong count.
*
*   THE END CONDITION IS ON THE LAST ITERATOR, not the first, for the same
* reason: the window is exhausted when its trailing edge reaches the end.
*
*   STD IS C++23; re_std IS C++11.
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::adjacent_view and
* re_std::adjacent_transform_view, part of re_std's <ranges>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/ranges/adjacent_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_ADJACENT_VIEW_HPP
#define RE_STD_RANGES_ADJACENT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"        // remove_cv, remove_reference
#include "../utility/utility.hpp"                // index_sequence, operator
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../tuple/tuple.hpp"                    // tuple
#include "../tuple/tuple_get.hpp"                // get
#include "../functional/invoke.hpp"              // invoke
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

    // repeat_tuple
    //   trait: tuple<Type, Type, ...> with Count members.  Needed because
    // adjacent's window is N copies of ONE reference type, which no pack
    // expansion over the view list can produce.
    template<typename Type, size_t Count, typename... Acc>
    struct repeat_tuple : repeat_tuple<Type, Count - 1, Type, Acc...> {};

    template<typename Type, typename... Acc>
    struct repeat_tuple<Type, 0, Acc...>
    { typedef tuple<Acc...> type; };

    // adjacent_result
    //   trait: the type of f applied to Count copies of Ref.  Needed
    // because the window is N repeats of ONE type, and there is no pack to
    // expand - the same reason repeat_tuple exists, but yielding a call
    // result rather than a tuple.
    template<typename Func, typename Ref, size_t Count, typename... Acc>
    struct adjacent_result
        : adjacent_result<Func, Ref, Count - 1, Ref, Acc...> {};

    template<typename Func, typename Ref, typename... Acc>
    struct adjacent_result<Func, Ref, 0, Acc...>
    {
        typedef decltype(re_std::invoke(declval<const Func&>(),
                                        declval<Acc>()...)) type;
    };

}  // internal

// adjacent_view
//   class: sliding windows of N consecutive elements.
template<typename View, size_t Count>
class adjacent_view : public view_interface<adjacent_view<View, Count> >
{
    typedef iterator_t<View> base_iterator;
    typedef sentinel_t<View> base_sentinel;

public:
    typedef typename internal::repeat_tuple<
        range_reference_t<View>, Count>::type window_type;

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
        typedef window_type        reference;
        typedef window_type        value_type;
        typedef ptrdiff_t          difference_type;
        typedef void               pointer;
        typedef input_iterator_tag iterator_category;

        iterator() : m_valid(false) {}

        //   staggered construction. If the range runs out before the window
        // is filled, the iterator is marked invalid and compares equal to the
        // sentinel immediately - see the header note.
        iterator(base_iterator _first, const base_sentinel& _last) : m_valid(true)
        {
            //   fill the window one position at a time, checking BEFORE each
            // store. If the range runs out first the window can never be
            // formed and the iterator is born equal to the sentinel.
            base_iterator it = _first;
            for (size_t i = 0; i < Count; ++i)
            {
                if (it == _last) { m_valid = false; break; }
                m_its[i] = it;
                ++it;
            }
        }

        bool valid() const { return m_valid; }

        //   the TRAILING edge decides exhaustion.
        const base_iterator& last_iter() const { return m_its[Count - 1]; }

        reference operator*() const
        { return m_deref(make_index_sequence<Count>()); }

        iterator& operator++()
        {
            for (size_t i = 0; i < Count; ++i) { ++m_its[i]; }
            return *this;
        }

        iterator operator++(int) { iterator t = *this; ++(*this); return t; }

        friend bool operator==(const iterator& _a, const iterator& _b)
        { return _a.m_its[0] == _b.m_its[0]; }

        friend bool operator!=(const iterator& _a, const iterator& _b)
        { return !(_a.m_its[0] == _b.m_its[0]); }

        friend bool operator==(const iterator& _a, const sentinel& _s)
        { return !_a.m_valid || _a.m_its[Count - 1] == _s.base(); }

        friend bool operator==(const sentinel& _s, const iterator& _a)
        { return !_a.m_valid || _a.m_its[Count - 1] == _s.base(); }

        friend bool operator!=(const iterator& _a, const sentinel& _s)
        { return !(_a == _s); }

        friend bool operator!=(const sentinel& _s, const iterator& _a)
        { return !(_a == _s); }

    private:
        template<size_t... I>
        window_type m_deref(index_sequence<I...>) const
        { return window_type(*m_its[I]...); }

        base_iterator m_its[Count];
        bool      m_valid;
    };

    adjacent_view() : m_base() {}

    explicit adjacent_view(View _base) : m_base(static_cast<View&&>(_base)) {}

    iterator begin() { return iterator(ranges::begin(m_base), ranges::end(m_base)); }

    sentinel end()   { return sentinel(ranges::end(m_base)); }

private:
    View m_base;
};

// adjacent_transform_view
//   class: f applied to each window, as zip_transform is to zip.
template<typename View, typename Func, size_t Count>
class adjacent_transform_view
    : public view_interface<adjacent_transform_view<View, Func, Count> >
{
    typedef adjacent_view<View, Count> adjacent_type;

public:
    typedef typename adjacent_type::sentinel sentinel;

    class iterator
    {
    public:
        //   computed from the trait, not from decltype of a member function -
        // naming call() here would make the typedef refer to the class being
        // defined.
        typedef typename internal::adjacent_result<
            Func, range_reference_t<View>, Count>::type reference;

        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

        typedef ptrdiff_t          difference_type;
        typedef void               pointer;
        typedef input_iterator_tag iterator_category;

        iterator() : m_func(0), m_it() {}

        iterator(const Func& _f, const typename adjacent_type::iterator& _it)
            : m_func(&_f), m_it(_it) {}

        reference operator*() const { return m_call(make_index_sequence<Count>()); }

        iterator& operator++() { ++m_it; return *this; }

        iterator  operator++(int) { iterator t = *this; ++(*this); return t; }

        friend bool operator==(const iterator& _a, const iterator& _b)
        { return _a.m_it == _b.m_it; }

        friend bool operator!=(const iterator& _a, const iterator& _b)
        { return !(_a.m_it == _b.m_it); }

        friend bool operator==(const iterator& _a, const sentinel& _s)
        { return _a.m_it == _s; }

        friend bool operator==(const sentinel& _s, const iterator& _a)
        { return _a.m_it == _s; }

        friend bool operator!=(const iterator& _a, const sentinel& _s)
        { return !(_a.m_it == _s); }

        friend bool operator!=(const sentinel& _s, const iterator& _a)
        { return !(_a.m_it == _s); }

    private:
        template<size_t... I>
        reference m_call(index_sequence<I...>) const
        {
            typename adjacent_type::window_type w = *m_it;
            return re_std::invoke(*m_func, re_std::get<I>(w)...);
        }

        const Func*                    m_func;
        typename adjacent_type::iterator    m_it;
    };

    adjacent_transform_view() : m_func(), m_adjacent() {}

    adjacent_transform_view(View _base, Func _f)
        : m_func(static_cast<Func&&>(_f)),
          m_adjacent(static_cast<View&&>(_base)) {}

    iterator begin() { return iterator(m_func, m_adjacent.begin()); }

    sentinel end()   { return m_adjacent.end(); }

private:
    Func     m_func;
    adjacent_type m_adjacent;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_ADJACENT_VIEW_HPP
