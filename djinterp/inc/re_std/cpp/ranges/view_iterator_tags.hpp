/*******************************************************************************
* djinterp [re_std]                                       view_iterator_tags.hpp
*
* The tags of a view's iterators:
*   How an iterator goes, by the range that it is made for, which it says as
* iterator_concept; and the category that C++17's algorithms ask, which it has
* as a member where it is read more than once.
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
* path:      /inc/re_std/cpp/ranges/view_iterator_tags.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_VIEW_ITERATOR_TAGS_HPP
#define RE_STD_RANGES_VIEW_ITERATOR_TAGS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"     // is_copyable
#include "../iterator/adaptor_members.hpp"    // has_arrow, capped_category
#include "../iterator/iterator_traits.hpp"    // iterator_traits
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "./range_checks.hpp"                 // is_range and its kin


namespace re_std
{

namespace internal
{

    // traversal_tag
    //   trait: std's tag for how a range's iterators go: from
    // input_iterator_tag to random_access_iterator_tag, which one that is
    // contiguous has as well.
    template<typename Range>
    struct traversal_tag
    {
        // type
        //   type: the tag.
        typedef typename conditional<
            is_random_access_range<Range>::value,
            std_random_access_tag,
            typename conditional<
                is_bidirectional_range<Range>::value,
                std_bidirectional_tag,
                typename conditional<is_forward_range<Range>::value,
                                     std_forward_tag,
                                     std_input_tag>::type>::type>::type type;
    };

    // category_of
    //   trait: std's tag for the category that iterator_traits says an iterator
    // has, random access at most.
    template<typename Iter>
    struct category_of
    {
        // type
        //   type: the tag.
        typedef typename capped_category<
            typename iterator_traits<Iter>::iterator_category>::type type;
    };

    // category_or_input
    //   trait: the same, where what is given is a reference, as a forward
    // iterator of C++17 has to give; input_iterator_tag where not.
    template<typename Iter,
             typename Given>
    struct category_or_input
        : conditional<is_reference<Given>::value,
                      category_of<Iter>,
                      type_identity<std_input_tag> >::type
    {};

    // category_member
    //   struct: has the member iterator_category, for an iterator to derive
    // from: Category's type, where IsThere.
    template<bool     IsThere,
             typename Category>
    struct category_member
    {
        // iterator_category
        //   type: the tag.
        typedef typename Category::type iterator_category;
    };

    // category_member<false, Category>
    //   struct: for one that is read once. From C++20 on it has none, as std
    // says; below, where nothing is an iterator without, it is an input
    // iterator.
    template<typename Category>
    struct category_member<false, Category>
    {
#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
        // iterator_category
        //   type: the tag.
        typedef std_input_tag iterator_category;
#endif
    };

    // pointer_of
    //   trait: what an iterator that gives an Iter by its -> says as its
    // pointer: that, or void.
    template<typename Iter>
    struct pointer_of
        : conditional<( (has_arrow<Iter>::value) &&
                        (is_copyable<Iter>::value) ),
                      Iter,
                      void>
    {};

    // input_category
    //   trait: input_iterator_tag, for category_member.
    struct input_category
    {
        // type
        //   type: the tag.
        typedef std_input_tag type;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEW_ITERATOR_TAGS_HPP
