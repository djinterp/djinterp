/*******************************************************************************
* djinterp [container]                                     container_overlay.hpp
*
* Zero-overhead overlays: a container viewed with one axis changed.
*   This header provides the idioms for defining zero-overhead container
* overlays. An overlay is the reusable, named form of a Tier 0 (View)
* conversion: it delegates to an `underlying_container_type`, holds the
* underlying by `const&` (never copies), and is structurally transparent to the
* trait system on every classification axis except the one it changes.
*   Because djinterp classification is purely structural (no base class, no
* tags), an overlay changes an axis simply by choosing which nested aliases it
* re-exposes. The free-view conversions become named types:
*     - mutable   -> immutable  (DImmutableOverlay)
*     - sorted    -> unsorted   (DUnsortedOverlay)
*     - unique    -> multi      (DMultiOverlay)
*     - bounded   -> unbounded  (DUnboundedOverlay)
*   Zero-overhead guarantees:
*     - one reference-sized member; empty mixins fold away under EBO
*     - every forwarder is `D_CONSTEXPR_INLINE` and propagates `noexcept`
*     - no virtual functions, no RTTI, no allocation, no exceptions
*     - SFINAE-guarded forwarders preserve the underlying's iteration level,
*       contiguity, reverse/const iteration, hierarchy, and bounds intact
*   Portability. C++17 or higher.
*   Dependencies:
*     - `djinterp.hpp`:    for the NS_* macros, clean_t, and the D_CONSTEXPR /
*                          D_INLINE / D_NODISCARD family.
*     - `type_traits.hpp`: for the detection idiom (is_detected, nonesuch).
*
* HOW TO USE
* ----------
*   Include it and wrap a container in DImmutableOverlay, DUnsortedOverlay,
* DMultiOverlay or DUnboundedOverlay, or derive your own overlay from
* DOverlayBase; is_container_overlay recognises one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/container_overlay.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OVERLAY TAG
    -----------
2.  CONDITIONAL ALIAS FORWARDING
    ----------------------------
3.  ALIAS GROUPS
    ------------
4.  OVERLAY BASE
    ------------
5.  NAMED OVERLAYS
    --------------
6.  FACTORY FUNCTIONS
    -----------------
7.  OVERLAY INTROSPECTION
    ---------------------
*/

#ifndef DJINTERP_CONTAINER_OVERLAY_HPP
#define DJINTERP_CONTAINER_OVERLAY_HPP 1

// djinterp
#include "../djinterp.hpp"  // framework root


// the overlay baseline is C++17. Below it this header is empty - a
// facility above its tier is absent, never an #error - so it includes its
// C++17 dependencies only above the gate.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::is_base_of
#include <utility>      // std::declval
// djinterp
#include "../meta/type_traits.hpp"  // is_detected

NS_DJINTERP


//==============================================================================
// 1.  OVERLAY TAG
//==============================================================================

// overlay_tag
//   type: empty marker base inherited by every djinterp overlay. Lets the
// trait system distinguish a framework overlay from an arbitrary type that
// merely happens to expose an `underlying_container_type` alias. Empty, so it
// folds away under empty-base optimization.
struct overlay_tag
{};


//==============================================================================
// 2.  CONDITIONAL ALIAS FORWARDING
//==============================================================================
// The structural heart of an overlay. Each mixin forwards one nested type
// alias from the underlying container - but only if the underlying actually
// provides it. An overlay then inherits exactly the groups of aliases it
// wishes to preserve; the axis it changes is the group it omits.

NS_INTERNAL

// member probes for the detection idiom: each yields the corresponding nested
// alias of `Container`, or is ill-formed when it is absent.
template<typename Container>
using probe_value_type = typename Container::value_type;

template<typename Container>
using probe_size_type = typename Container::size_type;

template<typename Container>
using probe_difference_type = typename Container::difference_type;

template<typename Container>
using probe_allocator_type = typename Container::allocator_type;

