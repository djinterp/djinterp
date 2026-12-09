/*******************************************************************************
* djinterp [cpp][container]                                       arena_tree.hpp
*
* The arena tree: a node arena (arena.hpp) with one root, and the semantics
* of a tree over it. The arena keeps the storage, the free list, the
* topology, the identities and the traversals; the tree adds the root
* (create_root, root, has_root, is_root), helpers that allocate a node and
* link it in one call (add_child, add_child_first, add_sibling_after), the
* removal of a node or of a subtree with its slots freed, and a clear that
* forgets the root. A forest, with several roots, is the arena itself.
*
* HOW TO USE
* ----------
*   Make a tree, give it a root, and grow it:
*
*     DArenaNaryTree<std::string> tree;
*     DNodeId root = tree.create_root("html");
*     DNodeId body = tree.add_child(root, "body");
*
*     tree.remove_subtree(body);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The payload, the link
* policy and the allocator are template arguments.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header. Below C++17 it is empty.
*
*
* path:      /inc/djinterp/cpp/container/arena/tree/arena_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TREE
    --------
    1.  DArenaTree
2.  ALIASES
    -------
    1.  Preset trees
*/

#ifndef DJINTERP_CONTAINER_ARENA_TREE_HPP
#define DJINTERP_CONTAINER_ARENA_TREE_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cassert>  // assert
#include <cstddef>  // std::size_t
#include <memory>   // std::allocator
#include <utility>  // std::swap
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "../arena.hpp"           // DNodeArena, DArenaNode, the policies
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE TREE
//==============================================================================


// 1.1    DArenaTree
//------------------------------------------------------------------------------
// DArenaTree
//   class: a tree with one root, over a node arena whose every operation it
// inherits. Payload is the data of a node, LinkPolicy its links (the full
// n-ary set by default), and Allocator the backing storage's.
template<typename Payload,
         typename LinkPolicy = DFullNaryLinkPolicy,
         typename Allocator  = std::allocator<DArenaNode<Payload,
                                                         LinkPolicy>>>
class DArenaTree : public DNodeArena<Payload, LinkPolicy, Allocator>
{
private:
    using base_type = DNodeArena<Payload, LinkPolicy, Allocator>;

public:
    using typename base_type::payload_type;
    using typename base_type::link_policy;
    using typename base_type::node_type;
    using typename base_type::allocator_type;
    using typename base_type::size_type;

    // is_binary
    //   value: whether the policy links children left and right, with no
    // list of children: such a tree links them with set_left and set_right.
    static D_CONSTEXPR_VAR bool is_binary =
        ( link_policy::has_left  &&
          link_policy::has_right &&
          (!( link_policy::has_first_child &&
              link_policy::has_next_sibling )) );

    /**
     * @brief Makes an empty tree, with no root.
     */
    DArenaTree()
        : base_type(),
          m_root(null_node)
    {}

    /**
     * @brief Makes an empty tree with room for `_reserve` nodes.
     *
     * @param[in] _reserve  the nodes to reserve storage for.
     */
    explicit
    DArenaTree(
        size_type _reserve
    )
        : base_type(_reserve),
          m_root(null_node)
    {}

    /**
     * @brief Makes an empty tree over an allocator.
     *
     * @param[in] _alloc  the allocator.
     */
    explicit
    DArenaTree(
        const allocator_type& _alloc
    )
        : base_type(_alloc),
          m_root(null_node)
    {}

    /**
     * @brief Makes an empty tree over an allocator, with room for
     *        `_reserve` nodes.
     *
     * @param[in] _reserve  the nodes to reserve storage for.
     * @param[in] _alloc    the allocator.
     */
    DArenaTree(
        size_type             _reserve,
        const allocator_type& _alloc
    )
        : base_type(_reserve,
                    _alloc),
          m_root(null_node)
    {}

    // copyable and movable as its arena is
    DArenaTree(
        const DArenaTree& _other
    ) = default;

    DArenaTree(
        DArenaTree&& _other
    ) D_NOEXCEPT = default;

    DArenaTree& operator=(
        const DArenaTree& _other
    ) = default;

    DArenaTree& operator=(
        DArenaTree&& _other
    ) D_NOEXCEPT = default;

