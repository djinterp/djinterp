/*******************************************************************************
* djinterp [sync]                                             hazard_pointer.hpp
*
* Hazard pointer memory reclamation for lock-free data structures.
*   Provides the foundational building blocks for safe memory reclamation in
* lock-free containers. A hazard pointer "protects" a node pointer so that
* concurrent threads know not to reclaim it:
*
*   DHazardRecord        a single atomic slot for one protected pointer
*   DHazardDomain        a collection of records, and retired-node tracking
*   DScopedHazard        RAII protect and clear
*   DTypedHazardPtr<T>   a type-safe scoped hazard with re-read validation
*   DRetiredList<T>      nodes awaiting reclamation
*   DMultiHazardDomain   a domain with N slots per thread, for algorithms
*                        that protect several pointers (a lock-free list
*                        needs 2)
*   DScopedMultiHazard   RAII for a group of slots
*
*   The header is empty below C++11, since it needs <atomic>. From C++23,
* where the standard library has <hazard_pointer>, the names delegate to it.
*
* HOW TO USE
* ----------
*   A reader:
*
*   1. loads a shared pointer (the head of a list, say);
*   2. publishes it in a hazard record (protect);
*   3. loads the shared pointer again, to confirm it has not changed;
*   4. if it has not, dereferences it safely;
*   5. clears the record on scope exit.
*
*   A writer retires (logically deletes) nodes, then now and then scans every
* active hazard record. A retired node is reclaimed only when no record
* protects it.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/sync/hazard_pointer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STANDARD LIBRARY DELEGATION
    ---------------------------
2.  THE HAZARD RECORD
    -----------------
3.  THE HAZARD DOMAIN
    -----------------
    1.  Types
    2.  Construction
    3.  Records
    4.  Scanning
    5.  The retired count
    6.  Observers
4.  THE SCOPED HAZARD
    -----------------
5.  THE TYPED HAZARD POINTER
    ------------------------
6.  THE RETIRED LIST
    ----------------
    1.  Retiring and scanning
    2.  Observers
7.  THE MULTI-SLOT HAZARD DOMAIN
    ----------------------------
    1.  Types
    2.  Construction
    3.  Slot groups
    4.  Scanning
    5.  The retired count
    6.  Observers
8.  THE SCOPED MULTI-HAZARD
    -----------------------
*/

#ifndef DJINTERP_SYNC_HAZARD_POINTER_HPP
#define DJINTERP_SYNC_HAZARD_POINTER_HPP 1

// env.h first: the language checks below and the gates after them read
// its D_ENV_* results (it used to be a precondition, an #error if absent)
#include "../../env/env.h"  // D_ENV_LANG_*, D_ENV_CPP_FEATURE_*

#ifndef __cplusplus
    #error "hazard_pointer.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// D_HAS_STD_HAZARD_POINTER
//   feature: 1 where the standard library has <hazard_pointer> (C++23),
// which the names below then delegate to; a build may set it.
#if D_ENV_LANG_IS_CPP23_OR_HIGHER
    #if __has_include(<hazard_pointer>)
        // std
        #include <hazard_pointer>  // std::hazard_pointer
        #ifndef D_HAS_STD_HAZARD_POINTER
            #define D_HAS_STD_HAZARD_POINTER 1
        #endif  // D_HAS_STD_HAZARD_POINTER
    #else
        #ifndef D_HAS_STD_HAZARD_POINTER
            #define D_HAS_STD_HAZARD_POINTER 0
        #endif  // D_HAS_STD_HAZARD_POINTER
    #endif
#else
    #ifndef D_HAS_STD_HAZARD_POINTER
        #define D_HAS_STD_HAZARD_POINTER 0
    #endif  // D_HAS_STD_HAZARD_POINTER
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <new>      // std::nothrow, placement new
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "./concurrency_strategy_tags.hpp"  // DHazardStrategyTag
#include "./reclamation_common.hpp"         // DReclaimList, DEntry
#include "./sync_common.hpp"                // D_NONMOVABLE
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t

NS_DJINTERP


//==============================================================================
// 1.  STANDARD LIBRARY DELEGATION
//==============================================================================

