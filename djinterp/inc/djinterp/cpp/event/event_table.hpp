/*******************************************************************************
* djinterp [event]                                               event_table.hpp
*
*   The erased store: type-erased handler storage, the realization of
* erasure. An injection kappa : T_e -> K presents each event type as a
* std::size_t key; the table maps each key to an insertion-ordered word of
* type-erased handler entries. It gives insertion, removal, the mask
* (enable and disable), lookup, iteration, statistics, pointwise merge and
* clearing. It succeeds the C event table's hand-rolled chaining hash table
* with a std::unordered_map of std::vector entry lists, keeping the
* insertion order within each event's bucket, which is priority as word
* order. It absorbs the former event_table_traits.hpp and
* event_table_concepts.hpp.
*
*   In the companion note's terms: the erasure kappa is
* internal::type_key<Event>(), the key set K std::size_t, an event type's
* word rho_e a bucket of DHandlerEntry, and the mask m : L -> {on, off} an
* entry's `m_enabled`; bind and unbind are insert and remove, enable and
* disable flip the mask, and the merge rho (+) rho' is merge, pointwise
* concatenation with the empty table its identity. The fibre condition holds
* because bind and dispatch key by the same kappa: an erased entry touches
* the payload only as its own type.
*
*   A handler's state may edit the table as it is destroyed, so the table lets
* a state go only once it is whole: in a removal, a clearing, an assignment
* and its own destruction. A table moved from is left empty.
*
*   A dispatch walks a copy of its word, so a letter it reaches may have been
* removed since the copy was made. While a dispatch runs over the table, a
* letter removed has the mask it had then put on record, and the dispatch
* reads that mask when it reaches the letter: a letter disabled and then
* unbound before its turn is passed over, as the C core passes over its
* zombie. The record is dropped when the last dispatch ends.
*
*   It needs rvalue references and alias templates, and C++20 concepts for
* its last section.
*
* HOW TO USE
* ----------
*   The registry (event_registry.hpp) owns a DEventTable and is the typed
* way in; a caller reaches the table through registry.table() for its
* counts, its statistics or its iteration. event_table_traits<T> and the
* concepts tell whether another type can stand in for it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11; below it, the
* header is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/event/event_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL STORAGE TYPES
    ----------------------
    1.  The key
         1.  type_key
    2.  The entry
         1.  DHandlerEntry
    3.  The record of removed letters
         1.  DDepartedMasks
2.  TABLE STATISTICS
    ----------------
    1.  The snapshot
         1.  DEventTableStats
3.  EVENT TABLE
    -----------
    1.  The table
         1.  DEventTable
    2.  A dispatch's watch
         1.  DEventTableWatch
4.  STRUCTURAL DETECTION HELPERS
    ----------------------------
    1.  Mutation
         1.  has_table_insert
         2.  has_table_insert<...>
         3.  has_table_remove
         4.  has_table_remove<...>
         5.  has_table_enable
         6.  has_table_enable<...>
         7.  has_table_disable
         8.  has_table_disable<...>
    2.  Queries
         1.  has_table_is_enabled
         2.  has_table_is_enabled<...>
         3.  has_table_contains
         4.  has_table_contains<...>
         5.  has_table_count_for
         6.  has_table_count_for<...>
         7.  has_table_has_entries_for
         8.  has_table_has_entries_for<...>
         9.  has_table_total_count
         10. has_table_total_count<...>
         11. has_table_enabled_count
         12. has_table_enabled_count<...>
         13. has_table_clear
         14. has_table_clear<...>
    3.  Optional operations
         1.  has_table_type_key_count
         2.  has_table_type_key_count<...>
         3.  has_table_get_stats
         4.  has_table_get_stats<...>
         5.  has_table_clear_for
         6.  has_table_clear_for<...>
         7.  has_table_merge
         8.  has_table_merge<...>
5.  EVENT TABLE TRAITS
    ------------------
    1.  Detection
         1.  event_table_traits
6.  CONCEPT CONSTRAINTS
    -------------------
    1.  The table
         1.  is_event_table_type
         2.  event_table_type
         3.  non_event_table_type
         4.  clearable_event_table_type
    2.  Counts and queries
         1.  counting_event_table_type
         2.  type_key_counting_event_table_type
    3.  Extended operations
         1.  stats_event_table_type
         2.  selectively_clearable_event_table_type
         3.  mergeable_event_table_type
         4.  extended_event_table_type
*/

#ifndef DJINTERP_EVENT_TABLE_HPP
#define DJINTERP_EVENT_TABLE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>        // std::size_t
#include <functional>     // std::function
#include <type_traits>    // std::enable_if, std::is_same
#include <unordered_map>  // std::unordered_map
#include <utility>        // std::move, std::swap
#include <vector>         // std::vector
// djinterp
#include "./event_handler.hpp"       // DHandlerId, verdict
#include "../meta/type_utility.hpp"  // clean_t
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  INTERNAL STORAGE TYPES
//==============================================================================

