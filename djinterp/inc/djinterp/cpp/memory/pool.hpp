/*******************************************************************************
* djinterp [memory]                                                     pool.hpp
*
* C++ face of the fixed-slot pool.
*   `DRawPool` DERIVES from dj_pool and adds no data members. `DPool<T>` derives
* from DRawPool and adds no data members either - it supplies sizeof(T) and
* alignof(T) as compile-time constants and layers object lifetime on top of
* the kernel's raw slots. Both sizes are asserted equal to sizeof(dj_pool)
* below.
*   THE TEMPLATE IS NOTATION, NOT SEMANTICS. DPool<T> computes its slot
* geometry at translation time; dj_pool computes the same geometry at run time
* from the same functions. That is the framework's phase distinction working
* as designed (AGENT_README.md section 8): C++ computes EARLIER, never
* DIFFERENTLY. One compiled kernel serves every element type in the program,
* which is exactly what a template-per-type implementation cannot do.
*   What the typed face adds that the kernel cannot is object lifetime. The
* kernel deals in raw aligned storage and will never run a constructor or a
* destructor, because it does not know what a slot holds. DPool<T> does, so
* create() placement-news and destroy() calls the destructor before returning
* the slot. That is the one genuine capability difference between the two
* faces, and it is why this file exists at all.
*   DPoolHandle<T> is dj_pool_handle with a phantom type parameter. It adds no
* bytes - asserted - and buys the thing an untyped handle cannot: a handle
* from one pool cannot be silently resolved against another pool of a
* different element type.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*
* HOW TO USE
* ----------
*   Include it, or memory.hpp. Prepare a DRawPool, or a DPool<T> for slots of
* one type, from a configuration, then take and give back slots, or handles.
*
* OPTIONS
* -------
*   The pool's configuration: its slot size, source, limits and release policy
* (D_POOL_POLICY_MONOTONIC, _FREE_LIST or _GENERATIONAL).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are
* cfg_pool.h's, as pool.h reads them.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/pool.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RAW POOL
    ------------
    1.  Construction, move and destruction
    2.  Acquisition and release
    3.  Observers
    4.  Implementation
2.  TYPED HANDLES
    -------------
3.  THE TYPED POOL
    --------------
    1.  Construction
    2.  Raw slots
    3.  Object lifetime
    4.  Handles
    5.  Implementation
4.  THE COST LAW
    ------------
*/

#ifndef DJINTERP_MEMORY_POOL_HPP
#define DJINTERP_MEMORY_POOL_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <new>          // placement new
#include <type_traits>  // std::is_base_of
#include <utility>      // std::forward
// djinterp
#include "../djinterp.hpp"        // framework root
#include "./mem_common.hpp"       // DMemSize, DMemStatus, DMemBlock
#include "../../c/memory/pool.h"  // dj_pool_handle, dj_pool, dj_mem_source


NS_DJINTERP


//==============================================================================
// 1.  THE RAW POOL
//==============================================================================

// DRawPool
//   class: an untyped fixed-slot allocator. Derives from dj_pool and adds no
// state; every operation forwards to the C kernel.
//   Use this directly when the slot size is not known until run time - a
// pool of records whose width comes from a schema, say. Use DPool<T> when the
// type is known, which is most of the time.
class DRawPool : public ::dj_pool
{
public:

    using size_type  = DMemSize;
    using index_type = ::dj_pool_index;

    // 1.1    Construction, move and destruction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a pool of slots of a size and an alignment.
     *
     * @param[in] _slot_size   the bytes a slot holds.
     * @param[in] _slot_align  the slots' alignment; 0 for the natural one.
     * @param[in] _release     the release policy; a free list unless given.
     */
    explicit D_INLINE
    DRawPool(
        size_type        _slot_size,
        size_type        _slot_align = 0,
        ::dj_pool_policy _release = D_POOL_POLICY_FREE_LIST
    )
    {
        ::dj_pool_config config = ::d_pool_config_default(_slot_size,
                                                          _slot_align);

        config.policy = _release;

        ::d_pool_init(this,
                      &config);
    }