#if D_HAS_STD_HAZARD_POINTER

    // delegate to <hazard_pointer>
    // DHazardPointerDomain
    //   type: the standard library's default hazard-pointer domain.
    using DHazardPointerDomain =
        std::hazard_pointer_default_domain;

    // DHazardPointer
    //   type: the standard library's hazard pointer.
    template<typename Type>
    using DHazardPointer = std::hazard_pointer<Type>;

#else


//==============================================================================
// 2.  THE HAZARD RECORD
//==============================================================================

// a single hazard pointer slot. Each active thread
// claims one record from the domain and stores the
// pointer it needs to protect.
//
// The record is marked active/inactive via an atomic
// flag. The protected pointer is read by the scanning
// routine to determine whether a retired node is safe
// to reclaim.

// DHazardRecord
//   struct: one hazard pointer slot: the pointer it protects, and whether a
// thread holds it.
struct DHazardRecord
{
    std::atomic<void*> protected_ptr;
    std::atomic<bool>  active;

    /**
     * @brief Constructs a free record, protecting nothing.
     */
    DHazardRecord() noexcept
        : protected_ptr(nullptr),
          active(false)
    {}
};


//==============================================================================
// 3.  THE HAZARD DOMAIN
//==============================================================================

// a collection of hazard records and retired-node tracking.
// One domain per instance (or shared across
// instances of the same type).
//
// The record array is allocated once at construction.
// The fast path (acquire / protect / clear / release)
// is allocation-free.

