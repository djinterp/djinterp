/*******************************************************************************
* djinterp [re_std]                                         range_operations.hpp
*
* ranges::advance, ranges::distance, ranges::next and ranges::prev:
*   The older functions of these names, for an iterator beside a sentinel. Each
* takes a bound as well as a count, and stops at whichever comes first; advance
* tells how many of the steps were not taken. Where the distance to the bound is
* known at once, they go there in one step.
*
*   ranges::distance takes a range too, and asks it for its size if it has one.
*
*   They are objects, so that no call finds them by its arguments, nor std's of
* the same names. std's are C++20's; these are there from C++11, and constant
* expressions from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::advance, distance, next and prev,
* part of re_std's <iterator>; it needs C++11 or later:
*
*     auto third = re_std::ranges::next(first, 2, last);   // or last, if sooner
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
* path:      /inc/re_std/cpp/iterator/range_operations.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_RANGE_OPERATIONS_HPP
#define RE_STD_ITERATOR_RANGE_OPERATIONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // decay, enable_if, is_assignable,
                                           // void_t
#include "../utility/declval.hpp"   // declval
#include "../utility/move.hpp"      // move
#include "./iter_difference_t.hpp"  // iter_difference_t
#include "./iterator_checks.hpp"    // is_random_access_iterator, ...


namespace re_std
{

namespace internal
{

// ---- advance ----

namespace ranges_advance_fn
{

    /**
     * @brief Moves an iterator any distance in a step.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance, negative for back.
     */
    template<typename Iter>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<is_random_access_iterator<Iter>::value>::type
    by_count(
        Iter&                   _it,
        iter_difference_t<Iter> _n
    )
    {
        _it += _n;

        return;
    }

    /**
     * @brief Steps an iterator forward or back.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance, negative for back.
     */
    template<typename Iter>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<( (is_bidirectional_iterator<Iter>::value) &&
                         (!is_random_access_iterator<Iter>::value) )>::type
    by_count(
        Iter&                   _it,
        iter_difference_t<Iter> _n
    )
    {
        for (; _n > 0; --_n)
        {
            ++_it;
        }

        for (; _n < 0; ++_n)
        {
            --_it;
        }

        return;
    }

    /**
     * @brief Steps an iterator forward.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance; not negative.
     */
    template<typename Iter>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<!is_bidirectional_iterator<Iter>::value>::type
    by_count(
        Iter&                   _it,
        iter_difference_t<Iter> _n
    )
    {
        for (; _n > 0; --_n)
        {
            ++_it;
        }

        return;
    }

    // to_way
    //   trait: how an iterator gets to a sentinel: 1 by taking its value, 2 by
    // the distance, 0 step by step.
    template<typename Iter,
             typename Sent>
    struct to_way
        : integral_constant<int,
                            takes_from<Iter&, Sent>::value            ? 1 :
                            is_sized_sentinel_for<Sent, Iter>::value  ? 2 : 0>
    {};

    /**
     * @brief Takes an iterator to the end, step by step.
     *
     * @param[in,out] _it    the iterator.
     * @param[in]     _last  the end.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    void
    to_bound(
        Iter& _it,
        Sent& _last,
        integral_constant<int, 0>
    )
    {
        while (!bool(_it == _last))
        {
            ++_it;
        }

        return;
    }

    /**
     * @brief Takes an iterator to the end by assignment.
     *
     * @param[in,out] _it    the iterator.
     * @param[in]     _last  the end.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    void
    to_bound(
        Iter& _it,
        Sent& _last,
        integral_constant<int, 1>
    )
    {
        _it = re_std::move(_last);

        return;
    }

    /**
     * @brief Takes an iterator to the end by the distance.
     *
     * @param[in,out] _it    the iterator.
     * @param[in]     _last  the end.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    void
    to_bound(
        Iter& _it,
        Sent& _last,
        integral_constant<int, 2>
    )
    {
        by_count(_it, _last - _it);

        return;
    }

    /**
     * @brief Moves an iterator _n steps, or to the bound, if that is nearer, of
     *        which the distance is known.
     *
     * @param[in,out] _it     the iterator.
     * @param[in]     _n      the distance, negative for back.
     * @param[in]     _bound  the bound.
     * @return how many of the steps were not taken.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    iter_difference_t<Iter>
    within(
        Iter&                   _it,
        iter_difference_t<Iter> _n,
        Sent&                   _bound,
        true_type
    )
    {
        const iter_difference_t<Iter> room = _bound - _it;

        if ( (room == 0) ||
             ( (room > 0) ? (_n >= room) : (_n <= room) ) )
        {
            to_bound(_it, _bound, to_way<Iter, Sent>());

            return _n - room;
        }

        by_count(_it, _n);

        return 0;
    }

    /**
     * @brief Moves an iterator back, one step at most fewer than none.
     *
     * @param[in,out] _it     the iterator.
     * @param[in]     _n      the distance; negative.
     * @param[in]     _bound  the bound.
     * @return how many of the steps were not taken.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<is_bidirectional_iterator<Iter>::value,
                       iter_difference_t<Iter> >::type
    back_within(
        Iter&                   _it,
        iter_difference_t<Iter> _n,
        Sent&                   _bound
    )
    {
        for (; ( (_n < 0) && (!bool(_it == _bound)) ); ++_n)
        {
            --_it;
        }

        return _n;
    }

    /**
     * @brief Stands in for an iterator that cannot go back, which none may be
     *        asked to.
     *
     * @param[in] _n  the distance.
     * @return _n.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<!is_bidirectional_iterator<Iter>::value,
                       iter_difference_t<Iter> >::type
    back_within(
        Iter&,
        iter_difference_t<Iter> _n,
        Sent&
    )
    {
        return _n;
    }

    /**
     * @brief Moves an iterator _n steps, or to the bound, if that comes sooner,
     *        looking for it at every step.
     *
     * @param[in,out] _it     the iterator.
     * @param[in]     _n      the distance, negative for back.
     * @param[in]     _bound  the bound.
     * @return how many of the steps were not taken.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    iter_difference_t<Iter>
    within(
        Iter&                   _it,
        iter_difference_t<Iter> _n,
        Sent&                   _bound,
        false_type
    )
    {
        for (; ( (_n > 0) && (!bool(_it == _bound)) ); --_n)
        {
            ++_it;
        }

        return (_n < 0) ? back_within(_it, _n, _bound) : _n;
    }

    // object
    //   struct: the type of ranges::advance.
    struct object
    {
        /**
         * @brief Moves an iterator _n steps.
         *
         * @param[in,out] _it  the iterator.
         * @param[in]     _n   the distance, negative for back, which a
         *                     bidirectional iterator can go.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_any_iterator<Iter>::value>::type
        operator()(
            Iter&                   _it,
            iter_difference_t<Iter> _n
        ) const
        {
            by_count(_it, _n);

            return;
        }

        /**
         * @brief Moves an iterator to a bound.
         *
         * @param[in,out] _it     the iterator.
         * @param[in]     _bound  the bound.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_sentinel_for<Sent, Iter>::value>::type
        operator()(
            Iter& _it,
            Sent  _bound
        ) const
        {
            to_bound(_it, _bound, to_way<Iter, Sent>());

            return;
        }

        /**
         * @brief Moves an iterator _n steps, or to the bound, if that comes
         *        sooner.
         *
         * @param[in,out] _it     the iterator.
         * @param[in]     _n      the distance, negative for back, which a
         *                        bidirectional iterator beside another can go.
         * @param[in]     _bound  the bound.
         * @return how many of the steps were not taken.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_sentinel_for<Sent, Iter>::value,
                           iter_difference_t<Iter> >::type
        operator()(
            Iter&                   _it,
            iter_difference_t<Iter> _n,
            Sent                    _bound
        ) const
        {
            return within(
                _it,
                _n,
                _bound,
                integral_constant<bool,
                                  is_sized_sentinel_for<Sent, Iter>::value>());
        }
    };

}  // ranges_advance_fn

}  // internal

namespace ranges
{

    // advance
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr re_std::internal::ranges_advance_fn::object advance =
        re_std::internal::ranges_advance_fn::object();
#else
    static constexpr re_std::internal::ranges_advance_fn::object advance =
        re_std::internal::ranges_advance_fn::object();
#endif

}  // ranges

namespace internal
{

// ---- distance ----

namespace ranges_distance_fn
{

    // has_ends
    //   trait: whether ranges::begin and ranges::end take a range, for an
    // iterator and its sentinel: not here.
    template<typename Range,
             typename = void>
    struct has_ends
        : false_type
    {};

    // has_ends<Range, void_t<...>>
    //   trait: that.
    template<typename Range>
    struct has_ends<
        Range,
        void_t<decltype(ranges::begin(re_std::declval<Range&>())),
               decltype(ranges::end(re_std::declval<Range&>()))> >
        : is_sentinel_for<
              typename decay<
                  decltype(ranges::end(re_std::declval<Range&>()))>::type,
              typename decay<
                  decltype(ranges::begin(re_std::declval<Range&>()))>::type>
    {};

    // knows_size
    //   trait: whether ranges::size takes it: not here.
    template<typename Range,
             typename = void>
    struct knows_size
        : false_type
    {};

    // knows_size<Range, void_t<...>>
    //   trait: true.
    template<typename Range>
    struct knows_size<
        Range,
        void_t<decltype(ranges::size(re_std::declval<Range&>()))> >
        : true_type
    {};

    // difference
    //   type: the difference type of a range's iterator.
    template<typename Range>
    using difference =
        iter_difference_t<decltype(ranges::begin(re_std::declval<Range&>()))>;

    /**
     * @brief Counts the steps from an iterator to the end.
     *
     * @param[in] _first  the iterator.
     * @param[in] _last   the end.
     * @return the count.
     */
    template<typename Iter,
             typename Sent>
    RE_STD_CONSTEXPR_CPP14
    iter_difference_t<Iter>
    counted(
        Iter _first,
        Sent _last
    )
    {
        iter_difference_t<Iter> steps = 0;

        while (!bool(_first == _last))
        {
            ++_first;
            ++steps;
        }

        return steps;
    }

    /**
     * @brief Gives an iterator as it is, a volatile one too.
     *
     * @param[in] _it  the iterator.
     * @return it.
     */
    template<typename Iter,
             typename Given>
    RE_STD_CONSTEXPR
    Given&
    at_iterator(
        Given& _it,
        false_type
    ) noexcept
    {
        return _it;
    }

    /**
     * @brief Gives an array's first element for an iterator.
     *
     * @param[in] _array  the array.
     * @return a pointer to it.
     */
    template<typename Iter,
             typename Given>
    RE_STD_CONSTEXPR
    Iter
    at_iterator(
        Given& _array,
        true_type
    ) noexcept
    {
        return _array;
    }

    // object
    //   struct: the type of ranges::distance.
    struct object
    {
        /**
         * @brief Counts the steps from an iterator to the end, one after
         *        another.
         *
         * @param[in] _first  the iterator.
         * @param[in] _last   the end.
         * @return the count.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<
            ( (is_sentinel_for<Sent, Iter>::value) &&
              (!is_sized_sentinel_for<Sent, Iter>::value) ),
            iter_difference_t<Iter> >::type
        operator()(
            Iter _first,
            Sent _last
        ) const
        {
            return counted(re_std::move(_first),
                           re_std::move(_last));
        }

        /**
         * @brief Subtracts an iterator from the end, which knows how far it is.
         *
         * @param[in] _first  the iterator, forwarded; an array for one too.
         * @param[in] _last   the end.
         * @return _last - _first.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR
        typename enable_if<
            is_sized_sentinel_for<Sent, typename decay<Iter>::type>::value,
            iter_difference_t<typename decay<Iter>::type> >::type
        operator()(
            Iter&& _first,
            Sent   _last
        ) const
        {
            return _last - at_iterator<typename decay<Iter>::type>(
                               _first,
                               is_array<typename remove_reference<
                                            Iter>::type>());
        }

        /**
         * @brief Asks a range for its size, as a difference.
         *
         * @param[in] _range  the range, forwarded.
         * @return ranges::size(_range).
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<( (has_ends<Range>::value) &&
                             (knows_size<Range>::value) ),
                           difference<Range> >::type
        operator()(
            Range&& _range
        ) const
        {
            return static_cast<difference<Range> >(ranges::size(_range));
        }

        /**
         * @brief Counts the elements of a range that does not know its size.
         *
         * @param[in] _range  the range, forwarded.
         * @return the count.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<( (has_ends<Range>::value) &&
                             (!knows_size<Range>::value) ),
                           difference<Range> >::type
        operator()(
            Range&& _range
        ) const
        {
            return (*this)(ranges::begin(_range),
                           ranges::end(_range));
        }
    };

}  // ranges_distance_fn

// ---- next ----

namespace ranges_next_fn
{

    // object
    //   struct: the type of ranges::next.
    struct object
    {
        /**
         * @brief Gives the iterator one step on.
         *
         * @param[in] _it  the iterator.
         * @return that.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_any_iterator<Iter>::value, Iter>::type
        operator()(
            Iter _it
        ) const
        {
            ++_it;

            return _it;
        }

        /**
         * @brief Gives the iterator _n steps on.
         *
         * @param[in] _it  the iterator.
         * @param[in] _n   the distance.
         * @return that.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_any_iterator<Iter>::value, Iter>::type
        operator()(
            Iter                    _it,
            iter_difference_t<Iter> _n
        ) const
        {
            ranges::advance(_it, _n);

            return _it;
        }

        /**
         * @brief Gives the iterator that is at a bound.
         *
         * @param[in] _it     the iterator to go there from.
         * @param[in] _bound  the bound.
         * @return that.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_sentinel_for<Sent, Iter>::value, Iter>::type
        operator()(
            Iter _it,
            Sent _bound
        ) const
        {
            ranges::advance(_it, _bound);

            return _it;
        }

        /**
         * @brief Gives the iterator _n steps on, or that at the bound, if that
         *        comes sooner.
         *
         * @param[in] _it     the iterator.
         * @param[in] _n      the distance.
         * @param[in] _bound  the bound.
         * @return that.
         */
        template<typename Iter,
                 typename Sent>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_sentinel_for<Sent, Iter>::value, Iter>::type
        operator()(
            Iter                    _it,
            iter_difference_t<Iter> _n,
            Sent                    _bound
        ) const
        {
            ranges::advance(_it, _n, _bound);

            return _it;
        }
    };

}  // ranges_next_fn

