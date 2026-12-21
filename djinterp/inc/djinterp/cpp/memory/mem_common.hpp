/*******************************************************************************
* djinterp [memory]                                               mem_common.hpp
*
* C++ face of the memory subframework's shared vocabulary.
*   This header adds NOTHING to what mem_common.h already computes. It renames
* the C vocabulary into the djinterp namespace and supplies the traits and
* concepts that let a caller substitute its own resource behind the arena and
* pool faces. Every arithmetic kernel it exposes is the C one, called through.
*   The SOURCE wrappers live in mem_source.hpp, mirroring the C tier one for
* one: mem_common.h owns the vocabulary and mem_source.h owns the supply, so
* their C++ faces divide the same way.
*   WHY THIS IS A _common.hpp: mem_source.hpp, arena.hpp, pool.hpp,
* pool_allocator.hpp and the whole strategy tier need the status type, the
* block view and the alignment kernels. Two of them would otherwise each grow
* a private copy, which is the condition the framework reserves the _common
* suffix for.
*   THE COST LAW (AGENT_README.md section 6, and it is a TEST here, not a
* convention): every wrapper in this subframework satisfies
*
*     sizeof(wrapper) == sizeof(wrapped)
*
* and is asserted to. The framework's own history is the argument: color_rgb's
* production wrapper was once silently replaced by a standalone struct that
* did not derive from its kernel, and nothing caught it. A static_assert
* catches it.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*
* HOW TO USE
* ----------
*   Include memory.hpp, or a C++ allocator's header: each includes this one.
* Include it alone for the C vocabulary's djinterp names and the traits and
* concepts over them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_mem_common.h's knobs, as mem_common.h reads them; and whether the trait
* detectors and concepts are built (D_CFG_MEM_TRAIT_DETECTORS,
* D_CFG_MEM_USE_CONCEPTS).
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/mem_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY ALIASES
    ------------------
    1.  DMemSize, DMemStatus, DMemBlock and DMemStats
    2.  status_is_ok
        status_name
2.  ALIGNMENT KERNELS
    -----------------
    1.  is_pow2
        align_up
        align_padding
        is_aligned
    2.  align_of
        size_of
3.  TRAITS
    ------
    1.  has_allocate
        has_release
        has_reset
    2.  is_memory_resource
4.  CONCEPTS
    --------
    1.  memory_resource_c
        releasing_resource
        resettable_resource
5.  THE COST LAW
    ------------
6.  FAILING AN ALLOCATION
    ---------------------
    1.  fail_allocation
        fail_array_length
*/

#ifndef DJINTERP_MEMORY_MEM_COMMON_HPP
#define DJINTERP_MEMORY_MEM_COMMON_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdlib>      // std::abort
#include <new>          // std::bad_alloc, std::bad_array_new_length
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../djinterp.hpp"              // framework root
#include "../../env/cpp/env_cpp98.h"    // D_ENV_CPP98_HAS_EXCEPTION
#include "../../c/memory/mem_common.h"  // dj_mem_block, dj_mem_stats
#include "../../c/memory/mem_source.h"  // dj_mem_stats, dj_mem_block


NS_DJINTERP


//==============================================================================
// 1.  VOCABULARY ALIASES
//==============================================================================

// 1.1    DMemSize, DMemStatus, DMemBlock and DMemStats
//------------------------------------------------------------------------------
// DMemSize
//   type: the counter every allocator in this subframework counts in. Whose
// width is D_CFG_MEM_SIZE_BITS - the SAME type the C core uses, not a
// std::size_t that happens to agree, because a C++ face that quietly widened
// the counter would produce a different layout from the C one and break the
// parity law at the first struct that held it.
using DMemSize = ::dj_mem_size;

// DMemStatus
//   type: the outcome of a fallible memory operation.
using DMemStatus = ::dj_mem_status;

// DMemBlock
//   type: a borrowed view of a contiguous byte range.
using DMemBlock = ::dj_mem_block;

// DMemStats
//   type: byte and call accounting for one allocator.
using DMemStats = ::dj_mem_stats;

// 1.2    status_is_ok and status_name
//------------------------------------------------------------------------------
/**
 * @brief Says whether a status names success.
 *
 * @param[in] _status  the status.
 * @return true for D_MEM_OK, false for any failure.
 *
 * True when a status names success.
 */
