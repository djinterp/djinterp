/*******************************************************************************
* re_std [vector]                                           vector_bool_hash.hpp
*
* The hash of a vector<bool>:
*   of all its bits, by the word, and of how many they are.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash of a vector<bool>, part of re_std's
* <vector>.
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
* path:      /include/re_std/cpp/vector/vector_bool_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_VECTOR_BOOL_HASH_HPP
#define RE_STD_VECTOR_BOOL_HASH_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./vector_bits.hpp"       // bits_read
#include "./vector_bool.hpp"       // vector<bool>
#include "../functional/hash.hpp"  // hash

// std
#include <cstddef>  // size_t


namespace re_std
{

// hash<vector<bool, Allocator>>
//   struct: hashes a vector of bits, whatever its allocator.
template<typename Allocator>
struct hash<vector<bool, Allocator> >
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _bits  what of.
     * @return it.
     */
    std::size_t
    operator()(
        const vector<bool, Allocator>& _bits
    ) const RE_STD_NOEXCEPT
    {
        const internal::bits_word* const words = _bits.begin().words();
        const std::size_t                size  = _bits.size();
        std::size_t                      seed  = size;

        for (std::size_t i = 0; i < size; i += internal::bits_each)
        {
            const std::size_t rest  = size - i;
            const std::size_t count = (rest < internal::bits_each)
                                          ? rest
                                          : internal::bits_each;

            seed ^= internal::bits_read(words, i, count) +
                    static_cast<std::size_t>(0x9E3779B9u) +
                    (seed << 6) + (seed >> 2);
        }

        return seed;
    }
};

}  // re_std


#endif  // RE_STD_VECTOR_BOOL_HASH_HPP
