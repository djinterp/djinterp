/*******************************************************************************
* djinterp [container]                                  linked_list_iterator.hpp
*
* DLinkedListIterator: one iterator for every linked-list topology.
*   This header provides a single iterator class template, DLinkedListIterator,
* that adapts itself - through node-trait introspection - to the topology of the
* underlying node:
*     - singly-linked : forward_iterator_tag
*     - doubly-linked : bidirectional_iterator_tag
*     - xor-linked    : bidirectional_iterator_tag (with prev state)
*     - skip-list     : forward_iterator_tag at level 0
*   It also handles the cross-cutting axes:
*     - linear vs circular            (end-detection rule)
*     - sentinel vs no-sentinel       (end-pointer comparison)
*     - mutable vs const              (template IsConst flag)
*     - forward vs reverse            (template IsReverse flag)
*   The iterator is non-owning: it merely traverses an external node graph
* through the link members detected by linked_list_traits.hpp. Iterator validity
* follows the standard linked-list rules - only the iterator pointing at an
* erased node is invalidated, all others remain stable.
*   For range-based-for support, ranges and adaptors are provided as free
* functions:
*     for (auto& x : a_linked_list)              // standard
*     for (auto& x : reversed(a_linked_list))    // reverse adaptor
*   Portability. C++11 baseline. The file uses a tag-dispatch pattern internally
* rather than `if constexpr` so it works on every supported standard.
*
* HOW TO USE
* ----------
*   Include it and iterate a node chain with make_linked_list_iterator
* (make_const_linked_list_iterator for read-only), or a list backwards with for
* (auto& x : reversed(list)).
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
* path:      /inc/djinterp/cpp/container/list/linked/linked_list_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ITERATOR-CATEGORY DISPATCH
    --------------------------
    1.  Advancement policies
2.  DLinkedListIterator
    -------------------
    1.  Standard iterator type aliases
    2.  Constructors
    3.  Dereference
    4.  Forward advance - operator++
    5.  Backward advance
    6.  Comparison
    7.  Raw node access
    8.  Step helpers - singly
    9.  Step helpers - doubly
    10. Step helpers - xor-linked
    11. Step helpers - skip list (forward at level 0)
    12. Unused-shape catch-alls
    13. State
3.  CONVENIENCE ALIASES
    -------------------
4.  RANGE ADAPTOR
    -------------
5.  FREE CONSTRUCTORS
    -----------------
*/

#ifndef DJINTERP_CONTAINER_LIST_LINKED_LIST_ITERATOR_HPP
#define DJINTERP_CONTAINER_LIST_LINKED_LIST_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::ptrdiff_t
#include <iterator>     // std::bidirectional_iterator_tag
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../../../djinterp.hpp"     // framework root
#include "./linked_list_traits.hpp"  // is_doubly_linked_node
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uintptr_t


NS_DJINTERP


//==============================================================================
// 1.  ITERATOR-CATEGORY DISPATCH
//==============================================================================

NS_INTERNAL

    // ll_iterator_category
    //   trait: derives the standard iterator-category tag from the node shape
    // detected by linked_list_traits.hpp. Doubly- and XOR-linked nodes yield
    // bidirectional; everything else yields forward.
    template<typename Node,
             bool     Bi = ( is_doubly_linked_node<Node>::value ||
                             is_xor_linked_node<Node>::value )>
    struct ll_iterator_category
    {
        using type = std::forward_iterator_tag;
    };

    // ll_iterator_category<Node, true>
    //   helper: the case where `( is_doubly_linked_node<Node>::value ||
    // is_xor_linked_node<Node>::value )` is true; it maps to
    // `std::bidirectional_iterator_tag`.
    template<typename Node>
    struct ll_iterator_category<Node, true>
    {
        using type = std::bidirectional_iterator_tag;
    };

    // ll_payload_type
    //   trait: deduces the payload type carried by Node. Prefers a `value`
    // member over a `data()` accessor.
    template<typename Node,
             bool     HasValue = internal::has_node_value_helper<Node>::value>
    struct ll_payload_type
    {
        using type = typename std::remove_reference<
            decltype(std::declval<Node&>().data())>::type;
    };

    // ll_payload_type<Node, true>
    //   helper: the case where `internal::has_node_value_helper<Node>::value`
    // is true; it maps to `typename std::remove_reference<
    // decltype(std::declval<Node&>().value)>::type`.
    template<typename Node>
    struct ll_payload_type<Node, true>
    {
        using type = typename std::remove_reference<
            decltype(std::declval<Node&>().value)>::type;
    };

    // ll_payload_ref
    //   helper: returns a reference to the payload through whichever accessor
    // Node exposes. Dispatches at compile time via the HasValue tag.
    template<typename Node>
    inline auto
    ll_payload_ref(
        Node&          _n,
        std::true_type /*_has_value*/
    ) noexcept -> decltype(_n.value)&
    {
        return _n.value;
    }

    template<typename Node>
    inline auto
    ll_payload_ref(
        Node&           _n,
        std::false_type /*_has_value*/
    ) noexcept -> decltype(_n.data())&
    {
        return _n.data();
    }

