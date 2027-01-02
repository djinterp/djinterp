/*******************************************************************************
* re_std [memory_resource]                                      pool_options.hpp
*
* what a pool resource is asked for:
*   How many blocks one chunk of a pool has at most, and how large a block is
* that still comes from a pool. 0 leaves either to re_std.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::pool_options, part of re_std's
* <memory_resource>. std has it from C++17, and re_std at every level.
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
* path:      /include/re_std/cpp/memory_resource/pool_options.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_POOL_OPTIONS_HPP
#define RE_STD_MEMORY_RESOURCE_POOL_OPTIONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace pmr
{

// pool_options
//   struct: the two sizes.
struct pool_options
{
    // max_blocks_per_chunk
    //   member: a pool asks for a chunk of blocks at a time, each larger than
    // the one before it, up to this many blocks.
    //
    // largest_required_pool_block
    //   member: what is larger than this goes to the resource behind the pools
    // by itself.
#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    std::size_t max_blocks_per_chunk        = 0;
    std::size_t largest_required_pool_block = 0;

#else

    std::size_t max_blocks_per_chunk;
    std::size_t largest_required_pool_block;

    /**
     * @brief Makes options of two sizes, as braces around them do from C++14.
     *
     * @param[in] _max_blocks     the most blocks in a chunk.
     * @param[in] _largest_block  the largest block.
     */
    pool_options(
        std::size_t _max_blocks,
        std::size_t _largest_block
    ) RE_STD_NOEXCEPT
        : max_blocks_per_chunk(_max_blocks),
          largest_required_pool_block(_largest_block)
    {}

    /**
     * @brief Makes options that leave both to re_std.
     */
    pool_options() RE_STD_NOEXCEPT
        : max_blocks_per_chunk(0),
          largest_required_pool_block(0)
    {}

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER
};

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_POOL_OPTIONS_HPP