    ~DArenaTree() = default;

    // the root: its id, or null_node; whether there is one; whether a node
    // is it
    DNodeId root() const D_NOEXCEPT
    {
        return m_root;
    }

    bool has_root() const D_NOEXCEPT
    {
        return (m_root != null_node);
    }

    bool is_root(
        DNodeId _id
    ) const D_NOEXCEPT
    {
        return (_id == m_root);
    }

    /**
     * @brief Sets the root.
     *
     * @warning The old root, if any, stays allocated and linked as it was:
     *          the tree simply stops calling it the root.
     *
     * @param[in] _id  the new root, or null_node.
     */
    void set_root(
        DNodeId _id
    ) D_NOEXCEPT
    {
        m_root = _id;

        return;
    }

    /**
     * @brief Allocates the root.
     *
     * @param[in] _data  the payload, copied.
     * @pre the tree has no root; a debug build asserts it.
     * @return the root's id.
     */
    DNodeId create_root(
        const Payload& _data
    )
    {
        assert(m_root == null_node);

        m_root = base_type::allocate(_data);

        return m_root;
    }

    /**
     * @brief Allocates the root.
     *
     * @param[in] _data  the payload, moved.
     * @pre the tree has no root; a debug build asserts it.
     * @return the root's id.
     */
    DNodeId create_root(
        Payload&& _data
    )
    {
        assert(m_root == null_node);

        m_root = base_type::allocate(static_cast<Payload&&>(_data));

        return m_root;
    }

    /**
     * @brief Allocates the root with a stable id the caller gives.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, copied.
     * @pre the tree has no root; a debug build asserts it.
     * @return the root's id.
     */
    DNodeId create_root(
        re_std::uint64_t _stable_id,
        const Payload&   _data
    )
    {
        assert(m_root == null_node);

        m_root = base_type::allocate(_stable_id,
                                     _data);

        return m_root;
    }

    /**
     * @brief Allocates the root with a stable id the caller gives.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, moved.
     * @pre the tree has no root; a debug build asserts it.
     * @return the root's id.
     */
    DNodeId create_root(
        re_std::uint64_t _stable_id,
        Payload&&        _data
    )
    {
        assert(m_root == null_node);

        m_root = base_type::allocate(_stable_id,
                                     static_cast<Payload&&>(_data));

        return m_root;
    }

    /**
     * @brief Allocates a node and links it as the last child of another.
     *
     * @note Not for a binary tree: a compile-time error.
     *
     * @param[in] _parent  the parent.
     * @param[in] _data    the payload, copied.
     * @return the new node's id.
     */
    DNodeId add_child(
        DNodeId        _parent,
        const Payload& _data
    )
    {
        D_STATIC_ASSERT(!is_binary,
                        "add_child: a binary tree has no list of children; "
                        "link them with set_left or set_right");

        const DNodeId child = base_type::allocate(_data);

        base_type::append_child(_parent,
                                child);

        return child;
    }

    /**
     * @brief Allocates a node and links it as the last child of another.
     *
     * @note Not for a binary tree: a compile-time error.
     *
     * @param[in] _parent  the parent.
     * @param[in] _data    the payload, moved.
     * @return the new node's id.
     */
    DNodeId add_child(
        DNodeId   _parent,
        Payload&& _data
    )
    {
        D_STATIC_ASSERT(!is_binary,
                        "add_child: a binary tree has no list of children; "
                        "link them with set_left or set_right");

        const DNodeId child =
            base_type::allocate(static_cast<Payload&&>(_data));

        base_type::append_child(_parent,
                                child);

        return child;
    }

    /**
     * @brief Allocates a node with a stable id the caller gives, and links
     *        it as the last child of another.
     *
     * @note Not for a binary tree: a compile-time error.
     *
     * @param[in] _parent     the parent.
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, copied.
     * @return the new node's id.
     */
    DNodeId add_child(
        DNodeId          _parent,
        re_std::uint64_t _stable_id,
        const Payload&   _data
    )
    {
        D_STATIC_ASSERT(!is_binary,
                        "add_child: a binary tree has no list of children; "
                        "link them with set_left or set_right");

        const DNodeId child = base_type::allocate(_stable_id,
                                                  _data);

        base_type::append_child(_parent,
                                child);

        return child;
    }