NS_INTERNAL

// 1.1    The key
//------------------------------------------------------------------------------
    // 1.1.1
    /**
     * @brief The erasure injection kappa : T_e -> K: a unique identifier for
     *        each event type, usable as a key for the type-erased handler map.
     *        Each instantiation has its own static variable, whose address is a
     *        globally unique per-type token. The injection's one obligation,
     *        the soundness of erasure, is that an erased payload is touched
     *        only by code selected by its own key, which holds because bind and
     *        dispatch both key by this same kappa.
     *
     * @return the event type's key, the address of its own static anchor.
     */
    template<typename Event>
    std::size_t
    type_key()
    {
        static const char anchor = '\0';

        return reinterpret_cast<std::size_t>(&anchor);
    }

// 1.2    The entry
//------------------------------------------------------------------------------
    // 1.2.1
    // DHandlerEntry
    //   struct: type-erased handler slot with mask support. The `m_invoke`
    // callable expects a void* pointing to the event's payload tuple
    // (the std::tuple of payload value domains) constructed by the dispatch
    // site in the registry, and returns the handler's verdict.
    struct DHandlerEntry
    {
        DHandlerId                     m_id;
        std::function<DVerdict(void*)> m_invoke;
        bool                           m_enabled;
    };

// 1.3    The record of removed letters
//------------------------------------------------------------------------------
    // 1.3.1
    // DDepartedMasks
    //   struct: how many dispatches run over one table, and the mask each
    // letter removed while they run had when it was removed, by id. A copy of
    // a table has no dispatch running over it, so a copy, or a table moved
    // from, starts with an empty record, and an assignment keeps the record
    // the table already had.
    struct DDepartedMasks
    {
        DDepartedMasks()
            : m_dispatches(0),
              m_masks()
        {}

        DDepartedMasks(
            const DDepartedMasks&
        )
            : m_dispatches(0),
              m_masks()
        {}

        DDepartedMasks& operator=(
            const DDepartedMasks&
        )
        {
            return *this;
        }

        std::size_t                                m_dispatches;
        std::unordered_map<re_std::uint64_t, bool> m_masks;
    };

NS_END  // internal


//==============================================================================
// 2.  TABLE STATISTICS
//==============================================================================

// 2.1    The snapshot
//------------------------------------------------------------------------------
// 2.1.1
// DEventTableStats
//   struct: snapshot of table metrics: C's dj_event_table_stats, as the
// std::unordered_map under this table counts them.
struct DEventTableStats
{
    std::size_t m_total_buckets;
    std::size_t m_used_buckets;
    std::size_t m_total_entries;
    std::size_t m_enabled_entries;
    std::size_t m_event_type_count;
    std::size_t m_max_entries_per_type;
    double      m_average_entries_per_type;
    double      m_load_factor;
};


//==============================================================================
// 3.  EVENT TABLE
//==============================================================================

// 3.1    The table
//------------------------------------------------------------------------------
// 3.1.1
// DEventTable
//   class: type-erased handler storage. Maps event type keys (std::size_t)
// to insertion-ordered vectors of handler entries. Provides the raw storage
// operations that the registry builds its typed API upon.
class DEventTable
{
private:
    using entry_type = internal::DHandlerEntry;
    using entry_list = std::vector<entry_type>;
    using table_type = std::unordered_map<std::size_t, entry_list>;

public:
    /**
     * @brief Constructs an empty table; ids count from 1, 0 being the null id.
     */
    DEventTable()
        : m_next_id(1),
          m_total_count(0),
          m_enabled_count(0),
          m_departed()
    {}

    /**
     * @brief Copies _other's letters, with its ids and counts. No dispatch runs
     *        over a copy, so its record starts empty.
     *
     * @param[in] _other  the table copied, unchanged.
     */
    DEventTable(
        const DEventTable& _other
    ) = default;

    /**
     * @brief Takes _other's letters, with its ids and counts, and leaves it
     *        empty with its counts at 0, so that what it reports is what it
     *        holds. No dispatch runs over the new table, so its record starts
     *        empty.
     *
     * @param[in,out] _other  the table moved from.
     */
    DEventTable(
        DEventTable&& _other
    )
        : m_table(std::move(_other.m_table)),
          m_next_id(_other.m_next_id),
          m_total_count(_other.m_total_count),
          m_enabled_count(_other.m_enabled_count),
          m_departed()
    {
        //   a map moved from is valid but unspecified: whatever it still holds
        // goes as clear() lets it go, and its counts are 0
        _other.clear();
    }

    /**
     * @brief Takes a copy of _other's letters, with its ids and counts.
     *
     * This table's own letters go first, as clear() lets them go: on record
     * for a dispatch that runs, and their states destroyed while the table is
     * whole and empty. What those states bind as they go is let go once the
     * copy is in, the table whole again. A running dispatch's record stays
     * this table's.
     *
     * @param[in] _other  the table copied, unchanged.
     * @return this table.
     */
    DEventTable& operator=(
        const DEventTable& _other
    )
    {
        // the copy first: should it throw, the table is as it was
        if (this != &_other)
        {
            DEventTable copy(_other);

            m_take(copy);
        }

        return *this;
    }