// 1.1    Advancement policies
//------------------------------------------------------------------------------
// Internal tag-dispatched advance / retreat.

    // advance_singly
    //   helper: forward step for a singly-linked node.
    template<typename Node>
    inline Node*
    advance_singly(
        Node* _curr,
        Node* /* _prev unused */
    ) noexcept
    {
        return (_curr != nullptr) ? _curr->next : nullptr;
    }

    // advance_doubly_forward
    //   helper: forward step for a doubly-linked node.
    template<typename Node>
    inline
    Node*
    advance_doubly_forward(
        Node* _curr
    ) noexcept
    {
        return (_curr != nullptr) ? _curr->next : nullptr;
    }

    // advance_doubly_backward
    //   helper: backward step for a doubly-linked node.
    template<typename Node>
    inline
    Node*
    advance_doubly_backward(
        Node* _curr
    ) noexcept
    {
        return (_curr != nullptr) ? _curr->prev : nullptr;
    }

    // advance_xor
    //   helper: forward (or backward - same code) step for an XOR- linked
    // node. XOR-linked traversal needs to know the previous node so that next
    // == link XOR prev.
    template<typename Node>
    inline
    Node*
    advance_xor(
        Node* _curr,
        Node* _prev
    ) noexcept
    {
        if (_curr == nullptr)
        {
            return nullptr;
        }

        re_std::uintptr_t prev_bits =
            reinterpret_cast<re_std::uintptr_t>(_prev);
        re_std::uintptr_t link_bits =
            static_cast<re_std::uintptr_t>(_curr->link);

        return reinterpret_cast<Node*>(prev_bits ^ link_bits);
    }

NS_END  // internal


//==============================================================================
// 2.  DLinkedListIterator
//==============================================================================

// DLinkedListIterator
//   class: a non-owning forward / bidirectional iterator over a linked-list
// node graph. Adapts to the underlying node shape:
//
//   Node - the concrete node type (must satisfy
//                 is_linked_list_node)
//   IsConst - when true, dereferences yield const references
//   IsReverse - when true, ++ moves toward the head; only valid
//                 when the node shape supports backward traversal
//                 (doubly- or xor-linked).
//
//   Comparison is performed by raw pointer equality on the current node. An
// end-iterator is constructed with m_current == nullptr. Sentinel-based lists
// pass the address of the sentinel node as the end value.
template<typename Node,
         bool     IsConst   = false,
         bool     IsReverse = false>
class DLinkedListIterator
{
    // Reverse iteration is only meaningful when the underlying node shape
    // supports backward traversal. Without this guard a user
    // could construct DLinkedListIterator<SinglyNode, false, true> and have
    // ++ silently no-op via the catch-all step helper. Failing fast at
    // instantiation is preferable.
    D_STATIC_ASSERT(( !IsReverse                          ||
                      is_doubly_linked_node<Node>::value  ||
                      is_xor_linked_node<Node>::value ),
                    "reverse_linked_list_iterator requires a "
                    "bidirectional node shape (doubly- or xor-linked).");

public:

    // 2.1    Standard iterator type aliases
    //--------------------------------------------------------------------------
    using iterator_category =
        typename internal::ll_iterator_category<Node>::type;
    using value_type        =
        typename internal::ll_payload_type<Node>::type;
    using difference_type   = std::ptrdiff_t;
    using pointer           = typename std::conditional<
                                  IsConst,
                                  const value_type*,
                                  value_type*>::type;
    using reference         = typename std::conditional<
                                  IsConst,
                                  const value_type&,
                                  value_type&>::type;
    using node_type         = Node;
    using node_pointer      = typename std::conditional<
                                  IsConst,
                                  const Node*,
                                  Node*>::type;

