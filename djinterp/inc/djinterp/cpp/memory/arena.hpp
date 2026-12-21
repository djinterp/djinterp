/*******************************************************************************
* djinterp [memory]                                                    arena.hpp
*
* The C++ face of the monotonic bump arena (c/memory/arena.h). DArena derives
* from struct dj_arena and adds no data member, so it is one: it may be passed
* to any C entry point, its layout is the C layout, and its size is asserted
* equal below. What it adds is lifetime, construction preparing the arena and
* destruction releasing it, and the two conveniences a C caller writes by
* hand each time: typed allocation, and DArenaScope, a guard over mark and
* rewind.
*   Nothing here reimplements the arena: every member forwards to arena.c.
* An offset computed in this file would be a sign that the kernel lacks
* something, not that the wrapper should grow a second implementation. So
* the kernel's reuse of the regions a reset or a rewind keeps is this face's
* too: a DArenaScope in a loop asks the source for nothing after the loop's
* first pass.
*
* HOW TO USE
* ----------
*   Make a DArena, allocate from it, and let a DArenaScope give back what a
* piece of work allocated, on every path out of it:
*
*     void render_frame(DArena& _scratch)
*     {
*         DArenaScope guard(_scratch);          // a mark
*         vertex*     verts = _scratch.create_array<vertex>(count);
*         ...
*     }                                         // the rewind
*
*   The C form is the same two calls; the guard's rewind cannot be skipped
* by an early return or an exception.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A DArena's source,
* first region and budget are its constructor's arguments.
*
* CONFIGURATION
* -------------
*   cfg_arena.h's knobs, through the kernel: D_CFG_ARENA_MARKS builds mark,
* rewind and DArenaScope; D_CFG_ARENA_OWNS builds owns; D_CFG_ARENA_AS_SOURCE
* builds as_source. Below C++11 this header is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/arena.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ARENA
    ---------
    1.  DArena
2.  THE SCOPE GUARD
    ---------------
    1.  DArenaScope
3.  THE COST LAW
    ------------
    1.  Layout
*/

#ifndef DJINTERP_MEMORY_ARENA_HPP
#define DJINTERP_MEMORY_ARENA_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <new>          // placement new
#include <type_traits>  // std::is_base_of, std::is_standard_layout
#include <utility>      // std::forward
// djinterp
#include "../djinterp.hpp"         // framework root
#include "./mem_common.hpp"        // DMemSize, DMemStatus, DMemBlock,
                                   // DMemStats, size_of, align_of
#include "./mem_source.hpp"        // DMemorySource
#include "../../c/memory/arena.h"  // the kernel


NS_DJINTERP


//==============================================================================
// 1.  THE ARENA
//==============================================================================

// 1.1    DArena
//------------------------------------------------------------------------------
// DArena
//   class: a monotonic bump allocator: a struct dj_arena with a lifetime.
// Not thread-safe, as the kernel is not: the wrapper adds no lock, so that a
// caller who needs one can see where it is.
class DArena : public ::dj_arena
{
public:
    // size_type
    //   type: the arena's byte count, the kernel's dj_mem_size.
    using size_type = DMemSize;

    /**
     * @brief Makes an arena over the configured default source; obtains no
     *        memory until the first allocation.
     */
    DArena()
    {
        ::d_arena_init(this,
                       D_NULLPTR);
    }

    /**
     * @brief Makes an arena that differs from the defaults as a
     *        configuration says.
     *
     * @note A configuration the kernel refuses leaves an arena that
     *       allocates nothing, which d_arena_is_valid reports.
     *
     * @param[in] _config  the configuration.
     */
    explicit
    DArena(
        const ::dj_arena_config& _config
    )
    {
        ::d_arena_init(this,
                       &_config);
    }

    /**
     * @brief Makes an arena over a source, with a first region's size and a
     *        budget: the common case, without a configuration at each call.
     *
     * @param[in] _source         the source regions come from.
     * @param[in] _initial_bytes  the first region's payload; 0 for the
     *                            configured default.
     * @param[in] _max_bytes      the budget on every region's payload
     *                            together; 0 for none.
     */
    explicit
    DArena(
        const ::dj_mem_source& _source,
        size_type              _initial_bytes = 0,
        size_type              _max_bytes     = 0
    )
    {
        ::dj_arena_config config = ::d_arena_config_default();

        config.source        = _source;
        config.initial_bytes = _initial_bytes;
        config.max_bytes     = _max_bytes;

        ::d_arena_init(this,
                       &config);
    }