    /**
     * @brief Takes _other's letters, as the copy's assignment does, and leaves
     *        _other empty with its counts at 0.
     *
     * @param[in,out] _other  the table moved from.
     * @return this table.
     */
    DEventTable& operator=(
        DEventTable&& _other
    )
    {
        // _other is emptied first, whatever this table's states then do
        if (this != &_other)
        {
            DEventTable taken(std::move(_other));

            m_take(taken);
        }

        return *this;
    }

    /**
     * @brief Clears first: a handler's state may edit the table as it is
     *        destroyed, and the table is still there for it.
     */
    ~DEventTable()
    {
        clear();
    }

    // insertion

    /**
     * @brief Inserts a handler entry into the bucket identified by _type_key.
     *        The entry is appended to the end of the bucket, preserving
     *        insertion order (bind appends a named letter to the word).
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @param[in] _invoke    the type-erased handler, moved into the entry.
     * @return the DHandlerId assigned to the new entry.
     */
    DHandlerId insert(
        std::size_t                    _type_key,
        std::function<DVerdict(void*)> _invoke
    )
    {
        DHandlerId hid = {};
        entry_type entry = {};

        hid.m_value     = m_next_id++;
        entry.m_id      = hid;
        entry.m_invoke  = std::move(_invoke);
        entry.m_enabled = true;

        m_table[_type_key].push_back(std::move(entry));
        ++m_total_count;
        ++m_enabled_count;

        return hid;
    }

    // removal

    /**
     * @brief Removes the handler identified by _id from any bucket (unbind
     *        deletes the named letter).
     *
     * The handler's state goes last, once the table is without it: a state
     * may edit the table as it is destroyed.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and removed.
     */
    bool remove(
        DHandlerId _id
    )
    {
        // search every event type's entries for the handler
        for (auto& kv : m_table)
        {
            auto& entries = kv.second;

            for (auto it = entries.begin();
                 it != entries.end();
                 ++it)
            {
                if (it->m_id == _id)
                {
                    //   on record first: should the record throw, the table
                    // is as it was
                    m_depart(*it);

                    // an enabled entry leaves the enabled count with it
                    if (it->m_enabled)
                    {
                        --m_enabled_count;
                    }

                    // held until the bucket is whole again
                    const entry_type removed = std::move(*it);

                    entries.erase(it);
                    --m_total_count;

                    return true;
                }
            }
        }

        return false;
    }

    // enable / disable (the mask)

    /**
     * @brief Enables the handler identified by _id (flips its mask to on).
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and enabled (was previously
     *         disabled).
     */
    bool enable(
        DHandlerId _id
    )
    {
        entry_type* entry = m_find_entry(_id);

        // an unknown handler, or one already enabled, is not changed
        if ( (!entry) ||
             (entry->m_enabled) )
        {
            return false;
        }

        entry->m_enabled = true;
        ++m_enabled_count;

        return true;
    }

    /**
     * @brief Disables the handler identified by _id (flips its mask to off).
     *        Disabled handlers remain stored but act as skip during dispatch.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and disabled (was previously
     *         enabled).
     */
    bool disable(
        DHandlerId _id
    )
    {
        entry_type* entry = m_find_entry(_id);

        // an unknown handler, or one already disabled, is not changed
        if ( (!entry) ||
             (!entry->m_enabled) )
        {
            return false;
        }

        entry->m_enabled = false;
        --m_enabled_count;

        return true;
    }

    // lookup

    /**
     * @brief Queries whether the handler identified by _id is currently
     *        enabled.
     *
     * @param[in] _id  the handler's id.
     * @return true if found and enabled, false otherwise.
     */
    bool is_enabled(
        DHandlerId _id
    ) const
    {
        const entry_type* entry = m_find_entry_const(_id);

        if (!entry)
        {
            return false;
        }

        return entry->m_enabled;
    }

    /**
     * @brief Queries whether a handler with the given _id exists in any bucket.
     *
     * @param[in] _id  the handler's id.
     * @return true if a handler with that id exists.
     */
    bool contains(
        DHandlerId _id
    ) const
    {
        return (m_find_entry_const(_id) != nullptr);
    }

    // bucket access

    /**
     * @brief Returns a pointer to the entry list for the given type key, or
     *        nullptr if no entries exist for that key.
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @return the key's entry list, or nullptr where the key has none.
     */
    const entry_list* entries_for(
        std::size_t _type_key
    ) const
    {
        auto it = m_table.find(_type_key);

        // no entries are bound for this event type
        if (it == m_table.end())
        {
            return nullptr;
        }

        return &(it->second);
    }

