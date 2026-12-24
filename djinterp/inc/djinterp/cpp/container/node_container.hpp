/*******************************************************************************
* djinterp [container]                                        node_container.hpp
*
* DNodeContainer: the base of every node-based container.
*   Foundational base class for all containers that manage their elements
* through node structures - trees, linked lists, graphs, skip lists, and any
* other topology where elements are accessed through self-referential node
* objects rather than contiguous storage.
*   DNodeContainer manages three things that every node-based container needs
* regardless of topology:
*     1. An entry point into the node graph, stored according to an
*        ownership policy (raw pointer, unique_ptr, or shared_ptr).
*     2. A size counter for the number of live nodes.
*     3. An allocator for node construction/destruction.
*   The ownership policy is the central design axis. It controls root/
* head/entry storage, destruction semantics, and Rule of Five behavior. Three
* policies are provided:
*     DNonOwningPolicy     - raw pointer entry, no destruction (default)
*     DUniqueOwningPolicy - unique_ptr entry, move-only, RAII destruction
*     DSharedOwningPolicy - shared_ptr entry, refcounted, copyable
*   Derived containers add topology:
*     DTreeContainer           - inherits DNodeContainer, adds root()/has_root()
*     (future) list_container  - adds head()/tail()
*     (future) graph_container - adds entry set, adjacency
*   Template parameters:
*     ValueType        - the user-facing element type
*     NodeType         - the internal node structure
*     Allocator        - allocator for nodes (default: std::allocator<N>)
*     LockPolicy       - threading policy (default: void = no locking)
*     OwnershipPolicy  - entry point ownership (default: DNonOwningPolicy)
*
* HOW TO USE
* ----------
*   Include it and derive a container from DNodeContainer<Value, Node,
* Allocator, LockPolicy, OwnershipPolicy>, choosing DNonOwningPolicy,
* DUniqueOwningPolicy or DSharedOwningPolicy for the entry point.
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
* path:      /inc/djinterp/cpp/container/node_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.11
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OWNERSHIP POLICIES
    ------------------
2.  NODE CONTAINER
    --------------
    1.  Constructors / destructor / assignment
    2.  Capacity
    3.  Entry point access (topology-neutral)
    4.  Entry point mutation
    5.  Size mutation
    6.  Clear
    7.  Swap
    8.  Allocator
    9.  Comparison
3.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef DJINTERP_CONTAINER_NODE_CONTAINER_HPP
#define DJINTERP_CONTAINER_NODE_CONTAINER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <memory>       // std::unique_ptr, std::shared_ptr, std::allocator
#include <type_traits>  // std::enable_if, std::enable_if_t, std::is_same
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  OWNERSHIP POLICIES
//==============================================================================
//   Static-interface structs that control how a DNodeContainer stores
// its entry point(s) into the node graph.  The policy interface is
// uniform so DNodeContainer can dispatch through it without branching
// on policy identity.
//
//   POLICY INTERFACE (all static):
//     root_storage_type<N>   - storage type for the entry point
//     owns                   - true if the container destroys nodes
//     copyable               - true if copy construction/assignment is valid
//     movable                - true if move construction/assignment is valid
//     make_null<N>()         - returns the null sentinel
//     is_null(storage)       - tests for null
//     get(storage)           - extracts mutable N*
//     get_const(storage)     - extracts const N*
//     reset(storage)         - destroys (if owning) and nullifies
//     adopt(storage, N*)     - takes ownership of a raw pointer
//     release(storage)       - relinquishes ownership, returns N*
//     move_from(src, dst)    - transfers between storages
//     clone(src)             - copies (only if copyable)

// ─── DNonOwningPolicy ──────────────────────────────────────────────────────

// DNonOwningPolicy
//   struct: entry point held as a raw pointer. The container does NOT destroy
// nodes. Caller or derived type manages lifetime. This is the
// backward-compatible default.
struct DNonOwningPolicy
{
    static D_CONSTEXPR bool owns     = false;
    static D_CONSTEXPR bool copyable = true;
    static D_CONSTEXPR bool movable  = true;

    template<typename N>
    using root_storage_type = N*;

    template<typename N>
    static D_CONSTEXPR
    N* make_null() noexcept
    {
        return nullptr;
    }

    template<typename N>
    static D_CONSTEXPR
    bool is_null(
        N* _s
    ) noexcept
    {
        return (_s == nullptr);
    }

    template<typename N>
    static D_CONSTEXPR
    N* get(
        N* _s
    ) noexcept
    {
        return _s;
    }

    template<typename N>
    static D_CONSTEXPR
    const N* get_const(
        const N* _s
    ) noexcept
    {
        return _s;
    }

    template<typename N>
    static D_CONSTEXPR
    void reset(
        N*& _s
    ) noexcept
    {
        _s = nullptr;

        return;
    }

    template<typename N>
    static D_CONSTEXPR
    void adopt(
        N*& _s,
        N*  _node
    ) noexcept
    {
        _s = _node;

        return;
    }

    template<typename N>
    static D_CONSTEXPR
    N* release(
        N*& _s
    ) noexcept
    {
        N* tmp = _s;
        _s = nullptr;

        return tmp;
    }

    template<typename N>
    static D_CONSTEXPR
    void move_from(
        N*& _src,
        N*& _dst
    ) noexcept
    {
        _dst = _src;
        _src = nullptr;

        return;
    }

    template<typename N>
    static D_CONSTEXPR
    N* clone(
        N* _src
    )
    {
        return _src;
    }
};

// ─── DUniqueOwningPolicy ───────────────────────────────────────────────────

// DUniqueOwningPolicy
//   struct: entry point held via std::unique_ptr. The container exclusively
// owns the node graph. Move-only - copy is a compile-time error.
struct DUniqueOwningPolicy
{
    static D_CONSTEXPR bool owns     = true;
    static D_CONSTEXPR bool copyable = false;
    static D_CONSTEXPR bool movable  = true;

    template<typename N>
    using root_storage_type = std::unique_ptr<N>;

    template<typename N>
    static
    std::unique_ptr<N> make_null()
    {
        return std::unique_ptr<N>(nullptr);
    }

    template<typename N>
    static
    bool is_null(
        const std::unique_ptr<N>& _s
    ) noexcept
    {
        return (!_s);
    }

    template<typename N>
    static
    N* get(
        std::unique_ptr<N>& _s
    ) noexcept
    {
        return _s.get();
    }

    template<typename N>
    static
    const N* get_const(
        const std::unique_ptr<N>& _s
    ) noexcept
    {
        return _s.get();
    }

    template<typename N>
    static
    void reset(
        std::unique_ptr<N>& _s
    )
    {
        _s.reset();

        return;
    }

    template<typename N>
    static
    void adopt(
        std::unique_ptr<N>& _s,
        N*                  _node
    )
    {
        _s.reset(_node);

        return;
    }

    template<typename N>
    static
    void adopt(
        std::unique_ptr<N>& _s,
        std::unique_ptr<N>  _node
    )
    {
        _s = std::move(_node);

        return;
    }

    template<typename N>
    static
    N* release(
        std::unique_ptr<N>& _s
    )
    {
        return _s.release();
    }

    template<typename N>
    static
    void move_from(
        std::unique_ptr<N>& _src,
        std::unique_ptr<N>& _dst
    ) noexcept
    {
        _dst = std::move(_src);

        return;
    }

    template<typename N>
    static
    std::unique_ptr<N> clone(
        const std::unique_ptr<N>& /* _src */
    )
    {
        static_assert(
            sizeof(N) == 0,
            "unique_owning_policy does not support cloning. "
            "Provide a deep_copy function on the derived type, "
            "or use shared_owning_policy.");

        return std::unique_ptr<N>(nullptr);
    }
};

