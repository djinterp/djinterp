/*******************************************************************************
* djinterp [re_std]                                             iter_concept.hpp
*
* iter_concept trait header:
*   ITER_CONCEPT - the member-typedef pull-through that decides which iterator
* concept an iterator claims.
*
*   THE THREE-STEP FALLBACK IS THE WHOLE FACILITY, and the order matters:
*
*     1. iterator_traits<I>::iterator_concept  if the traits supply one
*     2. iterator_traits<I>::iterator_category if they supply that instead
*     3. random_access_iterator_tag            if the traits are the PRIMARY
*                                              template (i.e. not specialised)
*
*   Step 3 looks reckless and is not. It applies only when iterator_traits has
* not been specialised for I at all, which means I is being described by its
* own member typedefs - and C++20 requires such a type to satisfy the concepts
* it actually models. Assuming random access there is what lets a
* newly-written iterator opt into the strongest concept without declaring a
* legacy category tag it does not otherwise need.
*
*   EXPOSITION-ONLY IN STD, so it lives in internal:: - there is no standard
* name a user may rely on.
*
*   STD IS C++20; re_std IS C++11 (void_t-based detection).
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <iterator> at once: it
* includes each header of its folder, iterator/.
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
* path:      /inc/re_std/cpp/iterator/iter_concept.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_CONCEPT_HPP
#define RE_STD_ITERATOR_ITER_CONCEPT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // false_type, true_type
#include "./iterator_traits.hpp"           // iterator_traits


namespace re_std
{
namespace internal
{

    // iter_void
    //   trait: void for any well-formed types: the detection idiom's sink.
    template<typename...>
    struct iter_void
    {
        // type
        //   type: void.
        typedef void type;
    };

    // has_iterator_concept
    //   trait: whether Traits has an iterator_concept member: false here.
    template<typename Traits,
             typename = void>
    struct has_iterator_concept : false_type {};

    // has_iterator_concept<Traits, iter_void<...>>
    //   trait: true: Traits has an iterator_concept member.
    template<typename Traits>
    struct has_iterator_concept<
        Traits,
        typename iter_void<typename Traits::iterator_concept>::type>
        : true_type {};

    // has_iterator_category
    //   trait: whether Traits has an iterator_category member: false here.
    template<typename Traits,
             typename = void>
    struct has_iterator_category : false_type {};

    // has_iterator_category<Traits, iter_void<...>>
    //   trait: true: Traits has an iterator_category member.
    template<typename Traits>
    struct has_iterator_category<
        Traits,
        typename iter_void<typename Traits::iterator_category>::type>
        : true_type {};

    // iter_concept_impl
    //   trait: the three-step fallback, most specific first.
    template<typename Iter,
             bool HasConcept  = has_iterator_concept<
                                     iterator_traits<Iter> >::value,
             bool HasCategory = has_iterator_category<
                                     iterator_traits<Iter> >::value>
    struct iter_concept_impl
    {
        // type
        //   type: iterator_traits<Iter>::iterator_concept.
        typedef typename iterator_traits<Iter>::iterator_concept type;
    };

    // iter_concept_impl<Iter, false, true>
    //   trait: ITER_CONCEPT from the iterator category, where the traits give
    // no concept.
    template<typename Iter>
    struct iter_concept_impl<Iter, false, true>
    {
        // type
        //   type: iterator_traits<Iter>::iterator_category.
        typedef typename iterator_traits<Iter>::iterator_category type;
    };

    // iter_concept_impl<Iter, false, false>
    //   trait: neither member: the traits are the primary template, so Iter
    // describes itself and must model what it claims.
    template<typename Iter>
    struct iter_concept_impl<Iter, false, false>
    {
        // type
        //   type: random_access_iterator_tag.
        typedef random_access_iterator_tag type;
    };

    // iter_concept
    //   trait: ITER_CONCEPT(I).
    template<typename Iter>
    struct iter_concept : iter_concept_impl<Iter> {};

}
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_CONCEPT_HPP
