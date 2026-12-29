/*******************************************************************************
* djinterp [sync]                                                        rcu.hpp
*
* Read-Copy-Update (RCU) and epoch-based reclamation primitives.
*   Building blocks for lock-free containers that use read-side critical
* sections and deferred memory reclamation:
*
*   DEpochCounter           the global epoch (advance and current)
*   DEpochGuard             an RAII reader's critical section
*   DEpochRegistry          the readers' slots, one per reading thread, in
*                           chunks that grow, with an overflow count, for
*                           finding the epochs safe to reclaim
*   DDeferredReclaimer<T>   DEpochCounter, DEpochRegistry and DReclaimList in
*                           one reclamation engine
*   DRcuProtected<T>        a whole RCU-protected value: an atomic data
*                           pointer and the engine, with read_lock(), read(),
*                           update() and modify()
*
*   Any number of threads read at once. Each holds a slot of its own in the
* value's registry, from its first read until it exits, and its reads nest.
* The registry grows by chunks (cfg_rcu.h sets the first), and a thread that
* can get no slot because memory has run out reads under the registry's
* overflow count, so read_lock() never fails and never waits.
*   The header is empty below C++11, since it needs <atomic>. From C++11
* read_lock() returns a guard that moves; from C++23, where the standard
* library has <rcu>, DRcuDomain names its domain.
*
* HOW TO USE
* ----------
*   Readers enter a critical section (recording the current epoch), read the
* shared data freely, and exit; there are no locks, and no atomics on the
* fast path beyond the epoch's load and store. Writers copy the shared data,
* modify the copy, swap the pointer atomically, advance the epoch, and retire
* the old copy, which is reclaimed only after every reader from the epoch
* before has exited.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_rcu.h: the slots in a registry's first chunk (D_CFG_RCU_FIRST_CHUNK); a
* constructor's argument overrides it for one object.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/sync/rcu.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STANDARD LIBRARY DELEGATION
    ---------------------------
2.  THE EPOCH COUNTER
    -----------------
3.  THE EPOCH GUARD
    ---------------
4.  THE EPOCH REGISTRY
    ------------------
    1.  Thread slots
    2.  The registry
    3.  Reading
    4.  Overflow
    5.  Explicit slots
    6.  Observers
    7.  The chunks and the shared state
    8.  The registry's members
5.  THE DEFERRED RECLAIMER
    ----------------------
    1.  Readers
    2.  Writers
    3.  Observers
6.  THE RCU-PROTECTED VALUE
    -----------------------
    1.  Types
    2.  The read guard
    3.  Construction
    4.  Reading
    5.  Writing
    6.  Observers
*/

#ifndef DJINTERP_SYNC_RCU_HPP
#define DJINTERP_SYNC_RCU_HPP 1

// env.h first: the language checks below and the gates after them read
// its D_ENV_* results (it used to be a precondition, an #error if absent)
#include "../../env/env.h"  // D_ENV_LANG_*, D_ENV_CPP_FEATURE_*

#ifndef __cplusplus
    #error "rcu.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// D_HAS_STD_RCU
//   feature: 1 where the standard library has <rcu> (C++23); a build may
// set it.
#if D_ENV_LANG_IS_CPP23_OR_HIGHER
    #if __has_include(<rcu>)
        // std
        #include <rcu>  // std::rcu_retire
        #ifndef D_HAS_STD_RCU
            #define D_HAS_STD_RCU 1
        #endif  // D_HAS_STD_RCU
    #else
        #ifndef D_HAS_STD_RCU
            #define D_HAS_STD_RCU 0
        #endif  // D_HAS_STD_RCU
    #endif
#else
    #ifndef D_HAS_STD_RCU
        #define D_HAS_STD_RCU 0
    #endif  // D_HAS_STD_RCU
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <new>      // std::nothrow, placement new
#include <utility>  // std::move, std::forward
// djinterp
#include "./atomic.hpp"                     // DAtomicVersion
#include "./concurrency_strategy_tags.hpp"  // DRcuStrategyTag
#include "./sync_common.hpp"                // D_NONMOVABLE
#include "./reclamation_common.hpp"         // DReclaimList, DEntry
#include "../../config/cpp/sync/cfg_rcu.h"  // D_CFG_RCU_FIRST_CHUNK
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t

NS_DJINTERP


//==============================================================================
// 1.  STANDARD LIBRARY DELEGATION
//==============================================================================

#if D_HAS_STD_RCU

    // DRcuDomain
    //   type: the standard library's default RCU domain.
    using DRcuDomain = std::rcu_default_domain;

    /**
     * @brief Retires a node to the standard library's default RCU domain.
     *
     * @tparam Type  the node's type.
     * @param[in] _ptr  the node; deleted when no reader can hold it.
     */
    template<typename Type>
    void
    rcu_retire(
        Type* _ptr
    )
    {
        std::rcu_retire(_ptr);

        return;
    }

#endif  // D_HAS_STD_RCU


//==============================================================================
// 2.  THE EPOCH COUNTER
//==============================================================================

// a global epoch tracker. Writers call advance() to move
// to a new epoch after completing a modification.
// Readers snapshot the current epoch to mark the start
// of their critical section.
//
//   The counter itself is DAtomicVersion (./atomic.hpp):
// a monotonic atomic uint64 whose bump() returns the
// PREVIOUS value, which is exactly advance()'s contract.
// This class keeps the epoch vocabulary - current(),
// advance(), and the `inactive` sentinel, none of which
// belong on a general-purpose version stamp - and lets
// DAtomicVersion carry the atomic plumbing that was
// otherwise spelled out twice in the module.
//
//   DNonmovable (./sync_common.hpp) states the ownership
// contract that was previously hand-written as a pair of
// deleted copy operations. It is stricter on purpose:
// the registry hands out references INTO the counter, so
// relocating one would strand them.  (The DAtomicVersion
// member is itself immovable, so the traits are unchanged
// either way - the base makes the intent explicit rather
// than leaving it as a side effect.)

