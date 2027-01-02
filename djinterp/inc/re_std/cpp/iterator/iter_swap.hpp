/*******************************************************************************
* djinterp [re_std]                                                iter_swap.hpp
*
* ranges::iter_swap, which exchanges what two iterators refer to:
*   The first of these that serves is taken:
*
*     1. an iter_swap that argument-dependent lookup finds for the two, one of a
*        class, a union or an enumeration: an iterator adaptor has one, to hand
*        the work on to the iterator it adapts;
*     2. ranges::swap(*a, *b), where both can be read, both * give a reference,
*        and that serves;
*     3. an exchange by a value set aside, where each can be moved to the other.
*
*   Otherwise the call is no candidate.
*
*   std's is C++20's; this one is there from C++11. It is not re_std::iter_swap,
* the older algorithm of <algorithm>, which has no such rules.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::iter_swap, part of re_std's
* <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/iter_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_SWAP_HPP
#define RE_STD_ITERATOR_ITER_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // is_movable, takes_from
#include "../concepts/ranges_swap.hpp"     // ranges::swap
#include "../type_traits/type_traits.hpp"  // conjunction, enable_if, is_...,
                                           // void_t
#include "../utility/declval.hpp"  // declval
#include "./iter_move.hpp"         // ranges::iter_move
#include "./iter_value_t.hpp"      // iter_value_t
#include "./iterator_checks.hpp"   // is_indirectly_readable


namespace re_std
{

namespace internal
{

namespace iter_swap_fn
{

    /**
     * @brief Declared and never defined: with it here, an unqualified
     *        iter_swap(a, b) finds what argument-dependent lookup finds alone.
     *        It is worse than any that lookup finds.
     */
    template<typename IterA,
             typename IterB>
    void
    iter_swap(
        IterA,
        IterB
    ) = delete;

    // has_a_namespace
    //   trait: whether argument-dependent lookup looks anywhere for a type.
    template<typename Type,
             typename Bare = typename remove_cvref<Type>::type>
    struct has_a_namespace
        : integral_constant<bool,
                            ( (is_class<Bare>::value)  ||
                              (is_union<Bare>::value)  ||
                              (is_enum<Bare>::value) )>
    {};

    // is_found
    //   trait: whether that finds an iter_swap for two iterators: false here.
    template<typename IterA,
             typename IterB,
             typename = void>
    struct is_found
        : false_type
    {};

    // is_found<IterA, IterB, void_t<...>>
    //   trait: true.
    template<typename IterA,
             typename IterB>
    struct is_found<IterA,
                    IterB,
                    void_t<decltype(iter_swap(re_std::declval<IterA>(),
                                              re_std::declval<IterB>()))> >
        : true_type
    {};

    // has_own
    //   trait: the same, and false for two pointers, for which nothing is
    // looked up: that would look into the types they point to.
    template<typename IterA,
             typename IterB,
             bool     Looks = ( (has_a_namespace<IterA>::value) ||
                                (has_a_namespace<IterB>::value) )>
    struct has_own
        : false_type
    {};

    // has_own<IterA, IterB, true>
    //   trait: that.
    template<typename IterA,
             typename IterB>
    struct has_own<IterA, IterB, true>
        : is_found<IterA, IterB>
    {};

    // swaps_references
    //   trait: whether ranges::swap takes what the two refer to: false here.
    template<typename IterA,
             typename IterB,
             typename = void>
    struct swaps_references
        : false_type
    {};

    // swaps_references<IterA, IterB, void_t<...>>
    //   trait: true, where both can be read.
    template<typename IterA,
             typename IterB>
    struct swaps_references<
        IterA,
        IterB,
        void_t<decltype(ranges::swap(*re_std::declval<IterA>(),
                                     *re_std::declval<IterB>()))> >
        : conjunction<is_indirectly_readable<IterA>,
                      is_indirectly_readable<IterB> >
    {};

    // moves_to
    //   trait: whether what an iterator refers to can be moved to where
    // another is, and set aside: false here.
    template<typename In,
             typename Out,
             typename = void>
    struct moves_to
        : false_type
    {};

    // moves_to<In, Out, void_t<...>>
    //   trait: that.
    template<typename In,
             typename Out>
    struct moves_to<In,
                    Out,
                    void_t<iter_value_t<In>,
                           iter_rvalue_reference_t<In> > >
        : conjunction<
              is_indirectly_readable<In>,
              is_indirectly_writable<Out, iter_rvalue_reference_t<In> >,
              is_indirectly_writable<Out, iter_value_t<In> >,
              is_movable<iter_value_t<In> >,
              is_constructible<iter_value_t<In>, iter_rvalue_reference_t<In> >,
              takes_from<iter_value_t<In>&, iter_rvalue_reference_t<In> > >
    {};

    // way
    //   trait: which of the three ways it goes for two iterators: 0 for none.
    template<typename IterA,
             typename IterB>
    struct way
        : integral_constant<
              int,
              has_own<IterA, IterB>::value          ? 1 :
              swaps_references<IterA, IterB>::value ? 2 :
              conjunction<moves_to<IterA, IterB>,
                          moves_to<IterB, IterA> >::value ? 3 : 0>
    {};

    /**
     * @brief Moves what _b refers to where _a is, and gives what was there.
     *
     * @param[in,out] _a  the one written to.
     * @param[in,out] _b  the one moved from.
     * @return the value that _a referred to.
     */
    template<typename IterA,
             typename IterB>
    RE_STD_CONSTEXPR_CPP14
    iter_value_t<IterA>
    exchange_move(
        IterA&& _a,
        IterB&& _b
    ) noexcept(( (noexcept(iter_value_t<IterA>(ranges::iter_move(_a)))) &&
                 (noexcept(*_a = ranges::iter_move(_b))) ))
    {
        iter_value_t<IterA> old(ranges::iter_move(_a));

        *_a = ranges::iter_move(_b);

        return old;
    }

    // object
    //   struct: the type of ranges::iter_swap.
    struct object
    {
        /**
         * @brief Exchanges what two iterators refer to, by an iter_swap of
         *        their own.
         *
         * @param[in] _a  the first iterator, forwarded.
         * @param[in] _b  the second, forwarded.
         */
        template<typename IterA,
                 typename IterB>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<way<IterA, IterB>::value == 1>::type
        operator()(
            IterA&& _a,
            IterB&& _b
        ) const noexcept(noexcept(iter_swap(static_cast<IterA&&>(_a),
                                            static_cast<IterB&&>(_b))))
        {
            (void)iter_swap(static_cast<IterA&&>(_a),
                            static_cast<IterB&&>(_b));

            return;
        }

        /**
         * @brief Exchanges them by ranges::swap.
         *
         * @param[in] _a  the first iterator, forwarded.
         * @param[in] _b  the second, forwarded.
         */
        template<typename IterA,
                 typename IterB>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<way<IterA, IterB>::value == 2>::type
        operator()(
            IterA&& _a,
            IterB&& _b
        ) const noexcept(noexcept(ranges::swap(*static_cast<IterA&&>(_a),
                                               *static_cast<IterB&&>(_b))))
        {
            ranges::swap(*static_cast<IterA&&>(_a),
                         *static_cast<IterB&&>(_b));

            return;
        }

        /**
         * @brief Exchanges them by a value set aside.
         *
         * @param[in] _a  the first iterator, forwarded.
         * @param[in] _b  the second, forwarded.
         */
        template<typename IterA,
                 typename IterB>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<way<IterA, IterB>::value == 3>::type
        operator()(
            IterA&& _a,
            IterB&& _b
        ) const noexcept(noexcept(*static_cast<IterA&&>(_a) =
                                      iter_swap_fn::exchange_move(
                                          static_cast<IterB&&>(_b),
                                          static_cast<IterA&&>(_a))))
        {
            *static_cast<IterA&&>(_a) =
                iter_swap_fn::exchange_move(static_cast<IterB&&>(_b),
                                            static_cast<IterA&&>(_a));

            return;
        }
    };

}  // iter_swap_fn

}  // internal

namespace ranges
{

inline namespace cpo
{

    // iter_swap
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr re_std::internal::iter_swap_fn::object iter_swap =
        re_std::internal::iter_swap_fn::object();
#else
    static constexpr re_std::internal::iter_swap_fn::object iter_swap =
        re_std::internal::iter_swap_fn::object();
#endif

}  // cpo

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_SWAP_HPP