// DHazardDomain
//   class: hazard records and the count of nodes retired against them.
class DHazardDomain
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DHazardDomain)

    // 3.1    Types
    //--------------------------------------------------------------------------
    // hazard_domain_type
    //   alias: self-marker so that
    // `has_hazard_domain_type<DHazardDomain>`
    // reports true. Containers built on DHazardDomain
    // typically forward this alias to identify themselves
    // as hazard-pointer-strategy.
    using hazard_domain_type = DHazardDomain;

    // concurrency_strategy_tag
    //   alias: declares this type as hazard-pointer
    // strategy. Read by concurrency_strategy_traits.hpp
    // tag-alias fast path.
    using concurrency_strategy_tag = DHazardStrategyTag;

    // 3.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a domain with a record for each of a number of threads.
     *
     * @warning Allocates the records, with `new (std::nothrow)`; where that
     *          fails, the domain has none and acquire() always fails.
     *
     * @param[in] _max_threads  the most threads that may hold a record at once;
     *                          64 unless given.
     *
     * The number is fixed here, so the fast path (acquire, protect, clear,
     * release) never allocates.
     */
    explicit
    DHazardDomain(
        std::size_t _max_threads = 64
    ) noexcept
        : m_records(nullptr),
          m_capacity(_max_threads),
          m_retired_count(0)
    {
        m_records = new (std::nothrow)
            DHazardRecord[_max_threads];
    }

    /**
     * @brief Frees the records.
     */
    ~DHazardDomain()
    {
        delete[] m_records;
    }

    // 3.3    Records
    //--------------------------------------------------------------------------
    /**
     * @brief Claims a hazard record for the calling thread.
     *
     * @return the record, or `NULL` when every record is in use.
     */
    DHazardRecord* acquire() noexcept
    {
        if (!m_records)
        {
            return nullptr;
        }

        for (std::size_t i = 0;
             i < m_capacity; ++i)
        {
            bool expected = false;

            if (m_records[i].active
                    .compare_exchange_strong(
                        expected,
                        true,
                        std::memory_order_acq_rel))
            {
                return &m_records[i];
            }
        }

        return nullptr;
    }

    /**
     * @brief Returns a hazard record to the pool.
     *
     * @param[in,out] _rec  the record; cleared and freed.
     */
    void release(
        DHazardRecord* _rec
    ) noexcept
    {
        if (_rec)
        {
            _rec->protected_ptr.store(
                nullptr,
                std::memory_order_release);

            _rec->active.store(
                false,
                std::memory_order_release);
        }

        return;
    }

    // 3.4    Scanning
    //--------------------------------------------------------------------------
    /**
     * @brief Says whether any active hazard record protects a pointer.
     *
     * @param[in] _ptr  the pointer.
     * @return true when one does.
     */
    bool is_protected(
        void* _ptr
    ) const noexcept
    {
        if ( (!m_records) ||
             (!_ptr) )
        {
            return false;
        }

        for (std::size_t i = 0;
             i < m_capacity; ++i)
        {
            if ( m_records[i].active.load(
                     std::memory_order_acquire) &&
                 m_records[i].protected_ptr.load(
                     std::memory_order_acquire) ==
                         _ptr )
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Gathers every pointer protected now.
     *
     * @warning Allocates.
     *
     * @param[out] _out  receives the pointers, appended.
     *
     * Bulk scans use it to check many retired nodes at once, which costs less
     * than asking is_protected() for each.
     */
    void collect_protected(
        std::vector<void*>& _out
    ) const
    {
        _out.clear();

        if (!m_records)
        {
            return;
        }

        for (std::size_t i = 0;
             i < m_capacity; ++i)
        {
            if (m_records[i].active.load(
                    std::memory_order_acquire))
            {
                void* p =
                    m_records[i].protected_ptr.load(
                        std::memory_order_acquire);

                if (p)
                {
                    _out.push_back(p);
                }
            }
        }

        return;
    }

    // 3.5    The retired count
    //--------------------------------------------------------------------------
    /**
     * @brief The number of nodes retired against the domain and not yet
     *        reclaimed.
     *
     * @return the count.
     */
    std::size_t retired_count() const noexcept
    {
        return m_retired_count.load(
            std::memory_order_relaxed);
    }

    /**
     * @brief Counts one more retired node.
     */
    void increment_retired() noexcept
    {
        m_retired_count.fetch_add(
            1,
            std::memory_order_relaxed);

        return;
    }

    /**
     * @brief Counts reclaimed nodes off.
     *
     * @param[in] _n  how many; 1 unless given.
     */
    void decrement_retired(
        std::size_t _n = 1
    ) noexcept
    {
        m_retired_count.fetch_sub(
            _n,
            std::memory_order_relaxed);

        return;
    }

    // 3.6    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief The number of records.
     *
     * @return the count.
     */
    std::size_t capacity() const noexcept
    {
        return m_capacity;
    }

    /**
     * @brief Says whether a scan is due: the retired count is past twice the
     *        records.
     *
     * @return true when it is.
     */
    bool should_scan() const noexcept
    {
        return (m_retired_count.load(
            std::memory_order_relaxed) >=
                (m_capacity * 2));
    }

private:
    DHazardRecord*         m_records;
    std::size_t            m_capacity;
    std::atomic<std::size_t> m_retired_count;
};


//==============================================================================
// 4.  THE SCOPED HAZARD
//==============================================================================

// an RAII hazard pointer protector. Acquires a record from
// the domain on construction, releases on destruction.
//
// Usage:
//   DScopedHazard guard(domain);
//   Node* node = head.load();
//   guard.protect(node);
//   if (head.load() == node) {
//       // node is safe to dereference
//   }

// DScopedHazard
//   class: holds a hazard record for its lifetime.
class DScopedHazard
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DScopedHazard)

    /**
     * @brief Acquires a record from a domain.
     *
     * @param[in,out] _domain  the domain; it must outlive the guard.
     */
    explicit
    DScopedHazard(
        DHazardDomain& _domain
    ) noexcept
        : m_domain(_domain),
          m_record(_domain.acquire())
    {}

    /**
     * @brief Clears the record and returns it to the domain.
     */
    ~DScopedHazard()
    {
        if (m_record)
        {
            m_domain.release(m_record);
        }
    }

    /**
     * @brief Marks a pointer as protected.
     *
     * @warning It must be followed by a re-read of the pointer's source, to
     *          confirm it has not changed: the hazard pointer protocol.
     *
     * @param[in] _ptr  the pointer.
     */
    void protect(
        void* _ptr
    ) noexcept
    {
        if (m_record)
        {
            m_record->protected_ptr.store(
                _ptr,
                std::memory_order_release);
        }

        return;
    }

    /**
     * @brief Removes the protection.
     */
    void clear() noexcept
    {
        if (m_record)
        {
            m_record->protected_ptr.store(
                nullptr,
                std::memory_order_release);
        }

        return;
    }

    /**
     * @brief Says whether a hazard record was acquired.
     *
     * @return true when it was.
     */
    bool valid() const noexcept
    {
        return (m_record != nullptr);
    }