    /**
     * @brief Constructs a pool from a full configuration: every knob at once.
     *
     * @param[in] _config  the configuration; read, not kept.
     *
     * For the caller who needs a source, a block size, or a ceiling.
     */
    explicit D_INLINE
    DRawPool(
        const ::dj_pool_config& _config
    )
    {
        ::d_pool_init(this,
                      &_config);
    }

    /**
     * @brief Returns every block to the source.
     *
     * @warning Runs NO destructors on anything the pool held: the kernel deals
     *          in raw storage. DPool<T> is the face that knows better.
     */
    D_INLINE
    ~DRawPool()
    {
        ::d_pool_release(this);
    }

    DRawPool(
        const DRawPool& _other
    ) = delete;
    DRawPool& operator=(
        const DRawPool& _other
    ) = delete;

    /**
     * @brief Takes over another pool's blocks, leaving it empty.
     *
     * @param[in,out] _other  the pool to move from; empty afterwards, and safe
     *                        to reuse.
     *
     * DRawPool (move) constructor: takes over another pool's blocks, leaving it
     * empty. A byte-wise steal is correct here for the same reason it is for
     * the arena: the kernel struct holds no pointers back to itself. Its blocks
     * point at each other and the block table points at them, and none of that
     * changes when the struct moves.
     */
    D_INLINE
    DRawPool(
        DRawPool&& _other
    ) noexcept
    {
        static_cast< ::dj_pool& >(*this) = static_cast< ::dj_pool& >(_other);
        d_internal_clear(_other);
    }

    /**
     * @brief Releases this pool's blocks and takes over another's, leaving it
     *        empty.
     *
     * @param[in,out] _other  the pool to move from; empty afterwards, and safe
     *                        to reuse.
     * @return `*this`.
     *
     * A self-move leaves the pool as it was.
     */
    D_INLINE
    DRawPool& operator=(
        DRawPool&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            ::d_pool_release(this);
            static_cast< ::dj_pool& >(*this) =
                static_cast< ::dj_pool& >(_other);
            d_internal_clear(_other);
        }