    // 2.2    Constructors
    //--------------------------------------------------------------------------
    // DLinkedListIterator
    //   constructor: end-iterator (null current).
    constexpr
    DLinkedListIterator() noexcept
        : m_current(nullptr),
          m_prev(nullptr),
          m_origin(nullptr)
    {}

    // DLinkedListIterator
    //   constructor: from a starting node. Used by begin() / end() factories.
    // _origin is non-null for circular lists; the iterator considers itself
    // "at end" when it returns to the origin after at least one advance.
    explicit
    DLinkedListIterator(
        node_pointer _start,
        node_pointer _prev   = nullptr,
        node_pointer _origin = nullptr
    ) noexcept
        : m_current(_start),
          m_prev(_prev),
          m_origin(_origin)
    {}

    // DLinkedListIterator
    //   constructor: a const iterator from the mutable iterator at the same
    // place, as a standard container's iterator converts to its
    // const_iterator, so that insert(begin(), ...) takes either.
    template<bool                                            OtherConst,
             typename std::enable_if<( IsConst &&
                                       !OtherConst ), int>::type = 0>
    DLinkedListIterator(
        const DLinkedListIterator<Node, OtherConst, IsReverse>& _other
    ) noexcept
        : m_current(_other.m_current),
          m_prev(_other.m_prev),
          m_origin(_other.m_origin)
    {}

    // 2.3    Dereference
    //--------------------------------------------------------------------------
    reference operator*() const noexcept
    {
        return internal::ll_payload_ref(*const_cast<Node*>(m_current),
                                        djinterp::bool_constant<
                internal::has_node_value_helper<Node>::value>{});
    }

    pointer operator->() const noexcept
    {
        return &(operator*());
    }

    // 2.4    Forward advance - operator++
    //--------------------------------------------------------------------------
    DLinkedListIterator& operator++() noexcept
    {
        m_step_advance(djinterp::bool_constant<IsReverse>{},
                       ll_node_shape{});

        return *this;
    }

    DLinkedListIterator operator++(
        int
    ) noexcept
    {
        DLinkedListIterator tmp = *this;

        ++(*this);

        return tmp;
    }

    // 2.5    Backward advance
    //--------------------------------------------------------------------------
    // operator-- (only when the node supports it)

    template<typename N = Node,
             typename = typename std::enable_if<
                 ( is_doubly_linked_node<N>::value ||
                   is_xor_linked_node<N>::value )>::type>
    DLinkedListIterator& operator--() noexcept
    {
        m_step_retreat(djinterp::bool_constant<IsReverse>{},
                       ll_node_shape{});

        return *this;
    }

    template<typename N = Node,
             typename = typename std::enable_if<
                 ( is_doubly_linked_node<N>::value ||
                   is_xor_linked_node<N>::value )>::type>
    DLinkedListIterator operator--(
        int
    ) noexcept
    {
        DLinkedListIterator tmp = *this;

        --(*this);

        return tmp;
    }

    // 2.6    Comparison
    //--------------------------------------------------------------------------
    friend
    bool operator==(
        const DLinkedListIterator& _a,
        const DLinkedListIterator& _b
    ) noexcept
    {
        return (_a.m_current == _b.m_current);
    }

    friend
    bool operator!=(
        const DLinkedListIterator& _a,
        const DLinkedListIterator& _b
    ) noexcept
    {
        return (_a.m_current != _b.m_current);
    }

    // 2.7    Raw node access
    //--------------------------------------------------------------------------
    // Used by container implementations during splice / erase to recover the
    // underlying node from an iterator.

    node_pointer node() const noexcept
    {
        return m_current;
    }

    node_pointer prev_node() const noexcept
    {
        return m_prev;
    }

private:
    // the mutable iterator's state is read by the const iterator's converting
    // constructor
    template<typename,
             bool,
             bool>
    friend class DLinkedListIterator;

    // internal node-shape tag - selects the right step helper at compile time
    // without requiring `if constexpr`.
    enum ll_shape
    {
        shape_singly,
        shape_doubly,
        shape_xor,
        shape_skip
    };

    static constexpr
    ll_shape m_pick_shape() noexcept
    {
        return is_xor_linked_node<Node>::value
                 ? shape_xor
             : is_doubly_linked_node<Node>::value
                 ? shape_doubly
             : is_skip_list_node<Node>::value
                 ? shape_skip
                 : shape_singly;
    }

    using ll_node_shape = std::integral_constant<ll_shape, m_pick_shape()>;

