/*******************************************************************************
* djinterp [memory]                                               mem_source.hpp
*
* C++ face of the upstream byte-source protocol.
*   `DMemorySource` DERIVES from dj_mem_source and adds no members, so it IS
* one and may be passed to any C entry point with no conversion. What it adds
* is that a default-constructed one is the well-defined UNSET source rather
* than two indeterminate pointers - which is the single most likely way to
* misuse the C struct, and the only thing a C++ face can fix about it.
*   `DBufferSource` and `DCountingSource` are HOLDERS, not wrappers: each owns
* the state block the C protocol requires and hands out a source bound to it,
* so the state cannot outlive its source or the source its state. They are
* therefore exempt from the cost law by construction, and say so below.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*
* HOW TO USE
* ----------
*   The heapless entry point: a buffer source over a static array, handed to
* an arena.
*
*     static char   storage[65536];
*     DBufferSource bytes(storage);
*     DArena        scratch(bytes.source());
*
* Nothing in that program calls malloc, and no configuration knob is needed to
* arrange it.
*
* OPTIONS
* -------
*   The source itself: an allocator draws from whichever source it is given when
* it is prepared.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are
* cfg_mem_source.h's, as mem_source.h reads them.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/mem_source.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MEMORY SOURCE
    -----------------
    1.  Construction, validity and naming
    2.  Allocation, release and capacity
    3.  Factories
2.  THE BUFFER SOURCE
    -----------------
3.  THE COUNTING SOURCE
    -------------------
4.  THE COST LAW
    ------------
*/

#ifndef DJINTERP_MEMORY_MEM_SOURCE_HPP
#define DJINTERP_MEMORY_MEM_SOURCE_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_standard_layout
// djinterp
#include "../djinterp.hpp"              // framework root
#include "./mem_common.hpp"             // DMemSize, DMemStats
#include "../../c/memory/mem_source.h"  // dj_mem_source, dj_mem_buffer_source


NS_DJINTERP


//==============================================================================
// 1.  THE MEMORY SOURCE
//==============================================================================

// DMemorySource
//   class: a byte source. Derives from the C struct and adds NO members, so
// it IS a dj_mem_source and may be passed to any C entry point by slicing -
// which is not a hazard here but the mechanism, since the base carries all the
// state and the derived part carries none.
//   What it adds is that a default-constructed one is the well-defined UNSET
// source rather than two indeterminate pointers, which is the single most
// likely way to misuse the C struct.
class DMemorySource : public ::dj_mem_source
{
public:
    // 1.1    Construction, validity and naming
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs the unset source, which resolves to the configured
     *        default wherever an allocator is handed one.
     */
    D_INLINE
    DMemorySource()
        : ::dj_mem_source()
    {
        static_cast< ::dj_mem_source& >(*this) = ::d_mem_source_none();
    }

    /**
     * @brief Wraps a source produced by a C factory.
     *
     * @param[in] _source  the source; copied.
     */
    D_INLINE
    DMemorySource(
        const ::dj_mem_source& _source
    )
        : ::dj_mem_source(_source)
    {}

    /**
     * @brief Says whether this source can be drawn from.
     *
     * @return true when it can.
     */
    D_INLINE
    bool is_valid() const
    {
        return ::d_mem_source_is_valid(this);
    }

    /**
     * @brief A stable name for diagnostics.
     *
     * @return the name; never `NULL`, and never to be freed.
     */
    D_INLINE
    const char* name() const
    {
        return ::d_mem_source_name(this);
    }

    // 1.2    Allocation, release and capacity
    //--------------------------------------------------------------------------
    /**
     * @brief Obtains bytes at an alignment.
     *
     * @param[in] _bytes  the bytes to obtain.
     * @param[in] _align  the alignment; 0 for the source's default.
     * @return the block, or `NULL` when the source refuses.
     */
    D_INLINE
    void* allocate(
        DMemSize _bytes,
        DMemSize _align = 0
    ) const
    {
        return ::d_mem_source_allocate(this,
                                       _bytes,
                                       _align);
    }

    /**
     * @brief Returns a block.
     *
     * @param[in] _ptr    the block; may be `NULL`.
     * @param[in] _bytes  the bytes it was obtained with.
     * @param[in] _align  the alignment it was obtained with.
     * @pre `_bytes` and `_align` are the values that produced the block (the
     *      contract in mem_source.h).
     */
    D_INLINE
    void release(
        void*    _ptr,
        DMemSize _bytes,
        DMemSize _align = 0
    ) const
    {
        ::d_mem_source_release(this,
                               _ptr,
                               _bytes,
                               _align);

        return;
    }

    /**
     * @brief The largest single request this source could satisfy.
     *
     * @return the bytes.
     */
    D_INLINE
    DMemSize max_size() const
    {
        return ::d_mem_source_max_size(this);
    }

    // 1.3    Factories
    //--------------------------------------------------------------------------
    /**
     * @brief The source an allocator takes when none is named.
     *
     * @return the source.
     */
    static D_INLINE
    DMemorySource default_source()
    {
        return DMemorySource(::d_mem_source_default());
    }

#if (D_INTERNAL_MEM_SOURCE_SYSTEM == 1)
    /**
     * @brief The malloc-backed source.
     *
     * @return the source.
     */
    static D_INLINE
    DMemorySource system()
    {
        return DMemorySource(::d_mem_source_system());
    }
#endif

#if (D_INTERNAL_MEM_SOURCE_NULL == 1)
    /**
     * @brief The source that refuses everything.
     *
     * @return the source.
     *
     * It turns "this subsystem does not allocate" from a claim into a test.
     */
    static D_INLINE
    DMemorySource refusing()
    {
        return DMemorySource(::d_mem_source_null());
    }
#endif
};