    /**
     * @brief Returns a pointer to the mutable entry list for the given type
     *        key, or nullptr if no entries exist for that key.
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @return the key's entry list, or nullptr where the key has none.
     */
    entry_list* entries_for(
        std::size_t _type_key
    )
    {
        auto it = m_table.find(_type_key);

        // no entries are bound for this event type
        if (it == m_table.end())
        {
            return nullptr;
        }

        return &(it->second);
    }

    /**
     * @brief Returns true if at least one entry exists for the given type key.
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @return true if the key has an entry.
     */
    bool has_entries_for(
        std::size_t _type_key
    ) const
    {
        auto it = m_table.find(_type_key);

        return ( (it != m_table.end()) &&
                 (!it->second.empty()) );
    }

    /**
     * @brief Returns the number of entries for the given type key.
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @return the count.
     */
    std::size_t count_for(
        std::size_t _type_key
    ) const
    {
        auto it = m_table.find(_type_key);

        // no entries are bound for this event type
        if (it == m_table.end())
        {
            return 0;
        }

        return it->second.size();
    }

    // iteration

    /**
     * @brief Invokes _fn for every entry in every bucket. The callable receives
     *        (std::size_t type_key, const DHandlerEntry& entry).
     *
     * @param[in] _fn  the callable, given each entry's type key and the entry.
     */
    template<typename Callable>
    void for_each_entry(
        Callable&& _fn
    ) const
    {
        // every entry, event type by event type
        for (const auto& kv : m_table)
        {
            for (const auto& entry : kv.second)
            {
                _fn(kv.first,
                    entry);
            }
        }

        return;
    }

    /**
     * @brief Invokes _fn for every entry in the bucket identified by _type_key.
     *        The callable receives (const DHandlerEntry& entry).
     *
     * @param[in] _type_key  the event type's key, kappa.
     * @param[in] _fn        the callable, given each entry.
     */
    template<typename Callable>
    void for_each_entry_for(
        std::size_t _type_key,
        Callable&&  _fn
    ) const
    {
        auto it = m_table.find(_type_key);

        // only the event type's own entries, if it has any
        if (it != m_table.end())
        {
            for (const auto& entry : it->second)
            {
                _fn(entry);
            }
        }

        return;
    }

    /**
     * @brief Returns the number of distinct event type keys in the table, one
     *        whose last entry was removed among them, as its list stays.
     *
     * @return the count.
     */
    std::size_t type_key_count() const
    {
        return m_table.size();
    }

    // aggregate counts

    /**
     * @brief Returns the total number of entries across all buckets.
     *
     * @return the count.
     */
    std::size_t total_count() const
    {
        return m_total_count;
    }

    /**
     * @brief Returns the number of enabled entries across all buckets.
     *
     * @return the count.
     */
    std::size_t enabled_count() const
    {
        return m_enabled_count;
    }

    // merge (pointwise concatenation)

    /**
     * @brief Appends every entry of _other into this table, key by key,
     *        assigning fresh handler ids from this table's id space. Per-key
     *        order is preserved with this table's existing entries first,
     *        realizing the pointwise concatenation rho (+) rho' of the registry
     *        monoid (identity: the empty table). Handler ids from _other are
     *        NOT preserved. A table merged into itself holds each word twice.
     *
     * @param[in] _other  the other table, registry or dispatcher, unchanged.
     * @return the number of entries merged in.
     */
    std::size_t merge(
        const DEventTable& _other
    )
    {
        std::size_t merged = 0;

        // copy each event type's entries in, under new ids
        for (const auto& kv : _other.m_table)
        {
            auto& dst = m_table[kv.first];

            // as many as there are now, by index: the list may be the one they
            // are put into, and may move as it grows
            const std::size_t count = kv.second.size();

            for (std::size_t i = 0; i < count; ++i)
            {
                const auto& src         = kv.second[i];
                bool        was_enabled = src.m_enabled;
                entry_type  entry       = {};

                entry.m_id.m_value = m_next_id++;
                entry.m_invoke     = src.m_invoke;  // std::function is copyable
                entry.m_enabled    = was_enabled;

                dst.push_back(std::move(entry));

                ++m_total_count;

                // a copied enabled entry counts as enabled here too
                if (was_enabled)
                {
                    ++m_enabled_count;
                }

                ++merged;
            }
        }

        return merged;
    }

    // statistics

    /**
     * @brief Computes and returns a snapshot of table metrics.
     *
     * @return the snapshot.
     */
    DEventTableStats get_stats() const
    {
        DEventTableStats stats = {};

        stats.m_total_buckets        = m_table.bucket_count();
        stats.m_used_buckets         = 0;
        stats.m_total_entries        = m_total_count;
        stats.m_enabled_entries      = m_enabled_count;
        stats.m_event_type_count     = m_table.size();
        stats.m_max_entries_per_type = 0;

        // compute used buckets (unordered_map buckets with >=1 map entry,
        // not to be confused with our event type buckets)
        for (std::size_t i = 0; i < m_table.bucket_count(); ++i)
        {
            // a bucket holding any entry is in use
            if (m_table.bucket_size(i) > 0)
            {
                ++stats.m_used_buckets;
            }
        }

        // compute max entries per event type
        for (const auto& kv : m_table)
        {
            std::size_t sz = kv.second.size();

            // keep the largest entry count of any event type
            if (sz > stats.m_max_entries_per_type)
            {
                stats.m_max_entries_per_type = sz;
            }
        }

        // average entries per event type
        if (m_table.empty())
        {
            stats.m_average_entries_per_type = 0.0;
        }
        else
        {
            stats.m_average_entries_per_type =
                static_cast<double>(m_total_count) /
                static_cast<double>(m_table.size());
        }

        stats.m_load_factor = m_table.load_factor();

        return stats;
    }