// ─── DSharedOwningPolicy ───────────────────────────────────────────────────

// DSharedOwningPolicy
//   struct: entry point held via std::shared_ptr. Multiple containers can
// share the same node graph with reference- counted lifetime management.
// Copyable and movable.
struct DSharedOwningPolicy
{
    static D_CONSTEXPR bool owns     = true;
    static D_CONSTEXPR bool copyable = true;
    static D_CONSTEXPR bool movable  = true;

    template<typename N>
    using root_storage_type = std::shared_ptr<N>;

    template<typename N>
    static
    std::shared_ptr<N> make_null()
    {
        return std::shared_ptr<N>(nullptr);
    }

    template<typename N>
    static
    bool is_null(
        const std::shared_ptr<N>& _s
    ) noexcept
    {
        return (!_s);
    }

    template<typename N>
    static
    N* get(
        std::shared_ptr<N>& _s
    ) noexcept
    {
        return _s.get();
    }

    template<typename N>
    static
    const N* get_const(
        const std::shared_ptr<N>& _s
    ) noexcept
    {
        return _s.get();
    }

    template<typename N>
    static
    void reset(
        std::shared_ptr<N>& _s
    )
    {
        _s.reset();

        return;
    }

    template<typename N>
    static
    void adopt(
        std::shared_ptr<N>& _s,
        N*                  _node
    )
    {
        _s.reset(_node);

        return;
    }

