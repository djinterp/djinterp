/*******************************************************************************
* re_std [memory_resource]                                     resource_size.hpp
*
* sums of sizes that do not go wrong:
*   What the resources of re_std's <memory_resource> reckon with. A sum that is
* more than a size can be is the most that it can be, and the resource that is
* asked for that says that it has not got it.
*
* HOW TO USE
* ----------
*   Internal: the headers of the resources include it.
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
* path:      /include/re_std/cpp/memory_resource/resource_size.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_SIZE_HPP
#define RE_STD_MEMORY_RESOURCE_SIZE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../type_traits/alignment_of.hpp"  // alignment_of

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{

    // resource_size
    //   struct: those sums.
    struct resource_size
    {
        // most
        //   constant: the most that a size can be.
        static const std::size_t most = static_cast<std::size_t>(-1);

        /**
         * @brief Adds two sizes.
         *
         * @param[in] _a  the one.
         * @param[in] _b  the other.
         * @return the sum, or the most there is.
         */
        static
        std::size_t
        sum(
            std::size_t _a,
            std::size_t _b
        )
        {
            return (_a > most - _b) ? most : (_a + _b);
        }

        /**
         * @brief Doubles a size.
         *
         * @param[in] _size  the size.
         * @return twice that, or the most there is; 1 of 0.
         */
        static
        std::size_t
        twice(
            std::size_t _size
        )
        {
            return (_size == 0) ? 1 : sum(_size,
                                          _size);
        }

        /**
         * @brief Rounds a size up to a multiple of an alignment.
         *
         * @param[in] _size       the size.
         * @param[in] _alignment  the alignment, a power of two.
         * @return the multiple; the greatest one where there is none above.
         */
        static
        std::size_t
        rounded(
            std::size_t _size,
            std::size_t _alignment
        )
        {
            return ( sum(_size,
                         _alignment - 1) &
                     ~(_alignment - 1) );
        }

        /**
         * @brief Finds how far it is to the next place that is aligned.
         *
         * @param[in] _place      a place.
         * @param[in] _alignment  the alignment, a power of two.
         * @return the distance, 0 where it is aligned.
         */
        static
        std::size_t
        to_alignment(
            const void* _place,
            std::size_t _alignment
        )
        {
            const std::size_t place =
                reinterpret_cast<std::size_t>(_place);

            return ( (~place + 1) & (_alignment - 1) );
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_SIZE_HPP