private:
    DHazardDomain& m_domain;
    DHazardRecord* m_record;
};


//==============================================================================
// 5.  THE TYPED HAZARD POINTER
//==============================================================================

// a type-safe scoped hazard with built-in re-read
// validation. Encapsulates the protect-then-verify
// loop that every hazard pointer user must perform.
//
// Usage:
//   DTypedHazardPtr<Node> hp(domain);
//   Node* safe = hp.protect_and_validate(head);
//   if (safe) {
//       // safe to dereference 'safe'
//   }

// DTypedHazardPtr
//   class: a type-safe scoped hazard that re-reads its source to validate.
template<typename Type>
class DTypedHazardPtr
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DTypedHazardPtr)

    /**
     * @brief Acquires a record from a domain.
     *
     * @param[in,out] _domain  the domain; it must outlive the guard.
     */
    explicit
    DTypedHazardPtr(
        DHazardDomain& _domain
    ) noexcept
        : m_guard(_domain)
    {}

    /**
     * @brief Loads a pointer from its source, protects it, and re-reads the
     *        source to confirm it has not changed, a number of times at most.
     *
     * @param[in] _source       the source.
     * @param[in] _max_retries  the most tries; 4 unless given.
     * @return the protected pointer, or `NULL` when validation failed every
     *         time.
     */
    Type* protect_and_validate(
        const std::atomic<Type*>& _source,
        unsigned                  _max_retries = 4
    ) noexcept
    {
        for (unsigned i = 0;
             i < _max_retries; ++i)
        {
            Type* ptr = _source.load(std::memory_order_acquire);

            m_guard.protect(
                static_cast<void*>(ptr));

            // re-read and validate
            Type* reread = _source.load(std::memory_order_acquire);

            if (reread == ptr)
            {
                return ptr;
            }
        }

        // validation failed after all retries
        m_guard.clear();

        return nullptr;
    }

    /**
     * @brief Protects a known pointer; validating it is the caller's.
     *
     * @param[in] _ptr  the pointer.
     */
    void protect(
        Type* _ptr
    ) noexcept
    {
        m_guard.protect(
            static_cast<void*>(_ptr));

        return;
    }

    /**
     * @brief Removes the protection.
     */
    void clear() noexcept
    {
        m_guard.clear();

        return;
    }

    /**
     * @brief Says whether the underlying record was acquired.
     *
     * @return true when it was.
     */
    bool valid() const noexcept
    {
        return m_guard.valid();
    }

private:
    DScopedHazard m_guard;
};


//==============================================================================
// 6.  THE RETIRED LIST
//==============================================================================

// a per-thread list of nodes awaiting reclamation. Each
// entry records the node pointer, the deleter function,
// and optionally the epoch at which it was retired.
//
// The scan routine checks all entries against the
// domain's active hazard records and reclaims those
// that are no longer protected.
//
//   The storage and the reclamation sweep now come from
// DReclaimList<Type> (./reclamation_common.hpp) - the
// shared engine that rcu.hpp also rides. The two schemes
// only ever differed in the RULE for calling a node safe,
// so this class contributes exactly that rule and keeps
// the hazard vocabulary: scan() against a domain's active
// records, and scan_by_epoch() for the epoch variant.
//
//   TWO NOTES ON THE REBASE:
//     - entry is now an alias of DReclaimList's record.
//       Its epoch field is spelled `tag` there, since the
//       engine is scheme-neutral; retire()'s parameter is
//       still named _epoch, and scan_by_epoch() reads the
//       same value. Nothing else in this header touched
//       the field by name.
//     - the list is now MOVE-ONLY, where before it was
//       implicitly copyable. That is deliberate: two
//       copies would each own the same raw pointers and
//       both would run the deleters, so a copy was always
//       a latent double-free. Moving still works, so a
//       list may be relocated or returned.