    template<typename N>
    static
    void adopt(
        std::shared_ptr<N>& _s,
        std::shared_ptr<N>  _node
    )
    {
        _s = std::move(_node);

        return;
    }

    // release
    //   gives nothing up, and null: a std::shared_ptr's node has other owners,
    // and it cannot be taken from them.
    template<typename N>
    static
    N* release(
        std::shared_ptr<N>& _s
    )
    {
        (void)_s;

        return nullptr;
    }

    template<typename N>
    static
    void move_from(
        std::shared_ptr<N>& _src,
        std::shared_ptr<N>& _dst
    ) noexcept
    {
        _dst = std::move(_src);

        return;
    }

    template<typename N>
    static
    std::shared_ptr<N> clone(
        const std::shared_ptr<N>& _src
    )
    {
        return _src;
    }
};


//==============================================================================
// 2.  NODE CONTAINER
//==============================================================================
//   The foundational base for all node-based containers.  Manages a
// single entry point into the node graph, a size counter, and an
// allocator.  Derived containers add topology-specific semantics:
//
//   DTreeContainer  -> root(), has_root()
//   list_container  -> head(), tail()
//   graph_container -> entries(), entry_count()
//
//   DNodeContainer itself exposes entry_point() / has_entry() as the
// topology-neutral interface.  Derived types alias these to their
// domain names (root, head, etc.).

// DNodeContainer
//   class: foundational base for all node-based containers.
template<typename ValueType,
         typename NodeType,
         typename Allocator       = std::allocator<NodeType>,
         typename LockPolicy      = void,
         typename OwnershipPolicy = DNonOwningPolicy>
class DNodeContainer
{
private:
    using allocator_traits = std::allocator_traits<Allocator>;

public:
    // ── type aliases ────────────────────────────────────────────────
    using value_type       = ValueType;
    using node_type        = NodeType;
    using allocator_type   = Allocator;
    using lock_policy      = LockPolicy;
    using ownership_policy = OwnershipPolicy;
    using size_type        = std::size_t;
    using difference_type  = std::ptrdiff_t;
    using depth_type       = std::size_t;
    using reference        = value_type&;
    using const_reference  = const value_type&;
    // using pointer = typename allocator_pointer; using const_pointer =
    // typename allocator_const_pointer;

    // Root storage type determined by ownership policy
    using entry_storage = typename OwnershipPolicy::
        template root_storage_type<NodeType>;

    // ── compile-time ownership queries ──────────────────────────────
    static D_CONSTEXPR bool entry_owns   = OwnershipPolicy::owns;
    static D_CONSTEXPR bool is_copyable  = OwnershipPolicy::copyable;
    static D_CONSTEXPR bool is_movable   = OwnershipPolicy::movable;

    // 2.1    Constructors / destructor / assignment
    //--------------------------------------------------------------------------
    // DNodeContainer
    //   constructor: default. Creates an empty container.
    D_CONSTEXPR
    DNodeContainer() noexcept(
        noexcept(entry_storage{}))
        : m_entry(OwnershipPolicy::template make_null<NodeType>()),
          m_size(0),
          m_allocator()
    {}

    // DNodeContainer
    //   constructor: allocator-extended default.
    explicit D_CONSTEXPR
    DNodeContainer(
        const allocator_type& _alloc
    ) noexcept(noexcept(entry_storage{}))
        : m_entry(
                OwnershipPolicy::template make_null<NodeType>()),
            m_size(0),
            m_allocator(_alloc)
    {}

