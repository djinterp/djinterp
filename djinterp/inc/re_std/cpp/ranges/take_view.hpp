/*******************************************************************************
* djinterp [re_std]                                                take_view.hpp
*
* take_view, and views::take:
*   The first elements of a range, as many as are asked for, or as there are
* where that is fewer.
*   views::take of what can itself be made shorter gives that: an iota_view, a
* repeat_view, a subrange, a span, a string_view and an empty_view stay what
* they are.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::take_view and re_std::views::take,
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
* path:      /inc/re_std/cpp/ranges/take_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_TAKE_VIEW_HPP
#define RE_STD_RANGES_TAKE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/counted_iterator.hpp"  // counted_iterator
#include "../iterator/default_sentinel.hpp"  // default_sentinel_t
#include "../iterator/iterator_checks.hpp"   // is_sentinel_for and its kin
#include "../optional/in_place.hpp"          // in_place, in_place_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/forward.hpp"            // forward
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./range_shortened.hpp"             // take_made
#include "./range_size_t.hpp"                // range_size_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./view_interface.hpp"              // view_interface


namespace re_std
{

namespace internal
{

    // take_way
    //   trait: how the first elements of a Range are given: 3 by its own
    // iterators, 2 and 1 by such as count to a number that is known, 0 by such
    // as count, and an end that may come earlier. Asked of what is a range
    // alone.
    template<typename Range,
             bool     IsRange = is_range<Range>::value>
    struct take_way
    {};

    // take_way<Range, true>
    //   trait: the way, and the types of the two.
    template<typename Range>
    struct take_way<Range, true>
    {
        // type
        //   type: the way, as a number's type.
        typedef integral_constant<
            int,
            ( is_sized_range<Range>::value
              ? ( is_random_access_range<Range>::value ? 3 : 2 )
              : ( is_sized_sentinel_for<ranges::sentinel_t<Range>,
                                        ranges::iterator_t<Range> >::value
                  ? 1
                  : 0 ) )> type;

        // iterator
        //   type: the iterator's.
        typedef typename conditional<
            (type::value == 3),
            ranges::iterator_t<Range>,
            counted_iterator<ranges::iterator_t<Range> > >::type iterator;

        // sentinel
        //   type: the end's; Last where it may come earlier.
        template<typename Last>
        using sentinel = typename conditional<
            (type::value == 3),
            ranges::iterator_t<Range>,
            typename conditional<(type::value == 0),
                                 Last,
                                 default_sentinel_t>::type>::type;
    };

    // is_end_of_other
    //   trait: whether a sentinel is the end for a Range's iterators; no, where
    // Range is none.
    template<typename Sent,
             typename Range,
             bool     IsRange = is_range<Range>::value>
    struct is_end_of_other
        : false_type
    {};

    // is_end_of_other<Sent, Range, true>
    //   trait: asks.
    template<typename Sent,
             typename Range>
    struct is_end_of_other<Sent, Range, true>
        : is_sentinel_for<Sent, ranges::iterator_t<Range> >
    {};

}  // internal

namespace ranges
{

// take_view
//   class: the first elements of a View, as many as are asked for, or as there
// are.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value))
#endif
class take_view
    : public view_interface<take_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    template<bool IsConst>
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    take_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base(),
          m_count(0)
    {}

    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base   the view.
     * @param[in] _count  how many elements at most.
     */
    RE_STD_CONSTEXPR explicit
    take_view(
        View                     _base,
        range_difference_t<View> _count
    )
        : m_base(re_std::move(_base)),
          m_count(_count)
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
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::take_way<Base>::iterator
    begin()
    {
        return begin_by<Base>(
            m_base,
            typename re_std::internal::take_way<Base>::type());
    }

    /**
     * @brief Gives an iterator to the first element, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::take_way<Base>::iterator
    begin() const
    {
        return begin_by<Base>(
            m_base,
            typename re_std::internal::take_way<Base>::type());
    }

    /**
     * @brief Gives the end.
     *
     * @return an iterator, or a sentinel for one.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::take_way<Base>::template sentinel<
        sentinel<false> >
    end()
    {
        return end_by<false>(m_base,
                             typename re_std::internal::take_way<Base>::type());
    }

    /**
     * @brief Gives the end, of a const one.
     *
     * @return an iterator, or a sentinel for one.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::take_way<Base>::template sentinel<
        sentinel<true> >
    end() const
    {
        return end_by<true>(m_base,
                            typename re_std::internal::take_way<Base>::type());
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_size_t<Base>
    size()
    {
        return least_of(ranges::size(m_base));
    }

    /**
     * @brief Says how many elements there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_size_t<Base>
    size() const
    {
        return least_of(ranges::size(m_base));
    }

    /**
     * @brief Says about how many elements there are: no more than are asked
     *        for.
     *
     * @return about how many.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<View> >::type
    reserve_hint()
    {
        return hint_by(m_base,
                       re_std::internal::is_approximately_sized_range<Base>());
    }

    /**
     * @brief Says about how many elements there are: no more than are asked
     *        for, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<View> >::type
    reserve_hint() const
    {
        return hint_by(m_base,
                       re_std::internal::is_approximately_sized_range<Base>());
    }

private:
    // counted
    //   type: an iterator that counts how many elements it may still give.
    template<typename Base>
    using counted = counted_iterator<iterator_t<Base> >;

    /**
     * @brief Gives the lesser of the number of elements and the number that is
     *        asked for.
     *
     * @param[in] _size  how many the view has.
     * @return the lesser.
     */
    template<typename Size>
    RE_STD_CONSTEXPR
    Size
    least_of(
        Size _size
    ) const
    {
        return ( (_size < static_cast<Size>(m_count))
                 ? _size
                 : static_cast<Size>(m_count) );
    }

    /**
     * @brief Gives the begin of a view whose every element is a step away: its
     *        own.
     *
     * @param[in] _base  the view.
     * @return an iterator.
     */
    template<typename Base>
    RE_STD_CONSTEXPR
    iterator_t<Base>
    begin_by(
        Base& _base,
        integral_constant<int, 3>
    ) const
    {
        return ranges::begin(_base);
    }

    /**
     * @brief Gives the begin of one that says how many there are: counts to the
     *        lesser number.
     *
     * @param[in] _base  the view.
     * @return an iterator.
     */
    template<typename Base>
    RE_STD_CONSTEXPR
    counted<Base>
    begin_by(
        Base& _base,
        integral_constant<int, 2>
    ) const
    {
        return counted<Base>(
            ranges::begin(_base),
            static_cast<range_difference_t<Base> >(
                least_of(ranges::size(_base))));
    }

    /**
     * @brief Gives the begin of one whose end tells how far it is.
     *
     * @param[in] _base  the view.
     * @return an iterator.
     */
    template<typename Base>
    RE_STD_CONSTEXPR_CPP14
    counted<Base>
    begin_by(
        Base& _base,
        integral_constant<int, 1>
    ) const
    {
        iterator_t<Base> first = ranges::begin(_base);
        const range_difference_t<Base> all = ranges::end(_base) - first;

        return counted<Base>(re_std::move(first),
                             ( (all < m_count) ? all : m_count ));
    }

    /**
     * @brief Gives the begin of any other: counts to the number asked for.
     *
     * @param[in] _base  the view.
     * @return an iterator.
     */
    template<typename Base>
    RE_STD_CONSTEXPR
    counted<Base>
    begin_by(
        Base& _base,
        integral_constant<int, 0>
    ) const
    {
        return counted<Base>(ranges::begin(_base), m_count);
    }

    /**
     * @brief Gives the end of a view whose every element is a step away.
     *
     * @param[in] _base  the view.
     * @return an iterator.
     */
    template<bool     IsConst,
             typename Base>
    RE_STD_CONSTEXPR
    iterator_t<Base>
    end_by(
        Base& _base,
        integral_constant<int, 3>
    ) const
    {
        return (ranges::begin(_base) +
                static_cast<range_difference_t<Base> >(
                    least_of(ranges::size(_base))));
    }

    /**
     * @brief Gives the end of one that counts.
     *
     * @return a sentinel.
     */
    template<bool     IsConst,
             typename Base>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end_by(
        Base&,
        integral_constant<int, 2>
    ) const
    {
        return default_sentinel_t();
    }

    /**
     * @brief Gives the end of one that counts.
     *
     * @return a sentinel.
     */
    template<bool     IsConst,
             typename Base>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end_by(
        Base&,
        integral_constant<int, 1>
    ) const
    {
        return default_sentinel_t();
    }

    /**
     * @brief Gives the end of one that counts, and may end earlier.
     *
     * @param[in] _base  the view.
     * @return a sentinel.
     */
    template<bool     IsConst,
             typename Base>
    RE_STD_CONSTEXPR
    sentinel<IsConst>
    end_by(
        Base& _base,
        integral_constant<int, 0>
    ) const
    {
        return sentinel<IsConst>(ranges::end(_base));
    }

    /**
     * @brief Says about how many, by what the view says.
     *
     * @param[in] _base  the view.
     * @return about how many.
     */
    template<typename Base>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<View> >::type
    hint_by(
        Base& _base,
        true_type
    ) const
    {
        const range_difference_t<View> all =
            static_cast<range_difference_t<View> >(ranges::reserve_hint(_base));

        return static_cast<
            typename make_unsigned<range_difference_t<View> >::type>(
            ( (all < m_count) ? all : m_count ));
    }

    /**
     * @brief Says as many as are asked for.
     *
     * @return that.
     */
    template<typename Base>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<View> >::type
    hint_by(
        Base&,
        false_type
    ) const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<View> >::type>(m_count);
    }

    View                     m_base;
    range_difference_t<View> m_count;
};