    /**
     * @brief Makes an arena over memory the caller owns, with no source at
     *        all.
     *
     * @note A buffer too small for a region leaves an arena that allocates
     *       nothing, which d_arena_is_valid reports.
     *
     * @param[in] _buffer  the memory; it outlives the arena, which never
     *                     frees it.
     * @param[in] _bytes   its length.
     */
    DArena(
        void*     _buffer,
        size_type _bytes
    )
    {
        ::d_arena_init_buffer(this,
                              _buffer,
                              _bytes);
    }

    /**
     * @brief Gives every region back to the source.
     *
     * @note No destructor runs on anything allocated from the arena: the
     *       kernel deals in storage, and so does this.
     */
    ~DArena()
    {
        ::d_arena_release(this);
    }

    // not copyable: two arenas would give the same regions back
    D_DELETED_FN(DArena(const DArena& _other))

    D_DELETED_FN(DArena& operator=(const DArena& _other))

    /**
     * @brief Takes another arena's regions, leaving it empty and usable.
     *
     * @note A byte-wise steal, which is sound because the kernel's struct
     *       holds no pointer to itself: its regions point at each other,
     *       never back at the arena.
     *
     * @param[in,out] _other  the arena taken from.
     * @pre no allocator draws from `_other` through as_source: that source
     *      names `_other`, not this arena.
     * @post `_other` holds no region; what it handed out is this arena's.
     */
    DArena(
        DArena&& _other
    ) D_NOEXCEPT
    {
        static_cast< ::dj_arena& >(*this) = static_cast< ::dj_arena& >(_other);

        ::d_arena_init(&_other,
                       D_NULLPTR);
    }

    /**
     * @brief Gives this arena's regions back, then takes another's.
     *
     * @param[in,out] _other  the arena taken from.
     * @pre as for the move constructor.
     * @post every pointer this arena handed out is invalid; `_other` holds no
     *       region, and what it handed out is this arena's.
     * @return this arena.
     */
    D_INLINE
    DArena& operator=(
        DArena&& _other
    ) D_NOEXCEPT
    {
        // a self-move changes nothing
        if (this != &_other)
        {
            ::d_arena_release(this);

            static_cast< ::dj_arena& >(*this) =
                static_cast< ::dj_arena& >(_other);

            ::d_arena_init(&_other,
                           D_NULLPTR);
        }

        return *this;
    }

    /**
     * @brief Allocates raw bytes.
     *
     * @param[in] _bytes  the size; 0 gives `D_NULLPTR`.
     * @param[in] _align  the alignment, a power of two; 0 for the default.
     * @return the bytes, or `D_NULLPTR` when the arena cannot serve them.
     */
    D_INLINE
    void* allocate(
        size_type _bytes,
        size_type _align = 0
    )
    {
        return ::d_arena_allocate(this,
                                  _bytes,
                                  _align);
    }

    /**
     * @brief Allocates raw bytes, and says why when it cannot.
     *
     * @param[in]  _bytes  the size; not 0.
     * @param[in]  _align  the alignment, a power of two; 0 for the default.
     * @param[out] _out    the block, or the empty block on failure.
     * @return the kernel's status: as d_arena_allocate_ex.
     */
    D_INLINE
    DMemStatus allocate_ex(
        size_type  _bytes,
        size_type  _align,
        DMemBlock& _out
    )
    {
        return ::d_arena_allocate_ex(this,
                                     _bytes,
                                     _align,
                                     &_out);
    }

    /**
     * @brief Allocates storage for one Type, sized and aligned for it; no
     *        constructor runs (create runs one).
     *
     * @return the storage, or `D_NULLPTR` when the arena cannot serve it.
     */
    template<typename Type>
    D_INLINE
    Type* allocate_object()
    {
        return static_cast<Type*>(::d_arena_allocate(this,
                                                     size_of<Type>::value,
                                                     align_of<Type>::value));
    }

    /**
     * @brief Allocates storage for `_count` objects of Type; the product is
     *        checked by the kernel, which is the reason to route through it.
     *
     * @param[in] _count  the objects.
     * @return the storage, or `D_NULLPTR` when the product overflows or the
     *         arena cannot serve it.
     */
    template<typename Type>
    D_INLINE
    Type* allocate_array(
        size_type _count
    )
    {
        return static_cast<Type*>(
            ::d_arena_allocate_array(this,
                                     _count,
                                     size_of<Type>::value,
                                     align_of<Type>::value));
    }