    // DNodeContainer
    //   constructor: copy.
    //   Only participates if the ownership policy supports copying.
    template<typename Dummy = void,
             std::enable_if_t<
                 OwnershipPolicy::copyable  &&
                 std::is_void<Dummy>::value,
                 int> = 0>
    D_CONSTEXPR
    DNodeContainer(
        const DNodeContainer& _other
    )
        : m_entry(OwnershipPolicy::clone(_other.m_entry)),
          m_size(_other.m_size),
          m_allocator(
              allocator_select_on_container_copy_construction(
                  _other.m_allocator))
    {}

    // DNodeContainer
    //   constructor: move. Transfers entry point and size.
    D_CONSTEXPR
    DNodeContainer(
        DNodeContainer&& _other
    ) noexcept
            : m_entry(
                  OwnershipPolicy::template make_null<NodeType>()),
              m_size(_other.m_size),
              m_allocator(
                  static_cast<allocator_type&&>(_other.m_allocator))
        {
            OwnershipPolicy::move_from(_other.m_entry, m_entry);
            _other.m_size = 0;
        }

    // ~DNodeContainer
    //   destructor: if the ownership policy owns, destruction is handled by
    // the entry_storage destructor (unique_ptr/shared_ptr). If non-owning, the
    // raw pointer is abandoned.
    ~DNodeContainer() = default;

    // operator=
    //   assignment: copy. Only participates if copyable.
    template<typename Dummy = void,
             std::enable_if_t<
                 OwnershipPolicy::copyable  &&
                 std::is_void<Dummy>::value,
                 int> = 0>
    D_CONSTEXPR
    DNodeContainer& operator=(
        const DNodeContainer& _other
    )
    {
        if (this != &_other)
        {
            m_entry = OwnershipPolicy::clone(_other.m_entry);
            m_size  = _other.m_size;

            if constexpr (
                allocator_traits::propagate_on_container_copy_assignment::value)
            {
                m_allocator = _other.m_allocator;
            }
        }

        return *this;
    }

    // operator=
    //   assignment: move. Transfers state.
    D_CONSTEXPR
    DNodeContainer& operator=(
        DNodeContainer&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            OwnershipPolicy::reset(m_entry);
            OwnershipPolicy::move_from(_other.m_entry, m_entry);

            m_size = _other.m_size;

            if constexpr (
                allocator_traits::propagate_on_container_move_assignment::value)
            {
                m_allocator = static_cast<allocator_type&&>(
                    _other.m_allocator);
            }

            _other.m_size = 0;
        }

