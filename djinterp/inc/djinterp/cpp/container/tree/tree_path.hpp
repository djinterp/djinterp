/*******************************************************************************
* djinterp [container]                                             tree_path.hpp
*
* Path resolution over an arena, through container_path.
*   This header provides the DArenaPathPolicy - a container_path accessor
* policy for arena<Payload> - and convenience wrappers that eliminate the need
* to specify the policy at every call site.
*   The policy is parameterized on Payload and a ComponentAccessor callable that
* extracts a typed component from the payload. This keeps the arena completely
* generic: it never assumes payloads contain a name field or that components are
* strings. The caller provides the accessor at construction time, and the policy
* carries it as an instance member through all container_path operations.
*   Contents:
*     - DArenaPathPolicy       accessor policy for container_path
*     - tree_path              convenience class wrapping arena + policy
*     - make_tree_path         factory with deduced template types
*
* HOW TO USE
* ----------
*   Include it and make a DTreePath over an arena with make_tree_path (arena,
* accessor), giving the accessor that reads a component from a payload; then
* resolve, build and the other container_path operations need no policy
* argument.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20 it is empty.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/tree_path.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DArenaPathPolicy
    ----------------
    1.  Construction
    2.  Policy interface
2.  tree_path
    ---------
    1.  Construction
    2.  Resolve (generic)
    3.  Resolve (string convenience)
    4.  Collect
    5.  Build (string convenience)
    6.  Depth
    7.  Ancestors
    8.  Lca
    9.  Relative
    10. is_ancestor
    11. Accessors
3.  make_tree_path
    --------------
*/

#ifndef DJINTERP_CONTAINER_TREE_PATH_HPP
#define DJINTERP_CONTAINER_TREE_PATH_HPP 1

// FLOOR, FOR NOW: below C++20 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"            // framework root
#include "../../paradigm/path/path.hpp"  // path_separator
#include "../arena/arena.hpp"            // DNodeId, DNodeArena, null_node
#include "../container_path.hpp"         // container_path_resolve, DPathAddress


NS_DJINTERP


//==============================================================================
// 1.  DArenaPathPolicy
//==============================================================================

// DArenaPathPolicy
//   class: accessor policy satisfying the container_path_policy concept for
// arena<Payload>.
//
// ComponentAccessor must be a callable with signature:
//   ComponentType (const arena<Payload>&, node_id) The returned component is
// compared via operator== during resolve operations. For string-based trees,
// ComponentType is typically DComponentView; for other trees it may be an
// integer, bitset, or any equality-comparable type.
//
// The component accessor is stored as an instance member, making the policy
// thread-safe and self-contained.
template<typename Payload,
         typename ComponentAccessor,
         typename ComponentType>
class DArenaPathPolicy
{
public:
    using container_type = DNodeArena<Payload>;
    using index_type     = DNodeId;
    using component_type = ComponentType;

    // 1.1    Construction
    //--------------------------------------------------------------------------
    // DArenaPathPolicy
    //   constructs a policy bound to a component accessor.
    explicit
    DArenaPathPolicy(
        ComponentAccessor _accessor
    )
        : m_accessor(_accessor)
    {}

    // 1.2    Policy interface
    //--------------------------------------------------------------------------
    // null_index
    //   returns the null sentinel value.
    index_type null_index() const
    {
        return null_node;
    }

    // is_null
    //   returns true if _id is the null sentinel.
    bool is_null(
        index_type _id
    ) const
    {
        return (_id == null_node);
    }

    // parent
    //   returns the parent index of _id.
    index_type parent(
        const container_type& _arena,
        index_type            _id
    ) const
    {
        return _arena[_id].parent();
    }

    // first_child
    //   returns the first child index of _id.
    index_type first_child(
        const container_type& _arena,
        index_type            _id
    ) const
    {
        return _arena[_id].first_child();
    }

    // next_sibling
    //   returns the next sibling index of _id.
    index_type next_sibling(
        const container_type& _arena,
        index_type            _id
    ) const
    {
        return _arena[_id].next_sibling();
    }

