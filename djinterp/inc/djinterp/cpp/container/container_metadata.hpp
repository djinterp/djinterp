/*******************************************************************************
* djinterp [container]                                    container_metadata.hpp
*
* Open key-value metadata for containers, and the mixin that carries it.
*   The foundational metadata facility for containers. Metadata is, at bottom,
* nothing more than a collection of key-value pairs whose key and value types
* are open: a container may carry any optional metadata - a title, a name, a
* description, a date, a provenance record - and this module imposes no fixed
* metadata type, following the framework's metadata_traits protocol (which asks
* only whether a type carries metadata, what type it has, and what holds it).
*   Two pieces:
*     1. DContainerMetadata<Key, Value, Store> - the store: an ordered
*        collection of Key -> Value entries over an open backing Store. Keys and
*        values are any types the caller chooses; for heterogeneous values, a
*        variant or std::any as Value keeps the pairs fully generic
*        (DContainerMetadata<std::string, std::any> is the maximally open form).
*     2. DMetadataCarrier<Metadata> - the attachment: a mixin a container
*        inherits to carry a metadata object and expose it through the
*        metadata_traits protocol names (metadata(), metadata_type,
*        metadata_container_type), so the framework's has_metadata /
*        metadata_type_t / metadata_container_type_t detect and extract it with
*        no further wiring.
*   Openness. Nothing here fixes the key type, the value type, or the backing.
* The default backing is a flat vector of pairs with linear lookup - right for
* the handful of entries metadata usually holds, and imposing only equality on
* the key; a caller wanting ordered or hashed lookup, or non-equality keys,
* passes a different Store. A metadata collection is not dimensionally
* constrained (it is just pairs); the table's dimensional headers are the
* derived table_metadata module's concern.
*   Portability. C++11 baseline (runtime store; the `_v` companions degrade with
* the language).
*
* HOW TO USE
* ----------
*   Include it, keep entries in a DContainerMetadata<Key, Value> (with std::any
* as Value for mixed values), and give a container its metadata by inheriting
* DMetadataCarrier<Metadata>.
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
* path:      /inc/djinterp/cpp/container/container_metadata.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DContainerMetadata (class)
    --------------------------
2.  is_container_metadata (detection trait)
    ---------------------------------------
3.  EQUALITY
    --------
4.  DMetadataCarrier (protocol-exposing mixin)
    ------------------------------------------
*/

#ifndef DJINTERP_CONTAINER_METADATA_HPP
#define DJINTERP_CONTAINER_METADATA_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // std::initializer_list
#include <stdexcept>         // std::out_of_range
#include <string>            // std::string
#include <type_traits>       // std::false_type, std::true_type
#include <utility>           // std::pair
#include <vector>            // std::vector
// djinterp
#include "../djinterp.hpp"          // framework root
#include "./container_failure.hpp"  // internal::container_fail


NS_DJINTERP


//==============================================================================
// 1.  DContainerMetadata (class)
//==============================================================================

// DContainerMetadata
//   class: an ordered collection of Key -> Value metadata entries over an
// open backing Store. The key and value types are unconstrained; the default
// store is a flat vector of pairs with linear lookup. Insertion overwrites an
// existing key (a metadata name holds one value), preserving first-seen order
// otherwise.
template<typename Key   = std::string,
         typename Value = std::string,
         typename Store = std::vector<std::pair<Key, Value>> >
class DContainerMetadata
{
public:
    // --- member types ---

    using key_type       = Key;
    using mapped_type    = Value;
    using store_type     = Store;
    using value_type     = typename Store::value_type;   // the (key, value)
                                                         // pair
    using size_type      = typename Store::size_type;
    using iterator       = typename Store::iterator;
    using const_iterator = typename Store::const_iterator;

    // --- construction ---

    DContainerMetadata() = default;

    // from a list of entries (later duplicates overwrite earlier ones on set,
    // but the initializer keeps them verbatim; use set() to enforce
    // uniqueness).
    DContainerMetadata(
        std::initializer_list<value_type> _init
    )
        : m_entries(_init.begin(),
                    _init.end())
    {}

    // --- key-value surface ---

    // set - bind _key to _value, overwriting any existing entry for that key.
    void set(
        const Key& _key,
        Value      _value
    )
    {
        // overwrite in place when the key is already present
        for (value_type& _entry : m_entries)
        {
            if (m_key_equal(m_get_key(_entry),
                            _key))
            {
                m_get_value(_entry) = static_cast<Value&&>(_value);

                return;
            }
        }

        // otherwise append a new entry
        m_entries.push_back(value_type(_key,
                                       static_cast<Value&&>(_value)));

        return;
    }

    // find - pointer to the value bound to _key, or nullptr when absent.
    D_NODISCARD
    const Value* find(
        const Key& _key
    ) const
    {
        for (const value_type& _entry : m_entries)
        {
            if (m_key_equal(m_get_key(_entry),
                            _key))
            {
                return &m_get_value(_entry);
            }
        }

        return nullptr;
    }

    D_NODISCARD
    Value* find(
        const Key& _key
    )
    {
        for (value_type& _entry : m_entries)
        {
            if (m_key_equal(m_get_key(_entry),
                            _key))
            {
                return &m_get_value(_entry);
            }
        }

        return nullptr;
    }

    // at - the value bound to _key; throws std::out_of_range when absent.
    D_NODISCARD
    const Value& at(
        const Key& _key
    ) const
    {
        const Value* _p = find(_key);

        // an absent metadata key is a lookup error, not a blank value
        if (_p == nullptr)
        {
            internal::container_fail<std::out_of_range>(
                "container_metadata::at: no such key.");
        }

        return *_p;
    }