        return *this;
    }

    // 2.2    Capacity
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    bool empty() const noexcept
    {
        return (m_size == 0);
    }

    D_CONSTEXPR
    size_type size() const noexcept
    {
        return m_size;
    }

    D_CONSTEXPR
    size_type max_size() const noexcept
    {
        return allocator_traits::max_size(m_allocator);
    }

    // 2.3    Entry point access (topology-neutral)
    //--------------------------------------------------------------------------
    // entry_point
    //   returns a mutable pointer to the entry node. Derived types alias this:
    // root() for trees, head() for lists.
    D_CONSTEXPR
    node_type* entry_point() noexcept
    {
        return OwnershipPolicy::get(m_entry);
    }

    // entry_point (const)
    D_CONSTEXPR
    const node_type* entry_point() const noexcept
    {
        return OwnershipPolicy::get_const(m_entry);
    }

    // has_entry
    //   returns true if the entry point is non-null.
    D_CONSTEXPR
    bool has_entry() const noexcept
    {
        return (!OwnershipPolicy::is_null(m_entry));
    }

    // entry_storage_ref
    //   returns a reference to the underlying storage. Advanced usage - prefer
    // the typed accessors.
    entry_storage& entry_storage_ref() noexcept
    {
        return m_entry;
    }

    const entry_storage& entry_storage_ref() const noexcept
    {
        return m_entry;
    }

    // 2.4    Entry point mutation
    //--------------------------------------------------------------------------
    // set_entry (raw pointer)
    //   for non-owning: sets the entry directly.
    //   for owning: takes ownership of the pointer.
    D_CONSTEXPR
    void set_entry(
        node_type* _node
    ) noexcept(!OwnershipPolicy::owns)
    {
        OwnershipPolicy::adopt(m_entry, _node);

        return;
    }

    // adopt_entry (unique_ptr)
    //   only available with DUniqueOwningPolicy.
    template<typename Dummy = OwnershipPolicy,
             std::enable_if_t<
                 std::is_same<Dummy,
                              DUniqueOwningPolicy>::value,
                 int> = 0>
    void adopt_entry(
        std::unique_ptr<node_type> _node
    )
    {
        OwnershipPolicy::adopt(m_entry, std::move(_node));

        return;
    }

    // share_entry (shared_ptr)
    //   only available with DSharedOwningPolicy.
    template<typename Dummy = OwnershipPolicy,
             std::enable_if_t<
                 std::is_same<Dummy,
                              DSharedOwningPolicy>::value,
                 int> = 0>
    void share_entry(
        std::shared_ptr<node_type> _node
    )
    {
        OwnershipPolicy::adopt(m_entry, std::move(_node));

        return;
    }

    // release_entry
    //   releases ownership and returns the raw pointer. A shared entry cannot
    // be released: that returns null, and the container keeps it.
    node_type* release_entry()
    {
        node_type* released = OwnershipPolicy::release(m_entry);

        if (OwnershipPolicy::is_null(m_entry))
        {
            m_size = 0;
        }

        return released;
    }

    // 2.5    Size mutation
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    void set_size(
        size_type _new_size
    ) noexcept
    {
        m_size = _new_size;

        return;
    }

    D_CONSTEXPR
    void increment_size() noexcept
    {
        ++m_size;

        return;
    }

    D_CONSTEXPR
    void decrement_size() noexcept
    {
        --m_size;

        return;
    }

    // 2.6    Clear
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    void clear() noexcept(!OwnershipPolicy::owns)
    {
        OwnershipPolicy::reset(m_entry);
        m_size = 0;

        return;
    }

    // 2.7    Swap
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    void swap(
        DNodeContainer& _other
    ) noexcept
    {
        djinterp::constexpr_swap(m_entry, _other.m_entry);
        djinterp::constexpr_swap(m_size, _other.m_size);

        if constexpr (allocator_traits::propagate_on_container_swap::value)
        {
            djinterp::constexpr_swap(m_allocator,
                                      _other.m_allocator);
        }

        return;
    }

    // 2.8    Allocator
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    allocator_type get_allocator() const noexcept
    {
        return m_allocator;
    }

    // 2.9    Comparison
    //--------------------------------------------------------------------------
    friend D_CONSTEXPR
    bool operator==(
        const DNodeContainer& _a,
        const DNodeContainer& _b
    ) noexcept
    {
        return ( _a.entry_point() == _b.entry_point() &&
                 _a.m_size        == _b.m_size );
    }

    friend D_CONSTEXPR
    bool operator!=(
        const DNodeContainer& _a,
        const DNodeContainer& _b
    ) noexcept
    {
        return !(_a == _b);
    }

private:
    entry_storage  m_entry;
    size_type      m_size;
    allocator_type m_allocator;
};


//==============================================================================
// 3.  CONVENIENCE ALIASES
//==============================================================================

// DOwningNodeContainer
//   alias: DNodeContainer with DUniqueOwningPolicy.
template<typename ValueType,
         typename NodeType,
         typename Allocator  = std::allocator<NodeType>,
         typename LockPolicy = void>
using DOwningNodeContainer =
    DNodeContainer<ValueType,
                   NodeType,
                   Allocator,
                   LockPolicy,
                   DUniqueOwningPolicy>;

// DSharedNodeContainer
//   alias: DNodeContainer with DSharedOwningPolicy.
template<typename ValueType,
         typename NodeType,
         typename Allocator  = std::allocator<NodeType>,
         typename LockPolicy = void>
using DSharedNodeContainer =
    DNodeContainer<ValueType,
                   NodeType,
                   Allocator,
                   LockPolicy,
                   DSharedOwningPolicy>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_NODE_CONTAINER_HPP