    // 2.8    Step helpers - singly
    //--------------------------------------------------------------------------
    void m_step_advance(
        std::false_type                                /*_reverse*/,
        std::integral_constant<ll_shape, shape_singly> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            node_pointer nxt = m_current->next;

            // circular detection: returning to origin signals end
            if ( (m_origin != nullptr) &&
                 (nxt      == m_origin) )
            {
                m_prev    = m_current;
                m_current = nullptr;
            }
            else
            {
                m_prev    = m_current;
                m_current = nxt;
            }
        }

        return;
    }

    // 2.9    Step helpers - doubly
    //--------------------------------------------------------------------------
    void m_step_advance(
        std::false_type                                /*_reverse*/,
        std::integral_constant<ll_shape, shape_doubly> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            node_pointer nxt = m_current->next;

            if ( (m_origin != nullptr) &&
                 (nxt      == m_origin) )
            {
                m_prev    = m_current;
                m_current = nullptr;
            }
            else
            {
                m_prev    = m_current;
                m_current = nxt;
            }
        }

        return;
    }

    void m_step_advance(
        std::true_type                                 /*_reverse*/,
        std::integral_constant<ll_shape, shape_doubly> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            node_pointer prv = m_current->prev;

            if ( (m_origin != nullptr) &&
                 (prv      == m_origin) )
            {
                m_prev    = m_current;
                m_current = nullptr;
            }
            else
            {
                m_prev    = m_current;
                m_current = prv;
            }
        }

        return;
    }

    // a retreat from the end (a null current) goes back to the node the
    // iterator last left, which the list's end() names as its m_prev
    void m_step_retreat(
        std::false_type                                /*_reverse*/,
        std::integral_constant<ll_shape, shape_doubly> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            m_current = m_current->prev;
        }
        else
        {
            m_current = m_prev;
        }

        return;
    }

    void m_step_retreat(
        std::true_type                                 /*_reverse*/,
        std::integral_constant<ll_shape, shape_doubly> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            m_current = m_current->next;
        }
        else
        {
            m_current = m_prev;
        }

        return;
    }

    // 2.10   Step helpers - xor-linked
    //--------------------------------------------------------------------------
    void m_step_advance(
        std::false_type                             /*_reverse*/,
        std::integral_constant<ll_shape, shape_xor> /*_shape*/
    ) noexcept
    {
        node_pointer nxt = internal::advance_xor(m_current,
                                                 m_prev);

        if ( (m_origin != nullptr) &&
             (nxt      == m_origin) )
        {
            m_prev    = m_current;
            m_current = nullptr;
        }
        else
        {
            m_prev    = m_current;
            m_current = nxt;
        }

        return;
    }

    void m_step_advance(
        std::true_type                              /*_reverse*/,
        std::integral_constant<ll_shape, shape_xor> /*_shape*/
    ) noexcept
    {
        // For reverse iteration on an XOR list m_prev is the node behind
        // m_current in the reverse direction (toward the tail), so the step
        // is the same computation as the forward one.
        node_pointer prv = internal::advance_xor(m_current,
                                                 m_prev);

        if ( (m_origin != nullptr) &&
             (prv      == m_origin) )
        {
            m_prev    = m_current;
            m_current = nullptr;
        }
        else
        {
            m_prev    = m_current;
            m_current = prv;
        }

        return;
    }

    // a retreat, in either direction, steps back onto m_prev, the node
    // behind; the node behind that is the one m_prev's link holds besides
    // the node being left. From the end (a null current) it steps back onto
    // the last node, which the list's end() names as its m_prev; in a ring
    // the node being left is then the origin, the first.
    void m_step_retreat(
        std::false_type                             /*_reverse*/,
        std::integral_constant<ll_shape, shape_xor> /*_shape*/
    ) noexcept
    {
        m_step_back_xor();

        return;
    }

    void m_step_retreat(
        std::true_type                              /*_reverse*/,
        std::integral_constant<ll_shape, shape_xor> /*_shape*/
    ) noexcept
    {
        m_step_back_xor();

        return;
    }

    void m_step_back_xor() noexcept
    {
        node_pointer back  = m_prev;
        node_pointer ahead = (m_current != nullptr) ? m_current : m_origin;

        m_prev    = internal::advance_xor(back,
                                          ahead);
        m_current = back;

        return;
    }

    // 2.11   Step helpers - skip list (forward at level 0)
    //--------------------------------------------------------------------------
    void m_step_advance(
        std::false_type                              /*_reverse*/,
        std::integral_constant<ll_shape, shape_skip> /*_shape*/
    ) noexcept
    {
        if (m_current != nullptr)
        {
            node_pointer nxt = m_current->forwards[0];

            if ( (m_origin != nullptr) &&
                 (nxt      == m_origin) )
            {
                m_prev    = m_current;
                m_current = nullptr;
            }
            else
            {
                m_prev    = m_current;
                m_current = nxt;
            }
        }

        return;
    }

    // 2.12   Unused-shape catch-alls
    //--------------------------------------------------------------------------
    // Keep tag dispatch closed for SFINAE.

    template<ll_shape S>
    void m_step_advance(
        std::true_type                      /*_reverse*/,
        std::integral_constant<ll_shape, S> /*_shape*/
    ) noexcept
    {
        // Reverse on a forward-only shape is a no-op at runtime; the
        // compile-time static_assert in operator-- guards against user-visible
        // misuse. Reaching here means the shape overload was not provided on
        // purpose.
        return;
    }

    // 2.13   State
    //--------------------------------------------------------------------------
    node_pointer m_current;   // node currently referenced by *this
    node_pointer m_prev;      // previous node (xor traversal / hint)
    node_pointer m_origin;    // origin node for circular end-detect
};