        return *this;
    }

    // 1.2    Acquisition and release
    //--------------------------------------------------------------------------
    /**
     * @brief Takes one slot's worth of raw storage.
     *
     * @return the slot, or `NULL` when the pool cannot grow.
     */
    D_INLINE
    void* acquire()
    {
        return ::d_pool_acquire(this);
    }

    /**
     * @brief Takes one slot, reporting why a failure failed.
     *
     * @param[out] _out  receives the slot's block; empty on failure.
     * @return D_MEM_OK, or the reason the pool could not serve.
     */
    D_INLINE
    DMemStatus acquire_ex(
        DMemBlock& _out
    )
    {
        return ::d_pool_acquire_ex(this,
                                   &_out);
    }

    /**
     * @brief Returns one slot.
     *
     * @param[in] _slot  the slot; must be one this pool vended.
     * @return D_MEM_OK; D_MEM_ERR_UNSUPPORTED on a monotonic pool rather than
     *         pretending to have freed anything.
     */
    D_INLINE
    DMemStatus release_slot(
        void* _slot
    )
    {
        return ::d_pool_release_slot(this,
                                     _slot);
    }

    /**
     * @brief Ensures room for at least a number of slots in total.
     *
     * @warning Allocates, where the pool has fewer.
     *
     * @param[in] _slots  the slots wanted in total.
     * @return D_MEM_OK, or the reason the room could not be had.
     */
    D_INLINE
    DMemStatus reserve(
        index_type _slots
    )
    {
        return ::d_pool_reserve(this,
                                _slots);
    }

    /**
     * @brief Reclaims every slot, keeping the blocks for reuse.
     *
     * @warning On a generational pool this also advances every counter, so
     *          every outstanding handle becomes stale.
     */
    D_INLINE
    void reset()
    {
        ::d_pool_reset(this);

        return;
    }

    /**
     * @brief Returns every block to the source.
     *
     * @warning Every slot this pool vended is invalid afterwards.
     */
    D_INLINE
    void release()
    {
        ::d_pool_release(this);

        return;
    }

    // 1.3    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Gives how many slots are taken; it cannot fail.
     *
     * @return the count.
     */
    D_INLINE
    index_type size() const
    {
        return ::d_pool_size(this);
    }

    /**
     * @brief Gives how many slots the pool holds, taken or free; it cannot
     *        fail.
     *
     * @return the count.
     */
    D_INLINE
    index_type capacity() const
    {
        return ::d_pool_capacity(this);
    }

    /**
     * @brief Gives how many slots are free to take without growing; it cannot
     *        fail.
     *
     * @return the count.
     */
    D_INLINE
    index_type available() const
    {
        return ::d_pool_available(this);
    }

    /**
     * @brief Says whether no slot is taken; it cannot fail.
     *
     * @return `true` when size() is 0.
     */
    D_INLINE
    bool empty() const
    {
        return (::d_pool_size(this) == 0);
    }

    /**
     * @brief Gives the bytes a caller may use in one slot; it cannot fail.
     *
     * @return the size.
     */
    D_INLINE
    size_type slot_size() const
    {
        return ::d_pool_slot_size(this);
    }

    /**
     * @brief Gives the alignment every slot keeps; it cannot fail.
     *
     * @return the alignment, in bytes.
     */
    D_INLINE
    size_type slot_align() const
    {
        return ::d_pool_slot_align(this);
    }

    /**
     * @brief Gives how many blocks the pool holds from its source; it cannot
     *        fail.
     *
     * @return the count.
     */
    D_INLINE
    size_type block_count() const
    {
        return ::d_pool_block_count(this);
    }

    /**
     * @brief The honest cost of the pool, including per-block headers and the
     *        block table.
     *
     * @return the bytes.
     *
     * As distinct from capacity times slot size, which omits exactly the
     * overhead a caller weighing the pool wants to see.
     */
    D_INLINE
    size_type bytes_allocated() const
    {
        return ::d_pool_bytes_allocated(this);
    }

    /**
     * @brief The fraction of the pool's capacity in use.
     *
     * @return a value from 0 to 1; 0 for a pool with no capacity.
     */
    D_INLINE
    double utilization() const
    {
        return ::d_pool_utilization(this);
    }

    /**
     * @brief The pool's accounting.
     *
     * @return the accounting.
     */
    D_INLINE
    DMemStats stats() const
    {
        DMemStats out;  // filled by d_pool_stats

        ::d_pool_stats(this,
                       &out);

        return out;
    }

#if (D_INTERNAL_POOL_OWNS == 1)
    /**
     * @brief Says whether a pointer is one of this pool's slots.
     *
     * @param[in] _slot  the pointer.
     * @return true when it is.
     */
    D_INLINE
    bool owns(
        const void* _slot
    ) const
    {
        return ::d_pool_owns(this,
                             _slot);
    }
#endif

private:
    // 1.4    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief Leaves a moved-from pool in a state that is safe to destroy and
     *        safe to reuse.
     *
     * @param[in,out] _pool  the pool moved from.
     *
     * Re-initializing through the kernel is deliberate: zeroing the struct by
     * hand here would be this file deciding what the empty state is, which is
     * the kernel's business.
     */
    static D_INLINE
    void d_internal_clear(
        DRawPool& _pool
    )
    {
        ::dj_pool_config config = ::d_pool_config_default(_pool.payload,
                                                          _pool.align);

        ::d_pool_init(&_pool,
                      &config);

        return;
    }
};

#if (D_INTERNAL_POOL_GENERATIONAL == 1)


//==============================================================================
// 2.  TYPED HANDLES
//==============================================================================

