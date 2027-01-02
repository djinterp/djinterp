/*******************************************************************************
* djinterp [re_std]                                      ranges_requirements.hpp
*
* What an algorithm of ranges asks of its arguments:
*   Of an iterator and an end, how they go; of a function, that it takes what
* the projections give of the elements. All of it answers no where a type is
* none that can be asked.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* path:      /inc/re_std/cpp/algorithm/ranges_requirements.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REQUIREMENTS_HPP
#define RE_STD_ALGORITHM_RANGES_REQUIREMENTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"         // identity
#include "../iterator/indirect_callable.hpp"  // is_indirect_unary_predicate
#include "../iterator/iterator_checks.hpp"    // is_input_iterator and its kin
#include "../iterator/projected.hpp"          // projected
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval


namespace re_std
{

namespace internal
{

    // is_input_run
    //   trait: whether two types are an iterator that reads, and an end for it.
    template<typename Iter,
             typename Sent>
    struct is_input_run
        : conjunction<is_input_iterator<Iter>, is_sentinel_for<Sent, Iter> >
    {};

    // is_forward_run
    //   trait: whether two types are one whose range can be gone through again,
    // and an end for it.
    template<typename Iter,
             typename Sent>
    struct is_forward_run
        : conjunction<is_forward_iterator<Iter>, is_sentinel_for<Sent, Iter> >
    {};

    // is_bidirectional_run
    //   trait: whether two types are one that goes backwards too, and an end
    // for it.
    template<typename Iter,
             typename Sent>
    struct is_bidirectional_run
        : conjunction<is_bidirectional_iterator<Iter>,
                      is_sentinel_for<Sent, Iter> >
    {};

    // is_random_access_run
    //   trait: whether two types are one that goes any distance in a step, and
    // an end for it.
    template<typename Iter,
             typename Sent>
    struct is_random_access_run
        : conjunction<is_random_access_iterator<Iter>,
                      is_sentinel_for<Sent, Iter> >
    {};

    // is_output_run
    //   trait: whether a Type can be written by an iterator, and there is an
    // end for it.
    template<typename Iter,
             typename Sent,
             typename Type>
    struct is_output_run
        : conjunction<is_output_iterator<Iter, Type>,
                      is_sentinel_for<Sent, Iter> >
    {};

    // is_projected
    //   trait: whether a projection takes what an iterator reads: not here.
    template<typename Iter,
             typename Proj,
             typename = void>
    struct is_projected
        : false_type
    {};

    // is_projected<Iter, Proj, void_t<...>>
    //   trait: it does.
    template<typename Iter,
             typename Proj>
    struct is_projected<Iter, Proj, void_t<projected<Iter, Proj> > >
        : true_type
    {};

    // is_tested_by
    //   trait: whether a function says yes or no of what a projection gives of
    // an iterator's elements.
    template<typename Func,
             typename Iter,
             typename Proj,
             bool     IsAsked = is_projected<Iter, Proj>::value>
    struct is_tested_by
        : false_type
    {};

    // is_tested_by<Func, Iter, Proj, true>
    //   trait: where the projection takes its elements.
    template<typename Func,
             typename Iter,
             typename Proj>
    struct is_tested_by<Func, Iter, Proj, true>
        : is_indirect_unary_predicate<Func, projected<Iter, Proj> >
    {};

    // is_called_by
    //   trait: whether a function takes that.
    template<typename Func,
             typename Iter,
             typename Proj,
             bool     IsAsked = is_projected<Iter, Proj>::value>
    struct is_called_by
        : false_type
    {};

    // is_called_by<Func, Iter, Proj, true>
    //   trait: where the projection takes its elements.
    template<typename Func,
             typename Iter,
             typename Proj>
    struct is_called_by<Func, Iter, Proj, true>
        : is_indirectly_unary_invocable<Func, projected<Iter, Proj> >
    {};

    // is_related_by
    //   trait: whether a function says yes or no of what two projections give
    // of two iterators' elements.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2 = Iter1,
             typename Proj2 = Proj1,
             bool     IsAsked = ( (is_projected<Iter1, Proj1>::value) &&
                                  (is_projected<Iter2, Proj2>::value) )>
    struct is_related_by
        : false_type
    {};

    // is_related_by<Func, Iter1, Proj1, Iter2, Proj2, true>
    //   trait: where the projections take their elements.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2,
             typename Proj2>
    struct is_related_by<Func, Iter1, Proj1, Iter2, Proj2, true>
        : is_indirect_binary_predicate<Func,
             projected<Iter1, Proj1>,
             projected<Iter2, Proj2> >
    {};

    // is_same_by
    //   trait: whether it says which of them are the same.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2 = Iter1,
             typename Proj2 = Proj1,
             bool     IsAsked = ( (is_projected<Iter1, Proj1>::value) &&
                                  (is_projected<Iter2, Proj2>::value) )>
    struct is_same_by
        : false_type
    {};

    // is_same_by<Func, Iter1, Proj1, Iter2, Proj2, true>
    //   trait: where the projections take their elements.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2,
             typename Proj2>
    struct is_same_by<Func, Iter1, Proj1, Iter2, Proj2, true>
        : is_indirect_equivalence_relation<Func,
             projected<Iter1, Proj1>,
             projected<Iter2, Proj2> >
    {};

    // is_ordered_by
    //   trait: whether it says which of them comes first.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2 = Iter1,
             typename Proj2 = Proj1,
             bool     IsAsked = ( (is_projected<Iter1, Proj1>::value) &&
                                  (is_projected<Iter2, Proj2>::value) )>
    struct is_ordered_by
        : false_type
    {};

    // is_ordered_by<Func, Iter1, Proj1, Iter2, Proj2, true>
    //   trait: where the projections take their elements.
    template<typename Func,
             typename Iter1,
             typename Proj1,
             typename Iter2,
             typename Proj2>
    struct is_ordered_by<Func, Iter1, Proj1, Iter2, Proj2, true>
        : is_indirect_strict_weak_order<Func,
             projected<Iter1, Proj1>,
             projected<Iter2, Proj2> >
    {};

    // is_related_to
    //   trait: whether a function says yes or no of what a projection gives of
    // an iterator's elements, and a value.
    template<typename Func,
             typename Iter,
             typename Proj,
             typename Type>
    struct is_related_to
        : is_related_by<Func, Iter, Proj, const Type*, identity>
    {};

    // is_ordered_to
    //   trait: whether it says which of the two comes first.
    template<typename Func,
             typename Iter,
             typename Proj,
             typename Type>
    struct is_ordered_to
        : is_ordered_by<Func, const Type*, identity, Iter, Proj>
    {};

    // is_bit_generator
    //   trait: whether a type gives random numbers: without a sign, from its
    // min to its max, which are constants, the one below the other.
    template<typename Generator,
             typename = void>
    struct is_bit_generator
        : false_type
    {};

    // is_bit_generator<Generator, void_t<...>>
    //   trait: where both are of the numbers' type.
    template<typename Generator>
    struct is_bit_generator<
        Generator,
        void_t<decltype(re_std::declval<Generator&>()()),
               decltype((Generator::min)()),
               decltype((Generator::max)()),
               bool_constant<((Generator::min)() < (Generator::max)())> > >
        : conjunction<
              is_integral<decltype(re_std::declval<Generator&>()())>,
              is_unsigned<decltype(re_std::declval<Generator&>()())>,
              bool_constant<((Generator::min)() < (Generator::max)())>,
              is_same<decltype((Generator::min)()),
                      decltype(re_std::declval<Generator&>()())>,
              is_same<decltype((Generator::max)()),
                      decltype(re_std::declval<Generator&>()())> >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REQUIREMENTS_HPP