//==============================================================================
// 3.  CONVENIENCE ALIASES
//==============================================================================

// DConstLinkedListIterator
//   alias: const variant of DLinkedListIterator.
template<typename Node>
using DConstLinkedListIterator =
    DLinkedListIterator<Node, true, false>;

// DReverseLinkedListIterator
//   alias: reverse variant (only valid for doubly- or xor-linked nodes).
template<typename Node>
using DReverseLinkedListIterator =
    DLinkedListIterator<Node, false, true>;

// DConstReverseLinkedListIterator
//   alias: const + reverse variant.
template<typename Node>
using DConstReverseLinkedListIterator =
    DLinkedListIterator<Node, true, true>;


//==============================================================================
// 4.  RANGE ADAPTOR
//==============================================================================

// DLinkedListReverseView
//   class: lightweight view that flips the begin/end of a list-like container
// so that range-based-for traverses backward: its ends are the list's own
// rbegin() and rend(), which know a ring's end and a sentinel. Requires the
// wrapped container's node type to support backward traversal.
template<typename List>
class DLinkedListReverseView
{
public:
    using node_type      = typename List::node_type;
    using iterator       = decltype(std::declval<List&>().rbegin());
    using const_iterator = decltype(std::declval<const List&>().rbegin());

    explicit constexpr
    DLinkedListReverseView(
        List& _list
    ) noexcept
        : m_list(&_list)
    {}

    iterator begin() noexcept
    {
        return m_list->rbegin();
    }

    iterator end() noexcept
    {
        return m_list->rend();
    }

    const_iterator begin() const noexcept
    {
        return static_cast<const List*>(m_list)->rbegin();
    }

    const_iterator end() const noexcept
    {
        return static_cast<const List*>(m_list)->rend();
    }

private:
    List* m_list;
};

// reversed
//   factory: range adaptor producing a reverse view of _list. Compatible with
// range-based-for; requires _list to satisfy is_doubly_linked_list (or
// is_xor_linked_list).
template<typename List>
inline
DLinkedListReverseView<List>
reversed(
    List& _list
) noexcept
{
    return DLinkedListReverseView<List>(_list);
}


//==============================================================================
// 5.  FREE CONSTRUCTORS
//==============================================================================
//   Convenience helpers for callers wanting to construct an iterator
// without naming the full template parameters.

// make_linked_list_iterator
//   factory: deduces the node type and constructs a forward iterator.
template<typename Node>
inline
DLinkedListIterator<Node>
make_linked_list_iterator(
    Node* _start,
    Node* _prev   = nullptr,
    Node* _origin = nullptr
) noexcept
{
    return DLinkedListIterator<Node>(_start,
                                     _prev,
                                     _origin);
}

// make_const_linked_list_iterator
//   factory: deduces the node type and constructs a const forward iterator.
template<typename Node>
inline
DConstLinkedListIterator<Node>
make_const_linked_list_iterator(
    const Node* _start,
    const Node* _prev   = nullptr,
    const Node* _origin = nullptr
) noexcept
{
    return DConstLinkedListIterator<Node>(_start,
                                          _prev,
                                          _origin);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_LIST_LINKED_LIST_ITERATOR_HPP