// DEpochCounter
//   class: the global epoch: writers advance it, readers record it.
class DEpochCounter
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DEpochCounter)

    // sentinel: a thread not in a critical section
    // stores this value in its local epoch slot.
    static constexpr re_std::uint64_t inactive =
        UINT64_MAX;

    /**
     * @brief Constructs the counter at epoch 0.
     */
    DEpochCounter() noexcept
        : m_global_epoch(0)
    {}

    /**
     * @brief The current global epoch.
     *
     * @return the epoch.
     *
     * Sequentially consistent, as advance() is: a reader's epoch, its slot's
     * store and its load of the data take one order with a writer's publish,
     * advance and scan, which is what makes a retired value's tag no earlier
     * than any reader holding it.
     */
    re_std::uint64_t current() const noexcept
    {
        return m_global_epoch.load(
            std::memory_order_seq_cst);
    }

    /**
     * @brief Moves to the next epoch; writers call it after a modification.
     *
     * @return the epoch before.
     */
    re_std::uint64_t advance() noexcept
    {
        return m_global_epoch.bump(std::memory_order_seq_cst);
    }

private:
    DAtomicVersion m_global_epoch;
};


//==============================================================================
// 3.  THE EPOCH GUARD
//==============================================================================

// an RAII critical section marker for epoch-based
// reclamation. The reader records the current epoch
// on construction and resets to inactive on destruction.
//
// The local epoch slot is passed by reference so that
// the registry can inspect it to determine whether any
// readers are still in an old epoch.

// DEpochGuard
//   class: holds a reader's critical section open for its lifetime.
class DEpochGuard
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DEpochGuard)

    /**
     * @brief Records the current epoch in a reader's slot.
     *
     * @param[in]     _counter      the counter.
     * @param[in,out] _local_epoch  the reader's slot; it must outlive the
     *                              guard.
     */
    explicit
    DEpochGuard(
        const DEpochCounter&           _counter,
        std::atomic<re_std::uint64_t>& _local_epoch
    ) noexcept
        : m_local(_local_epoch)
    {
        m_local.store(
            _counter.current(),
            std::memory_order_release);
    }

    /**
     * @brief Marks the reader's slot inactive.
     */
    ~DEpochGuard()
    {
        m_local.store(
            DEpochCounter::inactive,
            std::memory_order_release);
    }

private:
    std::atomic<re_std::uint64_t>& m_local;
};


//==============================================================================
// 4.  THE EPOCH REGISTRY
//==============================================================================

// it tracks each reading thread's local epoch. A thread
// that reads holds a slot, in which it records the
// epoch its outermost read began in, and its nesting.
// The writer scans every slot for the minimum active
// epoch: any retired node from an epoch strictly less
// than this minimum is safe to reclaim.
//
//   ONE SLOT PER THREAD. thread_slot() claims the
// calling thread's slot on its first read, keeps it in
// a thread-local list, and releases it when the thread
// exits, so another thread can take it. A slot's depth
// counts the thread's nested reads: only the outermost
// read records an epoch, and only its end clears it.
//
//   GROWTH. Slots come in chunks. When all are taken,
// a new chunk twice the size of the last is linked in
// with one atomic step, so claiming a slot never waits.
// The first chunk's size is the constructor's argument,
// D_CFG_RCU_FIRST_CHUNK by default (cfg_rcu.h).
//
//   OVERFLOW. If memory runs out, so that no chunk can
// be added, a thread with no slot reads under the
// registry's overflow count instead: the count, and the
// epoch read just before it last rose from zero, hold
// back what was retired since, until the count is zero
// again. A read never fails and never waits; the thread
// tries for a slot again on its next read.
//
//   LIFETIME. The chunks live in a shared state that
// the registry and each thread holding a slot in it
// count, so a thread that exits after the registry is
// destroyed still releases its slot into live memory.
//
// Every operation is noexcept: memory comes from
// new (std::nothrow), and running out of it is the
// overflow case, not an error.

// 4.1    Thread slots
//------------------------------------------------------------------------------
namespace internal
{

    // forward declarations
    struct DRcuRegistryState;  // defined in 4.7

    /**
     * @brief Releases a thread's slot in a registry's state, and drops the
     *        thread's count on the state.
     *
     * @param[in,out] _state  the state; freed with its last count.
     * @param[in,out] _slot   the slot.
     */
    inline
    void
    rcu_release_thread_slot(
        DRcuRegistryState* _state,
        void*              _slot
    ) noexcept;

    /**
     * @brief Says whether a state's registry still exists.
     *
     * @param[in] _state  the state.
     * @return true while it does.
     */
    inline
    bool
    rcu_state_is_alive(
        const DRcuRegistryState* _state
    ) noexcept;

    // DRcuThreadSlots
    //   class: the calling thread's slots, one per
    // registry it has read from; released at thread exit.
    class DRcuThreadSlots
    {
    public:
        /**
         * @brief Constructs an empty list, in its inline room.
         */
        DRcuThreadSlots() noexcept
            : m_entries(m_inline),
              m_count(0),
              m_capacity(sizeof(m_inline) / sizeof(m_inline[0]))
        {}

        DRcuThreadSlots(
            const DRcuThreadSlots& _other
        ) = delete;
        DRcuThreadSlots& operator=(
            const DRcuThreadSlots& _other
        ) = delete;

        /**
         * @brief Releases every slot the thread holds, as the thread exits.
         */
        ~DRcuThreadSlots()
        {
            for (std::size_t i = 0; i < m_count; ++i)
            {
                rcu_release_thread_slot(m_entries[i].state,
                                        m_entries[i].slot);
            }

            if (m_entries != m_inline)
            {
                ::operator delete(m_entries,
                                  std::nothrow);
            }
        }

        /**
         * @brief The thread's slot in a state, dropping the entries of
         *        registries that no longer exist on the way.
         *
         * @param[in] _state  the state.
         * @return the slot, or `NULL` when the thread holds none there.
         */
        void* find(
            const DRcuRegistryState* _state
        ) noexcept
        {
            std::size_t i = 0;

            while (i < m_count)
            {
                if (m_entries[i].state == _state)
                {
                    return m_entries[i].slot;
                }

                if (!rcu_state_is_alive(m_entries[i].state))
                {
                    rcu_release_thread_slot(m_entries[i].state,
                                            m_entries[i].slot);
                    m_entries[i] = m_entries[--m_count];

                    continue;
                }

                ++i;
            }

            return nullptr;
        }