//==============================================================================
// 2.  THE BUFFER SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_BUFFER == 1)

// DBufferSource
//   class: a source that vends from memory the caller owns, with the state
// block and the source bundled so neither can outlive the other by accident.
//   THIS IS THE HEAPLESS ENTRY POINT: give it a static array, hand its
// source() to an arena or a pool, and nothing in the program calls malloc.
class DBufferSource
{
public:

    /**
     * @brief Prepares a source over bytes the caller owns.
     *
     * @param[in] _buffer  the bytes; they must outlive this object.
     * @param[in] _bytes   how many there are.
     *
     * The buffer is NOT copied and NOT owned.
     */
    D_INLINE
    DBufferSource(
        void*    _buffer,
        DMemSize _bytes
    )
    {
        ::d_mem_buffer_source_init(&m_state,
                                   _buffer,
                                   _bytes);
    }

    /**
     * @brief Prepares a source over a whole array, which must outlive it, so
     *        the size cannot disagree with the storage.
     *
     * @tparam Type   the array's element type.
     * @tparam Count  the array's length.
     */
    template<typename Type,
             std::size_t Count>
    explicit D_INLINE
    DBufferSource(
        Type (&_array)[Count]
    )
    {
        ::d_mem_buffer_source_init(
            &m_state,
            static_cast<void*>(_array),
            static_cast<DMemSize>(sizeof(Type) * Count));
    }

    DBufferSource(
        const DBufferSource& _other
    ) = delete;
    DBufferSource& operator=(
        const DBufferSource& _other
    ) = delete;

    /**
     * @brief This buffer as a byte source.
     *
     * @return the source, bound to this object.
     */
    D_INLINE
    DMemorySource source()
    {
        return DMemorySource(::d_mem_source_buffer(&m_state));
    }

    /**
     * @brief Gives how many bytes the buffer has handed out; it cannot fail.
     *
     * @return the count.
     */
    D_INLINE
    DMemSize used() const
    {
        return ::d_mem_buffer_source_used(&m_state);
    }

    /**
     * @brief Gives how many bytes the buffer can still hand out; it cannot
     *        fail.
     *
     * @return the count.
     */
    D_INLINE
    DMemSize remaining() const
    {
        return ::d_mem_buffer_source_remaining(&m_state);
    }

    /**
     * @brief Reclaims every byte.
     *
     * @warning Invalidates everything this source ever vended: call it only
     *          once every allocator drawing from it has been released.
     */
    D_INLINE
    void reset()
    {
        ::d_mem_buffer_source_reset(&m_state);

        return;
    }

private:

    ::dj_mem_buffer_source m_state;
};

#endif  // D_INTERNAL_MEM_SOURCE_BUFFER


//==============================================================================
// 3.  THE COUNTING SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)

// DCountingSource
//   class: a decorator that forwards to another source and accounts for what
// passes through. The way to answer "what does this subsystem cost" without
// instrumenting the subsystem: wrap the source it was going to be given, hand
// it the wrapper, read the numbers afterwards.
class DCountingSource
{
public:

    /**
     * @brief Wraps a source, to account for what passes through.
     *
     * @param[in] _upstream  the source to forward to; the configured default
     *                       unless given.
     */
    explicit D_INLINE
    DCountingSource(
        const ::dj_mem_source& _upstream = ::d_mem_source_default()
    )
    {
        ::d_mem_counting_source_init(&m_state,
                                     _upstream);
    }

    DCountingSource(
        const DCountingSource& _other
    ) = delete;
    DCountingSource& operator=(
        const DCountingSource& _other
    ) = delete;

    /**
     * @brief This decorator as a byte source.
     *
     * @return the source, bound to this object.
     */
    D_INLINE
    DMemorySource source()
    {
        return DMemorySource(::d_mem_source_counting(&m_state));
    }

    /**
     * @brief What has passed through.
     *
     * @return the accounting.
     */
    D_INLINE
    DMemStats stats() const
    {
        DMemStats out;  // filled by d_mem_counting_source_stats

        ::d_mem_counting_source_stats(&m_state,
                                      &out);

        return out;
    }

private:

    ::dj_mem_counting_source m_state;
};

#endif  // D_INTERNAL_MEM_SOURCE_COUNTER


//==============================================================================
// 4.  THE COST LAW
//==============================================================================

D_STATIC_ASSERT(sizeof(DMemorySource) == sizeof(::dj_mem_source),
                "DMemorySource must add nothing to dj_mem_source");

D_STATIC_ASSERT(std::is_standard_layout<DMemorySource>::value,
                "DMemorySource must remain standard-layout");

//   NOTE the extra parentheses: a template argument list's comma is a MACRO
// argument separator, so is_base_of<A, B> reaches D_STATIC_ASSERT as two
// arguments and the assertion fails to compile with a message about the macro
// rather than about the layout.
D_STATIC_ASSERT((std::is_base_of< ::dj_mem_source, DMemorySource>::value),
                "DMemorySource must derive from the C kernel, not mirror it");

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_MEM_SOURCE_HPP