// DPoolHandle
//   struct: a generation-checked reference to a slot holding a Type. The
// type parameter is PHANTOM: it adds no bytes - asserted below - and exists
// so that a handle into one pool cannot be resolved against a pool of a
// different element type without a diagnostic.
template<typename Type>
struct DPoolHandle : ::dj_pool_handle
{
    using element_type = Type;

    /**
     * @brief Constructs the null handle, which never resolves.
     */
    D_INLINE
    DPoolHandle()
        : ::dj_pool_handle(::d_pool_handle_null())
    {}

    /**
     * @brief Wraps a handle produced by the kernel.
     *
     * @param[in] _handle  the handle; copied.
     */
    D_INLINE
    DPoolHandle(
        const ::dj_pool_handle& _handle
    )
        : ::dj_pool_handle(_handle)
    {}

    /**
     * @brief Says whether this handle names no slot.
     *
     * @return true for the null handle.
     */
    D_INLINE
    bool is_null() const
    {
        return ::d_pool_handle_is_null(*this);
    }

    /**
     * @brief Says whether two handles name the same slot on the same turn.
     *
     * @param[in] _other  the other handle.
     * @return true when they do.
     *
     * A stale handle therefore never equals the live one that replaced it,
     * which is the comparison a caller wants.
     */
    D_INLINE
    bool operator==(
        const DPoolHandle& _other
    ) const
    {
        return ( (index == _other.index) &&
                 (generation == _other.generation) );
    }

    /**
     * @brief Says whether two handles differ, as operator== does not hold.
     *
     * @param[in] _other  the other handle.
     * @return true when they do.
     */
    D_INLINE
    bool operator!=(
        const DPoolHandle& _other
    ) const
    {
        return !(*this == _other);
    }
};

#endif  // D_INTERNAL_POOL_GENERATIONAL


//==============================================================================
// 3.  THE TYPED POOL
//==============================================================================

// DPool
//   class: a fixed-slot allocator for objects of Type under release policy
// Policy. Derives from DRawPool and adds no state; it supplies the geometry
// and the policy at translation time and layers object lifetime on the
// kernel's raw slots.
//
//   WHY THE POLICY IS A TEMPLATE PARAMETER AND NOT A CONSTRUCTOR ARGUMENT.
// The kernel carries the policy as a runtime field, which is right for C: one
// compiled implementation has to serve every policy. But the facts that follow
// from the policy - whether a slot can be released individually, whether the
// pool sweeps generations - are what the strategy layer above publishes as
// `static constexpr`, and a runtime field cannot produce a constant.
//   Lifting it to a template parameter is the phase distinction again, and it
// costs nothing: the parameter is not a member, the kernel field is still set
// from it at construction, and both languages arrive at the same value. C++
// simply arrives EARLIER.
template<typename Type,
         ::dj_pool_policy Policy = D_POOL_POLICY_FREE_LIST>
class DPool : public DRawPool
{
public:

    using element_type = Type;
    using pointer      = Type*;

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    using handle_type  = DPoolHandle<Type>;
#endif

    // slot_bytes / slot_alignment
    //   constant: the geometry the kernel will compute, computed HERE at
    // translation time. Identical numbers, earlier - which is the whole
    // claim this face makes.
    static D_CONSTEXPR const DMemSize slot_bytes     = size_of<Type>::value;
    static D_CONSTEXPR const DMemSize slot_alignment = align_of<Type>::value;

    // policy
    //   constant: the release policy, available at translation time. The
    // strategy layer reads this rather than the kernel's field.
    static D_CONSTEXPR const ::dj_pool_policy policy = Policy;

    // 3.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a pool of Type over the configured default source.
     */
    D_INLINE
    DPool()
        : DRawPool(slot_bytes,
                   slot_alignment,
                   Policy)
    {}

