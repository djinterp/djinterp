/*******************************************************************************
* djinterp [container]                                           linked_list.hpp
*
* DLinkedList: one template for every shape of linked list.
*   This header defines a single class template, DLinkedList, parameterized on a
* payload type, an option-flag set, an optional fixed capacity, and an
* allocator. By varying the option flags, the same template covers:
*     - singly / doubly / xor-linked direction
*     - head-only / tail-only / head-and-tail end pointers
*     - linear / circular topology
*     - none / head / tail / both sentinel arrangements
*     - flat / hierarchical (skip-list) structure
*     - owning / intrusive ownership
*     - mutable / immutable / compile-time lifetime   (DContainerOption)
*     - iterable / non-iterable iteration surface     (DContainerOption)
*     - ordered / unordered iteration order           (DContainerOption)
*     - fixed_size / dynamic_size storage strategy    (DContainerOption)
*     - unique / multi multiplicity                   (DContainerOption)
*   Concrete configurations are provided as named convenience aliases near the
* end of this header (DSinglyLinkedList, DDoublyLinkedList,
* DCircularDoublyLinkedList, intrusive_linked_list, ...).
*   Three node types are provided here:
*     - DSinglyLinkedListNode<Value>      one .next pointer
*     - DDoublyLinkedListNode<Value>      .next + .prev pointers
*     - DXorLinkedListNode<Value>         single .link = xor(prev,next)
*   The container picks one based on the direction axis bits in the
* DLinkedListOption flag set. All three nodes inherit from a small CRTP base,
* DLinkedListNodeBase, that supplies the parent / sentinel bookkeeping bits.
*   Every member is defined here. A list's nodes are its own (an intrusive
* list's are its user's): a dynamic list makes each with its allocator, a
* fixed list in a pool inside the list, which ends the program, or throws
* std::length_error, when full. Insertion and erasure at either end are O(1);
* at another place, O(1) in a doubly- or XOR-linked list and O(n) in a
* singly-linked one, which walks from the front to the node before. A
* circular list cannot take a sentinel, and the hierarchical structure has no
* node yet: each is refused at compile time.
*   Portability. C++17 floor.
*   deduction guides are gated on D_ENV_LANG_IS_CPP17_OR_HIGHER.
*   Dependencies:
*     linked_list_traits.hpp     (option flags, axis traits)
*     linked_list_iterator.hpp   (iterator family)
*     list.hpp                   (CRTP foundation)
*
* HOW TO USE
* ----------
*   Include it and take a named alias (DSinglyLinkedList, DDoublyLinkedList,
* DCircularDoublyLinkedList and the rest) or name DLinkedList by its value type
* and DLinkedListOption flags; it chooses its node and iterator from those
* flags.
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
* path:      /inc/djinterp/cpp/container/list/linked/linked_list.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NODE DEFINITIONS
    ----------------
2.  DEFAULT RESOLUTION
    ------------------
3.  DLinkedList CLASS TEMPLATE
    --------------------------
    1.  Option resolution - private, computed at compile time
    2.  Public type aliases - standard container interface
    3.  Constructors and destructor
    4.  Assignment
    5.  Capacity
    6.  End pointers - gated on the end-pointer axis
    7.  Element access
    8.  Iterators - gated on iterability
    9.  Modifiers - gated on writability
    10. Splice, sort and merge
    11. Intrusive entry points
    12. Storage strategy
    13. Private helpers
    14. State
4.  NAMED SUBTYPES
    --------------
    1.  Direction x end-pointer permutations
    2.  Circular variants
    3.  Sentinel variants
    4.  Fixed-capacity variants
    5.  Intrusive variants
    6.  Non-iterable variants
    7.  Immutable variant
5.  DEDUCTION GUIDES (C++17+)
    -------------------------
*/

#ifndef DJINTERP_CONTAINER_LIST_LINKED_LIST_HPP
#define DJINTERP_CONTAINER_LIST_LINKED_LIST_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>         // std::stable_sort
#include <cstddef>           // std::size_t, std::ptrdiff_t
#include <functional>        // std::less
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::iterator_traits
#include <limits>            // std::numeric_limits
#include <memory>            // std::allocator, std::allocator_traits
#include <new>               // placement new
#include <stdexcept>         // std::length_error
#include <type_traits>       // std::enable_if, std::conditional
#include <vector>            // std::vector
// djinterp
#include "../../../djinterp.hpp"            // framework root
#include "./linked_list_traits.hpp"         // D_LINKED_LIST_OPTION_*
#include "./linked_list_iterator.hpp"       // DLinkedListIterator
#include "../list.hpp"                      // DListBase
#include "../../container_failure.hpp"      // container_fail
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uintptr_t


NS_DJINTERP


//==============================================================================
// 1.  NODE DEFINITIONS
//==============================================================================

// DLinkedListNodeBase
//   class: CRTP base supplying flags shared by every linked-list node shape.
// is_sentinel marks a sentinel/dummy node so that iterators can recognize
// end-of-list without nullptr comparisons.
template<typename Derived>
struct DLinkedListNodeBase
{
public:
    // is_sentinel
    //   field: true when this node is a sentinel / dummy. Real payload data
    // members on a sentinel are unspecified.
    bool m_is_sentinel;

    // DLinkedListNodeBase
    //   constructor: default — non-sentinel.
    constexpr
    DLinkedListNodeBase() noexcept
        : m_is_sentinel(false)
    {}
};

// DSinglyLinkedListNode
//   struct: a node carrying only a forward pointer. The .next member is
// mandatory for has_next_link to succeed. The .value member is the payload
// (also reachable via data()).
template<typename Value>
struct DSinglyLinkedListNode
    : public DLinkedListNodeBase<DSinglyLinkedListNode<Value>>
{
public:
    using value_type = Value;
    using node_type  = DSinglyLinkedListNode<Value>;

    // value
    //   field: payload storage.
    Value      value;

    // next
    //   field: forward link; nullptr at end of a linear list.
    node_type* next;

    // DSinglyLinkedListNode
    //   constructor: default.
    DSinglyLinkedListNode() noexcept
        : DLinkedListNodeBase<node_type>(),
          value(),
          next(nullptr)
    {}

    // DSinglyLinkedListNode
    //   constructor: copies a payload value.
    explicit
    DSinglyLinkedListNode(
        const Value& _v
    )
        : DLinkedListNodeBase<node_type>(),
          value(_v),
          next(nullptr)
    {}

    // DSinglyLinkedListNode
    //   constructor: moves a payload value.
    explicit
    DSinglyLinkedListNode(
        Value&& _v
    ) noexcept(
            std::is_nothrow_move_constructible<Value>::value)
        : DLinkedListNodeBase<node_type>(),
          value(static_cast<Value&&>(_v)),
          next(nullptr)
    {}

    // data
    //   accessor: payload reference (sequence/node uniformity).
    Value& data() noexcept
    {
        return value;
    }

    const Value& data() const noexcept
    {
        return value;
    }

    // copy operations are deleted — list-level deep copy handles the rewire of
    // .next pointers and is therefore the only correct path through which
    // nodes are duplicated.
    DSinglyLinkedListNode(
        const DSinglyLinkedListNode& _other
    ) = delete;

    DSinglyLinkedListNode& operator=(
        const DSinglyLinkedListNode& _other
    ) = delete;
};

// DDoublyLinkedListNode
//   struct: a node carrying both forward and backward pointers.
template<typename Value>
struct DDoublyLinkedListNode
    : public DLinkedListNodeBase<DDoublyLinkedListNode<Value>>
{
public:
    using value_type = Value;
    using node_type  = DDoublyLinkedListNode<Value>;

    // value
    //   field: payload storage.
    Value      value;

    // next
    //   field: forward link.
    node_type* next;

    // prev
    //   field: backward link.
    node_type* prev;

    DDoublyLinkedListNode() noexcept
        : DLinkedListNodeBase<node_type>(),
          value(),
          next(nullptr),
          prev(nullptr)
    {}

    explicit
    DDoublyLinkedListNode(
        const Value& _v
    )
        : DLinkedListNodeBase<node_type>(),
          value(_v),
          next(nullptr),
          prev(nullptr)
    {}

    explicit
    DDoublyLinkedListNode(
        Value&& _v
    ) noexcept(
            std::is_nothrow_move_constructible<Value>::value)
        : DLinkedListNodeBase<node_type>(),
          value(static_cast<Value&&>(_v)),
          next(nullptr),
          prev(nullptr)
    {}

    Value& data() noexcept
    {
        return value;
    }

    const Value& data() const noexcept
    {
        return value;
    }

    DDoublyLinkedListNode(
        const DDoublyLinkedListNode& _other
    ) = delete;

    DDoublyLinkedListNode& operator=(
        const DDoublyLinkedListNode& _other
    ) = delete;
};