    /**
     * @brief Allocates and constructs one Type from `_args`.
     *
     * @warning The arena never destroys the object: it keeps no record of
     *          what it handed out, and a reset forgets. Make here a type
     *          whose destruction does nothing, or destroy it before the
     *          rewind; that is the arena's central trade, and this does not
     *          paper over it.
     *
     * @param[in] _args  the constructor's arguments.
     * @return the object, or `D_NULLPTR` when the arena cannot serve it.
     */
    template<typename    Type,
             typename... Args>
    D_INLINE
    Type* create(
        Args&&... _args
    )
    {
        void* const storage = ::d_arena_allocate(this,
                                                 size_of<Type>::value,
                                                 align_of<Type>::value);

        // nothing to construct in
        if (!storage)
        {
            return D_NULLPTR;
        }

        return new (storage) Type(std::forward<Args>(_args)...);
    }

    /**
     * @brief Allocates `_count` objects of Type and value-initializes each.
     *
     * @warning As create: the arena never destroys them.
     *
     * @param[in] _count  the objects.
     * @return the array, or `D_NULLPTR` when the arena cannot serve it.
     */
    template<typename Type>
    D_INLINE
    Type* create_array(
        size_type _count
    )
    {
        Type* const array = allocate_array<Type>(_count);

        // nothing to construct in
        if (!array)
        {
            return D_NULLPTR;
        }

        // each object in turn
        for (size_type index = 0; index < _count; ++index)
        {
            new (static_cast<void*>(array + index)) Type();
        }

        return array;
    }

    /**
     * @brief Copies a range of bytes into the arena.
     *
     * @param[in] _source  the bytes; `D_NULLPTR` gives `D_NULLPTR`.
     * @param[in] _bytes   how many; 0 gives `D_NULLPTR`.
     * @param[in] _align   the alignment, a power of two; 0 for the default.
     * @return the copy, or `D_NULLPTR` when the arena cannot serve it.
     */
    D_INLINE
    void* duplicate(
        const void* _source,
        size_type   _bytes,
        size_type   _align = 0
    )
    {
        return ::d_arena_duplicate(this,
                                   _source,
                                   _bytes,
                                   _align);
    }

    /**
     * @brief Copies a null-terminated string into the arena, terminator and
     *        all.
     *
     * @param[in] _text  the string; `D_NULLPTR` gives `D_NULLPTR`.
     * @return the copy, or `D_NULLPTR` when the arena cannot serve it.
     */
    D_INLINE
    char* duplicate_string(
        const char* _text
    )
    {
        return ::d_arena_duplicate_string(this,
                                          _text);
    }

    /**
     * @brief Takes back every byte and keeps the regions, which serve the
     *        allocations that follow before the source is asked again.
     *
     * @post every pointer the arena handed out, and every mark taken from
     *       it, is invalid.
     */
    D_INLINE
    void reset()
    {
        ::d_arena_reset(this);

        return;
    }

    /**
     * @brief Gives every region but the first back to the source, then
     *        resets: for an arena that spiked once and will not again.
     *
     * @post as reset; the arena holds one region at most.
     */
    D_INLINE
    void trim()
    {
        ::d_arena_trim(this);

        return;
    }

    /**
     * @brief Gives every region back to the source.
     *
     * @post as reset; the arena holds no region.
     */
    D_INLINE
    void release()
    {
        ::d_arena_release(this);

        return;
    }

#if (D_INTERNAL_ARENA_MARKS == 1)
    /**
     * @brief The arena's position, to rewind to later.
     *
     * @return the mark.
     */
    D_INLINE
    ::dj_arena_mark mark() const
    {
        return ::d_arena_mark_get(this);
    }

    /**
     * @brief Returns the arena to a mark; the regions filled since are kept,
     *        empty, for the allocations that follow.
     *
     * @param[in] _mark  a mark taken from this arena since its last reset,
     *                   and not invalidated by a rewind to an earlier mark.
     * @post every pointer allocated since the mark, and every mark taken
     *       since it, is invalid.
     * @return the kernel's status: as d_arena_rewind.
     */
    D_INLINE
    DMemStatus rewind(
        ::dj_arena_mark _mark
    )
    {
        return ::d_arena_rewind(this,
                                _mark);
    }
#endif  // D_INTERNAL_ARENA_MARKS

    /**
     * @brief The bytes handed out, guard bands and padding included.
     *
     * @return the bytes.
     */
    D_INLINE
    size_type used() const
    {
        return ::d_arena_used(this);
    }

    /**
     * @brief The payload bytes of every region held, the kept ones included.
     *
     * @return the bytes.
     */
    D_INLINE
    size_type capacity() const
    {
        return ::d_arena_capacity(this);
    }

