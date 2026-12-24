/*******************************************************************************
* djinterp [container]                                             nary_tree.hpp
*
* DNaryTree: an owning n-ary tree on five-link LCRS nodes.
*   A heap-allocated, owning n-ary tree using the LCRS (left-child /
* right-sibling) topology with auxiliary parent, last_child, and prev_sibling
* links. The five-pointer node layout enables O(1) append, prepend, detach,
* insert_after, and insert_before - the full set of operations advertised by the
* framework's `o1_*_nary_tree` concepts.
*   Inherits `DTreeContainer` for entry-point storage, size tracking, allocator
* management, and Rule-of-Five behavior, and `DOptionsContainerBase` for the
* framework's per-axis options surface. This file adds the n-ary topology,
* hierarchical access, addressing, filtering, transformation, and the standard
* subtree mutators.
*   What changed, and why. This file predates most of the container subframework
* it belongs to. Four things were wrong with it, and each is a real defect
* rather than a matter of taste:
*     1. It carried its own DNaryTreeNode. nary_tree_node.hpp defines that class
*        too, on top of DLinkedNode<T, 5>. Two definitions of one class template
*        is an ODR violation the moment both headers reach one translation unit.
*        Gone: the node now comes from nary_tree_node.hpp, which owns it.
*     2. It carried its own pre-order iterator, a byte-for-byte copy of the one
*        in nary_tree_iterator.hpp - and `iterator` aliased the copy, so the
*        header that exists to supply this container's iterators supplied it
*        none. Both copies dragged a std::vector stack along, which an LCRS node
*        needs not at all: the parent link is the unwind. Gone: the iterators
*        come from nary_tree_iterator.hpp, which owns them, and are now
*        O(1)-space, noexcept, allocation-free, and bidirectional - so this
*        container gains rbegin()/rend(), post-order, leaf order, and level
*        order for nothing.
*     3. depth(n) counted parent links, which is the level (lambda), not the
*        depth. The spec reserves depth for a node's height - measured downward,
*        to its deepest leaf. They are different numbers on the same node and
*        the tree had no way to ask for the second. level() and height() now
*        both exist; depth() is retained as a spelling of level().
*     4. It had no options surface, though container_options.hpp calls
*        DOptionsContainerBase "the canonical base mixin every container in the
*        framework inherits". It does now, and it declares its position on every
*        configurable axis.
*   The spec: what a tree's filter actually means. A hierarchical container is
* not a sequence, and the single most dangerous thing one can do to it is filter
* it as though it were.
*   Addressing. Every component of a tree has a unique path from the root, and
* the word of labels along that path is its address. A tree is addressable
* exactly when its labelling separates - the children of every node bear
* distinct labels - which is the multiplicity restriction mu_1 read
* sibling-wise. An LCRS node carries a payload, not a label, so a label is
* derived from the value (gamma = lab . val); see is_addressable().
*   Filtering. Removing a leaf disturbs nothing. Removing an interior node
* severs every descent through it, and the addresses of its whole subtree cease
* to resolve. So a selection preserves the survivors' addresses if and only if
* the retained set is prefix-closed (ancestor-closed) - and a predicate on
* values is not in general ancestor-closed. "Keep exactly the nodes that match"
* is therefore not a tree operation at all: it orphans whatever hung beneath a
* node it dropped. This container will not do it, and offers instead the two
* readings that are prefix-closed, plus the flat read that asks no structural
* question:
*     filter(pred)    const; returns a new tree holding the ancestor-closure of
*                     the matching set: a node is kept if it, or any descendant,
*                     matches. Prefix-closed by construction. `grep -r`
*                     semantics. This is the shape both has_native_filter
*                     (container_filter_traits) and has_filter_method
*                     (filter.hpp) probe for - a const member yielding a result
*                     - so it is what makes this container's filter strategy
*                     native rather than external.
*     prune(pred)     the same closure, applied in place.
*     erase_if(pred)  in place, the dual: a matching node is removed together
*                     with its subtree, since its children cannot outlive it.
*                     Also prefix-closed - the dual of prune, not its
*                     complement.
*     select(pred)    a flat gather of the matching nodes. Reads only; builds
*                     no tree; raises no structural question.
*   Transforming. A map keeps every position and so keeps every address - but
* only while the labels hold still. Where the label is derived from the value, a
* map that is not injective on labels can collide two siblings onto one label
* and break separation, costing the tree its addressability. That is not a new
* hazard: it is the loss of mu_1 the Transformability axis already records, seen
* in its structural consequence. transform_preserves_separation() decides it
* before the map is applied. transform() is likewise const and result-returning
* - the shape has_native_transform detects - and transform_in_place() is its
* destructive twin.
*   Sequence bridge. filter.hpp is a sequence library: its operations are
* std::function<vector<size_t>(const vector<T>&)>. A tree is not a sequence and
* does not satisfy is_filterable (it has no push_back and no insert, and should
* have neither - a tree has no "back"). values() / leaves() / nodes() flatten it
* so filter.hpp's chains may run over its elements; what comes back is a
* sequence, and the tree's shape is not recoverable from it. That is not a
* limitation of the bridge. It is what the spec says filtering a hierarchy
* costs.
*   Classification (the configurable axes of container_options.hpp):
*     lifetime      mutable_storage    (a const& gives the immutable view free)
*     ordering      ordered            (children keep insertion order)
*     bounds        unbounded          (max_size sourced from the allocator)
*     multiplicity  multi              (duplicate payloads allowed)
*     structure     hierarchical       (the headline axis; also the opt-in tag)
*     DStorageKind  dynamic_storage    (heap-allocated nodes)
*     thread_safety none               (unless LockPolicy says otherwise)
*     backing       fundamental        (not an overlay on another container)
*     iterability   iterable           (four orders, three bidirectional)
*   Template parameters:
*     ValueType         - user-facing element type
*     Allocator         - node allocator (default std::allocator<node_type>)
*     LockPolicy        - threading policy (default void = no locking)
*     OwnershipPolicy   - entry point ownership (default DUniqueOwningPolicy)
*     Options...        - the framework's per-axis options
*                         (container_options.hpp). A trailing pack, so every
*                         existing instantiation keeps compiling untouched; the
*                         three policy parameters stay positional because that
*                         is where DNodeContainer puts them.
*
* HOW TO USE
* ----------
*   Include it and build a DNaryTree<T> with append_child, prepend_child,
* insert_after and insert_before, walk it in pre-, post-, leaf or level order,
* and use filter, prune, erase_if, select and transform to reshape it.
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
* path:      /inc/djinterp/cpp/container/tree/nary/nary_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SIBLING RANGE VIEW
    ------------------
2.  N-ARY TREE
    ----------
    1.  Re-exported aliases
    2.  The STRUCTURE axis: the opt-in tag
    3.  The options surface (C++17 and later)
    4.  Iterators
    5.  Constructors - forward to base
    6.  Move semantics
    7.  Copy semantics - explicitly deleted
    8.  Destructor - sweeps the entire owned graph
    9.  Topology
    10. Measure: LEVEL is not DEPTH
    11. Addressability
    12. Iteration
    13. Capacity
    14. Mutation: root creation
    15. Mutation: child insertion (O(1) - axis-aligned)
    16. Mutation: sibling insertion (O(1) - axis-aligned)
    17. Mutation: structural moves
    18. Bulk operations
    19. Filterability
    20. Transformability
    21. Sequence bridge
    22. Node construction / destruction
    23. Link helpers (private; preserve all five LCRS pointers)
    24. Private: the prefix-closed selection helpers
3.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef DJINTERP_CONTAINER_TREE_NARY_TREE_HPP
#define DJINTERP_CONTAINER_TREE_NARY_TREE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule): node_container.hpp, whose DUniqueOwningPolicy holds the nodes,
// is empty below C++17. The owner's ruling: compile at every level first;
// port down only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <iterator>     // std::reverse_iterator, std::forward_iterator_tag
#include <memory>       // std::allocator, std::allocator_traits
#include <type_traits>  // std::enable_if, std::conditional, std::decay
#include <utility>      // std::forward, std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../djinterp.hpp"                      // framework root
#include "../../../meta/hierarchical.hpp"             // the structure_category
                                                      // opt-in tag
#include "../../../functional/functional_common.hpp"  // is_predicate
#include "../../container_options.hpp"                // DOptionsContainerBase,
                                                      // the axes
#include "../tree_container.hpp"                      // DTreeContainer
#include "./nary_tree_node.hpp"                       // THE node. No local
                                                      // copy.
#include "./nary_tree_iterator.hpp"                   // THE iterators. No local
                                                      // copy.


NS_DJINTERP


//==============================================================================
// 1.  SIBLING RANGE VIEW
//==============================================================================
//   children(node) returns one of these - a forward range over the LCRS sibling
// chain starting at node->first_child.  Holding the view by value is fine; it
// stores a single pointer.
//
//   THE SPEC.  This is the DESCENT RELATION |> itself, one level: the children
// of a node, in sibling order.  It is also the sibling enumeration a SCANNING
// resolution consumes - find_child() below is a scan of exactly this range.

NS_INTERNAL

    // DSiblingIterator
    //   class: forward iterator over the next_sibling chain beginning at a
    // given node. The end sentinel is the default-constructed iterator
    // (m_current == nullptr).
    template<typename NodeType>
    class DSiblingIterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = typename std::remove_const<
            NodeType>::type::value_type;
        using difference_type   = std::ptrdiff_t;
        using reference         = typename std::conditional<
            std::is_const<NodeType>::value,
            const value_type&,
            value_type&>::type;
        using pointer           = typename std::conditional<
            std::is_const<NodeType>::value,
            const value_type*,
            value_type*>::type;

        D_CONSTEXPR
        DSiblingIterator() noexcept
            : m_current(nullptr)
        {}

        D_CONSTEXPR explicit
        DSiblingIterator(
            NodeType* _start
        ) noexcept
            : m_current(_start)
        {}

        D_CONSTEXPR
        reference operator*() const noexcept
        {
            return m_current->data();
        }

        D_CONSTEXPR
        pointer operator->() const noexcept
        {
            return &m_current->data();
        }

        // node
        //   returns the underlying node pointer, useful for
        // structural operations on the visited child
        D_CONSTEXPR
        NodeType* node() const noexcept
        {
            return m_current;
        }

        D_CONSTEXPR
        DSiblingIterator& operator++() noexcept
        {
            m_current = m_current->next_sibling();

            return *this;
        }

        D_CONSTEXPR
        DSiblingIterator operator++(
            int
        ) noexcept
        {
            DSiblingIterator tmp;

            tmp       = *this;
            m_current = m_current->next_sibling();

            return tmp;
        }

        D_CONSTEXPR friend
        bool operator==(
            const DSiblingIterator& _a,
            const DSiblingIterator& _b
        ) noexcept
        {
            return (_a.m_current == _b.m_current);
        }

        D_CONSTEXPR friend
        bool operator!=(
            const DSiblingIterator& _a,
            const DSiblingIterator& _b
        ) noexcept
        {
            return !(_a == _b);
        }

    private:
        NodeType* m_current;
    };

NS_END  // internal

// DSiblingRange
//   class: lightweight forward range over an LCRS sibling chain. Holds a
// single node pointer and exposes begin/end/empty. Returned by
// DNaryTree::children(node).
template<typename NodeType>
class DSiblingRange
{
public:
    using node_type     = NodeType;
    using value_type    = typename std::remove_const<
        NodeType>::type::value_type;
    using iterator      = internal::DSiblingIterator<NodeType>;
    using const_iterator =
        internal::DSiblingIterator<const NodeType>;

    D_CONSTEXPR
    DSiblingRange() noexcept
        : m_first(nullptr)
    {}

    D_CONSTEXPR explicit
    DSiblingRange(
        NodeType* _first
    ) noexcept
        : m_first(_first)
    {}

    D_CONSTEXPR
    iterator begin() const noexcept
    {
        return iterator(m_first);
    }

    D_CONSTEXPR
    iterator end() const noexcept
    {
        return iterator();
    }

    D_CONSTEXPR
    const_iterator cbegin() const noexcept
    {
        return const_iterator(m_first);
    }

    D_CONSTEXPR
    const_iterator cend() const noexcept
    {
        return const_iterator();
    }

    D_CONSTEXPR
    bool empty() const noexcept
    {
        return (m_first == nullptr);
    }

private:
    NodeType* m_first;
};


//==============================================================================
// 2.  N-ARY TREE
//==============================================================================

// DNaryTree
//   class: heap-allocated, owning n-ary tree using the LCRS topology with
// auxiliary parent / last_child / prev_sibling links. Inherits DTreeContainer
// for entry-point storage, size tracking, allocator management, and
// Rule-of-Five behavior, and DOptionsContainerBase for the per-axis options
// surface; layers hierarchical access, addressing, iteration in four orders,
// O(1) subtree mutation, filtering, and transformation on top.
template<typename    ValueType,
         typename    Allocator       = std::allocator<DNaryTreeNode<ValueType>>,
         typename    LockPolicy      = void,
         typename    OwnershipPolicy = DUniqueOwningPolicy,
         typename... Options>
class DNaryTree
    : public DTreeContainer<ValueType,
                            DNaryTreeNode<ValueType>,
                            Allocator,
                            LockPolicy,
                            OwnershipPolicy>,
      public DOptionsContainerBase<Options...>
{
private:
    using base = DTreeContainer<ValueType,
                                DNaryTreeNode<ValueType>,
                                Allocator,
                                LockPolicy,
                                OwnershipPolicy>;

    using option_base = DOptionsContainerBase<Options...>;

    using alloc_traits = std::allocator_traits<Allocator>;

public:

    // 2.1    Re-exported aliases
    //--------------------------------------------------------------------------
    using typename base::value_type;
    using typename base::node_type;
    using typename base::allocator_type;
    using typename base::lock_policy;
    using typename base::ownership_policy;
    using typename base::size_type;
    using typename base::difference_type;
    using typename base::depth_type;
    using typename base::reference;
    using typename base::const_reference;
    using typename base::pointer;
    using typename base::const_pointer;

    // level_type
    //   the LEVEL (lambda) of a node: its distance from the root, which is the
    // length of its address. Named apart from depth_type because the spec's
    // DEPTH is a node's HEIGHT, and the two are different numbers. Both are
    // std::size_t; the distinction is in the name and in what it counts.
    using level_type = std::size_t;

    // 2.2    The STRUCTURE axis: the opt-in tag
    //--------------------------------------------------------------------------
    // structure_category
    //   the OPT-IN structure tag (structure/hierarchical.hpp) that
    // hierarchical_container_traits consults alongside its structural probes.
    // The node_type member is already the strong tell; this states the same
    // thing outright, so no heuristic has to infer it.
    using structure_category = DHierarchical;

    // 2.3    The options surface (C++17 and later)
    //--------------------------------------------------------------------------
    //   Each axis reads its configured position out of the option pack, falling
    // back to the tree's own natural value.  A user who passes an option this
    // container has no hook for is silently ignored, per container_options.hpp.

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    using typename option_base::options_type;

    static constexpr DContainerStructure axis_structure =
        DContainerStructure::hierarchical;   // not configurable: a tree nests

    static constexpr DContainerLifetime axis_lifetime =
        container_axis_value_v<options_type,
                               DContainerAxis::lifetime,
                               DContainerLifetime::mutable_storage>;

    static constexpr DContainerOrdering axis_ordering =
        container_axis_value_v<options_type,
                               DContainerAxis::ordering,
                               DContainerOrdering::ordered>;

    static constexpr DContainerBounds axis_bounds =
        container_axis_value_v<options_type,
                               DContainerAxis::bounds,
                               DContainerBounds::unbounded>;

    static constexpr DContainerMultiplicity axis_multiplicity =
        container_axis_value_v<options_type,
                               DContainerAxis::multiplicity,
                               DContainerMultiplicity::multi>;

    static constexpr DContainerStorageKind axis_storage_kind =
        container_axis_value_v<options_type,
                               DContainerAxis::storage_kind,
                               DContainerStorageKind::dynamic_storage>;

    static constexpr DContainerThreadSafety axis_thread_safety =
        container_axis_value_v<options_type,
                               DContainerAxis::thread_safety,
                               DContainerThreadSafety::none>;

    static constexpr DContainerBacking axis_backing =
        container_axis_value_v<options_type,
                               DContainerAxis::backing,
                               DContainerBacking::fundamental>;

    static constexpr DContainerIterability axis_iterability =
        container_axis_value_v<options_type,
                               DContainerAxis::iterability,
                               DContainerIterability::iterable>;

    // a tree cannot be configured flat. The structure axis is the one axis
    // this container does not merely default - it FIXES.
    static_assert(
        container_axis_value_v<options_type,
                               DContainerAxis::structure,
                               DContainerStructure::hierarchical>
            == DContainerStructure::hierarchical,
        "nary_tree is hierarchical by construction: "
        "container_opt_structure<flat> cannot be honoured.");

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // 2.4    Iterators
    //--------------------------------------------------------------------------
    //   All four orders, from nary_tree_iterator.hpp.  Pre-, post-, and leaf
    // order are BIDIRECTIONAL (the five-link node affords it), carry no
    // auxiliary storage, and step in noexcept.  Level order enumerates the
    // strata and is forward-only, because it is the one order that is not a
    // local walk of the descent relation and so must remember its frontier.

    using iterator       = DNaryTreeIterator<node_type, DPreOrderTag>;
    using const_iterator = DNaryTreeIterator<const node_type, DPreOrderTag>;

    using reverse_iterator       = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    using postorder_iterator =
        DNaryTreeIterator<node_type, DPostOrderTag>;
    using const_postorder_iterator =
        DNaryTreeIterator<const node_type, DPostOrderTag>;

    using leaf_iterator =
        DNaryTreeIterator<node_type, DLeafOrderTag>;
    using const_leaf_iterator =
        DNaryTreeIterator<const node_type, DLeafOrderTag>;

    using level_iterator =
        DNaryTreeIterator<node_type, DLevelOrderTag>;
    using const_level_iterator =
        DNaryTreeIterator<const node_type, DLevelOrderTag>;

    using cursor       = DNaryTreeCursor<node_type>;
    using const_cursor = DNaryTreeCursor<const node_type>;

    using sibling_range_type       = DSiblingRange<node_type>;
    using const_sibling_range_type = DSiblingRange<const node_type>;

    // 2.5    Constructors - forward to base
    //--------------------------------------------------------------------------
    using base::base;

    // 2.6    Move semantics
    //--------------------------------------------------------------------------
    //
    //   DNaryTree must declare its move operations EXPLICITLY.  The
    // user-declared destructor below suppresses implicit move generation per
    // the Rule of Five, and the default DUniqueOwningPolicy deletes the
    // implicit copy operations - leaving the type both non-copyable and
    // non-movable if no explicit move is provided.  That breaks every consumer
    // that returns a DNaryTree by value.
    //
    //   Move-from state: the source's entry pointer is released (transferred to
    // *this) and its size is reset to zero.  The source remains a valid empty
    // DNaryTree whose destructor's destroy_all() walks zero nodes - no
    // double-free, no undefined behaviour.  DOptionsContainerBase is
    // stateless, so it default-constructs and needs no naming here.

    DNaryTree(
        DNaryTree&& _other
    ) noexcept
        : base(static_cast<base&&>(_other))
    {}

    DNaryTree& operator=(
        DNaryTree&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            // tear down our own contents first; destroy_all is a no-op if we
            // were already empty.
            m_destroy_all();

            base::operator=(static_cast<base&&>(_other));
        }

        return *this;
    }

    // 2.7    Copy semantics - explicitly deleted
    //--------------------------------------------------------------------------
    //   With the default DUniqueOwningPolicy a tree OWNS the entire node
    // graph. A defaulted copy would duplicate the entry POINTER, not the graph,
    // and both trees' destructors would then sweep the same nodes: a double
    // free. Copying a tree requires a deep walk plus a per-node clone, which is
    // not the framework's intent; other policies (shared, non-owning) that may
    // legitimately want copyable trees should provide a policy-aware clone()
    // rather than reaching for operator=.
    DNaryTree(
        const DNaryTree&
    ) = delete;

    DNaryTree& operator=(
        const DNaryTree&
    ) = delete;

    // 2.8    Destructor - sweeps the entire owned graph
    //--------------------------------------------------------------------------
    ~DNaryTree()
    {
        m_destroy_all();
    }

    // 2.9    Topology
    //--------------------------------------------------------------------------
    // root
    //   inherited as base::root() - the entry node, or nullptr.
    using base::root;
    using base::has_root;

    // parent
    //   the parent of _node, or nullptr if _node is the root or null.
    D_CONSTEXPR
    node_type* parent(
        node_type* _node
    ) const noexcept
    {
        return ( (_node != nullptr) ? _node->parent() : nullptr );
    }

    D_CONSTEXPR
    const node_type* parent(
        const node_type* _node
    ) const noexcept
    {
        return ( (_node != nullptr) ? _node->parent() : nullptr );
    }

    // children
    //   a forward range over _node's direct children - the descent relation
    // |>, one level.  An empty range for a null or leaf node.
    D_CONSTEXPR
    sibling_range_type children(
        node_type* _node
    ) noexcept
    {
        return sibling_range_type(
            (_node != nullptr) ? _node->first_child() : nullptr);
    }

    D_CONSTEXPR
    const_sibling_range_type children(
        const node_type* _node
    ) const noexcept
    {
        return const_sibling_range_type(
            (_node != nullptr) ? _node->first_child() : nullptr);
    }

    // children
    //   no-arg overload: the children of the root.
    D_CONSTEXPR
    sibling_range_type children() noexcept
    {
        return children(base::entry_point());
    }

    D_CONSTEXPR
    const_sibling_range_type children() const noexcept
    {
        return const_sibling_range_type(
            (base::entry_point() != nullptr)
                ? base::entry_point()->first_child()
                : nullptr);
    }

    // 2.10   Measure: LEVEL is not DEPTH
    //--------------------------------------------------------------------------
    //   Two numbers, both natural, both wanted, and they are not the same:
    //
    //     level(n)   counts UPWARD, root to node.  It is the spec's lambda, the
    //                length of n's PATH, and the length of n's ADDRESS.
    //     height(n)  counts DOWNWARD, node to its deepest leaf.  It is the
    //                spec's DEPTH - the number the structure axis means when
    // it calls a container "depth >= 2".
    //
    //   They agree only at a root that is also a leaf.  For a node at level L
    // in a tree of height H, level(n) + height(n) <= H, with equality exactly
    // when n lies on a longest root-to-leaf descent.  This container used to
    // have only the first, and to call it depth.

    // level
    //   the LEVEL (lambda) of _node: the number of parent links from it to the
    // root, which is at level 0. O(level). This is the length of the node's
    // address; every iterator of nary_tree_iterator.hpp reports it for free.
    level_type level(
        const node_type* _node
    ) const noexcept
    {
        return nary_level(_node, root());
    }

    // height
    //   the HEIGHT of _node: the longest descent below it, counted in links. A
    // leaf has height 0. This is what the spec calls DEPTH. O(subtree).
    level_type height(
        const node_type* _node
    ) const noexcept
    {
        level_type       best  = 0;
        level_type       level = 0;
        const node_type* n     = _node;

        if (_node == nullptr)
        {
            return 0;
        }

        while (true)
        {
            if (n->first_child() != nullptr)
            {
                n = n->first_child();
                ++level;

                if (level > best)
                {
                    best = level;
                }

                continue;
            }

            // up past every last child, to a sibling not yet seen
            while ( (n != _node) &&
                    (n->next_sibling() == nullptr) )
            {
                n = n->parent();
                --level;
            }

            if (n == _node)
            {
                return best;
            }

            n = n->next_sibling();
        }
    }

    // height
    //   the height of the whole tree - the DEPTH of the container, in the
    // sense the structure axis means. An empty tree has height 0; so does a
    // lone root, and has_root() tells them apart.
    level_type height() const noexcept
    {
        return height(root());
    }

    // depth
    //   the retained spelling of level(). It counts parent links upward, which
    // is the LEVEL; the spec reserves depth for the height. Kept so existing
    // callers compile; prefer level().
    depth_type depth(
        const node_type* _node
    ) const noexcept
    {
        return static_cast<depth_type>(level(_node));
    }

    // 2.11   Addressability
    //--------------------------------------------------------------------------
    //   A tree's components are in bijection with the PATHS to them, and a path
    // is named by the word of LABELS along it - its ADDRESS.  The root
    // contributes NO label: addressing starts from it, it is not a step taken.
    // So |address(n)| == level(n), which is exactly what resolve() consumes.
    //
    //   An LCRS node carries a PAYLOAD, not a label, so a label must be DERIVED
    // from the value: gamma = lab . val.  The Labeller parameter is that lab,
    // and it defaults to DNaryIdentityLabel - the value IS its own label.
    //
    //   SEPARATION is the precondition of all of it.  Nothing below checks it
    // on the resolution path (that would cost O(k) per step for a property of
    // the TREE, not of the query); is_addressable() decides it once.

    // find_child
    //   the child of _node bearing _label, or nullptr. THE DESCENT STEP: one
    // step of resolution, and the whole of the scanning strategy. O(k) in the
    // branching factor.
    template<typename Label,
             typename Labeller = DNaryIdentityLabel>
    node_type* find_child(
        node_type*   _node,
        const Label& _label,
        Labeller     _labeller = Labeller()
    ) const
    {
        return nary_find_child(_node, _label, _labeller);
    }

    // resolve
    //   the node an ADDRESS names, or nullptr. Resolution is the descent step
    // FOLDED along the label word, descending one level per label from the
    // root.
    //
    //   PRECONDITION: separation. Where two siblings share a label, this lands
    // on whichever the sibling scan reaches first. is_addressable() decides.
    template<typename Iter,
             typename Labeller = DNaryIdentityLabel>
    node_type* resolve(
        Iter     _begin,
        Iter     _end,
        Labeller _labeller = Labeller()
    )
    {
        node_type* current = base::entry_point();

        for (Iter it = _begin; it != _end; ++it)
        {
            if (current == nullptr)
            {
                return nullptr;
            }

            current = nary_find_child(current, *it, _labeller);
        }

        return current;
    }

    // resolve (vector overload)
    //   resolves an address held in a vector of labels.
    template<typename Label,
             typename Labeller = DNaryIdentityLabel>
    node_type* resolve(
        const std::vector<Label>& _address,
        Labeller                  _labeller = Labeller()
    )
    {
        return resolve(_address.begin(), _address.end(), _labeller);
    }

    // path
    //   path(_node): the chain of components from the root down to _node,
    // ROOT-FIRST, _node last. It names level(_node) + 1 components - one more
    // than the address has labels, the extra one being the root. Empty when
    // _node is null or is not in this tree.
    std::vector<const node_type*> path(
        const node_type* _node
    ) const
    {
        std::vector<const node_type*> chain;
        const node_type*              n = _node;

        // climb to the root, then reverse
        while (n != nullptr)
        {
            chain.push_back(n);

            n = n->parent();
        }

        m_reverse_range(chain);

        return chain;
    }

    // address
    //   addr(_node): the word of LABELS along path(_node), root-first.
    //
    //   THE ROOT CONTRIBUTES NO LABEL, so the word has exactly level(_node)
    // entries - which is exactly what resolve() consumes. Given a separating
    // labelling,
    //
    //       resolve(address(n)) == n for every n in the tree,
    //
    // and that round trip is the contract this whole section is written to
    // keep.
    template<typename Labeller = DNaryIdentityLabel>
    auto address(
        const node_type* _node,
        Labeller         _labeller = Labeller()
    ) const -> std::vector<
                   typename std::decay<
                       decltype(_labeller(
                           std::declval<const value_type&>()))>::type>
    {
        using label_type = typename std::decay<
            decltype(_labeller(std::declval<const value_type&>()))>::type;

        std::vector<label_type> word;
        const node_type*        n    = _node;
        const node_type*        stop = root();

        // take a label at every step EXCEPT the root's
        while ( (n != nullptr) &&
                (n != stop) )
        {
            word.push_back(_labeller(n->data()));

            n = n->parent();
        }

        // the root was never met: _node is not in this tree, so it has no
        // address
        if (n == nullptr)
        {
            word.clear();

            return word;
        }

        m_reverse_range(word);

        return word;
    }

    // is_ancestor
    //   true if _ancestor is a STRICT ancestor of _descendant. By the spec
    // this is the PREFIX ORDER: addr(_ancestor) is a proper prefix of
    // addr(_descendant). Walking the chain decides it in O(level).
    bool is_ancestor(
        const node_type* _ancestor,
        const node_type* _descendant
    ) const noexcept
    {
        const node_type* n;

        if ( (_ancestor == nullptr)    ||
             (_descendant == nullptr)  ||
             (_ancestor == _descendant) )
        {
            return false;
        }

        n = _descendant->parent();

        while (n != nullptr)
        {
            if (n == _ancestor)
            {
                return true;
            }

            n = n->parent();
        }

        return false;
    }

    // lca
    //   the lowest common ancestor of _a and _b - which the spec reads as the
    // MEET of their addresses in the prefix order, the longest common prefix
    // of the two words. In a single-rooted tree the meet ALWAYS exists (at
    // worst it is the empty word, the root), so this cannot fail for two nodes
    // of one tree; it returns nullptr only for nodes of different trees.
    const node_type* lca(
        const node_type* _a,
        const node_type* _b
    ) const noexcept
    {
        level_type       la;
        level_type       lb;
        const node_type* ca;
        const node_type* cb;

        if ( (_a == nullptr) ||
             (_b == nullptr) )
        {
            return nullptr;
        }

        la = level(_a);
        lb = level(_b);
        ca = _a;
        cb = _b;

        // equalise levels: a common prefix is no longer than the shorter word
        while (la > lb)
        {
            ca = ca->parent();

            --la;
        }

        while (lb > la)
        {
            cb = cb->parent();

            --lb;
        }

        // climb in tandem until the two chains meet
        while (ca != cb)
        {
            if ( (ca == nullptr) ||
                 (cb == nullptr) )
            {
                return nullptr;
            }

            ca = ca->parent();
            cb = cb->parent();
        }

        return ca;
    }

    // is_separating
    //   true if the children of _node bear pairwise distinct labels - the
    // SEPARATION condition at one node. O(k^2) in the branching factor.
    template<typename Labeller = DNaryIdentityLabel>
    bool is_separating(
        const node_type* _node,
        Labeller         _labeller = Labeller()
    ) const
    {
        return nary_children_separating(_node, _labeller);
    }

    // is_addressable
    //   true if EVERY node of the tree separates its children - the condition
    // under which this tree is ADDRESSABLE, and under which
    // resolve(address(n)) == n holds for every n.
    //
    //   Separation is the multiplicity restriction mu_1 read sibling-wise. It
    // is NOT a property of the type - a DNaryTree labels by its PAYLOAD, so
    // it is a property of the VALUES currently in it, and a transformation can
    // destroy it (see transform_preserves_separation). Hence a runtime query,
    // not a trait. O(n * k^2).
    template<typename Labeller = DNaryIdentityLabel>
    bool is_addressable(
        Labeller _labeller = Labeller()
    ) const
    {
        const node_type* r = root();

        if (r == nullptr)
        {
            return true;
        }

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            if (!nary_children_separating(it.node(), _labeller))
            {
                return false;
            }
        }

        return true;
    }

    // 2.12   Iteration
    //--------------------------------------------------------------------------
    //   begin()/end() are PRE-ORDER, as before.  end() now carries the anchor,
    // which is what lets --end() land on the last node and so gives this
    // container rbegin()/rend() for the first time.  A default-constructed
    // iterator remains an end sentinel and compares equal to this one, so every
    // existing loop is untouched.

    D_CONSTEXPR
    iterator begin() noexcept
    {
        return iterator(base::entry_point());
    }

    D_CONSTEXPR
    iterator end() noexcept
    {
        return iterator(base::entry_point(), DNaryIteratorEndTag());
    }

    D_CONSTEXPR
    const_iterator begin() const noexcept
    {
        return const_iterator(base::entry_point());
    }

    D_CONSTEXPR
    const_iterator end() const noexcept
    {
        return const_iterator(base::entry_point(), DNaryIteratorEndTag());
    }

    D_CONSTEXPR
    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    D_CONSTEXPR
    const_iterator cend() const noexcept
    {
        return end();
    }

    // rbegin / rend
    //   reverse PRE-ORDER iteration. New: the pre-order iterator became
    // bidirectional when its stack went away and the five-link node's
    // last_child / prev_sibling were finally used.
    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    // postorder_begin / postorder_end
    //   the order a FOLD over the tree bottoms out in: a node's children are
    // complete before the node is reached. Bidirectional.
    postorder_iterator postorder_begin() noexcept
    {
        return postorder_iterator(base::entry_point());
    }

    postorder_iterator postorder_end() noexcept
    {
        return postorder_iterator(base::entry_point(),
                                  DNaryIteratorEndTag());
    }

    const_postorder_iterator postorder_begin() const noexcept
    {
        return const_postorder_iterator(base::entry_point());
    }

    const_postorder_iterator postorder_end() const noexcept
    {
        return const_postorder_iterator(base::entry_point(),
                                        DNaryIteratorEndTag());
    }

    // leaf_begin / leaf_end
    //   the FRONTIER: the tree's leaves, in document order. These are its
    // ELEMENTS in the sense of the spec - the node summand skipped.
    // Bidirectional.
    leaf_iterator leaf_begin() noexcept
    {
        return leaf_iterator(base::entry_point());
    }

    leaf_iterator leaf_end() noexcept
    {
        return leaf_iterator(base::entry_point(), DNaryIteratorEndTag());
    }

    const_leaf_iterator leaf_begin() const noexcept
    {
        return const_leaf_iterator(base::entry_point());
    }

    const_leaf_iterator leaf_end() const noexcept
    {
        return const_leaf_iterator(base::entry_point(),
                                   DNaryIteratorEndTag());
    }

    // level_begin / level_end
    //   breadth-first: the level strata L_0, L_1, ... in order. Forward only,
    // and the only order that allocates - it is not a local walk of the
    // descent relation, so it must remember its frontier. Each iterator
    // reports the stratum it is on through level().
    level_iterator level_begin() noexcept
    {
        return level_iterator(base::entry_point());
    }

    level_iterator level_end() noexcept
    {
        return level_iterator();
    }

    const_level_iterator level_begin() const noexcept
    {
        return const_level_iterator(base::entry_point());
    }

    const_level_iterator level_end() const noexcept
    {
        return const_level_iterator();
    }

    // root_cursor
    //   an imperative navigator anchored at the root.
    cursor root_cursor() noexcept
    {
        return cursor(base::entry_point());
    }

    const_cursor root_cursor() const noexcept
    {
        return const_cursor(base::entry_point());
    }

    // 2.13   Capacity
    //--------------------------------------------------------------------------
    using base::empty;
    using base::size;
    using base::max_size;

    // 2.14   Mutation: root creation
    //--------------------------------------------------------------------------
    // emplace_root
    //   constructs a root node from _args and installs it. Any prior tree is
    // discarded via clear(). Returns the new root pointer. The size counter is
    // reset to 1.
    template<typename... Args>
    node_type* emplace_root(
        Args&&... _args
    )
    {
        // made before the tree is cleared: _args may be part of it
        node_type* const n = m_make_node(std::forward<Args>(_args)...);

        clear();

        // a std::shared_ptr ends only what it is told to, so it is told of the
        // whole subtree
        if constexpr (std::is_same<OwnershipPolicy,
                                   DSharedOwningPolicy>::value)
        {
            base::entry_storage_ref().reset(
                n, DSubtreeDeleter{ base::get_allocator() });
        }
        else
        {
            base::set_entry(n);
        }

        base::set_size(1);

        return n;
    }

    // 2.15   Mutation: child insertion (O(1) - axis-aligned)
    //--------------------------------------------------------------------------
    // append_child
    //   constructs a new node from _args and links it as _parent's last child.
    // O(1). Returns the new node.
    template<typename... Args>
    node_type* append_child(
        node_type* _parent,
        Args&&...  _args
    )
    {
        node_type* n;

        n = m_make_node(std::forward<Args>(_args)...);
        m_link_as_last_child(_parent, n);
        base::increment_size();

        return n;
    }

    // prepend_child
    //   constructs a new node from _args and links it as _parent's first
    // child. O(1). Returns the new node.
    template<typename... Args>
    node_type* prepend_child(
        node_type* _parent,
        Args&&...  _args
    )
    {
        node_type* n;

        n = m_make_node(std::forward<Args>(_args)...);
        m_link_as_first_child(_parent, n);
        base::increment_size();

        return n;
    }

    // 2.16   Mutation: sibling insertion (O(1) - axis-aligned)
    //--------------------------------------------------------------------------
    // insert_after
    //   constructs a new node from _args and links it as _sibling's immediate
    // next sibling. _sibling must not be the root. O(1). Returns the new node.
    template<typename... Args>
    node_type* insert_after(
        node_type* _sibling,
        Args&&...  _args
    )
    {
        node_type* n;

        n = m_make_node(std::forward<Args>(_args)...);
        m_link_as_next_sibling(_sibling, n);
        base::increment_size();

        return n;
    }

    // insert_before
    //   constructs a new node from _args and links it as _sibling's immediate
    // previous sibling. _sibling must not be the root. O(1). Returns the new
    // node.
    template<typename... Args>
    node_type* insert_before(
        node_type* _sibling,
        Args&&...  _args
    )
    {
        node_type* n;

        n = m_make_node(std::forward<Args>(_args)...);
        m_link_as_prev_sibling(_sibling, n);
        base::increment_size();

        return n;
    }

    // 2.17   Mutation: structural moves
    //--------------------------------------------------------------------------
    // detach
    //   unlinks _node from its parent and siblings, leaving its own subtree
    // intact. Caller takes ownership of the returned pointer. The unlinking is
    // O(1); counting what left is O(subtree). Detaching the root yields the
    // entry pointer and resets the tree to empty, but for a shared tree, whose
    // root its other owners hold: that gives null, and nothing changes.
    node_type* detach(
        node_type* _node
    )
    {
        if (_node == nullptr)
        {
            return nullptr;
        }

        // Special case: detaching the root collapses the tree. release_entry
        // zeros the size counter where it gives the root up.
        if (_node == base::entry_point())
        {
            return base::release_entry();
        }

        m_unlink_node(_node);
        base::set_size(base::size() - m_subtree_size(_node));

        return _node;
    }

    // remove_subtree
    //   detaches _node and destroys it together with all of its descendants.
    // Of the root, it is clear().
    void remove_subtree(
        node_type* _node
    )
    {
        if (_node == nullptr)
        {
            return;
        }

        if (_node == base::entry_point())
        {
            clear();

            return;
        }

        m_destroy_subtree(base::get_allocator(), detach(_node));

        return;
    }

    // move_subtree
    //   re-parents _node onto _new_parent as the new last child. Validates
    // against cycles (re-parenting onto self or any descendant). O(depth) for
    // the cycle check, O(1) for the relink.
    bool move_subtree(
        node_type* _node,
        node_type* _new_parent
    )
    {
        const node_type* p;

        if ( (_node       == nullptr)     ||
                (_new_parent == nullptr)  ||
                (_node       == _new_parent) )
        {
            return false;
        }

        // refuse if _new_parent lies in the moving subtree
        p = _new_parent;

        while (p != nullptr)
        {
            if (p == _node)
            {
                return false;
            }

            p = p->parent();
        }

        // root moves are not supported through this path
        if (_node == base::entry_point())
        {
            return false;
        }

        m_unlink_node(_node);
        m_link_as_last_child(_new_parent, _node);

        return true;
    }

    // 2.18   Bulk operations
    //--------------------------------------------------------------------------
    // clear
    //   destroys every node in the tree and resets the entry and size to
    // empty. Always safe; no-op on an empty tree.
    void clear() noexcept
    {
        m_destroy_all();

        return;
    }

    // 2.19   Filterability
    //--------------------------------------------------------------------------
    //   READ THIS BEFORE USING IT.  A tree is not a sequence, and "keep exactly
    // the nodes that match" is not an operation on one.  Removing a LEAF
    // disturbs nothing; removing an INTERIOR node severs every descent through
    // it, and the addresses of its whole subtree cease to resolve.  A selection
    // preserves the survivors' addresses IF AND ONLY IF the retained set is
    // PREFIX-CLOSED (ancestor-closed), and a predicate on VALUES is not in
    // general ancestor-closed.
    //
    //   So the naive reading is not offered.  These are:
    //
    //     filter(p)    const.  Returns a NEW TREE holding the ANCESTOR-CLOSURE
    //                  of the matching set: a node is kept if it, OR ANY
    //                  DESCENDANT, matches.  Prefix-closed by construction, so
    //                  every survivor keeps its address.  `grep -r` semantics.
    //     prune(p)     the same closure, applied IN PLACE.  Returns the count
    //                  removed.
    //     erase_if(p)  in place, the DUAL: a matching node is removed TOGETHER
    //                  WITH ITS SUBTREE, since its children cannot outlive it.
    //                  Also prefix-closed.
    //     select(p)    read only: gather the matching nodes.  No tree is built,
    //                  so no structural question arises.
    //
    //   prune and erase_if are DUALS, not complements: prune(p) keeps what p
    // reaches from BELOW, erase_if(p) drops what p reaches from ABOVE.  All
    // three mutating readings are total and all three preserve addressability.
    // Nothing else does.
    //
    //   WHY filter() IS THE CONST ONE.  The framework's native_filter_helper
    // (container_filter_traits.hpp) and filter.hpp's has_filter_method BOTH
    // probe for `declval<const T&>().filter(bool(*)(const value_type&))` - a
    // CONST member producing a RESULT.  That is the "read plus build" reading
    // of the Filterability axis, and satisfying it is what makes this
    // container's filter strategy NATIVE rather than external.  The in-place
    // readings are named apart precisely so the word `filter` can mean what the
    // axis says it means.

    // filter
    //   const: a NEW TREE holding the ANCESTOR-CLOSURE of {n : _pred(n)} - a
    // node is kept if it, or any node beneath it, matches. This tree is not
    // touched.
    //
    //   PREFIX-CLOSED, and therefore ADDRESSABILITY-PRESERVING: if a node is
    // kept, so is every one of its ancestors - an ancestor of a match is
    // itself an ancestor of a match - so every survivor's path is intact in
    // the result and its address still resolves there. That is precisely the
    // condition the spec puts on filtering a hierarchy, and it is why this,
    // and not the naive reading, is what filter MEANS here.
    //
    //   When nothing matches, the closure is empty and the result is an empty
    // tree. This is the primitive has_native_filter detects.
    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    DNaryTree filter(
        Pred _pred
    ) const
    {
        DNaryTree        out;
        const node_type* r = root();

        if (r == nullptr)
        {
            return out;
        }

        m_clone_closure(r, out, _pred);

        return out;
    }

    // prune
    //   the same ANCESTOR-CLOSURE, applied IN PLACE. Returns the number of
    // nodes removed. The destructive twin of filter(), for when the tree is
    // large and a copy is not wanted.
    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    size_type prune(
        Pred _pred
    )
    {
        size_type  before = base::size();
        node_type* r      = base::entry_point();

        if (r == nullptr)
        {
            return 0;
        }

        // the root survives only if something in the tree matched
        m_prune_below(r, _pred);

        // nothing beneath the root matched, and nor does it
        if ( (r->first_child() == nullptr) &&
             (!_pred(static_cast<const value_type&>(r->data()))) )
        {
            clear();

            return before;
        }

        return (before - base::size());
    }

    // erase_if
    //   removes every node satisfying _pred TOGETHER WITH ITS SUBTREE. Returns
    // the number of nodes removed.
    //
    //   The subtree goes too because it must: a child cannot outlive the
    // parent that addresses it. The retained set is {m : no ancestor-or-self
    // of m matches}, which is PREFIX-CLOSED - if m is kept then so is its
    // parent, whose ancestors-or-self are a subset of m's - so this too
    // preserves the survivors' addresses. It is the DUAL of prune, not its
    // complement.
    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    size_type erase_if(
        Pred _pred
    )
    {
        size_type  before = base::size();
        node_type* r      = base::entry_point();

        if (r == nullptr)
        {
            return 0;
        }

        // a matching root takes the whole tree with it
        if (_pred(static_cast<const value_type&>(r->data())))
        {
            clear();

            return before;
        }

        m_erase_below_if(r, _pred);

        return (before - base::size());
    }

    // select
    //   the nodes whose value satisfies _pred, in pre-order. A read: the tree
    // is not modified and no addresses move. This is the container in its
    // is_filter_source reading - supplying elements to a selection without
    // building one.
    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    std::vector<node_type*> select(
        Pred _pred
    )
    {
        std::vector<node_type*> out;
        node_type*              r = base::entry_point();

        if (r == nullptr)
        {
            return out;
        }

        for (iterator it(r), e(r, DNaryIteratorEndTag()); it != e; ++it)
        {
            if (_pred(static_cast<const value_type&>(*it)))
            {
                out.push_back(it.node());
            }
        }

        return out;
    }

    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    std::vector<const node_type*> select(
        Pred _pred
    ) const
    {
        std::vector<const node_type*> out;
        const node_type*              r = root();

        if (r == nullptr)
        {
            return out;
        }

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            if (_pred(*it))
            {
                out.push_back(it.node());
            }
        }

        return out;
    }

    // count_if
    //   how many nodes satisfy _pred. A read.
    template<typename Pred,
             typename std::enable_if<
                 is_predicate<Pred, const ValueType&>::value,
                 int>::type = 0>
    size_type count_if(
        Pred _pred
    ) const
    {
        size_type        n = 0;
        const node_type* r = root();

        if (r == nullptr)
        {
            return 0;
        }

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            if (_pred(*it))
            {
                ++n;
            }
        }

        return n;
    }

    // 2.20   Transformability
    //--------------------------------------------------------------------------
    // transform
    //   const: a NEW TREE of the SAME SHAPE, every value rewritten to _fn(v).
    // Every position is kept and every arrangement with it, so every PATH -
    // and hence every ADDRESS - carries over intact.
    //
    //   WITH ONE EXCEPTION, and it is the spec's. Where the label is DERIVED
    // from the value (gamma = lab . val), an _fn that is not injective ON
    // LABELS can collide two siblings onto one label and BREAK SEPARATION -
    // and a tree that does not separate is not addressable, whatever its shape.
    // This is not a new hazard: it is the loss of mu_1 that the
    // Transformability axis already records, seen here in its structural
    // consequence. Ask transform_preserves_separation() BEFORE applying _fn,
    // not after.
    //
    //   Const and result-returning for the same reason filter() is: this is
    // the shape has_native_transform detects.
    template<typename Fn,
             typename std::enable_if<
                 is_callable<Fn, const ValueType&>::value,
                 int>::type = 0>
    DNaryTree transform(
        Fn _fn
    ) const
    {
        DNaryTree        out;
        const node_type* r = root();

        if (r == nullptr)
        {
            return out;
        }

        node_type* nr = out.emplace_root(_fn(r->data()));

        m_clone_mapped(r, out, nr, _fn);

        return out;
    }

    // transform_in_place
    //   rewrites every value where it stands, v <- _fn(v). Same guarantee and
    // same caveat as transform(), without the copy.
    template<typename Fn,
             typename std::enable_if<
                 is_callable<Fn, const ValueType&>::value,
                 int>::type = 0>
    void transform_in_place(
        Fn _fn
    )
    {
        node_type* r = base::entry_point();

        if (r == nullptr)
        {
            return;
        }

        for (iterator it(r), e(r, DNaryIteratorEndTag()); it != e; ++it)
        {
            *it = _fn(static_cast<const value_type&>(*it));
        }

        return;
    }

    // transform_preserves_separation
    //   true if applying _fn would leave every node's children bearing
    // distinct labels - that is, if the map would NOT cost this tree its
    // addressability.
    //
    //   The executable form of the spec's warning. Selection preserves mu_1
    // and so preserves separation; a map MAY break mu_1, and where the label
    // is value-derived that break IS a break of addressability. Checked
    // WITHOUT mutating anything, so a caller may decide before committing. O(n
    // * k^2).
    template<typename Fn,
             typename Labeller = DNaryIdentityLabel>
    bool transform_preserves_separation(
        Fn       _fn,
        Labeller _labeller = Labeller()
    ) const
    {
        const node_type* r = root();

        if (r == nullptr)
        {
            return true;
        }

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            const node_type* outer = it.node()->first_child();

            // would the children of this node still separate?
            while (outer != nullptr)
            {
                const node_type* inner = outer->next_sibling();

                while (inner != nullptr)
                {
                    if (_labeller(_fn(outer->data())) ==
                        _labeller(_fn(inner->data())))
                    {
                        return false;
                    }

                    inner = inner->next_sibling();
                }

                outer = outer->next_sibling();
            }
        }

        return true;
    }

    // 2.21   Sequence bridge
    //--------------------------------------------------------------------------
    //   filter.hpp is a SEQUENCE library: its operations are
    // std::function<vector<size_t>(const vector<T>&)>, and its is_filterable -
    // like the framework's is_container_filterable - wants push_back or
    // insert. This container has neither and should have neither: a tree has no
    // "back" to push onto, and WHERE a new node goes is a structural decision,
    // not an appending one.  It is therefore a filter SOURCE (is_filter_source)
    // and INPUT-ONLY (is_filter_input_only) by those traits, which is exactly
    // right - and it is separately NATIVE (has_native_filter), because
    // filter() above gives it a selection primitive of its own.
    //
    //   These flatten it so filter.hpp's chains and builders may run over its
    // ELEMENTS.  What comes back is a SEQUENCE: the tree's shape is not
    // recoverable from it, and a filtered sequence cannot be poured back in.
    // That is not a shortcoming of the bridge - it is what the spec says
    // filtering a hierarchy costs, and the tree-shaped alternatives are
    // filter() / prune() / erase_if() above.

    // values
    //   every value in the tree, in pre-order (document order).
    std::vector<value_type> values() const
    {
        std::vector<value_type> out;
        const node_type*        r = root();

        if (r == nullptr)
        {
            return out;
        }

        out.reserve(base::size());

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            out.push_back(*it);
        }

        return out;
    }

    // leaves
    //   the FRONTIER: the values at the tree's leaves, in document order.
    // These are its ELEMENTS in the sense of the spec - the node summand
    // skipped.
    std::vector<value_type> leaves() const
    {
        std::vector<value_type> out;
        const node_type*        r = root();

        if (r == nullptr)
        {
            return out;
        }

        for (const_leaf_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            out.push_back(*it);
        }

        return out;
    }

    // nodes
    //   every node handle, in pre-order. For callers that need the STRUCTURE
    // alongside the values - a level, an address, a parent - which a flat
    // vector of values throws away.
    std::vector<node_type*> nodes()
    {
        std::vector<node_type*> out;
        node_type*              r = base::entry_point();

        if (r == nullptr)
        {
            return out;
        }

        out.reserve(base::size());

        for (iterator it(r), e(r, DNaryIteratorEndTag()); it != e; ++it)
        {
            out.push_back(it.node());
        }

        return out;
    }

    std::vector<const node_type*> nodes() const
    {
        std::vector<const node_type*> out;
        const node_type*              r = root();

        if (r == nullptr)
        {
            return out;
        }

        out.reserve(base::size());

        for (const_iterator it(r), e(r, DNaryIteratorEndTag());
             it != e;
             ++it)
        {
            out.push_back(it.node());
        }

        return out;
    }

private:

    // 2.22   Node construction / destruction
    //--------------------------------------------------------------------------
    template<typename... Args>
    node_type* m_make_node(
        Args&&... _args
    )
    {
        allocator_type a = base::get_allocator();
        DHeld          held{ a, alloc_traits::allocate(a, 1), true };

        alloc_traits::construct(a,
                                held.m_node,
                                std::forward<Args>(_args)...);
        held.m_owned = false;

        return held.m_node;
    }

    static
    void m_destroy_node(
        allocator_type& _allocator,
        node_type*      _node
    ) noexcept
    {
        alloc_traits::destroy(_allocator, _node);
        alloc_traits::deallocate(_allocator, _node, 1);

        return;
    }

    // DHeld
    //   struct: gives an allocation back unless a node was made in it.
    struct DHeld
    {
        allocator_type& m_from;
        node_type*      m_node;
        bool            m_owned;

        ~DHeld()
        {
            if (m_owned)
            {
                alloc_traits::deallocate(m_from, m_node, 1);
            }
        }
    };

    // DSubtreeDeleter
    //   struct: what a shared root is given up to: the node and all beneath it.
    struct DSubtreeDeleter
    {
        allocator_type m_allocator;

        void operator()(
            node_type* _node
        ) const noexcept
        {
            m_destroy_subtree(m_allocator, _node);

            return;
        }
    };

    // destroy_subtree
    //   destroys _node, which has no parent, and all its descendants: down to
    // a leaf, then across or up, with the tree's own links to find the way. So
    // it needs no memory, which a noexcept function could not be refused, and
    // no more stack for a deep tree than for a flat one.
    static
    void m_destroy_subtree(
        allocator_type _allocator,
        node_type*     _node
    ) noexcept
    {
        node_type* n = _node;

        while (n != nullptr)
        {
            node_type* next;

            // the first leaf below
            while (n->first_child() != nullptr)
            {
                n = n->first_child();
            }

            if (n == _node)
            {
                next = nullptr;
            }
            else if (n->next_sibling() != nullptr)
            {
                next = n->next_sibling();
            }
            else
            {
                // the last child: its parent is a leaf now
                next = n->parent();
                next->m_first_child_slot() = nullptr;
            }

            m_destroy_node(_allocator, n);
            n = next;
        }

        return;
    }

    // destroy_all
    //   destroys every node this tree owns, and forgets the rest:
    //     - DUniqueOwningPolicy: takes the root from the std::unique_ptr,
    //       which would end it alone, and ends the subtree;
    //     - DSharedOwningPolicy: lets go of the root; the last to do so ends
    //       the subtree (DSubtreeDeleter);
    //     - DNonOwningPolicy: the nodes are the caller's to end.
    void m_destroy_all() noexcept
    {
        node_type* r;

        if constexpr (
            std::is_same<OwnershipPolicy,
                            DUniqueOwningPolicy>::value)
        {
            r = base::entry_point();

            if (r != nullptr)
            {
                base::release_entry();
                m_destroy_subtree(base::get_allocator(), r);
            }

            base::set_size(0);
        }
        else
        {
            base::clear();
        }

        return;
    }

    // 2.23   Link helpers (private; preserve all five LCRS pointers)
    //--------------------------------------------------------------------------
    static
    void m_link_as_first_child(
        node_type* _parent,
        node_type* _child
    ) noexcept
    {
        node_type* old_first;

        old_first = _parent->m_first_child_slot();

        _child->m_parent_slot()       = _parent;
        _child->m_prev_sibling_slot() = nullptr;
        _child->m_next_sibling_slot() = old_first;

        if (old_first != nullptr)
        {
            old_first->m_prev_sibling_slot() = _child;
        }
        else
        {
            _parent->m_last_child_slot() = _child;
        }

        _parent->m_first_child_slot() = _child;

        return;
    }

    static
    void m_link_as_last_child(
        node_type* _parent,
        node_type* _child
    ) noexcept
    {
        node_type* old_last;

        old_last = _parent->m_last_child_slot();

        _child->m_parent_slot()       = _parent;
        _child->m_prev_sibling_slot() = old_last;
        _child->m_next_sibling_slot() = nullptr;

        if (old_last != nullptr)
        {
            old_last->m_next_sibling_slot() = _child;
        }
        else
        {
            _parent->m_first_child_slot() = _child;
        }

        _parent->m_last_child_slot() = _child;

        return;
    }

    static
    void m_link_as_next_sibling(
        node_type* _anchor,
        node_type* _new_node
    ) noexcept
    {
        node_type* old_next;
        node_type* p;

        old_next = _anchor->m_next_sibling_slot();
        p        = _anchor->m_parent_slot();

        _new_node->m_parent_slot()       = p;
        _new_node->m_prev_sibling_slot() = _anchor;
        _new_node->m_next_sibling_slot() = old_next;

        _anchor->m_next_sibling_slot() = _new_node;

        if (old_next != nullptr)
        {
            old_next->m_prev_sibling_slot() = _new_node;
        }
        else if (p != nullptr)
        {
            p->m_last_child_slot() = _new_node;
        }

        return;
    }

    static
    void m_link_as_prev_sibling(
        node_type* _anchor,
        node_type* _new_node
    ) noexcept
    {
        node_type* old_prev;
        node_type* p;

        old_prev = _anchor->m_prev_sibling_slot();
        p        = _anchor->m_parent_slot();

        _new_node->m_parent_slot()       = p;
        _new_node->m_prev_sibling_slot() = old_prev;
        _new_node->m_next_sibling_slot() = _anchor;

        _anchor->m_prev_sibling_slot() = _new_node;

        if (old_prev != nullptr)
        {
            old_prev->m_next_sibling_slot() = _new_node;
        }
        else if (p != nullptr)
        {
            p->m_first_child_slot() = _new_node;
        }

        return;
    }

    // unlink_node
    //   removes _node from its current parent / sibling links, leaving its own
    // subtree intact. All four affected pointers (parent's first/last and the
    // two siblings' next/prev) are repaired. O(1).
    static
    void m_unlink_node(
        node_type* _node
    ) noexcept
    {
        node_type* p;
        node_type* prev;
        node_type* next;

        p    = _node->m_parent_slot();
        prev = _node->m_prev_sibling_slot();
        next = _node->m_next_sibling_slot();

        if (prev != nullptr)
        {
            prev->m_next_sibling_slot() = next;
        }
        else if (p != nullptr)
        {
            p->m_first_child_slot() = next;
        }

        if (next != nullptr)
        {
            next->m_prev_sibling_slot() = prev;
        }
        else if (p != nullptr)
        {
            p->m_last_child_slot() = prev;
        }

        _node->m_parent_slot()       = nullptr;
        _node->m_prev_sibling_slot() = nullptr;
        _node->m_next_sibling_slot() = nullptr;

        return;
    }

    // subtree_size
    //   counts the number of nodes in _node's subtree (inclusive).
    // O(subtree_size). Used by detach() to keep the tree's size counter
    // consistent.
    static
    size_type m_subtree_size(
        const node_type* _node
    ) noexcept
    {
        size_type count = 0;

        for (const node_type* n = _node;
             n != nullptr;
             n = m_next_below(n, _node))
        {
            ++count;
        }

        return count;
    }

    // next_past
    //   the node a pre-order walk of _top's subtree comes to after _node's own
    // subtree, or null at the end.
    template<typename Node>
    static
    Node* m_next_past(
        Node*            _node,
        const node_type* _top
    ) noexcept
    {
        while ( (_node != _top) &&
                (_node->next_sibling() == nullptr) )
        {
            _node = _node->parent();
        }

        return (_node == _top) ? nullptr : _node->next_sibling();
    }

    // next_below
    //   the node a pre-order walk of _top's subtree comes to after _node, or
    // null at the end.
    template<typename Node>
    static
    Node* m_next_below(
        Node*            _node,
        const node_type* _top
    ) noexcept
    {
        return (_node->first_child() != nullptr) ?
               _node->first_child() : m_next_past(_node, _top);
    }

    // 2.24   Private: the prefix-closed selection helpers
    //--------------------------------------------------------------------------
    //   None recurses, so a tree as deep as it is large, a list in effect, is
    // filtered and mapped with no more stack than any other.
    // clone_closure
    //   clones into _out, which is empty, the ANCESTOR-CLOSURE of
    // {n : _pred(n)} taken over _top's subtree.
    //
    //   A node is cloned FIRST and un-cloned if it turns out to have earned no
    // place: whether a node survives is a question about its DESCENDANTS, so
    // it cannot be answered before they are walked, and cloning eagerly lets
    // that one walk do both jobs. The undo is O(1) - if nothing beneath a node
    // matched then every child clone was already removed, so the clone is a
    // leaf by the time the walk leaves it. Total cost stays O(n).
    template<typename Pred>
    void m_clone_closure(
        const node_type* _top,
        DNaryTree&       _out,
        Pred&            _pred
    ) const
    {
        const node_type* from = _top;
        node_type*       to   = _out.emplace_root(_top->data());

        while (true)
        {
            if (from->first_child() != nullptr)
            {
                from = from->first_child();
                to   = _out.append_child(to, from->data());

                continue;
            }

            // leave this node, and each above it that it is the last child of
            while (true)
            {
                node_type* const above = to->parent();

                // nothing at or beneath it matched: it has no place
                if ( (to->first_child() == nullptr) &&
                     (!_pred(from->data())) )
                {
                    _out.remove_subtree(to);
                }

                if (from == _top)
                {
                    return;
                }

                if (from->next_sibling() != nullptr)
                {
                    from = from->next_sibling();
                    to   = _out.append_child(above, from->data());

                    break;
                }

                from = from->parent();
                to   = above;
            }
        }
    }

    // clone_mapped
    //   clones _src's descendants into _out under _dst, mapping every value
    // through _fn and preserving sibling order - so the result has the SAME
    // SHAPE, and every address carries over.
    template<typename Fn>
    void m_clone_mapped(
        const node_type* _src,
        DNaryTree&       _out,
        node_type*       _dst,
        Fn&              _fn
    ) const
    {
        const node_type* from = _src;
        node_type*       to   = _dst;

        while (true)
        {
            if (from->first_child() != nullptr)
            {
                from = from->first_child();
                to   = _out.append_child(to, _fn(from->data()));

                continue;
            }

            while ( (from != _src) &&
                    (from->next_sibling() == nullptr) )
            {
                from = from->parent();
                to   = to->parent();
            }

            if (from == _src)
            {
                return;
            }

            from = from->next_sibling();
            to   = _out.append_child(to->parent(), _fn(from->data()));
        }
    }

    // prune_below
    //   destroys every subtree beneath _top that contains no match. The
    // in-place counterpart of clone_closure.
    //
    //   The walk is post-order by necessity: whether a node survives is a
    // question about its DESCENDANTS, so they must be settled first. Once they
    // are, a node with a child left has a match beneath it. Where to go next is
    // read BEFORE a node can be unlinked, or the walk would follow a dead
    // pointer.
    //
    //   What this computes is the ANCESTOR-CLOSURE of {n : _pred(n)}, and that
    // set is prefix-closed by construction: an ancestor of a match is an
    // ancestor of a match. Hence every survivor keeps its path, and its
    // address still resolves.
    template<typename Pred>
    void m_prune_below(
        node_type* _top,
        Pred&      _pred
    )
    {
        node_type* n = _top;

        while (true)
        {
            while (n->first_child() != nullptr)
            {
                n = n->first_child();
            }

            // leave this node, and each above it that it is the last child of
            while (true)
            {
                if (n == _top)
                {
                    return;
                }

                node_type* const across = n->next_sibling();
                node_type* const above  = n->parent();

                if ( (n->first_child() == nullptr) &&
                     (!_pred(static_cast<const value_type&>(n->data()))) )
                {
                    remove_subtree(n);
                }

                if (across != nullptr)
                {
                    n = across;

                    break;
                }

                n = above;
            }
        }
    }

    // erase_below_if
    //   removes every subtree beneath _top whose own root satisfies _pred. A
    // matching node takes its subtree with it, because a child cannot outlive
    // the parent that addresses it; a survivor is descended into, because a
    // match may still lie beneath it.
    template<typename Pred>
    void m_erase_below_if(
        node_type* _top,
        Pred&      _pred
    )
    {
        node_type* n = m_next_below(_top, _top);

        while (n != nullptr)
        {
            if (_pred(static_cast<const value_type&>(n->data())))
            {
                // read before it is unlinked
                node_type* const past = m_next_past(n, _top);

                remove_subtree(n);
                n = past;
            }
            else
            {
                n = m_next_below(n, _top);
            }
        }

        return;
    }

    // reverse_range
    //   reverses a vector in place. Used to turn the leaf-first climb of a
    // parent chain into the root-first order a path and an address are read in.
    template<typename Container>
    static
    void m_reverse_range(
        Container& _c
    ) noexcept
    {
        std::size_t lo = 0;
        std::size_t hi = _c.size();

        while (lo < hi)
        {
            --hi;

            auto tmp = _c[lo];
            _c[lo]   = _c[hi];
            _c[hi]   = tmp;

            ++lo;
        }

        return;
    }
};


//==============================================================================
// 3.  CONVENIENCE ALIASES
//==============================================================================

// DOwningNaryTree
//   alias: DNaryTree with DUniqueOwningPolicy. Move-only RAII semantics. This
// is the same as the default - provided for symmetry with DNodeContainer's
// family of aliases.
template<typename    ValueType,
         typename    Allocator  = std::allocator<DNaryTreeNode<ValueType>>,
         typename    LockPolicy = void,
         typename... Options>
using DOwningNaryTree = DNaryTree<ValueType,
                                   Allocator,
                                   LockPolicy,
                                   DUniqueOwningPolicy,
                                   Options...>;

// DSharedNaryTree
//   alias: DNaryTree with DSharedOwningPolicy. Copyable; multiple trees may
// share refcounted ownership of a graph.
template<typename    ValueType,
         typename    Allocator  = std::allocator<DNaryTreeNode<ValueType>>,
         typename    LockPolicy = void,
         typename... Options>
using DSharedNaryTree = DNaryTree<ValueType,
                                   Allocator,
                                   LockPolicy,
                                   DSharedOwningPolicy,
                                   Options...>;

// DNonOwningNaryTree
//   alias: DNaryTree with DNonOwningPolicy. The container does not destroy
// nodes; useful when nodes live in an external arena or pool.
template<typename    ValueType,
         typename    Allocator  = std::allocator<DNaryTreeNode<ValueType>>,
         typename    LockPolicy = void,
         typename... Options>
using DNonOwningNaryTree = DNaryTree<ValueType,
                                       Allocator,
                                       LockPolicy,
                                       DNonOwningPolicy,
                                       Options...>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_NARY_TREE_HPP