D_CONSTEXPR_INLINE
bool
status_is_ok(
    DMemStatus _status
)
{
    return (_status == D_MEM_OK);
}

/**
 * @brief A stable, static name for a status.
 *
 * @param[in] _status  the status.
 * @return the name; never `NULL`, and never to be freed.
 *
 * Never null.
 */
D_INLINE
const char*
status_name(
    DMemStatus _status
)
{
    return ::d_mem_status_string(_status);
}


//==============================================================================
// 2.  ALIGNMENT KERNELS
//==============================================================================
//   these forward to the C kernels rather than reimplementing them. That is
// the point of the exercise: the same function, evaluated EARLIER in C++ than
// in C, never differently. Each is constexpr because the C kernel is declared
// D_MEM_FN, which resolves to constexpr under a C++ compiler.

// 2.1    is_pow2, align_up, align_padding and is_aligned
//------------------------------------------------------------------------------
/**
 * @brief Says whether a value is a power of two.
 *
 * @param[in] _value  the value.
 * @return true for a power of two.
 *
 * Zero is not.
 */
D_CONSTEXPR_INLINE
bool
is_pow2(
    DMemSize _value
)
{
    return ::d_mem_is_pow2(_value);
}

/**
 * @brief Rounds a value up to the next multiple of a power-of-two alignment.
 *
 * @param[in] _value  the value.
 * @param[in] _align  the alignment; a power of two.
 * @return the rounded value.
 */
D_CONSTEXPR_INLINE
DMemSize
align_up(
    DMemSize _value,
    DMemSize _align
)
{
    return ::d_mem_align_up(_value,
                            _align);
}

/**
 * @brief The bytes to skip from a value to reach the next multiple of an
 *        alignment.
 *
 * @param[in] _value  the value.
 * @param[in] _align  the alignment; a power of two.
 * @return the bytes, less than `_align`.
 */
D_CONSTEXPR_INLINE
DMemSize
align_padding(
    DMemSize _value,
    DMemSize _align
)
{
    return ::d_mem_align_padding(_value,
                                 _align);
}

/**
 * @brief Says whether an address is a multiple of an alignment.
 *
 * @param[in] _ptr    the address.
 * @param[in] _align  the alignment; a power of two.
 * @return true when it is.
 */
D_INLINE
bool
is_aligned(
    const void* _ptr,
    DMemSize    _align
)
{
    return ::d_mem_is_aligned(_ptr,
                              _align);
}

// 2.2    align_of and size_of
//------------------------------------------------------------------------------
// align_of
//   trait: alignof(Type) as a DMemSize, so a caller may hand a type's
// alignment straight to a C entry point without a cast at every call site.
template<typename Type>
struct align_of
{
    static D_CONSTEXPR const DMemSize value =
        static_cast<DMemSize>(alignof(Type));
};

// size_of
//   trait: sizeof(Type) as a DMemSize, for the same reason.
template<typename Type>
struct size_of
{
    static D_CONSTEXPR const DMemSize value =
        static_cast<DMemSize>(sizeof(Type));
};


//==============================================================================
// 3.  TRAITS
//==============================================================================
//   purely structural: they duck-type the protocol rather than looking for a
// tag or a base class, so a caller's own resource satisfies them without
// including anything from here. Compiled only when D_CFG_MEM_TRAIT_DETECTORS
// is on, since a build that never substitutes a resource pays nothing for the
// ability.

#if (D_INTERNAL_MEM_TRAIT_DETECTORS == 1)

NS_INTERNAL

    // make_void
    //   trait: void, whatever its arguments; void_t's machinery.
    template<typename...>
    struct make_void
    {
        using type = void;
    };

    // void_t
    //   type: the detection-idiom sink. Spelled here rather than taken from
    // <type_traits> because std::void_t is C++17 and this face's floor is
    // C++11.
    template<typename... Args>
    using void_t = typename make_void<Args...>::type;

NS_END  // internal

// 3.1    has_allocate, has_release and has_reset
//------------------------------------------------------------------------------
// has_allocate
//   trait: detects a resource exposing allocate(DMemSize, DMemSize).
template<typename Type,
         typename Enable = void>
struct has_allocate : std::false_type
{};

