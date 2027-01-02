/*******************************************************************************
* djinterp [re_std]                                           concept_traits.hpp
*
* the concepts of <concepts> as traits, for the levels that have no concepts:
*   What stands on movable, regular, predicate and their kin - the checks of
* iterators, and the algorithms of ranges - is to be there from C++11, and to
* say the same at every level. So each concept that it needs has a trait here,
* of nearly the concept's name: from C++20 the trait asks the concept itself,
* and below it asks the same questions by the well-formedness of expressions.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that has one text for all levels; a program
* names the concepts.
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
* path:      /inc/re_std/cpp/concepts/concept_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_CONCEPT_TRAITS_HPP
#define RE_STD_CONCEPTS_CONCEPT_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // common_reference, is_...
#include "../utility/declval.hpp"          // declval
#include "./ranges_swap.hpp"               // ranges::swap

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./assignable_from.hpp"        // assignable_from
    #include "./boolean_testable.hpp"       // boolean_testable
    #include "./common_reference_with.hpp"  // common_reference_with
    #include "./convertible_to.hpp"         // convertible_to
    #include "./copyable.hpp"               // copyable
    #include "./equality_comparable.hpp"    // weakly_equality_comparable_with
    #include "./movable.hpp"                // movable
    #include "./predicate.hpp"              // predicate
    #include "./regular.hpp"                // regular
    #include "./relation.hpp"               // relation
    #include "./semiregular.hpp"            // semiregular
    #include "./totally_ordered.hpp"        // totally_ordered
#endif


namespace re_std
{

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // tests_as_bool
    //   trait: boolean_testable.
    template<typename Type>
    struct tests_as_bool
        : integral_constant<bool, boolean_testable<Type> >
    {};

    // shares_reference
    //   trait: common_reference_with.
    template<typename TypeA,
             typename TypeB>
    struct shares_reference
        : integral_constant<bool, common_reference_with<TypeA, TypeB> >
    {};

    // converts_to
    //   trait: convertible_to.
    template<typename From,
             typename To>
    struct converts_to
        : integral_constant<bool, convertible_to<From, To> >
    {};

    // takes_from
    //   trait: assignable_from.
    template<typename Lhs,
             typename Rhs>
    struct takes_from
        : integral_constant<bool, assignable_from<Lhs, Rhs> >
    {};

    // compares_equal
    //   trait: weakly_equality_comparable_with.
    template<typename TypeA,
             typename TypeB>
    struct compares_equal
        : integral_constant<bool,
                            weakly_equality_comparable_with<TypeA, TypeB> >
    {};

    // is_movable
    //   trait: movable.
    template<typename Type>
    struct is_movable
        : integral_constant<bool, movable<Type> >
    {};

    // is_copyable
    //   trait: copyable.
    template<typename Type>
    struct is_copyable
        : integral_constant<bool, copyable<Type> >
    {};

    // is_semiregular
    //   trait: semiregular.
    template<typename Type>
    struct is_semiregular
        : integral_constant<bool, semiregular<Type> >
    {};

    // is_regular
    //   trait: regular.
    template<typename Type>
    struct is_regular
        : integral_constant<bool, regular<Type> >
    {};

    // is_totally_ordered
    //   trait: totally_ordered.
    template<typename Type>
    struct is_totally_ordered
        : integral_constant<bool, totally_ordered<Type> >
    {};

    // is_predicate
    //   trait: predicate.
    template<typename    Func,
             typename... Args>
    struct is_predicate
        : integral_constant<bool, predicate<Func, Args...> >
    {};

    // is_relation
    //   trait: relation, and so equivalence_relation and strict_weak_order,
    // which ask the same of the compiler.
    template<typename Rel,
             typename TypeA,
             typename TypeB>
    struct is_relation
        : integral_constant<bool, relation<Rel, TypeA, TypeB> >
    {};

#else

    // tests_as_bool
    //   trait: whether a value can be a condition, and so can its negation:
    // boolean_testable.
    template<typename Type,
             typename = void>
    struct tests_as_bool
        : false_type
    {};

    // tests_as_bool<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct tests_as_bool<
        Type,
        typename enable_if<
            ( (is_convertible<Type, bool>::value) &&
              (is_convertible<decltype(!re_std::declval<Type>()),
                              bool>::value) )>::type>
        : true_type
    {};

    // shares_reference
    //   trait: whether two types convert to a common reference of theirs,
    // whichever comes first: common_reference_with.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct shares_reference
        : false_type
    {};

    // shares_reference<TypeA, TypeB, void_t<...>>
    //   trait: that, of two that have one.
    template<typename TypeA,
             typename TypeB>
    struct shares_reference<
        TypeA,
        TypeB,
        void_t<typename common_reference<TypeA, TypeB>::type,
               typename common_reference<TypeB, TypeA>::type> >
        : integral_constant<
              bool,
              ( (is_same<typename common_reference<TypeA, TypeB>::type,
                         typename common_reference<TypeB,
                                                   TypeA>::type>::value)  &&
                (is_convertible<TypeA,
                                typename common_reference<
                                    TypeA, TypeB>::type>::value)          &&
                (is_convertible<TypeB,
                                typename common_reference<
                                    TypeA, TypeB>::type>::value) )>
    {};

    // converts_to
    //   trait: whether a From becomes a To by itself, and by being told to as
    // well: convertible_to.
    template<typename From,
             typename To>
    struct converts_to
        : integral_constant<bool,
                            ( (is_convertible<From, To>::value) &&
                              (is_constructible<To, From>::value) )>
    {};

    // gives_itself_assigned
    //   trait: whether lhs = rhs is an Lhs.
    template<typename Lhs,
             typename Rhs,
             typename = void>
    struct gives_itself_assigned
        : false_type
    {};

    // gives_itself_assigned<Lhs, Rhs, void_t<...>>
    //   trait: that, where there is such an assignment.
    template<typename Lhs,
             typename Rhs>
    struct gives_itself_assigned<
        Lhs,
        Rhs,
        void_t<decltype(re_std::declval<Lhs>() = re_std::declval<Rhs>())> >
        : is_same<decltype(re_std::declval<Lhs>() = re_std::declval<Rhs>()),
                  Lhs>
    {};

    // takes_from
    //   trait: whether an Lhs, an lvalue, takes the value of an Rhs:
    // assignable_from.
    template<typename Lhs,
             typename Rhs>
    struct takes_from
        : conjunction<
              is_lvalue_reference<Lhs>,
              shares_reference<const typename remove_reference<Lhs>::type&,
                               const typename remove_reference<Rhs>::type&>,
              gives_itself_assigned<Lhs, Rhs> >
    {};

    // compares_equal
    //   trait: whether a const TypeA and a const TypeB can be compared by ==
    // and !=, both ways round: weakly_equality_comparable_with.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct compares_equal
        : false_type
    {};

    // const_lvalue
    //   type: a const lvalue of a type.
    template<typename Type>
    using const_lvalue = const typename remove_reference<Type>::type&;

    // compares_equal<TypeA, TypeB, enable_if<...>>
    //   trait: true.
    template<typename TypeA,
             typename TypeB>
    struct compares_equal<
        TypeA,
        TypeB,
        typename enable_if<
            ( (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<TypeA> >() ==
                   re_std::declval<const_lvalue<TypeB> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<TypeA> >() !=
                   re_std::declval<const_lvalue<TypeB> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<TypeB> >() ==
                   re_std::declval<const_lvalue<TypeA> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<TypeB> >() !=
                   re_std::declval<const_lvalue<TypeA> >())>::value) )>::type>
        : true_type
    {};

    // compares_in_order
    //   trait: whether two values of a type can be compared by <, >, <= and >=.
    template<typename Type,
             typename = void>
    struct compares_in_order
        : false_type
    {};

    // compares_in_order<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct compares_in_order<
        Type,
        typename enable_if<
            ( (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<Type> >() <
                   re_std::declval<const_lvalue<Type> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<Type> >() >
                   re_std::declval<const_lvalue<Type> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<Type> >() <=
                   re_std::declval<const_lvalue<Type> >())>::value)  &&
              (tests_as_bool<decltype(
                   re_std::declval<const_lvalue<Type> >() >=
                   re_std::declval<const_lvalue<Type> >())>::value) )>::type>
        : true_type
    {};

    // is_ranges_swappable
    //   trait: whether ranges::swap takes two of a type: swappable.
    template<typename Type,
             typename = void>
    struct is_ranges_swappable
        : false_type
    {};

    // is_ranges_swappable<Type, void_t<...>>
    //   trait: true.
    template<typename Type>
    struct is_ranges_swappable<
        Type,
        void_t<decltype(ranges::swap(re_std::declval<Type&>(),
                                     re_std::declval<Type&>()))> >
        : true_type
    {};

    // is_movable
    //   trait: whether a type is an object's, and can be moved, assigned to and
    // swapped: movable.
    template<typename Type>
    struct is_movable
        : conjunction<is_object<Type>,
                      is_nothrow_destructible<Type>,
                      is_move_constructible<Type>,
                      is_convertible<Type, Type>,
                      takes_from<Type&, Type>,
                      is_ranges_swappable<Type> >
    {};

    // is_copyable
    //   trait: whether a movable type can be copied too, from whatever kind of
    // value: copyable.
    template<typename Type>
    struct is_copyable
        : conjunction<is_movable<Type>,
                      is_copy_constructible<Type>,
                      is_convertible<Type&, Type>,
                      is_convertible<const Type&, Type>,
                      is_convertible<const Type, Type>,
                      takes_from<Type&, Type&>,
                      takes_from<Type&, const Type&>,
                      takes_from<Type&, const Type> >
    {};

    // is_semiregular
    //   trait: whether a copyable type can be made of nothing: semiregular.
    template<typename Type>
    struct is_semiregular
        : conjunction<is_copyable<Type>,
                      is_default_constructible<Type> >
    {};

    // is_regular
    //   trait: whether a semiregular type can be compared by ==: regular.
    template<typename Type>
    struct is_regular
        : conjunction<is_semiregular<Type>,
                      compares_equal<Type, Type> >
    {};

    // is_totally_ordered
    //   trait: whether a type has all six comparisons: totally_ordered.
    template<typename Type>
    struct is_totally_ordered
        : conjunction<compares_equal<Type, Type>,
                      compares_in_order<Type> >
    {};

    // is_predicate_call
    //   trait: whether a call gives a condition.
    template<typename    Enable,
             typename    Func,
             typename... Args>
    struct is_predicate_call
        : false_type
    {};

    // is_predicate_call<void_t<...>, Func, Args...>
    //   trait: that, of a call that there is.
    template<typename    Func,
             typename... Args>
    struct is_predicate_call<
        void_t<typename invoke_result<Func, Args...>::type>,
        Func,
        Args...>
        : tests_as_bool<typename invoke_result<Func, Args...>::type>
    {};

    // is_predicate
    //   trait: whether something can be called and gives a condition:
    // predicate.
    template<typename    Func,
             typename... Args>
    struct is_predicate
        : is_predicate_call<void, Func, Args...>
    {};

    // is_relation
    //   trait: whether a predicate takes two values of either type, whichever
    // comes first: relation, and so equivalence_relation and
    // strict_weak_order, which ask the same of the compiler.
    template<typename Rel,
             typename TypeA,
             typename TypeB>
    struct is_relation
        : conjunction<is_predicate<Rel, TypeA, TypeA>,
                      is_predicate<Rel, TypeB, TypeB>,
                      is_predicate<Rel, TypeA, TypeB>,
                      is_predicate<Rel, TypeB, TypeA> >
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CONCEPTS_CONCEPT_TRAITS_HPP
