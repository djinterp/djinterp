/*******************************************************************************
* djinterp [re_std]                                        ranges_raw_memory.hpp
*
* What the algorithms of raw memory ask of their iterators, and how they take
* back what they made:
*   ranges::uninitialized_copy and its kin make objects in memory that has
* none. If making one throws, those before it are ended.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <memory> instead.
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
* path:      /inc/re_std/cpp/memory/ranges_raw_memory.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RANGES_RAW_MEMORY_HPP
#define RE_STD_MEMORY_RANGES_RAW_MEMORY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/iter_move.hpp"         // ranges::iter_move
#include "../iterator/iter_reference_t.hpp"  // iter_reference_t
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range, is_forward_range
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/declval.hpp"            // declval
#include "./raw_memory_guard.hpp"            // raw_memory_guard


namespace re_std
{

namespace internal
{

    // is_raw_iterator
    //   trait: whether an iterator's elements are places in memory, of the type
    // that it says: nothrow-input-iterator, in std's words. None of what is
    // done with it may throw.
    template<typename Iter,
             bool     IsIterator = is_input_iterator<Iter>::value>
    struct is_raw_iterator
        : false_type
    {};

    // is_raw_iterator<Iter, true>
    //   trait: where it is an iterator.
    template<typename Iter>
    struct is_raw_iterator<Iter, true>
        : conjunction<
              is_lvalue_reference<iter_reference_t<Iter> >,
              is_same<typename remove_cvref<iter_reference_t<Iter> >::type,
                      iter_value_t<Iter> > >
    {};

    // is_raw_run
    //   trait: nothrow-input-iterator, and an end of it.
    template<typename Iter,
             typename Sent>
    struct is_raw_run
        : conjunction<is_raw_iterator<Iter>, is_sentinel_for<Sent, Iter> >
    {};

    // is_raw_place
    //   trait: nothrow-forward-iterator.
    template<typename Iter>
    struct is_raw_place
        : conjunction<is_raw_iterator<Iter>, is_forward_iterator<Iter> >
    {};

    // is_raw_places
    //   trait: nothrow-forward-iterator, and an end of it.
    template<typename Iter,
             typename Sent>
    struct is_raw_places
        : conjunction<is_raw_place<Iter>, is_sentinel_for<Sent, Iter> >
    {};

    // is_raw_range
    //   trait: nothrow-input-range.
    template<typename Range,
             bool     IsRange = is_input_range<Range>::value>
    struct is_raw_range
        : false_type
    {};

    // is_raw_range<Range, true>
    //   trait: where it is a range.
    template<typename Range>
    struct is_raw_range<Range, true>
        : is_raw_iterator<ranges::iterator_t<Range> >
    {};

    // is_raw_room
    //   trait: nothrow-forward-range.
    template<typename Range,
             bool     IsRange = is_forward_range<Range>::value>
    struct is_raw_room
        : false_type
    {};

    // is_raw_room<Range, true>
    //   trait: where it is a range.
    template<typename Range>
    struct is_raw_room<Range, true>
        : is_raw_iterator<ranges::iterator_t<Range> >
    {};

    // raw_iter_moved
    //   struct: gives what ranges::iter_move gives of an iterator, for
    // raw_make.
    template<typename Iter>
    struct raw_iter_moved
    {
        const Iter& from;

        /**
         * @brief Gives it.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        decltype(ranges::iter_move(re_std::declval<const Iter&>()))
        operator()() const
        {
            return ranges::iter_move(from);
        }
    };

    // is_made_from
    //   trait: whether an object can be made of arguments, and ended without
    // an exception: constructible_from.
    template<typename    Type,
             typename... Args>
    struct is_made_from
        : conjunction<
              is_nothrow_destructible<Type>,
              is_constructible<Type, Args...> >
    {};

    // is_default_made
    //   trait: whether an object can be made of nothing, in each of the ways to
    // write so: default_initializable.
    template<typename Type,
             typename = void>
    struct is_default_made
        : false_type
    {};

    // is_default_made<Type, void_t<...>>
    //   trait: where new Type can be written, which a const number cannot.
    template<typename Type>
    struct is_default_made<Type, void_t<decltype(::new Type)> >
        : is_made_from<Type>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RANGES_RAW_MEMORY_HPP