        /**
         * @brief Records the thread's slot in a state.
         *
         * @warning Allocates when the list outgrows its inline room, with `new
         *          (std::nothrow)`.
         *
         * @param[in,out] _state  the state.
         * @param[in,out] _slot   the slot.
         * @return true, or false when the list cannot grow.
         */
        bool add(
            DRcuRegistryState* _state,
            void*              _slot
        ) noexcept
        {
            if (m_count == m_capacity)
            {
                const std::size_t wider = m_capacity * 2;
                DEntry* more = static_cast<DEntry*>(
                    ::operator new(wider * sizeof(DEntry),
                                   std::nothrow));

                if (!more)
                {
                    return false;
                }

                for (std::size_t i = 0; i < m_count; ++i)
                {
                    more[i] = m_entries[i];
                }

                if (m_entries != m_inline)
                {
                    ::operator delete(m_entries,
                                      std::nothrow);
                }

                m_entries  = more;
                m_capacity = wider;
            }

            m_entries[m_count].state = _state;
            m_entries[m_count].slot  = _slot;
            ++m_count;

            return true;
        }

    private:
        // DEntry
        //   struct: one of the thread's slots: the registry's state, and the
        // slot in it.
        struct DEntry
        {
            DRcuRegistryState* state;
            void*              slot;
        };

        DEntry      m_inline[4];
        DEntry*     m_entries;
        std::size_t m_count;
        std::size_t m_capacity;
    };

    /**
     * @brief The calling thread's list of slots.
     *
     * @return the list, thread-local.
     */
    inline
    DRcuThreadSlots&
    rcu_this_thread() noexcept
    {
        static thread_local DRcuThreadSlots slots;

        return slots;
    }

}   // namespace internal

// 4.2    The registry
//------------------------------------------------------------------------------
// DEpochRegistry
//   class: each reading thread's slot, holding the epoch its outermost read
// began in.
class DEpochRegistry
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DEpochRegistry)

    // slot
    //   struct: one reader's record. local_epoch holds the
    // epoch its outermost read began in, or inactive;
    // depth counts its nested reads, and only its owning
    // thread reads or writes it.
    // DSlot
    //   struct: one reader's record: the epoch its outermost read began in, or
    // inactive, and its nesting.
    struct DSlot
    {
        std::atomic<re_std::uint64_t> local_epoch;
        std::atomic<bool>             active;
        std::size_t                   depth;

        /**
         * @brief Constructs a free slot: inactive, not nested.
         */
        DSlot() noexcept
            : local_epoch(DEpochCounter::inactive),
              active(false),
              depth(0)
        {}
    };

    /**
     * @brief Constructs a registry whose first chunk holds a number of slots.
     *
     * @warning Allocates its state, with `new (std::nothrow)`; where that
     *          fails, every read goes under the overflow count.
     *
     * @param[in] _first_chunk  the first chunk's slots; D_CFG_RCU_FIRST_CHUNK
     *                          unless given.
     */
    explicit
    DEpochRegistry(
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK
    ) noexcept;

    /**
     * @brief Ends the registry; a thread still holding a slot releases it
     *        later, into live memory.
     */
    ~DEpochRegistry();

    // 4.3    Reading
    //--------------------------------------------------------------------------
    /**
     * @brief The calling thread's slot in this registry, claimed on its first
     *        call and kept until the thread exits.
     *
     * @warning Allocates, the first time, where every slot is taken.
     *
     * @return the slot, or `NULL` only when memory has run out.
     */
    DSlot* thread_slot() noexcept;

    /**
     * @brief Begins a read on the calling thread's own slot; the outermost read
     *        records the current epoch.
     *
     * @param[in,out] _slot     the slot.
     * @param[in]     _counter  the counter.
     */
    static
    void enter(
        DSlot&               _slot,
        const DEpochCounter& _counter
    ) noexcept
    {
        if (_slot.depth++ == 0)
        {
            _slot.local_epoch.store(_counter.current(),
                                    std::memory_order_seq_cst);
        }

        return;
    }

    /**
     * @brief Ends a read on the calling thread's own slot; the outermost read's
     *        end marks it inactive.
     *
     * @param[in,out] _slot  the slot.
     */
    static
    void leave(
        DSlot& _slot
    ) noexcept
    {
        if (--_slot.depth == 0)
        {
            _slot.local_epoch.store(DEpochCounter::inactive,
                                    std::memory_order_release);
        }

        return;
    }

    // 4.4    Overflow
    //--------------------------------------------------------------------------
    /**
     * @brief Begins a read under the overflow count, for a thread that could
     *        get no slot.
     *
     * @param[in] _counter  the counter.
     *
     * The count, and the epoch read just before it last rose from zero, hold
     * back what was retired since, until the count is zero again.
     */
    void overflow_enter(
        const DEpochCounter& _counter
    ) noexcept
    {
        const re_std::uint64_t now = _counter.current();
        re_std::uint64_t       word =
            m_overflow.load(std::memory_order_seq_cst);

        for (;;)
        {
            const bool from_zero = (overflow_count(word) == 0);
            const re_std::uint64_t next = from_zero
                ? ((overflow_generation(word) + 1) << 32) | 1u
                : word + 1;

            if (m_overflow.compare_exchange_weak(
                    word,
                    next,
                    std::memory_order_seq_cst))
            {
                if (from_zero)
                {
                    m_overflow_epoch[overflow_generation(next) & 1u]
                        .store(now,
                               std::memory_order_seq_cst);
                }

                return;
            }
        }

        return;
    }

    /**
     * @brief Ends a read under the overflow count.
     */
    void overflow_leave() noexcept
    {
        m_overflow.fetch_sub(1,
                             std::memory_order_seq_cst);

        return;
    }

    /**
     * @brief The number of reads under the overflow count now.
     *
     * @return the count.
     */
    std::size_t overflow_readers() const noexcept
    {
        return static_cast<std::size_t>(overflow_count(
            m_overflow.load(std::memory_order_acquire)));
    }

    // 4.5    Explicit slots
    //--------------------------------------------------------------------------
    /**
     * @brief Claims a free slot, adding a chunk if all are taken.
     *
     * @warning Allocates where every slot is taken. The caller releases the
     *          slot with unregister_thread().
     *
     * @return the slot's local epoch, or `NULL` only when memory has run out.
     */
    std::atomic<re_std::uint64_t>* register_thread() noexcept;

    /**
     * @brief Releases a slot register_thread() returned.
     *
     * @param[in,out] _slot  the slot's local epoch.
     */
    void unregister_thread(
        std::atomic<re_std::uint64_t>* _slot
    ) noexcept;

    // 4.6    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief The oldest epoch any active reader still occupies, the overflow
     *        count's included.
     *
     * @return the epoch, or DEpochCounter::inactive when no reader is active.
     *
     * Retired nodes from epochs strictly less than this value are safe to
     * reclaim.
     */
    re_std::uint64_t min_active_epoch() const noexcept;

    /**
     * @brief The slots in every chunk so far.
     *
     * @return the count.
     */
    std::size_t capacity() const noexcept;

    /**
     * @brief The number of chunks the registry has linked in.
     *
     * @return the count.
     */
    std::size_t chunks() const noexcept;

