/*******************************************************************************
* djinterp [cpp][sync]                                                   rcu.hpp
*
* Read-Copy-Update (RCU) and epoch-based reclamation primitives.
*   Provides building blocks for lock-free containers that use read-side
* critical sections and deferred memory reclamation.
*
* RCU PROTOCOL:
*   Readers:  enter a critical section (record the current epoch), read
*             shared data freely, exit the critical section. No locks,
*             no atomics on the fast path beyond the epoch load/store.
*   Writers:  copy the shared data, modify the copy, atomically swap the
*             pointer, advance the epoch, retire the old copy. The old
*             copy is reclaimed only after all readers from the previous
*             epoch have exited.
*
* TYPES:
*   epoch_counter          - global epoch tracker (advance / current)
*   epoch_guard            - RAII reader critical section marker
*   epoch_registry         - readers' slots, one per reading thread, in
*                            chunks that grow, with an overflow count, for
*                            determining safe reclamation epochs
*   DDeferredReclaimer<T>  - combines epoch_counter, epoch_registry,
*                            and DRetiredList into a single reclamation
*                            engine
*   DRcuProtected<T,Policy>- complete RCU-protected value: atomic data
*                            pointer + reclamation engine, providing
*                            read() / update() / snapshot() operations
*
* READERS:
*   Any number of threads read at once. Each holds a slot of its own in the
*   value's registry, from its first read until it exits, and its reads nest.
*   The registry grows by chunks (cfg_rcu.h sets the first), and a thread that
*   can get no slot because memory has run out reads under the registry's
*   overflow count, so read_lock() never fails and never waits.
*
* VERSIONING:
*   C++98/03:  unavailable (requires <atomic>)
*   C++11:     all custom types available; read_lock() returns a guard that
*              moves
*   C++23:     DRcuProtected delegates to std::rcu_domain when available
*
*
* path:      /inc/djinterp/cpp/sync/rcu.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.11.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    STANDARD LIBRARY DELEGATION (C++23)
      -----------------------------------

II.   EPOCH COUNTER
      -------------

III.  EPOCH GUARD
      -----------

IV.   EPOCH REGISTRY
      --------------

V.    DEFERRED RECLAIMER
      ------------------

VI.   RCU PROTECTED VALUE
      -------------------
*/

#ifndef DJINTERP_SYNC_RCU_HPP
#define DJINTERP_SYNC_RCU_HPP 1

// env.h first: the language checks below and the gates after them read
// its D_ENV_* results (it used to be a precondition, an #error if absent)
#include "../../env/env.h"  // D_ENV_LANG_*, D_ENV_CPP_FEATURE_*

#ifndef __cplusplus
    #error "rcu.hpp can only be used in C++ compilation mode"
#endif

// C++23 standard RCU
#if D_ENV_LANG_IS_CPP23_OR_HIGHER
    #if __has_include(<rcu>)
        // std
        #include <rcu>
        #ifndef D_HAS_STD_RCU
            #define D_HAS_STD_RCU 1
        #endif
    #else
        #ifndef D_HAS_STD_RCU
            #define D_HAS_STD_RCU 0
        #endif
    #endif
#else
    #ifndef D_HAS_STD_RCU
        #define D_HAS_STD_RCU 0
    #endif
#endif


#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>
#include <cstddef>
#include <functional>
#include <new>
#include <vector>
// djinterp
#include "./atomic.hpp"
#include "./concurrency_strategy_tags.hpp"
#include "./sync_common.hpp"
#include "./reclamation_common.hpp"
#include "../../config/cpp/sync/cfg_rcu.h"  // D_CFG_RCU_FIRST_CHUNK
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP

// I.    Standard library delegation (C++23)
#if D_HAS_STD_RCU

    using rcu_domain = std::rcu_default_domain;

    template<typename Type>
    void rcu_retire(
        Type* _ptr
    )
    {
        std::rcu_retire(_ptr);
    }

#endif  // D_HAS_STD_RCU