// take_view::sentinel
//   class: the end of a view that has none that tells how far it is.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value))
#endif
template<bool IsConst>
class take_view<View>::sentinel
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class sentinel;

    friend take_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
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
                   (is_convertible<sentinel_t<View>,
                                   sentinel_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel(
        sentinel<WasConst> _other
    )
        : m_end(re_std::move(_other.m_end))
    {}

    /**
     * @brief Gives the view's end.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    sentinel_t<Base>
    base() const
    {
        return m_end;
    }

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it has given as many as it may, or is at the end of the
     *         view.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const counted_iterator<iterator_t<Base> >& _a,
        const sentinel&                            _b
    )
    {
        return ( (_a.count() == 0) ||
                 (static_cast<bool>(_a.base() == _b.m_end)) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if it has given as many as it may, or is at the end of the
     *         view.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&                            _a,
        const counted_iterator<iterator_t<Base> >& _b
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
        const counted_iterator<iterator_t<Base> >& _a,
        const sentinel&                            _b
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
        const sentinel&                            _a,
        const counted_iterator<iterator_t<Base> >& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @param[in] _b  the end.
     * @return true if it has given as many as it may, or is at the end of the
     *         view.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const counted_iterator<iterator_t<
        re_std::internal::maybe_const<OtherConst, View> > >& _a,
        const sentinel&                                          _b
    )
    {
        return ( (_a.count() == 0) ||
                 (static_cast<bool>(_a.base() == _b.m_end)) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @return true if it has given as many as it may, or is at the end of the
     *         view.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&                                          _a,
        const counted_iterator<iterator_t<
        re_std::internal::maybe_const<OtherConst, View> > >& _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const counted_iterator<iterator_t<
        re_std::internal::maybe_const<OtherConst, View> > >& _a,
        const sentinel&                                          _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @return the opposite.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&                                          _a,
        const counted_iterator<iterator_t<
        re_std::internal::maybe_const<OtherConst, View> > >& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of the view's end.
     *
     * @param[in] _end  that.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        sentinel_t<Base> _end
    )
        : m_end(re_std::move(_end))
    {}

    sentinel_t<Base> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
take_view(
    Range&&,
    range_difference_t<Range>
) -> take_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::take_view;

// enable_borrowed_range<take_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::take_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // take_fn
    //   struct: views::take.
    struct take_fn
    {
        /**
         * @brief Makes a view of the first elements of a range.
         *
         * @param[in] _range  the range, forwarded.
         * @param[in] _count  how many at most.
         * @return the view: the range itself, shortened, where that can be, as
         *         an iota_view, a subrange, a span and a string_view can.
         */
        template<typename Range,
                 typename Given,
                 typename enable_if<
                     conjunction<
                         is_viewable_range<Range>,
                         is_convertible<Given,
                                        range_count_of<Range> > >::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        typename take_made<Range>::type
        operator()(
            Range&& _range,
            Given&& _count
        ) const
        {
            return take_made<Range>::first(
                re_std::forward<Range>(_range),
                static_cast<ranges::range_difference_t<Range> >(
                    re_std::forward<Given>(_count)));
        }

        /**
         * @brief Keeps the number, for a range that comes after a |.
         *
         * @param[in] _count  how many at most.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<take_fn, Given>
        operator()(
            Given&& _count
        ) const
        {
            return adaptor_bound_to<take_fn, Given>(
                in_place,
                re_std::forward<Given>(_count));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // take
    //   object: makes a view of the first elements of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::take_fn take{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TAKE_VIEW_HPP