    /**
     * @brief Allocates a node and links it as the first child of another.
     *
     * @note Not for a binary tree: a compile-time error.
     *
     * @param[in] _parent  the parent.
     * @param[in] _data    the payload, copied.
     * @return the new node's id.
     */
    DNodeId add_child_first(
        DNodeId        _parent,
        const Payload& _data
    )
    {
        D_STATIC_ASSERT(!is_binary,
                        "add_child_first: a binary tree has no list of "
                        "children; link them with set_left or set_right");

        const DNodeId child = base_type::allocate(_data);

        base_type::prepend_child(_parent,
                                 child);

        return child;
    }

    /**
     * @brief Allocates a node and links it as the next sibling of another.
     *
     * @note Not for a binary tree: a compile-time error.
     *
     * @param[in] _sibling  the node it follows.
     * @param[in] _data     the payload, copied.
     * @return the new node's id.
     */
    DNodeId add_sibling_after(
        DNodeId        _sibling,
        const Payload& _data
    )
    {
        D_STATIC_ASSERT(!is_binary,
                        "add_sibling_after: a binary tree has no list of "
                        "children; link them with set_left or set_right");

        const DNodeId child = base_type::allocate(_data);

        base_type::insert_after(_sibling,
                                child);

        return child;
    }

    /**
     * @brief Detaches and frees one node; its children are not removed.
     *
     * @note Each child (in a binary tree, the left and the right) is
     *       detached first, and becomes a root of its own, so no live node
     *       keeps a link to the freed slot.
     *
     * @param[in] _id  the node.
     * @post `_id` is invalid; the tree has no root when it was the root.
     */
    void remove(
        DNodeId _id
    )
    {
        // binary: the left and the right become roots
        if constexpr (is_binary)
        {
            base_type::set_left(_id,
                                null_node);
            base_type::set_right(_id,
                                 null_node);
        }
        else
        {
            // every child lets go of the node before it is freed
            while (base_type::node_at(_id).first_child() != null_node)
            {
                base_type::detach(base_type::node_at(_id).first_child());
            }
        }

        base_type::detach(_id);
        base_type::deallocate(_id);

        // the root removed leaves the tree without one
        if (_id == m_root)
        {
            m_root = null_node;
        }

        return;
    }

    /**
     * @brief Detaches a node and frees it and every node below it (through
     *        left and right in a binary tree).
     *
     * @param[in] _id  the node; null_node removes nothing.
     * @post every id in the subtree is invalid; the tree has no root when
     *       the subtree held it.
     */
    void remove_subtree(
        DNodeId _id
    )
    {
        D_STATIC_ASSERT(( ( link_policy::has_first_child &&
                            link_policy::has_next_sibling ) ||
                          is_binary ),
                        "remove_subtree: needs the first_child and "
                        "next_sibling links, or the left and right ones");

        // nothing to remove
        if (_id == null_node)
        {
            return;
        }

        base_type::detach(_id);

        std::vector<DNodeId> doomed;

        // the subtree, through left and right in a binary tree
        if constexpr (is_binary)
        {
            base_type::m_collect_binary_subtree(_id,
                                                doomed);
        }
        else
        {
            base_type::collect_subtree(_id,
                                       doomed);
        }

        // every node of the subtree, the node first
        for (std::size_t at = 0; at < doomed.size(); ++at)
        {
            base_type::deallocate(doomed[at]);
        }

        // the root removed leaves the tree without one
        if (_id == m_root)
        {
            m_root = null_node;
        }

        return;
    }

    /**
     * @brief Destroys every node and forgets the root.
     *
     * @post every DNodeId and every reference to a node is invalid.
     */
    void clear()
    {
        base_type::clear();

        m_root = null_node;

        return;
    }

    /**
     * @brief Exchanges the contents of two trees.
     *
     * @param[in,out] _other  the other tree.
     * @post each tree's node_ids and root are what the other's were.
     */
    void swap(
        DArenaTree& _other
    ) D_NOEXCEPT
    {
        base_type::swap(_other);

        std::swap(m_root,
                  _other.m_root);

        return;
    }