// II.   Epoch counter
// Global epoch tracker. Writers call advance() to move
// to a new epoch after completing a modification.
// Readers snapshot the current epoch to mark the start
// of their critical section.
//
//   The counter itself is atomic_version (./atomic.hpp):
// a monotonic atomic uint64 whose bump() returns the
// PREVIOUS value, which is exactly advance()'s contract.
// This class keeps the epoch vocabulary - current(),
// advance(), and the `inactive` sentinel, none of which
// belong on a general-purpose version stamp - and lets
// atomic_version carry the atomic plumbing that was
// otherwise spelled out twice in the module.
//
//   nonmovable (./sync_common.hpp) states the ownership
// contract that was previously hand-written as a pair of
// deleted copy operations. It is stricter on purpose:
// the registry hands out references INTO the counter, so
// relocating one would strand them.  (The atomic_version
// member is itself immovable, so the traits are unchanged
// either way - the base makes the intent explicit rather
// than leaving it as a side effect.)

class epoch_counter
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the nonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(epoch_counter)

    // sentinel: a thread not in a critical section
    // stores this value in its local epoch slot.
    static constexpr re_std::uint64_t inactive =
        UINT64_MAX;

    epoch_counter() noexcept
        : m_global_epoch(0)
    {}

    // current
    //   returns the current global epoch.
    //   Sequentially consistent, as advance() is: a
    // reader's epoch, its slot's store and its load of
    // the data take one order with a writer's publish,
    // advance and scan, which is what makes a retired
    // value's tag no earlier than any reader holding it.
    re_std::uint64_t current() const noexcept
    {
        return m_global_epoch.load(
            std::memory_order_seq_cst);
    }

    // advance
    //   moves to the next epoch. Called by writers
    // after completing a modification. Returns the
    // previous epoch.
    re_std::uint64_t advance() noexcept
    {
        return m_global_epoch.bump(std::memory_order_seq_cst);
    }

private:
    atomic_version m_global_epoch;
};


// III.  Epoch guard
// RAII critical section marker for epoch-based
// reclamation. The reader records the current epoch
// on construction and resets to inactive on destruction.
//
// The local epoch slot is passed by reference so that
// the registry can inspect it to determine whether any
// readers are still in an old epoch.

class epoch_guard
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the nonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(epoch_guard)

    explicit epoch_guard(
        const epoch_counter&           _counter,
        std::atomic<re_std::uint64_t>& _local_epoch)
        noexcept
        : m_local(_local_epoch)
    {
        m_local.store(
            _counter.current(),
            std::memory_order_release);
    }

    ~epoch_guard()
    {
        m_local.store(
            epoch_counter::inactive,
            std::memory_order_release);
    }


private:
    std::atomic<re_std::uint64_t>& m_local;
};


// IV.   Epoch registry
// Tracks each reading thread's local epoch. A thread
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

namespace internal
{

    // rcu_registry_state
    //   struct: a registry's chunks, shared by the
    // registry and every thread that holds a slot in it.
    struct rcu_registry_state;

    // rcu_release_thread_slot
    //   function: releases a thread's slot in _state,
    // and drops the thread's count on it.
    inline void rcu_release_thread_slot(
        rcu_registry_state* _state,
        void*               _slot
    ) noexcept;

    // rcu_state_is_alive
    //   function: whether _state's registry still exists.
    inline bool rcu_state_is_alive(
        const rcu_registry_state* _state
    ) noexcept;

    // rcu_thread_slots
    //   class: the calling thread's slots, one per
    // registry it has read from; released at thread exit.
    class rcu_thread_slots
    {
    public:
        rcu_thread_slots() noexcept
            : m_entries(m_inline)
            , m_count(0)
            , m_capacity(sizeof(m_inline) / sizeof(m_inline[0]))
        {}

        rcu_thread_slots(const rcu_thread_slots&) = delete;
        rcu_thread_slots& operator=(const rcu_thread_slots&) = delete;

        ~rcu_thread_slots()
        {
            for (std::size_t i = 0; i < m_count; ++i)
            {
                rcu_release_thread_slot(m_entries[i].state,
                                        m_entries[i].slot);
            }

            if (m_entries != m_inline)
            {
                ::operator delete(m_entries, std::nothrow);
            }
        }