    // contains - whether _key is bound.
    D_NODISCARD
    bool contains(
        const Key& _key
    ) const
    {
        return (find(_key) != nullptr);
    }

    // erase - remove the entry for _key; returns whether one was removed.
    bool erase(
        const Key& _key
    )
    {
        for (iterator _it = m_entries.begin(); _it != m_entries.end(); ++_it)
        {
            if (m_key_equal(m_get_key(*_it),
                            _key))
            {
                m_entries.erase(_it);

                return true;
            }
        }

        return false;
    }

    // --- size / iteration / access to the backing ---

    D_NODISCARD
    size_type size() const noexcept
    {
        return m_entries.size();
    }

    D_NODISCARD
    bool empty() const noexcept
    {
        return m_entries.empty();
    }

    void clear() noexcept
    {
        m_entries.clear();

        return;
    }

    D_NODISCARD
    iterator begin() noexcept
    {
        return m_entries.begin();
    }

    D_NODISCARD
    iterator end() noexcept
    {
        return m_entries.end();
    }

    D_NODISCARD
    const_iterator begin() const noexcept
    {
        return m_entries.begin();
    }

    D_NODISCARD
    const_iterator end() const noexcept
    {
        return m_entries.end();
    }

    D_NODISCARD
    const_iterator cbegin() const noexcept
    {
        return m_entries.begin();
    }

    D_NODISCARD
    const_iterator cend() const noexcept
    {
        return m_entries.end();
    }

    // entries - the underlying store (read-only), for interop.
    D_NODISCARD
    const store_type& entries() const noexcept
    {
        return m_entries;
    }

private:
    // key_equal - equality on keys; the only relation the default store
    // imposes on Key. A store keyed by a non-equality type supplies its own
    // lookup.
    static
    bool m_key_equal(
        const Key& _a,
        const Key& _b
    )
    {
        return (_a == _b);
    }

    // get_key / get_value - read a pair-like entry's members generically, so
    // the store's value_type may be std::pair or any {first, second} aggregate.
    static
    const Key& m_get_key(
        const value_type& _e
    )
    {
        return _e.first;
    }

    static
    const Value& m_get_value(
        const value_type& _e
    )
    {
        return _e.second;
    }

    static
    Value& m_get_value(
        value_type& _e
    )
    {
        return _e.second;
    }

    Store m_entries;
};


//==============================================================================
// 2.  is_container_metadata (detection trait)
//==============================================================================

// is_container_metadata
//   trait: true when Type (after stripping cv/ref) is a specialization of
// DContainerMetadata.
NS_INTERNAL

    template<typename Type>
    struct is_container_metadata_impl : std::false_type
    {};

    template<typename K,
             typename V,
             typename S>
    struct is_container_metadata_impl<DContainerMetadata<K, V, S>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_container_metadata
    : internal::is_container_metadata_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
template<typename Type>
inline constexpr bool is_container_metadata_v =
    is_container_metadata<Type>::value;
#endif


//==============================================================================
// 3.  EQUALITY
//==============================================================================

// operator== / operator!=
//   two metadata collections are equal iff they bind the same keys to equal
// values - an order-INSENSITIVE comparison, since metadata is a set of named
// entries, not a sequence.
template<typename Key,
         typename Value,
         typename Store>
D_NODISCARD
bool
operator==(
    const DContainerMetadata<Key, Value, Store>& _a,
    const DContainerMetadata<Key, Value, Store>& _b
)
{
    if (_a.size() != _b.size())
    {
        return false;
    }

    // every key of _a must be present in _b with an equal value
    for (const auto& _entry : _a)
    {
        const Value* _rhs = _b.find(_entry.first);

        if ( (_rhs == nullptr) ||
             (!(*_rhs == _entry.second)) )
        {
            return false;
        }
    }

    return true;
}

template<typename Key,
         typename Value,
         typename Store>
D_NODISCARD
bool
operator!=(
    const DContainerMetadata<Key, Value, Store>& _a,
    const DContainerMetadata<Key, Value, Store>& _b
)
{
    return !(_a == _b);
}


//==============================================================================
// 4.  DMetadataCarrier (protocol-exposing mixin)
//==============================================================================

// DMetadataCarrier
//   class: a mixin a container inherits to CARRY a metadata object and expose
// it through the metadata_traits protocol. It provides metadata() (the
// accessor the has_metadata trait detects) and the metadata_type /
// metadata_container_type aliases the extractors read. Metadata is any
// metadata type - a DContainerMetadata, a table_metadata, or a user's own;
// when the metadata is a collection it is its own container, so both aliases
// name it.
//
// Usage:
//   class my_container
//       : public DMetadataCarrier<DContainerMetadata<std::string, std::any>>
//   { ... };
//   c.metadata().set("title", std::string("Q3 results"));
template<typename Metadata>
class DMetadataCarrier
{
public:
    // the metadata_traits protocol names
    using metadata_type           = Metadata;
    using metadata_container_type = Metadata;

    // metadata - the carried metadata object (the has_metadata accessor).
    D_NODISCARD
    const Metadata& metadata() const noexcept
    {
        return m_metadata;
    }

    D_NODISCARD
    Metadata& metadata() noexcept
    {
        return m_metadata;
    }

protected:
    DMetadataCarrier() = default;

    explicit
    DMetadataCarrier(
        Metadata _metadata
    )
        : m_metadata(static_cast<Metadata&&>(_metadata))
    {}

    ~DMetadataCarrier() = default;

    Metadata m_metadata;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_METADATA_HPP