    // clear

    /**
     * @brief Removes all entries from all buckets. The handlers' states go
     *        last, once the table is empty.
     */
    void clear()
    {
        // what a running dispatch has yet to reach keeps its mask on record
        if (m_departed.m_dispatches > 0)
        {
            for (const auto& kv : m_table)
            {
                for (const auto& entry : kv.second)
                {
                    m_depart(entry);
                }
            }
        }

        // held until the table is empty
        table_type removed;

        removed.swap(m_table);
        m_total_count   = 0;
        m_enabled_count = 0;

        return;
    }

    /**
     * @brief Removes all entries for the given type key. The handlers' states
     *        go last, once the table is without them.
     *
     * @param[in] _type_key  the event type's key, kappa.
     */
    void clear_for(
        std::size_t _type_key
    )
    {
        auto it = m_table.find(_type_key);

        if (it != m_table.end())
        {
            //   on record first: should the record throw, the table is as it
            // was
            for (const auto& entry : it->second)
            {
                m_depart(entry);
            }

            // held until the key is gone from the table
            const entry_list removed = std::move(it->second);

            m_table.erase(it);

            // adjust counts before the entries go
            for (const auto& entry : removed)
            {
                if (entry.m_enabled)
                {
                    --m_enabled_count;
                }

                --m_total_count;
            }
        }

        return;
    }

    // a dispatch's watch

    /**
     * @brief Marks a dispatch over the table as begun. While any runs, a letter
     *        removed has the mask it had then put on record.
     */
    void watch()
    {
        ++m_departed.m_dispatches;

        return;
    }

    /**
     * @brief Marks a dispatch over the table as ended; the last to end drops
     *        the record of the letters removed while they ran.
     */
    void unwatch()
    {
        // only a dispatch that began ends
        if (m_departed.m_dispatches == 0)
        {
            return;
        }

        --m_departed.m_dispatches;

        if (m_departed.m_dispatches == 0)
        {
            m_departed.m_masks.clear();
        }

        return;
    }

    /**
     * @brief The mask a letter removed while a dispatch ran had when it was
     *        removed.
     *
     * @param[in] _id         the letter's id.
     * @param[in] _otherwise  what to give where the letter is not on record.
     * @return its mask on record, or _otherwise.
     */
    bool departed_enabled(
        DHandlerId _id,
        bool       _otherwise
    ) const
    {
        const auto it = m_departed.m_masks.find(_id.m_value);

        return (it != m_departed.m_masks.end()) ? it->second
                                                : _otherwise;
    }

private:
    /**
     * @brief Makes this table hold _from's letters, ids and counts. This
     *        table's own go first, as clear() lets them go; what their states
     *        bind as they go passes to _from, and goes with it.
     *
     * @param[in,out] _from  the table taken from; it is left with what this
     *                       table's states bound as they went.
     */
    void m_take(
        DEventTable& _from
    )
    {
        // this table's letters go while it is whole
        clear();

        // then the exchange, which cannot throw; the record stays
        m_table.swap(_from.m_table);
        std::swap(m_next_id,
                  _from.m_next_id);
        std::swap(m_total_count,
                  _from.m_total_count);
        std::swap(m_enabled_count,
                  _from.m_enabled_count);

        return;
    }

    /**
     * @brief Puts a letter being removed on record with its mask, where a
     *        dispatch runs over the table.
     *
     * @param[in] _entry  the letter.
     */
    void m_depart(
        const entry_type& _entry
    )
    {
        // no dispatch can reach it
        if (m_departed.m_dispatches == 0)
        {
            return;
        }

        m_departed.m_masks[_entry.m_id.m_value] = _entry.m_enabled;

        return;
    }

    /**
     * @brief Locates a handler by id across all buckets.
     *
     * @param[in] _id  the handler's id.
     * @return the entry, or nullptr where no handler has that id.
     */
    entry_type* m_find_entry(
        DHandlerId _id
    )
    {
        // search every event type's entries for the id
        for (auto& kv : m_table)
        {
            for (auto& entry : kv.second)
            {
                if (entry.m_id == _id)
                {
                    return &entry;
                }
            }
        }

        return nullptr;
    }

