/*******************************************************************************
* djinterp [re_std]                                               slide_view.hpp
*
* slide_view, and views::slide:
*   Each so many elements of a range that are beside one another, each a view: a
* window that slides on by one, for a moving average (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::slide_view and re_std::views::slide,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/slide_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_SLIDE_VIEW_HPP
#define RE_STD_RANGES_SLIDE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"    // compares_equal, is_copyable
#include "../iterator/iterator_checks.hpp"   // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"  // ranges::advance, next
#include "../optional/in_place.hpp"          // in_place, in_place_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/forward.hpp"            // forward
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./counted.hpp"                     // views::counted
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./non_propagating_cache.hpp"       // non_propagating_cache
#include "./range_adaptor_closure.hpp"       // range_adaptor_closure
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./view_interface.hpp"              // view_interface
#include "./view_iterator_tags.hpp"          // the tags of a view's iterators

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/three_way_comparable.hpp"  // three_way_comparable
#endif


namespace re_std
{

namespace internal
{

    // slide_way
    //   trait: what a slide_view of a Base remembers: 0 nothing, for each end
    // is had at once; 1 where the last window begins, for the range has an
    // iterator for its end and goes backwards; 2 where the first window ends.
    template<typename Base>
    struct slide_way
        : integral_constant<
              int,
              ( ( (is_random_access_range<Base>::value) &&
                  (is_sized_range<Base>::value) )
                ? 0
                : ( ( (is_bidirectional_range<Base>::value) &&
                      (is_common_range<Base>::value) )
                    ? 1
                    : 2 ) )>
    {};

    // is_slid_const
    //   trait: whether a const view is gone through without remembering.
    template<typename Base>
    struct is_slid_const
        : integral_constant<bool,
                            ( (is_random_access_range<Base>::value) &&
                              (is_sized_range<Base>::value) )>
    {};

}  // internal

namespace ranges
{

// slide_view
//   class: each so many elements of a View that are beside one another, each a
// view: a window that slides on by one.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_forward_range<View>::value))
#endif
class slide_view
    : public view_interface<slide_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_forward_range<View>::value,
        "re_std::ranges::slide_view: the view is gone through more than once");

    template<bool IsConst>
    class iterator;

    class sentinel;

    // way
    //   type: what is remembered of the view.
    typedef re_std::internal::slide_way<View> way;

public:
    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base   the view.
     * @param[in] _count  how many elements a window has; more than 0.
     */
    RE_STD_CONSTEXPR explicit
    slide_view(
        View                     _base,
        range_difference_t<View> _count
    )
        : m_base(re_std::move(_base)),
          m_count(_count),
          m_edge()
    {}

    /**
     * @brief Gives the view that it is made of.
     *
     * @return a copy of it.
     */
    template<typename Kept = View,
             typename enable_if<is_copy_constructible<Kept>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    Kept
    base() const&
    {
        return m_base;
    }

    /**
     * @brief Gives the view that it is made of, moved.
     *
     * @return the view.
     */
    RE_STD_CONSTEXPR_CPP14
    View
    base() &&
    {
        return re_std::move(m_base);
    }

    /**
     * @brief Gives an iterator to the first window.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 !( (re_std::internal::is_simple_view<Base>::value) &&
                    (re_std::internal::is_slid_const<const Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    begin()
    {
        return iterator<false>(first_window(
            integral_constant<int, way::value>()));
    }

    /**
     * @brief Gives an iterator to the first window of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_slid_const<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(ranges::begin(m_base), m_count);
    }

    /**
     * @brief Gives the end, as an iterator, where that is had at once.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!( (re_std::internal::is_simple_view<Base>::value) &&
                    (re_std::internal::is_slid_const<const Base>::value) )) &&
                   ((re_std::internal::slide_way<Base>::value == 0)) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(
            ranges::begin(m_base) +
                static_cast<range_difference_t<View> >(size()),
            m_count);
    }

    /**
     * @brief Gives the end, as an iterator: where the last window begins, which
     *        is looked for once, and one more.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!( (re_std::internal::is_simple_view<Base>::value) &&
                    (re_std::internal::is_slid_const<const Base>::value) )) &&
                   ((re_std::internal::slide_way<Base>::value == 1)) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        if (!m_edge.has_value())
        {
            m_edge.emplace(ranges::prev(ranges::end(m_base),
                                        static_cast<range_difference_t<View> >(
                                            m_count - 1),
                                        ranges::begin(m_base)));
        }

        return iterator<false>(*m_edge, m_count);
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!( (re_std::internal::is_simple_view<Base>::value) &&
                    (re_std::internal::is_slid_const<const Base>::value) ))  &&
                   ((re_std::internal::slide_way<Base>::value == 2))         &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    end()
    {
        return iterator<false>(ranges::end(m_base),
                               ranges::end(m_base),
                               m_count);
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!( (re_std::internal::is_simple_view<Base>::value) &&
                    (re_std::internal::is_slid_const<const Base>::value) ))  &&
                   ((re_std::internal::slide_way<Base>::value == 2))         &&
                   (!re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel
    end()
    {
        return sentinel(ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_slid_const<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(
            ranges::begin(m_base) +
                static_cast<range_difference_t<Base> >(size()),
            m_count);
    }

    /**
     * @brief Says how many windows there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    size()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            windows(static_cast<
                range_difference_t<Base> >(ranges::size(m_base)),
                    static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says how many windows there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    size() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            windows(static_cast<
                range_difference_t<Base> >(ranges::size(m_base)),
                    static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many windows there are.
     *
     * @return about how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            windows(static_cast<range_difference_t<Base> >(
                ranges::reserve_hint(m_base)),
                    static_cast<range_difference_t<Base> >(m_count)));
    }

    /**
     * @brief Says about how many windows there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Base> >::type
    reserve_hint() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Base> >::type>(
            windows(static_cast<range_difference_t<Base> >(
                ranges::reserve_hint(m_base)),
                    static_cast<range_difference_t<Base> >(m_count)));
    }

private:
    /**
     * @brief Says how many windows some elements have.
     *
     * @param[in] _all    how many elements there are.
     * @param[in] _count  how many a window has.
     * @return how many.
     */
    template<typename Number>
    static RE_STD_CONSTEXPR
    Number
    windows(
        Number _all,
        Number _count
    )
    {
        return ( (_all < _count)
                 ? static_cast<Number>(0)
                 : static_cast<Number>(_all - _count + 1) );
    }

    /**
     * @brief Has the first window, where its end is not asked for.
     *
     * @return an iterator.
     */
    template<int Way>
    RE_STD_CONSTEXPR_CPP14
    iterator<false>
    first_window(
        integral_constant<int, Way>
    )
    {
        return iterator<false>(ranges::begin(m_base), m_count);
    }

    /**
     * @brief Has the first window: its last element is looked for once.
     *
     * @return an iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator<false>
    first_window(
        integral_constant<int, 2>
    )
    {
        if (!m_edge.has_value())
        {
            m_edge.emplace(ranges::next(ranges::begin(m_base),
                                        static_cast<range_difference_t<View> >(
                                            m_count - 1),
                                        ranges::end(m_base)));
        }

        return iterator<false>(ranges::begin(m_base), *m_edge, m_count);
    }

    // edge_cache
    //   type: room for what is remembered; none, where there is no need.
    typedef typename conditional<
        (way::value == 0),
        re_std::internal::no_cache,
        re_std::internal::non_propagating_cache<iterator_t<View> > >::type
        edge_cache;

    View                     m_base;
    range_difference_t<View> m_count;
    edge_cache               m_edge;
};

// slide_view::iterator
//   class: slides on by one element.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_forward_range<View>::value))
#endif
template<bool IsConst>
class slide_view<View>::iterator
    : public re_std::internal::category_member<
          true,
          re_std::internal::input_category>
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    // has_last
    //   type: whether it has an iterator to the last element of the window as
    // well.
    typedef integral_constant<
        bool,
        (re_std::internal::slide_way<Base>::value == 2)> has_last;

    template<bool>
    friend class iterator;

    friend slide_view;

    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: as the view's.
    typedef typename re_std::internal::traversal_tag<Base>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename re_std::internal::counted_view<iterator_t<Base> >::type
        value_type;
    typedef range_difference_t<Base> difference_type;
    typedef typename re_std::internal::counted_view<iterator_t<Base> >::type
        reference;
    typedef void pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        is_nothrow_default_constructible<
            iterator_t<Base> >::value)
        : m_current(),
          m_last(),
          m_count(0)
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)    &&
                   (!WasConst)  &&
                   (is_convertible<iterator_t<View>,
                                iterator_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_current(re_std::move(_other.m_current)),
          m_last(),
          m_count(_other.m_count)
    {}

    /**
     * @brief Gives the window.
     *
     * @return a view of its elements.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return views::counted(m_current, m_count);
    }

    /**
     * @brief Goes to the next window.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        ++m_current;
        last_on(has_last());

        return *this;
    }

    /**
     * @brief Goes to the next window.
     *
     * @return one that is where this one was.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator++(
        int
    )
    {
        iterator old(*this);

        ++*this;

        return old;
    }

    /**
     * @brief Goes back to the window before.
     *
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        --m_current;
        last_back(has_last());

        return *this;
    }

    /**
     * @brief Goes back to the window before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_bidirectional_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator--(
        int
    )
    {
        iterator old(*this);

        --*this;

        return old;
    }

    /**
     * @brief Goes on by some windows.
     *
     * @param[in] _count  how many; back, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator+=(
        difference_type _count
    )
    {
        m_current += _count;
        last_by(_count, has_last());

        return *this;
    }

    /**
     * @brief Goes back by some windows.
     *
     * @param[in] _count  how many; on, where it is less than 0.
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator-=(
        difference_type _count
    )
    {
        m_current -= _count;
        last_by(-_count, has_last());

        return *this;
    }

    /**
     * @brief Gives an element by its distance.
     *
     * @param[in] _count  the distance.
     * @return what the iterator there gives.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    value_type
    operator[](
        difference_type _count
    ) const
    {
        return views::counted(m_current + _count, m_count);
    }

    /**
     * @brief Gives an iterator some windows on.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator+(
        iterator        _at,
        difference_type _count
    )
    {
        _at += _count;

        return _at;
    }

    /**
     * @brief Gives an iterator some windows on.
     *
     * @param[in] _count  how many elements.
     * @param[in] _at     the iterator.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator+(
        difference_type _count,
        iterator        _at
    )
    {
        _at += _count;

        return _at;
    }

    /**
     * @brief Gives an iterator some windows earlier.
     *
     * @param[in] _at     the iterator.
     * @param[in] _count  how many elements.
     * @return that one.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    iterator
    operator-(
        iterator        _at,
        difference_type _count
    )
    {
        _at -= _count;

        return _at;
    }

    /**
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return _a.is_at(_b, has_last());
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether two iterators are not.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator<(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_current < _b.m_current);
    }

    /**
     * @brief Says whether an iterator comes after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_b < _a);
    }

    /**
     * @brief Says whether an iterator does not come after another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does not.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator<=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_b < _a);
    }

    /**
     * @brief Says whether an iterator does not come before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if it does not.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_random_access_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator>=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a < _b);
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return their order.
     */
    template<typename Held = Base,
             typename enable_if<
                 ( (re_std::internal::is_random_access_range<Held>::value) &&
                   (three_way_comparable<iterator_t<Held> >) ),
                 int>::type = 0>
    friend constexpr
    auto
    operator<=>(
        const iterator& _a,
        const iterator& _b
    )
    {
        return (_a.m_current <=> _b.m_current);
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how far two iterators are apart.
     *
     * @param[in] _a  the one that is reached.
     * @param[in] _b  the one that is begun at.
     * @return how many elements.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     iterator_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    difference_type
    operator-(
        const iterator& _a,
        const iterator& _b
    )
    {
        return _a.after(_b, has_last());
    }

private:
    /**
     * @brief Makes one of where a window begins, and how many elements it has.
     *
     * @param[in] _current  where.
     * @param[in] _count    how many.
     */
    RE_STD_CONSTEXPR
    iterator(
        iterator_t<Base>         _current,
        range_difference_t<Base> _count
    )
        : m_current(re_std::move(_current)),
          m_last(),
          m_count(_count)
    {}

    /**
     * @brief Makes one of where a window begins, its last element, and how many
     *        it has.
     *
     * @param[in] _current  where it begins.
     * @param[in] _last     the last element.
     * @param[in] _count    how many.
     */
    RE_STD_CONSTEXPR
    iterator(
        iterator_t<Base>         _current,
        iterator_t<Base>         _last,
        range_difference_t<Base> _count
    )
        : m_current(re_std::move(_current)),
          m_last(re_std::move(_last)),
          m_count(_count)
    {}

    /**
     * @brief Has the last element go on too.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_on(
        true_type
    )
    {
        ++m_last;

        return;
    }

    /**
     * @brief There is none.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_on(
        false_type
    )
    {
        return;
    }

    /**
     * @brief Has the last element go back too.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_back(
        true_type
    )
    {
        --m_last;

        return;
    }

    /**
     * @brief There is none.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_back(
        false_type
    )
    {
        return;
    }

    /**
     * @brief Has the last element go on too, by some.
     *
     * @param[in] _count  how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_by(
        difference_type _count,
        true_type
    )
    {
        m_last += _count;

        return;
    }

    /**
     * @brief There is none.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    last_by(
        difference_type,
        false_type
    )
    {
        return;
    }

    /**
     * @brief Compares the last elements: a window that is past the end has
     *        none.
     *
     * @param[in] _other  the other one.
     * @return true if they are equal.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator& _other,
        true_type
    ) const
    {
        return static_cast<bool>(m_last == _other.m_last);
    }

    /**
     * @brief Compares where the windows begin.
     *
     * @param[in] _other  the other one.
     * @return true if they are equal.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator& _other,
        false_type
    ) const
    {
        return static_cast<bool>(m_current == _other.m_current);
    }

    /**
     * @brief Says how far the last elements are apart.
     *
     * @param[in] _other  the one that is begun at.
     * @return how many windows.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    difference_type
    after(
        const iterator& _other,
        true_type
    ) const
    {
        return (m_last - _other.m_last);
    }

    /**
     * @brief Says how far the begins of the windows are apart.
     *
     * @param[in] _other  the one that is begun at.
     * @return how many windows.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    difference_type
    after(
        const iterator& _other,
        false_type
    ) const
    {
        return (m_current - _other.m_current);
    }

    // no_last
    //   struct: what is in the place of the iterator to the last element, where
    // there is no need.
    struct no_last
    {
        /**
         * @brief Makes one.
         */
        RE_STD_CONSTEXPR
        no_last() RE_STD_NOEXCEPT
        {}
    };

    // last_iter
    //   type: that iterator, or nothing.
    typedef typename conditional<has_last::value,
                                 iterator_t<Base>,
                                 no_last>::type last_iter;

    iterator_t<Base>         m_current;
    last_iter                m_last;
    range_difference_t<Base> m_count;
};