#if defined(D_TESTING) && D_TESTING
    /**
     * @brief Makes the next chunk allocations, in any registry, fail as though
     *        memory had run out.
     *
     * @param[in] _count  how many.
     */
    static
    void fail_next_chunks_for_testing(
        int _count
    ) noexcept;
#endif

private:
    /**
     * @brief The overflow count in a packed word: its low 32 bits.
     *
     * @param[in] _word  the word.
     * @return the count.
     */
    static
    re_std::uint64_t overflow_count(
        re_std::uint64_t _word
    ) noexcept
    {
        return _word & 0xFFFFFFFFu;
    }

    /**
     * @brief The generation in a packed word: its high 32 bits.
     *
     * @param[in] _word  the word.
     * @return the generation.
     */
    static
    re_std::uint64_t overflow_generation(
        re_std::uint64_t _word
    ) noexcept
    {
        return (_word >> 32) & 0xFFFFFFFFu;
    }

    internal::DRcuRegistryState* m_state;
    // the overflow count in the low 32 bits, and the
    // generation it last rose from zero in above them
    std::atomic<re_std::uint64_t> m_overflow;
    // the epoch each generation began in, by parity
    std::atomic<re_std::uint64_t> m_overflow_epoch[2];
};

// 4.7    The chunks and the shared state
//------------------------------------------------------------------------------
namespace internal
{

    // DRcuChunk
    //   struct: one chunk of slots, linked after the last.
    struct DRcuChunk
    {
        DEpochRegistry::DSlot*  slots;
        std::size_t             count;
        std::atomic<DRcuChunk*> next;

        /**
         * @brief Constructs an empty chunk.
         */
        DRcuChunk() noexcept
            : slots(nullptr),
              count(0),
              next(nullptr)
        {}
    };

#if defined(D_TESTING) && D_TESTING
    /**
     * @brief How many chunk allocations are still to fail, in a testing build.
     *
     * @return the count, shared by every registry.
     */
    inline
    std::atomic<int>&
    rcu_failing_chunks() noexcept
    {
        static std::atomic<int> count(0);

        return count;
    }
#endif

    /**
     * @brief Makes a chunk of slots.
     *
     * @warning Allocates, with `new (std::nothrow)`.
     *
     * @param[in] _count  the slots.
     * @return the chunk, or `NULL` when memory has run out.
     */
    inline
    DRcuChunk*
    rcu_new_chunk(
        std::size_t _count
    ) noexcept
    {
#if defined(D_TESTING) && D_TESTING
        std::atomic<int>& failing = rcu_failing_chunks();
        int               left    = failing.load();

        while (left > 0)
        {
            if (failing.compare_exchange_weak(left,
                                              left - 1))
            {
                return nullptr;
            }
        }
#endif
        DRcuChunk* chunk = new (std::nothrow) DRcuChunk();

        if (!chunk)
        {
            return nullptr;
        }

        chunk->slots = new (std::nothrow) DEpochRegistry::DSlot[_count];

        if (!chunk->slots)
        {
            delete chunk;

            return nullptr;
        }

        chunk->count = _count;

        return chunk;
    }

    // DRcuRegistryState
    //   struct: a registry's chunks, shared by the registry and every thread
    // that holds a slot in it.
    struct DRcuRegistryState
    {
        std::atomic<std::size_t> refs;       // the registry, and each thread
        std::atomic<bool>        alive;      // false once the registry is gone
        std::atomic<DRcuChunk*>  first;
        std::atomic<std::size_t> capacity;
        std::atomic<std::size_t> chunks;
        std::size_t              first_size;

        /**
         * @brief Constructs a state whose first chunk holds a number of slots,
         *        counted once for its registry.
         *
         * @param[in] _first_size  the first chunk's slots.
         */
        explicit
        DRcuRegistryState(
            std::size_t _first_size
        ) noexcept
            : refs(1),
              alive(true),
              first(nullptr),
              capacity(0),
              chunks(0),
              first_size(_first_size)
        {
            DRcuChunk* chunk = rcu_new_chunk(_first_size);

            if (chunk)
            {
                first.store(chunk,
                            std::memory_order_release);
                capacity.store(chunk->count,
                               std::memory_order_release);
                chunks.store(1,
                             std::memory_order_release);
            }
        }

        /**
         * @brief Frees every chunk.
         */
        ~DRcuRegistryState()
        {
            DRcuChunk* chunk = first.load(std::memory_order_acquire);

            while (chunk)
            {
                DRcuChunk* next = chunk->next.load(std::memory_order_acquire);

                delete[] chunk->slots;
                delete chunk;
                chunk = next;
            }
        }

