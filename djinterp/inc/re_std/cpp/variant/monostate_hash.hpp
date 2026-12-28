/*******************************************************************************
* djinterp [re_std]                                           monostate_hash.hpp
*
* hash<monostate>:
*   The same number for any of them.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash of a monostate, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/variant/monostate_hash.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_MONOSTATE_HASH_HPP
#define RE_STD_VARIANT_MONOSTATE_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"  // hash
#include "./monostate.hpp"         // monostate


namespace re_std
{

// hash<monostate>
//   struct: the hash of a monostate.
template<>
struct hash<monostate>
{
    // argument_type
    //   type: monostate. std has dropped the name in C++20.
    typedef monostate argument_type;

    // result_type
    //   type: size_t, as argument_type.
    typedef std::size_t result_type;

    /**
     * @brief Hashes a monostate.
     *
     * @return the number of all of them.
     */
    std::size_t
    operator()(
        monostate
    ) const RE_STD_NOEXCEPT
    {
        return static_cast<std::size_t>(0x7c4a7d3bu);
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_MONOSTATE_HASH_HPP