    /**
     * @brief Whether two trees have the same root and equal arenas
     *        (DNodeArena's operator==).
     *
     * @param[in] _a  a tree.
     * @param[in] _b  another.
     * @return `true` when they are equal.
     */
    friend
    bool operator==(
        const DArenaTree& _a,
        const DArenaTree& _b
    )
    {
        return ( (_a.m_root == _b.m_root) &&
                 (static_cast<const base_type&>(_a) ==
                      static_cast<const base_type&>(_b)) );
    }

    /**
     * @brief Whether two trees differ: the negation of operator==.
     *
     * @param[in] _a  a tree.
     * @param[in] _b  another.
     * @return `true` when they differ.
     */
    friend
    bool operator!=(
        const DArenaTree& _a,
        const DArenaTree& _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Whether two trees hold the same forest (DNodeArena's
     *        equivalent) and their roots the same tree, or neither has a
     *        root; the root counts, its slot does not.
     *
     * @param[in] _a  a tree.
     * @param[in] _b  another.
     * @return `true` when they are equivalent.
     */
    friend
    bool equivalent(
        const DArenaTree& _a,
        const DArenaTree& _b
    )
    {
        // one has a root and the other none
        if ( (_a.m_root == null_node) != (_b.m_root == null_node) )
        {
            return false;
        }

        // the roots hold different trees
        if ( (_a.m_root != null_node) &&
             (!base_type::same_tree(_a,
                                    _a.m_root,
                                    _b,
                                    _b.m_root)) )
        {
            return false;
        }

        return equivalent(static_cast<const base_type&>(_a),
                          static_cast<const base_type&>(_b));
    }

private:
    DNodeId m_root;  // the root, or null_node
};

// arena_tree
//   type: DArenaTree's old name, until 0.9.0-rc.1.
template<typename Payload,
         typename LinkPolicy = DFullNaryLinkPolicy,
         typename Allocator  = std::allocator<DArenaNode<Payload,
                                                         LinkPolicy>>>
using arena_tree = DArenaTree<Payload, LinkPolicy, Allocator>;


//==============================================================================
// 2.  ALIASES
//==============================================================================
//   Each carries the arena prefix: DNaryTree is tree/nary/nary_tree.hpp's
// node-based tree, and the arena forms are named apart from it.


// 2.1    Preset trees
//------------------------------------------------------------------------------
// DArenaNaryTree
//   type: an arena tree with the full n-ary links, O(1) in everything: the
// general-purpose arena tree.
template<typename Payload>
using DArenaNaryTree = DArenaTree<Payload, DFullNaryLinkPolicy>;

// arena_nary_tree
//   type: DArenaNaryTree's old name, until 0.9.0-rc.1.
template<typename Payload>
using arena_nary_tree = DArenaNaryTree<Payload>;

// DArenaLcrsTree
//   type: an arena tree with the two left-child/right-sibling links: the
// smallest node.
template<typename Payload>
using DArenaLcrsTree = DArenaTree<Payload, DLcrsLinkPolicy>;

// arena_lcrs_tree
//   type: DArenaLcrsTree's old name, until 0.9.0-rc.1.
template<typename Payload>
using arena_lcrs_tree = DArenaLcrsTree<Payload>;

// DArenaParentedTree
//   type: an arena tree with left-child/right-sibling links and a parent
// link.
template<typename Payload>
using DArenaParentedTree = DArenaTree<Payload, DParentedLcrsLinkPolicy>;

// arena_parented_tree
//   type: DArenaParentedTree's old name, until 0.9.0-rc.1.
template<typename Payload>
using arena_parented_tree = DArenaParentedTree<Payload>;

// DArenaBinaryTree
//   type: an arena tree with left, right and parent links.
template<typename Payload>
using DArenaBinaryTree = DArenaTree<Payload, DParentedBinaryLinkPolicy>;

// arena_binary_tree
//   type: DArenaBinaryTree's old name, until 0.9.0-rc.1.
template<typename Payload>
using arena_binary_tree = DArenaBinaryTree<Payload>;


NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_CONTAINER_ARENA_TREE_HPP