        /**
         * @brief Takes a free slot, linking in a chunk twice the size of the
         *        last when all are taken.
         *
         * @warning Allocates where every slot is taken, with `new
         *          (std::nothrow)`.
         *
         * @return the slot, or `NULL` only when memory has run out.
         */
        DEpochRegistry::DSlot* claim() noexcept
        {
            DRcuChunk* chunk = first.load(std::memory_order_acquire);

            if (!chunk)
            {
                // the first chunk failed when the registry was built
                DRcuChunk* fresh = rcu_new_chunk(first_size);

                if (!fresh)
                {
                    return nullptr;
                }

                DRcuChunk* none = nullptr;

                if (first.compare_exchange_strong(none,
                                                  fresh,
                                                  std::memory_order_acq_rel))
                {
                    capacity.fetch_add(fresh->count,
                                       std::memory_order_acq_rel);
                    chunks.fetch_add(1,
                                     std::memory_order_acq_rel);
                }
                else
                {
                    delete[] fresh->slots;
                    delete fresh;
                }

                chunk = first.load(std::memory_order_acquire);
            }

            for (;;)
            {
                for (std::size_t i = 0; i < chunk->count; ++i)
                {
                    bool expected = false;

                    if (chunk->slots[i].active.compare_exchange_strong(
                            expected,
                            true,
                            std::memory_order_acq_rel))
                    {
                        chunk->slots[i].depth = 0;
                        chunk->slots[i].local_epoch.store(
                            DEpochCounter::inactive,
                            std::memory_order_release);

                        return &chunk->slots[i];
                    }
                }

                DRcuChunk* next = chunk->next.load(std::memory_order_acquire);

                if (!next)
                {
                    const std::size_t most =
                        static_cast<std::size_t>(-1) / 2;
                    const std::size_t wider = (chunk->count <= most)
                        ? chunk->count * 2
                        : chunk->count;
                    DRcuChunk* fresh = rcu_new_chunk(wider);

                    if (!fresh)
                    {
                        return nullptr;
                    }

                    if (chunk->next.compare_exchange_strong(
                            next,
                            fresh,
                            std::memory_order_acq_rel))
                    {
                        capacity.fetch_add(fresh->count,
                                           std::memory_order_acq_rel);
                        chunks.fetch_add(1,
                                         std::memory_order_acq_rel);
                        next = fresh;
                    }
                    else
                    {
                        // another thread linked one first; use it
                        delete[] fresh->slots;
                        delete fresh;
                    }
                }

                chunk = next;
            }
        }

        /**
         * @brief Frees a slot for another thread.
         *
         * @param[in,out] _slot  the slot.
         */
        static
        void release(
            DEpochRegistry::DSlot* _slot
        ) noexcept
        {
            _slot->depth = 0;
            _slot->local_epoch.store(DEpochCounter::inactive,
                                     std::memory_order_release);
            _slot->active.store(false,
                                std::memory_order_release);

            return;
        }

        /**
         * @brief Drops one count; the last frees the state.
         */
        void unref() noexcept
        {
            if (refs.fetch_sub(1,
                               std::memory_order_acq_rel) == 1)
            {
                delete this;
            }

            return;
        }
    };

    /*
    rcu_release_thread_slot
      Releases the slot into the state and drops the thread's count, which may
    be the last.
    */
    inline
    void
    rcu_release_thread_slot(
        DRcuRegistryState* _state,
        void*              _slot
    ) noexcept
    {
        DRcuRegistryState::release(
            static_cast<DEpochRegistry::DSlot*>(_slot));
        _state->unref();

        return;
    }

    /*
    rcu_state_is_alive
      An acquire load of the state's alive flag, which the registry's destructor
    clears.
    */
    inline
    bool
    rcu_state_is_alive(
        const DRcuRegistryState* _state
    ) noexcept
    {
        return _state->alive.load(std::memory_order_acquire);
    }

}   // namespace internal

// 4.8    The registry's members
//------------------------------------------------------------------------------
/*
DEpochRegistry::DEpochRegistry
  The overflow epochs start at 0, below every epoch, so a scan that reads the
count before its generation's epoch is stored holds back more, never less.
*/
inline
DEpochRegistry::DEpochRegistry(
    std::size_t _first_chunk
) noexcept
    : m_state(nullptr),
      m_overflow(0)
{
    // 0 until a generation begins: below every epoch, so a scan that reads
    // the count before its generation's epoch is stored holds back more,
    // never less
    m_overflow_epoch[0].store(0,
                              std::memory_order_relaxed);
    m_overflow_epoch[1].store(0,
                              std::memory_order_relaxed);

    m_state = new (std::nothrow) internal::DRcuRegistryState(
        (_first_chunk > 0) ? _first_chunk : 1);
}

/*
DEpochRegistry::~DEpochRegistry
  The state outlives the registry while threads hold slots in it: the alive flag
tells them, and the last count frees it.
*/
inline
DEpochRegistry::~DEpochRegistry()
{
    if (m_state)
    {
        m_state->alive.store(false,
                             std::memory_order_release);
        m_state->unref();
    }
}

/*
DEpochRegistry::thread_slot
  The thread's list is asked first; a slot claimed now is recorded in it, with a
count on the state, so the thread releases it at exit.
*/
inline
DEpochRegistry::DSlot*
DEpochRegistry::thread_slot() noexcept
{
    if (!m_state)
    {
        return nullptr;
    }

    internal::DRcuThreadSlots& mine = internal::rcu_this_thread();
    DSlot* own = static_cast<DSlot*>(mine.find(m_state));

    if (own)
    {
        return own;
    }

    own = m_state->claim();

    if (!own)
    {
        return nullptr;
    }

    m_state->refs.fetch_add(1,
                            std::memory_order_acq_rel);

    if (!mine.add(m_state,
                  own))
    {
        internal::rcu_release_thread_slot(m_state,
                                          own);

        return nullptr;
    }

    return own;
}