// ---- prev ----

namespace ranges_prev_fn
{

    // object
    //   struct: the type of ranges::prev.
    struct object
    {
        /**
         * @brief Gives the iterator one step back.
         *
         * @param[in] _it  the iterator.
         * @return that.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_bidirectional_iterator<Iter>::value, Iter>::type
        operator()(
            Iter _it
        ) const
        {
            --_it;

            return _it;
        }

        /**
         * @brief Gives the iterator _n steps back.
         *
         * @param[in] _it  the iterator.
         * @param[in] _n   the distance.
         * @return that.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_bidirectional_iterator<Iter>::value, Iter>::type
        operator()(
            Iter                    _it,
            iter_difference_t<Iter> _n
        ) const
        {
            ranges::advance(_it, static_cast<iter_difference_t<Iter> >(-_n));

            return _it;
        }

        /**
         * @brief Gives the iterator _n steps back, or the bound, if that comes
         *        sooner.
         *
         * @param[in] _it     the iterator.
         * @param[in] _n      the distance.
         * @param[in] _bound  the bound.
         * @return that.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<is_bidirectional_iterator<Iter>::value, Iter>::type
        operator()(
            Iter                    _it,
            iter_difference_t<Iter> _n,
            Iter                    _bound
        ) const
        {
            ranges::advance(_it,
                            static_cast<iter_difference_t<Iter> >(-_n),
                            re_std::move(_bound));

            return _it;
        }
    };

}  // ranges_prev_fn

}  // internal

namespace ranges
{

    // distance
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr re_std::internal::ranges_distance_fn::object distance =
        re_std::internal::ranges_distance_fn::object();
#else
    static constexpr re_std::internal::ranges_distance_fn::object distance =
        re_std::internal::ranges_distance_fn::object();
#endif

    // next
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr re_std::internal::ranges_next_fn::object next =
        re_std::internal::ranges_next_fn::object();
#else
    static constexpr re_std::internal::ranges_next_fn::object next =
        re_std::internal::ranges_next_fn::object();
#endif

    // prev
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr re_std::internal::ranges_prev_fn::object prev =
        re_std::internal::ranges_prev_fn::object();
#else
    static constexpr re_std::internal::ranges_prev_fn::object prev =
        re_std::internal::ranges_prev_fn::object();
#endif

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_RANGE_OPERATIONS_HPP