    /**
     * @brief Const overload; locates a handler by id across all buckets.
     *
     * @param[in] _id  the handler's id.
     * @return the entry, or nullptr where no handler has that id.
     */
    const entry_type* m_find_entry_const(
        DHandlerId _id
    ) const
    {
        for (const auto& kv : m_table)
        {
            for (const auto& entry : kv.second)
            {
                if (entry.m_id == _id)
                {
                    return &entry;
                }
            }
        }

        return nullptr;
    }

    table_type               m_table;
    re_std::uint64_t         m_next_id;
    std::size_t              m_total_count;
    std::size_t              m_enabled_count;
    internal::DDepartedMasks m_departed;
};

// 3.2    A dispatch's watch
//------------------------------------------------------------------------------
// 3.2.1
// DEventTableWatch
//   class: a dispatch's watch over a table, from its construction to its
// destruction, so that it ends however the dispatch does, a handler's
// exception included.
class DEventTableWatch
{
public:
    /**
     * @brief Begins the watch.
     *
     * @param[in,out] _table  the table the dispatch runs over.
     */
    explicit DEventTableWatch(
        DEventTable& _table
    )
        : m_table(&_table)
    {
        m_table->watch();
    }

    /**
     * @brief Ends the watch.
     */
    ~DEventTableWatch()
    {
        m_table->unwatch();
    }

    DEventTableWatch(
        const DEventTableWatch& _other
    ) = delete;
    DEventTableWatch& operator=(
        const DEventTableWatch& _other
    ) = delete;

private:
    DEventTable* m_table;
};


//==============================================================================
// 4.  STRUCTURAL DETECTION HELPERS
//==============================================================================
// This section and the next: with D_CFG_EVENT_TRAIT_DETECTORS 1.

#if (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1)

NS_INTERNAL

// 4.1    Mutation
//------------------------------------------------------------------------------
    // 4.1.1
    // has_table_insert
    //   trait: detects insert(size_t, std::function<verdict(void*)>)
    // returning DHandlerId.
    template<typename Table,
             typename = void>
    struct has_table_insert
    {
        static constexpr bool value = false;
    };

    // 4.1.2
    // has_table_insert<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_insert<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Table&>().insert(
                    std::declval<std::size_t>(),
                    std::declval<std::function<DVerdict(void*)>>())),
                DHandlerId
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.1.3
    // has_table_remove
    //   trait: detects remove(DHandlerId) returning bool.
    template<typename Table,
             typename = void>
    struct has_table_remove
    {
        static constexpr bool value = false;
    };

    // 4.1.4
    // has_table_remove<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_remove<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Table&>().remove(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.1.5
    // has_table_enable
    //   trait: detects enable(DHandlerId) returning bool.
    template<typename Table,
             typename = void>
    struct has_table_enable
    {
        static constexpr bool value = false;
    };

    // 4.1.6
    // has_table_enable<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_enable<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Table&>().enable(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.1.7
    // has_table_disable
    //   trait: detects disable(DHandlerId) returning bool.
    template<typename Table,
             typename = void>
    struct has_table_disable
    {
        static constexpr bool value = false;
    };

    // 4.1.8
    // has_table_disable<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_disable<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Table&>().disable(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

// 4.2    Queries
//------------------------------------------------------------------------------
    // 4.2.1
    // has_table_is_enabled
    //   trait: detects is_enabled(DHandlerId) const returning bool.
    template<typename Table,
             typename = void>
    struct has_table_is_enabled
    {
        static constexpr bool value = false;
    };

    // 4.2.2
    // has_table_is_enabled<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_is_enabled<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().is_enabled(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.3
    // has_table_contains
    //   trait: detects contains(DHandlerId) const returning bool.
    template<typename Table,
             typename = void>
    struct has_table_contains
    {
        static constexpr bool value = false;
    };

    // 4.2.4
    // has_table_contains<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_contains<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().contains(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.5
    // has_table_count_for
    //   trait: detects count_for(size_t) const returning size_t.
    template<typename Table,
             typename = void>
    struct has_table_count_for
    {
        static constexpr bool value = false;
    };

    // 4.2.6
    // has_table_count_for<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_count_for<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().count_for(
                    std::declval<std::size_t>())),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.7
    // has_table_has_entries_for
    //   trait: detects has_entries_for(size_t) const returning bool.
    template<typename Table,
             typename = void>
    struct has_table_has_entries_for
    {
        static constexpr bool value = false;
    };

    // 4.2.8
    // has_table_has_entries_for<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_has_entries_for<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().has_entries_for(
                    std::declval<std::size_t>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.9
    // has_table_total_count
    //   trait: detects total_count() const returning size_t.
    template<typename Table,
             typename = void>
    struct has_table_total_count
    {
        static constexpr bool value = false;
    };

    // 4.2.10
    // has_table_total_count<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_total_count<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().total_count()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.11
    // has_table_enabled_count
    //   trait: detects enabled_count() const returning size_t.
    template<typename Table,
             typename = void>
    struct has_table_enabled_count
    {
        static constexpr bool value = false;
    };

    // 4.2.12
    // has_table_enabled_count<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_enabled_count<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().enabled_count()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.2.13
    // has_table_clear
    //   trait: detects clear() as a well-formed expression.
    template<typename Table,
             typename = void>
    struct has_table_clear
    {
        static constexpr bool value = false;
    };

    // 4.2.14
    // has_table_clear<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_clear<Table,
        decltype(static_cast<void>(
            std::declval<Table&>().clear()
        ))>
    {
        static constexpr bool value = true;
    };

