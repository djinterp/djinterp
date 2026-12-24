/*******************************************************************************
* djinterp [container]                                              enum_map.hpp
*
* DEnumMap: a map keyed by an enumeration, over any backing.
*   A map whose key type is constrained to be an enumeration (scoped or
* unscoped). Values have a fixed, template-parameterized type - consequently, an
* DEnumMap always has homogeneous values.
*   DEnumMap participates fully in the djinterp container trait system:
*     - DContainerClass<DEnumMap<E,V>>   classifies along the 12 axes.
*     - DMapClass<DEnumMap<E,V>>         classifies map-specific capabilities.
*     - container_cast, views, iterators all work.
*   A DEnumMap is a backed container. It delegates storage to a Backing
* template parameter, defaulting to std::vector<DEnumStored<Enum, Value>>, a
* vector of std::pair<Enum, Value>: the stored key is not const, so the vector
* can move its elements down when one is erased.
* The map overlay base deduces the best strategy at compile time: if the backing
* is already a sorted tree, identity forwarding; if it is a vector, linear scan
* or sorted-flat depending on whether the backing maintains a sorted invariant.
*   For dense enums (contiguous values starting at 0), a future dense_enum_map
* specialization can use std::array for O(1) constant-time lookup by casting the
* enum to its underlying index. This module provides the general sparse-enum
* case.
*   Element types:
*     DEnumEntry<E, V>   - type alias for std::pair<const E, V>.
*                            This is the value_type of the container.
*     DEnumStored<E, V>  - type alias for std::pair<E, V>, the element the
*                            default backing stores; iterators yield it.
*     The user may insert elements as:
*       - DEnumEntry<E, V> directly,
*       - std::pair<const E, V> (identical to above),
*       - via insert(key, value) convenience overload.
*   Template parameters:
*     Enum        - the enumeration type (scoped or unscoped).
*     Value       - the mapped value type.
*     Backing     - the underlying storage container.
*                     default: std::vector<DEnumStored<Enum, Value>>.
*     Compare     - key comparison function object type.
*                     default: std::less<Enum>.
*   Dependencies:
*     djinterp.hpp                   - namespace macros, clean_t
*     type_traits.hpp                - detection idiom
*     container_traits.hpp           - container classification
*     map.hpp                        - DMapOverlayBase, vocabulary types
*     map_traits.hpp                 - map structural traits
*     enum_map_traits.hpp            - enum-keyed map traits, enum_info
*
* HOW TO USE
* ----------
*   Include it and name a DEnumMap<Enum, Value> (or build one with
* make_enum_map), then insert(key, value) and look up by key; the backing
* defaults to a vector of DEnumEntry pairs.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/map/enum_map.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY TYPES
    ----------------
2.  DEnumMap CLASS
    --------------
3.  DEDUCTION GUIDES (C++17)
    ------------------------
4.  FACTORY FUNCTIONS
    -----------------
*/

#ifndef DJINTERP_CONTAINER_MAP_ENUM_MAP_HPP
#define DJINTERP_CONTAINER_MAP_ENUM_MAP_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>           // std::ptrdiff_t, std::size_t
#include <functional>        // std::less
#include <initializer_list>  // std::initializer_list
#include <type_traits>       // std::is_enum, std::remove_const
#include <utility>           // std::pair, std::declval, std::forward
#include <vector>            // std::vector
// djinterp
#include "../../djinterp.hpp"              // framework root
#include "../traits/container_traits.hpp"  // forward, through
                                           // iterator_traits.hpp
#include "map_traits.hpp"                  // re-exported: DMapClass
#include "enum_map_traits.hpp"             // re-exported: enum_info,
                                           // DEnumMapClass
#include "./map.hpp"                       // DMapOverlayBase, DMapEntry, NS_MAP


NS_DJINTERP
NS_CONTAINER
NS_MAP


//==============================================================================
// 1.  VOCABULARY TYPES
//==============================================================================

// DEnumEntry
//   type: canonical entry type for an enum-keyed map. Identical to
// DMapEntry<E, V> but provided for clarity at the call site.
template<typename Enum,
         typename Value>
using DEnumEntry = DMapEntry<Enum, Value>;

// DEnumStored
//   type: the element DEnumMap's default backing stores. Its key is not
// const, so the element can be assigned, which a vector's erase needs to
// close the gap; the key of a stored element is not to be changed through
// an iterator, since the map finds entries by it.
template<typename Enum,
         typename Value>
using DEnumStored = std::pair<Enum, Value>;


//==============================================================================
// 2.  DEnumMap CLASS
//==============================================================================

// DEnumMap
//   class: a map container with an enumeration key type.
// Delegates storage to Backing and inherits map semantics from
// DMapOverlayBase via CRTP. static_assert enforces that Enum is an
// enumeration type. All map operations (find, insert, erase, contains, at,
// count) are provided by the CRTP base.
// This class adds:
//   - owning storage for the backing container,
//   - constructors (default, initializer_list, range, copy, move),
//   - the backing() accessor required by the CRTP contract,
//   - operator[] with default-insertion semantics,
//   - swap.
template<typename Enum,
         typename Value,
         typename Backing = std::vector<
             DEnumStored<Enum, Value>>,
         typename Compare = std::less<Enum>>