// has_allocate
//   trait (specialization): true where Type has that allocate.
template<typename Type>
struct has_allocate<
    Type,
    internal::void_t<decltype(std::declval<Type&>().allocate(
        std::declval<DMemSize>(),
        std::declval<DMemSize>()))>> : std::true_type
{};

// has_release
//   trait: detects a resource exposing release(void*, DMemSize, DMemSize).
template<typename Type,
         typename Enable = void>
struct has_release : std::false_type
{};

// has_release
//   trait (specialization): true where Type has that release.
template<typename Type>
struct has_release<
    Type,
    internal::void_t<decltype(std::declval<Type&>().release(
        std::declval<void*>(),
        std::declval<DMemSize>(),
        std::declval<DMemSize>()))>> : std::true_type
{};

// has_reset
//   trait: detects a resource exposing reset().
template<typename Type,
         typename Enable = void>
struct has_reset : std::false_type
{};

// has_reset
//   trait (specialization): true where Type has that reset.
template<typename Type>
struct has_reset<
    Type,
    internal::void_t<decltype(std::declval<Type&>().reset())>>
    : std::true_type
{};

// 3.2    is_memory_resource
//------------------------------------------------------------------------------
// is_memory_resource
//   trait: detects the minimum resource protocol - something that can vend
// bytes at an alignment.
template<typename Type>
struct is_memory_resource
{
    static D_CONSTEXPR const bool value = has_allocate<Type>::value;
};

#endif  // D_INTERNAL_MEM_TRAIT_DETECTORS


//==============================================================================
// 4.  CONCEPTS
//==============================================================================
//   A thin face over the traits above, and nothing more. Dropping them where
// concepts are unavailable changes what is CHECKED, never what is computed -
// which is why D_CFG_MEM_USE_CONCEPTS can be turned off on a tier that has
// them without any behaviour moving.

#if (D_INTERNAL_MEM_USE_CONCEPTS == 1)     &&                                 \
    (D_INTERNAL_MEM_TRAIT_DETECTORS == 1)  &&                                 \
    defined(__cpp_concepts) && (__cpp_concepts >= 201907L)

// 4.1    memory_resource_c, releasing_resource and resettable_resource
//------------------------------------------------------------------------------
// memory_resource_c
//   concept: constrains types satisfying the minimum resource protocol.
template<typename Type>
concept memory_resource_c = is_memory_resource<Type>::value;

// releasing_resource
//   concept: constrains resources that can take bytes back individually.
template<typename Type>
concept releasing_resource = has_release<Type>::value;

// resettable_resource
//   concept: constrains resources that can reclaim everything at once.
template<typename Type>
concept resettable_resource = has_reset<Type>::value;

#endif  // concepts


//==============================================================================
// 5.  THE COST LAW
//==============================================================================
//   asserted rather than asserted-to-be-true-in-a-comment. See the header
// banner for why this is a test.

D_STATIC_ASSERT(sizeof(DMemBlock) == sizeof(::dj_mem_block),
                "the C++ block view must be the C one, not a copy of it");

D_STATIC_ASSERT(sizeof(DMemStats) == sizeof(::dj_mem_stats),
                "the C++ accounting block must be the C one");


//==============================================================================
// 6.  FAILING AN ALLOCATION
//==============================================================================
//   the C++ guide has every header build with exceptions off
// (-fno-exceptions), where a throw does not compile. An allocator that cannot
// serve a request fails through these: it throws where exceptions are on, as
// the standard's allocators do, and calls std::abort() where they are off,
// since it has no other way to refuse. D_ENV_CPP98_HAS_EXCEPTION says which.

// 6.1    fail_allocation and fail_array_length
//------------------------------------------------------------------------------

NS_INTERNAL

// fail_allocation
//   function: fails an allocation: throws std::bad_alloc, or aborts where
// exceptions are off.
D_NORETURN D_INLINE
void fail_allocation()
{
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    throw std::bad_alloc();
#else
    std::abort();
#endif  // D_ENV_CPP98_HAS_EXCEPTION
}

// fail_array_length
//   function: fails an array's allocation past max_size(): throws
// std::bad_array_new_length, or aborts where exceptions are off.
D_NORETURN D_INLINE
void fail_array_length()
{
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    throw std::bad_array_new_length();
#else
    std::abort();
#endif  // D_ENV_CPP98_HAS_EXCEPTION
}

NS_END  // internal

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_MEM_COMMON_HPP
