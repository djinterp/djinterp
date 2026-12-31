/*******************************************************************************
* re_std [vector]                                               vector_range.hpp
*
* How a vector reads a range, and a deque:
*   whether the elements can be counted before they are copied, for then the
* room is got at once; and what they are copied from.
*
* HOW TO USE
* ----------
*   A header of re_std's <vector> or <deque> includes this one; a program has no
* need to.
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
* path:      /include/re_std/cpp/vector/vector_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VECTOR_RANGE_HPP
#define RE_STD_VECTOR_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/distance.hpp"              // distance
#include "../memory/container_elements.hpp"      // container_run
#include "../ranges/forward_range.hpp"           // forward_range
#include "../ranges/ranges_access.hpp"           // begin, end, size
#include "../ranges/sized_range.hpp"             // sized_range
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/remove_reference.hpp"   // remove_reference

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{

    // vector_counts
    //   trait: whether the elements of a range can be counted and then read.
    template<typename Range>
    struct vector_counts
        : integral_constant
          <
              bool,
              ( (sized_range<typename remove_reference<Range>::type>::value) ||
                (forward_range<Range>::value) )
          >
    {};

    /**
     * @brief Counts the elements of a range that knows how many they are.
     *
     * @param[in] _range  the range.
     * @return the count.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    vector_count_of(
        Range& _range,
        true_type
    )
    {
        return static_cast<std::size_t>(ranges::size(_range));
    }

    /**
     * @brief Counts the elements of a range by walking it.
     *
     * @param[in] _range  the range.
     * @return the count.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    vector_count_of(
        Range& _range,
        false_type
    )
    {
        std::size_t count = 0;
        auto        at    = ranges::begin(_range);
        const auto  end   = ranges::end(_range);

        for (; at != end; ++at)
        {
            ++count;
        }

        return count;
    }

    /**
     * @brief Counts the elements of a range.
     *
     * @param[in] _range  the range.
     * @return the count.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    vector_count(
        Range& _range
    )
    {
        return internal::vector_count_of(
            _range,
            integral_constant<bool, sized_range<Range>::value>());
    }

    /**
     * @brief Makes a run of what an iterator has.
     *
     * @param[in] _at  the iterator.
     * @return it.
     */
    template<typename Type,
             typename Allocator,
             typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    container_run<Iterator, Type, Allocator>
    vector_run_at(
        Iterator _at
    )
    {
        return container_run<Iterator, Type, Allocator>(
            internal::container_pass(_at));
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VECTOR_RANGE_HPP