    /**
     * @brief Constructs a pool of Type over a named source.
     *
     * @param[in] _source           the source of blocks.
     * @param[in] _slots_per_block  the slots a block holds; 0 for the default.
     * @param[in] _max_slots        the most slots the pool may hold; 0 for no
     *                              limit.
     */
    explicit D_INLINE
    DPool(
        const ::dj_mem_source& _source,
        ::dj_pool_index        _slots_per_block = 0,
        ::dj_pool_index        _max_slots       = 0
    )
        : DRawPool(make_config(_source,
                               _slots_per_block,
                               _max_slots,
                               Policy))
    {}

    // 3.2    Raw slots
    //--------------------------------------------------------------------------
    /**
     * @brief Takes raw, UNCONSTRUCTED storage for one Type.
     *
     * @return the storage, or `NULL` when the pool cannot grow.
     */
    D_INLINE
    pointer acquire()
    {
        return static_cast<pointer>(DRawPool::acquire());
    }

    // 3.3    Object lifetime
    //--------------------------------------------------------------------------
    /**
     * @brief Takes a slot and constructs a Type in it.
     *
     * @tparam Args  the constructor's argument types.
     * @param[in] _args  the constructor's arguments, forwarded.
     * @return the object, or `NULL` when the pool is full, in which case
     *         nothing was constructed.
     */
    template<typename... Args>
    D_INLINE
    pointer create(
        Args&&... _args
    )
    {
        void* storage = DRawPool::acquire();

        if (!storage)
        {
            return nullptr;
        }

        return new (storage) Type(std::forward<Args>(_args)...);
    }

    /**
     * @brief Destroys an object and returns its slot.
     *
     * @param[in,out] _object  the object; must be one this pool created.
     * @return D_MEM_OK, or the kernel's reason the slot could not be returned.
     *
     * The destructor runs BEFORE the slot is recycled, which is the whole
     * reason this is not just release_slot: the kernel cannot know a slot holds
     * an object, so if this face did not run the destructor nothing would.
     */
    D_INLINE
    DMemStatus destroy(
        pointer _object
    )
    {
        if (!_object)
        {
            return D_MEM_OK;
        }

        _object->~Type();

        return DRawPool::release_slot(static_cast<void*>(_object));
    }

#if (D_INTERNAL_POOL_GENERATIONAL == 1)

    // 3.4    Handles
    //--------------------------------------------------------------------------
    /**
     * @brief Takes a slot, constructs a Type in it, and returns a
     *        generation-checked handle.
     *
     * @tparam Args  the constructor's argument types.
     * @param[in] _args  the constructor's arguments, forwarded.
     * @return the handle, or the null handle when the pool is full, in which
     *         case nothing was constructed.
     *
     * UNLIKE A POINTER, the result is safe to store across a destroy: resolving
     * it afterwards yields `NULL` rather than the next occupant.
     */
    template<typename... Args>
    D_INLINE
    handle_type create_handle(
        Args&&... _args
    )
    {
        ::dj_pool_handle raw;  // filled by d_pool_acquire_handle

        if (::d_pool_acquire_handle(this,
                                    &raw) != D_MEM_OK)
        {
            return handle_type();
        }

        void* const storage = ::d_pool_resolve(this,
                                               raw);

        if (!storage)
        {
            return handle_type();
        }

        new (storage) Type(std::forward<Args>(_args)...);

        return handle_type(raw);
    }

    /**
     * @brief The object a handle names.
     *
     * @param[in] _handle  the handle.
     * @return the object, or `NULL` when the handle is null, foreign, or stale.
     */
    D_INLINE
    pointer resolve(
        handle_type _handle
    ) const
    {
        return static_cast<pointer>(::d_pool_resolve(this,
                                                     _handle));
    }

    /**
     * @brief Says whether a handle still names the object it was issued for.
     *
     * @param[in] _handle  the handle.
     * @return true when it does.
     */
    D_INLINE
    bool is_live(
        handle_type _handle
    ) const
    {
        return ::d_pool_handle_is_live(this,
                                       _handle);
    }