// slide_view::sentinel
//   class: the end, where that is no iterator.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_forward_range<View>::value))
#endif
class slide_view<View>::sentinel
{
    friend slide_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<View>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
    {}

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if the window has no last element.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator<false>& _a,
        const sentinel&        _b
    )
    {
        return _b.is_past(_a);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if the window has no last element.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&        _a,
        const iterator<false>& _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator<false>& _a,
        const sentinel&        _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&        _a,
        const iterator<false>& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says how far it is from an iterator to the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return how many elements.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<View>
    operator-(
        const sentinel&        _a,
        const iterator<false>& _b
    )
    {
        return _a.from(_b);
    }

    /**
     * @brief Says how far it is from the end back to an iterator.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return how many elements, less than 0.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_sized_sentinel_for<
                     sentinel_t<Held>,
                     iterator_t<Held> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    range_difference_t<View>
    operator-(
        const iterator<false>& _a,
        const sentinel&        _b
    )
    {
        return -(_b - _a);
    }

private:
    /**
     * @brief Makes one of the view's end.
     *
     * @param[in] _end  that.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        sentinel_t<View> _end
    )
        : m_end(re_std::move(_end))
    {}

    /**
     * @brief Says whether the last element of a window is the end.
     *
     * @param[in] _at  the iterator.
     * @return true if it is.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    bool
    is_past(
        const iterator<false>& _at
    ) const
    {
        return static_cast<bool>(_at.m_last == m_end);
    }

    /**
     * @brief Says how far it is from there to the end.
     *
     * @param[in] _at  the iterator.
     * @return how many windows.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    range_difference_t<View>
    from(
        const iterator<false>& _at
    ) const
    {
        return (m_end - _at.m_last);
    }

    sentinel_t<View> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
slide_view(
    Range&&,
    range_difference_t<Range>
) -> slide_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::slide_view;

// enable_borrowed_range<slide_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::slide_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // slide_fn
    //   struct: views::slide.
    struct slide_fn
    {
        /**
         * @brief Makes a view of each so many elements of a range that are
         *        beside one another.
         *
         * @param[in] _range  the range, forwarded.
         * @param[in] _count  how many elements a window has; more than 0.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_forward_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::slide_view<ranges::views::all_t<Range> >
        operator()(
            Range&&                           _range,
            ranges::range_difference_t<Range> _count
        ) const
        {
            return ranges::slide_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)),
                _count);
        }

        /**
         * @brief Keeps the number, for a range that comes after a |.
         *
         * @param[in] _count  how many elements a window has; more than 0.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<slide_fn, Given>
        operator()(
            Given&& _count
        ) const
        {
            return adaptor_bound_to<slide_fn, Given>(
                in_place,
                re_std::forward<Given>(_count));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // slide
    //   object: makes a view of each so many elements of a range that are
    // beside one another.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::slide_fn slide{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SLIDE_VIEW_HPP