        // find
        //   the thread's slot in _state, or nullptr. Drops
        // the entries of registries that no longer exist.
        void* find(
            const rcu_registry_state* _state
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

        // add
        //   records the thread's slot in _state. False
        // when the list can't grow.
        bool add(
            rcu_registry_state* _state,
            void*               _slot
        ) noexcept
        {
            if (m_count == m_capacity)
            {
                const std::size_t wider = m_capacity * 2;
                entry* more = static_cast<entry*>(
                    ::operator new(wider * sizeof(entry), std::nothrow));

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
                    ::operator delete(m_entries, std::nothrow);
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
        struct entry
        {
            rcu_registry_state* state;
            void*               slot;
        };

        entry       m_inline[4];
        entry*      m_entries;
        std::size_t m_count;
        std::size_t m_capacity;
    };

    // rcu_this_thread
    //   function: the calling thread's list of slots.
    inline rcu_thread_slots& rcu_this_thread() noexcept
    {
        static thread_local rcu_thread_slots slots;

        return slots;
    }

}   // namespace internal


class epoch_registry
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the nonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(epoch_registry)

    // slot
    //   struct: one reader's record. local_epoch holds the
    // epoch its outermost read began in, or inactive;
    // depth counts its nested reads, and only its owning
    // thread reads or writes it.
    struct slot
    {
        std::atomic<re_std::uint64_t> local_epoch;
        std::atomic<bool>             active;
        std::size_t                   depth;

        slot() noexcept
            : local_epoch(epoch_counter::inactive)
            , active(false)
            , depth(0)
        {}
    };

    explicit epoch_registry(
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK) noexcept;

    ~epoch_registry();


    // --- the calling thread's slot ---

    // thread_slot
    //   the calling thread's slot in this registry,
    // claimed on its first call and kept until the thread
    // exits. nullptr only when memory has run out.
    slot* thread_slot() noexcept;

    // enter
    //   begins a read on _slot, the calling thread's own:
    // the outermost read records the current epoch.
    static void enter(
        slot&                _slot,
        const epoch_counter& _counter
    ) noexcept
    {
        if (_slot.depth++ == 0)
        {
            _slot.local_epoch.store(_counter.current(),
                                    std::memory_order_seq_cst);
        }
    }

    // leave
    //   ends a read on _slot; the end of the outermost
    // read clears its epoch.
    static void leave(
        slot& _slot
    ) noexcept
    {
        if (--_slot.depth == 0)
        {
            _slot.local_epoch.store(epoch_counter::inactive,
                                    std::memory_order_release);
        }
    }


    // --- overflow ---

    // overflow_enter
    //   begins a read by a thread with no slot. The epoch
    // is read before the count rises, so it is no later
    // than any value this read can see.
    void overflow_enter(
        const epoch_counter& _counter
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
                    word, next, std::memory_order_seq_cst))
            {
                if (from_zero)
                {
                    m_overflow_epoch[overflow_generation(next) & 1u]
                        .store(now, std::memory_order_seq_cst);
                }

                return;
            }
        }
    }

    // overflow_leave
    //   ends a read begun by overflow_enter.
    void overflow_leave() noexcept
    {
        m_overflow.fetch_sub(1, std::memory_order_seq_cst);
    }

    // overflow_readers
    //   how many reads hold the overflow count now.
    std::size_t overflow_readers() const noexcept
    {
        return static_cast<std::size_t>(overflow_count(
            m_overflow.load(std::memory_order_acquire)));
    }


    // --- explicit slots ---

    // register_thread
    //   claims a free slot, adding a chunk if all are
    // taken, and returns its local_epoch; the caller
    // releases it with unregister_thread. nullptr only
    // when memory has run out.
    std::atomic<re_std::uint64_t>* register_thread() noexcept;

    // unregister_thread
    //   releases a slot register_thread returned.
    void unregister_thread(
        std::atomic<re_std::uint64_t>* _slot
    ) noexcept;


    // --- scanning ---

    // min_active_epoch
    //   returns the minimum epoch among active readers,
    // the overflow count's included. Retired nodes from
    // epochs strictly less than this value are safe to
    // reclaim. Returns epoch_counter::inactive if no
    // reader is active.
    re_std::uint64_t min_active_epoch() const noexcept;


    // --- queries ---

    // capacity
    //   the slots in every chunk so far.
    std::size_t capacity() const noexcept;

    // chunks
    //   how many chunks the registry has linked in.
    std::size_t chunks() const noexcept;

#if defined(D_TESTING) && D_TESTING
    // fail_next_chunks_for_testing
    //   makes the next _count chunk allocations, in any
    // registry, fail as if memory had run out.
    static void fail_next_chunks_for_testing(
        int _count
    ) noexcept;
#endif

