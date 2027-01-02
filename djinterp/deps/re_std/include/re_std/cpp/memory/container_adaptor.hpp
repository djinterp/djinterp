/*******************************************************************************
* re_std [memory]                                          container_adaptor.hpp
*
* What the container adaptors share:
*   stack, queue and priority_queue are a container with another face. This has
* the key by which re_std's comparisons and formatters get at that container,
* which std keeps protected; the traits by which their constructors and guides
* pick what they take; and how a range is added to a container that may not have
* append_range.
*
* HOW TO USE
* ----------
*   A header of re_std's adaptors includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/memory/container_adaptor.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KEY
    -------
2.  WHAT A MEMBER TAKES
    -------------------
3.  ADDING A RANGE
    --------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_ADAPTOR_HPP
#define RE_STD_MEMORY_CONTAINER_ADAPTOR_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./container_memory.hpp"  // container_if_iterator, _if_range ...
#include "../utility/swap.hpp"     // swap_exists

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "./uses_allocator.hpp"                  // uses_allocator
    #include "../ranges/ranges_access.hpp"           // begin, end
    #include "../type_traits/enable_if.hpp"          // enable_if
    #include "../type_traits/integral_constant.hpp"  // true_type, false_type
    #include "../type_traits/void_t.hpp"             // void_t
    #include "../utility/declval.hpp"                // declval
    #include "../utility/forward.hpp"                // forward
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE KEY
//==============================================================================

    // adaptor_key
    //   struct: a friend of every adaptor, which gives its container.
    struct adaptor_key
    {
        /**
         * @brief Gives the container of an adaptor.
         *
         * @param[in,out] _adaptor  the adaptor.
         * @return the container.
         */
        template<typename Adaptor>
        static RE_STD_CONSTEXPR_CPP14
        typename Adaptor::container_type&
        of(
            Adaptor& _adaptor
        ) RE_STD_NOEXCEPT
        {
            return _adaptor.c;
        }

        /**
         * @brief Gives the container of an adaptor, to read.
         *
         * @param[in] _adaptor  the adaptor.
         * @return the container.
         */
        template<typename Adaptor>
        static RE_STD_CONSTEXPR_CPP14
        const typename Adaptor::container_type&
        of(
            const Adaptor& _adaptor
        ) RE_STD_NOEXCEPT
        {
            return _adaptor.c;
        }
    };


//==============================================================================
// 2.  WHAT A MEMBER TAKES
//==============================================================================

    // adaptor_end
    //   trait: Iterator itself where it is one, and nothing elsewhere: the type
    // of the second of two iterators, so that nothing else is taken for them.
    template<typename Iterator>
    struct adaptor_end
        : container_if_iterator<Iterator, Iterator>
    {
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // adaptor_if_swaps
    //   trait: void where two of the First type can be swapped, and two of the
    // Second, and nothing elsewhere.
    template<typename First,
             typename Second = First>
    struct adaptor_if_swaps
        : enable_if
          <
              (swap_exists<First>::value) &&
              (swap_exists<Second>::value)
          >
    {
    };

    // adaptor_if_uses
    //   type: void where a Container takes an Allocator, and nothing elsewhere.
    template<typename Container,
             typename Allocator>
    using adaptor_if_uses =
        typename enable_if<uses_allocator<Container, Allocator>::value>::type;

    // adaptor_if_range
    //   type: void where Range is a range whose elements convert to Type, and
    // nothing elsewhere.
    template<typename Range,
             typename Type>
    using adaptor_if_range =
        typename container_if_range<Range, Type, void>::type;

#else

    // adaptor_if_swaps
    //   trait: void: whether two of a type can be swapped is not known here.
    template<typename First,
             typename Second = First>
    struct adaptor_if_swaps
    {
        // type
        //   type: void.
        typedef void type;
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // adaptor_is_allocator
    //   trait: whether Type is an allocator: false.
    template<typename Type,
             typename = void>
    struct adaptor_is_allocator
        : false_type
    {
    };

    // adaptor_is_allocator<Type, container_if_allocator<Type> >
    //   trait: true.
    template<typename Type>
    struct adaptor_is_allocator<Type, container_if_allocator<Type> >
        : true_type
    {
    };

    // adaptor_if_no_allocator
    //   type: void where Type is no allocator, and nothing elsewhere: what is
    // deduced as a container or as an order has to be another thing.
    template<typename Type>
    using adaptor_if_no_allocator =
        typename enable_if<!adaptor_is_allocator<Type>::value>::type;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 3.  ADDING A RANGE
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // adaptor_appends
    //   trait: whether a Container takes a Range by its append_range: false.
    template<typename Container,
             typename Range,
             typename = void>
    struct adaptor_appends
        : false_type
    {
    };

    // adaptor_appends<Container, Range, ...>
    //   trait: true.
    template<typename Container,
             typename Range>
    struct adaptor_appends
    <
        Container,
        Range,
        void_t<decltype(re_std::declval<Container&>().append_range(
            re_std::declval<Range>()))>
    >
        : true_type
    {
    };

    /**
     * @brief Adds copies of the elements of a range to a container, all at once
     *        by its append_range.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _range      the range.
     */
    template<typename Container,
             typename Range>
    RE_STD_CONSTEXPR_CPP14
    void
    adaptor_append(
        Container& _container,
        Range&&    _range,
        true_type
    )
    {
        _container.append_range(re_std::forward<Range>(_range));

        return;
    }

    /**
     * @brief Adds copies of the elements of a range to a container that has no
     *        append_range: one after another.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _range      the range.
     */
    template<typename Container,
             typename Range>
    RE_STD_CONSTEXPR_CPP14
    void
    adaptor_append(
        Container& _container,
        Range&&    _range,
        false_type
    )
    {
        auto       from = ranges::begin(_range);
        const auto end  = ranges::end(_range);

        for (; from != end; ++from)
        {
            _container.push_back(*from);
        }

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_ADAPTOR_HPP