// DRetiredList
//   class: nodes retired and awaiting reclamation, scanned against a hazard
// domain or an epoch.
template<typename Type>
class DRetiredList
{
public:
    // deleter_fn / entry
    //   aliases: taken from the shared engine, so a
    // caller can name them through either type.
    using deleter_fn =
        typename DReclaimList<Type>::deleter_fn;

    using entry =
        typename DReclaimList<Type>::DEntry;

    DRetiredList() = default;

    // 6.1    Retiring and scanning
    //--------------------------------------------------------------------------
    /**
     * @brief Adds a node to the list, to be deleted when it is safe.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr    the node; owned by the list from here on.
     * @param[in] _epoch  the retire epoch, for scan_by_epoch(); 0 unless given.
     */
    void retire(
        Type*            _ptr,
        re_std::uint64_t _epoch = 0
    )
    {
        m_entries.retire(_ptr,
                         _epoch);

        return;
    }

    /**
     * @brief Adds a node to the list with a deleter of the caller's.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr      the node; owned by the list from here on.
     * @param[in] _deleter  how to free it.
     * @param[in] _epoch    the retire epoch, for scan_by_epoch(); 0 unless
     *                      given.
     */
    void retire(
        Type*            _ptr,
        deleter_fn       _deleter,
        re_std::uint64_t _epoch = 0
    )
    {
        m_entries.retire(
            _ptr,
            std::move(_deleter),
            _epoch);

        return;
    }

    /**
     * @brief Reclaims every node no active hazard record in a domain protects.
     *
     * @warning Allocates, to gather the protected pointers.
     *
     * @param[in] _domain  the domain.
     * @return the number of nodes reclaimed.
     */
    std::size_t scan(
        const DHazardDomain& _domain
    )
    {
        std::vector<void*> protected_ptrs;
        _domain.collect_protected(protected_ptrs);

        return m_entries.reclaim_if(
            [&protected_ptrs](const entry& _e)
            {
                void* raw = static_cast<void*>(_e.ptr);

                for (std::size_t j = 0;
                     j < protected_ptrs.size(); ++j)
                {
                    if (protected_ptrs[j] == raw)
                    {
                        return false;
                    }
                }

                return true;
            });
    }

    /**
     * @brief Reclaims every node retired before an epoch, whatever the hazard
     *        records say.
     *
     * @param[in] _safe_epoch  the epoch.
     * @return the number of nodes reclaimed.
     *
     * It is for use with epoch-based reclamation.
     */
    std::size_t scan_by_epoch(
        re_std::uint64_t _safe_epoch
    )
    {
        return m_entries.reclaim_if(
            [_safe_epoch](const entry& _e)
            {
                return (_e.tag < _safe_epoch);
            });
    }

    // 6.2    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Gives how many retired nodes wait to be reclaimed.
     *
     * @return the count.
     */
    std::size_t pending() const noexcept
    {
        return m_entries.pending();
    }

    /**
     * @brief Says whether no retired node waits.
     *
     * @return `true` when pending() is 0.
     */
    bool empty() const noexcept
    {
        return (m_entries.pending() == 0);
    }

    /**
     * @brief Reclaims every retired node at once, hazard or not.
     *
     * @warning Only safe when no reader can still reach any of them: a
     *          quiescent point, or the end of the structure's life.
     */
    void clear()
    {
        m_entries.force_reclaim();

        return;
    }

private:
    DReclaimList<Type> m_entries;
};


//==============================================================================
// 7.  THE MULTI-SLOT HAZARD DOMAIN
//==============================================================================

// a variant of DHazardDomain where each thread can protect
// up to SlotsPerThread pointers simultaneously.
// Required for algorithms like lock-free linked lists
// where a thread must protect both the current and next
// node pointers during traversal.