template<typename Container>
using probe_iterator = typename Container::iterator;

template<typename Container>
using probe_const_iterator = typename Container::const_iterator;

template<typename Container>
using probe_reverse_iterator = typename Container::reverse_iterator;

template<typename Container>
using probe_const_reverse_iterator =
    typename Container::const_reverse_iterator;

template<typename Container>
using probe_node_type = typename Container::node_type;

template<typename Container>
using probe_depth_type = typename Container::depth_type;

template<typename Container>
using probe_key_compare = typename Container::key_compare;

template<typename Container>
using probe_value_compare = typename Container::value_compare;

template<typename Container>
using probe_hasher = typename Container::hasher;

template<typename Container>
using probe_key_type = typename Container::key_type;

template<typename Container>
using probe_mapped_type = typename Container::mapped_type;

template<typename Container>
using probe_size_interval = typename Container::size_interval;

template<typename Container>
using probe_depth_interval = typename Container::depth_interval;

template<typename Container>
using probe_multiplicity_interval =
    typename Container::multiplicity_interval;

// D_INTERNAL_OVERLAY_FORWARD_ALIAS
//   macro: emits a bool-specialized mixin `MIXIN_NAME<Container>` that
// re-exposes `Container::ALIAS_NAME` when the probe `PROBE_NAME` detects it,
// and is empty otherwise. The empty primary template means inheriting
// the mixin for a container lacking the alias costs nothing and adds no
// classification.
#define D_INTERNAL_OVERLAY_FORWARD_ALIAS(MIXIN_NAME, ALIAS_NAME, PROBE_NAME) \
    template<typename Container,                                            \
             bool     Present =                                             \
                 is_detected<internal::PROBE_NAME, Container>::value>       \
    struct MIXIN_NAME                                                        \
    {};                                                                      \
                                                                             \
    template<typename Container>                                            \
    struct MIXIN_NAME<Container, true>                                      \
    {                                                                        \
        using ALIAS_NAME = typename Container::ALIAS_NAME;                  \
    };

// common aliases: forwarded by every overlay. None of these flips one of the
// axes the named overlays toggle, so they are always preserved.
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_value_type,
                                 value_type,
                                 probe_value_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_size_type,
                                 size_type,
                                 probe_size_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_difference_type,
                                 difference_type,
                                 probe_difference_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_allocator_type,
                                 allocator_type,
                                 probe_allocator_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_iterator,
                                 iterator,
                                 probe_iterator)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_const_iterator,
                                 const_iterator,
                                 probe_const_iterator)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_reverse_iterator,
                                 reverse_iterator,
                                 probe_reverse_iterator)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_const_reverse_iterator,
                                 const_reverse_iterator,
                                 probe_const_reverse_iterator)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_node_type,
                                 node_type,
                                 probe_node_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_depth_type,
                                 depth_type,
                                 probe_depth_type)

// ordering aliases: presence of `key_compare` without `hasher` is what the
// trait system reads as the sorted invariant. Omitting this group is how
// `DUnsortedOverlay` performs the sorted -> unsorted view.
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_key_compare,
                                 key_compare,
                                 probe_key_compare)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_value_compare,
                                 value_compare,
                                 probe_value_compare)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_hasher,
                                 hasher,
                                 probe_hasher)

// uniqueness alias: `key_type` without `mapped_type` is read as the uniqueness
// invariant. Omitting it performs the unique -> multi view.
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_key_type,
                                 key_type,
                                 probe_key_type)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_mapped_type,
                                 mapped_type,
                                 probe_mapped_type)

// bounds aliases: the interval types drive bounded classification. Omitting
// this group performs the bounded -> unbounded view.
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_size_interval,
                                 size_interval,
                                 probe_size_interval)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_depth_interval,
                                 depth_interval,
                                 probe_depth_interval)