/*
DEpochRegistry::register_thread
  A slot claimed for the caller to release, outside the thread's own list.
*/
inline
std::atomic<re_std::uint64_t>*
DEpochRegistry::register_thread() noexcept
{
    DSlot* own = m_state ? m_state->claim() : nullptr;

    return own ? &own->local_epoch : nullptr;
}

/*
DEpochRegistry::unregister_thread
  The slot is found from its local epoch, which is its first member.
*/
inline
void
DEpochRegistry::unregister_thread(
    std::atomic<re_std::uint64_t>* _slot
) noexcept
{
    if ( (!_slot) ||
         (!m_state) )
    {
        return;
    }

    for (internal::DRcuChunk* chunk =
             m_state->first.load(std::memory_order_acquire);
         chunk;
         chunk = chunk->next.load(std::memory_order_acquire))
    {
        for (std::size_t i = 0; i < chunk->count; ++i)
        {
            if (&chunk->slots[i].local_epoch == _slot)
            {
                internal::DRcuRegistryState::release(&chunk->slots[i]);

                return;
            }
        }
    }

    return;
}

/*
DEpochRegistry::min_active_epoch
  Every chunk's active slots, then the overflow count's epoch.
*/
inline
re_std::uint64_t
DEpochRegistry::min_active_epoch() const noexcept
{
    re_std::uint64_t min_epoch = DEpochCounter::inactive;

    if (m_state)
    {
        for (internal::DRcuChunk* chunk =
                 m_state->first.load(std::memory_order_acquire);
             chunk;
             chunk = chunk->next.load(std::memory_order_acquire))
        {
            for (std::size_t i = 0; i < chunk->count; ++i)
            {
                if (chunk->slots[i].active.load(std::memory_order_acquire))
                {
                    const re_std::uint64_t e =
                        chunk->slots[i].local_epoch.load(
                            std::memory_order_seq_cst);

                    if (e < min_epoch)
                    {
                        min_epoch = e;
                    }
                }
            }
        }
    }

    // the overflow count holds back what was retired since
    // the epoch its generation began in
    const re_std::uint64_t word = m_overflow.load(std::memory_order_seq_cst);

    if (overflow_count(word) > 0)
    {
        const re_std::uint64_t e =
            m_overflow_epoch[overflow_generation(word) & 1u].load(
                std::memory_order_seq_cst);

        if (e < min_epoch)
        {
            min_epoch = e;
        }
    }

    return min_epoch;
}

/*
DEpochRegistry::capacity
  The state's running total.
*/
inline
std::size_t
DEpochRegistry::capacity() const noexcept
{
    return m_state ? m_state->capacity.load(std::memory_order_acquire) : 0;
}

/*
DEpochRegistry::chunks
  The state's running total.
*/
inline
std::size_t
DEpochRegistry::chunks() const noexcept
{
    return m_state ? m_state->chunks.load(std::memory_order_acquire) : 0;
}

#if defined(D_TESTING) && D_TESTING
/*
DEpochRegistry::fail_next_chunks_for_testing
  The testing builds' shared count; elsewhere nothing.
*/
inline
void
DEpochRegistry::fail_next_chunks_for_testing(
    int _count
) noexcept
{
    internal::rcu_failing_chunks().store(_count);

    return;
}
#endif


//==============================================================================
// 5.  THE DEFERRED RECLAIMER
//==============================================================================

// it combines DEpochCounter + DEpochRegistry + retired list
// into a single reclamation engine. Writers retire nodes
// through this object; it handles epoch tracking and
// reclamation automatically.
//
//   The retired list itself is DReclaimList<Type>
// (./reclamation_common.hpp) - the shared engine that
// hazard_pointer.hpp also rides. The two schemes only
// ever differed in the RULE for calling a node safe, so
// this class contributes exactly that rule (a node is
// reclaimable once its retire epoch lies strictly below
// the oldest epoch any reader still occupies) and keeps
// the RCU vocabulary around it.
//
//   ON THE SCAN THRESHOLD: DReclaimList reports when a
// scan looks worthwhile via should_scan(), but never
// scans itself - only the owner holds the predicate. So
// the automatic scan on retire lives here, exactly as it
// did before; the engine merely counts. The threshold is
// twice the registry's first chunk.

// DDeferredReclaimer
//   class: an epoch counter, a registry and a retired list: the engine writers
// retire nodes through.
template<typename Type>
class DDeferredReclaimer
{
public:
    // non-copyable, non-movable: readers hold pointers INTO the
    // registry this object owns. Macro rather than the base, so
    // the empty base of a nested member can still collapse.
    D_NONMOVABLE(DDeferredReclaimer)

    using deleter_fn =
        typename DReclaimList<Type>::deleter_fn;

    /**
     * @brief Constructs the engine, its registry's first chunk holding a number
     *        of slots.
     *
     * @param[in] _first_chunk  the first chunk's slots; D_CFG_RCU_FIRST_CHUNK
     *                          unless given.
     *
     * The scan threshold is twice that.
     */
    explicit
    DDeferredReclaimer(
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK
    )
        : m_registry(_first_chunk)
    {
        m_retired.set_scan_threshold(
            ((_first_chunk > 0) ? _first_chunk : 1) * 2);
    }

    // 5.1    Readers
    //--------------------------------------------------------------------------
    /**
     * @brief Claims a slot for the calling thread.
     *
     * @return the slot's local epoch, or `NULL` only when memory has run out.
     *
     * The caller uses a DEpochGuard with the slot.
     */
    std::atomic<re_std::uint64_t>* register_reader() noexcept
    {
        return m_registry.register_thread();
    }

    /**
     * @brief Releases a slot register_reader() returned.
     *
     * @param[in,out] _slot  the slot's local epoch.
     */
    void unregister_reader(
        std::atomic<re_std::uint64_t>* _slot
    ) noexcept
    {
        m_registry.unregister_thread(_slot);

        return;
    }

    /**
     * @brief The epoch counter, for constructing DEpochGuards.
     *
     * @return the counter.
     */
    const DEpochCounter& epoch() const noexcept
    {
        return m_epoch;
    }

    /**
     * @brief The readers' registry: each reading thread's slot, and the
     *        overflow count.
     *
     * @return the registry.
     */
    DEpochRegistry& registry() noexcept
    {
        return m_registry;
    }

