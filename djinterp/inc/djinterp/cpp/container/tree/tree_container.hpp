/*******************************************************************************
* djinterp [container]                                        tree_container.hpp
*
* DTreeContainer: a node container whose entry point is a root.
*   Inherits from DNodeContainer and adds tree-specific semantics: root() /
* has_root() as aliases for entry_point() / has_entry(), plus set_root() /
* adopt_root() / release_root() for tree-domain naming.
*   All ownership, size tracking, allocator management, and Rule of Five
* behavior are handled by DNodeContainer. DTreeContainer is a thin semantic
* layer that says "the entry point is a root node."
*   Topology detection (binary, n-ary, parented) is deferred to
* tree_container_traits.hpp, which inspects the node_type.
*
* HOW TO USE
* ----------
*   Include it and derive a tree from DTreeContainer, using root(), has_root(),
* set_root(), adopt_root() and release_root(); DOwningTreeContainer and
* DSharedTreeContainer fix the ownership.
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
* path:      /inc/djinterp/cpp/container/tree/tree_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.11
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef DJINTERP_CONTAINER_TREE_CONTAINER_HPP
#define DJINTERP_CONTAINER_TREE_CONTAINER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <memory>       // std::allocator, std::allocator_traits
#include <type_traits>  // std::enable_if, std::enable_if_t, std::is_same
// djinterp
#include "../../djinterp.hpp"       // framework root
#include "../node/node_common.hpp"  // re-exported: DLeafNode, DDynamicNode,
                                    // DTupleNode
#include "../node_container.hpp"    // DNodeContainer, DSharedOwningPolicy


NS_DJINTERP

// DTreeContainer
//   class: tree-specific node container. Inherits all ownership, size, and
// allocator management from DNodeContainer. Adds root() / has_root() as the
// tree-domain entry point interface.
template<typename ValueType,
         typename NodeType,
         typename Allocator       = std::allocator<NodeType>,
         typename LockPolicy      = void,
         typename OwnershipPolicy = DNonOwningPolicy>
class DTreeContainer
    : public DNodeContainer<ValueType,
                            NodeType,
                            Allocator,
                            LockPolicy,
                            OwnershipPolicy>
{
private:
    using base = DNodeContainer<ValueType,
                                NodeType,
                                Allocator,
                                LockPolicy,
                                OwnershipPolicy>;

public:
    // Re-export base type aliases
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
    using typename base::entry_storage;
    using pointer = typename std::allocator_traits<allocator_type>::pointer;
    using const_pointer =
        typename std::allocator_traits<allocator_type>::const_pointer;

    // constructors - forward to base

    using base::base;

    // tree-specific entry point interface

    // root
    //   returns a mutable pointer to the root node.
    D_CONSTEXPR
    node_type* root() noexcept
    {
        return base::entry_point();
    }

    // root (const)
    D_CONSTEXPR
    const node_type* root() const noexcept
    {
        return base::entry_point();
    }

    // has_root
    //   returns true if the tree has a root node.
    D_CONSTEXPR
    bool has_root() const noexcept
    {
        return base::has_entry();
    }

    // set_root (raw pointer)
    //   sets the root node. Ownership depends on policy.
    D_CONSTEXPR
    void set_root(
        node_type* _node
    ) noexcept(!OwnershipPolicy::owns)
    {
        base::set_entry(_node);

        return;
    }

    // adopt_root (unique_ptr)
    //   takes exclusive ownership of a root node.
    //   Only available with DUniqueOwningPolicy.
    template<typename Dummy = OwnershipPolicy,
                std::enable_if_t<
                    std::is_same<Dummy,
                                DUniqueOwningPolicy>::value,
                    int> = 0>
    void adopt_root(
        std::unique_ptr<node_type> _node
    )
    {
        base::adopt_entry(std::move(_node));

        return;
    }

    // share_root (shared_ptr)
    //   shares ownership of a root node.
    //   Only available with DSharedOwningPolicy.
    template<typename Dummy = OwnershipPolicy,
                std::enable_if_t<
                    std::is_same<Dummy,
                                DSharedOwningPolicy>::value,
                    int> = 0>
    void share_root(
        std::shared_ptr<node_type> _node
    )
    {
        base::share_entry(std::move(_node));

        return;
    }

    // release_root
    //   releases ownership of the root and returns it.
    node_type* release_root()
    {
        return base::release_entry();
    }
};


//==============================================================================
// 1.  CONVENIENCE ALIASES
//==============================================================================

// DOwningTreeContainer
//   alias: DTreeContainer with DUniqueOwningPolicy.
template<typename ValueType,
         typename NodeType,
         typename Allocator  = std::allocator<NodeType>,
         typename LockPolicy = void>
using DOwningTreeContainer =
    DTreeContainer<ValueType,
                   NodeType,
                   Allocator,
                   LockPolicy,
                   DUniqueOwningPolicy>;

// DSharedTreeContainer
//   alias: DTreeContainer with DSharedOwningPolicy.
template<typename ValueType,
         typename NodeType,
         typename Allocator  = std::allocator<NodeType>,
         typename LockPolicy = void>
using DSharedTreeContainer =
    DTreeContainer<ValueType,
                   NodeType,
                   Allocator,
                   LockPolicy,
                   DSharedOwningPolicy>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_CONTAINER_HPP
