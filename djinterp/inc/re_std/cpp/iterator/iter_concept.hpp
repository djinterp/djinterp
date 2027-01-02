/*******************************************************************************
* djinterp [re_std]                                             iter_concept.hpp
*
* iterator_kind, the tag of what an iterator can do, std's ITER_CONCEPT:
*   An iterator says what it is by a tag. Since C++20 it may have two: its
* iterator_concept, which the concepts and the algorithms of ranges go by, and
* its iterator_category, which the older algorithms go by, and which has to
* understate one whose * gives no reference. The first is asked for first:
*
*     its iterator_concept, or else
*     its iterator_category, or else
*     random_access_iterator_tag: it is what it proves to be.
*
*   The tag is a re_std one, whichever library's the iterator names. Where a
* program specialized iterator_traits for it, the two names are looked for there
* and not in the iterator; and where it specialized std's, and the iterator
* names nothing itself, that has the category.
*
*   Until 2026-12-26 there was a second trait here, iter_concept, that did not
* look into the iterator itself, and so took one that names an iterator_concept
* for no more than its category.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that asks what an iterator can do; a program
* names the concepts of iterator_concepts.hpp, or iterator_traits.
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
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_CONCEPT_HPP
#define RE_STD_ITERATOR_ITER_CONCEPT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, is_base_of, void_t
#include "./iter_difference_t.hpp"         // has_general_traits
#include "./iterator_traits.hpp"           // iterator_traits, translate_tag


namespace re_std
{

namespace internal
{

    // has_iterator_category
    //   trait: whether Traits has an iterator_category member: false here.
    template<typename Traits,
             typename = void>
    struct has_iterator_category
        : false_type
    {};

    // has_iterator_category<Traits, void_t<...>>
    //   trait: true.
    template<typename Traits>
    struct has_iterator_category<Traits,
                                 void_t<typename Traits::iterator_category> >
        : true_type
    {};

    // iterator_describer
    //   trait: where an iterator's two tags are to be looked for: in the
    // iterator, or in the iterator_traits that a program has given it.
    template<typename Iter>
    struct iterator_describer
        : conditional<has_general_traits<Iter>::value,
                      Iter,
                      iterator_traits<Iter> >
    {};

    // is_told_std_alone
    //   trait: whether a program described an iterator, one that names nothing,
    // by a std::iterator_traits of its own.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    //   What std's works out by itself is worked out here too, and is the same.
    template<typename Iter>
    struct is_told_std_alone
        : integral_constant<
              bool,
              ( (!is_void<typename told_std<Iter>::type>::value) &&
                (!is_same<typename translate_tag<
                              typename told_std<Iter>::type>::type,
                          typename worked_out_category<Iter>::type>::value) )>
    {};
#else
    template<typename Iter>
    struct is_told_std_alone
        : integral_constant<bool,
                            !is_void<typename told_std<Iter>::type>::value>
    {};
#endif

    // iterator_kind_if_silent
    //   trait: the tag of an iterator that names none. Void is that of what is
    // no iterator: iterator_traits, a program's, say nothing of one.
    template<typename Iter,
             bool     IsGeneral = has_general_traits<Iter>::value,
             bool     IsTold    = is_told_std_alone<Iter>::value>
    struct iterator_kind_if_silent
    {
        // type
        //   type: void.
        typedef void type;
    };

    // iterator_kind_if_silent<Iter, true, false>
    //   trait: random access: it is what it proves to be.
    template<typename Iter>
    struct iterator_kind_if_silent<Iter, true, false>
    {
        // type
        //   type: random_access_iterator_tag.
        typedef random_access_iterator_tag type;
    };

    // iterator_kind_if_silent<Iter, true, true>
    //   trait: what a program told std of it.
    template<typename Iter>
    struct iterator_kind_if_silent<Iter, true, true>
        : translate_tag<typename told_std<Iter>::type>
    {};

    // iterator_kind_by_category
    //   trait: the tag of an iterator that names no concept.
    template<typename Iter,
             typename Describer,
             typename = void>
    struct iterator_kind_by_category
        : iterator_kind_if_silent<Iter>
    {};

    // iterator_kind_by_category<Iter, Describer, void_t<...>>
    //   trait: that of its category.
    template<typename Iter,
             typename Describer>
    struct iterator_kind_by_category<
        Iter,
        Describer,
        void_t<typename Describer::iterator_category> >
        : translate_tag<typename Describer::iterator_category>
    {};

    // iterator_kind_by_concept
    //   trait: the tag of any iterator.
    template<typename Iter,
             typename Describer,
             typename = void>
    struct iterator_kind_by_concept
        : iterator_kind_by_category<Iter, Describer>
    {};

    // iterator_kind_by_concept<Iter, Describer, void_t<...>>
    //   trait: that of its concept.
    template<typename Iter,
             typename Describer>
    struct iterator_kind_by_concept<
        Iter,
        Describer,
        void_t<typename Describer::iterator_concept> >
        : translate_tag<typename Describer::iterator_concept>
    {};

    // iterator_kind
    //   trait: the tag of what an iterator can do, a re_std one; void of what
    // is no iterator.
    template<typename Iter>
    struct iterator_kind
        : iterator_kind_by_concept<Iter,
                                   typename iterator_describer<Iter>::type>
    {};

    // is_iterator_kind
    //   trait: whether an iterator's tag is Tag or one that is more.
    template<typename Iter,
             typename Tag>
    struct is_iterator_kind
        : is_base_of<Tag, typename iterator_kind<Iter>::type>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_CONCEPT_HPP
