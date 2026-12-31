/*******************************************************************************
* re_std [variant]                                              variant_hash.hpp
*
* variant_hash support header:
*   hash<variant<Ts...>>.
*
*   THE INDEX MUST BE MIXED IN, not just the alternative's hash.
*   variant<int, int> can hold the value 1 in either alternative, and those two
* variants are NOT equal - operator== compares the index first. Hashing only
* the contained value would make them collide, which is legal but defeats the
* hash. Mixing the index in costs one multiply and keeps hash consistent with
* equality for duplicate alternative types.
*
*   A VALUELESS VARIANT HASHES TO A FIXED SENTINEL. std leaves the value
* unspecified; what it must not do is hash the same as any engaged variant, and
* it must not try to read an alternative that is not there.
*
*   DISPATCH IS AN INDEX IF-CHAIN, NOT visit(). Going through visit would work
* but would give the alternative's TYPE rather than its index, and with
* duplicate alternative types that is not enough to pick the right hash<T> -
* the whole reason the index matters here.
*
*   Enabled only when every alternative's hash is; std requires the disabled
* case to be a disabled specialisation rather than a hard error.
*
*   STD IS C++17; re_std IS C++11 - inherits variant's own floor.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <variant>; it needs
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
* path:      /include/re_std/cpp/variant/variant_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_VARIANT_HASH_HPP
#define RE_STD_VARIANT_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // apply, remove_cv, remove_reference
#include "../functional/hash.hpp"          // hash
#include "./variant.hpp"                   // variant
#include "./variant_get.hpp"               // get


namespace re_std
{
namespace internal
{

    // variant_hash_dispatch
    //   struct: linear index dispatch, so duplicate alternative types are
    // still hashed by the alternative actually held.
    template<size_t Index,
             size_t Size>
    struct variant_hash_dispatch
    {
        /**
         * @brief Hashes the alternative at Index when _index is Index, else
         *        steps to Index + 1.
         *
         * @param[in] _value  the variant.
         * @param[in] _index  the index it holds.
         * @return the hash of the alternative held.
         */
        template<typename Variant>
        static
        size_t apply(
            const Variant& _value,
            size_t         _index
        )
        {
            if (_index == Index)
            {
                typedef typename remove_cv<
                    typename remove_reference<
                        decltype(re_std::get<Index>(_value))>::type>::type
                    alternative_type;

                return hash<alternative_type>()(re_std::get<Index>(_value));
            }

            return variant_hash_dispatch<Index + 1, Size>::apply(_value,
                                                                 _index);
        }
    };

    // variant_hash_dispatch<Size, Size>
    //   struct: the end of the dispatch: no index matched.
    template<size_t Size>
    struct variant_hash_dispatch<Size, Size>
    {
        /**
         * @brief Ends the dispatch: no index matched.
         *
         * @return 0.
         */
        template<typename Variant>
        static
        size_t apply(
            const Variant&,
            size_t
        )
        {
            return 0;
        }
    };

}  // internal

// hash<variant<Types...>>
//   struct: hashes the index combined with the held alternative.
template<typename... Types>
struct hash<variant<Types...> >
{
    // argument_type
    //   type: variant<Types...>.
    typedef variant<Types...> argument_type;

    // result_type
    //   type: size_t.
    typedef size_t result_type;

    //   arbitrary; chosen only to be unlikely to collide with a small hash.
    static const size_t k_valueless_hash = static_cast<size_t>(0x9E3779B9u);

    /**
     * @brief Hashes a variant: its alternative's hash mixed with its index, or
     *        a fixed value when valueless.
     *
     * @param[in] _value  the variant.
     * @return the hash; k_valueless_hash when valueless.
     */
    size_t operator()(
        const variant<Types...>& _value
    ) const
    {
        if (_value.valueless_by_exception())
        {
            return k_valueless_hash;
        }

        const size_t index = _value.index();
        const size_t inner =
            internal::variant_hash_dispatch<0, sizeof...(Types)>::apply(
                _value, index);

        //   mix the index in - see the header note on variant<int,int>.
        return inner ^ (index * static_cast<size_t>(0x9E3779B9u)
                        + (inner << 6) + (inner >> 2));
    }
};

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HASH_HPP
