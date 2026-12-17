/*******************************************************************************
* djinterp [container]                                         node_iterator.hpp
*
* Policy-driven iterators over variant-based node arenas.
*   Provides constexpr-friendly, trait-driven iterators for polymorphic and
* variant-based node topologies. Relies on value-semantic polymorphism
* (std::variant) and policy-driven state management to achieve zero-cost
* abstractions over complex graphs.
*   Traversal policies:
*     - dfs_policy         - depth-first (pre-order) via LIFO stack
*     - bfs_policy         - breadth-first (level-order) via FIFO queue
*     - post_order_policy  - depth-first post-order via dual-stack
*   Iterator types:
*     - arena_iterator       - mutable forward iterator over variant arenas
*     - const_arena_iterator - const forward iterator over variant arenas
*
* HOW TO USE
* ----------
*   Include it and walk an arena with DArenaIterator or DConstArenaIterator,
* choosing DDfsPolicy, DBfsPolicy or DPostOrderPolicy for the order.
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
* path:      /inc/djinterp/cpp/container/node/node_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.30
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRAVERSAL POLICIES
    ------------------
2.  ITERATOR STATE WRAPPERS
    -----------------------
3.  ARENA ITERATOR
    --------------
    1.  constructors
    2.  element access
    3.  traversal
    4.  comparison
4.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef DJINTERP_CONTAINER_NODE_ITERATOR_HPP
#define DJINTERP_CONTAINER_NODE_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <iterator>  // std::forward_iterator_tag
#include <variant>   // std::visit
#include <vector>    // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "node_common.hpp"     // is_dynamic_node


NS_DJINTERP

    //==========================================================================
    // 1.  TRAVERSAL POLICIES
    //==========================================================================

    // DDfsPolicy
    //   struct: Depth-First Search (pre-order) policy. State requirement: LIFO
    // stack (std::vector used as stack).
    struct DDfsPolicy
    {
        template<typename State,
                 typename Node>
        static D_CONSTEXPR
        void extract(
            const Node& _node,
            State&      _state
        )
        {
            // At compile-time, we discard leaf nodes entirely.
            if constexpr (djinterp::is_dynamic_node_v<Node>)
            {
                const auto& edges = _node.edges();

                // Push in reverse to ensure the first child is popped first
                for (auto it = edges.rbegin(); it != edges.rend(); ++it)
                {
                    _state.push_back(*it);
                }
            }
            // Future extension: handle DTupleNode heterogeneous extraction
            return;
        }

        template<typename State>
        static D_CONSTEXPR
        auto pop(
            State& _state
        ) -> typename State::value_type
        {
            auto val = _state.back();
            _state.pop_back();

            return val;
        }
    };

    // old name, until 0.9.0-rc.1
    using dfs_policy = DDfsPolicy;

    // DBfsPolicy
    //   struct: Breadth-First Search (level-order) policy. State requirement:
    // FIFO queue. Implemented via vector with a read-head for constexpr safety.
    struct DBfsPolicy
    {
        template<typename State,
                 typename Node>
        static D_CONSTEXPR
        void extract(
            const Node& _node,
            State&      _state
        )
        {
            if constexpr (djinterp::is_dynamic_node_v<Node>)
            {
                const auto& edges = _node.edges();

                for (const auto& edge : edges)
                {
                    _state.m_queue.push_back(edge);
                }
            }
            return;
        }

        template<typename State>
        static D_CONSTEXPR
        auto pop(
            State& _state
        ) -> typename State::value_type
        {
            auto val = _state.m_queue[_state.m_head];
            ++_state.m_head;

            return val;
        }
    };

    // old name, until 0.9.0-rc.1
    using bfs_policy = DBfsPolicy;

    // DPostOrderPolicy
    //   struct: Depth-First Post-Order policy. Uses a two-stack approach: push
    // children to a work stack,
    // transfer to an output stack, then pop from output to yield nodes in
    // post-order.
    struct DPostOrderPolicy
    {
        template<typename State,
                 typename Node>
        static D_CONSTEXPR
        void extract(
            const Node& _node,
            State&      _state
        )
        {
            if constexpr (djinterp::is_dynamic_node_v<Node>)
            {
                const auto& edges = _node.edges();

                for (const auto& edge : edges)
                {
                    _state.m_work.push_back(edge);
                }
            }
            return;
        }

        // build_output
        //   function: drains the work stack into the output stack, producing
        // post-order when output is read top-down.
        template<typename State,
                 typename ArenaType>
        static D_CONSTEXPR
        void build_output(
            State&           _state,
            const ArenaType& _arena
        )
        {
            while (!_state.m_work.empty())
            {
                auto id = _state.m_work.back();
                _state.m_work.pop_back();
                _state.m_output.push_back(id);

                // Push children of this node onto work stack
                std::visit([&_state](const auto& concrete_node) {
                    extract(concrete_node, _state);
                }, _arena.at(id));
            }
            return;
        }

        template<typename State>
        static D_CONSTEXPR
        auto pop(
            State& _state
        ) -> typename State::value_type
        {
            auto val = _state.m_output.back();
            _state.m_output.pop_back();

            return val;
        }
    };

    // old name, until 0.9.0-rc.1
    using post_order_policy = DPostOrderPolicy;

    //==========================================================================
    // 2.  ITERATOR STATE WRAPPERS
    //==========================================================================

    NS_INTERNAL

        // bfs_state
        //   struct: BFS requires a read-head to simulate a queue with a vector.
        template<typename IndexType>
        struct bfs_state
        {
            using value_type = IndexType;

            std::vector<IndexType> m_queue;
            std::size_t             m_head = 0;

            D_CONSTEXPR
            bool empty() const
            {
                return (m_head >= m_queue.size());
            }
        };

        // post_order_state
        //   struct: post-order uses a work stack and an output stack.
        template<typename IndexType>
        struct post_order_state
        {
            using value_type = IndexType;

            std::vector<IndexType> m_work;
            std::vector<IndexType> m_output;

            D_CONSTEXPR
            bool empty() const
            {
                return m_output.empty();
            }
        };

    NS_END  // internal

    //==========================================================================
    // 3.  ARENA ITERATOR
    //==========================================================================

    // DArenaIterator
    //   class: a stateful, forward iterator that traverses an external arena
    // of variant nodes using a specified traversal policy.
    //
    // Template parameters:
    //   ArenaType — the container of variant nodes (e.g.
    // std::vector<variant>)
    //   ValueType — the value type yielded on dereference
    //   Policy — traversal policy (dfs_policy, bfs_policy, etc.)
    //   IsConst — when true, yields const references
    template<typename ArenaType,
             typename ValueType,
             typename Policy    = DDfsPolicy,
             bool     IsConst   = false>
    class DArenaIterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = ValueType;
        using difference_type   = std::ptrdiff_t;
        using pointer           = std::conditional_t<IsConst,
                                      const value_type*,
                                      value_type*>;
        using reference         = std::conditional_t<IsConst,
                                      const value_type&,
                                      value_type&>;

        using arena_ptr         = std::conditional_t<IsConst,
                                      const ArenaType*,
                                      const ArenaType*>;
        using index_type        = typename ArenaType::size_type;

    private:
        // Resolve state type based on policy
        using state_type = std::conditional_t<
            std::is_same_v<Policy, DBfsPolicy>,
            internal::bfs_state<index_type>,
            std::conditional_t<
                std::is_same_v<Policy, DPostOrderPolicy>,
                internal::post_order_state<index_type>,
                std::vector<index_type>
            >
        >;

        // Sentinel value for end-of-iteration
        static constexpr index_type npos =
            static_cast<index_type>(-1);

    public:
        // 3.1    constructors
        //----------------------------------------------------------------------
        // arena_iterator
        //   constructor: default. Constructs an end() iterator.
        D_CONSTEXPR
        DArenaIterator()
            : m_arena(nullptr),
              m_current_id(npos)
        {}

        // arena_iterator
        //   constructor: constructs from an arena and a starting root ID.
        D_CONSTEXPR
        DArenaIterator(
            arena_ptr  _arena,
            index_type _root_id
        )
            : m_arena(_arena),
              m_current_id(_root_id)
        {
            if (m_arena && (m_current_id < m_arena->size()))
            {
                if constexpr (std::is_same_v<Policy, DPostOrderPolicy>)
                {
                    // Post-order: build the entire output stack up front
                    m_state.m_work.push_back(m_current_id);
                    DPostOrderPolicy::build_output(m_state, *m_arena);

                    // Prime the first element
                    if (!m_state.empty())
                    {
                        m_current_id = DPostOrderPolicy::pop(m_state);
                    }
                    else
                    {
                        m_current_id = npos;
                    }
                }
                else
                {
                    m_push_to_state(m_current_id);
                    m_advance();
                }
            }
            else
            {
                m_current_id = npos;
            }
        }

        // 3.2    element access
        //----------------------------------------------------------------------
        D_CONSTEXPR
        reference operator*() const
        {
            return std::visit([](auto& node) -> reference {
                return node.data();
            }, m_arena->at(m_current_id));
        }

        D_CONSTEXPR
        pointer operator->() const
        {
            return &operator*();
        }

        // 3.3    traversal
        //----------------------------------------------------------------------
        D_CONSTEXPR
        DArenaIterator& operator++()
        {
            m_advance();

            return *this;
        }

        D_CONSTEXPR
        DArenaIterator operator++(
            int
        )
        {
            DArenaIterator tmp = *this;
            m_advance();

            return tmp;
        }

        // 3.4    comparison
        //----------------------------------------------------------------------
        D_CONSTEXPR
        friend
        bool operator==(
            const DArenaIterator& _a,
            const DArenaIterator& _b
        )
        {
            return (_a.m_current_id == _b.m_current_id);
        }

        D_CONSTEXPR
        friend
        bool operator!=(
            const DArenaIterator& _a,
            const DArenaIterator& _b
        )
        {
            return !(_a == _b);
        }

    private:
        D_CONSTEXPR
        void m_push_to_state(
            index_type _id
        )
        {
            if constexpr (std::is_same_v<Policy, DBfsPolicy>)
            {
                m_state.m_queue.push_back(_id);
            }
            else if constexpr (std::is_same_v<Policy, DPostOrderPolicy>)
            {
                m_state.m_work.push_back(_id);
            }
            else
            {
                m_state.push_back(_id);
            }
            return;
        }

        D_CONSTEXPR
        void m_advance()
        {
            if constexpr (std::is_same_v<Policy, DPostOrderPolicy>)
            {
                if (m_state.empty())
                {
                    m_current_id = npos;

                    return;
                }

                m_current_id = DPostOrderPolicy::pop(m_state);
            }
            else
            {
                if (m_state.empty())
                {
                    m_current_id = npos;

                    return;
                }

                // Pop the next node ID using the policy
                m_current_id = Policy::pop(m_state);

                // Visit the concrete node and extract children
                std::visit([this](const auto& concrete_node) {
                    Policy::extract(concrete_node, m_state);
                }, m_arena->at(m_current_id));
            }
            return;
        }

        arena_ptr  m_arena;
        index_type m_current_id;
        state_type m_state;
    };

    // old name, until 0.9.0-rc.1
    template<typename ArenaType,
             typename ValueType,
             typename Policy    = DDfsPolicy,
             bool     IsConst   = false>
    using arena_iterator =
        DArenaIterator<ArenaType, ValueType, Policy, IsConst>;

    //==========================================================================
    // 4.  CONVENIENCE ALIASES
    //==========================================================================

    // DConstArenaIterator
    //   type: const variant of arena_iterator.
    template<typename ArenaType,
             typename ValueType,
             typename Policy = DDfsPolicy>
    using DConstArenaIterator =
        DArenaIterator<ArenaType, ValueType, Policy, true>;

    // old name, until 0.9.0-rc.1
    template<typename ArenaType,
             typename ValueType,
             typename Policy = DDfsPolicy>
    using const_arena_iterator =
        DConstArenaIterator<ArenaType, ValueType, Policy>;

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_CONTAINER_NODE_ITERATOR_HPP
