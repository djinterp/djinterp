/*******************************************************************************
* djinterp [sync]                                         reclamation_common.hpp
*
* Deferred-reclamation engine shared by the sync module's safe-memory schemes.
*   hazard_pointer.hpp and rcu.hpp each maintained their OWN list of retired
* nodes - the same {pointer, deleter, tag} record, the same two-cursor
* compaction, the same retire overloads - differing only in the rule for
* deciding a node is safe to free. This header factors the list and the
* compaction out, leaving each scheme to supply just that rule as a predicate:
*
*   DReclaimList<T>          the retired-node store: retire(), reclaim_if(),
*                            force_reclaim(), pending(), and an optional scan
*                            threshold
*   DReclaimList<T>::DEntry  the {ptr, deleter, tag} record a predicate reads
*   DPublishedPtr<T>         an atomic single-writer, many-reader pointer whose
*                            publish() swaps in a new value and hands back
*                            the old one to retire
*
*   Like the two engines it replaces, DReclaimList does NOT free pending nodes
* in its destructor - it cannot know they are unreferenced. The owning
* container reclaims on teardown with force_reclaim(), exactly as
* DRcuProtected's destructor already does.
*   The header is empty below C++11, since it needs <atomic> and
* <functional>.
*
* HOW TO USE
* ----------
*   The two schemes map onto reclaim_if this way:
*
*   rcu     list.reclaim_if([&](const DEntry& e){ return e.tag < safe_epoch; });
*   hazard  list.reclaim_if([&](const DEntry& e){ return !hazarded(e.ptr);   });
*
* RCU stamps each node with the retire epoch; hazard leaves the tag 0 and
* tests the pointer against the active hazard records instead.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/reclamation_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RETIRED-NODE LIST
    ---------------------
    1.  Types
    2.  Retiring
    3.  Reclamation
    4.  Observers
    5.  The scan threshold
    6.  Implementation
2.  THE PUBLISHED POINTER
    ---------------------
*/

#ifndef DJINTERP_SYNC_RECLAMATION_COMMON_HPP
#define DJINTERP_SYNC_RECLAMATION_COMMON_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>      // std::atomic, std::memory_order
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "../djinterp.hpp"    // framework root
#include "./sync_common.hpp"  // DNoncopyable
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE RETIRED-NODE LIST
//==============================================================================

// the store of nodes awaiting reclamation. A writer that unlinks a node
// retire()s it here instead of freeing it, because a reader may still be
// looking at the node; later a scan frees every node the caller's predicate
// says is now unreferenced. Both the hazard-pointer domain and the RCU epoch
// reclaimer are this list plus a predicate.

// DReclaimList
//   class: nodes retired and awaiting reclamation, freed by a scan whose
// predicate the scheme supplies.
template<typename Type>
class DReclaimList : private DNoncopyable
{
public:
    // 1.1    Types
    //--------------------------------------------------------------------------
    // deleter_fn
    //   type: how a retired node is freed. Defaults to `delete`, but a
    // caller may supply a custom deleter (pooled storage, array delete).
    using deleter_fn = std::function<void(Type*)>;

    // DEntry
    //   struct: the retired-node record. `tag` is a scheme-defined stamp: RCU
    // puts the retire epoch here; hazard leaves it 0. Public so that a
    // reclaim_if predicate can read both the pointer and the tag.
    struct DEntry
    {
        Type*            ptr;
        deleter_fn       deleter;
        re_std::uint64_t tag;
    };

    /**
     * @brief Constructs an empty list, its scan threshold off.
     */
    DReclaimList() noexcept
        : m_scan_threshold(0)
    {}

    // 1.2    Retiring
    //--------------------------------------------------------------------------
    /**
     * @brief Records a node for deferred deletion with the default deleter.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr  the node; owned by the list from here on.
     * @param[in] _tag  the scheme's reclamation stamp; 0 when unused.
     */
    void retire(
        Type*            _ptr,
        re_std::uint64_t _tag = 0
    )
    {
        DEntry e;  // filled here, a field at a time

        e.ptr     = _ptr;
        e.deleter = default_deleter;
        e.tag     = _tag;

        m_entries.push_back(std::move(e));

        return;
    }

    /**
     * @brief Records a node for deferred deletion with a deleter of the
     *        caller's.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr      the node; owned by the list from here on.
     * @param[in] _deleter  how to free it; moved in.
     * @param[in] _tag      the scheme's reclamation stamp; 0 when unused.
     */
    void retire(
        Type*            _ptr,
        deleter_fn       _deleter,
        re_std::uint64_t _tag = 0
    )
    {
        DEntry e;  // filled here, a field at a time

        e.ptr     = _ptr;
        e.deleter = std::move(_deleter);
        e.tag     = _tag;

        m_entries.push_back(std::move(e));

        return;
    }

    // 1.3    Reclamation
    //--------------------------------------------------------------------------
    /**
     * @brief Frees every retired node a predicate says is safe, and compacts
     *        the rest, in order.
     *
     * @tparam SafePred  the predicate's type: callable as bool(const DEntry&).
     * @param[in] _safe  the predicate.
     * @return the number of nodes reclaimed.
     *
     * This is the entire scan: the caller's predicate is the only
     * scheme-specific part.
     */
    template<typename SafePred>
    std::size_t reclaim_if(
        SafePred _safe
    )
    {
        std::size_t reclaimed = 0;
        std::size_t wr        = 0;

        for (std::size_t rd = 0; rd < m_entries.size(); ++rd)
        {
            const DEntry& probe = m_entries[rd];

            if (_safe(probe))
            {
                m_entries[rd].deleter(m_entries[rd].ptr);
                ++reclaimed;
            }
            else
            {
                if (wr != rd)
                {
                    m_entries[wr] = std::move(m_entries[rd]);
                }

                ++wr;
            }
        }

        m_entries.resize(wr);

        return reclaimed;
    }