// DMultiHazardDomain
//   class: a hazard domain in which each thread holds a group of SlotsPerThread
// records.
template<std::size_t SlotsPerThread = 2>
class DMultiHazardDomain
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DMultiHazardDomain)

    // 7.1    Types
    //--------------------------------------------------------------------------
    // hazard_domain_type
    //   alias: self-marker so that
    // `has_hazard_domain_type<DMultiHazardDomain<N>>`
    // reports true.
    using hazard_domain_type = DMultiHazardDomain;

    // concurrency_strategy_tag
    //   alias: declares this type as hazard-pointer
    // strategy. Read by concurrency_strategy_traits.hpp
    // tag-alias fast path.
    using concurrency_strategy_tag = DHazardStrategyTag;

    static constexpr std::size_t slots_per_thread =
        SlotsPerThread;

    // 7.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a domain with a group of records for each of a number
     *        of threads.
     *
     * @warning Allocates the records, with `new (std::nothrow)`; where that
     *          fails, the domain has none and acquire_slot_group() always
     *          fails.
     *
     * @param[in] _max_threads  the most threads that may hold a group at once;
     *                          64 unless given.
     */
    explicit
    DMultiHazardDomain(
        std::size_t _max_threads = 64
    ) noexcept
        : m_records(nullptr),
          m_capacity(_max_threads),
          m_total_slots(
              _max_threads * SlotsPerThread),
          m_retired_count(0)
    {
        m_records = new (std::nothrow)
            DHazardRecord[m_total_slots];
    }

    /**
     * @brief Frees the records.
     */
    ~DMultiHazardDomain()
    {
        delete[] m_records;
    }

    // 7.3    Slot groups
    //--------------------------------------------------------------------------
    /**
     * @brief Claims SlotsPerThread consecutive records.
     *
     * @return the group's first record, or `NULL` when every group is in use.
     *
     * The caller can then index [0, SlotsPerThread) from the record returned.
     */
    DHazardRecord* acquire_slot_group() noexcept
    {
        if (!m_records)
        {
            return nullptr;
        }

        for (std::size_t g = 0;
             g < m_capacity; ++g)
        {
            std::size_t base = g * SlotsPerThread;

            // try to claim the first slot in the group
            bool expected = false;

            if (m_records[base].active
                    .compare_exchange_strong(
                        expected,
                        true,
                        std::memory_order_acq_rel))
            {
                // mark remaining slots active
                for (std::size_t s = 1;
                     s < SlotsPerThread; ++s)
                {
                    m_records[base + s].active.store(
                        true,
                        std::memory_order_release);
                }

                return &m_records[base];
            }
        }

        return nullptr;
    }

    /**
     * @brief Returns a group of records to the pool.
     *
     * @param[in,out] _group  the group's first record; its records are cleared
     *                        and freed.
     */
    void release_slot_group(
        DHazardRecord* _group
    ) noexcept
    {
        if (!_group)
        {
            return;
        }

        for (std::size_t s = 0;
             s < SlotsPerThread; ++s)
        {
            _group[s].protected_ptr.store(
                nullptr,
                std::memory_order_release);

            _group[s].active.store(
                false,
                std::memory_order_release);
        }

        return;
    }

    // 7.4    Scanning
    //--------------------------------------------------------------------------
    /**
     * @brief Says whether any active slot, in any group, protects a pointer.
     *
     * @param[in] _ptr  the pointer.
     * @return true when one does.
     */
    bool is_protected(
        void* _ptr
    ) const noexcept
    {
        if ( (!m_records) ||
             (!_ptr) )
        {
            return false;
        }

        for (std::size_t i = 0;
             i < m_total_slots; ++i)
        {
            if ( m_records[i].active.load(
                     std::memory_order_acquire) &&
                 m_records[i].protected_ptr.load(
                     std::memory_order_acquire) ==
                         _ptr )
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Gathers every pointer protected now.
     *
     * @warning Allocates.
     *
     * @param[out] _out  receives the pointers, appended.
     */
    void collect_protected(
        std::vector<void*>& _out
    ) const
    {
        _out.clear();

        if (!m_records)
        {
            return;
        }

        for (std::size_t i = 0;
             i < m_total_slots; ++i)
        {
            if (m_records[i].active.load(
                    std::memory_order_acquire))
            {
                void* p =
                    m_records[i].protected_ptr.load(
                        std::memory_order_acquire);

                if (p)
                {
                    _out.push_back(p);
                }
            }
        }

        return;
    }

    // 7.5    The retired count
    //--------------------------------------------------------------------------
    /**
     * @brief The number of nodes retired against the domain and not yet
     *        reclaimed.
     *
     * @return the count.
     */
    std::size_t retired_count() const noexcept
    {
        return m_retired_count.load(
            std::memory_order_relaxed);
    }

    /**
     * @brief Counts one more retired node.
     */
    void increment_retired() noexcept
    {
        m_retired_count.fetch_add(
            1,
            std::memory_order_relaxed);

        return;
    }

    /**
     * @brief Counts reclaimed nodes off.
     *
     * @param[in] _n  how many; 1 unless given.
     */
    void decrement_retired(
        std::size_t _n = 1
    ) noexcept
    {
        m_retired_count.fetch_sub(
            _n,
            std::memory_order_relaxed);

        return;
    }

    // 7.6    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Gives how many threads the domain holds records for.
     *
     * @return the count.
     */
    std::size_t capacity() const noexcept
    {
        return m_capacity;
    }

    /**
     * @brief Gives how many hazard slots the domain holds: SlotsPerThread for
     *        each thread.
     *
     * @return the count.
     */
    std::size_t total_slots() const noexcept
    {
        return m_total_slots;
    }

    /**
     * @brief Says whether a scan is due: the retired count has reached twice
     *        the slots.
     *
     * @return `true` when one is due.
     */
    bool should_scan() const noexcept
    {
        return (m_retired_count.load(
            std::memory_order_relaxed) >=
                (m_total_slots * 2));
    }

private:
    DHazardRecord*           m_records;
    std::size_t              m_capacity;
    std::size_t              m_total_slots;
    std::atomic<std::size_t> m_retired_count;
};


//==============================================================================
// 8.  THE SCOPED MULTI-HAZARD
//==============================================================================

// an RAII guard for a multi-slot hazard group.

// DScopedMultiHazard
//   class: holds a group of hazard records for its lifetime.
template<std::size_t SlotsPerThread>
class DScopedMultiHazard
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DScopedMultiHazard)

    using domain_type =
        DMultiHazardDomain<SlotsPerThread>;

    /**
     * @brief Acquires a group of records from a domain.
     *
     * @param[in,out] _domain  the domain; it must outlive the guard.
     */
    explicit
    DScopedMultiHazard(
        domain_type& _domain
    ) noexcept
        : m_domain(_domain),
          m_group(_domain.acquire_slot_group())
    {}

    /**
     * @brief Clears the group and returns it to the domain.
     */
    ~DScopedMultiHazard()
    {
        if (m_group)
        {
            m_domain.release_slot_group(m_group);
        }
    }

    /**
     * @brief Marks a pointer as protected in one slot of the group.
     *
     * @param[in] _slot  the slot, below SlotsPerThread.
     * @param[in] _ptr   the pointer.
     */
    void protect(
        std::size_t _slot,
        void*       _ptr
    ) noexcept
    {
        if ( (m_group) &&
             (_slot < SlotsPerThread) )
        {
            m_group[_slot].protected_ptr.store(
                _ptr,
                std::memory_order_release);
        }

        return;
    }

    /**
     * @brief Removes the protection from one slot of the group.
     *
     * @param[in] _slot  the slot, below SlotsPerThread.
     */
    void clear(
        std::size_t _slot
    ) noexcept
    {
        if ( (m_group) &&
             (_slot < SlotsPerThread) )
        {
            m_group[_slot].protected_ptr.store(
                nullptr,
                std::memory_order_release);
        }

        return;
    }

    /**
     * @brief Removes the protection from every slot of the group.
     */
    void clear_all() noexcept
    {
        if (m_group)
        {
            for (std::size_t s = 0;
                 s < SlotsPerThread; ++s)
            {
                m_group[s].protected_ptr.store(
                    nullptr,
                    std::memory_order_release);
            }
        }

        return;
    }

    /**
     * @brief Says whether a group was acquired.
     *
     * @return true when it was.
     */
    bool valid() const noexcept
    {
        return (m_group != nullptr);
    }

private:
    domain_type&   m_domain;
    DHazardRecord* m_group;
};

#endif  // D_HAS_STD_HAZARD_POINTER

NS_END  // djinterp

#endif  // C++11


#endif  // DJINTERP_SYNC_HAZARD_POINTER_HPP
