/*******************************************************************************
* djinterp [re_std]                                   algorithm_requirements.hpp
*
* what the algorithms of ranges ask of the iterators they work on:
*   indirectly_movable, indirectly_movable_storable, indirectly_copyable,
* indirectly_copyable_storable, indirectly_swappable, indirectly_comparable,
* permutable, mergeable and sortable: whether elements can be moved, copied,
* exchanged, compared, put in another order, merged and sorted.
*
*   The concepts are C++20's. From C++11 there are traits of the same names with
* is_ before them, for re_std's own algorithms.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sortable and the others, part of re_std's
* <iterator>; it needs C++20 or later.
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
* path:      /inc/re_std/cpp/iterator/algorithm_requirements.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ALGORITHM_REQUIREMENTS_HPP
#define RE_STD_ITERATOR_ALGORITHM_REQUIREMENTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"            // identity
#include "../functional/ranges_comparisons.hpp"  // ranges::less
#include "../type_traits/type_traits.hpp"        // conjunction and others
#include "./indirect_callable.hpp"               // the concepts of functions
#include "./iter_move.hpp"                       // iter_rvalue_reference_t
#include "./iter_reference_t.hpp"                // iter_reference_t
#include "./iter_swap.hpp"                       // ranges::iter_swap
#include "./iter_value_t.hpp"                    // iter_value_t
#include "./iterator_checks.hpp"                 // is_forward_iterator, ...
#include "./projected.hpp"                       // projected

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../concepts/assignable_from.hpp"     // assignable_from
    #include "../concepts/constructible_from.hpp"  // constructible_from
    #include "../concepts/copyable.hpp"            // copyable
    #include "../concepts/movable.hpp"             // movable
#else
    #include "../concepts/concept_traits.hpp"  // is_movable, takes_from
#endif


namespace re_std
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// indirectly_movable
//   concept: what an iterator refers to can be moved to another.
template<typename In,
         typename Out>
concept indirectly_movable
    =  indirectly_readable<In>
    && indirectly_writable<Out, iter_rvalue_reference_t<In> >;

// indirectly_movable_storable
//   concept: the same, by way of a value set aside.
template<typename In,
         typename Out>
concept indirectly_movable_storable
    =  indirectly_movable<In, Out>
    && indirectly_writable<Out, iter_value_t<In> >
    && movable<iter_value_t<In> >
    && constructible_from<iter_value_t<In>, iter_rvalue_reference_t<In> >
    && assignable_from<iter_value_t<In>&, iter_rvalue_reference_t<In> >;

// indirectly_copyable
//   concept: what an iterator refers to can be copied to another.
template<typename In,
         typename Out>
concept indirectly_copyable
    =  indirectly_readable<In>
    && indirectly_writable<Out, iter_reference_t<In> >;

// indirectly_copyable_storable
//   concept: the same, by way of a value set aside.
template<typename In,
         typename Out>
concept indirectly_copyable_storable
    =  indirectly_copyable<In, Out>
    && indirectly_writable<Out, iter_value_t<In>&>
    && indirectly_writable<Out, const iter_value_t<In>&>
    && indirectly_writable<Out, iter_value_t<In>&&>
    && indirectly_writable<Out, const iter_value_t<In>&&>
    && copyable<iter_value_t<In> >
    && constructible_from<iter_value_t<In>, iter_reference_t<In> >
    && assignable_from<iter_value_t<In>&, iter_reference_t<In> >;

// indirectly_swappable
//   concept: what two iterators refer to can be exchanged.
template<typename IterA,
         typename IterB = IterA>
concept indirectly_swappable
    =  indirectly_readable<IterA>
    && indirectly_readable<IterB>
    && requires(const IterA _a,
                const IterB _b)
       {
           ranges::iter_swap(_a, _a);
           ranges::iter_swap(_b, _b);
           ranges::iter_swap(_a, _b);
           ranges::iter_swap(_b, _a);
       };

// indirectly_comparable
//   concept: what two iterators refer to can be compared, once projected.
template<typename IterA,
         typename IterB,
         typename Rel,
         typename ProjA = identity,
         typename ProjB = identity>
concept indirectly_comparable
    = indirect_binary_predicate<Rel,
                                projected<IterA, ProjA>,
                                projected<IterB, ProjB> >;

// permutable
//   concept: the elements can be put in another order.
template<typename Iter>
concept permutable
    =  forward_iterator<Iter>
    && indirectly_movable_storable<Iter, Iter>
    && indirectly_swappable<Iter, Iter>;

// mergeable
//   concept: two ordered sequences can be copied into one.
template<typename IterA,
         typename IterB,
         typename Out,
         typename Rel = ranges::less,
         typename ProjA = identity,
         typename ProjB = identity>
concept mergeable
    =  input_iterator<IterA>
    && input_iterator<IterB>
    && weakly_incrementable<Out>
    && indirectly_copyable<IterA, Out>
    && indirectly_copyable<IterB, Out>
    && indirect_strict_weak_order<Rel,
                                  projected<IterA, ProjA>,
                                  projected<IterB, ProjB> >;

// sortable
//   concept: the elements can be put in the order of a relation.
template<typename Iter,
         typename Rel = ranges::less,
         typename Proj = identity>
concept sortable
    =  permutable<Iter>
    && indirect_strict_weak_order<Rel, projected<Iter, Proj> >;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_indirectly_movable
    //   trait: indirectly_movable.
    template<typename In,
             typename Out>
    struct is_indirectly_movable
        : integral_constant<bool, indirectly_movable<In, Out> >
    {};

    // is_indirectly_movable_storable
    //   trait: indirectly_movable_storable.
    template<typename In,
             typename Out>
    struct is_indirectly_movable_storable
        : integral_constant<bool, indirectly_movable_storable<In, Out> >
    {};

    // is_indirectly_copyable
    //   trait: indirectly_copyable.
    template<typename In,
             typename Out>
    struct is_indirectly_copyable
        : integral_constant<bool, indirectly_copyable<In, Out> >
    {};

    // is_indirectly_copyable_storable
    //   trait: indirectly_copyable_storable.
    template<typename In,
             typename Out>
    struct is_indirectly_copyable_storable
        : integral_constant<bool, indirectly_copyable_storable<In, Out> >
    {};

    // is_indirectly_swappable
    //   trait: indirectly_swappable.
    template<typename IterA,
             typename IterB = IterA>
    struct is_indirectly_swappable
        : integral_constant<bool, indirectly_swappable<IterA, IterB> >
    {};

    // is_indirectly_comparable
    //   trait: indirectly_comparable.
    template<typename IterA,
             typename IterB,
             typename Rel,
             typename ProjA = identity,
             typename ProjB = identity>
    struct is_indirectly_comparable
        : integral_constant<
              bool,
              indirectly_comparable<IterA, IterB, Rel, ProjA, ProjB> >
    {};

    // is_permutable
    //   trait: permutable.
    template<typename Iter>
    struct is_permutable
        : integral_constant<bool, permutable<Iter> >
    {};

    // is_mergeable
    //   trait: mergeable.
    template<typename IterA,
             typename IterB,
             typename Out,
             typename Rel = ranges::less,
             typename ProjA = identity,
             typename ProjB = identity>
    struct is_mergeable
        : integral_constant<bool,
                            mergeable<IterA, IterB, Out, Rel, ProjA, ProjB> >
    {};

    // is_sortable
    //   trait: sortable.
    template<typename Iter,
             typename Rel = ranges::less,
             typename Proj = identity>
    struct is_sortable
        : integral_constant<bool, sortable<Iter, Rel, Proj> >
    {};

#else

    // is_written_with
    //   trait: whether the type that Alias has of an iterator can be written
    // through another: false, where it has none.
    template<template<typename> class Alias,
             typename                 In,
             typename                 Out,
             typename = void>
    struct is_written_with
        : false_type
    {};

    // is_written_with<Alias, In, Out, void_t<...>>
    //   trait: that.
    template<template<typename> class Alias,
             typename                 In,
             typename                 Out>
    struct is_written_with<Alias, In, Out, void_t<Alias<In> > >
        : is_indirectly_writable<Out, Alias<In> >
    {};

    // is_indirectly_movable
    //   trait: indirectly_movable.
    template<typename In,
             typename Out>
    struct is_indirectly_movable
        : conjunction<is_indirectly_readable<In>,
                      is_written_with<iter_rvalue_reference_t, In, Out> >
    {};

    // is_set_aside
    //   trait: whether an iterator's value can be made of what Alias has of the
    // iterator, and take its value.
    template<template<typename> class Alias,
             typename                 In,
             typename = void>
    struct is_set_aside
        : false_type
    {};

    // is_set_aside<Alias, In, void_t<...>>
    //   trait: that.
    template<template<typename> class Alias,
             typename                 In>
    struct is_set_aside<Alias, In, void_t<Alias<In>, iter_value_t<In> > >
        : conjunction<is_constructible<iter_value_t<In>, Alias<In> >,
                      takes_from<iter_value_t<In>&, Alias<In> > >
    {};

    // const_iter_value_t
    //   type: an iterator's value, const.
    template<typename In>
    using const_iter_value_t = const iter_value_t<In>;

    // iter_value_lvalue_t
    //   type: a reference to an iterator's value.
    template<typename In>
    using iter_value_lvalue_t = iter_value_t<In>&;

    // const_iter_value_lvalue_t
    //   type: a reference to an iterator's value, const.
    template<typename In>
    using const_iter_value_lvalue_t = const iter_value_t<In>&;

    // is_indirectly_movable_storable
    //   trait: indirectly_movable_storable.
    template<typename In,
             typename Out>
    struct is_indirectly_movable_storable
        : conjunction<is_indirectly_movable<In, Out>,
                      is_written_with<iter_value_t, In, Out>,
                      is_set_aside<iter_rvalue_reference_t, In>,
                      is_movable<iter_value_t<In> > >
    {};

    // is_indirectly_copyable
    //   trait: indirectly_copyable.
    template<typename In,
             typename Out>
    struct is_indirectly_copyable
        : conjunction<is_indirectly_readable<In>,
                      is_written_with<iter_reference_t, In, Out> >
    {};

    // is_indirectly_copyable_storable
    //   trait: indirectly_copyable_storable.
    template<typename In,
             typename Out>
    struct is_indirectly_copyable_storable
        : conjunction<is_indirectly_copyable<In, Out>,
                      is_written_with<iter_value_lvalue_t, In, Out>,
                      is_written_with<const_iter_value_lvalue_t, In, Out>,
                      is_written_with<iter_value_t, In, Out>,
                      is_written_with<const_iter_value_t, In, Out>,
                      is_set_aside<iter_reference_t, In>,
                      is_copyable<iter_value_t<In> > >
    {};

    // is_iter_swapped
    //   trait: whether ranges::iter_swap takes two iterators.
    template<typename IterA,
             typename IterB,
             typename = void>
    struct is_iter_swapped
        : false_type
    {};

    // is_iter_swapped<IterA, IterB, void_t<...>>
    //   trait: true.
    template<typename IterA,
             typename IterB>
    struct is_iter_swapped<
        IterA,
        IterB,
        void_t<decltype(ranges::iter_swap(re_std::declval<const IterA&>(),
                                          re_std::declval<const IterB&>()))> >
        : true_type
    {};

    // is_indirectly_swappable
    //   trait: indirectly_swappable.
    template<typename IterA,
             typename IterB = IterA>
    struct is_indirectly_swappable
        : conjunction<is_indirectly_readable<IterA>,
                      is_indirectly_readable<IterB>,
                      is_iter_swapped<IterA, IterA>,
                      is_iter_swapped<IterB, IterB>,
                      is_iter_swapped<IterA, IterB>,
                      is_iter_swapped<IterB, IterA> >
    {};

    // can_be_projected
    //   trait: whether projected<Iter, Proj> has a meaning: not here.
    template<typename Iter,
             typename Proj,
             typename = void>
    struct can_be_projected
        : false_type
    {};

    // can_be_projected<Iter, Proj, void_t<...>>
    //   trait: true.
    template<typename Iter,
             typename Proj>
    struct can_be_projected<Iter, Proj, void_t<projected<Iter, Proj> > >
        : true_type
    {};

    // is_compared_projected
    //   trait: whether Check holds of a relation and two projected iterators,
    // where both can be projected: false here.
    template<template<typename, typename, typename> class Check,
             typename                                     Rel,
             typename                                     IterA,
             typename                                     ProjA,
             typename                                     IterB,
             typename                                     ProjB,
             bool = ( (can_be_projected<IterA, ProjA>::value) &&
                      (can_be_projected<IterB, ProjB>::value) )>
    struct is_compared_projected
        : false_type
    {};

    // is_compared_projected<Check, Rel, IterA, ProjA, IterB, ProjB, true>
    //   trait: that.
    template<template<typename, typename, typename> class Check,
             typename                                     Rel,
             typename                                     IterA,
             typename                                     ProjA,
             typename                                     IterB,
             typename                                     ProjB>
    struct is_compared_projected<Check, Rel, IterA, ProjA, IterB, ProjB, true>
        : Check<Rel, projected<IterA, ProjA>, projected<IterB, ProjB> >
    {};

    // is_indirectly_comparable
    //   trait: indirectly_comparable.
    template<typename IterA,
             typename IterB,
             typename Rel,
             typename ProjA = identity,
             typename ProjB = identity>
    struct is_indirectly_comparable
        : is_compared_projected<is_indirect_binary_predicate,
                                Rel,
                                IterA,
                                ProjA,
                                IterB,
                                ProjB>
    {};

    // is_permutable
    //   trait: permutable.
    template<typename Iter>
    struct is_permutable
        : conjunction<is_forward_iterator<Iter>,
                      is_indirectly_movable_storable<Iter, Iter>,
                      is_indirectly_swappable<Iter, Iter> >
    {};

    // is_mergeable
    //   trait: mergeable.
    template<typename IterA,
             typename IterB,
             typename Out,
             typename Rel   = ranges::less,
             typename ProjA = identity,
             typename ProjB = identity>
    struct is_mergeable
        : conjunction<is_input_iterator<IterA>,
                      is_input_iterator<IterB>,
                      is_weakly_incrementable<Out>,
                      is_indirectly_copyable<IterA, Out>,
                      is_indirectly_copyable<IterB, Out>,
                      is_compared_projected<is_indirect_strict_weak_order,
                                            Rel,
                                            IterA,
                                            ProjA,
                                            IterB,
                                            ProjB> >
    {};

    // is_sortable
    //   trait: sortable.
    template<typename Iter,
             typename Rel  = ranges::less,
             typename Proj = identity>
    struct is_sortable
        : conjunction<is_permutable<Iter>,
                      is_compared_projected<is_indirect_strict_weak_order,
                                            Rel,
                                            Iter,
                                            Proj,
                                            Iter,
                                            Proj> >
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ALGORITHM_REQUIREMENTS_HPP
