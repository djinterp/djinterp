/*******************************************************************************
* djinterp [re_std]                                          iterator_traits.hpp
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
*   FROM C++20 AN ITERATOR MAY LEAVE MEMBERS OUT: pointer, which is then void,
* or all that its operators show. What it has then is worked out by C++20's
* rules (iterator_traits_found.hpp).
*
*   AN ITERATOR THAT A PROGRAM DESCRIBED TO STD, by a std::iterator_traits of
* its own, is known here too, from C++11 on, by the same five types with
* re_std's tag.
*
*   iterator_concept is a pointer's alone: like std's, the primary template does
* not hand on that of a class. iter_concept.hpp has the rule that finds it.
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
* specialisation:
*   iterator_traits<T*>           random-access (or contiguous on C++20+), of a
*                                 T without const and volatile; empty for a
*                                 pointer to a function or to void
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
* path:      /inc/re_std/cpp/iterator/iterator_traits.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_TRAITS_HPP
#define RE_STD_ITERATOR_TRAITS_HPP 1

// std
#include <cstddef>   // ptrdiff_t
#include <iterator>  // for std::*_iterator_tag (translation source)
// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./input_iterator_tag.hpp"          // input_iterator_tag
#include "./output_iterator_tag.hpp"         // output_iterator_tag
#include "./forward_iterator_tag.hpp"        // forward_iterator_tag
#include "./bidirectional_iterator_tag.hpp"  // bidirectional_iterator_tag
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag
#include "../type_traits/enable_if.hpp"      // enable_if (translation)
#include "../type_traits/is_base_of.hpp"     // is_base_of (translation)
#include "../type_traits/is_object.hpp"      // is_object
#include "../type_traits/remove_cv.hpp"      // remove_cv

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./contiguous_iterator_tag.hpp"  // contiguous_iterator_tag
    #include "./iterator_traits_found.hpp"    // iter_traits_worked_out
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

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // told_std
    //   trait: the category that std's iterator_traits has for an iterator:
    // void, as it has none.
    template<typename Iter,
             typename = void>
    struct told_std
    {
        // type
        //   type: void.
        typedef void type;
    };

    // told_std<Iter, iter_traits_sink<...>>
    //   trait: that category.
    template<typename Iter>
    struct told_std
    <
        Iter,
        typename iter_traits_sink
        <
            typename std::iterator_traits<Iter>::iterator_category,
            int, int, int, int
        >::type
    >
    {
        // type
        //   type: std's iterator_traits<Iter>::iterator_category.
        typedef typename std::iterator_traits<Iter>::iterator_category type;
    };

    // iter_traits_of_std
    //   trait: the five member types as std has them.
    template<typename Iter>
    struct iter_traits_of_std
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

    // iter_traits_told
    //   trait: the same of an iterator that std knows; none, of another.
    template<typename Iter,
             typename Category = typename told_std<Iter>::type>
    struct iter_traits_told
        : iter_traits_of_std<Iter>
    {};

    // iter_traits_told<Iter, void>
    //   trait: no member types.
    template<typename Iter>
    struct iter_traits_told<Iter, void>
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // iter_traits_found
    //   trait: what there is of an iterator that does not name its types.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    //   One that std says can be read through is what std says; next come
    // C++20's rules, which may know more of it by re_std's own traits.
    template<typename Iter,
             bool     IsInput =
                 ( (re_std::is_base_of
                    <
                        std::input_iterator_tag,
                        typename told_std<Iter>::type
                    >::value) ||
                   ( (!old_iterator<Iter>) ) )>
    struct iter_traits_found
        : iter_traits_told<Iter>
    {};

    // iter_traits_found<Iter, false>
    //   trait: by C++20's rules.
    template<typename Iter>
    struct iter_traits_found<Iter, false>
        : iter_traits_worked_out<Iter>
    {};

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    template<typename Iter>
    struct iter_traits_found
        : iter_traits_told<Iter>
    {};

#else

    template<typename Iter>
    struct iter_traits_found
    {
        // empty (matches C++17+ std behaviour)
    };

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER, RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // iter_traits_impl
    //   trait: what can be found out where Iter does not name all five.
    template<typename Iter>
    struct iter_traits_impl
        : iter_traits_found<Iter>
    {};

    // iter_traits_impl<Iter>
    //   trait: the member types, taken from Iter: all but pointer have to be
    // named.
    template<typename Iter>
        requires requires
        {
            typename Iter::value_type;
            typename Iter::difference_type;
            typename Iter::reference;
            typename Iter::iterator_category;
        }
    struct iter_traits_impl<Iter>
    {
        // value_type
        //   type: Iter::value_type.
        typedef typename Iter::value_type value_type;

        // difference_type
        //   type: Iter::difference_type.
        typedef typename Iter::difference_type difference_type;

        // pointer
        //   type: Iter::pointer, or void.
        typedef typename named_pointer<Iter>::type pointer;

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

#else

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

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // iter_traits_of_pointer
    //   trait: the member types of a pointer to T: none, of a function or of
    // void.
    template<typename T,
             bool     IsObject = is_object<T>::value>
    struct iter_traits_of_pointer
    {};

    // iter_traits_of_pointer<T, true>
    //   trait: those of a pointer to an object.
    template<typename T>
    struct iter_traits_of_pointer<T, true>
    {
        // value_type
        //   type: T without const and volatile, as std's is: they live in
        // pointer and reference, where they matter for assignment.
        typedef typename remove_cv<T>::type value_type;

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

}  // internal

// ---- public iterator_traits ----

// iterator_traits
//   struct: the member types of an iterator, from its own members.
template<typename Iter>
struct iterator_traits : public internal::iter_traits_impl<Iter>
{
};

// ---- raw-pointer specialisation ----

// iterator_traits<T*>
//   trait: the member types of a raw pointer.
template<typename T>
struct iterator_traits<T*> : public internal::iter_traits_of_pointer<T>
{
};

}  // re_std


#endif  // RE_STD_ITERATOR_TRAITS_HPP
