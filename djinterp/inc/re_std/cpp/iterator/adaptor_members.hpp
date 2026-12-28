/*******************************************************************************
* djinterp [re_std]                                          adaptor_members.hpp
*
* what re_std's iterator adaptors share:
*   An iterator that adapts another is what that one is, or less: a
* reverse_iterator of a pointer goes any distance in a step, and does not have
* its elements side by side. The tags are worked out here, std's, so that std's
* algorithms take the adaptors too.
*
*   A comparison of two adaptors is there where that of the iterators inside is,
* and gives a condition: RE_STD_INTERNAL_COMPARISON is the type of its result,
* bool, or none. At C++98, which cannot ask, it is bool.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that adapts an iterator; a program has no
* use for it.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/iterator/adaptor_members.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ADAPTOR_MEMBERS_HPP
#define RE_STD_ITERATOR_ADAPTOR_MEMBERS_HPP 1

// re_std
#include "../../config.hpp"               // RE_STD_* configuration
#include "../type_traits/enable_if.hpp"   // enable_if
#include "../type_traits/is_base_of.hpp"  // is_base_of
#include "./iterator_traits.hpp"          // iterator_traits
#include "./std_iterator_tags.hpp"        // std_tag_of

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../concepts/concept_traits.hpp"  // converts_to, takes_from
    #include "../type_traits/type_traits.hpp"  // conditional, is_convertible,
                                               // void_t
    #include "../utility/declval.hpp"  // declval
    #include "./iter_concept.hpp"      // iterator_kind
    #include "./iterator_checks.hpp"   // is_forward_iterator, ...
#endif


// RE_STD_INTERNAL_COMPARISON
//   macro: bool, the type of _x op _y for two adaptors, where the same can be
// asked of the iterators inside, an IterA and an IterB. From C++11 there is no
// such function where it cannot.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #define RE_STD_INTERNAL_COMPARISON(IterA, op, IterB)                       \
        typename enable_if<                                                    \
            is_convertible<decltype(re_std::declval<const IterA&>() op         \
                                    re_std::declval<const IterB&>()),          \
                           bool>::value,                                       \
            bool>::type
#else
    #define RE_STD_INTERNAL_COMPARISON(IterA, op, IterB)  bool
#endif

namespace re_std
{

namespace internal
{

    // capped_category
    //   trait: a category for an adaptor whose elements need not lie side by
    // side: random access at most.
    template<typename Tag,
             bool     IsRandom = is_base_of<random_access_iterator_tag,
                                            Tag>::value>
    struct capped_category
        : std_tag_of<Tag>
    {};

    // capped_category<Tag, true>
    //   trait: random access.
    template<typename Tag>
    struct capped_category<Tag, true>
    {
        // type
        //   type: std's random_access_iterator_tag.
        typedef std_random_access_tag type;
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // concept_tag_of
    //   trait: std's tag of the strongest concept that an iterator models, up
    // to random access.
    template<typename Iter>
    struct concept_tag_of
        : conditional<
              is_random_access_iterator<Iter>::value,
              std_random_access_tag,
              typename conditional<
                  is_bidirectional_iterator<Iter>::value,
                  std_bidirectional_tag,
                  typename conditional<is_forward_iterator<Iter>::value,
                                       std_forward_tag,
                                       std_input_tag>::type>::type>
    {};

    // adapted_category
    //   struct: an adaptor's iterator_category, where the iterator inside has
    // one: none here.
    template<typename Iter,
             typename = void>
    struct adapted_category
    {};

    // adapted_category<Iter, void_t<...>>
    //   struct: that, random access at most.
    template<typename Iter>
    struct adapted_category<
        Iter,
        void_t<typename iterator_traits<Iter>::iterator_category> >
    {
        // iterator_category
        //   type: std's tag for that of Iter.
        typedef typename capped_category<
            typename iterator_traits<Iter>::iterator_category
        >::type iterator_category;
    };

    // has_arrow
    //   trait: whether an iterator has an operator-> to call, as every pointer
    // has: not here.
    template<typename Iter,
             typename = void>
    struct has_arrow
        : is_pointer<Iter>
    {};

    // has_arrow<Iter, void_t<...>>
    //   trait: true.
    template<typename Iter>
    struct has_arrow<
        Iter,
        void_t<decltype(re_std::declval<const Iter&>().operator->())> >
        : true_type
    {};

    // converts_from
    //   trait: whether an adaptor of an Other can become one of an Iter: they
    // are two types, and a const Other converts.
    template<typename Iter,
             typename Other>
    struct converts_from
        : conjunction<negation<is_same<Other, Iter> >,
                      converts_to<const Other&, Iter> >
    {};

    // assigns_from
    //   trait: whether it can be assigned from one besides.
    template<typename Iter,
             typename Other>
    struct assigns_from
        : conjunction<converts_from<Iter, Other>,
                      takes_from<Iter&, const Other&> >
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_ITERATOR_ADAPTOR_MEMBERS_HPP