private:
    static re_std::uint64_t overflow_count(
        re_std::uint64_t _word
    ) noexcept
    {
        return _word & 0xFFFFFFFFu;
    }

    static re_std::uint64_t overflow_generation(
        re_std::uint64_t _word
    ) noexcept
    {
        return (_word >> 32) & 0xFFFFFFFFu;
    }

    internal::rcu_registry_state*  m_state;
    // the overflow count in the low 32 bits, and the
    // generation it last rose from zero in above them
    std::atomic<re_std::uint64_t>  m_overflow;
    // the epoch each generation began in, by parity
    std::atomic<re_std::uint64_t>  m_overflow_epoch[2];
};


namespace internal
{

    // rcu_chunk
    //   struct: one chunk of slots, linked after the last.
    struct rcu_chunk
    {
        epoch_registry::slot*    slots;
        std::size_t              count;
        std::atomic<rcu_chunk*>  next;

        rcu_chunk() noexcept
            : slots(nullptr)
            , count(0)
            , next(nullptr)
        {}
    };

#if defined(D_TESTING) && D_TESTING
    // rcu_failing_chunks
    //   function: how many chunk allocations are still to
    // fail (testing builds only).
    inline std::atomic<int>& rcu_failing_chunks() noexcept
    {
        static std::atomic<int> count(0);

        return count;
    }
#endif

    // rcu_new_chunk
    //   function: a chunk of _count slots, or nullptr when
    // memory has run out.
    inline rcu_chunk* rcu_new_chunk(
        std::size_t _count
    ) noexcept
    {
#if defined(D_TESTING) && D_TESTING
        std::atomic<int>& failing = rcu_failing_chunks();
        int               left    = failing.load();

        while (left > 0)
        {
            if (failing.compare_exchange_weak(left, left - 1))
            {
                return nullptr;
            }
        }
#endif
        rcu_chunk* chunk = new (std::nothrow) rcu_chunk();

        if (!chunk)
        {
            return nullptr;
        }

        chunk->slots = new (std::nothrow) epoch_registry::slot[_count];

        if (!chunk->slots)
        {
            delete chunk;

            return nullptr;
        }

        chunk->count = _count;

        return chunk;
    }

    struct rcu_registry_state
    {
        std::atomic<std::size_t> refs;       // the registry, and each thread
        std::atomic<bool>        alive;      // false once the registry is gone
        std::atomic<rcu_chunk*>  first;
        std::atomic<std::size_t> capacity;
        std::atomic<std::size_t> chunks;
        std::size_t              first_size;

        explicit rcu_registry_state(
            std::size_t _first_size
        ) noexcept
            : refs(1)
            , alive(true)
            , first(nullptr)
            , capacity(0)
            , chunks(0)
            , first_size(_first_size)
        {
            rcu_chunk* chunk = rcu_new_chunk(_first_size);

            if (chunk)
            {
                first.store(chunk, std::memory_order_release);
                capacity.store(chunk->count, std::memory_order_release);
                chunks.store(1, std::memory_order_release);
            }
        }

        ~rcu_registry_state()
        {
            rcu_chunk* chunk = first.load(std::memory_order_acquire);

            while (chunk)
            {
                rcu_chunk* next = chunk->next.load(std::memory_order_acquire);

                delete[] chunk->slots;
                delete chunk;
                chunk = next;
            }
        }

        // claim
        //   takes a free slot, linking in a chunk twice the
        // size of the last when all are taken; nullptr only
        // when memory has run out.
        epoch_registry::slot* claim() noexcept
        {
            rcu_chunk* chunk = first.load(std::memory_order_acquire);

            if (!chunk)
            {
                // the first chunk failed when the registry was built
                rcu_chunk* fresh = rcu_new_chunk(first_size);

                if (!fresh)
                {
                    return nullptr;
                }

                rcu_chunk* none = nullptr;

                if (first.compare_exchange_strong(none, fresh,
                        std::memory_order_acq_rel))
                {
                    capacity.fetch_add(fresh->count, std::memory_order_acq_rel);
                    chunks.fetch_add(1, std::memory_order_acq_rel);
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
                            expected, true, std::memory_order_acq_rel))
                    {
                        chunk->slots[i].depth = 0;
                        chunk->slots[i].local_epoch.store(
                            epoch_counter::inactive,
                            std::memory_order_release);

                        return &chunk->slots[i];
                    }
                }