// DXorLinkedListNode
//   struct: a node carrying a single .link member that holds the XOR of (prev,
// next) pointers. Halves per-node link storage in exchange for stateful
// traversal — the iterator must track the previous node so that next == link
// XOR prev. Useful when a doubly-linked list is desired but per-node memory is
// tight.
template<typename Value>
struct DXorLinkedListNode
    : public DLinkedListNodeBase<DXorLinkedListNode<Value>>
{
public:
    using value_type = Value;
    using node_type  = DXorLinkedListNode<Value>;

    // value
    //   field: payload storage.
    Value          value;

    // link
    //   field: XOR of the prev and next pointer bit-patterns, stored as
    // re_std::uintptr_t so the XOR is well-defined.
    re_std::uintptr_t link;

    DXorLinkedListNode() noexcept
        : DLinkedListNodeBase<node_type>(),
          value(),
          link(0u)
    {}

    explicit
    DXorLinkedListNode(
        const Value& _v
    )
        : DLinkedListNodeBase<node_type>(),
          value(_v),
          link(0u)
    {}

    explicit
    DXorLinkedListNode(
        Value&& _v
    ) noexcept(std::is_nothrow_move_constructible<Value>::value)
        : DLinkedListNodeBase<node_type>(),
          value(static_cast<Value&&>(_v)),
          link(0u)
    {}

    Value& data() noexcept
    {
        return value;
    }

    const Value& data() const noexcept
    {
        return value;
    }

    DXorLinkedListNode(
        const DXorLinkedListNode& _other
    ) = delete;

    DXorLinkedListNode& operator=(
        const DXorLinkedListNode& _other
    ) = delete;
};


//==============================================================================
// 2.  DEFAULT RESOLUTION
//==============================================================================

NS_INTERNAL

    // ll_pick_node
    //   trait: maps a DLinkedListOption flag set to the appropriate node
    // type. Direction-axis bits select the layout; ties are broken in favor of
    // doubly (the standard list behavior).
    template<typename          Value,
             DLinkedListOption Flags>
    struct ll_pick_node
    {
    private:
        static constexpr bool is_singly =
            ( linked_list_option_direction(Flags) ==
              DLinkedListOption::singly );
        static constexpr bool is_xor =
            ( linked_list_option_direction(Flags) ==
              DLinkedListOption::xor_linked );

    public:
        using type = typename std::conditional<
            is_singly,
            DSinglyLinkedListNode<Value>,
            typename std::conditional<
                is_xor,
                DXorLinkedListNode<Value>,
                DDoublyLinkedListNode<Value>
            >::type
        >::type;
    };

NS_END  // internal

// linked_list_option_resolve
//   function: fills unset axes with sensible linked-list defaults.
//   - direction : doubly
//   - ends : head_and_tail (head_only when direction == singly)
//   - topology : linear
//   - sentinel : none
//   - ownership : owning
//   - structure : flat
inline constexpr
DLinkedListOption
linked_list_option_resolve_axis(
    DLinkedListOption _axis_value,
    DLinkedListOption _default_value
) noexcept
{
    return ( (_axis_value == DLinkedListOption::none)
             ? _default_value
             : _axis_value );
}

// linked_list_option_resolve
//   function: returns _flags with all axes filled to their defaults where the
// user left them at none.
inline constexpr
DLinkedListOption
linked_list_option_resolve(
    DLinkedListOption _flags
) noexcept
{
    return
        ( linked_list_option_resolve_axis(linked_list_option_direction(_flags),
                                          DLinkedListOption::doubly) |
          linked_list_option_resolve_axis(linked_list_option_ends(_flags),
                                          DLinkedListOption::head_and_tail) |
          (_flags & ~( D_LINKED_LIST_OPTION_DIRECTION_MASK |
                       D_LINKED_LIST_OPTION_ENDS_MASK )) );
}


//==============================================================================
// 3.  DLinkedList CLASS TEMPLATE
//==============================================================================

// DLinkedList
//   class: parameterized linked list covering every permutation described in
// the file header. The class inherits the abstract DListBase CRTP foundation,
// which in turn inherits DSequentialBase. Mutating methods are SFINAE-gated on
// the resolved compile-time flag bits.
//
//   Template parameters:
//     Value element payload type
//     LinkFlags direction / ends / topology / sentinel /
//                    ownership / structure (DLinkedListOption)
//     ContainerFlags lifetime / iteration / ordering / multiplicity
//                    / storage (DContainerOption — defined elsewhere)
//     Capacity 0 for dynamic; non-zero for a fixed node pool
//     Allocator standard allocator type
template<typename          Value,
         DLinkedListOption LinkFlags      = DLinkedListOption::none,
         unsigned          ContainerFlags = 0u,
         std::size_t       Capacity       = 0u,
         typename          Allocator      = std::allocator<Value>>
class DLinkedList
    : public djinterp::DListBase<
          DLinkedList<Value, LinkFlags, ContainerFlags,
                      Capacity, Allocator>>
{
private:

    // 3.1    Option resolution - private, computed at compile time
    //--------------------------------------------------------------------------
    static constexpr DLinkedListOption k_link_resolved =
        linked_list_option_resolve(LinkFlags);

    D_STATIC_ASSERT(linked_list_option_axis_valid(LinkFlags),
                    "linked_list_option: at most one flag per axis "
                    "(direction / ends / sentinel).");

    // direction axis
    static constexpr bool k_is_singly =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::singly);
    static constexpr bool k_is_doubly =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::doubly);
    static constexpr bool k_is_xor =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::xor_linked);

    // end-pointer axis
    static constexpr bool k_has_head =
        ( linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::head_only) ||
          linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::head_and_tail) );
    static constexpr bool k_has_tail =
        ( linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::tail_only) ||
          linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::head_and_tail) );

    // topology axis
    static constexpr bool k_is_circular =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::circular);

    // sentinel axis
    static constexpr bool k_has_head_sent =
        ( linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::head_sentinel) ||
          linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::both_sentinels) );
    static constexpr bool k_has_tail_sent =
        ( linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::tail_sentinel) ||
          linked_list_option_has(k_link_resolved,
                                 DLinkedListOption::both_sentinels) );

    // ownership axis
    static constexpr bool k_is_intrusive =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::intrusive);

    // structure axis
    static constexpr bool k_is_hierarchical =
        linked_list_option_has(k_link_resolved,
                               DLinkedListOption::hierarchical);

    // mutability bits from the framework-wide DContainerOption (the bit
    // positions are fixed by container_options.hpp / radix_tree _common.hpp;
    // reproduced here as integer literals to avoid a mandatory include cycle
    // for the bare list module).
    static constexpr bool k_writable =
        ((ContainerFlags & 0x001u) != 0u);
    static constexpr bool k_immutable =
        ((ContainerFlags & 0x002u) != 0u);
    static constexpr bool k_iterable =
        ((ContainerFlags & 0x080u) == 0u);  // default iterable
    static constexpr bool k_unique =
        ((ContainerFlags & 0x400u) == 0u);  // default unique
    static constexpr bool k_fixed =
        ( ((ContainerFlags & 0x020u) != 0u) ||
          (Capacity > 0u) );

    // assembled mutability default — "writable unless explicitly immutable" so
    // that the typical case requires no flag.
    static constexpr bool k_is_mutable =
        ( k_writable ||
          (!k_immutable) );

