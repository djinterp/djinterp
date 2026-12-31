/*******************************************************************************
* re_std [optional]                                            optional_hash.hpp
*
* optional_hash support header:
*   hash<optional<T>> specialisation.
*
*   ENABLED ONLY WHEN hash<remove_const_t<T>> IS.
*   std requires that hash<optional<T>> be a DISABLED specialisation whenever
* hash<T> is disabled, rather than a hard error.  That is what lets generic
* code ask `is_default_constructible<hash<optional<T>>>` and get a useful
* answer instead of a compile failure, so the enable_if on the call operator is
* load-bearing rather than decorative.
*
*   A DISENGAGED OPTIONAL HASHES TO A FIXED VALUE, and deliberately not to
* hash<T>() of anything: there is no value to hash, and reusing hash<T>{}(T())
* would collide every disengaged optional with the one holding a default-
* constructed T.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <optional>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/optional/optional_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_HASH_HPP
#define RE_STD_OPTIONAL_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // remove_const
#include "../functional/hash.hpp"          // hash
#include "./optional.hpp"                  // optional


namespace re_std
{

// hash<optional<Type>>
//   struct: hash support, enabled iff hash<Type> is.
template<typename Type>
struct hash<optional<Type> >
{
    // argument_type
    //   type: optional<Type>.
    typedef optional<Type> argument_type;

    // result_type
    //   type: size_t.
    typedef size_t result_type;

    //   the disengaged sentinel. Any fixed value works; this one is simply
    // unlikely to be produced by hashing a small integer.
    static const size_t k_disengaged_hash = static_cast<size_t>(0x9E3779B9u);

    /**
     * @brief Hashes an optional: its value's hash when engaged, else a fixed
     *        value.
     *
     * @param[in] _value  the optional.
     * @return hash<remove_const_t<Type>>()(*_value), or k_disengaged_hash when
     *         disengaged.
     */
    size_t operator()(
        const optional<Type>& _value
    ) const
    {
        return _value.has_value()
                   ? hash<typename remove_const<Type>::type>()(*_value)
                   : k_disengaged_hash;
    }
};

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_HASH_HPP
