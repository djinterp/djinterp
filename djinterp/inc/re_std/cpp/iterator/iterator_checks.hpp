/*******************************************************************************
* djinterp [re_std]                                          iterator_checks.hpp
*
* the concepts of iterators as traits, for the levels that have no concepts:
*   re_std's algorithms of ranges, its views and its iterator adaptors are there
* from C++11, and refuse at every level what the standard's refuse. Each asks
* one of these: from C++20 the trait asks the concept (iterator_concepts.hpp),
* and below it asks the same questions by the well-formedness of expressions.
*
*   Three things differ below C++20. An iterator's elements lie side by side if
* it is a pointer, and no other iterator can say so there. A sentinel is kept
* from telling its distance by a specialization of disables_sized_sentinel, as
* the constant disable_sized_sentinel_for is a variable template. And void will
* do for a difference type: std's back_insert_iterator has no other there.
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
* path:      /inc/re_std/cpp/iterator/iterator_checks.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ITERATOR_CHECKS_HPP
#define RE_STD_ITERATOR_CHECKS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant and others

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./iterator_concepts.hpp"  // the concepts
#else
    #include "../concepts/concept_traits.hpp"  // is_movable, is_regular, ...
    #include "../utility/declval.hpp"          // declval
    #include "./contiguous_iterator_tag.hpp"   // contiguous_iterator_tag
    #include "./iter_concept.hpp"              // is_iterator_kind
    #include "./iter_difference_t.hpp"         // iter_difference_t
    #include "./iter_move.hpp"                 // iter_rvalue_reference_t
    #include "./iter_reference_t.hpp"          // iter_reference_t
    #include "./iter_value_t.hpp"              // iter_value_t
#endif


namespace re_std
{

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_indirectly_readable
    //   trait: indirectly_readable.
    template<typename In>
    struct is_indirectly_readable
        : integral_constant<bool, indirectly_readable<In> >
    {};

    // is_indirectly_writable
    //   trait: indirectly_writable.
    template<typename Out,
             typename Type>
    struct is_indirectly_writable
        : integral_constant<bool, indirectly_writable<Out, Type> >
    {};

    // is_weakly_incrementable
    //   trait: weakly_incrementable.
    template<typename Iter>
    struct is_weakly_incrementable
        : integral_constant<bool, weakly_incrementable<Iter> >
    {};

    // is_incrementable
    //   trait: incrementable.
    template<typename Iter>
    struct is_incrementable
        : integral_constant<bool, incrementable<Iter> >
    {};

    // is_any_iterator
    //   trait: input_or_output_iterator.
    template<typename Iter>
    struct is_any_iterator
        : integral_constant<bool, input_or_output_iterator<Iter> >
    {};

    // is_sentinel_for
    //   trait: sentinel_for.
    template<typename Sent,
             typename Iter>
    struct is_sentinel_for
        : integral_constant<bool, sentinel_for<Sent, Iter> >
    {};

    // is_sized_sentinel_for
    //   trait: sized_sentinel_for.
    template<typename Sent,
             typename Iter>
    struct is_sized_sentinel_for
        : integral_constant<bool, sized_sentinel_for<Sent, Iter> >
    {};

    // is_input_iterator
    //   trait: input_iterator.
    template<typename Iter>
    struct is_input_iterator
        : integral_constant<bool, input_iterator<Iter> >
    {};

    // is_output_iterator
    //   trait: output_iterator.
    template<typename Iter,
             typename Type>
    struct is_output_iterator
        : integral_constant<bool, output_iterator<Iter, Type> >
    {};

    // is_forward_iterator
    //   trait: forward_iterator.
    template<typename Iter>
    struct is_forward_iterator
        : integral_constant<bool, forward_iterator<Iter> >
    {};

    // is_bidirectional_iterator
    //   trait: bidirectional_iterator.
    template<typename Iter>
    struct is_bidirectional_iterator
        : integral_constant<bool, bidirectional_iterator<Iter> >
    {};

    // is_random_access_iterator
    //   trait: random_access_iterator.
    template<typename Iter>
    struct is_random_access_iterator
        : integral_constant<bool, random_access_iterator<Iter> >
    {};

    // is_contiguous_iterator
    //   trait: contiguous_iterator.
    template<typename Iter>
    struct is_contiguous_iterator
        : integral_constant<bool, contiguous_iterator<Iter> >
    {};

#else

    // is_difference
    //   trait: whether a type can be an iterator's difference type: a signed
    // integer, or void, which up to C++17 is that of std's output iterators.
    template<typename Type>
    struct is_difference
        : integral_constant<bool,
                            ( ( (is_integral<Type>::value) &&
                                (is_signed<Type>::value) ) ||
                              (is_void<Type>::value) )>
    {};

    // is_indirectly_readable
    //   trait: whether a type can be read through by *: indirectly_readable.
    template<typename In,
             typename = void>
    struct is_indirectly_readable
        : false_type
    {};

    // is_indirectly_readable<In, void_t<...>>
    //   trait: that, of one with a value, a reference and an rvalue reference.
    template<typename In>
    struct is_indirectly_readable<
        In,
        void_t<iter_value_t<In>,
               iter_reference_t<const typename remove_cvref<In>::type>,
               iter_rvalue_reference_t<
                   const typename remove_cvref<In>::type> > >
        : conjunction<
              is_same<iter_reference_t<const typename remove_cvref<In>::type>,
                      iter_reference_t<typename remove_cvref<In>::type> >,
              is_same<iter_rvalue_reference_t<
                          const typename remove_cvref<In>::type>,
                      iter_rvalue_reference_t<
                          typename remove_cvref<In>::type> >,
              shares_reference<
                  iter_reference_t<typename remove_cvref<In>::type>&&,
                  iter_value_t<In>&>,
              shares_reference<
                  iter_reference_t<typename remove_cvref<In>::type>&&,
                  iter_rvalue_reference_t<typename remove_cvref<In>::type>&&>,
              shares_reference<
                  iter_rvalue_reference_t<typename remove_cvref<In>::type>&&,
                  const iter_value_t<In>&> >
    {};

    // is_indirectly_writable
    //   trait: whether a value of Type can be written through a type by *:
    // indirectly_writable.
    template<typename Out,
             typename Type,
             typename = void>
    struct is_indirectly_writable
        : false_type
    {};

    // is_indirectly_writable<Out, Type, void_t<...>>
    //   trait: true.
    template<typename Out,
             typename Type>
    struct is_indirectly_writable<
        Out,
        Type,
        void_t<decltype(*re_std::declval<Out&>() = re_std::declval<Type>()),
               decltype(*re_std::declval<Out>() = re_std::declval<Type>()),
               decltype(const_cast<const iter_reference_t<Out>&&>(
                            *re_std::declval<Out&>()) =
                            re_std::declval<Type>()),
               decltype(const_cast<const iter_reference_t<Out>&&>(
                            *re_std::declval<Out>()) =
                            re_std::declval<Type>())> >
        : true_type
    {};

    // is_stepped
    //   trait: whether a type has ++ and a signed difference type.
    template<typename Iter,
             typename = void>
    struct is_stepped
        : false_type
    {};

    // is_stepped<Iter, void_t<...>>
    //   trait: that.
    template<typename Iter>
    struct is_stepped<
        Iter,
        void_t<iter_difference_t<Iter>,
               decltype(++re_std::declval<Iter&>()),
               decltype(re_std::declval<Iter&>()++)> >
        : conjunction<is_difference<iter_difference_t<Iter> >,
                      is_same<decltype(++re_std::declval<Iter&>()), Iter&> >
    {};

    // is_weakly_incrementable
    //   trait: weakly_incrementable.
    template<typename Iter>
    struct is_weakly_incrementable
        : conjunction<is_movable<Iter>,
                      is_stepped<Iter> >
    {};

    // steps_from_copy
    //   trait: whether it++ gives an Iter.
    template<typename Iter,
             typename = void>
    struct steps_from_copy
        : false_type
    {};

    // steps_from_copy<Iter, void_t<...>>
    //   trait: that.
    template<typename Iter>
    struct steps_from_copy<Iter,
                           void_t<decltype(re_std::declval<Iter&>()++)> >
        : is_same<decltype(re_std::declval<Iter&>()++), Iter>
    {};

    // is_incrementable
    //   trait: incrementable.
    template<typename Iter>
    struct is_incrementable
        : conjunction<is_regular<Iter>,
                      is_weakly_incrementable<Iter>,
                      steps_from_copy<Iter> >
    {};

    // is_dereferenced
    //   trait: whether *it gives something.
    template<typename Iter,
             typename = void>
    struct is_dereferenced
        : false_type
    {};

    // is_dereferenced<Iter, void_t<...>>
    //   trait: true.
    template<typename Iter>
    struct is_dereferenced<Iter, void_t<iter_reference_t<Iter> > >
        : true_type
    {};

    // is_any_iterator
    //   trait: input_or_output_iterator.
    template<typename Iter>
    struct is_any_iterator
        : conjunction<is_dereferenced<Iter>,
                      is_weakly_incrementable<Iter> >
    {};

    // is_sentinel_for
    //   trait: sentinel_for.
    template<typename Sent,
             typename Iter>
    struct is_sentinel_for
        : conjunction<is_semiregular<Sent>,
                      is_any_iterator<Iter>,
                      compares_equal<Sent, Iter> >
    {};

    // disables_sized_sentinel
    //   trait: true, by a specialization, for a sentinel whose difference from
    // an iterator is not the distance.
    template<typename Sent,
             typename Iter>
    struct disables_sized_sentinel
        : false_type
    {};

    // tells_distance
    //   trait: whether a sentinel and an iterator can be subtracted, for a
    // distance.
    template<typename Sent,
             typename Iter,
             typename = void>
    struct tells_distance
        : false_type
    {};

    // tells_distance<Sent, Iter, void_t<...>>
    //   trait: that.
    template<typename Sent,
             typename Iter>
    struct tells_distance<
        Sent,
        Iter,
        void_t<iter_difference_t<Iter>,
               decltype(re_std::declval<const Sent&>() -
                        re_std::declval<const Iter&>()),
               decltype(re_std::declval<const Iter&>() -
                        re_std::declval<const Sent&>())> >
        : conjunction<is_same<decltype(re_std::declval<const Sent&>() -
                                       re_std::declval<const Iter&>()),
                              iter_difference_t<Iter> >,
                      is_same<decltype(re_std::declval<const Iter&>() -
                                       re_std::declval<const Sent&>()),
                              iter_difference_t<Iter> > >
    {};

    // is_sized_sentinel_for
    //   trait: sized_sentinel_for.
    template<typename Sent,
             typename Iter>
    struct is_sized_sentinel_for
        : conjunction<
              is_sentinel_for<Sent, Iter>,
              negation<
                  disables_sized_sentinel<typename remove_cv<Sent>::type,
                                          typename remove_cv<Iter>::type> >,
              tells_distance<Sent, Iter> >
    {};

    // is_input_iterator
    //   trait: input_iterator.
    template<typename Iter>
    struct is_input_iterator
        : conjunction<is_any_iterator<Iter>,
                      is_indirectly_readable<Iter>,
                      is_iterator_kind<Iter, input_iterator_tag> >
    {};

    // is_written_and_stepped
    //   trait: whether *it++ = value is well-formed.
    template<typename Iter,
             typename Type,
             typename = void>
    struct is_written_and_stepped
        : false_type
    {};

    // is_written_and_stepped<Iter, Type, void_t<...>>
    //   trait: true.
    template<typename Iter,
             typename Type>
    struct is_written_and_stepped<
        Iter,
        Type,
        void_t<decltype(*re_std::declval<Iter&>()++ =
                            re_std::declval<Type>())> >
        : true_type
    {};

    // is_output_iterator
    //   trait: output_iterator.
    template<typename Iter,
             typename Type>
    struct is_output_iterator
        : conjunction<is_any_iterator<Iter>,
                      is_indirectly_writable<Iter, Type>,
                      is_written_and_stepped<Iter, Type> >
    {};

    // is_forward_iterator
    //   trait: forward_iterator.
    template<typename Iter>
    struct is_forward_iterator
        : conjunction<is_input_iterator<Iter>,
                      is_iterator_kind<Iter, forward_iterator_tag>,
                      is_incrementable<Iter>,
                      is_sentinel_for<Iter, Iter> >
    {};

    // steps_back
    //   trait: whether --it and it-- are there.
    template<typename Iter,
             typename = void>
    struct steps_back
        : false_type
    {};

    // steps_back<Iter, void_t<...>>
    //   trait: that, and give what ++ gives.
    template<typename Iter>
    struct steps_back<Iter,
                      void_t<decltype(--re_std::declval<Iter&>()),
                             decltype(re_std::declval<Iter&>()--)> >
        : conjunction<is_same<decltype(--re_std::declval<Iter&>()), Iter&>,
                      is_same<decltype(re_std::declval<Iter&>()--), Iter> >
    {};

    // is_bidirectional_iterator
    //   trait: bidirectional_iterator.
    template<typename Iter>
    struct is_bidirectional_iterator
        : conjunction<is_forward_iterator<Iter>,
                      is_iterator_kind<Iter, bidirectional_iterator_tag>,
                      steps_back<Iter> >
    {};

    // steps_far
    //   trait: whether the arithmetic of a pointer is there.
    template<typename Iter,
             typename = void>
    struct steps_far
        : false_type
    {};

    // steps_far<Iter, void_t<...>>
    //   trait: that, with a pointer's results.
    template<typename Iter>
    struct steps_far<
        Iter,
        void_t<decltype(re_std::declval<Iter&>() +=
                            re_std::declval<const iter_difference_t<Iter>&>()),
               decltype(re_std::declval<Iter&>() -=
                            re_std::declval<const iter_difference_t<Iter>&>()),
               decltype(re_std::declval<const Iter&>() +
                            re_std::declval<const iter_difference_t<Iter>&>()),
               decltype(re_std::declval<const iter_difference_t<Iter>&>() +
                            re_std::declval<const Iter&>()),
               decltype(re_std::declval<const Iter&>() -
                            re_std::declval<const iter_difference_t<Iter>&>()),
               decltype(re_std::declval<const Iter&>()[
                            re_std::declval<
                                const iter_difference_t<Iter>&>()])> >
        : conjunction<
              is_same<decltype(re_std::declval<Iter&>() +=
                                   re_std::declval<
                                       const iter_difference_t<Iter>&>()),
                      Iter&>,
              is_same<decltype(re_std::declval<Iter&>() -=
                                   re_std::declval<
                                       const iter_difference_t<Iter>&>()),
                      Iter&>,
              is_same<decltype(re_std::declval<const Iter&>() +
                                   re_std::declval<
                                       const iter_difference_t<Iter>&>()),
                      Iter>,
              is_same<decltype(re_std::declval<
                                   const iter_difference_t<Iter>&>() +
                                   re_std::declval<const Iter&>()),
                      Iter>,
              is_same<decltype(re_std::declval<const Iter&>() -
                                   re_std::declval<
                                       const iter_difference_t<Iter>&>()),
                      Iter>,
              is_same<decltype(re_std::declval<const Iter&>()[
                                   re_std::declval<
                                       const iter_difference_t<Iter>&>()]),
                      iter_reference_t<Iter> > >
    {};

    // is_random_access_iterator
    //   trait: random_access_iterator.
    template<typename Iter>
    struct is_random_access_iterator
        : conjunction<is_bidirectional_iterator<Iter>,
                      is_iterator_kind<Iter, random_access_iterator_tag>,
                      is_totally_ordered<Iter>,
                      is_sized_sentinel_for<Iter, Iter>,
                      steps_far<Iter> >
    {};

    // says_contiguous
    //   trait: whether an iterator says of itself that its elements lie side by
    // side, and gives a reference to an element.
    template<typename Iter>
    struct says_contiguous
        : conjunction<
              is_iterator_kind<Iter, contiguous_iterator_tag>,
              is_lvalue_reference<iter_reference_t<Iter> >,
              is_same<iter_value_t<Iter>,
                      typename remove_cvref<iter_reference_t<Iter> >::type> >
    {};

    // is_contiguous_iterator
    //   trait: contiguous_iterator: of a pointer, and of what says so, as
    // re_std's own iterators do. std's say it from C++20 on.
    template<typename Iter>
    struct is_contiguous_iterator
        : conjunction<is_random_access_iterator<Iter>,
                      disjunction<is_pointer<Iter>, says_contiguous<Iter> > >
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_CHECKS_HPP