// 4.3    Optional operations
//------------------------------------------------------------------------------
    // 4.3.1
    // has_table_type_key_count
    //   trait: detects type_key_count() const returning size_t.
    template<typename Table,
             typename = void>
    struct has_table_type_key_count
    {
        static constexpr bool value = false;
    };

    // 4.3.2
    // has_table_type_key_count<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_type_key_count<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Table&>().type_key_count()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 4.3.3
    // has_table_get_stats
    //   trait: detects get_stats() const as a well-formed expression.
    template<typename Table,
             typename = void>
    struct has_table_get_stats
    {
        static constexpr bool value = false;
    };

    // 4.3.4
    // has_table_get_stats<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_get_stats<Table,
        decltype(static_cast<void>(
            std::declval<const Table&>().get_stats()
        ))>
    {
        static constexpr bool value = true;
    };

    // 4.3.5
    // has_table_clear_for
    //   trait: detects clear_for(size_t) as a well-formed expression.
    template<typename Table,
             typename = void>
    struct has_table_clear_for
    {
        static constexpr bool value = false;
    };

    // 4.3.6
    // has_table_clear_for<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_clear_for<Table,
        decltype(static_cast<void>(
            std::declval<Table&>().clear_for(std::declval<std::size_t>())
        ))>
    {
        static constexpr bool value = true;
    };

    // 4.3.7
    // has_table_merge
    //   trait: detects merge(const Table&) returning size_t.
    template<typename Table,
             typename = void>
    struct has_table_merge
    {
        static constexpr bool value = false;
    };

    // 4.3.8
    // has_table_merge<...>
    //   trait: the case where Table has the operation.
    template<typename Table>
    struct has_table_merge<Table,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Table&>().merge(
                    std::declval<const Table&>())),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

NS_END  // internal


//==============================================================================
// 5.  EVENT TABLE TRAITS
//==============================================================================

// 5.1    Detection
//------------------------------------------------------------------------------
// 5.1.1
// event_table_traits
//   trait: compile-time structural detection for types that satisfy the
// event table interface required by the registry. Validates that Table
// provides insert, remove, enable, disable, query, and clear operations
// with the expected signatures.
//
// note: does not verify semantic contracts (e.g. that remove actually
// removes, or that enable/disable are idempotent). This is a structural
// check only, consistent with the djinterp trait philosophy.
template<typename Table>
struct event_table_traits
{
    // core mutation detection

    // has_insert
    //   constant: true if insert(size_t, function) -> DHandlerId.
    static constexpr bool has_insert =
        internal::has_table_insert<clean_t<Table>>::value;

    // has_remove
    //   constant: true if remove(DHandlerId) -> bool.
    static constexpr bool has_remove =
        internal::has_table_remove<clean_t<Table>>::value;

    // has_enable
    //   constant: true if enable(DHandlerId) -> bool.
    static constexpr bool has_enable =
        internal::has_table_enable<clean_t<Table>>::value;

    // has_disable
    //   constant: true if disable(DHandlerId) -> bool.
    static constexpr bool has_disable =
        internal::has_table_disable<clean_t<Table>>::value;

    // const query detection

    // has_is_enabled
    //   constant: true if is_enabled(DHandlerId) const -> bool.
    static constexpr bool has_is_enabled =
        internal::has_table_is_enabled<clean_t<Table>>::value;

    // has_contains
    //   constant: true if contains(DHandlerId) const -> bool.
    static constexpr bool has_contains =
        internal::has_table_contains<clean_t<Table>>::value;

    // has_count_for
    //   constant: true if count_for(size_t) const -> size_t.
    static constexpr bool has_count_for =
        internal::has_table_count_for<clean_t<Table>>::value;

    // has_has_entries_for
    //   constant: true if has_entries_for(size_t) const -> bool.
    static constexpr bool has_has_entries_for =
        internal::has_table_has_entries_for<clean_t<Table>>::value;

    // has_total_count
    //   constant: true if total_count() const -> size_t.
    static constexpr bool has_total_count =
        internal::has_table_total_count<clean_t<Table>>::value;

    // has_enabled_count
    //   constant: true if enabled_count() const -> size_t.
    static constexpr bool has_enabled_count =
        internal::has_table_enabled_count<clean_t<Table>>::value;

    // has_clear
    //   constant: true if clear() is well-formed.
    static constexpr bool has_clear =
        internal::has_table_clear<clean_t<Table>>::value;

    // composite detection