public:

    // 3.2    Public type aliases - standard container interface
    //--------------------------------------------------------------------------
    using value_type      = Value;
    using allocator_type  = Allocator;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = Value&;
    using const_reference = const Value&;
    using pointer         = Value*;
    using const_pointer   = const Value*;

    // node_type
    //   alias: dispatched by the direction axis at compile time.
    using node_type = typename internal::ll_pick_node<
                          Value, k_link_resolved>::type;

    // iterator types
    using iterator               =
        DLinkedListIterator<node_type, false, false>;
    using const_iterator         =
        DLinkedListIterator<node_type, true,  false>;
    using reverse_iterator       =
        DLinkedListIterator<node_type, false, true>;
    using const_reverse_iterator =
        DLinkedListIterator<node_type, true,  true>;

    // option introspection — required by trait detection elsewhere
    using link_options_type        = DLinkedListOption;
    using container_options_type   = unsigned;

    static constexpr DLinkedListOption link_option_flags =
        k_link_resolved;
    static constexpr unsigned          container_option_flags =
        ContainerFlags;

    // axis booleans usable from generic code and trait queries
    static constexpr bool is_singly      = k_is_singly;
    static constexpr bool is_doubly      = k_is_doubly;
    static constexpr bool is_xor         = k_is_xor;
    static constexpr bool is_circular    = k_is_circular;
    static constexpr bool is_intrusive   = k_is_intrusive;
    static constexpr bool is_hierarchical= k_is_hierarchical;
    static constexpr bool is_iterable    = k_iterable;
    static constexpr bool is_writable    = k_is_mutable;
    static constexpr bool is_unique      = k_unique;
    static constexpr bool is_fixed       = k_fixed;

    // sentinel-axis booleans — surfaced as static members so that
    // has_head_sentinel / has_tail_sentinel detection in
    // linked_list_traits.hpp picks them up by name. Detection uses a two-step
    // probe (existence + truth), so a `false` value here correctly classifies
    // the list as sentinel-less.
    static constexpr bool has_head_sentinel = k_has_head_sent;
    static constexpr bool has_tail_sentinel = k_has_tail_sent;

    // 3.3    Constructors and destructor
    //--------------------------------------------------------------------------
    // The constructors that take values allocate their nodes, so an
    // intrusive list, whose nodes its user owns, has only the default, the
    // allocator and the move constructors.

    // DLinkedList
    //   constructor: an empty list.
    DLinkedList() noexcept
        : m_store(),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        m_init_store();
        m_init_sentinels();
    }

    // DLinkedList
    //   constructor: an empty list whose nodes _alloc allocates.
    explicit
    DLinkedList(
        const Allocator& _alloc
    ) noexcept
        : m_store(m_make_store(_alloc)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        m_init_store();
        m_init_sentinels();
    }

    // DLinkedList
    //   constructor: _count copies of _value. A fixed list ends the program,
    // or throws std::length_error, if _count passes its capacity.
    DLinkedList(
        size_type        _count,
        const Value&     _value,
        const Allocator& _alloc = Allocator()
    )
        : m_store(m_make_store(_alloc)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        m_init_store();
        m_init_sentinels();

        DListGuard guard = { this };

        // append the copies in order
        for (size_type i = 0u; i < _count; ++i)
        {
            m_push_back_impl(_value);
        }

        guard.m_list = nullptr;
    }

    // DLinkedList
    //   constructor: the elements of [_first, _last), in order. Iter must be
    // an iterator, so that two integers choose the constructor above.
    template<typename Iter,
             typename = typename std::iterator_traits<
                 Iter>::iterator_category>
    DLinkedList(
        Iter             _first,
        Iter             _last,
        const Allocator& _alloc = Allocator()
    )
        : m_store(m_make_store(_alloc)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        m_init_store();
        m_init_sentinels();

        DListGuard guard = { this };

        // append the range in order
        for (; _first != _last; ++_first)
        {
            m_push_back_impl(*_first);
        }

        guard.m_list = nullptr;
    }

    // DLinkedList
    //   constructor: the elements of _init, in order.
    DLinkedList(
        std::initializer_list<Value> _init,
        const Allocator&             _alloc = Allocator()
    )
        : m_store(m_make_store(_alloc)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        m_init_store();
        m_init_sentinels();

        DListGuard guard = { this };

        // append the list in order
        for (const Value& value : _init)
        {
            m_push_back_impl(value);
        }

        guard.m_list = nullptr;
    }

    // DLinkedList
    //   constructor: a copy of _other's elements, in new nodes, with the
    // allocator its allocator's select_on_container_copy_construction gives.
    DLinkedList(
        const DLinkedList& _other
    )
        : m_store(m_copy_store(_other.m_store)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        m_init_store();
        m_init_sentinels();

        DListGuard guard = { this };

        m_append_copy(_other);
        guard.m_list = nullptr;
    }

    // DLinkedList
    //   constructor: takes _other's nodes, which leaves it empty. A fixed
    // list's nodes live in its own pool, so its elements are moved one by
    // one instead; a move of an element that throws ends the program.
    DLinkedList(
        DLinkedList&& _other
    ) noexcept
        : m_store(m_move_store(_other.m_store)),
          m_head(nullptr),
          m_tail(nullptr),
          m_count(0u)
    {
        m_init_store();
        m_init_sentinels();
        m_take(_other);
    }

    // ~DLinkedList
    //   destructor: destroys and frees every node; an intrusive list unlinks
    // its nodes and leaves them to their owner.
    ~DLinkedList()
    {
        m_destroy_all();
    }

    // 3.4    Assignment
    //--------------------------------------------------------------------------
    // operator=
    //   function: replaces the elements with copies of _other's; the
    // allocator follows _other's where the allocator's
    // propagate_on_container_copy_assignment says so.
    DLinkedList& operator=(
        const DLinkedList& _other
    )
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        // a self-assignment keeps the list as it is
        if (this == &_other)
        {
            return *this;
        }

        m_destroy_all();
        m_assign_store(_other.m_store);
        m_append_copy(_other);

        return *this;
    }

    // operator=
    //   function: replaces the elements with _other's, taking its nodes where
    // the allocators allow it and moving its elements one by one otherwise;
    // _other is left empty.
    DLinkedList& operator=(
        DLinkedList&& _other
    ) noexcept
    {
        // a self-assignment keeps the list as it is
        if (this == &_other)
        {
            return *this;
        }

        m_destroy_all();
        m_move_assign_store(_other.m_store);
        m_take(_other);

        return *this;
    }

    // operator=
    //   function: replaces the elements with those of _init, in order.
    DLinkedList& operator=(
        std::initializer_list<Value> _init
    )
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        m_destroy_all();

        // append the list in order
        for (const Value& value : _init)
        {
            m_push_back_impl(value);
        }

        return *this;
    }

    // 3.5    Capacity
    //--------------------------------------------------------------------------
    // size
    //   function: the number of elements.
    size_type size() const noexcept
    {
        return m_count;
    }

    // empty
    //   function: whether the list holds no element.
    bool empty() const noexcept
    {
        return (m_count == 0u);
    }

    // max_size
    //   function: the most elements the list can hold: a fixed list's
    // capacity, or as many nodes as the allocator can give.
    size_type max_size() const noexcept
    {
        if constexpr (k_fixed)
        {
            return Capacity;
        }
        else if constexpr (k_is_intrusive)
        {
            return (std::numeric_limits<size_type>::max)();
        }
        else
        {
            return std::allocator_traits<node_alloc_type>::max_size(
                       m_store.m_alloc);
        }
    }

    // capacity
    //   function: a fixed list's capacity; a list that allocates each node
    // holds as many nodes as it has elements, so its capacity is its size.
    size_type capacity() const noexcept
    {
        if constexpr (k_fixed)
        {
            return Capacity;
        }
        else
        {
            return m_count;
        }
    }

    // 3.6    End pointers - gated on the end-pointer axis
    //--------------------------------------------------------------------------
    // head / tail
    //   function: the first and the last element's node, or nullptr when the
    // list is empty; a sentinel is never returned.
    template<bool H                                = k_has_head,
             typename std::enable_if<H, int>::type = 0>
    node_type* head() noexcept
    {
        return m_head;
    }

    template<bool H                                = k_has_head,
             typename std::enable_if<H, int>::type = 0>
    const node_type* head() const noexcept
    {
        return m_head;
    }

    template<bool T                                = k_has_tail,
             typename std::enable_if<T, int>::type = 0>
    node_type* tail() noexcept
    {
        return m_tail;
    }

    template<bool T                                = k_has_tail,
             typename std::enable_if<T, int>::type = 0>
    const node_type* tail() const noexcept
    {
        return m_tail;
    }

    // head_sentinel / tail_sentinel are conditionally exposed as public
    // members so that has_head_sentinel / has_tail_sentinel detection in
    // linked_list_traits.hpp can find them. Their
    // declarations live below, gated via using declarations on the private
    // node members; in the typical (no-sentinel) build, these are absent and
    // the traits report false.

    // 3.7    Element access
    //--------------------------------------------------------------------------
    // front / back
    //   function: the first and the last element. The list must not be
    // empty.
    reference front()
    {
        return m_head->value;
    }

    const_reference front() const
    {
        return m_head->value;
    }

    template<bool T                                = k_has_tail,
             typename std::enable_if<T, int>::type = 0>
    reference back()
    {
        return m_tail->value;
    }

    template<bool T                                = k_has_tail,
             typename std::enable_if<T, int>::type = 0>
    const_reference back() const
    {
        return m_tail->value;
    }

    // 3.8    Iterators - gated on iterability
    //--------------------------------------------------------------------------
    // begin / end and their const forms
    //   function: the first element and the place past the last. end()
    // remembers the last node, so that --end() reaches it where the node
    // goes back. In a circular list the iterators end on returning to the
    // first node, so an insertion or erasure at the front moves the end that
    // the iterators made before it hold.
    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    iterator begin() noexcept
    {
        return m_make_iterator(m_begin_node(),
                               m_before_first());
    }

    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    const_iterator begin() const noexcept
    {
        return m_make_const_iterator(m_begin_node(),
                                     m_before_first());
    }

    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    iterator end() noexcept
    {
        return m_make_iterator(m_end_node(),
                               m_tail);
    }

    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    const_iterator end() const noexcept
    {
        return m_make_const_iterator(m_end_node(),
                                     m_tail);
    }

    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    const_iterator cbegin() const noexcept
    {
        return m_make_const_iterator(m_begin_node(),
                                     m_before_first());
    }

    template<bool I                                = k_iterable,
             typename std::enable_if<I, int>::type = 0>
    const_iterator cend() const noexcept
    {
        return m_make_const_iterator(m_end_node(),
                                     m_tail);
    }

    // reverse iteration is only meaningful when the node supports backward
    // traversal (doubly- or xor-linked).
    //   rbegin / rend and their const forms
    //   function: the last element and the place before the first, walked
    // toward the front.
    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    reverse_iterator rbegin() noexcept
    {
        return m_make_reverse<reverse_iterator>(m_rbegin_node(),
                                                m_after_last());
    }

    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    const_reverse_iterator rbegin() const noexcept
    {
        return m_make_reverse<const_reverse_iterator>(m_rbegin_node(),
                                                      m_after_last());
    }

    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    reverse_iterator rend() noexcept
    {
        return m_make_reverse<reverse_iterator>(m_rend_node(),
                                                m_head);
    }

    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    const_reverse_iterator rend() const noexcept
    {
        return m_make_reverse<const_reverse_iterator>(m_rend_node(),
                                                      m_head);
    }

    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    template<bool I = k_iterable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( I &&
                                       B ), int>::type = 0>
    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    // 3.9    Modifiers - gated on writability
    //--------------------------------------------------------------------------
    // An insertion allocates its node: a fixed list ends the program, or
    // throws std::length_error, when its pool is full. An intrusive list
    // takes its user's nodes through section 11 instead.

    // push_front
    //   function: inserts _value before the first element.
    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void push_front(
        const Value& _value
    )
    {
        m_push_front_impl(_value);

        return;
    }

    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void push_front(
        Value&& _value
    )
    {
        m_push_front_impl(static_cast<Value&&>(_value));

        return;
    }

    // push_back is exposed only when there is a tail pointer (or when we are
    // willing to walk to the end — when k_has_tail is
    // false the push_back overload is not provided to keep the cost model
    // honest).
    //   push_back
    //   function: appends _value after the last element.
    template<bool W = k_is_mutable,
             bool T = k_has_tail,
             typename std::enable_if<( W &&
                                       T ), int>::type = 0>
    void push_back(
        const Value& _value
    )
    {
        m_push_back_impl(_value);

        return;
    }

    template<bool W = k_is_mutable,
             bool T = k_has_tail,
             typename std::enable_if<( W &&
                                       T ), int>::type = 0>
    void push_back(
        Value&& _value
    )
    {
        m_push_back_impl(static_cast<Value&&>(_value));

        return;
    }

    // pop_front
    //   function: erases the first element. The list must not be empty.
    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void pop_front()
    {
        node_type* const node = m_head;

        m_unlink(node,
                 m_before_first());
        m_release(node);

        return;
    }

    // pop_back
    //   function: erases the last element. The list must not be empty.
    template<bool W = k_is_mutable,
             bool B = ( k_is_doubly ||
                        k_is_xor ),
             typename std::enable_if<( W &&
                                       B ), int>::type = 0>
    void pop_back()
    {
        node_type* const node = m_tail;

        m_unlink(node,
                 m_prev_of_tail());
        m_release(node);

        return;
    }

    // insert / erase return iterator types, so they require iterability as
    // well as writability.
    //   insert
    //   function: inserts _value before _pos and returns its place. In a
    // singly-linked list the node before _pos is found by walking from the
    // front, unless _pos is the first element or the end.
    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    iterator insert(
        const_iterator _pos,
        const Value&   _value
    )
    {
        return m_insert_impl(_pos,
                             _value);
    }

    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    iterator insert(
        const_iterator _pos,
        Value&&        _value
    )
    {
        return m_insert_impl(_pos,
                             static_cast<Value&&>(_value));
    }

    // erase
    //   function: erases the element at _pos, which must be one, and returns
    // the place of the element after it. An iterator at the erased element
    // is invalid after; in an XOR-linked list, so is one at an element next
    // to it, whose step reads the erased node's address.
    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    iterator erase(
        const_iterator _pos
    )
    {
        node_type* const node = m_mutable(_pos.node());
        node_type* const prev = m_prev_for(node,
                                           m_mutable(_pos.prev_node()));
        node_type* const next = m_unlink(node,
                                         prev);

        m_release(node);

        return m_make_iterator(next,
                               (next == m_end_node()) ? m_tail : prev);
    }

    // erase
    //   function: erases the elements of [_first, _last) and returns _last's
    // place.
    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    iterator erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        // erase from _first until it meets _last
        while (_first != _last)
        {
            _first = erase(_first);
        }

        return m_make_iterator(m_mutable(_first.node()),
                               m_mutable(_first.prev_node()));
    }

    // clear
    //   function: erases every element; an intrusive list unlinks its nodes.
    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void clear() noexcept
    {
        m_destroy_all();

        return;
    }

    // 3.10   Splice, sort and merge
    //--------------------------------------------------------------------------
    // node-rewire moves between lists; O(1) when count is 1. Only meaningful
    // when the iteration surface is exposed. A fixed list's nodes live in its
    // own pool, so a fixed list moves the elements instead, one by one.

    // splice
    //   function: moves every element of _other before _pos, leaving _other
    // empty. Splicing a list into itself changes nothing.
    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    void splice(
        const_iterator _pos,
        DLinkedList&   _other
    )
    {
        // nothing to move, or a list into itself
        if ( (this == &_other) ||
             (_other.empty()) )
        {
            return;
        }

        // a pool's nodes stay in it: move the elements, each before the
        // place after the last one moved
        if constexpr (k_pooled)
        {
            const_iterator at = _pos;

            while (!_other.empty())
            {
                iterator placed =
                    m_insert_impl(at,
                                  static_cast<Value&&>(_other.front()));

                ++placed;
                at = placed;
                _other.pop_front();
            }
        }
        else
        {
            m_splice_chain(_pos,
                           _other);
        }

        return;
    }

    // splice
    //   function: moves the element at _other_pos, which must be one of
    // _other's, before _pos. _other may be this list.
    template<bool W = k_is_mutable,
             bool I = k_iterable,
             typename std::enable_if<( W &&
                                       I ), int>::type = 0>
    void splice(
        const_iterator _pos,
        DLinkedList&   _other,
        const_iterator _other_pos
    )
    {
        node_type* const node = m_mutable(_other_pos.node());
        node_type* const at   = m_mutable(_pos.node());

        // a node already before _pos, or _pos itself, stays where it is; a
        // ring's last node is not before its first, though it links to it
        if ( (this == &_other) &&
             ( (node == at) ||
               ( (at != m_head) &&
                 (node == m_prev_for(at,
                                     m_mutable(_pos.prev_node()))) ) ) )
        {
            return;
        }

        // a pool's nodes stay in it: move the element
        if constexpr (k_pooled)
        {
            if (this == &_other)
            {
                Value moved(static_cast<Value&&>(node->value));

                _other.erase(_other_pos);
                m_insert_impl(m_find_const(_pos),
                              static_cast<Value&&>(moved));
            }
            else
            {
                m_insert_impl(_pos,
                              static_cast<Value&&>(node->value));
                _other.erase(_other_pos);
            }
        }
        else
        {
            node_type* const prev =
                _other.m_prev_for(node,
                                  m_mutable(_other_pos.prev_node()));

            _other.m_unlink(node,
                            prev);
            m_link_at(node,
                      m_find_const(_pos));
        }

        return;
    }

    // sort
    //   function: orders the elements by _cmp, or by operator<, stably, by
    // relinking the nodes, so that an iterator keeps its element. It holds a
    // pointer to each node while it works; a refused allocation, or a _cmp
    // that throws, leaves the list as it was. These hide DListBase's sort,
    // which does nothing.
    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void sort()
    {
        sort(std::less<Value>());

        return;
    }

    template<typename Compare,
             bool     W                            = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void sort(
        Compare _cmp
    )
    {
        // nothing to order
        if (m_count < 2u)
        {
            return;
        }

        std::vector<node_type*> nodes;

        nodes.reserve(m_count);

        node_type* node = m_head;
        node_type* prev = m_before_first();

        // gather the nodes in their order
        for (size_type i = 0u; i < m_count; ++i)
        {
            nodes.push_back(node);

            node_type* const next = m_next_of(node,
                                              prev);

            prev = node;
            node = next;
        }

        std::stable_sort(nodes.begin(),
                         nodes.end(),
                         [&_cmp](const node_type* _a,
                                 const node_type* _b)
                         {
                             return _cmp(_a->value,
                                         _b->value);
                         });

        m_head  = nullptr;
        m_tail  = nullptr;
        m_count = 0u;
        m_init_sentinels();

        // relink the nodes in their new order
        for (node_type* sorted : nodes)
        {
            m_link_back(sorted);
        }

        return;
    }

    // merge
    //   function: moves every element of _other into this list, where each
    // comes before the first element _cmp, or operator<, puts after it. Two
    // lists in that order make one: of equal elements this list's come first,
    // and the rest keep their places. _other is left empty; a list merged
    // into itself is unchanged. A _cmp that throws leaves each element in one
    // list or the other.
    template<bool W                                = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void merge(
        DLinkedList& _other
    )
    {
        merge(_other,
              std::less<Value>());

        return;
    }

    template<typename Compare,
             bool     W                            = k_is_mutable,
             typename std::enable_if<W, int>::type = 0>
    void merge(
        DLinkedList& _other,
        Compare      _cmp
    )
    {
        // a list into itself
        if (this == &_other)
        {
            return;
        }

        node_type* node = m_head;
        node_type* prev = m_before_first();
        size_type  left = m_count;  // of this list's own, from node on

        // take _other's elements from its front, one at a time
        while (!_other.empty())
        {
            node_type* const first = _other.m_head;

            // pass this list's elements that do not come after it
            while ( (left > 0u) &&
                    (!_cmp(first->value,
                           node->value)) )
            {
                node_type* const next = m_next_of(node,
                                                  prev);

                prev  = node;
                node  = next;
                left -= 1u;
            }

            // a pool's nodes stay in it: move the element
            if constexpr (k_pooled)
            {
                node_type* const moved =
                    m_make_node(static_cast<Value&&>(first->value));

                _other.m_unlink(first,
                                _other.m_before_first());
                _other.m_release(first);
                prev = m_merge_link(moved,
                                    prev,
                                    node,
                                    left);
            }
            else
            {
                _other.m_unlink(first,
                                _other.m_before_first());
                prev = m_merge_link(first,
                                    prev,
                                    node,
                                    left);
            }
        }

        return;
    }

    // 3.11   Intrusive entry points
    //--------------------------------------------------------------------------
    // Only when k_is_intrusive. The intrusive list does not allocate; the user
    // passes an already-linked node (which they own) and the list rewires it.
    // The node must not be in a list; erase_node leaves it in none, its links
    // null.

    // push_front_node
    //   function: links _node before the first element.
    template<bool W = k_is_mutable,
             bool X = k_is_intrusive,
             typename std::enable_if<( W &&
                                       X ), int>::type = 0>
    void push_front_node(
        node_type* _node
    ) noexcept
    {
        m_link(_node,
               m_before_first(),
               m_begin_link(),
               true);

        return;
    }

    // push_back_node
    //   function: links _node after the last element.
    template<bool W = k_is_mutable,
             bool T = k_has_tail,
             bool X = k_is_intrusive,
             typename std::enable_if<( W  &&
                                       T  &&
                                       X ), int>::type = 0>
    void push_back_node(
        node_type* _node
    ) noexcept
    {
        m_link_back(_node);

        return;
    }

    // erase_node
    //   function: unlinks _node, which must be in this list, and clears its
    // links; its owner keeps it. In a singly- or XOR-linked list the node
    // before it is found by walking from the front.
    template<bool W = k_is_mutable,
             bool X = k_is_intrusive,
             typename std::enable_if<( W &&
                                       X ), int>::type = 0>
    void erase_node(
        node_type* _node
    ) noexcept
    {
        m_unlink(_node,
                 m_prev_for(_node,
                            nullptr));
        m_clear_links(_node);

        return;
    }