    /**
     * @brief The readers' registry, read-only.
     *
     * @return the registry.
     */
    const DEpochRegistry& registry() const noexcept
    {
        return m_registry;
    }

    // 5.2    Writers
    //--------------------------------------------------------------------------
    /**
     * @brief Retires a node for deferred deletion; the epoch advances, and a
     *        scan runs where the retired count is past the threshold.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr  the node; owned from here on.
     */
    void retire(
        Type* _ptr
    )
    {
        const re_std::uint64_t e = m_epoch.advance();

        m_retired.retire(_ptr,
                         e);

        if (m_retired.should_scan())
        {
            scan();
        }

        return;
    }

    /**
     * @brief Retires a node for deferred deletion with a deleter of the
     *        caller's; the epoch advances, and a scan runs where the retired
     *        count is past the threshold.
     *
     * @warning Allocates.
     *
     * @param[in] _ptr      the node; owned from here on.
     * @param[in] _deleter  how to free it.
     */
    void retire(
        Type*      _ptr,
        deleter_fn _deleter
    )
    {
        const re_std::uint64_t e = m_epoch.advance();

        m_retired.retire(_ptr,
                         std::move(_deleter),
                         e);

        if (m_retired.should_scan())
        {
            scan();
        }

        return;
    }

    /**
     * @brief Reclaims every retired node from epochs no active reader still
     *        occupies.
     *
     * @return the number of nodes reclaimed.
     */
    std::size_t scan()
    {
        const re_std::uint64_t safe = m_registry.min_active_epoch();

        return m_retired.reclaim_if(
            [safe](
                const typename DReclaimList<Type>::DEntry&
                    _entry)
            {
                return (_entry.tag < safe);
            });
    }

    /**
     * @brief Reclaims ALL retired nodes, whatever the readers.
     *
     * @warning ONLY safe during shutdown, when no reader is active.
     */
    void force_reclaim()
    {
        m_retired.force_reclaim();

        return;
    }

    // 5.3    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Gives how many retired nodes wait for their grace period to end.
     *
     * @return the count.
     */
    std::size_t pending() const noexcept
    {
        return m_retired.pending();
    }

    /**
     * @brief Gives the reclaimer's current epoch; it cannot fail.
     *
     * @return the epoch.
     */
    re_std::uint64_t current_epoch() const noexcept
    {
        return m_epoch.current();
    }

private:
    DEpochCounter       m_epoch;
    DEpochRegistry      m_registry;
    DReclaimList<Type> m_retired;
};


//==============================================================================
// 6.  THE RCU-PROTECTED VALUE
//==============================================================================

// a complete RCU-protected value with read / update /
// snapshot operations. The canonical RCU pattern:
//
//   DRcuProtected<Config> cfg(initial_config);
//
//   // Reader (any thread):
//   auto guard = cfg.read_lock();
//   const Config& c = cfg.read(guard);
//   // use c ...
//   // guard destructor exits critical section
//
//   // Writer (single writer assumed):
//   Config new_cfg = make_config();
//   cfg.update(new_cfg);
//   // old value is reclaimed once all readers exit

#if !D_HAS_STD_RCU