    // component
    //   returns the component of the element at _id via the bound accessor.
    component_type component(
        const container_type& _arena,
        index_type            _id
    ) const
    {
        return m_accessor(_arena,
                          _id);
    }

private:
    ComponentAccessor m_accessor;
};


//==============================================================================
// 2.  tree_path
//==============================================================================

// DTreePath
//   class: convenience wrapper that binds an arena to a
// component accessor and provides path operations without requiring the caller
// to specify the policy or pass it manually. Usage (string components):
//   auto comp_fn = [&pool](
//       const arena<my_payload>& a,
//       node_id id) -> DComponentView
//   {
//       return {pool.data() + a[id].data.name_offset,
//               a[id].data.name_length};
//   };
//
//   tree_path<my_payload, decltype(comp_fn), DComponentView>
//       tp(my_arena, comp_fn);
//   node_id n = tp.resolve(root, "src/core/main.cpp");
//   std::string p = tp.build(n); Usage (integer components):
//   auto key_fn = [](
//       const arena<radix_node>& a,
//       node_id id) -> uint8_t
//   {
//       return a[id].data.key;
//   };
//
//   tree_path<radix_node, decltype(key_fn), uint8_t>
//       tp(my_arena, key_fn);
//   uint8_t keys[] = {0x01, 0x0A, 0xFF};
//   node_id n = tp.resolve(root, keys, 3);
//
template<typename Payload,
         typename ComponentAccessor,
         typename ComponentType>
class DTreePath
{
public:
    using policy_type    = DArenaPathPolicy<
        Payload, ComponentAccessor, ComponentType>;
    using container_type = DNodeArena<Payload>;
    using component_type = ComponentType;

    // 2.1    Construction
    //--------------------------------------------------------------------------
    // tree_path
    //   constructs a tree_path bound to an arena and a component accessor.
    DTreePath(
        const container_type& _arena,
        ComponentAccessor     _accessor
    )
        : m_arena(_arena),
          m_policy(_accessor)
    {}

    // 2.2    Resolve (generic)
    //--------------------------------------------------------------------------
    // resolve
    //   resolves a component sequence from _root.
    template<typename Iter>
    DNodeId resolve(
        DNodeId _root,
        Iter    _begin,
        Iter    _end
    ) const
    {
        return container_path_resolve(m_policy,
                                      m_arena,
                                      _root,
                                      _begin,
                                      _end);
    }

    // resolve (pointer + count overload)
    //   resolves from a contiguous array of components.
    template<typename Component>
    DNodeId resolve(
        DNodeId          _root,
        const Component* _components,
        std::size_t      _count
    ) const
    {
        return container_path_resolve(m_policy,
                                      m_arena,
                                      _root,
                                      _components,
                                      _count);
    }

    // resolve (vector overload)
    //   resolves from a vector of components.
    template<typename Component>
    DNodeId resolve(
        DNodeId                       _root,
        const std::vector<Component>& _components
    ) const
    {
        return container_path_resolve(m_policy,
                                      m_arena,
                                      _root,
                                      _components);
    }

    // 2.3    Resolve (string convenience)
    //--------------------------------------------------------------------------
    // resolve
    //   resolves a string path from _root. Requires component_type to be
    // comparable with DComponentView.
    DNodeId resolve(
        DNodeId     _root,
        const char* _path,
        std::size_t _path_len
    ) const
    {
        return container_path_resolve(m_policy,
                                      m_arena,
                                      _root,
                                      _path,
                                      _path_len);
    }

    // resolve (std::string overload)
    //   function: resolves a path given as std::string.
    DNodeId resolve(
        DNodeId            _root,
        const std::string& _path
    ) const
    {
        return resolve(_root,
                       _path.c_str(),
                       _path.size());
    }