    /**
     * @brief Frees ALL retired nodes unconditionally and empties the list.
     *
     * @warning Safe only when no reader can still reach them: during teardown.
     *
     * @return the number of nodes reclaimed.
     */
    std::size_t force_reclaim()
    {
        const std::size_t count = m_entries.size();

        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            m_entries[i].deleter(m_entries[i].ptr);
        }

        m_entries.clear();

        return count;
    }

    // 1.4    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief The number of nodes awaiting reclamation.
     *
     * @return the count.
     */
    std::size_t pending() const noexcept
    {
        return m_entries.size();
    }

    // 1.5    The scan threshold
    //--------------------------------------------------------------------------
    /**
     * @brief Arms should_scan(): once pending() reaches a count, should_scan()
     *        is true.
     *
     * @param[in] _n  the count; 0, the default, disarms it.
     *
     * The list never scans on its own: this only tells the owner WHEN a scan is
     * worthwhile, since only the owner holds the predicate.
     */
    void set_scan_threshold(
        std::size_t _n
    ) noexcept
    {
        m_scan_threshold = _n;

        return;
    }

    /**
     * @brief Says whether a threshold is armed and the pending count has
     *        reached it.
     *
     * @return true when it has.
     */
    bool should_scan() const noexcept
    {
        return (m_scan_threshold != 0) &&
               (m_entries.size() >= m_scan_threshold);
    }

private:
    // 1.6    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief The plain `delete` the one-argument retire uses.
     *
     * @param[in,out] _ptr  the node; deleted.
     */
    static
    void default_deleter(
        Type* _ptr
    )
    {
        delete _ptr;

        return;
    }

    std::vector<DEntry> m_entries;
    std::size_t        m_scan_threshold;
};


//==============================================================================
// 2.  THE PUBLISHED POINTER
//==============================================================================

// a single-writer / many-reader atomic pointer. Readers load() with acquire
// ordering to see a fully-constructed value; the writer publish()es a new one
// with release ordering and gets the previous pointer back to retire(). This
// is the publish/retire half of the RCU and hazard-pointer containers, split
// out from the reclamation policy above; pair it with a DReclaimList.

// DPublishedPtr
//   class: an atomic single-writer, many-reader pointer that hands back the
// value it replaces.
template<typename Type>
class DPublishedPtr : private DNoncopyable
{
public:
    /**
     * @brief Constructs a null pointer.
     */
    DPublishedPtr() noexcept
        : m_ptr(nullptr)
    {}

    /**
     * @brief Constructs a pointer to an initial value.
     *
     * @param[in] _initial  the value, published as constructed.
     */
    explicit
    DPublishedPtr(
        Type* _initial
    ) noexcept
        : m_ptr(_initial)
    {}

    /**
     * @brief Installs a value WITHOUT handing back what was there: for
     *        INITIALIZATION ONLY.
     *
     * @warning It drops the previous pointer on the floor, which for a live
     *          container means leaking it (or worse, leaving it unretired while
     *          a reader still holds it). Anywhere a value is genuinely being
     *          REPLACED, use publish().
     *
     * @param[in] _initial  the value.
     * @param[in] _order    the ordering; release unless given.
     *
     * It is for a constructor that has to compute the pointee before it can
     * hand it over, and so cannot use the pointer constructor. Release ordering
     * matches publish()'s, so a reader that acquires the pointer sees a
     * fully-constructed pointee.
     */
    void store(
        Type*             _initial,
        std::memory_order _order = std::memory_order_release
    ) noexcept
    {
        m_ptr.store(_initial,
                    _order);

        return;
    }

    /**
     * @brief Reads the current pointer.
     *
     * @param[in] _order  the ordering; acquire unless given.
     * @return the pointer.
     *
     * Acquire ordering pairs with publish()'s release, so the pointee's
     * construction is visible to the reader.
     */
    Type* load(
        std::memory_order _order = std::memory_order_acquire
    ) const noexcept
    {
        return m_ptr.load(_order);
    }

    /**
     * @brief Installs a value and returns the one it replaced, for the caller
     *        to retire.
     *
     * @param[in] _next   the new value.
     * @param[in] _order  the ordering; acq_rel unless given.
     * @return the pointer it replaced.
     *
     * Release ordering ensures a reader that later acquires the new value sees
     * its fully-constructed state.
     */
    Type* publish(
        Type*             _next,
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_ptr.exchange(_next,
                              _order);
    }

    /**
     * @brief Installs a value only if the current pointer is still the one
     *        expected: a writer-side CAS for lock-free update loops.
     *
     * @param[in,out] _expected  the pointer expected; on failure, receives the
     *                           current one.
     * @param[in]     _next      the new value.
     * @param[in]     _success   the ordering on success; acq_rel unless given.
     * @param[in]     _failure   the ordering on failure; acquire unless given.
     * @return true when the swap happened.
     */
    bool compare_publish(
        Type*&            _expected,
        Type*             _next,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) noexcept
    {
        return m_ptr.compare_exchange_strong(
            _expected,
            _next,
            _success,
            _failure);
    }

private:
    std::atomic<Type*> m_ptr;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_RECLAMATION_COMMON_HPP