private:

    // 3.12   Storage strategy
    //--------------------------------------------------------------------------
    //   Fixed-size lists use a node pool inside the list, with a free list
    // of its slots; dynamic lists allocate each node individually via
    // Allocator-rebind.  Intrusive lists store nothing here — the
    // user owns the nodes — and only track the head / tail / count.
    static constexpr std::size_t k_pool_slots =
        (Capacity > 0u) ? Capacity : 1u;

    // k_pooled
    //   constant: whether the list makes its nodes in a pool of its own; an
    // intrusive list makes none, fixed or not.
    static constexpr bool k_pooled =
        ( k_fixed &&
          (!k_is_intrusive) );

    D_STATIC_ASSERT(( (!k_fixed) ||
                      (Capacity > 0u) ),
                    "a fixed-size linked list needs a Capacity above 0");

    D_STATIC_ASSERT(( (!k_is_circular) ||
                      ( (!k_has_head_sent) &&
                        (!k_has_tail_sent) ) ),
                    "a circular linked list has no end for a sentinel to mark");

    D_STATIC_ASSERT(!k_is_hierarchical,
                    "the hierarchical (skip-list) structure has no node yet");

    using node_alloc_type =
        typename std::allocator_traits<Allocator>::
            template rebind_alloc<node_type>;

    using node_alloc_traits = std::allocator_traits<node_alloc_type>;

    // k_allocs_may_differ
    //   constant: whether two lists' allocators can differ after a move, so
    // that one list's nodes may not be freed by the other.
    static constexpr bool k_allocs_may_differ =
        ( (!k_pooled)                                   &&
          (!k_is_intrusive)                             &&
          (!node_alloc_traits::is_always_equal::value)  &&
          (!node_alloc_traits::propagate_on_container_move_assignment::value) );

    // DFixedPool
    //   struct: the slots of a fixed list's nodes, each built in place when
    // taken and destroyed when given back, and the stack of free slots.
    struct DFixedPool
    {
        // filled before it is read: each slot as its node is built
        alignas(node_type) unsigned char m_bytes[sizeof(node_type) *
                                                 k_pool_slots];

        // filled before it is read, by m_init_store
        std::size_t m_free[k_pool_slots];

        std::size_t m_free_count;

        DFixedPool() noexcept
            : m_free_count(0u)
        {}
    };

    // DDynamicStore
    //   struct: the rebound allocator a dynamic list makes its nodes with.
    struct DDynamicStore
    {
        node_alloc_type m_alloc;

        DDynamicStore() noexcept(
            std::is_nothrow_default_constructible<node_alloc_type>::value)
            : m_alloc()
        {}

        explicit
        DDynamicStore(
            const node_alloc_type& _alloc
        ) noexcept
            : m_alloc(_alloc)
        {}
    };

    // DNoSentinel
    //   struct: the place of a sentinel the list's options leave out.
    struct DNoSentinel
    {};

    using storage_type = typename std::conditional<
                             k_pooled,
                             DFixedPool,
                             DDynamicStore>::type;

    using head_sentinel_type = typename std::conditional<
                                   k_has_head_sent,
                                   node_type,
                                   DNoSentinel>::type;

    using tail_sentinel_type = typename std::conditional<
                                   k_has_tail_sent,
                                   node_type,
                                   DNoSentinel>::type;

    // 3.13   Private helpers
    //--------------------------------------------------------------------------
    // 3.13.1 Storage
    // m_make_store / m_copy_store / m_move_store
    //   function: the store a constructor starts from: a dynamic list's
    // allocator, rebound; a fixed list's empty pool.
    static storage_type m_make_store(
        const Allocator& _alloc
    ) noexcept
    {
        if constexpr (k_pooled)
        {
            (void)_alloc;

            return storage_type();
        }
        else
        {
            return storage_type(node_alloc_type(_alloc));
        }
    }

    static storage_type m_copy_store(
        const storage_type& _other
    )
    {
        if constexpr (k_pooled)
        {
            (void)_other;

            return storage_type();
        }
        else
        {
            return storage_type(
                       node_alloc_traits::select_on_container_copy_construction(
                           _other.m_alloc));
        }
    }

    static storage_type m_move_store(
        storage_type& _other
    ) noexcept
    {
        if constexpr (k_pooled)
        {
            (void)_other;

            return storage_type();
        }
        else
        {
            return storage_type(_other.m_alloc);
        }
    }

    // m_assign_store / m_move_assign_store
    //   function: an assignment's allocator, taken from _other's where the
    // allocator propagates; the list is empty when they run.
    void m_assign_store(
        const storage_type& _other
    ) noexcept
    {
        if constexpr ( (!k_pooled) &&
                       node_alloc_traits::
                           propagate_on_container_copy_assignment::value )
        {
            m_store.m_alloc = _other.m_alloc;
        }
        else
        {
            (void)_other;
        }

        return;
    }

    void m_move_assign_store(
        storage_type& _other
    ) noexcept
    {
        if constexpr ( (!k_pooled) &&
                       node_alloc_traits::
                           propagate_on_container_move_assignment::value )
        {
            m_store.m_alloc = static_cast<node_alloc_type&&>(_other.m_alloc);
        }
        else
        {
            (void)_other;
        }

        return;
    }

    // m_init_store
    //   function: every slot of a fixed list's pool free, the first on top.
    void m_init_store() noexcept
    {
        if constexpr (k_pooled)
        {
            // stack the slots so that the first is taken first
            for (std::size_t i = 0u; i < k_pool_slots; ++i)
            {
                m_store.m_free[i] = (k_pool_slots - 1u - i);
            }

            m_store.m_free_count = k_pool_slots;
        }

        return;
    }

    // m_allocate_node
    //   function: storage for one node, not yet built: a pool's free slot,
    // or the allocator's. A full pool ends the program, or throws
    // std::length_error.
    node_type* m_allocate_node()
    {
        if constexpr (k_pooled)
        {
            // a full pool has no slot to give
            if (m_store.m_free_count == 0u)
            {
                internal::container_fail<std::length_error>(
                    "DLinkedList: the fixed node pool is full");
            }

            m_store.m_free_count -= 1u;

            const std::size_t slot = m_store.m_free[m_store.m_free_count];

            return reinterpret_cast<node_type*>(
                       m_store.m_bytes + (slot * sizeof(node_type)));
        }
        else
        {
            return node_alloc_traits::allocate(m_store.m_alloc,
                                               1u);
        }
    }

    // m_deallocate_node
    //   function: gives back the storage of a node already destroyed.
    void m_deallocate_node(
        node_type* _n
    ) noexcept
    {
        if constexpr (k_pooled)
        {
            const std::size_t slot = static_cast<std::size_t>(
                ( reinterpret_cast<unsigned char*>(_n) -
                  m_store.m_bytes ) / sizeof(node_type));

            m_store.m_free[m_store.m_free_count] = slot;
            m_store.m_free_count                += 1u;
        }
        else
        {
            node_alloc_traits::deallocate(m_store.m_alloc,
                                          _n,
                                          1u);
        }

        return;
    }

    // DNodeGuard
    //   struct: gives a node's storage back as it goes, unless m_storage was
    // cleared first, so that a build that throws leaves no slot taken
    // without a throw or a catch here.
    struct DNodeGuard
    {
        DLinkedList* m_list;
        node_type*   m_storage;

        ~DNodeGuard()
        {
            // the build did not finish: its storage goes back
            if (m_storage != nullptr)
            {
                m_list->m_deallocate_node(m_storage);
            }
        }
    };

    // DListGuard
    //   struct: empties a list as it goes, unless m_list was cleared first: a
    // constructor that throws ends without the destructor, which would have
    // freed the nodes made so far.
    struct DListGuard
    {
        DLinkedList* m_list;

        ~DListGuard()
        {
            // the constructor did not finish: its nodes go
            if (m_list != nullptr)
            {
                m_list->m_destroy_all();
            }
        }
    };

    // m_make_node
    //   function: a node built from _v in storage m_allocate_node gives;
    // the storage goes back if the build throws.
    template<typename FwdValue>
    node_type* m_make_node(
        FwdValue&& _v
    )
    {
        D_STATIC_ASSERT(!k_is_intrusive,
                        "an intrusive list holds the nodes its user links");

        node_type* const storage = m_allocate_node();
        DNodeGuard       guard   = { this, storage };
        node_type* const node    = ::new (static_cast<void*>(storage))
                                       node_type(static_cast<FwdValue&&>(_v));

        guard.m_storage = nullptr;

        return node;
    }

    // m_free_node
    //   function: destroys _n and gives back its storage.
    void m_free_node(
        node_type* _n
    ) noexcept
    {
        _n->~node_type();
        m_deallocate_node(_n);

        return;
    }

    // m_release
    //   function: what becomes of an unlinked node: freed by an owning list,
    // its links cleared by an intrusive one.
    void m_release(
        node_type* _n
    ) noexcept
    {
        if constexpr (k_is_intrusive)
        {
            m_clear_links(_n);
        }
        else
        {
            m_free_node(_n);
        }

        return;
    }

    // m_destroy_all
    //   function: releases every node and leaves the list empty, its
    // sentinels linked to each other.
    void m_destroy_all() noexcept
    {
        node_type* node = m_head;
        node_type* prev = m_before_first();

        // release each node, reading the next before the node goes
        for (size_type i = 0u; i < m_count; ++i)
        {
            node_type* const next = m_next_of(node,
                                              prev);

            prev = node;
            m_release(node);
            node = next;
        }

        m_head  = nullptr;
        m_tail  = nullptr;
        m_count = 0u;
        m_init_sentinels();

        return;
    }

    // 3.13.2 Ends and sentinels
    // m_init_sentinels
    //   function: marks the sentinels and links them to each other, as they
    // stand in an empty list.
    void m_init_sentinels() noexcept
    {
        if constexpr (k_has_head_sent)
        {
            m_head_sentinel.m_is_sentinel = true;
            m_set_links(&m_head_sentinel,
                        nullptr,
                        m_after());
        }

        if constexpr (k_has_tail_sent)
        {
            m_tail_sentinel.m_is_sentinel = true;
            m_set_links(&m_tail_sentinel,
                        m_before(),
                        nullptr);
        }

        return;
    }

    // m_before / m_after
    //   function: the head sentinel and the tail sentinel, or nullptr where
    // the options leave them out.
    node_type* m_before() noexcept
    {
        if constexpr (k_has_head_sent)
        {
            return &m_head_sentinel;
        }
        else
        {
            return nullptr;
        }
    }

    const node_type* m_before() const noexcept
    {
        return const_cast<DLinkedList*>(this)->m_before();
    }

    node_type* m_after() noexcept
    {
        if constexpr (k_has_tail_sent)
        {
            return &m_tail_sentinel;
        }
        else
        {
            return nullptr;
        }
    }

    const node_type* m_after() const noexcept
    {
        return const_cast<DLinkedList*>(this)->m_after();
    }

    // m_before_first / m_after_last
    //   function: the node a list's first node links back to, and the one
    // its last links on to: the other end in a ring, else the sentinel or
    // nullptr.
    node_type* m_before_first() const noexcept
    {
        if constexpr (k_is_circular)
        {
            return m_tail;
        }
        else
        {
            return m_mutable(m_before());
        }
    }

    node_type* m_after_last() const noexcept
    {
        if constexpr (k_is_circular)
        {
            return m_head;
        }
        else
        {
            return m_mutable(m_after());
        }
    }

    // m_begin_node / m_end_node / m_rbegin_node / m_rend_node
    //   function: the nodes begin(), end(), rbegin() and rend() stand at: the
    // first node, or the end; past the last, the tail sentinel or nullptr;
    // the last node, or rend()'s; before the first, the head sentinel or
    // nullptr. A ring's iterators end at nullptr.
    node_type* m_begin_node() const noexcept
    {
        return (m_head != nullptr) ? m_head : m_end_node();
    }

    node_type* m_end_node() const noexcept
    {
        if constexpr (k_is_circular)
        {
            return nullptr;
        }
        else
        {
            return m_mutable(m_after());
        }
    }

    node_type* m_rbegin_node() const noexcept
    {
        return (m_tail != nullptr) ? m_tail : m_rend_node();
    }

    node_type* m_rend_node() const noexcept
    {
        if constexpr (k_is_circular)
        {
            return nullptr;
        }
        else
        {
            return m_mutable(m_before());
        }
    }

    // m_begin_link
    //   function: the node a new first node links on to: the first node, or
    // in an empty list what follows the last.
    node_type* m_begin_link() const noexcept
    {
        return (m_head != nullptr) ? m_head : m_after_last();
    }

    // m_mutable
    //   function: a node pointer without its const; the list owns its
    // nodes, as a standard list's const_iterator leads to a mutable node.
    static node_type* m_mutable(
        const node_type* _n
    ) noexcept
    {
        return const_cast<node_type*>(_n);
    }

    // 3.13.3 Links
    // m_bits
    //   function: a node's address as the integer an XOR link holds.
    static re_std::uintptr_t m_bits(
        const node_type* _n
    ) noexcept
    {
        return reinterpret_cast<re_std::uintptr_t>(_n);
    }

    // m_set_links
    //   function: _x's own links: to _p behind it and _n after it.
    static void m_set_links(
        node_type* _x,
        node_type* _p,
        node_type* _n
    ) noexcept
    {
        if constexpr (k_is_xor)
        {
            _x->link = (m_bits(_p) ^ m_bits(_n));
        }
        else if constexpr (k_is_doubly)
        {
            _x->prev = _p;
            _x->next = _n;
        }
        else
        {
            (void)_p;
            _x->next = _n;
        }

        return;
    }

    // m_clear_links
    //   function: _x linked to nothing.
    static void m_clear_links(
        node_type* _x
    ) noexcept
    {
        m_set_links(_x,
                    nullptr,
                    nullptr);

        return;
    }

    // m_relink_next
    //   function: _p's link on to _old becomes a link on to _new; nothing
    // for a null _p.
    static void m_relink_next(
        node_type* _p,
        node_type* _old,
        node_type* _new
    ) noexcept
    {
        // no node there to relink
        if (_p == nullptr)
        {
            return;
        }

        if constexpr (k_is_xor)
        {
            _p->link ^= (m_bits(_old) ^ m_bits(_new));
        }
        else
        {
            (void)_old;
            _p->next = _new;
        }

        return;
    }

    // m_relink_prev
    //   function: _n's link back to _old becomes a link back to _new;
    // nothing for a null _n, or in a singly-linked list.
    static void m_relink_prev(
        node_type* _n,
        node_type* _old,
        node_type* _new
    ) noexcept
    {
        // no node there to relink
        if (_n == nullptr)
        {
            return;
        }

        if constexpr (k_is_xor)
        {
            _n->link ^= (m_bits(_old) ^ m_bits(_new));
        }
        else if constexpr (k_is_doubly)
        {
            (void)_old;
            _n->prev = _new;
        }
        else
        {
            (void)_old;
            (void)_new;
        }

        return;
    }

    // m_next_of
    //   function: the node after _x, whose node behind is _p.
    static node_type* m_next_of(
        node_type* _x,
        node_type* _p
    ) noexcept
    {
        if constexpr (k_is_xor)
        {
            return reinterpret_cast<node_type*>(m_bits(_p) ^ _x->link);
        }
        else
        {
            (void)_p;

            return _x->next;
        }
    }

    // m_prev_for
    //   function: the node behind _x, which is a node of this list or the
    // end. A doubly-linked node holds it; an XOR-linked list takes _hint, an
    // iterator's, where it has one; a singly-linked list, and an XOR one
    // without a hint, walk from the front.
    node_type* m_prev_for(
        node_type* _x,
        node_type* _hint
    ) const noexcept
    {
        // the first node's, and the end's, are the list's own
        if (_x == m_head)
        {
            return m_before_first();
        }

        if (_x == m_end_node())
        {
            return m_tail;
        }

        if constexpr (k_is_doubly)
        {
            (void)_hint;

            return _x->prev;
        }
        else
        {
            // an XOR iterator's node behind is its step's own
            if constexpr (k_is_xor)
            {
                if (_hint != nullptr)
                {
                    return _hint;
                }
            }
            else
            {
                (void)_hint;
            }

            node_type* prev = m_before_first();
            node_type* node = m_head;

            // walk until the node after prev is _x
            for (size_type i = 0u; i < m_count; ++i)
            {
                if (node == _x)
                {
                    return prev;
                }

                node_type* const next = m_next_of(node,
                                                  prev);

                prev = node;
                node = next;
            }

            return prev;
        }
    }

    // m_prev_of_tail
    //   function: the node behind the last.
    node_type* m_prev_of_tail() const noexcept
    {
        if constexpr (k_is_xor)
        {
            return reinterpret_cast<node_type*>(
                       m_bits(m_after_last()) ^ m_tail->link);
        }
        else
        {
            return m_prev_for(m_tail,
                              nullptr);
        }
    }

    // m_link
    //   function: links the unlinked _x between _p and _n, which stand next
    // to each other (in an empty list, its ends), and returns the node behind
    // it. Where it lands first or last it becomes the list's first or last
    // node; in a ring, where those are one place, _as_first says which.
    node_type* m_link(
        node_type* _x,
        node_type* _p,
        node_type* _n,
        bool       _as_first
    ) noexcept
    {
        const bool was_empty = (m_count == 0u);

        // a ring's only node links to itself
        if ( (k_is_circular) &&
             (was_empty) )
        {
            _p = _x;
            _n = _x;
        }

        bool at_front = ( (was_empty) ||
                          (_n == m_head) );
        bool at_back  = ( (was_empty) ||
                          (_p == m_tail) );

        // in a ring, between the last node and the first is both places
        if ( (k_is_circular)  &&
             (at_front)       &&
             (at_back)        &&
             (!was_empty) )
        {
            at_front = _as_first;
            at_back  = !_as_first;
        }

        m_set_links(_x,
                    _p,
                    _n);
        m_relink_next(_p,
                      _n,
                      _x);
        m_relink_prev(_n,
                      _p,
                      _x);

        // the ends move onto the node
        if (at_front)
        {
            m_head = _x;
        }

        if (at_back)
        {
            m_tail = _x;
        }

        m_count += 1u;

        return _p;
    }

    // m_link_back
    //   function: links the unlinked _x after the last node; returns the
    // node behind it.
    node_type* m_link_back(
        node_type* _x
    ) noexcept
    {
        node_type* const last = ( (m_tail != nullptr)
                                  ? m_tail
                                  : m_before_first() );

        return m_link(_x,
                      last,
                      m_after_last(),
                      false);
    }

    // m_merge_link
    //   function: links the unlinked _x between _p and _n while _left of this
    // list's own elements stand after it, or last where none does; returns
    // it, the node behind the next one.
    node_type* m_merge_link(
        node_type* _x,
        node_type* _p,
        node_type* _n,
        size_type  _left
    ) noexcept
    {
        if (_left == 0u)
        {
            m_link_back(_x);
        }
        else
        {
            m_link(_x,
                   _p,
                   _n,
                   true);
        }

        return _x;
    }

    // m_link_at
    //   function: links the unlinked _x before _pos, an iterator of this
    // list; returns the node behind it.
    node_type* m_link_at(
        node_type*     _x,
        const_iterator _pos
    ) noexcept
    {
        node_type* const at = m_mutable(_pos.node());

        // the end: after the last node
        if (at == m_end_node())
        {
            return m_link_back(_x);
        }

        return m_link(_x,
                      m_prev_for(at,
                                 m_mutable(_pos.prev_node())),
                      at,
                      true);
    }

    // m_unlink
    //   function: unlinks _x, a node of this list behind which stands _p,
    // and returns the node that followed it, or the end.
    node_type* m_unlink(
        node_type* _x,
        node_type* _p
    ) noexcept
    {
        node_type* const n       = m_next_of(_x,
                                             _p);
        const bool       is_last = (_x == m_tail);

        // the only node: the list's ends are each other again
        if (m_count == 1u)
        {
            m_head  = nullptr;
            m_tail  = nullptr;
            m_count = 0u;
            m_init_sentinels();

            return m_end_node();
        }

        m_relink_next(_p,
                      _x,
                      n);
        m_relink_prev(n,
                      _x,
                      _p);

        // the ends move past the node
        if (_x == m_head)
        {
            m_head = n;
        }

        if (is_last)
        {
            m_tail = _p;
        }

        m_count -= 1u;

        return is_last ? m_end_node() : n;
    }

    // 3.13.4 Insertion
    // m_push_front_impl / m_push_back_impl
    //   function: a node built from _v, linked first or last.
    template<typename FwdValue>
    void m_push_front_impl(
        FwdValue&& _v
    )
    {
        node_type* const node = m_make_node(static_cast<FwdValue&&>(_v));

        m_link(node,
               m_before_first(),
               m_begin_link(),
               true);

        return;
    }

    template<typename FwdValue>
    void m_push_back_impl(
        FwdValue&& _v
    )
    {
        node_type* const node = m_make_node(static_cast<FwdValue&&>(_v));

        m_link_back(node);

        return;
    }

    // m_insert_impl
    //   function: a node built from _v, linked before _pos; its iterator.
    template<typename FwdValue>
    iterator m_insert_impl(
        const_iterator _pos,
        FwdValue&&     _v
    )
    {
        node_type* const node = m_make_node(static_cast<FwdValue&&>(_v));
        node_type* const prev = m_link_at(node,
                                          _pos);

        return m_make_iterator(node,
                               prev);
    }

    // m_append_copy
    //   function: appends a copy of each of _other's elements, in order.
    void m_append_copy(
        const DLinkedList& _other
    )
    {
        node_type* node = _other.m_head;
        node_type* prev = _other.m_before_first();

        // copy each element, walking _other's nodes
        for (size_type i = 0u; i < _other.m_count; ++i)
        {
            m_push_back_impl(static_cast<const Value&>(node->value));

            node_type* const next = m_next_of(node,
                                              prev);

            prev = node;
            node = next;
        }

        return;
    }

    // m_take
    //   function: takes _other's nodes into this empty list, which leaves
    // _other empty: its chain relinked to this list's ends, or, from a
    // fixed list's pool, its elements moved one by one.
    void m_take(
        DLinkedList& _other
    ) noexcept
    {
        // nothing to take
        if (_other.m_count == 0u)
        {
            return;
        }

        if constexpr (k_pooled)
        {
            m_move_elements(_other);
        }
        else if constexpr (k_allocs_may_differ)
        {
            // another allocator's nodes cannot be freed by this one's
            if (m_store.m_alloc == _other.m_store.m_alloc)
            {
                m_adopt_chain(_other,
                              m_before_first(),
                              m_after_last(),
                              false);
            }
            else
            {
                m_move_elements(_other);
            }
        }
        else
        {
            m_adopt_chain(_other,
                          m_before_first(),
                          m_after_last(),
                          false);
        }

        return;
    }

    // m_move_elements
    //   function: appends each of _other's elements, moved, in order, then
    // empties _other.
    void m_move_elements(
        DLinkedList& _other
    )
    {
        node_type* node = _other.m_head;
        node_type* prev = _other.m_before_first();

        // move each element, walking _other's nodes
        for (size_type i = 0u; i < _other.m_count; ++i)
        {
            m_push_back_impl(static_cast<Value&&>(node->value));

            node_type* const next = m_next_of(node,
                                              prev);

            prev = node;
            node = next;
        }

        _other.m_destroy_all();

        return;
    }

    // m_adopt_chain
    //   function: moves _other's whole chain between _p and _n, which stand
    // next to each other in this list (an empty list's ends), leaving _other
    // empty. Its first node's link back and its last's on move from
    // _other's ends to _p and _n; in a ring, _as_first says whether a chain
    // between the last node and the first comes first or last.
    void m_adopt_chain(
        DLinkedList& _other,
        node_type*   _p,
        node_type*   _n,
        bool         _as_first
    ) noexcept
    {
        node_type* const first     = _other.m_head;
        node_type* const last      = _other.m_tail;
        node_type* const old_p     = _other.m_before_first();
        node_type* const old_n     = _other.m_after_last();
        const size_type  count     = _other.m_count;
        const bool       was_empty = (m_count == 0u);

        // a ring's chain, into an empty ring, closes on itself
        if ( (k_is_circular) &&
             (was_empty) )
        {
            _p = last;
            _n = first;
        }

        bool at_front = ( (was_empty) ||
                          (_n == m_head) );
        bool at_back  = ( (was_empty) ||
                          (_p == m_tail) );

        // in a ring, between the last node and the first is both places
        if ( (k_is_circular)  &&
             (at_front)       &&
             (at_back)        &&
             (!was_empty) )
        {
            at_front = _as_first;
            at_back  = !_as_first;
        }

        m_relink_prev(first,
                      old_p,
                      _p);
        m_relink_next(last,
                      old_n,
                      _n);

        // the chain closed on itself already has its ends
        if (!( (k_is_circular) &&
               (was_empty) ))
        {
            m_relink_next(_p,
                          _n,
                          first);
            m_relink_prev(_n,
                          _p,
                          last);
        }

        if (at_front)
        {
            m_head = first;
        }

        if (at_back)
        {
            m_tail = last;
        }

        m_count += count;

        _other.m_head  = nullptr;
        _other.m_tail  = nullptr;
        _other.m_count = 0u;
        _other.m_init_sentinels();

        return;
    }

    // m_splice_chain
    //   function: moves _other's whole chain before _pos.
    void m_splice_chain(
        const_iterator _pos,
        DLinkedList&   _other
    ) noexcept
    {
        node_type* const at = m_mutable(_pos.node());

        // the end: after the last node
        if (at == m_end_node())
        {
            m_adopt_chain(_other,
                          (m_tail != nullptr) ? m_tail : m_before_first(),
                          m_after_last(),
                          false);

            return;
        }

        m_adopt_chain(_other,
                      m_prev_for(at,
                                 m_mutable(_pos.prev_node())),
                      at,
                      true);

        return;
    }

    // m_find_const
    //   function: _pos made again from its node, with the node behind it
    // found anew, for a position whose neighbours have just changed.
    const_iterator m_find_const(
        const_iterator _pos
    ) const noexcept
    {
        node_type* const at = m_mutable(_pos.node());

        return m_make_const_iterator(at,
                                     m_prev_for(at,
                                                nullptr));
    }

    // 3.13.5 Iterators
    // m_make_iterator / m_make_const_iterator
    //   function: an iterator at _node, behind which stands _prev; a ring's
    // iterators end on coming back to the first node.
    iterator m_make_iterator(
        node_type* _node,
        node_type* _prev
    ) const noexcept
    {
        return iterator(_node,
                        _prev,
                        k_is_circular ? m_head : nullptr);
    }

    const_iterator m_make_const_iterator(
        const node_type* _node,
        const node_type* _prev
    ) const noexcept
    {
        return const_iterator(_node,
                              _prev,
                              k_is_circular ? m_head : nullptr);
    }

    // m_make_reverse
    //   function: a reverse iterator, Reverse, at _node, after which stands
    // _next; a ring's end on coming back to the last node.
    template<typename Reverse>
    Reverse m_make_reverse(
        node_type* _node,
        node_type* _next
    ) const noexcept
    {
        return Reverse(_node,
                       _next,
                       k_is_circular ? m_tail : nullptr);
    }

    // 3.14   State
    //--------------------------------------------------------------------------
    storage_type       m_store;
    head_sentinel_type m_head_sentinel;   // the head sentinel, where kept
    tail_sentinel_type m_tail_sentinel;   // the tail sentinel, where kept
    node_type*         m_head;            // the first node, nullptr if none
    node_type*         m_tail;            // the last node, kept for every
                                          // shape; tail() and back() need a
                                          // tail end
    size_type          m_count;
};