    // is_event_table
    //   constant: true if Table provides all required operations for use
    // as a handler storage backend.
    static constexpr bool is_event_table =
        ( (has_insert)           &&
          (has_remove)           &&
          (has_enable)           &&
          (has_disable)          &&
          (has_is_enabled)       &&
          (has_contains)         &&
          (has_count_for)        &&
          (has_has_entries_for)  &&
          (has_total_count)      &&
          (has_enabled_count)    &&
          (has_clear) );

    // optional feature detection

    // has_type_key_count
    //   constant: true if type_key_count() const -> size_t.
    static constexpr bool has_type_key_count =
        internal::has_table_type_key_count<clean_t<Table>>::value;

    // has_stats
    //   constant: true if get_stats() const is well-formed.
    static constexpr bool has_stats =
        internal::has_table_get_stats<clean_t<Table>>::value;

    // has_clear_for
    //   constant: true if clear_for(size_t) is well-formed.
    static constexpr bool has_clear_for =
        internal::has_table_clear_for<clean_t<Table>>::value;

    // has_merge
    //   constant: true if merge(const Table&) -> size_t.
    static constexpr bool has_merge =
        internal::has_table_merge<clean_t<Table>>::value;
};

#endif  // D_INTERNAL_EVENT_TRAIT_DETECTORS == 1


//==============================================================================
// 6.  CONCEPT CONSTRAINTS
//==============================================================================
// From C++20, where concepts compile, with D_CFG_EVENT_USE_CONCEPTS 1 and the
// traits of section 5.

#if ( (D_INTERNAL_EVENT_USE_CONCEPTS == 1) &&                                 \
      (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1) )

// 6.1    The table
//------------------------------------------------------------------------------
// 6.1.1
// is_event_table_type
//   concept: constrains types that satisfy the event table structural
// requirements for use as a handler storage backend.
template<typename Table>
concept is_event_table_type =
    event_table_traits<clean_t<Table>>::is_event_table;

// 6.1.2
// event_table_type
//   concept: readable spelling of is_event_table_type.
template<typename Type>
concept event_table_type =
    is_event_table_type<clean_t<Type>>;

// 6.1.3
// non_event_table_type
//   concept: constrains types that do not satisfy the structural event
// table protocol.
template<typename Type>
concept non_event_table_type =
    !event_table_type<Type>;

// 6.1.4
// clearable_event_table_type
//   concept: constrains event tables supporting clear().
template<typename Type>
concept clearable_event_table_type =
    ( (event_table_type<Type>) &&
      (event_table_traits<clean_t<Type>>::has_clear) );

// 6.2    Counts and queries
//------------------------------------------------------------------------------
// 6.2.1
// counting_event_table_type
//   concept: constrains event tables supporting the full required count
// and query interface.
template<typename Type>
concept counting_event_table_type =
    ( (event_table_type<Type>)                                  &&
      (event_table_traits<clean_t<Type>>::has_count_for)        &&
      (event_table_traits<clean_t<Type>>::has_has_entries_for)  &&
      (event_table_traits<clean_t<Type>>::has_total_count)      &&
      (event_table_traits<clean_t<Type>>::has_enabled_count) );

// 6.2.2
// type_key_counting_event_table_type
//   concept: constrains event tables exposing type_key_count().
template<typename Type>
concept type_key_counting_event_table_type =
    ( (event_table_type<Type>) &&
      (event_table_traits<clean_t<Type>>::has_type_key_count) );

// 6.3    Extended operations
//------------------------------------------------------------------------------
// 6.3.1
// stats_event_table_type
//   concept: constrains event tables exposing get_stats().
template<typename Type>
concept stats_event_table_type =
    ( (event_table_type<Type>) &&
      (event_table_traits<clean_t<Type>>::has_stats) );

// 6.3.2
// selectively_clearable_event_table_type
//   concept: constrains event tables supporting clear_for(type-key).
template<typename Type>
concept selectively_clearable_event_table_type =
    ( (event_table_type<Type>) &&
      (event_table_traits<clean_t<Type>>::has_clear_for) );

// 6.3.3
// mergeable_event_table_type
//   concept: constrains event tables supporting pointwise merge.
template<typename Type>
concept mergeable_event_table_type =
    ( (event_table_type<Type>) &&
      (event_table_traits<clean_t<Type>>::has_merge) );

// 6.3.4
// extended_event_table_type
//   concept: constrains event tables exposing all optional extension points
// currently tracked by event_table_traits.
template<typename Type>
concept extended_event_table_type =
    ( (event_table_type<Type>)                                 &&
      (event_table_traits<clean_t<Type>>::has_type_key_count)  &&
      (event_table_traits<clean_t<Type>>::has_stats)           &&
      (event_table_traits<clean_t<Type>>::has_clear_for)       &&
      (event_table_traits<clean_t<Type>>::has_merge) );

#endif  // D_INTERNAL_EVENT_USE_CONCEPTS && D_INTERNAL_EVENT_TRAIT_DETECTORS

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_TABLE_HPP