                rcu_chunk* next = chunk->next.load(std::memory_order_acquire);

                if (!next)
                {
                    const std::size_t most =
                        static_cast<std::size_t>(-1) / 2;
                    const std::size_t wider = (chunk->count <= most)
                        ? chunk->count * 2
                        : chunk->count;
                    rcu_chunk* fresh = rcu_new_chunk(wider);

                    if (!fresh)
                    {
                        return nullptr;
                    }

                    if (chunk->next.compare_exchange_strong(next, fresh,
                            std::memory_order_acq_rel))
                    {
                        capacity.fetch_add(fresh->count,
                                           std::memory_order_acq_rel);
                        chunks.fetch_add(1, std::memory_order_acq_rel);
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

        // release
        //   frees _slot for another thread.
        static void release(
            epoch_registry::slot* _slot
        ) noexcept
        {
            _slot->depth = 0;
            _slot->local_epoch.store(epoch_counter::inactive,
                                     std::memory_order_release);
            _slot->active.store(false, std::memory_order_release);
        }

        // unref
        //   drops one count; the last frees the state.
        void unref() noexcept
        {
            if (refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }
    };

    inline void rcu_release_thread_slot(
        rcu_registry_state* _state,
        void*               _slot
    ) noexcept
    {
        rcu_registry_state::release(
            static_cast<epoch_registry::slot*>(_slot));
        _state->unref();
    }

    inline bool rcu_state_is_alive(
        const rcu_registry_state* _state
    ) noexcept
    {
        return _state->alive.load(std::memory_order_acquire);
    }

}   // namespace internal


inline epoch_registry::epoch_registry(
    std::size_t _first_chunk
) noexcept
    : m_state(nullptr)
    , m_overflow(0)
{
    // 0 until a generation begins: below every epoch, so a scan that reads
    // the count before its generation's epoch is stored holds back more,
    // never less
    m_overflow_epoch[0].store(0, std::memory_order_relaxed);
    m_overflow_epoch[1].store(0, std::memory_order_relaxed);

    m_state = new (std::nothrow) internal::rcu_registry_state(
        (_first_chunk > 0) ? _first_chunk : 1);
}

inline epoch_registry::~epoch_registry()
{
    if (m_state)
    {
        m_state->alive.store(false, std::memory_order_release);
        m_state->unref();
    }
}

inline epoch_registry::slot* epoch_registry::thread_slot() noexcept
{
    if (!m_state)
    {
        return nullptr;
    }

    internal::rcu_thread_slots& mine = internal::rcu_this_thread();
    slot* own = static_cast<slot*>(mine.find(m_state));

    if (own)
    {
        return own;
    }

    own = m_state->claim();

    if (!own)
    {
        return nullptr;
    }

    m_state->refs.fetch_add(1, std::memory_order_acq_rel);

    if (!mine.add(m_state, own))
    {
        internal::rcu_release_thread_slot(m_state, own);

        return nullptr;
    }

    return own;
}

inline std::atomic<re_std::uint64_t>* epoch_registry::register_thread() noexcept
{
    slot* own = m_state ? m_state->claim() : nullptr;

    return own ? &own->local_epoch : nullptr;
}

inline void epoch_registry::unregister_thread(
    std::atomic<re_std::uint64_t>* _slot
) noexcept
{
    if ( (!_slot) ||
         (!m_state) )
    {
        return;
    }

    for (internal::rcu_chunk* chunk =
             m_state->first.load(std::memory_order_acquire);
         chunk;
         chunk = chunk->next.load(std::memory_order_acquire))
    {
        for (std::size_t i = 0; i < chunk->count; ++i)
        {
            if (&chunk->slots[i].local_epoch == _slot)
            {
                internal::rcu_registry_state::release(&chunk->slots[i]);

                return;
            }
        }
    }
}

inline re_std::uint64_t epoch_registry::min_active_epoch() const noexcept
{
    re_std::uint64_t min_epoch = epoch_counter::inactive;

    if (m_state)
    {
        for (internal::rcu_chunk* chunk =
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
    const re_std::uint64_t word =
        m_overflow.load(std::memory_order_seq_cst);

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

inline std::size_t epoch_registry::capacity() const noexcept
{
    return m_state ? m_state->capacity.load(std::memory_order_acquire) : 0;
}

inline std::size_t epoch_registry::chunks() const noexcept
{
    return m_state ? m_state->chunks.load(std::memory_order_acquire) : 0;
}

#if defined(D_TESTING) && D_TESTING
inline void epoch_registry::fail_next_chunks_for_testing(
    int _count
) noexcept
{
    internal::rcu_failing_chunks().store(_count);
}
#endif


// V.    Deferred reclaimer
// Combines epoch_counter + epoch_registry + retired list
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

    explicit DDeferredReclaimer(
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK)
        : m_registry(_first_chunk)
    {
        m_retired.set_scan_threshold(
            ((_first_chunk > 0) ? _first_chunk : 1) * 2);
    }

    // --- reader API ---

    // enter
    //   registers the calling thread (if not already)
    // and returns a pointer to its local epoch slot.
    // The caller should use epoch_guard with this slot.
    std::atomic<re_std::uint64_t>* register_reader() noexcept
    {
        return m_registry.register_thread();
    }

    // unregister_reader
    //   releases the calling thread's epoch slot.
    void unregister_reader(
        std::atomic<re_std::uint64_t>* _slot
    ) noexcept
    {
        m_registry.unregister_thread(_slot);
    }

    // epoch
    //   provides access to the epoch counter for
    // constructing epoch_guard objects.
    const epoch_counter& epoch() const noexcept
    {
        return m_epoch;
    }

    // registry
    //   the readers' registry: each reading thread's
    // slot, and the overflow count.
    epoch_registry& registry() noexcept
    {
        return m_registry;
    }

    const epoch_registry& registry() const noexcept
    {
        return m_registry;
    }

    // --- writer API ---

    // retire
    //   retires _ptr for deferred deletion. Advances
    // the epoch and triggers a scan if the retired
    // count exceeds the threshold.
    void retire(
        Type* _ptr
    )
    {
        const re_std::uint64_t e = m_epoch.advance();

        m_retired.retire(_ptr, e);

        if (m_retired.should_scan())
        {
            scan();
        }
    }

    // retire (custom deleter)
    void retire(
        Type*      _ptr,
        deleter_fn _deleter
    )
    {
        const re_std::uint64_t e = m_epoch.advance();

        m_retired.retire(_ptr, std::move(_deleter), e);

        if (m_retired.should_scan())
        {
            scan();
        }
    }

    // scan
    //   reclaims all retired nodes from epochs that no
    // active reader is still observing.
    // Returns the number of nodes reclaimed.
    std::size_t scan()
    {
        const re_std::uint64_t safe =
            m_registry.min_active_epoch();

        return m_retired.reclaim_if(
            [safe](
                const typename DReclaimList<Type>::entry&
                    _entry)
            {
                return (_entry.tag < safe);
            });
    }

    // force_reclaim
    //   reclaims ALL retired nodes regardless of active
    // readers. ONLY safe to call during shutdown when
    // no readers are active.
    void force_reclaim()
    {
        m_retired.force_reclaim();
    }

    // --- queries ---

    std::size_t pending() const noexcept
    {
        return m_retired.pending();
    }

    re_std::uint64_t current_epoch() const noexcept
    {
        return m_epoch.current();
    }

private:
    epoch_counter       m_epoch;
    epoch_registry      m_registry;
    DReclaimList<Type> m_retired;
};


// VI.   Rcu protected value
// Complete RCU-protected value with read / update /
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
//   Config new_cfg = /* ... */;
//   cfg.update(new ConfigValue);
//   // old value is reclaimed once all readers exit

#if !D_HAS_STD_RCU

template<typename Type>
class DRcuProtected
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the nonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DRcuProtected)

    // --- type aliases ---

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
    using concurrency_strategy_tag = rcu_strategy_tag;

    // --- reader token ---

    // DRcuReadGuard
    //   RAII token returned by read_lock(). Holds the
    // calling thread's read open until it is destroyed.
    // It moves, so read_lock() returns it at every level
    // from C++11, and it nests: a thread may take another
    // guard while one is open, and the read stays open
    // until the last of them ends. A guard is used and
    // destroyed on the thread that took it.
    class DRcuReadGuard
    {
    public:
        DRcuReadGuard(
            const DRcuReadGuard&
        ) = delete;
        DRcuReadGuard& operator=(
            const DRcuReadGuard&
        ) = delete;

        DRcuReadGuard(
            DRcuReadGuard&& _other
        ) noexcept
            : m_registry(_other.m_registry)
            , m_slot(_other.m_slot)
        {
            _other.m_registry = nullptr;
            _other.m_slot     = nullptr;
        }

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

        ~DRcuReadGuard()
        {
            end();
        }

        // overflowed
        //   whether this read holds the overflow count,
        // because its thread could get no slot.
        bool overflowed() const noexcept
        {
            return (m_registry != nullptr) && (m_slot == nullptr);
        }

    private:
        friend class DRcuProtected;

        DRcuReadGuard(
            epoch_registry&       _registry,
            epoch_registry::slot* _slot
        ) noexcept
            : m_registry(&_registry)
            , m_slot(_slot)
        {}

        void end() noexcept
        {
            if (m_slot)
            {
                epoch_registry::leave(*m_slot);
            }
            else if (m_registry)
            {
                m_registry->overflow_leave();
            }

            m_registry = nullptr;
            m_slot     = nullptr;
        }

        epoch_registry*       m_registry;  // null once moved from
        epoch_registry::slot* m_slot;      // null for an overflow read
    };

    // --- constructors ---

    //   _first_chunk is the readers' registry's first
    // chunk of slots (cfg_rcu.h); it grows past it.
    explicit DRcuProtected(
        const Type& _initial,
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK)
        : m_reclaimer(_first_chunk)
    {
        m_data.store(new Type(_initial), std::memory_order_seq_cst);
    }

    explicit DRcuProtected(
        Type&&      _initial,
        std::size_t _first_chunk = D_CFG_RCU_FIRST_CHUNK)
        : m_reclaimer(_first_chunk)
    {
        m_data.store(new Type(std::move(_initial)),
                     std::memory_order_seq_cst);
    }

    ~DRcuProtected()
    {
        // reclaim the current value
        delete m_data.load();

        // reclaim any pending retired values
        m_reclaimer.force_reclaim();
    }


    // --- reader API ---

    // read_lock
    //   enters a read-side critical section. The
    // returned guard must be kept alive for the
    // duration of the read. Any number of threads may
    // read at once, and a thread's reads nest. It never
    // fails and never waits: a thread that can get no
    // slot, because memory has run out, reads under the
    // registry's overflow count.
    DRcuReadGuard read_lock() noexcept
    {
        epoch_registry&       readers = m_reclaimer.registry();
        epoch_registry::slot* own     = readers.thread_slot();

        if (own)
        {
            epoch_registry::enter(*own, m_reclaimer.epoch());
        }
        else
        {
            readers.overflow_enter(m_reclaimer.epoch());
        }

        return DRcuReadGuard(readers, own);
    }

    // read
    //   returns a const reference to the current value.
    // MUST be called while holding a DRcuReadGuard.
    const Type& read(
        const DRcuReadGuard& /*guard*/) const noexcept
    {
        return *m_data.load(std::memory_order_seq_cst);
    }

    // --- writer API ---

    // update
    //   atomically replaces the current value with a
    // copy of _new_value. The old value is retired
    // for deferred reclamation.
    void update(
        const Type& _new_value
    )
    {
        Type* fresh = new Type(_new_value);
        Type* old   = m_data.publish(fresh, std::memory_order_seq_cst);

        m_reclaimer.retire(old);
    }

    // update (move)
    void update(
        Type&& _new_value
    )
    {
        Type* fresh = new Type(std::move(_new_value));
        Type* old   = m_data.publish(fresh, std::memory_order_seq_cst);

        m_reclaimer.retire(old);
    }

    // modify
    //   reads the current value, applies _fn to a copy,
    // and publishes the modified copy. NOT atomic with
    // respect to concurrent writers - use external
    // synchronization if multiple writers are possible.
    template<typename Fn>
    void modify(
        Fn&& _fn
    )
    {
        const Type* current = m_data.load();

        Type* fresh = new Type(*current);

        std::forward<Fn>(_fn)(*fresh);

        Type* old = m_data.publish(fresh, std::memory_order_seq_cst);

        m_reclaimer.retire(old);
    }

    // --- queries ---

    std::size_t pending_reclamation() const noexcept
    {
        return m_reclaimer.pending();
    }

    // reader_capacity
    //   the reader slots the registry holds now: its
    // first chunk, and any it has grown by.
    std::size_t reader_capacity() const noexcept
    {
        return m_reclaimer.registry().capacity();
    }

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