//==============================================================================
// 4.  NAMED SUBTYPES
//==============================================================================

// 4.1    Direction x end-pointer permutations
//------------------------------------------------------------------------------
// DSinglyLinkedList
//   alias: classic single-direction list with O(1) head access.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DSinglyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::singly | DLinkedListOption::head_only,
    0u, 0u, Allocator>;

// DSinglyLinkedListWithTail
//   alias: forward-only links but also tracks tail for O(1) push_back.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DSinglyLinkedListWithTail = DLinkedList<
    Value,
    DLinkedListOption::singly | DLinkedListOption::head_and_tail,
    0u, 0u, Allocator>;

// DDoublyLinkedList
//   alias: classic two-direction list — std::list-equivalent default.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly | DLinkedListOption::head_and_tail,
    0u, 0u, Allocator>;

// DXorLinkedList
//   alias: bidirectional traversal with single-pointer-per-node memory savings.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DXorLinkedList = DLinkedList<
    Value,
    DLinkedListOption::xor_linked | DLinkedListOption::head_and_tail,
    0u, 0u, Allocator>;

// 4.2    Circular variants
//------------------------------------------------------------------------------
// DCircularSinglyLinkedList
//   alias: tail's next loops to head. Useful for round-robin schedulers.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DCircularSinglyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::singly        |
        DLinkedListOption::head_only |
        DLinkedListOption::circular,
    0u, 0u, Allocator>;

