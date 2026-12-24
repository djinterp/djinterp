/*******************************************************************************
* djinterp [container]                                             poly_tree.hpp
*
* DPolyTree: a tree of variant nodes kept in one contiguous arena.
*   A high-performance, variant-based tree container. It stores mixed node
* topologies in a contiguous arena, avoiding heap fragmentation and virtual
* dispatch overhead.
*
* HOW TO USE
* ----------
*   Include it, name a DPolyTree by its node types, emplace_node each node,
* set_root, and iterate it (depth-first by default).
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
* path:      /inc/djinterp/cpp/container/node/poly_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POLY TREE
    ---------
    1.  constructors
    2.  capacity
    3.  root access
    4.  modifiers
    5.  iterators — DFS (pre-order, default)
    6.  iterators — BFS (level-order)
    7.  iterators — post-order
    8.  comparison
*/

#ifndef DJINTERP_CONTAINER_NODE_POLY_TREE_HPP
#define DJINTERP_CONTAINER_NODE_POLY_TREE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <utility>  // std::forward, std::in_place_type
#include <variant>  // std::variant
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "node_iterator.hpp"   // DArenaIterator, DConstArenaIterator


NS_DJINTERP

    //==========================================================================
    // 1.  POLY TREE
    //==========================================================================

    // DPolyTree
    //   class: a generic container that manages a contiguous memory arena of
    //   variant nodes. Allows O(1) insertion and trait-driven iteration.
    template<typename    ValueType,
             typename... NodeTypes>
    class DPolyTree
    {
    public:
        using value_type   = ValueType;
        using node_variant = std::variant<NodeTypes...>;
        using arena_type   = std::vector<node_variant>;
        using size_type    = typename arena_type::size_type;
        using index_type   = size_type;

        // Iterator types: DFS by default
        using iterator           =
            DArenaIterator<arena_type, value_type, DDfsPolicy>;
        using const_iterator     =
            DConstArenaIterator<arena_type, value_type, DDfsPolicy>;
        using bfs_iterator       =
            DArenaIterator<arena_type, value_type, DBfsPolicy>;
        using const_bfs_iterator =
            DConstArenaIterator<arena_type, value_type, DBfsPolicy>;
        using post_order_iterator =
            DArenaIterator<arena_type, value_type, DPostOrderPolicy>;
        using const_post_order_iterator =
            DConstArenaIterator<arena_type, value_type, DPostOrderPolicy>;

        // Sentinel value
        static constexpr index_type npos = static_cast<index_type>(-1);

        // 1.1    constructors
        //----------------------------------------------------------------------
        D_CONSTEXPR
        DPolyTree()
            : m_arena{},
              m_root_id(npos)
        {}

        D_CONSTEXPR explicit
        DPolyTree(
            std::size_t _reserve_size
        )
            : m_arena{},
              m_root_id(npos)
        {
            m_arena.reserve(_reserve_size);
        }

        // 1.2    capacity
        //----------------------------------------------------------------------
        D_CONSTEXPR
        bool empty() const
        {
            return m_arena.empty();
        }

        D_CONSTEXPR
        size_type size() const
        {
            return m_arena.size();
        }

        D_CONSTEXPR
        size_type capacity() const
        {
            return m_arena.capacity();
        }

        D_CONSTEXPR
        bool contains(
            index_type _id
        ) const
        {
            return (_id < m_arena.size());
        }

        // 1.3    root access
        //----------------------------------------------------------------------
        D_CONSTEXPR
        index_type root_id() const
        {
            return m_root_id;
        }

        D_CONSTEXPR
        bool has_root() const
        {
            return (m_root_id != npos);
        }

        // 1.4    modifiers
        //----------------------------------------------------------------------
        // emplace_node
        //   method: constructs a node directly in the arena and returns its
        // ID.
        template<typename    ConcreteNode,
                 typename... Args>
        D_CONSTEXPR
        index_type emplace_node(
            Args&&... _args
        )
        {
            index_type id = m_arena.size();
            m_arena.emplace_back(std::in_place_type<ConcreteNode>,
                                 std::forward<Args>(_args)...);

            if (m_root_id == npos)
            {
                m_root_id = id;
            }

            return id;
        }

        // set_root
        //   method: explicitly updates the entry point for iterators.
        D_CONSTEXPR
        void set_root(
            index_type _id
        )
        {
            m_root_id = _id;

            return;
        }

        // get_node
        //   method: retrieves a mutable reference to the variant.
        D_CONSTEXPR
        node_variant& get_node(
            index_type _id
        )
        {
            return m_arena[_id];
        }

        // get_node (const)
        //   method: retrieves a const reference to the variant.
        D_CONSTEXPR
        const node_variant& get_node(
            index_type _id
        ) const
        {
            return m_arena[_id];
        }

        // clear
        //   method: removes all nodes and resets root.
        D_CONSTEXPR
        void clear()
        {
            m_arena.clear();
            m_root_id = npos;

            return;
        }

        // reserve
        //   method: pre-allocates arena capacity.
        D_CONSTEXPR
        void reserve(
            size_type _capacity
        )
        {
            m_arena.reserve(_capacity);

            return;
        }

        // swap
        //   method: exchanges contents with another DPolyTree.
        D_CONSTEXPR
        void swap(
            DPolyTree& _other
        ) noexcept
        {
            m_arena.swap(_other.m_arena);
            djinterp::constexpr_swap(m_root_id, _other.m_root_id);

            return;
        }

        // 1.5    iterators — DFS (pre-order, default)
        //----------------------------------------------------------------------
        D_CONSTEXPR
        iterator begin()
        {
            return iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        iterator end()
        {
            return iterator();
        }

        D_CONSTEXPR
        const_iterator begin() const
        {
            return const_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        const_iterator end() const
        {
            return const_iterator();
        }

        D_CONSTEXPR
        const_iterator cbegin() const
        {
            return const_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        const_iterator cend() const
        {
            return const_iterator();
        }

        // 1.6    iterators — BFS (level-order)
        //----------------------------------------------------------------------
        D_CONSTEXPR
        bfs_iterator bfs_begin()
        {
            return bfs_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        bfs_iterator bfs_end()
        {
            return bfs_iterator();
        }

        D_CONSTEXPR
        const_bfs_iterator bfs_begin() const
        {
            return const_bfs_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        const_bfs_iterator bfs_end() const
        {
            return const_bfs_iterator();
        }

        // 1.7    iterators — post-order
        //----------------------------------------------------------------------
        D_CONSTEXPR
        post_order_iterator post_begin()
        {
            return post_order_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        post_order_iterator post_end()
        {
            return post_order_iterator();
        }

        D_CONSTEXPR
        const_post_order_iterator post_begin() const
        {
            return const_post_order_iterator(&m_arena, m_root_id);
        }

        D_CONSTEXPR
        const_post_order_iterator post_end() const
        {
            return const_post_order_iterator();
        }

        // 1.8    comparison
        //----------------------------------------------------------------------
        D_CONSTEXPR friend
        bool operator==(
            const DPolyTree& _a,
            const DPolyTree& _b
        )
        {
            return ( _a.m_root_id == _b.m_root_id &&
                     _a.m_arena   == _b.m_arena );
        }

        D_CONSTEXPR friend
        bool operator!=(
            const DPolyTree& _a,
            const DPolyTree& _b
        )
        {
            return !(_a == _b);
        }

    private:
        arena_type m_arena;
        index_type m_root_id;
    };

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_NODE_POLY_TREE_HPP
