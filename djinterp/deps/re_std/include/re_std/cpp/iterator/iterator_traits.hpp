/*******************************************************************************
* re_std [iterator]                                          iterator_traits.hpp
*
* iterator_traits class header:
* extracts the five (or six, on C++20+) type aliases that an iterator
* exposes, in a uniform way regardless of whether Iter is a class
* iterator with member typedefs, a raw pointer, or something
* iterator-traits-shaped that lacks the member typedefs.
*
* exposed members (when Iter is a valid iterator):
*   value_type           - element type the iterator points to
*   difference_type      - signed type of (it1 - it2)
*   pointer              - the iterator's pointer type
*   reference            - the iterator's reference type
*   iterator_category    - re_std tag (NOT std), see translation below
*   iterator_concept     - C++20+, optional
*
* primary template behaviour matches C++17+ std::iterator_traits: if
* Iter does not expose the required member typedefs, the primary
* template is EMPTY (no nested types). Earlier std behaviour
* (pre-C++17) defined the typedefs unconditionally, causing hard
* errors when Iter wasn't actually an iterator; re_std does not
* reproduce that footgun.
*
*   FROM C++20 AN ITERATOR MAY LEAVE MEMBERS OUT that its operators show, as
* those of std's views do. What it has then is what std's iterator_traits finds
* out by its concepts, with re_std's tag.
*
* TAG TRANSLATION:
*   iterator_traits ALWAYS yields a re_std tag for iterator_category,
*   even when the wrapped iterator's own category is a std tag (as is
*   the case for std::vector::iterator, std::list::iterator, etc.).
*   This means re_std algorithms can tag-dispatch consistently against
*   re_std tags regardless of where the iterator came from.
*
*   Translation is most-specific-first: a std::random_access_iterator_tag
*   becomes re_std::random_access_iterator_tag, not the merely-derivable
*   re_std::input_iterator_tag.
*
*   When the iterator's category is already a re_std tag, translation is
*   a no-op (the std-base checks all fail — re_std tags don't derive
*   from std tags).
*
*   Translation uses re_std's own is_base_of and enable_if, which work on
*   std's tag types like any others, so no C++11 <type_traits> is needed:
*   only <iterator>, which C++98 has, for the std tags themselves.
*
* specialisations:
*   iterator_traits<T*>           random-access (or contiguous on C++20+)
*   iterator_traits<const T*>     same, with const T as value_type
*
* HOW TO USE
* ----------
*   Include this header for re_std::iterator_traits, part of re_std's
* <iterator>.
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
* path:      /include/re_std/cpp/iterator/iterator_traits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_ITERATOR_TRAITS_HPP
#define RE_STD_ITERATOR_TRAITS_HPP 1

// std
#include <cstddef>       // ptrdiff_t
#include <iterator>      // for std::*_iterator_tag (translation source)
// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./input_iterator_tag.hpp"          // input_iterator_tag
#include "./output_iterator_tag.hpp"         // output_iterator_tag
#include "./forward_iterator_tag.hpp"        // forward_iterator_tag
#include "./bidirectional_iterator_tag.hpp"  // bidirectional_iterator_tag
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag
#include "../type_traits/enable_if.hpp"      // enable_if (translation)
#include "../type_traits/is_base_of.hpp"     // is_base_of (translation)

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./contiguous_iterator_tag.hpp"  // contiguous_iterator_tag
#endif


namespace re_std
{
namespace internal
{

    // ---- tag translation ----
    //
    // Map a (possibly-std, possibly-re_std) iterator-category tag to
    // its re_std equivalent. Cascade is most-specific-first: a
    // random_access_iterator_tag must NOT match the input arm even
    // though it derives from it.
    //
    // The default arm (no std-base match) returns the input tag
    // unchanged, which means re_std tags pass through and unknown
    // user-defined tags pass through too. Both behaviours are
    // intentional.

    // translate_tag
    //   trait: maps a category tag to re_std's own: Cat unchanged, where no std
    // tag matches.
    template<typename Cat,
             typename = void>
    struct translate_tag
    {
        // type
        //   type: Cat.
        typedef Cat type;
    };

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // translate_tag<Cat, enable_if<...>>
        //   trait: a category deriving from std's contiguous tag maps to
        // re_std's.
        template<typename Cat>
        struct translate_tag
        <
            Cat,
            typename re_std::enable_if
            <
                re_std::is_base_of<std::contiguous_iterator_tag, Cat>::value
            >::type
        >
        {
            // type
            //   type: contiguous_iterator_tag.
            typedef contiguous_iterator_tag type;
        };
    #endif

    // translate_tag<Cat, enable_if<...>>
    //   trait: a category deriving from std's random access tag maps to
    // re_std's.
    //   The C++20 contiguous specialisation above is more specialised
    // than this one, so when both are viable (Cat derives from
    // contiguous) the contiguous one wins.  Before C++20 the contiguous
    // one does not exist, so this is the most specialised viable one.
    template<typename Cat>
    struct translate_tag
    <
        Cat,
        typename re_std::enable_if
        <
            re_std::is_base_of<std::random_access_iterator_tag, Cat>::value
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                && !re_std::is_base_of<std::contiguous_iterator_tag, Cat>::value
            #endif
        >::type
    >
    {
        // type
        //   type: random_access_iterator_tag.
        typedef random_access_iterator_tag type;
    };

    // translate_tag<Cat, enable_if<...>>
    //   trait: a category deriving from std's bidirectional tag maps to
    // re_std's.
    template<typename Cat>
    struct translate_tag
    <
        Cat,
        typename re_std::enable_if
        <
            re_std::is_base_of<std::bidirectional_iterator_tag, Cat>::value
            && !re_std::is_base_of<std::random_access_iterator_tag, Cat>::value
        >::type
    >
    {
        // type
        //   type: bidirectional_iterator_tag.
        typedef bidirectional_iterator_tag type;
    };

    // translate_tag<Cat, enable_if<...>>
    //   trait: a category deriving from std's forward tag maps to re_std's.
    template<typename Cat>
    struct translate_tag
    <
        Cat,
        typename re_std::enable_if
        <
            re_std::is_base_of<std::forward_iterator_tag, Cat>::value
            && !re_std::is_base_of<std::bidirectional_iterator_tag, Cat>::value
        >::type
    >
    {
        // type
        //   type: forward_iterator_tag.
        typedef forward_iterator_tag type;
    };

    // translate_tag<Cat, enable_if<...>>
    //   trait: a category deriving from std's input tag maps to re_std's.
    template<typename Cat>
    struct translate_tag
    <
        Cat,
        typename re_std::enable_if
        <
            re_std::is_base_of<std::input_iterator_tag, Cat>::value
            && !re_std::is_base_of<std::forward_iterator_tag, Cat>::value
        >::type
    >
    {
        // type
        //   type: input_iterator_tag.
        typedef input_iterator_tag type;
    };

    // translate_tag<Cat, enable_if<...>>
    //   trait: a category deriving from std's output tag maps to re_std's.
    template<typename Cat>
    struct translate_tag
    <
        Cat,
        typename re_std::enable_if
        <
            re_std::is_base_of<std::output_iterator_tag, Cat>::value
        >::type
    >
    {
        // type
        //   type: output_iterator_tag.
        typedef output_iterator_tag type;
    };

    // ---- detection: does Iter expose all five member typedefs? ----

    // iter_traits_sink
    //   trait: void for any five types - the detection sink. Five fixed
    // parameters rather than void_t's pack, so detection needs no C++11
    // feature and iterator_traits exists from C++98, as std's does.
    template<typename A,
             typename B,
             typename C,
             typename D,
             typename E>
    struct iter_traits_sink
    {
        // type
        //   type: void.
        typedef void type;
    };

    // iter_traits_found
    //   trait: no member types: Iter lacks one of the five.
    template<typename Iter,
             typename = void>
    struct iter_traits_found
    {
        // primary: empty (matches C++17+ std behaviour)
    };

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // iter_traits_found<Iter, enable_if<...>>
        //   trait: the five member types, as std's iterator_traits has them for
        // an input iterator that does not name them all itself.
        template<typename Iter>
        struct iter_traits_found
        <
            Iter,
            typename re_std::enable_if
            <
                re_std::is_base_of
                <
                    std::input_iterator_tag,
                    typename std::iterator_traits<Iter>::iterator_category
                >::value
            >::type
        >
        {
            // value_type, difference_type, pointer, reference
            //   type: std's.
            typedef typename std::iterator_traits<Iter>::value_type value_type;
            typedef typename std::iterator_traits<Iter>::difference_type
                difference_type;
            typedef typename std::iterator_traits<Iter>::pointer    pointer;
            typedef typename std::iterator_traits<Iter>::reference  reference;

            // iterator_category
            //   type: std's, translated to re_std's tag.
            typedef typename translate_tag
            <
                typename std::iterator_traits<Iter>::iterator_category
            >::type
                iterator_category;
        };
    #endif

    // iter_traits_impl
    //   trait: what can be found out where Iter does not name all five.
    template<typename Iter,
             typename = void>
    struct iter_traits_impl
        : iter_traits_found<Iter>
    {};

    // iter_traits_impl<Iter, iter_traits_sink<...>>
    //   trait: the five member types, taken from Iter.
    template<typename Iter>
    struct iter_traits_impl
    <
        Iter,
        typename iter_traits_sink
        <
            typename Iter::value_type,
            typename Iter::difference_type,
            typename Iter::pointer,
            typename Iter::reference,
            typename Iter::iterator_category
        >::type
    >
    {
        // value_type
        //   type: Iter::value_type.
        typedef typename Iter::value_type value_type;

        // difference_type
        //   type: Iter::difference_type.
        typedef typename Iter::difference_type difference_type;

        // pointer
        //   type: Iter::pointer.
        typedef typename Iter::pointer pointer;

        // reference
        //   type: Iter::reference.
        typedef typename Iter::reference reference;

        // iterator_category
        //   type: Iter::iterator_category, translated to re_std's tag.
        typedef typename translate_tag
        <
            typename Iter::iterator_category
        >::type                                    iterator_category;
    };

}  // internal
// ---- public iterator_traits ----

// iterator_traits
//   struct: the member types of an iterator, from its own members.
template<typename Iter>
struct iterator_traits : public internal::iter_traits_impl<Iter>
{
};

// ---- raw-pointer specialisations ----

// iterator_traits<T*>
//   trait: the member types of a raw pointer.
template<typename T>
struct iterator_traits<T*>
{
    // value_type
    //   type: T.
    typedef T value_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: T*.
    typedef T* pointer;

    // reference
    //   type: T&.
    typedef T& reference;

    // iterator_category
    //   type: random_access_iterator_tag.
    typedef random_access_iterator_tag iterator_category;

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // iterator_concept
        //   type: contiguous_iterator_tag (C++20).
        typedef contiguous_iterator_tag iterator_concept;
    #endif
};

// iterator_traits<const T*>
//   trait: the member types of a raw pointer to const.
template<typename T>
struct iterator_traits<const T*>
{
    // value_type
    //   type: T, not const T, as std's is: the const lives in pointer and
    // reference, where it matters for assignment.
    typedef T value_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: const T*.
    typedef const T* pointer;

    // reference
    //   type: const T&.
    typedef const T& reference;

    // iterator_category
    //   type: random_access_iterator_tag.
    typedef random_access_iterator_tag iterator_category;

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // iterator_concept
        //   type: contiguous_iterator_tag (C++20).
        typedef contiguous_iterator_tag iterator_concept;
    #endif
};

}  // re_std


#endif  // RE_STD_ITERATOR_TRAITS_HPP