// DCircularDoublyLinkedList
//   alias: bidirectional ring — head's prev == tail.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DCircularDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly             |
        DLinkedListOption::head_and_tail  |
        DLinkedListOption::circular,
    0u, 0u, Allocator>;

// 4.3    Sentinel variants
//------------------------------------------------------------------------------
// DSentinelSinglyLinkedList
//   alias: singly-linked list with a head sentinel; simplifies push_front /
// pop_front to never need a nullptr branch.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DSentinelSinglyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::singly       |
        DLinkedListOption::head_only|
        DLinkedListOption::head_sentinel,
    0u, 0u, Allocator>;

// DSentinelDoublyLinkedList
//   alias: doubly-linked list with both head and tail sentinels. Mirrors
// libstdc++'s std::list layout (single sentinel that doubles
// as both ends in the circular form, but here we expose them distinctly for
// non-circular layouts).
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DSentinelDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly             |
        DLinkedListOption::head_and_tail  |
        DLinkedListOption::both_sentinels,
    0u, 0u, Allocator>;

// 4.4    Fixed-capacity variants
//------------------------------------------------------------------------------
// DFixedSinglyLinkedList
//   alias: stack-allocated node pool; insertion throws when the pool is
// exhausted.
template<typename    Value,
         std::size_t N,
         typename    Allocator = std::allocator<Value>>
using DFixedSinglyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::singly | DLinkedListOption::head_only,
    0x020u, N, Allocator>;   // 0x020u = DContainerOption::fixed_size

// DFixedDoublyLinkedList
//   alias: stack-allocated, doubly-linked node pool.
template<typename    Value,
         std::size_t N,
         typename    Allocator = std::allocator<Value>>
using DFixedDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly | DLinkedListOption::head_and_tail,
    0x020u, N, Allocator>;

// 4.5    Intrusive variants
//------------------------------------------------------------------------------
// DIntrusiveSinglyLinkedList
//   alias: forward-only intrusive list. Caller owns the nodes; the list
// maintains only head/tail/count.
template<typename Value>
using DIntrusiveSinglyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::singly         |
        DLinkedListOption::head_only  |
        DLinkedListOption::intrusive,
    0u, 0u, std::allocator<Value>>;

// DIntrusiveDoublyLinkedList
//   alias: bidirectional intrusive list — the workhorse for boost-
// intrusive-style scenarios where allocator overhead is unwanted.
template<typename Value>
using DIntrusiveDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly             |
        DLinkedListOption::head_and_tail  |
        DLinkedListOption::intrusive,
    0u, 0u, std::allocator<Value>>;

// 4.6    Non-iterable variants
//------------------------------------------------------------------------------
// DNonIterableDoublyLinkedList
//   alias: writable doubly-linked list with no begin()/end(). Useful when only
// push/pop/front/back are needed and iteration overhead (iterator traits,
// etc.) should be elided.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DNonIterableDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly | DLinkedListOption::head_and_tail,
    0x080u, 0u, Allocator>;   // 0x080u: the iteration bit, k_iterable's

// 4.7    Immutable variant
//------------------------------------------------------------------------------
// DImmutableDoublyLinkedList
//   alias: read-only doubly-linked list. All mutation methods are
// SFINAE-removed at the class-template level.
template<typename Value,
         typename Allocator = std::allocator<Value>>
using DImmutableDoublyLinkedList = DLinkedList<
    Value,
    DLinkedListOption::doubly | DLinkedListOption::head_and_tail,
    0x002u, 0u, Allocator>;   // 0x002u = DContainerOption::immutable


//==============================================================================
// 5.  DEDUCTION GUIDES (C++17+)
//==============================================================================

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// DLinkedList{x, y, z, ...} deduces a DDoublyLinkedList of the element type.
// A guide must name the class template itself, not an alias of it (clang++
// holds to this; g++ let the alias through), so the target is spelt as the
// specialization DDoublyLinkedList<First> stands for.
template<typename    First,
         typename... Rest>
DLinkedList(
    First   _first,
    Rest... _rest
) ->
    DLinkedList<First,
                DLinkedListOption::doubly | DLinkedListOption::head_and_tail,
                0u,
                0u,
                std::allocator<First>>;

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_LIST_LINKED_LIST_HPP
