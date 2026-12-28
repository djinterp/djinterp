/*******************************************************************************
* djinterp [re_std]                                          range_shortened.hpp
*
* What views::take and views::drop make of a range:
*   A take_view or a drop_view; and of what can itself be made shorter that: an
* empty_view, an iota_view, a subrange, a repeat_view, a span and a string_view,
* re_std's or std's, the last two known by what they have.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/range_shortened.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_SHORTENED_HPP
#define RE_STD_RANGES_RANGE_SHORTENED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
#include "../iterator/unreachable_sentinel.hpp"  // unreachable_sentinel_t
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/declval.hpp"           // declval
#include "../utility/forward.hpp"           // forward
#include "./all.hpp"                        // views::all
#include "./empty_view.hpp"                 // empty_view
#include "./iota_view.hpp"                  // iota_view
#include "./range_checks.hpp"               // is_range and its kin
#include "./range_difference_t.hpp"         // range_difference_t
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./repeat_view.hpp"                // repeat_view
#include "./subrange.hpp"                   // subrange


namespace re_std
{

namespace ranges
{

    template<typename View>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires ((re_std::internal::is_view<View>::value))
    #endif
    class take_view;  // in take_view.hpp

    template<typename View>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires ((re_std::internal::is_view<View>::value))
    #endif
    class drop_view;  // in drop_view.hpp

}  // ranges

namespace internal
{

    // range_count_of
    //   type: the type of a number of elements of a Range.
    template<typename Range>
    using range_count_of = ranges::range_difference_t<Range>;

    // shorter
    //   trait: how what is given as a Range is made shorter where it is a Kept
    // that can be itself: not here, and a view is made of it.
    template<typename Range,
             typename Kept>
    struct shorter
    {
        // is_itself
        //   constant: whether it can.
        static constexpr bool is_itself = false;
    };

    // shorter<Range, empty_view<Type>>
    //   trait: a view of nothing stays what it is.
    template<typename Range,
             typename Type>
    struct shorter<Range, ranges::empty_view<Type> >
    {
        static constexpr bool is_itself = true;

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef ranges::empty_view<Type> type;
        typedef type                     rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range&,
            Count
        )
        {
            return type();
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        rest(
            Range&,
            Count
        )
        {
            return type();
        }
    };

    /**
     * @brief Gives the lesser of how many elements a range has and a number.
     *
     * @param[in] _range  the range.
     * @param[in] _count  the number.
     * @return the lesser.
     */
    template<typename Range,
             typename Count>
    RE_STD_CONSTEXPR
    Count
    least_count(
        Range& _range,
        Count  _count
    )
    {
        return ( (static_cast<Count>(ranges::ssize(_range)) < _count)
                 ? static_cast<Count>(ranges::ssize(_range))
                 : _count );
    }

    // shorter<Range, iota_view<Value, Bound>>
    //   trait: one that has an end, and goes there in a step.
    template<typename Range,
             typename Value,
             typename Bound>
    struct shorter<Range, ranges::iota_view<Value, Bound> >
    {
        static constexpr bool is_itself =
            ( (is_random_access_range<
                   ranges::iota_view<Value, Bound> >::value) &&
              (is_sized_range<ranges::iota_view<Value, Bound> >::value) );

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef ranges::iota_view<Value, Value> type;
        typedef ranges::iota_view<Value, Bound> rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range& _range,
            Count  _count
        )
        {
            return type(*ranges::begin(_range),
                        *(ranges::begin(_range) +
                          internal::least_count(_range, _count)));
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest(
            Range& _range,
            Count  _count
        )
        {
            return rest_type(ranges::begin(_range) +
                                 internal::least_count(_range, _count),
                             ranges::end(_range));
        }
    };

    // shorter<Range, subrange<Iter, Sent, Kind>>
    //   trait: one that is gone through in steps of any size.
    template<typename              Range,
             typename              Iter,
             typename              Sent,
             ranges::subrange_kind Kind>
    struct shorter<Range, ranges::subrange<Iter, Sent, Kind> >
    {
        static constexpr bool is_itself =
            ( (is_random_access_iterator<Iter>::value) &&
              (Kind == ranges::subrange_kind::sized) );

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef ranges::subrange<
            Iter,
            typename conditional<is_itself, Iter, Sent>::type,
            ( is_itself ? ranges::subrange_kind::sized : Kind )> type;
        typedef ranges::subrange<Iter, Sent, Kind> rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range& _range,
            Count  _count
        )
        {
            return type(ranges::begin(_range),
                        ranges::begin(_range) +
                            internal::least_count(_range, _count));
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest(
            Range& _range,
            Count  _count
        )
        {
            return rest_by(_range,
                           internal::least_count(_range, _count),
                           is_sized_sentinel_for<Sent, Iter>());
        }

    private:
        /**
         * @brief Gives the rest, by what is known of the end.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @param[in] _type   how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest_by(
            Range& _range,
            Count  _count,
            true_type
        )
        {
            return rest_type(ranges::begin(_range) + _count,
                             ranges::end(_range));
        }

        /**
         * @brief Gives the rest, by what is known of the end.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @param[in] _type   how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest_by(
            Range& _range,
            Count  _count,
            false_type
        )
        {
            return rest_type(
                ranges::begin(_range) + _count,
                ranges::end(_range),
                static_cast<typename make_unsigned<
                    iter_difference_t<Iter> >::type>(ranges::ssize(_range) -
                                                     _count));
        }
    };

    // shorter<Range, repeat_view<Type, Bound>>
    //   trait: a value so many times is one fewer times.
    template<typename Range,
             typename Type,
             typename Bound>
    struct shorter<Range, ranges::repeat_view<Type, Bound> >
    {
        static constexpr bool is_itself = true;

        // difference
        //   type: that of a number of elements.
        typedef ranges::range_difference_t<
            ranges::repeat_view<Type, Bound> > difference;

        // is_endless
        //   type: whether there is no bound.
        typedef is_same<Bound, unreachable_sentinel_t> is_endless;

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef ranges::repeat_view<Type, difference> type;
        typedef typename conditional<
            is_endless::value,
            ranges::repeat_view<Type, Bound>,
            ranges::repeat_view<Type, difference> >::type rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range& _range,
            Count  _count
        )
        {
            return type(*_range.m_value,
                        count_by(_range, _count, is_endless()));
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest(
            Range& _range,
            Count  _count
        )
        {
            return rest_by(_range, _count, is_endless());
        }

    private:
        /**
         * @brief Gives how often, no more than there are.
         *
         * @param[in] _count  how many elements.
         * @param[in] _type   how many elements.
         * @return how often.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        difference
        count_by(
            Range&,
            Count _count,
            true_type
        )
        {
            return static_cast<difference>(_count);
        }

        /**
         * @brief Gives how often, no more than there are.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @param[in] _type   how many elements.
         * @return how often.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        difference
        count_by(
            Range& _range,
            Count  _count,
            false_type
        )
        {
            return static_cast<difference>(
                internal::least_count(_range, _count));
        }

        /**
         * @brief Gives the rest, by what is known of the end.
         *
         * @param[in] _range  the range.
         * @param[in] _type   how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest_by(
            Range& _range,
            Count,
            true_type
        )
        {
            return _range;
        }

        /**
         * @brief Gives the rest, by what is known of the end.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @param[in] _type   how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        rest_type
        rest_by(
            Range& _range,
            Count  _count,
            false_type
        )
        {
            return rest_type(
                *_range.m_value,
                static_cast<difference>(
                    ranges::ssize(_range) -
                    internal::least_count(_range, _count)));
        }
    };

    // is_text_or_span
    //   trait: which of two kinds of view over elements in one piece a type is,
    // by what it has: 1 one that gives its first ones by first, as a span, 2
    // one that gives a part by substr, as a string_view; 0 neither, or no view.
    template<typename Kept,
             bool     IsView = ( (is_view<Kept>::value)              &&
                                 (is_borrowed_range<Kept>::value)    &&
                                 (is_contiguous_range<Kept>::value)  &&
                                 (is_sized_range<Kept>::value) )>
    struct is_text_or_span
        : integral_constant<int, 0>
    {};

    // is_text_or_span<Kept, true>
    //   trait: asks.
    template<typename Kept>
    struct is_text_or_span<Kept, true>
    {
    private:
        // the calls that say so; declared, never defined
        template<typename Asked>
        static integral_constant<int, 1> test(
            typename Asked::element_type*,
            decltype(re_std::declval<const Asked&>().first(std::size_t(0)))*);

        template<typename Asked>
        static integral_constant<int, 2> test(
            typename Asked::traits_type*,
            typename enable_if<
                is_same<decltype(re_std::declval<const Asked&>().substr(
                            std::size_t(0), std::size_t(0))),
                        Asked>::value,
                int>::type*);

        template<typename>
        static integral_constant<int, 0> test(...);

    public:
        // value
        //   constant: which.
        static constexpr int value =
            decltype(test<Kept>(nullptr, nullptr))::value;
    };

    // shorter_kept
    //   trait: shorter, and the two kinds that are known by what they have.
    template<typename Range,
             typename Kept = typename remove_cvref<Range>::type,
             int      Kind = is_text_or_span<Kept>::value>
    struct shorter_kept
        : shorter<Range, Kept>
    {};

    // shorter_kept<Range, Kept, 1>
    //   trait: a span.
    template<typename Range,
             typename Kept>
    struct shorter_kept<Range, Kept, 1>
    {
        static constexpr bool is_itself = true;

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef decltype(re_std::declval<const Kept&>().first(std::size_t(0)))
            type;
        typedef type rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range& _range,
            Count  _count
        )
        {
            return _range.first(static_cast<std::size_t>(
                internal::least_count(_range, _count)));
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        rest(
            Range& _range,
            Count  _count
        )
        {
            return _range.last(static_cast<std::size_t>(
                static_cast<Count>(ranges::ssize(_range)) -
                internal::least_count(_range, _count)));
        }
    };

    // shorter_kept<Range, Kept, 2>
    //   trait: a string_view.
    template<typename Range,
             typename Kept>
    struct shorter_kept<Range, Kept, 2>
    {
        static constexpr bool is_itself = true;

        // type, rest_type
        //   type: that of the first elements, and of the rest.
        typedef Kept type;
        typedef Kept rest_type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range& _range,
            Count  _count
        )
        {
            return _range.substr(0,
                                 static_cast<std::size_t>(
                                     internal::least_count(_range, _count)));
        }

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        rest(
            Range& _range,
            Count  _count
        )
        {
            return _range.substr(static_cast<std::size_t>(
                internal::least_count(_range, _count)));
        }
    };

    // take_made
    //   trait: what views::take makes of a Range: a take_view.
    template<typename Range,
             bool     IsItself = shorter_kept<Range>::is_itself>
    struct take_made
    {
        // type
        //   type: the view's.
        typedef ranges::take_view<ranges::views::all_t<Range> > type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range&& _range,
            Count   _count
        )
        {
            return type(ranges::views::all(re_std::forward<Range>(_range)),
                        _count);
        }
    };

    // take_made<Range, true>
    //   trait: the range itself, made shorter.
    template<typename Range>
    struct take_made<Range, true>
    {
        // type
        //   type: the view's.
        typedef typename shorter_kept<Range>::type type;

        /**
         * @brief Gives the first elements.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the first elements.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        first(
            Range&& _range,
            Count   _count
        )
        {
            return shorter_kept<Range>::first(_range, _count);
        }
    };

    // drop_made
    //   trait: what views::drop makes of a Range: a drop_view.
    template<typename Range,
             bool     IsItself = shorter_kept<Range>::is_itself>
    struct drop_made
    {
        // type
        //   type: the view's.
        typedef ranges::drop_view<ranges::views::all_t<Range> > type;

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        rest(
            Range&& _range,
            Count   _count
        )
        {
            return type(ranges::views::all(re_std::forward<Range>(_range)),
                        _count);
        }
    };

    // drop_made<Range, true>
    //   trait: the range itself, made shorter.
    template<typename Range>
    struct drop_made<Range, true>
    {
        // type
        //   type: the view's.
        typedef typename shorter_kept<Range>::rest_type type;

        /**
         * @brief Gives the elements after the first.
         *
         * @param[in] _range  the range.
         * @param[in] _count  how many elements.
         * @return the rest.
         */
        template<typename Count>
        static RE_STD_CONSTEXPR
        type
        rest(
            Range&& _range,
            Count   _count
        )
        {
            return shorter_kept<Range>::rest(_range, _count);
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_SHORTENED_HPP