    /**
     * @brief The largest request served without asking the source for more:
     *        the larger of the bytes left in the cursor's region and the
     *        largest region kept ahead of it.
     *
     * @return the bytes, an upper bound: padding and guard bands are not
     *         deducted.
     */
    D_INLINE
    size_type remaining() const
    {
        return ::d_arena_remaining(this);
    }

    /**
     * @brief The regions held, the kept ones included.
     *
     * @return the count.
     */
    D_INLINE
    size_type region_count() const
    {
        return ::d_arena_region_count(this);
    }

#if (D_INTERNAL_ARENA_OWNS == 1)
    /**
     * @brief Whether a pointer lies in memory this arena hands out: a walk
     *        of the regions, a diagnostic and not a hot-path call.
     *
     * @param[in] _ptr  the pointer.
     * @return `true` when it lies in a region's payload.
     */
    D_INLINE
    bool owns(
        const void* _ptr
    ) const
    {
        return ::d_arena_owns(this,
                              _ptr);
    }
#endif  // D_INTERNAL_ARENA_OWNS

    /**
     * @brief The accounting, or a zeroed block where the build keeps none.
     *
     * @return the copy.
     */
    D_INLINE
    DMemStats stats() const
    {
        DMemStats out = DMemStats();

        ::d_arena_stats(this,
                        &out);

        return out;
    }

#if (D_INTERNAL_ARENA_AS_SOURCE == 1)
    /**
     * @brief This arena presented as a byte source, for a pool or another
     *        arena to draw its blocks from.
     *
     * @pre this arena outlives every allocator that draws from it, and is
     *      not moved while one does.
     * @return the source.
     */
    D_INLINE
    DMemorySource as_source()
    {
        return DMemorySource(::d_arena_as_source(this));
    }
#endif  // D_INTERNAL_ARENA_AS_SOURCE
};


//==============================================================================
// 2.  THE SCOPE GUARD
//==============================================================================

#if (D_INTERNAL_ARENA_MARKS == 1)

// 2.1    DArenaScope
//------------------------------------------------------------------------------
// DArenaScope
//   class: takes a mark when made and rewinds to it when destroyed, so that an
// arena is a stack whose unwinding no early return, break or exception can
// skip. Scopes nest, as marks do. A scope in a loop gives back each pass's
// bytes, and the regions they filled serve the next pass.
class DArenaScope
{
public:
    /**
     * @brief Marks an arena's position.
     *
     * @param[in,out] _arena  the arena; it outlives the scope.
     */
    explicit
    DArenaScope(
        DArena& _arena
    )
        : m_arena(&_arena),
          m_mark(_arena.mark())
    {}

    /**
     * @brief Rewinds to the mark, unless dismissed.
     *
     * @note No destructor runs on anything allocated inside the scope, for
     *       the reason DArena::create gives. A rewind the kernel refuses, a
     *       foreign mark where marks are validated, changes nothing, and a
     *       destructor has no one to tell.
     */
    ~DArenaScope()
    {
        // a dismissed scope keeps what it allocated
        if (m_arena)
        {
            (void)m_arena->rewind(m_mark);
        }
    }

    // not copyable: two guards would rewind the one mark
    D_DELETED_FN(DArenaScope(const DArenaScope& _other))

    D_DELETED_FN(DArenaScope& operator=(const DArenaScope& _other))

    /**
     * @brief Abandons the rewind, so what the scope allocated outlives it:
     *        for a scope that produced the result rather than scratch.
     */
    D_INLINE
    void dismiss()
    {
        m_arena = D_NULLPTR;

        return;
    }

private:
    DArena*         m_arena;  // the arena; null once dismissed
    ::dj_arena_mark m_mark;   // the position to rewind to
};

#endif  // D_INTERNAL_ARENA_MARKS


//==============================================================================
// 3.  THE COST LAW
//==============================================================================

// 3.1    Layout
//------------------------------------------------------------------------------
//   the face adds nothing to the kernel's struct and is laid out as it is, so
// a DArena is a dj_arena wherever the C API takes one.
D_STATIC_ASSERT(sizeof(DArena) == sizeof(::dj_arena),
                "DArena must add nothing to dj_arena");

D_STATIC_ASSERT((std::is_base_of< ::dj_arena, DArena>::value),
                "DArena must derive from the C kernel, not mirror it");

D_STATIC_ASSERT(std::is_standard_layout< ::dj_arena>::value,
                "dj_arena must remain standard-layout for the wrapper to be "
                "layout-compatible with it");

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MEMORY_ARENA_HPP