    // 2.4    Collect
    //--------------------------------------------------------------------------
    // collect
    //   returns the component sequence from root to _id.
    std::vector<component_type> collect(
        DNodeId _id
    ) const
    {
        return container_path_collect(m_policy,
                                      m_arena,
                                      _id);
    }

    // 2.5    Build (string convenience)
    //--------------------------------------------------------------------------
    // build
    //   constructs the full path string from root to _id. Requires
    // component_type to be DComponentView.
    std::string build(
        DNodeId _id,
        char    _sep = path_separator
    ) const
    {
        return container_path_build(m_policy,
                                    m_arena,
                                    _id,
                                    _sep);
    }

    // 2.6    Depth
    //--------------------------------------------------------------------------
    // depth
    //   returns the depth of _id (root = 0).
    std::size_t depth(
        DNodeId _id
    ) const
    {
        return container_path_depth(m_policy,
                                    m_arena,
                                    _id);
    }

    // 2.7    Ancestors
    //--------------------------------------------------------------------------
    // ancestors
    //   returns all ancestors of _id (parent first, root last).
    std::vector<DNodeId> ancestors(
        DNodeId _id
    ) const
    {
        return container_path_ancestors(m_policy,
                                        m_arena,
                                        _id);
    }

    // ancestor_chain
    //   returns the full chain from root to _id (root first, _id last).
    std::vector<DNodeId> ancestor_chain(
        DNodeId _id
    ) const
    {
        return container_path_ancestor_chain(m_policy,
                                             m_arena,
                                             _id);
    }

    // 2.8    Lca
    //--------------------------------------------------------------------------
    // lca
    //   computes the lowest common ancestor of _a and _b.
    DNodeId lca(
        DNodeId _a,
        DNodeId _b
    ) const
    {
        return container_path_lca(m_policy,
                                  m_arena,
                                  _a,
                                  _b);
    }

    // 2.9    Relative
    //--------------------------------------------------------------------------
    // relative
    //   computes the relative path from _from to _to as a DPathAddress.
    DPathAddress<component_type> relative(
        DNodeId _from,
        DNodeId _to
    ) const
    {
        return container_path_relative(m_policy,
                                       m_arena,
                                       _from,
                                       _to);
    }

    // relative_string
    //   computes the relative path as a string with ".." segments. Requires
    // component_type to be DComponentView.
    std::string relative_string(
        DNodeId _from,
        DNodeId _to,
        char    _sep = path_separator
    ) const
    {
        return container_path_relative_string(m_policy,
                                              m_arena,
                                              _from,
                                              _to,
                                              _sep);
    }

    // 2.10   is_ancestor
    //--------------------------------------------------------------------------
    // is_ancestor
    //   returns true if _ancestor is an ancestor of _descendant.
    bool is_ancestor(
        DNodeId _ancestor,
        DNodeId _descendant
    ) const
    {
        return container_path_is_ancestor(m_policy,
                                          m_arena,
                                          _ancestor,
                                          _descendant);
    }

    // 2.11   Accessors
    //--------------------------------------------------------------------------
    // arena_ref
    //   returns a reference to the underlying arena.
    const container_type& arena_ref() const
    {
        return m_arena;
    }

    // policy
    //   returns a reference to the policy object.
    const policy_type& policy() const
    {
        return m_policy;
    }

private:
    const container_type& m_arena;
    policy_type           m_policy;
};


//==============================================================================
// 3.  make_tree_path
//==============================================================================

// make_tree_path
//   factory: creates a tree_path with deduced template types.
// ComponentType must be explicitly specified as the first template argument
// since it cannot be deduced.
//
// Usage:
//   auto tp = make_tree_path<DComponentView>(
//       my_arena, my_accessor);
template<typename ComponentType,
         typename Payload,
         typename ComponentAccessor>
DTreePath<Payload, ComponentAccessor, ComponentType>
make_tree_path(
    const DNodeArena<Payload>& _arena,
    ComponentAccessor          _accessor
)
{
    return DTreePath<Payload, ComponentAccessor, ComponentType>(_arena,
                                                                _accessor);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_PATH_HPP