class DEnumMap
    : public DMapOverlayBase<
          DEnumMap<Enum, Value, Backing, Compare>,
          Enum,
          Value,
          Backing,
          Compare>
{
    static_assert(std::is_enum_v<Enum>,
                  "Template parameter `Enum` must be an "
                  "enumeration type.");

private:
    using self_type = DEnumMap;
    using base_type = DMapOverlayBase<
        self_type, Enum, Value, Backing, Compare>;

    friend base_type;

public:
    // --- type aliases (container protocol) ---

    using key_type               = Enum;
    using mapped_type            = Value;
    using value_type             = DEnumEntry<Enum, Value>;
    using key_compare            = Compare;
    using backing_container_type = Backing;
    using size_type              = std::size_t;
    using difference_type        = std::ptrdiff_t;
    using reference              = typename Backing::reference;
    using const_reference        = typename Backing::const_reference;

    using iterator       = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;

    // the base's insert(entry), which the insert(key, value) below would
    // otherwise hide
    using base_type::insert;

    // --- constructors ---

    // default
    constexpr
    DEnumMap() = default;

    // initializer_list
    constexpr
    DEnumMap(
        std::initializer_list<value_type> _init
    )
    {
        for (const auto& entry : _init)
        {
            this->insert(entry);
        }
    }

    // range
    template<typename InputIt>
    constexpr
    DEnumMap(
        InputIt _first,
        InputIt _last
    )
    {
        for (auto it = _first; it != _last; ++it)
        {
            this->insert(*it);
        }
    }

    // copy
    constexpr
    DEnumMap(
        const DEnumMap&
    ) = default;

    // move
    constexpr
    DEnumMap(
        DEnumMap&&
    ) = default;

    // copy assignment
    constexpr
    DEnumMap& operator=(
        const DEnumMap&
    ) = default;

    // move assignment
    constexpr
    DEnumMap& operator=(
        DEnumMap&&
    ) = default;

    // initializer_list assignment
    constexpr
    DEnumMap& operator=(
        std::initializer_list<value_type> _init
    )
    {
        this->clear();

        for (const auto& entry : _init)
        {
            this->insert(entry);
        }

        return *this;
    }

    // destructor
    ~DEnumMap() = default;

    // --- operator[] ---

    // operator[]
    //   accesses or default-inserts the value for _key. If _key does not
    // exist, inserts a default-constructed Value and returns a reference to it.
    constexpr
    Value& operator[](
        const Enum& _key
    )
    {
        auto it = this->find(_key);

        // key exists: return reference
        if (it != this->end())
        {
            return it->second;
        }

        // key does not exist: default-insert
        auto result = this->insert(value_type(_key, Value{}));

        return result.m_iterator->second;
    }

    // --- convenience insert overload ---

    // insert (key, value)
    //   convenience overload that constructs the entry from separate key and
    // value arguments.
    template<typename V>
    constexpr
    typename base_type::insert_result insert(
        const Enum& _key,
        V&&         _value
    )
    {
        return base_type::insert(
            value_type(_key,
                       std::forward<V>(_value)));
    }

    // --- swap ---

    constexpr
    void swap(
        DEnumMap& _other
    ) noexcept(
        noexcept(std::declval<Backing&>().swap(
            std::declval<Backing&>())))
    {
        m_backing.swap(_other.m_backing);

        return;
    }

    friend constexpr
    void swap(
        DEnumMap& _a,
        DEnumMap& _b
    ) noexcept(noexcept(_a.swap(_b)))
    {
        _a.swap(_b);

        return;
    }

    // --- comparison ---

    friend constexpr
    bool operator==(
        const DEnumMap& _a,
        const DEnumMap& _b
    )
    {
        if (_a.size() != _b.size())
        {
            return false;
        }

        for (const auto& entry : _a)
        {
            auto it = _b.find(entry.first);

            if ( it == _b.end() ||
                 !(it->second == entry.second) )
            {
                return false;
            }
        }

        return true;
    }

    friend constexpr
    bool operator!=(
        const DEnumMap& _a,
        const DEnumMap& _b
    )
    {
        return !(_a == _b);
    }

    // --- backing access (CRTP contract) ---

    constexpr
    Backing& backing() noexcept
    {
        return m_backing;
    }

    constexpr
    const Backing& backing() const noexcept
    {
        return m_backing;
    }

    // --- max_size ---

    constexpr
    size_type max_size() const noexcept
    {
        return m_backing.max_size();
    }

private:
    Backing m_backing;
};


//==============================================================================
// 3.  DEDUCTION GUIDES (C++17)
//==============================================================================

// from initializer_list
template<typename Enum,
         typename Value>
DEnumMap(
    std::initializer_list< std::pair<const Enum, Value>>
)
    -> DEnumMap<Enum, Value>;

// from iterator pair
template<typename InputIt>
DEnumMap(
    InputIt,
    InputIt
)
    -> DEnumMap<
        std::remove_const_t<
            typename std::iterator_traits<
                InputIt>::value_type::first_type>,
        typename std::iterator_traits<
            InputIt>::value_type::second_type>;


//==============================================================================
// 4.  FACTORY FUNCTIONS
//==============================================================================

// make_enum_map
//   factory: creates a DEnumMap from an initializer list.
template<typename Enum,
         typename Value>
constexpr
DEnumMap<Enum, Value>
make_enum_map(
    std::initializer_list< std::pair<const Enum, Value>> _init
)
{
    return DEnumMap<Enum, Value>(_init);
}

// make_enum_map (empty)
//   factory: creates an empty DEnumMap.
template<typename Enum,
         typename Value>
constexpr
DEnumMap<Enum, Value>
make_enum_map()
{
    return DEnumMap<Enum, Value>{};
}

NS_END  // map
NS_END  // container
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_MAP_ENUM_MAP_HPP