D_INTERNAL_OVERLAY_FORWARD_ALIAS(forward_multiplicity_interval,
                                 multiplicity_interval,
                                 probe_multiplicity_interval)


//==============================================================================
// 3.  ALIAS GROUPS
//==============================================================================
// Axis-aligned bundles. Each named overlay is the common bundle plus the
// groups for the axes it preserves, minus the group for the axis it flips.

// forward_common_aliases
//   type: every alias that does not by itself flip a toggled axis. Inherited
// by DOverlayBase, hence by all overlays.
template<typename Container>
struct forward_common_aliases
    : forward_value_type<Container>,
      forward_size_type<Container>,
      forward_difference_type<Container>,
      forward_allocator_type<Container>,
      forward_iterator<Container>,
      forward_const_iterator<Container>,
      forward_reverse_iterator<Container>,
      forward_const_reverse_iterator<Container>,
      forward_node_type<Container>,
      forward_depth_type<Container>
{};

// forward_ordering_aliases
//   type: the sorted-invariant group (key_compare / value_compare / hasher).
template<typename Container>
struct forward_ordering_aliases
    : forward_key_compare<Container>,
      forward_value_compare<Container>,
      forward_hasher<Container>
{};

// forward_uniqueness_aliases
//   type: the uniqueness-invariant group (key_type).
template<typename Container>
struct forward_uniqueness_aliases
    : forward_key_type<Container>
{};

// forward_associative_aliases
//   type: the associative group (mapped_type). Preserved independently of
// uniqueness so a map viewed as multi keeps its mapped_type.
template<typename Container>
struct forward_associative_aliases
    : forward_mapped_type<Container>
{};

// forward_bounds_aliases
//   type: the bounds group (size / depth / multiplicity intervals).
template<typename Container>
struct forward_bounds_aliases
    : forward_size_interval<Container>,
      forward_depth_interval<Container>,
      forward_multiplicity_interval<Container>
{};

NS_END  // internal


//==============================================================================
// 4.  OVERLAY BASE
//==============================================================================

