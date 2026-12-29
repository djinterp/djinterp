/*******************************************************************************
* djinterp [container]                             container_memory_strategy.hpp
*
* The memory strategy that supplies a container, resolved by precedence.
*   This is the only module on the axis that is container-aware, and the
* dependency runs one way: this header knows the memory-strategy core, and the
* core knows nothing of it. Nothing under inc/djinterp/cpp/memory names a
* container, and no memory suite tests a container shape.
*   It resolves what supplies a container's memory and with what discipline,
* with no opt-in required, by precedence:
*     1. explicit `using memory_strategy = ...;` member on the container
*     2. its allocator_type            -> wrapped as DAllocatorMemoryStrategy
*     3. compile-time extent / tuple_size -> DStaticExtentStrategy
*     4. unknown
*   A resolved strategy's declared DStorageKind wins; otherwise the container's
* own shape (extent / tuple_size / capacity+reserve) is inferred locally into
* the core DStorageKind. This subsumes the static/dynamic predicates of
* container_storage_traits.hpp and cross-validates against them.
*   Shape inference is reproduced here (a dozen lines) rather than taken from
* container_storage_traits.hpp on purpose: that header declares its own
* DStorageKind enum, and including it alongside the core would be a redefinition
* clash until the two enums are unified.
*   Dependencies (the C-backed strategy layer, canonical since 2026.10.01):
*     memory_strategy_common.hpp - DStorageKind and the traits read here
*     memory_strategy.hpp        - DAllocatorMemoryStrategy (precedence step 2)
*   DStaticExtentStrategy, the descriptive strategy of precedence step 3, is
* defined below.
*   Both sit flat in inc/djinterp/cpp/memory, with the rest of the layer.
*
* HOW TO USE
* ----------
*   Include it and ask container_memory_strategy_t<C> for the resolved strategy,
* or DContainerMemoryStrategy<C> for the resolution; a container names its own
* with a memory_strategy member alias.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty. Its concepts
* need C++20.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/traits/container_memory_strategy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.29
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOCAL CONTAINER-SHAPE DETECTION
    -------------------------------
2.  STRATEGY RESOLUTION (precedence chain)
    --------------------------------------
3.  DContainerMemoryStrategy
    ------------------------
4.  CONCEPTS
    --------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_MEMORY_STRATEGY_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_MEMORY_STRATEGY_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple_size
#include <type_traits>  // std::false_type, std::true_type, std::is_void
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                       // framework root
#include "../../meta/type_traits.hpp"               // detected_or_t
#include "../../memory/memory_strategy_common.hpp"  // DStorageKind,
                                                    // has_storage_kind,
                                                    // strategy_storage_kind_of,
                                                    // is_stable_strategy
#include "../../memory/memory_strategy.hpp"         // DAllocatorMemoryStrategy


NS_DJINTERP


//==============================================================================
// 1.  LOCAL CONTAINER-SHAPE DETECTION
//==============================================================================

NS_INTERNAL

    template<typename Type,
             typename = void>
    struct cms_has_extent : std::false_type
    {};

    template<typename Type>
    struct cms_has_extent<Type, void_t<decltype(Type::extent)>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_tuple_size : std::false_type
    {};

    template<typename Type>
    struct cms_has_tuple_size<Type, void_t<
        decltype(std::tuple_size<Type>::value)>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_capacity : std::false_type
    {};

    template<typename Type>
    struct cms_has_capacity<Type, void_t<
        decltype(std::declval<const Type&>().capacity())>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_reserve : std::false_type
    {};

    template<typename Type>
    struct cms_has_reserve<Type, void_t<
        decltype(std::declval<Type&>().reserve(std::size_t{}))>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_allocator : std::false_type
    {};

    template<typename Type>
    struct cms_has_allocator<Type, void_t<
        typename Type::allocator_type>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_value_type : std::false_type
    {};

    template<typename Type>
    struct cms_has_value_type<Type, void_t<
        typename Type::value_type>>
        : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct cms_has_strategy_alias : std::false_type
    {};

    template<typename Type>
    struct cms_has_strategy_alias<Type, void_t<
        typename Type::memory_strategy>>
        : std::true_type
    {};

    // DCmsInferKind
    //   helper: container-shape inference into core DStorageKind.
    template<typename Type>
    struct DCmsInferKind
    {
        using c = clean_t<Type>;
        static constexpr DStorageKind value =
            ( cms_has_extent<c>::value ||
              cms_has_tuple_size<c>::value )
                ? DStorageKind::static_storage
          : ( cms_has_capacity<c>::value &&
              cms_has_reserve<c>::value )
                ? DStorageKind::dynamic_storage
          : ( cms_has_capacity<c>::value &&
              !cms_has_reserve<c>::value )
                ? DStorageKind::fixed_storage
          : DStorageKind::unknown;
    };

    // cms_value_type_alias
    template<typename Type>
    using cms_value_type_alias = typename Type::value_type;

NS_END  // internal

// DStaticExtentStrategy
//   type: a descriptive strategy for a container with a static extent and no
// declared strategy. It states what the strategy layer's traits read - the
// storage kind, pointer stability, the extent - and holds nothing. The
// C-backed DBufferMemoryStrategy cannot stand in for it: it owns its
// storage, and the resolver does not know the extent, so the tag form
// (Count 0) would declare a zero-size array. It moved here, to its only
// user, from the retired memory/static_buffer_strategy.hpp, and the owner's
// ruling of 2026.10.01 keeps it here.
template<typename    Type,
         std::size_t Count>
struct DStaticExtentStrategy
{
    using value_type = Type;

    static D_CONSTEXPR const DStorageKind strategy_storage_kind =
        DStorageKind::static_storage;
    static D_CONSTEXPR const bool         pointer_stable = true;
    static D_CONSTEXPR const std::size_t  extent         = Count;
};

// The resolver's step 3 relies on the strategy layer's traits reading this
// tag as pointer-stable static storage, in its tag form (Count 0) too; the
// assumption is stated here, where the tag is defined.
static_assert(has_storage_kind<DStaticExtentStrategy<int, 0> >::value,
              "static_extent_strategy must declare strategy_storage_kind, "
              "the member the strategy layer's traits read");
static_assert((strategy_storage_kind_of<
                    DStaticExtentStrategy<int, 0> >::value ==
               DStorageKind::static_storage),
              "static_extent_strategy must describe static storage");
static_assert(is_stable_strategy<DStaticExtentStrategy<int, 0> >::value,
              "static_extent_strategy must describe pointer-stable storage");


//==============================================================================
// 2.  STRATEGY RESOLUTION (precedence chain)
//==============================================================================

NS_INTERNAL

    template<typename Container,
             typename = void>
    struct DStrategyResolver
    {
        // step 3 / 4: static extent -> descriptive static strategy; else void.
        using c = clean_t<Container>;
        using type = typename std::conditional<
            ( cms_has_extent<c>::value ||
              cms_has_tuple_size<c>::value ),
            DStaticExtentStrategy<
                detected_or_t<unsigned char, cms_value_type_alias, c>,
                0>,    // extent tag only; true N not structurally recoverable
            void
        >::type;
    };

    // step 1: explicit member alias wins.
    template<typename Container>
    struct DStrategyResolver<Container,
        typename std::enable_if<
            cms_has_strategy_alias<clean_t<Container>>::value
        >::type>
    {
        using type = typename clean_t<Container>::memory_strategy;
    };

    // step 2: allocator_type, when no explicit strategy alias.
    template<typename Container>
    struct DStrategyResolver<Container,
        typename std::enable_if<
                ( !cms_has_strategy_alias<clean_t<Container>>::value &&
                  cms_has_allocator<clean_t<Container>>::value )
        >::type>
    {
        using type = DAllocatorMemoryStrategy<
            typename clean_t<Container>::allocator_type>;
    };

NS_END  // internal


//==============================================================================
// 3.  DContainerMemoryStrategy
//==============================================================================

template<typename Container>
struct DContainerMemoryStrategy
{
private:
    using clean_type = clean_t<Container>;

public:
    using type =
        typename internal::DStrategyResolver<clean_type>::type;

    // declared strategy kind wins; else local shape inference.
    static constexpr DStorageKind kind =
        ( !std::is_void<type>::value &&
          has_storage_kind<clean_t<type>>::value )
            ? strategy_storage_kind_of<clean_t<type>>::value
            : internal::DCmsInferKind<clean_type>::value;

    static constexpr bool is_static  = ( kind == DStorageKind::static_storage );
    static constexpr bool is_fixed   = ( kind == DStorageKind::fixed_storage );
    static constexpr bool is_dynamic =
        ( kind == DStorageKind::dynamic_storage );

    static constexpr bool pointer_stable =
        ( !std::is_void<type>::value &&
          is_stable_strategy<clean_t<type>>::value );

    static constexpr bool resolved =
        !std::is_void<type>::value;
};

// container_memory_strategy_t
//   type: the carrier of DContainerMemoryStrategy - its `::type`, for use
// where a type rather than a value is wanted.
template<typename Container>
using container_memory_strategy_t =
    typename DContainerMemoryStrategy<Container>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Container>
    inline constexpr bool container_uses_static_storage_v =
        DContainerMemoryStrategy<Container>::is_static;
    template<typename Container>
    inline constexpr bool container_uses_fixed_storage_v =
        DContainerMemoryStrategy<Container>::is_fixed;
    template<typename Container>
    inline constexpr bool container_uses_dynamic_storage_v =
        DContainerMemoryStrategy<Container>::is_dynamic;
#endif


//==============================================================================
// 4.  CONCEPTS
//==============================================================================

#if defined(__cpp_concepts) && (__cpp_concepts >= 201907L)

    template<typename Type>
    concept strategy_resolvable_container =
        DContainerMemoryStrategy<clean_t<Type>>::resolved;

    template<typename Type>
    concept static_storage_container_strategy =
        container_uses_static_storage_v<clean_t<Type>>;

    template<typename Type>
    concept dynamic_storage_container_strategy =
        container_uses_dynamic_storage_v<clean_t<Type>>;

#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_MEMORY_STRATEGY_HPP
