/*******************************************************************************
* djinterp [re_std]                                        indirect_callable.hpp
*
* the concepts of functions that are called with what iterators refer to:
*   indirectly_unary_invocable, indirectly_regular_unary_invocable,
* indirect_unary_predicate, indirect_binary_predicate,
* indirect_equivalence_relation and indirect_strict_weak_order; and
* indirect_result_t, the type that such a function gives.
*
*   An algorithm calls its function with what * gives, and with values it has
* set aside, so each has to take both, in every combination. The common
* reference that C++20 asked for besides is no longer asked: since C++26, as a
* correction of C++20.
*
*   The concepts are C++20's. From C++11 there are traits of the same names with
* is_ before them, for re_std's own algorithms.
*
* HOW TO USE
* ----------
*   Include this header for re_std::indirect_unary_predicate and the others,
* part of re_std's <iterator>; the concepts need C++20 or later, and
* re_std::indirect_result_t C++11.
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
* path:      /inc/re_std/cpp/iterator/indirect_callable.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INDIRECT_CALLABLE_HPP
#define RE_STD_ITERATOR_INDIRECT_CALLABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant,
                                           // invoke_result, is_...
#include "./indirect_value_t.hpp"  // indirect_value_t
#include "./iter_reference_t.hpp"  // iter_reference_t
#include "./iterator_checks.hpp"   // is_indirectly_readable

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../concepts/common_reference_with.hpp"  // common_reference_with
    #include "../concepts/copy_constructible.hpp"     // copy_constructible
    #include "../concepts/equivalence_relation.hpp"   // equivalence_relation
    #include "../concepts/invocable.hpp"              // invocable
    #include "../concepts/predicate.hpp"              // predicate
    #include "../concepts/regular_invocable.hpp"      // regular_invocable
    #include "../concepts/strict_weak_order.hpp"      // strict_weak_order
#else
    #include "../concepts/concept_traits.hpp"  // is_predicate, is_relation
#endif


namespace re_std
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// indirectly_unary_invocable
//   concept: what can be called with what an iterator refers to.
template<typename Func,
         typename Iter>
concept indirectly_unary_invocable
    =  indirectly_readable<Iter>
    && copy_constructible<Func>
    && invocable<Func&, internal::indirect_value_t<Iter> >
    && invocable<Func&, iter_reference_t<Iter> >
    && common_reference_with<
           invoke_result_t<Func&, internal::indirect_value_t<Iter> >,
           invoke_result_t<Func&, iter_reference_t<Iter> > >;

// indirectly_regular_unary_invocable
//   concept: the same, of a function that gives like for like.
template<typename Func,
         typename Iter>
concept indirectly_regular_unary_invocable
    =  indirectly_readable<Iter>
    && copy_constructible<Func>
    && regular_invocable<Func&, internal::indirect_value_t<Iter> >
    && regular_invocable<Func&, iter_reference_t<Iter> >
    && common_reference_with<
           invoke_result_t<Func&, internal::indirect_value_t<Iter> >,
           invoke_result_t<Func&, iter_reference_t<Iter> > >;

// indirect_unary_predicate
//   concept: a condition on what an iterator refers to.
template<typename Func,
         typename Iter>
concept indirect_unary_predicate
    =  indirectly_readable<Iter>
    && copy_constructible<Func>
    && predicate<Func&, internal::indirect_value_t<Iter> >
    && predicate<Func&, iter_reference_t<Iter> >;

// indirect_binary_predicate
//   concept: a condition on what two iterators refer to.
template<typename Func,
         typename IterA,
         typename IterB>
concept indirect_binary_predicate
    =  indirectly_readable<IterA>
    && indirectly_readable<IterB>
    && copy_constructible<Func>
    && predicate<Func&,
                 internal::indirect_value_t<IterA>,
                 internal::indirect_value_t<IterB> >
    && predicate<Func&,
                 internal::indirect_value_t<IterA>,
                 iter_reference_t<IterB> >
    && predicate<Func&,
                 iter_reference_t<IterA>,
                 internal::indirect_value_t<IterB> >
    && predicate<Func&,
                 iter_reference_t<IterA>,
                 iter_reference_t<IterB> >;

// indirect_equivalence_relation
//   concept: a relation that says whether what two iterators refer to is
// alike.
template<typename Func,
         typename IterA,
         typename IterB = IterA>
concept indirect_equivalence_relation
    =  indirectly_readable<IterA>
    && indirectly_readable<IterB>
    && copy_constructible<Func>
    && equivalence_relation<Func&,
                            internal::indirect_value_t<IterA>,
                            internal::indirect_value_t<IterB> >
    && equivalence_relation<Func&,
                            internal::indirect_value_t<IterA>,
                            iter_reference_t<IterB> >
    && equivalence_relation<Func&,
                            iter_reference_t<IterA>,
                            internal::indirect_value_t<IterB> >
    && equivalence_relation<Func&,
                            iter_reference_t<IterA>,
                            iter_reference_t<IterB> >;

// indirect_strict_weak_order
//   concept: an order of what two iterators refer to.
template<typename Func,
         typename IterA,
         typename IterB = IterA>
concept indirect_strict_weak_order
    =  indirectly_readable<IterA>
    && indirectly_readable<IterB>
    && copy_constructible<Func>
    && strict_weak_order<Func&,
                         internal::indirect_value_t<IterA>,
                         internal::indirect_value_t<IterB> >
    && strict_weak_order<Func&,
                         internal::indirect_value_t<IterA>,
                         iter_reference_t<IterB> >
    && strict_weak_order<Func&,
                         iter_reference_t<IterA>,
                         internal::indirect_value_t<IterB> >
    && strict_weak_order<Func&,
                         iter_reference_t<IterA>,
                         iter_reference_t<IterB> >;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_indirectly_unary_invocable
    //   trait: indirectly_unary_invocable.
    template<typename Func,
             typename Iter>
    struct is_indirectly_unary_invocable
        : integral_constant<bool, indirectly_unary_invocable<Func, Iter> >
    {};

    // is_indirectly_regular_unary_invocable
    //   trait: indirectly_regular_unary_invocable.
    template<typename Func,
             typename Iter>
    struct is_indirectly_regular_unary_invocable
        : integral_constant<bool,
                            indirectly_regular_unary_invocable<Func, Iter> >
    {};

    // is_indirect_unary_predicate
    //   trait: indirect_unary_predicate.
    template<typename Func,
             typename Iter>
    struct is_indirect_unary_predicate
        : integral_constant<bool, indirect_unary_predicate<Func, Iter> >
    {};

    // is_indirect_binary_predicate
    //   trait: indirect_binary_predicate.
    template<typename Func,
             typename IterA,
             typename IterB>
    struct is_indirect_binary_predicate
        : integral_constant<bool,
                            indirect_binary_predicate<Func, IterA, IterB> >
    {};

    // is_indirect_equivalence_relation
    //   trait: indirect_equivalence_relation.
    template<typename Func,
             typename IterA,
             typename IterB = IterA>
    struct is_indirect_equivalence_relation
        : integral_constant<bool,
                            indirect_equivalence_relation<Func, IterA, IterB> >
    {};

    // is_indirect_strict_weak_order
    //   trait: indirect_strict_weak_order.
    template<typename Func,
             typename IterA,
             typename IterB = IterA>
    struct is_indirect_strict_weak_order
        : integral_constant<bool,
                            indirect_strict_weak_order<Func, IterA, IterB> >
    {};

#else

    // calls_alike
    //   trait: whether a function called in two ways gives results that have a
    // common reference.
    template<typename Func,
             typename ArgA,
             typename ArgB,
             typename = void>
    struct calls_alike
        : false_type
    {};

    // calls_alike<Func, ArgA, ArgB, void_t<...>>
    //   trait: that, where it can be called in both.
    template<typename Func,
             typename ArgA,
             typename ArgB>
    struct calls_alike<
        Func,
        ArgA,
        ArgB,
        void_t<typename invoke_result<Func, ArgA>::type,
               typename invoke_result<Func, ArgB>::type> >
        : shares_reference<typename invoke_result<Func, ArgA>::type,
                           typename invoke_result<Func, ArgB>::type>
    {};

    // is_called_with
    //   trait: whether a function is called with an iterator's value, and with
    // what it refers to, and gives results that have a common reference.
    template<typename Func,
             typename Iter,
             typename = void>
    struct is_called_with
        : false_type
    {};

    // is_called_with<Func, Iter, void_t<...>>
    //   trait: that.
    template<typename Func,
             typename Iter>
    struct is_called_with<Func,
                          Iter,
                          void_t<indirect_value_t<Iter>,
                                 iter_reference_t<Iter> > >
        : calls_alike<Func&,
                      indirect_value_t<Iter>,
                      iter_reference_t<Iter> >
    {};

    // is_indirectly_unary_invocable
    //   trait: indirectly_unary_invocable.
    template<typename Func,
             typename Iter>
    struct is_indirectly_unary_invocable
        : conjunction<is_indirectly_readable<Iter>,
                      is_copy_constructible<Func>,
                      is_called_with<Func, Iter> >
    {};

    // is_indirectly_regular_unary_invocable
    //   trait: indirectly_regular_unary_invocable.
    template<typename Func,
             typename Iter>
    struct is_indirectly_regular_unary_invocable
        : is_indirectly_unary_invocable<Func, Iter>
    {};

    // is_condition_on
    //   trait: whether a function is a condition on an iterator's value, and
    // on what it refers to.
    template<typename Func,
             typename Iter,
             typename = void>
    struct is_condition_on
        : false_type
    {};

    // is_condition_on<Func, Iter, void_t<...>>
    //   trait: that.
    template<typename Func,
             typename Iter>
    struct is_condition_on<Func,
                           Iter,
                           void_t<indirect_value_t<Iter>,
                                  iter_reference_t<Iter> > >
        : conjunction<is_predicate<Func&, indirect_value_t<Iter> >,
                      is_predicate<Func&, iter_reference_t<Iter> > >
    {};

    // is_indirect_unary_predicate
    //   trait: indirect_unary_predicate.
    template<typename Func,
             typename Iter>
    struct is_indirect_unary_predicate
        : conjunction<is_indirectly_readable<Iter>,
                      is_copy_constructible<Func>,
                      is_condition_on<Func, Iter> >
    {};

    // is_condition_on_both
    //   trait: whether a function is a condition on the values of two
    // iterators, on what they refer to, and on one of each.
    template<typename Func,
             typename IterA,
             typename IterB,
             typename = void>
    struct is_condition_on_both
        : false_type
    {};

    // is_condition_on_both<Func, IterA, IterB, void_t<...>>
    //   trait: that.
    template<typename Func,
             typename IterA,
             typename IterB>
    struct is_condition_on_both<
        Func,
        IterA,
        IterB,
        void_t<indirect_value_t<IterA>,
               indirect_value_t<IterB>,
               iter_reference_t<IterA>,
               iter_reference_t<IterB> > >
        : conjunction<is_predicate<Func&,
                                   indirect_value_t<IterA>,
                                   indirect_value_t<IterB> >,
                      is_predicate<Func&,
                                   indirect_value_t<IterA>,
                                   iter_reference_t<IterB> >,
                      is_predicate<Func&,
                                   iter_reference_t<IterA>,
                                   indirect_value_t<IterB> >,
                      is_predicate<Func&,
                                   iter_reference_t<IterA>,
                                   iter_reference_t<IterB> > >
    {};

    // is_indirect_binary_predicate
    //   trait: indirect_binary_predicate.
    template<typename Func,
             typename IterA,
             typename IterB>
    struct is_indirect_binary_predicate
        : conjunction<is_indirectly_readable<IterA>,
                      is_indirectly_readable<IterB>,
                      is_copy_constructible<Func>,
                      is_condition_on_both<Func, IterA, IterB> >
    {};

    // is_indirect_strict_weak_order
    //   trait: indirect_strict_weak_order.
    template<typename Func,
             typename IterA,
             typename IterB = IterA>
    struct is_indirect_strict_weak_order
        : conjunction<is_indirect_binary_predicate<Func, IterA, IterB>,
                      is_indirect_binary_predicate<Func, IterB, IterA>,
                      is_indirect_binary_predicate<Func, IterA, IterA>,
                      is_indirect_binary_predicate<Func, IterB, IterB> >
    {};

    // is_indirect_equivalence_relation
    //   trait: indirect_equivalence_relation, of which the compiler is asked
    // the same.
    template<typename Func,
             typename IterA,
             typename IterB = IterA>
    struct is_indirect_equivalence_relation
        : is_indirect_strict_weak_order<Func, IterA, IterB>
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // indirect_result
    //   trait: what a function gives for what some iterators refer to, if they
    // can be read and it can be called with that: nothing here.
    template<typename    Enable,
             typename    Func,
             typename... Iters>
    struct indirect_result
    {};

    // indirect_result<enable_if<...>, Func, Iters...>
    //   trait: that.
    template<typename    Func,
             typename... Iters>
    struct indirect_result<
        typename enable_if<
            conjunction<is_indirectly_readable<Iters>...>::value>::type,
        Func,
        Iters...>
        : invoke_result<Func, iter_reference_t<Iters>...>
    {};

}  // internal

// indirect_result_t
//   type: what a function gives for what some iterators refer to.
template<typename    Func,
         typename... Iters>
using indirect_result_t =
    typename internal::indirect_result<void, Func, Iters...>::type;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_INDIRECT_CALLABLE_HPP