    /**
     * @brief Destroys the object a handle names and returns its slot.
     *
     * @param[in] _handle  the handle.
     * @return D_MEM_OK; D_MEM_ERR_STALE rather than double-destroying when the
     *         handle has already been spent.
     */
    D_INLINE
    DMemStatus destroy_handle(
        handle_type _handle
    )
    {
        pointer object = resolve(_handle);

        if (!object)
        {
            return D_MEM_ERR_STALE;
        }

        object->~Type();

        return ::d_pool_release_handle(this,
                                       _handle);
    }
#endif  // D_INTERNAL_POOL_GENERATIONAL

private:
    // 3.5    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief Assembles a kernel configuration for this element type.
     *
     * @param[in] _source           the source of blocks.
     * @param[in] _slots_per_block  the slots a block holds; 0 for the default.
     * @param[in] _max_slots        the most slots the pool may hold; 0 for no
     *                              limit.
     * @param[in] _release          the release policy.
     * @return the configuration.
     */
    static D_INLINE
    ::dj_pool_config make_config(
        const ::dj_mem_source& _source,
        ::dj_pool_index        _slots_per_block,
        ::dj_pool_index        _max_slots,
        ::dj_pool_policy       _release
    )
    {
        ::dj_pool_config config = ::d_pool_config_default(slot_bytes,
                                                          slot_alignment);

        config.source          = _source;
        config.slots_per_block = _slots_per_block;
        config.max_slots       = _max_slots;
        config.policy         = _release;

        return config;
    }
};


//==============================================================================
// 4.  THE COST LAW
//==============================================================================
//   every wrapper in this file adds zero bytes, and says so in a form the
// compiler checks. The framework's own history is the argument for making
// these assertions rather than conventions: a wrapper that silently stopped
// deriving from its kernel once shipped, and only a test would have caught it.

D_STATIC_ASSERT(sizeof(DRawPool) == sizeof(::dj_pool),
                "DRawPool must add nothing to dj_pool");

D_STATIC_ASSERT((std::is_base_of< ::dj_pool, DRawPool>::value),
                "DRawPool must derive from the C kernel, not mirror it");

D_STATIC_ASSERT(std::is_standard_layout< ::dj_pool>::value,
                "dj_pool must remain standard-layout for the wrapper to be "
                "layout-compatible with it");

//   the typed face is checked over several unrelated element types, because a
// template that added a member would do so per instantiation and a single
// witness could miss it.
D_STATIC_ASSERT(sizeof(DPool<char>) == sizeof(::dj_pool),
                "DPool<char> must add nothing to dj_pool");
D_STATIC_ASSERT(sizeof(DPool<double>) == sizeof(::dj_pool),
                "DPool<double> must add nothing to dj_pool");
D_STATIC_ASSERT(sizeof(DPool<void*>) == sizeof(::dj_pool),
                "DPool<void*> must add nothing to dj_pool");

//   the policy parameter must not cost bytes either: it selects behaviour at
// translation time and is written into the kernel's existing field, never
// stored a second time.
D_STATIC_ASSERT((sizeof(DPool<char, D_POOL_POLICY_MONOTONIC>) ==
                 sizeof(::dj_pool)),
                "the policy parameter must not add a member");
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
D_STATIC_ASSERT((sizeof(DPool<char, D_POOL_POLICY_GENERATIONAL>) ==
                 sizeof(::dj_pool)),
                "the policy parameter must not add a member");
#endif

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
D_STATIC_ASSERT(sizeof(DPoolHandle<char>) == sizeof(::dj_pool_handle),
                "DPoolHandle must be a phantom type: no bytes over the kernel "
                "handle");
D_STATIC_ASSERT(sizeof(DPoolHandle<double>) == sizeof(::dj_pool_handle),
                "DPoolHandle must be a phantom type: no bytes over the kernel "
                "handle");
#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_POOL_HPP
