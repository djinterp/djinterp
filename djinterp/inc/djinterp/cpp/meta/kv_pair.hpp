/*******************************************************************************
* djinterp [meta]                                                    kv_pair.hpp
*
* A minimal key-value pair that meets the .key/.value contract.
*   DKvPair holds a key and a value under the names the key/value contract
* reads, .key and .value, so meta/kv.hpp's is_kv_pair recognises it and the
* option readers take it as an entry. Equality compares the key and the value;
* key_eq compares the key alone, as C's d_option_eq and d_option_key_eq differ,
* and the ordering is by key, which is what a sorted DOptionSet needs; make_kv
* deduces both types.
*
* HOW TO USE
* ----------
*   Include it and use DKvPair<Key, Value> as an DOptionSet entry or a table
* row, or build one with make_kv(key, value).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/meta/kv_pair.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DKvPair
    -------
*/

#ifndef DJINTERP_META_KV_PAIR_HPP
#define DJINTERP_META_KV_PAIR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::hash
#include <type_traits>  // std::decay
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  DKvPair
//==============================================================================

// DKvPair
//   struct: a minimal key-value pair satisfying the key/value structural
// contract (.key + .value) that meta/kv.hpp's is_kv_pair detects and
// option/'s entries are read through. Usable as the value_type of an
// DOptionSet, as a CLI string table entry, or as a building block for richer
// option entry types.
//   The members are public and named by the contract, not by the m_ rule,
// as std::pair keeps first and second: a pair is read through them. (They
// were m_key and m_value from 2026.10.04 to 2026.11.11, and in that time
// DKvPair met neither is_kv_pair nor the option readers; the owner ruled for
// the contract's names.)
template<typename Key,
         typename Value>
struct DKvPair
{
    using key_type   = Key;
    using value_type = Value;

    Key   key;
    Value value;

    // default construction
    DKvPair() = default;

    // construct from key + value
    constexpr
    DKvPair(
        const Key&   _k,
        const Value& _v
    )
        : key(_k),
          value(_v)
    {}

    // construct from moved key + value
    constexpr
    DKvPair(
        Key&&   _k,
        Value&& _v
    )
        : key(static_cast<Key&&>(_k)),
          value(static_cast<Value&&>(_v))
    {}

    // operator==
    //   function: whether both pairs hold the same key and the same value.
    constexpr
    bool operator==(
        const DKvPair& _other
    ) const
    {
        return ( (key == _other.key) &&
                 (value == _other.value) );
    }

    // operator!=
    //   function: whether the pairs differ in their key or their value.
    constexpr
    bool operator!=(
        const DKvPair& _other
    ) const
    {
        return !(*this == _other);
    }

    // key_eq
    //   function: whether both pairs hold the same key, whatever their values,
    // as d_option_key_eq is to d_option_eq in C.
    constexpr
    bool key_eq(
        const DKvPair& _other
    ) const
    {
        return (key == _other.key);
    }

    // ordering (by key, for sorted option_sets): two pairs with one key are
    // equivalent under it, and equal only when their values are too
    constexpr
    bool operator<(
        const DKvPair& _other
    ) const
    {
        return (key < _other.key);
    }
};

// make_kv
//   function: constructs a DKvPair with deduced types.
template<typename Key,
         typename Value>
D_CONSTEXPR DKvPair<typename std::decay<Key>::type,
                    typename std::decay<Value>::type>
make_kv(
    Key&&   _k,
    Value&& _v
)
{
    return DKvPair<typename std::decay<Key>::type,
                   typename std::decay<Value>::type>(static_cast<Key&&>(_k),
                                                     static_cast<Value&&>(_v));
}

NS_END  // djinterp

namespace std
{

    // std::hash<djinterp::DKvPair<Key, Value>>
    //   struct: a pair's hash, of its key and its value together, as == compares
    // both. It needs a std::hash of each.
    template<typename Key,
             typename Value>
    struct hash< ::djinterp::DKvPair<Key, Value> >
    {
        /**
         * @brief Hashes a pair's key and value together.
         *
         * @param[in] _pair  the pair.
         * @return the hash.
         */
        std::size_t operator()(
            const ::djinterp::DKvPair<Key, Value>& _pair
        ) const
        {
            const std::size_t key   = hash<Key>()(_pair.key);
            const std::size_t value = hash<Value>()(_pair.value);

            return ( (key * static_cast<std::size_t>(0x9E3779B1u)) ^
                     (value + (key << 6) + (key >> 2)) );
        }
    };

}  // std

#endif  // floor, for now


#endif  // DJINTERP_META_KV_PAIR_HPP