// DOverlayBase
//   class: zero-overhead base for container overlays. Holds the underlying by
// `const&`, re-exposes the read surface through SFINAE-guarded forwarders (so
// iteration level, contiguity, reverse/const iteration, and hierarchy are
// preserved exactly when present), and advertises `underlying_container_type`
// so the trait system classifies the overlay on axis 9 as backed.
template<typename Container>
class DOverlayBase : public overlay_tag,
                     public internal::forward_common_aliases<clean_t<Container>>
{
public:
    // underlying_container_type
    //   type: the delegated container (axis 9 classification probe).
    using underlying_container_type = clean_t<Container>;

    explicit
    DOverlayBase(
        const underlying_container_type& _underlying
    ) noexcept
        : m_underlying(_underlying)
    {}

    // underlying
    //   accessor: the wrapped container. none of the overlay's behaviour is
    // hidden - callers may always recover the original.
    D_NODISCARD D_CONSTEXPR_INLINE
    const underlying_container_type& underlying() const noexcept
    {
        return m_underlying;
    }

    // begin / end
    //   forwarders: const iteration over the underlying. Present only when
    // the underlying is iterable, so the overlay never fabricates a surface
    // its target lacks.
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto begin() const noexcept(noexcept(std::declval<const C&>().begin()))
        -> decltype(std::declval<const C&>().begin())
    {
        return m_underlying.begin();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto end() const noexcept(noexcept(std::declval<const C&>().end()))
        -> decltype(std::declval<const C&>().end())
    {
        return m_underlying.end();
    }

    // cbegin / cend
    //   forwarders: explicit const iteration (preserves has_const_iteration).
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto cbegin() const noexcept(noexcept(std::declval<const C&>().cbegin()))
        -> decltype(std::declval<const C&>().cbegin())
    {
        return m_underlying.cbegin();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto cend() const noexcept(noexcept(std::declval<const C&>().cend()))
        -> decltype(std::declval<const C&>().cend())
    {
        return m_underlying.cend();
    }

    // rbegin / rend
    //   forwarders: reverse iteration (preserves has_reverse_iteration).
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto rbegin() const noexcept(noexcept(std::declval<const C&>().rbegin()))
        -> decltype(std::declval<const C&>().rbegin())
    {
        return m_underlying.rbegin();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto rend() const noexcept(noexcept(std::declval<const C&>().rend()))
        -> decltype(std::declval<const C&>().rend())
    {
        return m_underlying.rend();
    }

    // size / empty
    //   forwarders: size surface (preserves sized / bounded detection).
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto size() const noexcept(noexcept(std::declval<const C&>().size()))
        -> decltype(std::declval<const C&>().size())
    {
        return m_underlying.size();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto empty() const noexcept(noexcept(std::declval<const C&>().empty()))
        -> decltype(std::declval<const C&>().empty())
    {
        return m_underlying.empty();
    }

    // data
    //   forwarder: contiguous storage pointer (preserves contiguity / the
    // array classification when the underlying is contiguous).
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto data() const noexcept(noexcept(std::declval<const C&>().data()))
        -> decltype(std::declval<const C&>().data())
    {
        return m_underlying.data();
    }

    // operator[]
    //   forwarder: random-access element read (preserves random_access).
    template<typename Index,
             typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto operator[](
        Index _index
    ) const
        -> decltype(std::declval<const C&>()[_index])
    {
        return m_underlying[_index];
    }

    // parent / children / root
    //   forwarders: hierarchical navigation (preserves the structure axis so a
    // tree viewed through an overlay stays hierarchical).
    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto parent() const noexcept(noexcept(std::declval<const C&>().parent()))
        -> decltype(std::declval<const C&>().parent())
    {
        return m_underlying.parent();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto children() const
        noexcept(noexcept(std::declval<const C&>().children()))
        -> decltype(std::declval<const C&>().children())
    {
        return m_underlying.children();
    }

    template<typename C = underlying_container_type>
    D_NODISCARD D_CONSTEXPR_INLINE
    auto root() const noexcept(noexcept(std::declval<const C&>().root()))
        -> decltype(std::declval<const C&>().root())
    {
        return m_underlying.root();
    }

private:
    const underlying_container_type& m_underlying;
};


//==============================================================================
// 5.  NAMED OVERLAYS
//==============================================================================
// Each overlay preserves every axis but one. The flipped axis is the alias
// group it does not inherit; everything else is forwarded transparently.

// DImmutableOverlay
//   class: presents a container as immutable (mutable -> immutable view).
// Every readable axis is preserved; mutators are simply never forwarded, so
// the trait system classifies the overlay as immutable.
template<typename Container>
class DImmutableOverlay
    : public DOverlayBase<Container>,
      public internal::forward_ordering_aliases<clean_t<Container>>,
      public internal::forward_uniqueness_aliases<clean_t<Container>>,
      public internal::forward_associative_aliases<clean_t<Container>>,
      public internal::forward_bounds_aliases<clean_t<Container>>
{
public:
    using DOverlayBase<Container>::DOverlayBase;
};

// DUnsortedOverlay
//   class: drops the sorted invariant (sorted -> unsorted view). Omits the
// ordering alias group; uniqueness, associativity, and bounds are preserved.
template<typename Container>
class DUnsortedOverlay
    : public DOverlayBase<Container>,
      public internal::forward_uniqueness_aliases<clean_t<Container>>,
      public internal::forward_associative_aliases<clean_t<Container>>,
      public internal::forward_bounds_aliases<clean_t<Container>>
{
public:
    using DOverlayBase<Container>::DOverlayBase;
};

// DMultiOverlay
//   class: drops the uniqueness invariant (unique -> multi view). Omits the
// uniqueness alias group; ordering, associativity, and bounds are preserved.
template<typename Container>
class DMultiOverlay
    : public DOverlayBase<Container>,
      public internal::forward_ordering_aliases<clean_t<Container>>,
      public internal::forward_associative_aliases<clean_t<Container>>,
      public internal::forward_bounds_aliases<clean_t<Container>>
{
public:
    using DOverlayBase<Container>::DOverlayBase;
};

// DUnboundedOverlay
//   class: drops size constraints (bounded -> unbounded view). Omits the
// bounds alias group; ordering, uniqueness, and associativity are preserved.
template<typename Container>
class DUnboundedOverlay
    : public DOverlayBase<Container>,
      public internal::forward_ordering_aliases<clean_t<Container>>,
      public internal::forward_uniqueness_aliases<clean_t<Container>>,
      public internal::forward_associative_aliases<clean_t<Container>>
{
public:
    using DOverlayBase<Container>::DOverlayBase;
};


//==============================================================================
// 6.  FACTORY FUNCTIONS
//==============================================================================
// Call-site ergonomics: deduce the underlying type and build the overlay by
// value (cheap - it holds a reference). The overlay is bound to the lifetime
// of the argument, exactly as the framework's other views are.

// as_immutable
//   function: view `_container` as immutable.
template<typename Container>
D_NODISCARD D_CONSTEXPR_INLINE
DImmutableOverlay<Container>
as_immutable(
    const Container& _container
) noexcept
{
    return DImmutableOverlay<Container>(_container);
}

// as_unsorted
//   function: view `_container` with its sorted invariant ignored.
template<typename Container>
D_NODISCARD D_CONSTEXPR_INLINE
DUnsortedOverlay<Container>
as_unsorted(
    const Container& _container
) noexcept
{
    return DUnsortedOverlay<Container>(_container);
}

// as_multi
//   function: view `_container` with its uniqueness invariant ignored.
template<typename Container>
D_NODISCARD D_CONSTEXPR_INLINE
DMultiOverlay<Container>
as_multi(
    const Container& _container
) noexcept
{
    return DMultiOverlay<Container>(_container);
}

// as_unbounded
//   function: view `_container` with its size bounds ignored.
template<typename Container>
D_NODISCARD D_CONSTEXPR_INLINE
DUnboundedOverlay<Container>
as_unbounded(
    const Container& _container
) noexcept
{
    return DUnboundedOverlay<Container>(_container);
}


//==============================================================================
// 7.  OVERLAY INTROSPECTION
//==============================================================================

// is_container_overlay
//   trait: satisfied when `Type` is a djinterp overlay (derives from
// overlay_tag). Distinguishes framework overlays from arbitrary backed
// containers that merely expose `underlying_container_type`.
template<typename Type>
struct is_container_overlay
    : std::is_base_of<overlay_tag, clean_t<Type>>
{};

// is_container_overlay_v
//   value: convenience variable template for is_container_overlay.
template<typename Type>
inline constexpr bool is_container_overlay_v =
    is_container_overlay<Type>::value;

// overlay_underlying
//   trait: the underlying container an overlay delegates to, or `Type` itself
// when `Type` is not an overlay. Lets generic code strip overlays back to
// ground truth.
template<typename Type,
         bool     IsOverlay = is_container_overlay_v<Type>>
struct overlay_underlying
{
    using type = clean_t<Type>;
};

// overlay_underlying<Type, true>
//   helper: the case where `is_container_overlay_v<Type>` is true; it maps
// to `typename clean_t<Type>::underlying_container_type`.
template<typename Type>
struct overlay_underlying<Type, true>
{
    using type = typename clean_t<Type>::underlying_container_type;
};

// overlay_underlying_t
//   type: convenience alias for overlay_underlying<Type>::type.
template<typename Type>
using overlay_underlying_t = typename overlay_underlying<Type>::type;

#undef D_INTERNAL_OVERLAY_FORWARD_ALIAS

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_CONTAINER_OVERLAY_HPP
