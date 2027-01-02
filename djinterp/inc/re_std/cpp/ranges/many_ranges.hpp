/*******************************************************************************
* djinterp [re_std]                                              many_ranges.hpp
*
* Several ranges at once:
*   What all of some views are, asked in one question; and what is done with a
* tuple of their iterators: a function is called with each, two are compared.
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
* path:      /inc/re_std/cpp/ranges/many_ranges.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_MANY_RANGES_HPP
#define RE_STD_RANGES_MANY_RANGES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/invoke.hpp"           // invoke
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_reference_t.hpp"   // iter_reference_t
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../tuple/tuple.hpp"                 // tuple
#include "../tuple/tuple_get.hpp"             // get
#include "../tuple/tuple_size.hpp"            // tuple_size
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/make_integer_sequence.hpp"  // index_sequence
#include "./iterator_t.hpp"                   // iterator_t
#include "./range_checks.hpp"                 // is_range and its kin
#include "./ranges_access.hpp"                // ranges::begin, end
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // each_view
    //   struct: what all of some Views are, each const where IsConst.
    template<bool        IsConst,
             typename... Views>
    struct each_view
    {
        // are_ranges, are_input, are_forward, are_bidirectional,
        // are_random_access, are_sized, are_common
        //   type: whether all of them are.
        typedef conjunction<
            is_range<maybe_const<IsConst, Views> >...> are_ranges;
        typedef conjunction<
            is_input_range<maybe_const<IsConst, Views> >...> are_input;
        typedef conjunction<
            is_forward_range<maybe_const<IsConst, Views> >...> are_forward;
        typedef conjunction<
            is_bidirectional_range<
                maybe_const<IsConst, Views> >...> are_bidirectional;
        typedef conjunction<
            is_random_access_range<
                maybe_const<IsConst, Views> >...> are_random_access;
        typedef conjunction<
            is_sized_range<maybe_const<IsConst, Views> >...> are_sized;
        typedef conjunction<
            is_common_range<maybe_const<IsConst, Views> >...> are_common;
    };

    // are_simple_views
    //   trait: whether all of some views give the same, const or not.
    template<typename... Views>
    struct are_simple_views
        : conjunction<is_simple_view<Views>...>
    {};

    // parts_tag
    //   trait: std's tag for how an iterator goes that steps through all of
    // some Views at once.
    template<bool        IsConst,
             typename... Views>
    struct parts_tag
    {
        // type
        //   type: the tag.
        typedef typename conditional<
            each_view<IsConst, Views...>::are_random_access::value,
            std_random_access_tag,
            typename conditional<
                each_view<IsConst, Views...>::are_bidirectional::value,
                std_bidirectional_tag,
                typename conditional<
                    each_view<IsConst, Views...>::are_forward::value,
                    std_forward_tag,
                    std_input_tag>::type>::type>::type type;
    };

    // part_numbers
    //   trait: the numbers of a tuple's elements.
    template<typename Tuple>
    struct part_numbers
        : type_identity<make_index_sequence<
              tuple_size<typename remove_cvref<Tuple>::type>::value> >
    {};

    /**
     * @brief Makes a Result of what a function gives for each element of a
     *        tuple.
     *
     * @param[in] _function  the function.
     * @param[in] _tuple     the tuple.
     * @return the result.
     */
    template<typename       Result,
             typename       Function,
             typename       Tuple,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR
    Result
    made_of_parts(
        Function&& _function,
        Tuple&&    _tuple,
        index_sequence<Numbers...>
    )
    {
        return Result(_function(
            re_std::get<Numbers>(re_std::forward<Tuple>(_tuple)))...);
    }

    /**
     * @brief Makes a Result of what a function gives for each element of a
     *        tuple.
     *
     * @param[in] _function  the function.
     * @param[in] _tuple     the tuple.
     * @return the result.
     */
    template<typename Result,
             typename Function,
             typename Tuple>
    RE_STD_CONSTEXPR
    Result
    made_of_parts(
        Function&& _function,
        Tuple&&    _tuple
    )
    {
        return internal::made_of_parts<Result>(
            re_std::forward<Function>(_function),
            re_std::forward<Tuple>(_tuple),
            typename part_numbers<Tuple>::type());
    }

    /**
     * @brief Calls a function with each element of a tuple, from the first on.
     *
     * @param[in] _function  the function.
     * @param[in] _tuple     the tuple.
     */
    template<typename       Function,
             typename       Tuple,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR_CPP14
    void
    with_each_part(
        Function&& _function,
        Tuple&&    _tuple,
        index_sequence<Numbers...>
    )
    {
        const int in_order[] =
        {
            0,
            (static_cast<void>(_function(
                 re_std::get<Numbers>(re_std::forward<Tuple>(_tuple)))), 0)...
        };

        static_cast<void>(in_order);

        return;
    }

    /**
     * @brief Calls a function with each element of a tuple, from the first on.
     *
     * @param[in] _function  the function.
     * @param[in] _tuple     the tuple.
     */
    template<typename Function,
             typename Tuple>
    RE_STD_CONSTEXPR_CPP14
    void
    with_each_part(
        Function&& _function,
        Tuple&&    _tuple
    )
    {
        internal::with_each_part(re_std::forward<Function>(_function),
                                 re_std::forward<Tuple>(_tuple),
                                 typename part_numbers<Tuple>::type());

        return;
    }

    /**
     * @brief Calls a function with each element of a tuple and that of another
     *        in its place.
     *
     * @param[in] _function  the function.
     * @param[in] _one       the one tuple.
     * @param[in] _other     the other.
     */
    template<typename       Function,
             typename       One,
             typename       Other,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR_CPP14
    void
    with_each_two(
        Function&&   _function,
        const One&   _one,
        const Other& _other,
        index_sequence<Numbers...>
    )
    {
        const int in_order[] =
        {
            0,
            (static_cast<void>(_function(re_std::get<Numbers>(_one),
                                         re_std::get<Numbers>(_other))), 0)...
        };

        static_cast<void>(in_order);

        return;
    }

    // two_parts_equal
    //   struct: whether an element of one tuple is equal to that of another in
    // its place, for one of some places: from Number on.
    template<std::size_t Number,
             std::size_t Count>
    struct two_parts_equal
    {
        /**
         * @brief Asks of this place, and of those after it.
         *
         * @param[in] _one    the one tuple.
         * @param[in] _other  the other.
         * @return true if two are equal.
         */
        template<typename One,
                 typename Other>
        static RE_STD_CONSTEXPR
        bool
        ask(
            const One&   _one,
            const Other& _other
        )
        {
            return ( (static_cast<bool>(re_std::get<Number>(_one) ==
                                        re_std::get<Number>(_other))) ||
                     (two_parts_equal<Number + 1, Count>::ask(_one, _other)) );
        }
    };

    // two_parts_equal<Count, Count>
    //   struct: no place is left.
    template<std::size_t Count>
    struct two_parts_equal<Count, Count>
    {
        /**
         * @brief Says that no two are.
         *
         * @return false.
         */
        template<typename One,
                 typename Other>
        static RE_STD_CONSTEXPR
        bool
        ask(
            const One&,
            const Other&
        ) RE_STD_NOEXCEPT
        {
            return false;
        }
    };

    /**
     * @brief Says whether two tuples have an element that is equal in the same
     *        place.
     *
     * @param[in] _one    the one tuple.
     * @param[in] _other  the other.
     * @return true if they do.
     */
    template<typename One,
             typename Other>
    RE_STD_CONSTEXPR
    bool
    any_parts_equal(
        const One&   _one,
        const Other& _other
    )
    {
        return two_parts_equal<0, tuple_size<One>::value>::ask(_one, _other);
    }

    /**
     * @brief Gives the difference that is the least by its amount, of the
     *        elements of two tuples in the same place.
     *
     * @param[in] _one    the one tuple.
     * @param[in] _other  the other.
     * @return the difference.
     */
    template<typename       Difference,
             typename       One,
             typename       Other,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR_CPP14
    Difference
    least_apart(
        const One&   _one,
        const Other& _other,
        index_sequence<Numbers...>
    )
    {
        const Difference all[] =
        {
            static_cast<Difference>(re_std::get<Numbers>(_one) -
                                    re_std::get<Numbers>(_other))...
        };
        Difference       least = all[0];

        for (std::size_t i = 1; i < sizeof...(Numbers); ++i)
        {
            if ( ( (all[i] < 0) ? all[i] : static_cast<Difference>(-all[i]) ) >
                 ( (least < 0) ? least : static_cast<Difference>(-least) ) )
            {
                least = all[i];
            }
        }

        return least;
    }

    // goes_on, goes_back
    //   struct: goes one on, or back, with what each is called with.
    struct goes_on
    {
        /**
         * @brief Steps on.
         *
         * @param[in,out] _at  the iterator.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            Iter& _at
        ) const
        {
            ++_at;

            return;
        }
    };

    struct goes_back
    {
        /**
         * @brief Steps back.
         *
         * @param[in,out] _at  the iterator.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            Iter& _at
        ) const
        {
            --_at;

            return;
        }
    };

    // goes_by
    //   struct: += or -= of a distance, which becomes that of each iterator.
    template<typename Difference,
             bool     IsBack>
    struct goes_by
    {
        /**
         * @brief Steps by the distance.
         *
         * @param[in,out] _at  the iterator.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            Iter& _at
        ) const
        {
            step(_at, integral_constant<bool, IsBack>());

            return;
        }

        /**
         * @brief Steps on.
         *
         * @param[in,out] _at  the iterator.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        step(
            Iter& _at,
            false_type
        ) const
        {
            _at += static_cast<iter_difference_t<Iter> >(m_count);

            return;
        }

        /**
         * @brief Steps back.
         *
         * @param[in,out] _at  the iterator.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP14
        void
        step(
            Iter& _at,
            true_type
        ) const
        {
            _at -= static_cast<iter_difference_t<Iter> >(m_count);

            return;
        }

        Difference m_count;
    };

    // gives_element, gives_element_at
    //   struct: what each iterator gives, where it is, and at a distance.
    struct gives_element
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _at  the iterator.
         * @return what the iterator gives.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR
        iter_reference_t<Iter>
        operator()(
            const Iter& _at
        ) const
        {
            return *_at;
        }
    };

    template<typename Difference>
    struct gives_element_at
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _at  the iterator.
         * @return what the iterator gives there.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR
        iter_reference_t<Iter>
        operator()(
            const Iter& _at
        ) const
        {
            return _at[static_cast<iter_difference_t<Iter> >(m_count)];
        }

        Difference m_count;
    };

    // gives_to_move
    //   struct: what each iterator gives to be moved from.
    struct gives_to_move
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _at  the iterator.
         * @return what ranges::iter_move gives.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR
        iter_rvalue_reference_t<Iter>
        operator()(
            const Iter& _at
        ) const
        {
            return ranges::iter_move(_at);
        }
    };

    // is_moved_nothrow
    //   trait: whether that throws nothing.
    template<typename Iter>
    struct is_moved_nothrow
        : integral_constant<
              bool,
              noexcept(ranges::iter_move(re_std::declval<const Iter&>()))>
    {};

    // is_swapped_nothrow
    //   trait: whether ranges::iter_swap of two throws nothing.
    template<typename Iter>
    struct is_swapped_nothrow
        : integral_constant<
              bool,
              noexcept(ranges::iter_swap(re_std::declval<const Iter&>(),
                                         re_std::declval<const Iter&>()))>
    {};

    // exchanges
    //   struct: ranges::iter_swap of two.
    struct exchanges
    {
        /**
         * @brief Exchanges what two iterators refer to.
         *
         * @param[in] _one    the one.
         * @param[in] _other  the other.
         */
        template<typename One,
                 typename Other>
        RE_STD_CONSTEXPR_CPP14
        void
        operator()(
            const One&   _one,
            const Other& _other
        ) const
        {
            ranges::iter_swap(_one, _other);

            return;
        }
    };

    /**
     * @brief Calls a function with what each of some iterators gives.
     *
     * @param[in] _function  the function.
     * @param[in] _iters     a tuple or an array of the iterators.
     * @return what the function gives.
     */
    template<typename       Result,
             typename       Function,
             typename       Iters,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR
    Result
    called_with_elements(
        Function&    _function,
        const Iters& _iters,
        index_sequence<Numbers...>
    )
    {
        return re_std::invoke(_function, *re_std::get<Numbers>(_iters)...);
    }

    /**
     * @brief Calls a function with what each of some iterators gives at a
     *        distance.
     *
     * @param[in] _function  the function.
     * @param[in] _iters     a tuple or an array of the iterators.
     * @param[in] _count     the distance.
     * @return what the function gives.
     */
    template<typename       Result,
             typename       Function,
             typename       Iters,
             typename       Difference,
             std::size_t... Numbers>
    RE_STD_CONSTEXPR
    Result
    called_with_elements_at(
        Function&    _function,
        const Iters& _iters,
        Difference   _count,
        index_sequence<Numbers...>
    )
    {
        return re_std::invoke(
            _function,
            re_std::get<Numbers>(_iters)[static_cast<
                iter_difference_t<typename remove_cvref<
                    decltype(
                        re_std::get<Numbers>(_iters))>::type> >(_count)]...);
    }

    // called_result
    //   trait: what a Function gives that is called with a Tuple's elements:
    // has no type where it is not called with them, or gives nothing.
    template<typename Function,
             typename Tuple,
             typename = void>
    struct called_result
    {
        // value
        //   constant: that it is not.
        static constexpr bool value = false;
    };

    // called_result<Function, tuple<Given...>, void_t<...>>
    //   trait: asks.
    template<typename    Function,
             typename... Given>
    struct called_result<
        Function,
        tuple<Given...>,
        void_t<typename invoke_result<Function, Given...>::type> >
        : negation<is_void<typename invoke_result<Function, Given...>::type> >
    {
        // type
        //   type: what it gives.
        typedef typename invoke_result<Function, Given...>::type type;
    };

    // is_called_nothrow
    //   trait: whether a Function that is called with what some iterators give
    // throws nothing, and they neither: asked of the tuple of them.
    template<typename Function,
             typename Iters>
    struct is_called_nothrow;

    // is_called_nothrow<Function, tuple<Iters...>>
    //   trait: asks.
    template<typename    Function,
             typename... Iters>
    struct is_called_nothrow<Function, tuple<Iters...> >
        : integral_constant<
              bool,
              noexcept(re_std::invoke(re_std::declval<Function>(),
                                      *re_std::declval<const Iters&>()...))>
    {};

    // is_called_on
    //   trait: whether a Function is called with the elements of a Range that
    // gives tuples.
    template<typename Function,
             typename Range,
             bool     IsRead = is_input_range<Range>::value>
    struct is_called_on
        : false_type
    {};

    // is_called_on<Function, Range, true>
    //   trait: asks.
    template<typename Function,
             typename Range>
    struct is_called_on<Function, Range, true>
        : called_result<Function&, ranges::range_reference_t<Range> >
    {};

    // called_category
    //   trait: the category of an iterator that gives a Result which a function
    // makes of what some Iters give: as all of these have, where it is a
    // reference.
    template<typename    Result,
             typename... Iters>
    struct called_category
    {
    private:
        // whether the category of each is one, or better
        template<typename Tag>
        struct are
            : conjunction<
                  is_reference<Result>,
                  is_base_of<Tag, typename category_of<Iters>::type>...>
        {};

    public:
        // type
        //   type: the tag.
        typedef typename conditional<
            are<std_random_access_tag>::value,
            std_random_access_tag,
            typename conditional<
                are<std_bidirectional_tag>::value,
                std_bidirectional_tag,
                typename conditional<are<std_forward_tag>::value,
                                     std_forward_tag,
                                     std_input_tag>::type>::type>::type type;
    };

    // gives_begin, gives_end
    //   struct: ranges::begin and ranges::end, as a function that each view is
    // called with.
    struct gives_begin
    {
        /**
         * @brief Gives where a range begins.
         *
         * @param[in] _range  the range.
         * @return the iterator.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        ranges::iterator_t<Range>
        operator()(
            Range& _range
        ) const
        {
            return ranges::begin(_range);
        }
    };

    struct gives_end
    {
        /**
         * @brief Gives where a range ends.
         *
         * @param[in] _range  the range.
         * @return its end.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        ranges::sentinel_t<Range>
        operator()(
            Range& _range
        ) const
        {
            return ranges::end(_range);
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_MANY_RANGES_HPP