// DRcuProtected
//   class: a value readers read without locks and writers replace, the old ones
// reclaimed when no reader can hold them.
template<typename Type>
class DRcuProtected
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DRcuProtected)

    // 6.1    Types
    //--------------------------------------------------------------------------
    // rcu_protected_type
    //   alias: self-marker so that
    // `has_rcu_protected_type<DRcuProtected<T>>`
    // reports true. Containers built on DRcuProtected
    // typically forward this alias to identify themselves
    // as RCU-strategy.
    using rcu_protected_type = DRcuProtected;

    // concurrency_strategy_tag
    //   alias: declares this type as RCU strategy.
    // Read by concurrency_strategy_traits.hpp tag-alias
    // fast path.
    using concurrency_strategy_tag = DRcuStrategyTag;

    // 6.2    The read guard
    //--------------------------------------------------------------------------
    // DRcuReadGuard
    //   RAII token returned by read_lock(). Holds the
    // calling thread's read open until it is destroyed.
    // It moves, so read_lock() returns it at every level
    // from C++11, and it nests: a thread may take another
    // guard while one is open, and the read stays open
    // until the last of them ends. A guard is used and
    // destroyed on the thread that took it.
    // DRcuReadGuard
    //   class: holds the calling thread's read open until it is destroyed; it
    // moves, and it nests.
    class DRcuReadGuard
    {
    public:
        DRcuReadGuard(
            const DRcuReadGuard& _other
        ) = delete;
        DRcuReadGuard& operator=(
            const DRcuReadGuard& _other
        ) = delete;

        /**
         * @brief Takes over another guard's read.
         *
         * @param[in,out] _other  the guard to move from; it holds nothing
         *                        afterwards.
         */
        DRcuReadGuard(
            DRcuReadGuard&& _other
        ) noexcept
            : m_registry(_other.m_registry),
              m_slot(_other.m_slot)
        {
            _other.m_registry = nullptr;
            _other.m_slot     = nullptr;
        }

        /**
         * @brief Ends this guard's read and takes over another's.
         *
         * @param[in,out] _other  the guard to move from; it holds nothing
         *                        afterwards.
         * @return `*this`.
         */
        DRcuReadGuard& operator=(
            DRcuReadGuard&& _other
        ) noexcept
        {
            if (this != &_other)
            {
                end();
                m_registry        = _other.m_registry;
                m_slot            = _other.m_slot;
                _other.m_registry = nullptr;
                _other.m_slot     = nullptr;
            }

            return *this;
        }

        /**
         * @brief Ends the read, where the guard holds one.
         */
        ~DRcuReadGuard()
        {
            end();
        }

        /**
         * @brief Says whether this read holds the overflow count, because its
         *        thread could get no slot.
         *
         * @return true when it does.
         */
        bool overflowed() const noexcept
        {
            return ( (m_registry != nullptr) &&
                     (m_slot == nullptr) );
        }

    private:
        friend class DRcuProtected;

        /**
         * @brief Opens a read on a slot, or under the overflow count.
         *
         * @param[in,out] _registry  the registry.
         * @param[in,out] _slot      the thread's slot; `NULL` for a read under
         *                           the overflow count.
         */
        DRcuReadGuard(
            DEpochRegistry&        _registry,
            DEpochRegistry::DSlot* _slot
        ) noexcept
            : m_registry(&_registry),
              m_slot(_slot)
        {}

        /**
         * @brief Ends the read, on the slot or under the overflow count.
         */
        void end() noexcept
        {
            if (m_slot)
            {
                DEpochRegistry::leave(*m_slot);
            }
            else if (m_registry)
            {
                m_registry->overflow_leave();
            }

            m_registry = nullptr;
            m_slot     = nullptr;

            return;
        }

        DEpochRegistry*        m_registry;  // null once moved from
        DEpochRegistry::DSlot* m_slot;      // null for an overflow read
    };

    // 6.3    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a copy of a value, the readers' registry's first chunk
     *        holding a number of slots.
     *
     * @warning Allocates.
     *
     * @param[in] _initial      the value; copied.
     * @param[in] _first_chunk  the first chunk's slots; D_CFG_RCU_FIRST_CHUNK
     *                          unless given.
     */
    explicit
    DRcuProtected(
        const Type& _initial,
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK
    )
        : m_reclaimer(_first_chunk)
    {
        m_data.store(new Type(_initial),
                     std::memory_order_seq_cst);
    }

    /**
     * @brief Constructs from a value, moved in, the readers' registry's first
     *        chunk holding a number of slots.
     *
     * @warning Allocates.
     *
     * @param[in,out] _initial      the value; moved from.
     * @param[in]     _first_chunk  the first chunk's slots;
     *                              D_CFG_RCU_FIRST_CHUNK unless given.
     */
    explicit
    DRcuProtected(
        Type&&      _initial,
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK
    )
        : m_reclaimer(_first_chunk)
    {
        m_data.store(new Type(std::move(_initial)),
                     std::memory_order_seq_cst);
    }

    /**
     * @brief Deletes the value and every retired one.
     *
     * @warning Only once no reader can still hold one.
     */
    ~DRcuProtected()
    {
        // reclaim the current value
        delete m_data.load();

        // reclaim any pending retired values
        m_reclaimer.force_reclaim();
    }

    // 6.4    Reading
    //--------------------------------------------------------------------------
    /**
     * @brief Enters a read-side critical section.
     *
     * @return the guard, which must be kept alive for the read.
     *
     * Any number of threads may read at once, and a thread's reads nest. It
     * never fails and never waits: a thread that can get no slot, because
     * memory has run out, reads under the registry's overflow count.
     */
    DRcuReadGuard read_lock() noexcept
    {
        DEpochRegistry&        readers = m_reclaimer.registry();
        DEpochRegistry::DSlot* own     = readers.thread_slot();

        if (own)
        {
            DEpochRegistry::enter(*own,
                                  m_reclaimer.epoch());
        }
        else
        {
            readers.overflow_enter(m_reclaimer.epoch());
        }

        return DRcuReadGuard(readers,
                             own);
    }

    /**
     * @brief The current value.
     *
     * @warning Only while a DRcuReadGuard is held.
     *
     * @param[in] _guard  the read's guard; unused.
     * @return the value.
     */
    const Type& read(
        const DRcuReadGuard& _guard
    ) const noexcept
    {
        (void)_guard;

        return *m_data.load(std::memory_order_seq_cst);
    }

    // 6.5    Writing
    //--------------------------------------------------------------------------
    /**
     * @brief Replaces the value with a copy, retiring the old one.
     *
     * @warning Allocates.
     *
     * @param[in] _new_value  the value; copied.
     */
    void update(
        const Type& _new_value
    )
    {
        Type* fresh = new Type(_new_value);
        Type* old   = m_data.publish(fresh,
                                     std::memory_order_seq_cst);

        m_reclaimer.retire(old);

        return;
    }

    /**
     * @brief Replaces the value, moved in, retiring the old one.
     *
     * @warning Allocates.
     *
     * @param[in,out] _new_value  the value; moved from.
     */
    void update(
        Type&& _new_value
    )
    {
        Type* fresh = new Type(std::move(_new_value));
        Type* old   = m_data.publish(fresh,
                                     std::memory_order_seq_cst);

        m_reclaimer.retire(old);

        return;
    }

    /**
     * @brief Applies a function to a copy of the value and publishes the copy.
     *
     * @warning Allocates. NOT atomic with respect to concurrent writers: use
     *          external synchronization where there may be several.
     *
     * @tparam Fn  the function's type.
     * @param[in,out] _fn  the function; called with the copy, for writing.
     */
    template<typename Fn>
    void modify(
        Fn&& _fn
    )
    {
        const Type* current = m_data.load();

        Type* fresh = new Type(*current);

        std::forward<Fn>(_fn)(*fresh);

        Type* old = m_data.publish(fresh,
                                   std::memory_order_seq_cst);

        m_reclaimer.retire(old);

        return;
    }

    // 6.6    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief The number of retired values awaiting reclamation.
     *
     * @return the count.
     */
    std::size_t pending_reclamation() const noexcept
    {
        return m_reclaimer.pending();
    }

    /**
     * @brief The reader slots the registry holds now: its first chunk, and any
     *        it has grown by.
     *
     * @return the count.
     */
    std::size_t reader_capacity() const noexcept
    {
        return m_reclaimer.registry().capacity();
    }

    /**
     * @brief The current epoch.
     *
     * @return the epoch.
     */
    re_std::uint64_t current_epoch() const noexcept
    {
        return m_reclaimer.current_epoch();
    }

private:
    DPublishedPtr<Type>                m_data;
    DDeferredReclaimer<Type>           m_reclaimer;
};

#endif  // !D_HAS_STD_RCU

NS_END  // djinterp

#endif  // C++11


#endif  // DJINTERP_SYNC_RCU_HPP
