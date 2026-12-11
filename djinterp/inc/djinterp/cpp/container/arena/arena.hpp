/*******************************************************************************
* djinterp [container]                                                 arena.hpp
*
* The node arena: contiguous, index-addressed storage for linked nodes, with
* the topology chosen by a link policy. A node carries the links its policy
* names (two for left-child/right-sibling, three with a parent, five for the
* full n-ary set, two or three for a binary tree, or any combination), an
* identity (a stable id and a version, for change tracking and for referring
* across arenas, as an old tree and a new one do when a virtual DOM is
* diffed), and its payload.
*   Topology operations (append, prepend, insert, detach, move) are O(1)
* where the policy has the links they need, and fail to compile where it
* lacks one; collecting a subtree is O(subtree). A freed node goes on an
* intrusive free list threaded through the arena, so allocation and release
* are O(1) and nothing is ever compacted: a DNodeId stays valid for as long
* as its node is alive, however the storage grows.
*   No virtual dispatch, no RTTI and no exception on the hot path; the
* allocator is a template argument, so the arena suits a model tree, a scene
* graph, an AST or a DOM alike. Every nullable link is a DNodeId, null_node
* when absent.
*
* HOW TO USE
* ----------
*   Include the header, pick a payload and a policy, and build:
*
*     DNodeArena<std::string> arena;               // full n-ary links
*     DNodeId root  = arena.allocate("root");
*     DNodeId child = arena.allocate("child");
*
*     arena.append_child(root, child);
*     arena.visit_depth_first(root, [](DNodeId _id, std::size_t _depth) {});
*
*   DArenaTree (tree/arena_tree.hpp) adds one root and allocate-and-link
* helpers; the traits and concepts headers classify arena types.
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
* path:      /inc/djinterp/cpp/container/arena/arena.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NODE IDS
    --------
    1.  The index and its sentinel
         1.  DNodeId
         2.  null_node
2.  LINK POLICIES
    -------------
    1.  Link flags
         1.  DTreeLink
    2.  The policy generator
         1.  DTreeLinkPolicy
    3.  Preset policies
         1.  DLcrsLinkPolicy
         2.  DParentedLcrsLinkPolicy
         3.  DFullNaryLinkPolicy
         4.  DBinaryLinkPolicy
         5.  DParentedBinaryLinkPolicy
3.  THE NODE
    --------
    1.  DArenaNode
4.  THE ARENA
    ---------
    1.  DNodeArena
5.  ALIASES
    -------
    1.  Preset arenas
*/

#ifndef DJINTERP_CONTAINER_ARENA_HPP
#define DJINTERP_CONTAINER_ARENA_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cassert>      // assert
#include <cstddef>      // std::size_t
#include <memory>       // std::allocator, std::addressof
#include <new>          // placement new
#include <type_traits>  // std::is_nothrow_move_constructible
#include <utility>      // std::pair, std::swap, std::forward
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"            // framework root
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                       // re_std::uint64_t


// D_KEYWORD_ARENA
//   keyword: the arena subsystem's namespace name, `arena`.
#ifndef D_KEYWORD_ARENA
    #define D_KEYWORD_ARENA arena
#endif  // D_KEYWORD_ARENA

// NS_ARENA
//   namespace: opens the arena subsystem's namespace.
#ifndef NS_ARENA
    #define NS_ARENA D_NAMESPACE(D_KEYWORD_ARENA)
#endif  // NS_ARENA

NS_DJINTERP


//==============================================================================
// 1.  NODE IDS
//==============================================================================

// 1.1    The index and its sentinel
//------------------------------------------------------------------------------
// 1.1.1
// DNodeId
//   type: an index into an arena's nodes: 32 bits, which halves a link's
// cost on a 64-bit target, and an index rather than a pointer, so it
// survives the storage growing.
using DNodeId = re_std::uint32_t;

// node_id
//   type: DNodeId's old name, until 0.9.0-rc.1.
using node_id = DNodeId;

// 1.1.2
// null_node
//   constant: the DNodeId of no node.
D_CONSTEXPR_VAR DNodeId null_node = ~DNodeId(0);


//==============================================================================
// 2.  LINK POLICIES
//==============================================================================
//   A policy is made from a set of link flags, combined with a bitwise or:
//     constexpr unsigned my_layout = DTreeLink::first_child  |
//                                    DTreeLink::next_sibling |
//                                    DTreeLink::parent;

// 2.1    Link flags
//------------------------------------------------------------------------------
// 2.1.1
// DTreeLink
//   struct: the link flags, one bit each. Constants in a struct rather than
// an enum, so they combine without casts.
struct DTreeLink
{
    // the n-ary links
    static D_CONSTEXPR_VAR unsigned first_child  = 1u;
    static D_CONSTEXPR_VAR unsigned next_sibling = 2u;
    static D_CONSTEXPR_VAR unsigned parent       = 4u;
    static D_CONSTEXPR_VAR unsigned prev_sibling = 8u;
    static D_CONSTEXPR_VAR unsigned last_child   = 16u;

    // the binary links
    static D_CONSTEXPR_VAR unsigned left         = 32u;
    static D_CONSTEXPR_VAR unsigned right        = 64u;
};

// tree_link
//   type: DTreeLink's old name, until 0.9.0-rc.1.
using tree_link = DTreeLink;

// 2.2    The policy generator
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief How many of a flag set's links come before a flag, in flag-bit
     *        order: the flag's index in a node's link array, where the set
     *        has it.
     *
     * @note Constexpr in every build, testing ones included: the policies'
     *       indices are constants a template argument can name.
     *
     * @param[in] _flag  the flag.
     * @return the count.
     */
    template<unsigned Flags>
    D_CONSTEXPR_REQ
    std::size_t
    link_count_before(
        unsigned _flag
    )
    {
        std::size_t count = 0;

        // each link of the set with a lower flag bit
        if ( (_flag > DTreeLink::first_child) &&
             ((Flags & DTreeLink::first_child) != 0) )
        {
            ++count;
        }

        if ( (_flag > DTreeLink::next_sibling) &&
             ((Flags & DTreeLink::next_sibling) != 0) )
        {
            ++count;
        }

        if ( (_flag > DTreeLink::parent) &&
             ((Flags & DTreeLink::parent) != 0) )
        {
            ++count;
        }

        if ( (_flag > DTreeLink::prev_sibling) &&
             ((Flags & DTreeLink::prev_sibling) != 0) )
        {
            ++count;
        }

        if ( (_flag > DTreeLink::last_child) &&
             ((Flags & DTreeLink::last_child) != 0) )
        {
            ++count;
        }

        if ( (_flag > DTreeLink::left) &&
             ((Flags & DTreeLink::left) != 0) )
        {
            ++count;
        }

        return count;
    }

NS_END  // internal

// 2.2.1
// DTreeLinkPolicy
//   struct: the policy a set of link flags makes: which links a node has, how
// many, and the index of each in the node's link array. The indices are
// given in flag-bit order, the lowest flag first; an absent link's index is
// std::size_t(-1).
template<unsigned Flags>
struct DTreeLinkPolicy
{
    // the links the policy has
    static D_CONSTEXPR_VAR bool has_first_child  =
        ((Flags & DTreeLink::first_child) != 0);
    static D_CONSTEXPR_VAR bool has_next_sibling =
        ((Flags & DTreeLink::next_sibling) != 0);
    static D_CONSTEXPR_VAR bool has_parent       =
        ((Flags & DTreeLink::parent) != 0);
    static D_CONSTEXPR_VAR bool has_prev_sibling =
        ((Flags & DTreeLink::prev_sibling) != 0);
    static D_CONSTEXPR_VAR bool has_last_child   =
        ((Flags & DTreeLink::last_child) != 0);
    static D_CONSTEXPR_VAR bool has_left         =
        ((Flags & DTreeLink::left) != 0);
    static D_CONSTEXPR_VAR bool has_right        =
        ((Flags & DTreeLink::right) != 0);

    // how many links a node has
    static D_CONSTEXPR_VAR std::size_t num_links =
        ( (has_first_child  ? 1u : 0u) +
          (has_next_sibling ? 1u : 0u) +
          (has_parent       ? 1u : 0u) +
          (has_prev_sibling ? 1u : 0u) +
          (has_last_child   ? 1u : 0u) +
          (has_left         ? 1u : 0u) +
          (has_right        ? 1u : 0u) );

    // each link's index in a node's link array
    static D_CONSTEXPR_VAR std::size_t first_child_idx  = (has_first_child)
        ? internal::link_count_before<Flags>(DTreeLink::first_child)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t next_sibling_idx = (has_next_sibling)
        ? internal::link_count_before<Flags>(DTreeLink::next_sibling)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t parent_idx       = (has_parent)
        ? internal::link_count_before<Flags>(DTreeLink::parent)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t prev_sibling_idx = (has_prev_sibling)
        ? internal::link_count_before<Flags>(DTreeLink::prev_sibling)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t last_child_idx   = (has_last_child)
        ? internal::link_count_before<Flags>(DTreeLink::last_child)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t left_idx         = (has_left)
        ? internal::link_count_before<Flags>(DTreeLink::left)
        : std::size_t(-1);
    static D_CONSTEXPR_VAR std::size_t right_idx        = (has_right)
        ? internal::link_count_before<Flags>(DTreeLink::right)
        : std::size_t(-1);

    // the flags themselves, for the traits
    static D_CONSTEXPR_VAR unsigned flags = Flags;
};

// tree_link_policy
//   type: DTreeLinkPolicy's old name, until 0.9.0-rc.1.
template<unsigned Flags>
using tree_link_policy = DTreeLinkPolicy<Flags>;

// 2.3    Preset policies
//------------------------------------------------------------------------------
// 2.3.1
// DLcrsLinkPolicy
//   type: left-child/right-sibling, the smallest n-ary encoding: two links.
using DLcrsLinkPolicy = DTreeLinkPolicy<DTreeLink::first_child |
                                        DTreeLink::next_sibling>;

// lcrs_link_policy
//   type: DLcrsLinkPolicy's old name, until 0.9.0-rc.1.
using lcrs_link_policy = DLcrsLinkPolicy;

// 2.3.2
// DParentedLcrsLinkPolicy
//   type: left-child/right-sibling with a parent link, for walking up the
// tree, as event bubbling in a DOM does.
using DParentedLcrsLinkPolicy = DTreeLinkPolicy<DTreeLink::first_child  |
                                                DTreeLink::next_sibling |
                                                DTreeLink::parent>;

// parented_lcrs_link_policy
//   type: DParentedLcrsLinkPolicy's old name, until 0.9.0-rc.1.
using parented_lcrs_link_policy = DParentedLcrsLinkPolicy;

// 2.3.3
// DFullNaryLinkPolicy
//   type: all five n-ary links, for O(1) appending at the end, removing a
// sibling and detaching; the original arena's layout.
using DFullNaryLinkPolicy = DTreeLinkPolicy<DTreeLink::first_child  |
                                            DTreeLink::next_sibling |
                                            DTreeLink::parent       |
                                            DTreeLink::prev_sibling |
                                            DTreeLink::last_child>;

// full_nary_link_policy
//   type: DFullNaryLinkPolicy's old name, until 0.9.0-rc.1.
using full_nary_link_policy = DFullNaryLinkPolicy;

// 2.3.4
// DBinaryLinkPolicy
//   type: a binary tree's left and right children.
using DBinaryLinkPolicy = DTreeLinkPolicy<DTreeLink::left |
                                          DTreeLink::right>;

// binary_link_policy
//   type: DBinaryLinkPolicy's old name, until 0.9.0-rc.1.
using binary_link_policy = DBinaryLinkPolicy;

// 2.3.5
// DParentedBinaryLinkPolicy
//   type: a binary tree with a parent link.
using DParentedBinaryLinkPolicy = DTreeLinkPolicy<DTreeLink::left  |
                                                  DTreeLink::right |
                                                  DTreeLink::parent>;

// parented_binary_link_policy
//   type: DParentedBinaryLinkPolicy's old name, until 0.9.0-rc.1.
using parented_binary_link_policy = DParentedBinaryLinkPolicy;


//==============================================================================
// 3.  THE NODE
//==============================================================================

// 3.1    DArenaNode
//------------------------------------------------------------------------------
// DArenaNode
//   struct: one node of an arena: its links, laid out as the policy says, its
// identity, its place on the free list while dead, and its payload. The
// fields are the arena node protocol, by these names, which the traits
// (arena_traits.hpp) detect, so they keep them, as std::pair keeps first and
// second. The payload is reached through data(): it lives exactly as long as
// the node holds it, constructed by the arena's allocate and destroyed by
// deallocate, so a freed node releases what its payload owns at once, as a
// standard container's erase does. A dead slot holds none, and a payload type
// needs no default constructor.
template<typename Payload,
         typename LinkPolicy = DFullNaryLinkPolicy>
struct DArenaNode
{
    using payload_type = Payload;
    using link_policy  = LinkPolicy;

    // how many links a node of this policy has
    static D_CONSTEXPR_VAR std::size_t num_links = LinkPolicy::num_links;

    DNodeId          m_links[LinkPolicy::num_links];  // null_node when unlinked
    re_std::uint64_t stable_id;                       // identity across arenas
    re_std::uint32_t version;                         // bumped on each change
    DNodeId          m_free_next;                     // the free list, dead
    bool             alive;                           // allocated, or free

    /**
     * @brief Makes an empty node: unlinked, without identity, dead, and
     *        holding no payload.
     */
    DArenaNode() D_NOEXCEPT
        : stable_id(0),
          version(0),
          m_free_next(null_node),
          alive(false),
          m_empty(0),
          m_has_payload(false)
    {
        reset_links();
    }

    /**
     * @brief Makes a live, unlinked node with an identity and a payload.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, copied.
     */
    explicit
    DArenaNode(
        re_std::uint64_t _stable_id,
        const Payload&   _data
    )
        : stable_id(_stable_id),
          version(1),
          m_free_next(null_node),
          alive(true),
          m_empty(0),
          m_has_payload(false)
    {
        reset_links();
        emplace_payload(_data);
    }

    /**
     * @brief Makes a live, unlinked node with an identity and a payload.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, moved.
     */
    explicit
    DArenaNode(
        re_std::uint64_t _stable_id,
        Payload&&        _data
    )
        : stable_id(_stable_id),
          version(1),
          m_free_next(null_node),
          alive(true),
          m_empty(0),
          m_has_payload(false)
    {
        reset_links();
        emplace_payload(static_cast<Payload&&>(_data));
    }

    /**
     * @brief Copies a node: its links, identity and lifecycle, and its
     *        payload where it holds one.
     *
     * @param[in] _other  the node.
     */
    DArenaNode(
        const DArenaNode& _other
    )
        : stable_id(_other.stable_id),
          version(_other.version),
          m_free_next(_other.m_free_next),
          alive(_other.alive),
          m_empty(0),
          m_has_payload(false)
    {
        m_copy_links(_other);

        // a payload only where the source holds one
        if (_other.m_has_payload)
        {
            emplace_payload(_other.m_payload);
        }
    }

    /**
     * @brief As the copy, moving the payload; the source keeps a moved-from
     *        payload.
     *
     * @param[in,out] _other  the node.
     */
    DArenaNode(
        DArenaNode&& _other
    ) D_NOEXCEPT_IF(std::is_nothrow_move_constructible<Payload>::value)
        : stable_id(_other.stable_id),
          version(_other.version),
          m_free_next(_other.m_free_next),
          alive(_other.alive),
          m_empty(0),
          m_has_payload(false)
    {
        m_copy_links(_other);

        // a payload only where the source holds one
        if (_other.m_has_payload)
        {
            emplace_payload(static_cast<Payload&&>(_other.m_payload));
        }
    }

    /**
     * @brief Makes the node a copy of another: a payload held on both sides
     *        is assigned, one held on one side only made or destroyed.
     *
     * @param[in] _other  the node.
     * @return this node.
     */
    DArenaNode& operator=(
        const DArenaNode& _other
    )
    {
        // not onto itself
        if (this != &_other)
        {
            // the source's payload, or none
            if (_other.m_has_payload)
            {
                m_assign_payload(_other.m_payload);
            }
            else
            {
                release_payload();
            }

            m_copy_state(_other);
        }

        return *this;
    }

    /**
     * @brief As the copy assignment, moving the payload.
     *
     * @param[in,out] _other  the node.
     * @return this node.
     */
    DArenaNode& operator=(
        DArenaNode&& _other
    ) D_NOEXCEPT_IF( (std::is_nothrow_move_constructible<Payload>::value) &&
                     (std::is_nothrow_move_assignable<Payload>::value) )
    {
        // not onto itself
        if (this != &_other)
        {
            // the source's payload, or none
            if (_other.m_has_payload)
            {
                m_assign_payload(static_cast<Payload&&>(_other.m_payload));
            }
            else
            {
                release_payload();
            }

            m_copy_state(_other);
        }

        return *this;
    }

    /**
     * @brief Destroys the payload, if the node holds one.
     */
    ~DArenaNode()
    {
        release_payload();
    }

    /**
     * @brief The payload.
     *
     * @pre has_payload(): every live node of an arena holds one, and no
     *      freed one does.
     * @return the payload.
     */
    Payload& data() D_NOEXCEPT
    {
        assert(m_has_payload);

        return m_payload;
    }

    /**
     * @brief The payload.
     *
     * @pre has_payload().
     * @return the payload.
     */
    const Payload& data() const D_NOEXCEPT
    {
        assert(m_has_payload);

        return m_payload;
    }

    /**
     * @brief Whether the node holds a payload.
     *
     * @return `true` when it does.
     */
    bool has_payload() const D_NOEXCEPT
    {
        return m_has_payload;
    }

    /**
     * @brief Makes the node's payload from arguments, in place.
     *
     * @param[in] _args  the payload constructor's arguments, forwarded.
     * @post the node holds the new payload; the one it held before, if any,
     *       is destroyed first, and references to it are invalid. If the
     *       construction throws, the node holds none.
     * @return the new payload.
     */
    template<typename... Args>
    Payload& emplace_payload(
        Args&&... _args
    )
    {
        release_payload();

        ::new (static_cast<void*>(std::addressof(m_payload)))
            Payload(std::forward<Args>(_args)...);
        m_has_payload = true;

        return m_payload;
    }

    /**
     * @brief Destroys the payload the node holds, if any.
     *
     * @post the node holds no payload; references to the old one are
     *       invalid.
     */
    void release_payload() D_NOEXCEPT
    {
        // a payload, if the node holds one
        if (m_has_payload)
        {
            m_payload.~Payload();
            m_has_payload = false;
        }

        return;
    }

    /**
     * @brief The link at index `Index`.
     *
     * @return the linked node, or null_node.
     */
    template<std::size_t Index>
    D_CONSTEXPR
    DNodeId get_link() const
    {
        D_STATIC_ASSERT(Index < num_links,
                        "get_link: the link index is out of range");

        return m_links[Index];
    }

    /**
     * @brief Sets the link at index `Index`.
     *
     * @param[in] _target  the node to link to, or null_node.
     */
    template<std::size_t Index>
    D_CONSTEXPR
    void set_link(
        DNodeId _target
    )
    {
        D_STATIC_ASSERT(Index < num_links,
                        "set_link: the link index is out of range");

        m_links[Index] = _target;

        return;
    }

    // the named links: each returns the linked node, or null_node, and fails
    // to compile where the policy lacks its link
    D_CONSTEXPR
    DNodeId first_child() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_first_child,
                        "first_child: not in the link policy");

        return m_links[LinkPolicy::first_child_idx];
    }

    D_CONSTEXPR
    DNodeId last_child() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_last_child,
                        "last_child: not in the link policy");

        return m_links[LinkPolicy::last_child_idx];
    }

    D_CONSTEXPR
    DNodeId next_sibling() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_next_sibling,
                        "next_sibling: not in the link policy");

        return m_links[LinkPolicy::next_sibling_idx];
    }

    D_CONSTEXPR
    DNodeId prev_sibling() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_prev_sibling,
                        "prev_sibling: not in the link policy");

        return m_links[LinkPolicy::prev_sibling_idx];
    }

    D_CONSTEXPR
    DNodeId parent() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_parent,
                        "parent: not in the link policy");

        return m_links[LinkPolicy::parent_idx];
    }

    D_CONSTEXPR
    DNodeId left() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_left,
                        "left: not in the link policy");

        return m_links[LinkPolicy::left_idx];
    }

    D_CONSTEXPR
    DNodeId right() const
    {
        D_STATIC_ASSERT(LinkPolicy::has_right,
                        "right: not in the link policy");

        return m_links[LinkPolicy::right_idx];
    }

    /**
     * @brief Whether the node has a child: a first child for an n-ary
     *        policy, a left or right one for a binary policy.
     *
     * @return `true` when it has one.
     */
    D_CONSTEXPR_CPP14
    bool has_children() const
    {
        // the policy's own children
        if constexpr (LinkPolicy::has_first_child)
        {
            return (first_child() != null_node);
        }
        else if constexpr (LinkPolicy::has_left)
        {
            return ( (left() != null_node) ||
                     (right() != null_node) );
        }
        else
        {
            return false;
        }
    }

    /**
     * @brief Whether the node has no child.
     *
     * @return `true` when it has none.
     */
    D_CONSTEXPR
    bool is_leaf() const
    {
        return !has_children();
    }

    /**
     * @brief Unlinks the node: every link to null_node.
     */
    D_CONSTEXPR
    void reset_links()
    {
        // every link of the policy
        for (std::size_t index = 0; index < num_links; ++index)
        {
            m_links[index] = null_node;
        }

        return;
    }

    /**
     * @brief Whether two nodes are equal in what can be observed of them.
     *
     * @note Two live nodes compare their links, identity and payloads; two
     *       dead ones compare their free-list link alone, since a dead
     *       node holds no payload; a live node never equals a dead one.
     *
     * @param[in] _a  a node.
     * @param[in] _b  another.
     * @return `true` when they are equal.
     */
    friend
    bool operator==(
        const DArenaNode& _a,
        const DArenaNode& _b
    )
    {
        // a live node never equals a dead one
        if (_a.alive != _b.alive)
        {
            return false;
        }

        // two dead nodes differ only in where the free list goes
        if (!_a.alive)
        {
            return (_a.m_free_next == _b.m_free_next);
        }

        // two live nodes: every link first
        for (std::size_t index = 0; index < num_links; ++index)
        {
            // a link that differs
            if (_a.m_links[index] != _b.m_links[index])
            {
                return false;
            }
        }

        // identity, then the payloads where both hold one
        if ( (_a.stable_id != _b.stable_id) ||
             (_a.version != _b.version)     ||
             (_a.m_has_payload != _b.m_has_payload) )
        {
            return false;
        }

        return ( (!_a.m_has_payload) ||
                 (_a.m_payload == _b.m_payload) );
    }

    /**
     * @brief Whether two nodes differ: the negation of operator==.
     *
     * @param[in] _a  a node.
     * @param[in] _b  another.
     * @return `true` when they differ.
     */
    friend
    bool operator!=(
        const DArenaNode& _a,
        const DArenaNode& _b
    )
    {
        return !(_a == _b);
    }

private:
    /**
     * @brief Copies another node's links.
     *
     * @param[in] _other  the node.
     */
    void m_copy_links(
        const DArenaNode& _other
    ) D_NOEXCEPT
    {
        // every link of the policy
        for (std::size_t index = 0; index < num_links; ++index)
        {
            m_links[index] = _other.m_links[index];
        }

        return;
    }

    /**
     * @brief Copies another node's links, identity and lifecycle.
     *
     * @param[in] _other  the node.
     */
    void m_copy_state(
        const DArenaNode& _other
    ) D_NOEXCEPT
    {
        m_copy_links(_other);

        stable_id   = _other.stable_id;
        version     = _other.version;
        m_free_next = _other.m_free_next;
        alive       = _other.alive;

        return;
    }

    /**
     * @brief Assigns a value to the payload the node holds, or makes one
     *        from it where the node holds none.
     *
     * @param[in] _value  the value, forwarded.
     */
    template<typename Value>
    void m_assign_payload(
        Value&& _value
    )
    {
        // the payload, if the node holds one
        if (m_has_payload)
        {
            m_payload = std::forward<Value>(_value);
        }
        else
        {
            emplace_payload(std::forward<Value>(_value));
        }

        return;
    }

    // the payload's storage: constructed only while m_has_payload is true
    union
    {
        unsigned char m_empty;
        Payload       m_payload;
    };

    bool m_has_payload;  // whether m_payload is constructed
};

// arena_node
//   type: DArenaNode's old name, until 0.9.0-rc.1.
template<typename Payload,
         typename LinkPolicy = DFullNaryLinkPolicy>
using arena_node = DArenaNode<Payload, LinkPolicy>;


//==============================================================================
// 4.  THE ARENA
//==============================================================================

// 4.1    DNodeArena
//------------------------------------------------------------------------------
// DNodeArena
//   class: the arena: a contiguous array of nodes, with the topology the link
// policy gives them, identity tracking and a free list. Payload is the data
// of a node, LinkPolicy its links, and Allocator the backing vector's.
template<typename Payload,
         typename LinkPolicy = DFullNaryLinkPolicy,
         typename Allocator  = std::allocator<DArenaNode<Payload,
                                                         LinkPolicy>>>
class DNodeArena
{
private:
    using arena_storage = std::vector<DArenaNode<Payload, LinkPolicy>,
                                      Allocator>;

public:
    using payload_type   = Payload;
    using link_policy    = LinkPolicy;
    using node_type      = DArenaNode<Payload, LinkPolicy>;
    using allocator_type = Allocator;
    using size_type      = std::size_t;

    /**
     * @brief Makes an empty arena.
     */
    DNodeArena()
        : m_nodes(),
          m_free_head(null_node),
          m_live_count(0),
          m_next_stable_id(1)
    {}

    /**
     * @brief Makes an empty arena with room for `_reserve` nodes.
     *
     * @param[in] _reserve  the nodes to reserve storage for.
     */
    explicit
    DNodeArena(
        size_type _reserve
    )
        : m_nodes(),
          m_free_head(null_node),
          m_live_count(0),
          m_next_stable_id(1)
    {
        m_nodes.reserve(_reserve);
    }

    /**
     * @brief Makes an empty arena over an allocator.
     *
     * @param[in] _alloc  the allocator.
     */
    explicit
    DNodeArena(
        const allocator_type& _alloc
    )
        : m_nodes(_alloc),
          m_free_head(null_node),
          m_live_count(0),
          m_next_stable_id(1)
    {}

    /**
     * @brief Makes an empty arena over an allocator, with room for
     *        `_reserve` nodes.
     *
     * @param[in] _reserve  the nodes to reserve storage for.
     * @param[in] _alloc    the allocator.
     */
    DNodeArena(
        size_type             _reserve,
        const allocator_type& _alloc
    )
        : m_nodes(_alloc),
          m_free_head(null_node),
          m_live_count(0),
          m_next_stable_id(1)
    {
        m_nodes.reserve(_reserve);
    }

    // copyable and movable as its vector is
    DNodeArena(
        const DNodeArena& _other
    ) = default;

    DNodeArena(
        DNodeArena&& _other
    ) D_NOEXCEPT = default;

    DNodeArena& operator=(
        const DNodeArena& _other
    ) = default;

    DNodeArena& operator=(
        DNodeArena&& _other
    ) D_NOEXCEPT = default;

    ~DNodeArena() = default;

    // the population: live nodes, whether there are none, every slot live or
    // dead, and the storage's capacity
    size_type size() const D_NOEXCEPT
    {
        return m_live_count;
    }

    bool empty() const D_NOEXCEPT
    {
        return (m_live_count == 0);
    }

    size_type arena_size() const D_NOEXCEPT
    {
        return m_nodes.size();
    }

    size_type capacity() const D_NOEXCEPT
    {
        return m_nodes.capacity();
    }

    /**
     * @brief Reserves storage for `_count` nodes.
     *
     * @param[in] _count  the nodes.
     * @post a reallocation of the storage invalidates every reference to a
     *       node, never a DNodeId.
     */
    void reserve(
        size_type _count
    )
    {
        m_nodes.reserve(_count);

        return;
    }

    // a node by its id, and its payload: `_id` names a slot of this arena;
    // the reference is invalid once the storage grows
    node_type& operator[](
        DNodeId _id
    )
    {
        return m_nodes[_id];
    }

    const node_type& operator[](
        DNodeId _id
    ) const
    {
        return m_nodes[_id];
    }

    node_type& node_at(
        DNodeId _id
    )
    {
        return m_nodes[_id];
    }

    const node_type& node_at(
        DNodeId _id
    ) const
    {
        return m_nodes[_id];
    }

    Payload& data(
        DNodeId _id
    )
    {
        return m_nodes[_id].data();
    }

    const Payload& data(
        DNodeId _id
    ) const
    {
        return m_nodes[_id].data();
    }

    /**
     * @brief Whether an id names a live node of this arena.
     *
     * @param[in] _id  the id; any value.
     * @return `true` when it is in range and its node is alive.
     */
    bool valid(
        DNodeId _id
    ) const D_NOEXCEPT
    {
        return ( (_id < static_cast<DNodeId>(m_nodes.size())) &&
                 (m_nodes[_id].alive) );
    }

    /**
     * @brief Allocates a node, from the free list or by growing the storage,
     *        and gives it the next stable id.
     *
     * @param[in] _data  the payload, copied.
     * @post a reallocation of the storage invalidates every reference to a
     *       node, never a DNodeId. If the payload's construction throws, the
     *       slot goes back on the free list and the arena is as it was.
     * @return the new node's id.
     */
    DNodeId allocate(
        const Payload& _data
    )
    {
        const DNodeId id = m_acquire_slot();

        m_fill_slot(id,
                    _data);

        node_type& node = m_nodes[id];

        node.stable_id = m_next_stable_id++;
        node.version   = 1;

        return id;
    }

    /**
     * @brief Allocates a node and gives it the next stable id.
     *
     * @param[in] _data  the payload, moved.
     * @post as for the copying form.
     * @return the new node's id.
     */
    DNodeId allocate(
        Payload&& _data
    )
    {
        const DNodeId id = m_acquire_slot();

        m_fill_slot(id,
                    static_cast<Payload&&>(_data));

        node_type& node = m_nodes[id];

        node.stable_id = m_next_stable_id++;
        node.version   = 1;

        return id;
    }

    /**
     * @brief Allocates a node with a stable id the caller gives, as
     *        deserialization and DOM reconstruction do.
     *
     * @note The next stable id is kept past every id given here.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, copied.
     * @post as for the first form.
     * @return the new node's id.
     */
    DNodeId allocate(
        re_std::uint64_t _stable_id,
        const Payload&   _data
    )
    {
        const DNodeId id = m_acquire_slot();

        m_fill_slot(id,
                    _data);

        node_type& node = m_nodes[id];

        node.stable_id = _stable_id;
        node.version   = 1;

        // the counter stays ahead of every id given from outside
        if (_stable_id >= m_next_stable_id)
        {
            m_next_stable_id = _stable_id + 1;
        }

        return id;
    }

    /**
     * @brief Allocates a node with a stable id the caller gives.
     *
     * @param[in] _stable_id  the identity.
     * @param[in] _data       the payload, moved.
     * @post as for the first form.
     * @return the new node's id.
     */
    DNodeId allocate(
        re_std::uint64_t _stable_id,
        Payload&&        _data
    )
    {
        const DNodeId id = m_acquire_slot();

        m_fill_slot(id,
                    static_cast<Payload&&>(_data));

        node_type& node = m_nodes[id];

        node.stable_id = _stable_id;
        node.version   = 1;

        // the counter stays ahead of every id given from outside
        if (_stable_id >= m_next_stable_id)
        {
            m_next_stable_id = _stable_id + 1;
        }

        return id;
    }

    /**
     * @brief Frees a node: destroys its payload, marks it dead and pushes it
     *        on the free list.
     *
     * @param[in] _id  a live node.
     * @pre the node is detached: this unlinks nothing that links to it.
     * @post `_id` names a dead slot until an allocation reuses it; the
     *       payload is destroyed now, releasing what it owns, and references
     *       to it are invalid.
     */
    void deallocate(
        DNodeId _id
    )
    {
        m_nodes[_id].release_payload();
        m_release_slot(_id);

        return;
    }

    /**
     * @brief Links a node as the last child of another.
     *
     * @note O(1) with a last-child link; otherwise the children are walked.
     *       Needs the first-child and next-sibling links.
     *
     * @param[in] _parent  the parent.
     * @param[in] _child   the child, detached.
     */
    void append_child(
        DNodeId _parent,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "append_child: needs the first_child and "
                        "next_sibling links");

        node_type& parent_node = m_nodes[_parent];
        node_type& child_node  = m_nodes[_child];

        m_set_parent_if(child_node,
                        _parent);
        m_set_next_sibling(child_node,
                           null_node);

        // the first child, or one more after the last
        if (parent_node.first_child() == null_node)
        {
            m_set_first_child(parent_node,
                              _child);
            m_set_last_child_if(parent_node,
                                _child);
            m_set_prev_sibling_if(child_node,
                                  null_node);
        }
        else
        {
            const DNodeId last = m_find_last_child(_parent);

            m_set_next_sibling(m_nodes[last],
                               _child);
            m_set_prev_sibling_if(child_node,
                                  last);
            m_set_last_child_if(parent_node,
                                _child);
        }

        return;
    }

    /**
     * @brief Links a node as the first child of another.
     *
     * @note O(1). Needs the first-child and next-sibling links.
     *
     * @param[in] _parent  the parent.
     * @param[in] _child   the child, detached.
     */
    void prepend_child(
        DNodeId _parent,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "prepend_child: needs the first_child and "
                        "next_sibling links");

        node_type& parent_node = m_nodes[_parent];
        node_type& child_node  = m_nodes[_child];

        m_set_parent_if(child_node,
                        _parent);
        m_set_prev_sibling_if(child_node,
                              null_node);

        // the only child, or one more before the first
        if (parent_node.first_child() == null_node)
        {
            m_set_first_child(parent_node,
                              _child);
            m_set_last_child_if(parent_node,
                                _child);
            m_set_next_sibling(child_node,
                               null_node);
        }
        else
        {
            const DNodeId old_first = parent_node.first_child();

            m_set_prev_sibling_if(m_nodes[old_first],
                                  _child);
            m_set_next_sibling(child_node,
                               old_first);
            m_set_first_child(parent_node,
                              _child);
        }

        return;
    }

    /**
     * @brief Links a node as the next sibling of another.
     *
     * @note O(1), except at the end of a policy with a last-child link and
     *       no parent link, where the parent is found in O(nodes). Needs the
     *       next-sibling link; with a last-child link, a node inserted at
     *       the end becomes its parent's last child.
     *
     * @param[in] _after  the node it follows.
     * @param[in] _child  the node, detached.
     */
    void insert_after(
        DNodeId _after,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(link_policy::has_next_sibling,
                        "insert_after: needs the next_sibling link");

        node_type& after_node = m_nodes[_after];
        node_type& child_node = m_nodes[_child];

        // the new sibling shares its parent
        if constexpr (link_policy::has_parent)
        {
            m_set_parent_if(child_node,
                            after_node.parent());
        }

        const DNodeId old_next = after_node.next_sibling();

        m_set_prev_sibling_if(child_node,
                              _after);
        m_set_next_sibling(child_node,
                           old_next);

        // the old next sibling points back at it, or it is now the last child
        if (old_next != null_node)
        {
            m_set_prev_sibling_if(m_nodes[old_next],
                                  _child);
        }
        else if constexpr (link_policy::has_last_child)
        {
            const DNodeId owner = m_link_owner(_after,
                                               link_policy::last_child_idx);

            // the parent's last child is the new node now
            if (owner != null_node)
            {
                m_set_last_child_if(m_nodes[owner],
                                    _child);
            }
        }

        m_set_next_sibling(after_node,
                           _child);

        return;
    }

    /**
     * @brief Links a node as the previous sibling of another.
     *
     * @note O(1), except at the front of a policy without a parent link,
     *       where the parent is found in O(nodes). Needs the next- and
     *       previous-sibling links; a node inserted at the front becomes its
     *       parent's first child.
     *
     * @param[in] _before  the node it precedes.
     * @param[in] _child   the node, detached.
     */
    void insert_before(
        DNodeId _before,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(( link_policy::has_next_sibling &&
                          link_policy::has_prev_sibling ),
                        "insert_before: needs the next_sibling and "
                        "prev_sibling links");

        node_type& before_node = m_nodes[_before];
        node_type& child_node  = m_nodes[_child];

        // the new sibling shares its parent
        if constexpr (link_policy::has_parent)
        {
            m_set_parent_if(child_node,
                            before_node.parent());
        }

        const DNodeId old_prev = before_node.prev_sibling();

        m_set_next_sibling(child_node,
                           _before);
        m_set_prev_sibling_if(child_node,
                              old_prev);

        // the old previous sibling points on to it, or it is now first
        if (old_prev != null_node)
        {
            m_set_next_sibling(m_nodes[old_prev],
                               _child);
        }
        else if constexpr (link_policy::has_first_child)
        {
            const DNodeId owner = m_link_owner(_before,
                                               link_policy::first_child_idx);

            // the parent's first child is the new node now
            if (owner != null_node)
            {
                m_set_first_child(m_nodes[owner],
                                  _child);
            }
        }

        m_set_prev_sibling_if(before_node,
                              _child);

        return;
    }

    /**
     * @brief Unlinks a node from its parent and siblings, without freeing
     *        it; the subtree below it stays as it is.
     *
     * @note O(1) with parent and previous-sibling links; O(siblings) with a
     *       parent link alone; O(nodes) without one, since nothing on the
     *       node says who links to it. Needs the first-child and
     *       next-sibling links, or, for a binary policy, the left and right
     *       ones: then the parent's left or right, whichever holds the node,
     *       is cleared, in O(1) with a parent link and O(nodes) without.
     *
     * @param[in] _id  the node.
     */
    void detach(
        DNodeId _id
    )
    {
        D_STATIC_ASSERT(( ( link_policy::has_first_child &&
                            link_policy::has_next_sibling ) ||
                          ( link_policy::has_left &&
                            link_policy::has_right ) ),
                        "detach: needs the first_child and next_sibling "
                        "links, or the left and right ones");

        // a binary policy: no child list, a side to clear
        if constexpr (!( link_policy::has_first_child &&
                         link_policy::has_next_sibling ))
        {
            m_detach_binary(_id);
        }
        else
        {
            m_detach_listed(_id);
        }

        return;
    }

    /**
     * @brief Links a node as another's left child (binary policies).
     *
     * @param[in] _parent  the node to link under.
     * @param[in] _child   the node to link, unlinked (a root, or just
     *                     allocated), or null_node to clear the side.
     * @post a node that was on the left is detached and becomes a root of
     *       its own.
     */
    void set_left(
        DNodeId _parent,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(link_policy::has_left,
                        "set_left: needs the left link");

        m_set_side(_parent,
                   _child,
                   link_policy::left_idx);

        return;
    }

    /**
     * @brief Links a node as another's right child (binary policies).
     *
     * @param[in] _parent  the node to link under.
     * @param[in] _child   the node to link, unlinked, or null_node to clear
     *                     the side.
     * @post a node that was on the right is detached and becomes a root of
     *       its own.
     */
    void set_right(
        DNodeId _parent,
        DNodeId _child
    )
    {
        D_STATIC_ASSERT(link_policy::has_right,
                        "set_right: needs the right link");

        m_set_side(_parent,
                   _child,
                   link_policy::right_idx);

        return;
    }

    /**
     * @brief Detaches a node and links it as the last child of another.
     *
     * @param[in] _id          the node.
     * @param[in] _new_parent  its new parent, outside its subtree.
     */
    void move_subtree(
        DNodeId _id,
        DNodeId _new_parent
    )
    {
        detach(_id);
        append_child(_new_parent,
                     _id);

        return;
    }

    /**
     * @brief Appends a node and every node below it, breadth first, the node
     *        first.
     *
     * @param[in]  _root  the node.
     * @param[out] _out   the ids, appended.
     */
    void collect_subtree(
        DNodeId               _root,
        std::vector<DNodeId>& _out
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "collect_subtree: needs the first_child and "
                        "next_sibling links");

        _out.push_back(_root);

        // each collected node adds its children after the rest
        for (std::size_t scan = _out.size() - 1; scan < _out.size(); ++scan)
        {
            // the children of the node at scan
            for (DNodeId child = m_nodes[_out[scan]].first_child();
                 child != null_node;
                 child = m_nodes[child].next_sibling())
            {
                _out.push_back(child);
            }
        }

        return;
    }

    /**
     * @brief Appends a node's children, in order.
     *
     * @param[in]  _parent  the node.
     * @param[out] _out     the ids, appended.
     */
    void collect_children(
        DNodeId               _parent,
        std::vector<DNodeId>& _out
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "collect_children: needs the first_child and "
                        "next_sibling links");

        // the children, first to last
        for (DNodeId child = m_nodes[_parent].first_child();
             child != null_node;
             child = m_nodes[child].next_sibling())
        {
            _out.push_back(child);
        }

        return;
    }

    /**
     * @brief Appends a node's ancestors, its parent first, the node itself
     *        not among them.
     *
     * @param[in]  _id   the node.
     * @param[out] _out  the ids, appended.
     */
    void collect_ancestors(
        DNodeId               _id,
        std::vector<DNodeId>& _out
    ) const
    {
        D_STATIC_ASSERT(link_policy::has_parent,
                        "collect_ancestors: needs the parent link");

        // each parent, up to the root
        for (DNodeId current = m_nodes[_id].parent();
             current != null_node;
             current = m_nodes[current].parent())
        {
            _out.push_back(current);
        }

        return;
    }

    /**
     * @brief A node's depth: 0 for a root.
     *
     * @param[in] _id  the node.
     * @return the number of its ancestors.
     */
    std::size_t depth(
        DNodeId _id
    ) const
    {
        D_STATIC_ASSERT(link_policy::has_parent,
                        "depth: needs the parent link");

        std::size_t levels = 0;

        // each parent, up to the root
        for (DNodeId current = m_nodes[_id].parent();
             current != null_node;
             current = m_nodes[current].parent())
        {
            ++levels;
        }

        return levels;
    }

    /**
     * @brief How many children a node has.
     *
     * @param[in] _parent  the node.
     * @return the count.
     */
    std::size_t child_count(
        DNodeId _parent
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "child_count: needs the first_child and "
                        "next_sibling links");

        std::size_t count = 0;

        // the children, first to last
        for (DNodeId child = m_nodes[_parent].first_child();
             child != null_node;
             child = m_nodes[child].next_sibling())
        {
            ++count;
        }

        return count;
    }

    /**
     * @brief Calls `_fn(id, depth)` for a node and every node below it,
     *        depth first, each before its children.
     *
     * @param[in] _root  the node.
     * @param[in] _fn    the call; a node's depth below `_root` is its second
     *                   argument.
     */
    template<typename Fn>
    void visit_depth_first(
        DNodeId _root,
        Fn      _fn
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "visit_depth_first: needs the first_child and "
                        "next_sibling links");

        // frame
        //   struct: a node waiting to be visited, and its depth.
        struct frame
        {
            DNodeId     m_id    = null_node;
            std::size_t m_depth = 0;
        };

        std::vector<frame>   stack(1,
                                   frame{ _root, 0 });
        std::vector<DNodeId> children;

        // each node taken off the stack, its children pushed in reverse
        while (!stack.empty())
        {
            const frame visiting = stack.back();

            stack.pop_back();
            _fn(visiting.m_id,
                visiting.m_depth);

            children.clear();
            collect_children(visiting.m_id,
                             children);

            // the last child pushed first, so the first is visited first
            for (std::size_t at = children.size(); at > 0; --at)
            {
                stack.push_back(frame{ children[at - 1],
                                       visiting.m_depth + 1 });
            }
        }

        return;
    }

    /**
     * @brief Calls `_fn(id, depth)` for a node and every node below it,
     *        breadth first.
     *
     * @param[in] _root  the node.
     * @param[in] _fn    the call; a node's depth below `_root` is its second
     *                   argument.
     */
    template<typename Fn>
    void visit_breadth_first(
        DNodeId _root,
        Fn      _fn
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_first_child &&
                          link_policy::has_next_sibling ),
                        "visit_breadth_first: needs the first_child and "
                        "next_sibling links");

        // frame
        //   struct: a node waiting to be visited, and its depth.
        struct frame
        {
            DNodeId     m_id    = null_node;
            std::size_t m_depth = 0;
        };

        std::vector<frame> queue(1,
                                 frame{ _root, 0 });

        // each node in turn, its children queued after the rest
        for (std::size_t scan = 0; scan < queue.size(); ++scan)
        {
            const frame visiting = queue[scan];

            _fn(visiting.m_id,
                visiting.m_depth);

            // the children, first to last
            for (DNodeId child = m_nodes[visiting.m_id].first_child();
                 child != null_node;
                 child = m_nodes[child].next_sibling())
            {
                queue.push_back(frame{ child,
                                       visiting.m_depth + 1 });
            }
        }

        return;
    }

    /**
     * @brief Bumps a node's version, to mark it changed.
     *
     * @param[in] _id  the node.
     */
    void bump_version(
        DNodeId _id
    )
    {
        ++m_nodes[_id].version;

        return;
    }

    // a node's identity: its stable id and its version
    re_std::uint64_t stable_id(
        DNodeId _id
    ) const
    {
        return m_nodes[_id].stable_id;
    }

    re_std::uint32_t version(
        DNodeId _id
    ) const
    {
        return m_nodes[_id].version;
    }

    /**
     * @brief The stable id the next allocation gives, for serialization.
     *
     * @return the id.
     */
    re_std::uint64_t next_stable_id() const D_NOEXCEPT
    {
        return m_next_stable_id;
    }

    /**
     * @brief Sets the stable id the next allocation gives, as
     *        deserialization does.
     *
     * @warning An id at or below one already given makes two nodes share an
     *          identity.
     *
     * @param[in] _id  the id.
     */
    void set_next_stable_id(
        re_std::uint64_t _id
    ) D_NOEXCEPT
    {
        m_next_stable_id = _id;

        return;
    }

    /**
     * @brief Destroys every node and empties the arena.
     *
     * @post every DNodeId and every reference to a node is invalid; the
     *       next stable id is 1 again.
     */
    void clear()
    {
        m_nodes.clear();

        m_free_head      = null_node;
        m_live_count     = 0;
        m_next_stable_id = 1;

        return;
    }

    /**
     * @brief Exchanges the contents of two arenas.
     *
     * @param[in,out] _other  the other arena.
     * @post each arena's node_ids name what they named in the other.
     */
    void swap(
        DNodeArena& _other
    ) D_NOEXCEPT
    {
        m_nodes.swap(_other.m_nodes);

        std::swap(m_free_head,
                  _other.m_free_head);
        std::swap(m_live_count,
                  _other.m_live_count);
        std::swap(m_next_stable_id,
                  _other.m_next_stable_id);

        return;
    }

    /**
     * @brief The backing vector's allocator.
     *
     * @return a copy of it.
     */
    allocator_type get_allocator() const D_NOEXCEPT
    {
        return m_nodes.get_allocator();
    }

    // the raw storage, for serialization and other advanced use: a slot per
    // node, live or dead, in id order
    const arena_storage& storage() const D_NOEXCEPT
    {
        return m_nodes;
    }

    arena_storage& storage() D_NOEXCEPT
    {
        return m_nodes;
    }

    /**
     * @brief Whether two arenas are equal in everything a caller can
     *        observe: their nodes (DArenaNode's operator==), their live
     *        counts, and what the next allocation does (the free list's head
     *        and the next stable id).
     *
     * @note equivalent, below, asks only whether they hold the same forest.
     *
     * @param[in] _a  an arena.
     * @param[in] _b  another.
     * @return `true` when they are equal.
     */
    friend
    bool operator==(
        const DNodeArena& _a,
        const DNodeArena& _b
    )
    {
        return ( (_a.m_live_count == _b.m_live_count)         &&
                 (_a.m_free_head == _b.m_free_head)           &&
                 (_a.m_next_stable_id == _b.m_next_stable_id) &&
                 (_a.m_nodes == _b.m_nodes) );
    }

    /**
     * @brief Whether two arenas differ: the negation of operator==.
     *
     * @param[in] _a  an arena.
     * @param[in] _b  another.
     * @return `true` when they differ.
     */
    friend
    bool operator!=(
        const DNodeArena& _a,
        const DNodeArena& _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Whether two arenas hold the same forest: the same trees, each
     *        with equal payloads node for node and its children in the same
     *        order (for a binary policy, on the same sides), wherever the
     *        nodes sit.
     *
     * @note Slots, stable ids, versions and the free list are ignored, as
     *       operator== does not ignore them. Trees match one to one in any
     *       order. O(nodes) when each arena holds one tree; r trees cost at
     *       most r tree comparisons each.
     *
     * @param[in] _a  an arena.
     * @param[in] _b  another.
     * @return `true` when they hold the same forest.
     */
    friend
    bool equivalent(
        const DNodeArena& _a,
        const DNodeArena& _b
    )
    {
        // a different number of nodes is a different forest
        if (_a.size() != _b.size())
        {
            return false;
        }

        const std::vector<DNodeId> roots_a = _a.forest_roots();
        const std::vector<DNodeId> roots_b = _b.forest_roots();

        // a different number of trees is a different forest
        if (roots_a.size() != roots_b.size())
        {
            return false;
        }

        // equal trees form classes, so a greedy one-to-one match is exact
        std::vector<bool> taken(roots_b.size(),
                                false);

        // each tree of _a takes an equal tree of _b, or there is none
        for (DNodeId root_a : roots_a)
        {
            bool found = false;

            // the first equal tree of _b not yet taken
            for (std::size_t at = 0; (!found) && (at < roots_b.size()); ++at)
            {
                found = ( (!taken[at]) &&
                          (same_tree(_a,
                                     root_a,
                                     _b,
                                     roots_b[at])) );
                taken[at] = ( (taken[at]) ||
                              (found) );
            }

            // a tree of _a with no equal in _b
            if (!found)
            {
                return false;
            }
        }

        return true;
    }

protected:
    /**
     * @brief The heads of the forest's trees: the live nodes no live node
     *        links to through a forward link (first child, next sibling,
     *        left, right), in slot order; a chain of top-level siblings
     *        counts as one tree.
     *
     * @return the heads' ids.
     */
    std::vector<DNodeId> forest_roots() const
    {
        const std::size_t count = m_nodes.size();
        std::vector<bool> linked(count,
                                 false);

        // every forward link of every live node marks its target
        for (std::size_t at = 0; at < count; ++at)
        {
            // a live node's forward links
            if (m_nodes[at].alive)
            {
                m_mark_forward_links(m_nodes[at],
                                     linked);
            }
        }

        std::vector<DNodeId> roots;

        // the live nodes nothing links to
        for (std::size_t at = 0; at < count; ++at)
        {
            // a head of a tree
            if ( (m_nodes[at].alive) &&
                 (!linked[at]) )
            {
                roots.push_back(static_cast<DNodeId>(at));
            }
        }

        return roots;
    }

    /**
     * @brief Appends a node and every node below it through the left and
     *        right links, breadth first: collect_subtree's walk for a binary
     *        policy.
     *
     * @param[in]  _root  the node.
     * @param[out] _out   the ids, appended.
     */
    void m_collect_binary_subtree(
        DNodeId               _root,
        std::vector<DNodeId>& _out
    ) const
    {
        D_STATIC_ASSERT(( link_policy::has_left &&
                          link_policy::has_right ),
                        "m_collect_binary_subtree: needs the left and right "
                        "links");

        std::size_t scan = _out.size();

        _out.push_back(_root);

        // breadth first: each node collected, then its two children
        while (scan < _out.size())
        {
            const node_type& node = m_nodes[_out[scan]];

            // the left child
            if (node.left() != null_node)
            {
                _out.push_back(node.left());
            }

            // the right child
            if (node.right() != null_node)
            {
                _out.push_back(node.right());
            }

            ++scan;
        }

        return;
    }

    /**
     * @brief Whether the tree at `_x` in `_a` and the tree at `_y` in `_b`
     *        have equal payloads node for node, with every forward link
     *        present in both or absent in both.
     *
     * @note Iterative, so a deep tree costs no stack.
     *
     * @param[in] _a  an arena.
     * @param[in] _x  a node of it.
     * @param[in] _b  another arena.
     * @param[in] _y  a node of that.
     * @return `true` when the trees are equal.
     */
    static
    bool same_tree(
        const DNodeArena& _a,
        DNodeId           _x,
        const DNodeArena& _b,
        DNodeId           _y
    )
    {
        std::vector<std::pair<DNodeId, DNodeId>> work(
            1,
            std::pair<DNodeId, DNodeId>(_x,
                                        _y));

        // each pair of nodes to compare, until none is left
        while (!work.empty())
        {
            const std::pair<DNodeId, DNodeId> pair = work.back();

            work.pop_back();

            const node_type& node_a = _a.m_nodes[pair.first];
            const node_type& node_b = _b.m_nodes[pair.second];

            // the payloads, then every forward link of the pair
            if ( (!(node_a.data() == node_b.data())) ||
                 (!m_follow_forward_links(node_a,
                                          node_b,
                                          work)) )
            {
                return false;
            }
        }

        return true;
    }

private:
    /**
     * @brief Takes a slot for a new node: the free list's head, or a new
     *        slot at the end of the storage.
     *
     * @return the slot's id, its node alive, unlinked and at version 0.
     */
    DNodeId m_acquire_slot()
    {
        const DNodeId id = (m_free_head != null_node)
            ? m_free_head
            : static_cast<DNodeId>(m_nodes.size());

        // a free slot is recycled; otherwise the storage grows by one
        if (m_free_head != null_node)
        {
            node_type& node = m_nodes[id];

            m_free_head = node.m_free_next;

            node.reset_links();
            node.m_free_next = null_node;
            node.version     = 0;
        }
        else
        {
            m_nodes.emplace_back();
        }

        m_nodes[id].alive = true;
        ++m_live_count;

        return id;
    }

    /**
     * @brief Gives a slot back: marks it dead, unlinks it and pushes it on
     *        the free list; m_acquire_slot's inverse.
     *
     * @param[in] _id  a slot whose payload is already gone.
     */
    void m_release_slot(
        DNodeId _id
    ) D_NOEXCEPT
    {
        node_type& node = m_nodes[_id];

        node.alive       = false;
        node.m_free_next = m_free_head;
        node.reset_links();

        m_free_head = _id;
        --m_live_count;

        return;
    }

    /**
     * @brief Makes the payload of the slot m_acquire_slot just gave.
     *
     * @param[in] _id     the slot.
     * @param[in] _value  the payload's source, forwarded.
     * @post if the construction throws, the slot is given back before the
     *       exception goes on, so a failed allocate leaves no live node.
     */
    template<typename Value>
    void m_fill_slot(
        DNodeId _id,
        Value&& _value
    )
    {
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
        try
        {
            m_nodes[_id].emplace_payload(std::forward<Value>(_value));
        }
        catch (...)
        {
            m_release_slot(_id);

            throw;
        }
#else
        m_nodes[_id].emplace_payload(std::forward<Value>(_value));
#endif  // D_ENV_CPP98_HAS_EXCEPTION

        return;
    }

    /**
     * @brief set_left's and set_right's work, the side given by its link
     *        index: the node on that side, if any, is unlinked from the
     *        parent, and the child, unless null_node, takes its place.
     *
     * @param[in] _parent  the parent.
     * @param[in] _child   the child, or null_node.
     * @param[in] _side    the side's link index.
     */
    void m_set_side(
        DNodeId     _parent,
        DNodeId     _child,
        std::size_t _side
    ) D_NOEXCEPT
    {
        node_type&    parent = m_nodes[_parent];
        const DNodeId old    = parent.m_links[_side];

        assert(_parent != _child);

        // the side's old child becomes a root
        if (old != null_node)
        {
            parent.m_links[_side] = null_node;
            m_set_parent_if(m_nodes[old],
                            null_node);
        }

        // the new child, linked to its parent
        if (_child != null_node)
        {
            parent.m_links[_side] = _child;
            m_set_parent_if(m_nodes[_child],
                            _parent);
        }

        return;
    }

    /**
     * @brief detach's work under a binary policy: the parent's left or
     *        right, whichever holds the node, is cleared.
     *
     * @note Without a parent link, one pass over the live nodes finds the
     *       parent.
     *
     * @param[in] _id  the node.
     */
    void m_detach_binary(
        DNodeId _id
    ) D_NOEXCEPT
    {
        DNodeId parent_id = null_node;

        // the parent from the node's own link, or by a scan
        if constexpr (link_policy::has_parent)
        {
            parent_id = m_nodes[_id].parent();
        }
        else
        {
            // the live node whose left or right names the node
            for (std::size_t index = 0; index < m_nodes.size(); ++index)
            {
                const node_type& candidate = m_nodes[index];

                // a live node holding the node on a side
                if ( (candidate.alive) &&
                     ( (candidate.left() == _id) ||
                       (candidate.right() == _id) ) )
                {
                    parent_id = static_cast<DNodeId>(index);

                    break;
                }
            }
        }

        // the parent's side that held the node, cleared
        if (parent_id != null_node)
        {
            node_type& parent = m_nodes[parent_id];

            // left or right
            if (parent.left() == _id)
            {
                parent.m_links[link_policy::left_idx] = null_node;
            }
            else if (parent.right() == _id)
            {
                parent.m_links[link_policy::right_idx] = null_node;
            }
        }

        m_set_parent_if(m_nodes[_id],
                        null_node);

        return;
    }

    /**
     * @brief detach's work under a list policy: the node's parent and
     *        siblings let go of it, as fast as the policy lets them.
     *
     * @param[in] _id  the node.
     */
    void m_detach_listed(
        DNodeId _id
    )
    {
        // whoever links to the node lets go of it, as fast as the policy lets
        if constexpr (!link_policy::has_parent)
        {
            m_detach_unparented(_id);
        }
        else if constexpr (link_policy::has_prev_sibling)
        {
            m_detach_linked(_id);
        }
        else
        {
            const DNodeId parent = m_nodes[_id].parent();

            // a node with a parent is found among its siblings
            if (parent != null_node)
            {
                m_detach_child_linear(parent,
                                      _id);
            }
        }

        node_type& node = m_nodes[_id];

        m_set_next_sibling(node,
                           null_node);
        m_set_prev_sibling_if(node,
                              null_node);
        m_set_parent_if(node,
                        null_node);

        return;
    }

    // the link setters: each writes a link at its policy index; an _if
    // setter does nothing where the policy lacks its link
    static
    void m_set_first_child(
        node_type& _node,
        DNodeId    _target
    ) D_NOEXCEPT
    {
        _node.m_links[link_policy::first_child_idx] = _target;

        return;
    }

    static
    void m_set_next_sibling(
        node_type& _node,
        DNodeId    _target
    ) D_NOEXCEPT
    {
        _node.m_links[link_policy::next_sibling_idx] = _target;

        return;
    }

    static
    void m_set_last_child_if(
        node_type& _node,
        DNodeId    _target
    ) D_NOEXCEPT
    {
        // a policy with the link
        if constexpr (link_policy::has_last_child)
        {
            _node.m_links[link_policy::last_child_idx] = _target;
        }

        return;
    }

    static
    void m_set_prev_sibling_if(
        node_type& _node,
        DNodeId    _target
    ) D_NOEXCEPT
    {
        // a policy with the link
        if constexpr (link_policy::has_prev_sibling)
        {
            _node.m_links[link_policy::prev_sibling_idx] = _target;
        }

        return;
    }

    static
    void m_set_parent_if(
        node_type& _node,
        DNodeId    _target
    ) D_NOEXCEPT
    {
        // a policy with the link
        if constexpr (link_policy::has_parent)
        {
            _node.m_links[link_policy::parent_idx] = _target;
        }

        return;
    }

    /**
     * @brief A node's last child: its last-child link where the policy has
     *        one, the end of its children otherwise.
     *
     * @param[in] _parent  the node.
     * @return the last child, or null_node.
     */
    DNodeId m_find_last_child(
        DNodeId _parent
    ) const D_NOEXCEPT
    {
        // the link, where there is one
        if constexpr (link_policy::has_last_child)
        {
            return m_nodes[_parent].last_child();
        }
        else
        {
            DNodeId last = null_node;

            // the children, to the end
            for (DNodeId child = m_nodes[_parent].first_child();
                 child != null_node;
                 child = m_nodes[child].next_sibling())
            {
                last = child;
            }

            return last;
        }
    }

    /**
     * @brief The node that names another through a parent-side link, its
     *        first-child or last-child link: the node's parent, when the
     *        policy has a parent link; otherwise the live node whose link it
     *        is, found in O(nodes), since nothing on the node names it.
     *
     * @param[in] _id    the node.
     * @param[in] _link  the parent-side link: the policy's first_child_idx
     *                   or last_child_idx.
     * @return that node, or null_node when no node links to `_id` there.
     */
    DNodeId m_link_owner(
        DNodeId     _id,
        std::size_t _link
    ) const D_NOEXCEPT
    {
        // the parent link says at once
        if constexpr (link_policy::has_parent)
        {
            static_cast<void>(_link);

            return m_nodes[_id].parent();
        }
        else
        {
            DNodeId owner = null_node;

            // every live node, for the one whose link names `_id`
            for (std::size_t at = 0; at < m_nodes.size(); ++at)
            {
                // a live node that links to it there
                if ( (m_nodes[at].alive) &&
                     (m_nodes[at].m_links[_link] == _id) )
                {
                    owner = static_cast<DNodeId>(at);
                }
            }

            return owner;
        }
    }

    /**
     * @brief Lets the node's neighbours go of it, in O(1), with its parent
     *        and previous-sibling links.
     *
     * @param[in] _id  the node.
     */
    void m_detach_linked(
        DNodeId _id
    ) D_NOEXCEPT
    {
        const node_type& node   = m_nodes[_id];
        const DNodeId    parent = node.parent();
        const DNodeId    prev   = node.prev_sibling();
        const DNodeId    next   = node.next_sibling();

        // the previous sibling, or the parent, skips to the next
        if (prev != null_node)
        {
            m_set_next_sibling(m_nodes[prev],
                               next);
        }
        else if (parent != null_node)
        {
            m_set_first_child(m_nodes[parent],
                              next);
        }

        // the next sibling, or the parent, goes back to the previous
        if (next != null_node)
        {
            m_set_prev_sibling_if(m_nodes[next],
                                  prev);
        }
        else if (parent != null_node)
        {
            m_set_last_child_if(m_nodes[parent],
                                prev);
        }

        return;
    }

    /**
     * @brief Lets a parent's children go of one of them, in O(children),
     *        for a policy without a previous-sibling link.
     *
     * @param[in] _parent_id  the parent.
     * @param[in] _child_id   the child.
     */
    void m_detach_child_linear(
        DNodeId _parent_id,
        DNodeId _child_id
    ) D_NOEXCEPT
    {
        node_type&    parent_node = m_nodes[_parent_id];
        const DNodeId first       = parent_node.first_child();
        const DNodeId next        = m_nodes[_child_id].next_sibling();

        // the parent skips to the next child, or the child's predecessor does
        if (first == _child_id)
        {
            m_set_first_child(parent_node,
                              next);
        }
        else
        {
            DNodeId prev = first;

            // the predecessor
            while ( (prev != null_node) &&
                    (m_nodes[prev].next_sibling() != _child_id) )
            {
                prev = m_nodes[prev].next_sibling();
            }

            // a predecessor found skips the child
            if (prev != null_node)
            {
                m_set_next_sibling(m_nodes[prev],
                                   next);
            }
        }

        // a last-child link that named the child names the new last one,
        // found by walking: the link itself still names the child
        if constexpr (link_policy::has_last_child)
        {
            // the child was the last one
            if (parent_node.last_child() == _child_id)
            {
                DNodeId last = null_node;

                // the children that remain, to the end
                for (DNodeId child = parent_node.first_child();
                     child != null_node;
                     child = m_nodes[child].next_sibling())
                {
                    last = child;
                }

                m_set_last_child_if(parent_node,
                                    last);
            }
        }

        return;
    }

    /**
     * @brief Lets go of a node in O(nodes), for a policy without a parent
     *        link: one pass finds its previous sibling, the node whose first
     *        child it is and, with a last-child link, the node whose last
     *        child it is.
     *
     * @param[in] _child_id  the node.
     */
    void m_detach_unparented(
        DNodeId _child_id
    ) D_NOEXCEPT
    {
        const DNodeId next       = m_nodes[_child_id].next_sibling();
        DNodeId       prev       = null_node;
        DNodeId       head_owner = null_node;
        DNodeId       tail_owner = null_node;

        // every other live node, for the links that name the child
        for (std::size_t at = 0; at < m_nodes.size(); ++at)
        {
            const node_type& node = m_nodes[at];
            const DNodeId    id   = static_cast<DNodeId>(at);

            // a dead slot, or the child itself, links to nothing that counts
            if ( (!node.alive) ||
                 (id == _child_id) )
            {
                continue;
            }

            prev       = (node.next_sibling() == _child_id)
                ? id
                : prev;
            head_owner = (node.first_child() == _child_id)
                ? id
                : head_owner;

            // the owner of the last-child link, where there is one
            if constexpr (link_policy::has_last_child)
            {
                tail_owner = (node.last_child() == _child_id)
                    ? id
                    : tail_owner;
            }
        }

        // the previous sibling, or the parent, skips to the next
        if (prev != null_node)
        {
            m_set_next_sibling(m_nodes[prev],
                               next);
        }
        else if (head_owner != null_node)
        {
            m_set_first_child(m_nodes[head_owner],
                              next);
        }

        // the next sibling goes back to the previous
        if (next != null_node)
        {
            m_set_prev_sibling_if(m_nodes[next],
                                  prev);
        }

        // the parent's last child becomes the previous sibling
        if (tail_owner != null_node)
        {
            m_set_last_child_if(m_nodes[tail_owner],
                                prev);
        }

        return;
    }

    /**
     * @brief Marks the target of each forward link of a node.
     *
     * @param[in]     _node    the node, alive.
     * @param[in,out] _linked  a flag per slot.
     */
    static
    void m_mark_forward_links(
        const node_type&   _node,
        std::vector<bool>& _linked
    )
    {
        // each forward link the policy has
        if constexpr (link_policy::has_first_child)
        {
            m_mark_linked(_linked,
                          _node.first_child());
        }

        if constexpr (link_policy::has_next_sibling)
        {
            m_mark_linked(_linked,
                          _node.next_sibling());
        }

        if constexpr (link_policy::has_left)
        {
            m_mark_linked(_linked,
                          _node.left());
        }

        if constexpr (link_policy::has_right)
        {
            m_mark_linked(_linked,
                          _node.right());
        }

        return;
    }

    /**
     * @brief Marks a node as the target of a forward link.
     *
     * @param[in,out] _linked  a flag per slot.
     * @param[in]     _id      the target, or null_node, which marks nothing.
     */
    static
    void m_mark_linked(
        std::vector<bool>& _linked,
        DNodeId            _id
    )
    {
        // null_node is no node
        if (_id != null_node)
        {
            _linked[static_cast<std::size_t>(_id)] = true;
        }

        return;
    }

    /**
     * @brief Follows every forward link of a pair of nodes, queueing each
     *        pair of targets to compare.
     *
     * @param[in]     _a     a node.
     * @param[in]     _b     the node it is compared with.
     * @param[in,out] _work  the pairs still to compare.
     * @return `false` when one node has a link the other lacks.
     */
    static
    bool m_follow_forward_links(
        const node_type&                          _a,
        const node_type&                          _b,
        std::vector<std::pair<DNodeId, DNodeId>>& _work
    )
    {
        bool same = true;

        // each forward link the policy has
        if constexpr (link_policy::has_first_child)
        {
            same = ( (same) &&
                     (m_follow(_work,
                               _a.first_child(),
                               _b.first_child())) );
        }

        if constexpr (link_policy::has_next_sibling)
        {
            same = ( (same) &&
                     (m_follow(_work,
                               _a.next_sibling(),
                               _b.next_sibling())) );
        }

        if constexpr (link_policy::has_left)
        {
            same = ( (same) &&
                     (m_follow(_work,
                               _a.left(),
                               _b.left())) );
        }

        if constexpr (link_policy::has_right)
        {
            same = ( (same) &&
                     (m_follow(_work,
                               _a.right(),
                               _b.right())) );
        }

        return same;
    }

    /**
     * @brief Follows one forward link of a pair of nodes: both absent is a
     *        match, one absent is not, and both present queues the pair.
     *
     * @param[in,out] _work  the pairs still to compare.
     * @param[in]     _x     the link of one node.
     * @param[in]     _y     the link of the other.
     * @return `false` when exactly one is absent.
     */
    static
    bool m_follow(
        std::vector<std::pair<DNodeId, DNodeId>>& _work,
        DNodeId                                    _x,
        DNodeId                                    _y
    )
    {
        // one absent, the other present
        if ( (_x == null_node) != (_y == null_node) )
        {
            return false;
        }

        // both present: the pair is compared in turn
        if (_x != null_node)
        {
            _work.emplace_back(_x,
                               _y);
        }

        return true;
    }

    arena_storage    m_nodes;           // a slot per node, live or dead
    DNodeId          m_free_head;       // the free list's head, or null_node
    size_type        m_live_count;      // the live nodes
    re_std::uint64_t m_next_stable_id;  // the identity the next node takes
};


//==============================================================================
// 5.  ALIASES
//==============================================================================

// 5.1    Preset arenas
//------------------------------------------------------------------------------
// DDefaultArena
//   type: an arena with the full n-ary links, O(1) in everything: the
// original arena's layout.
template<typename Payload>
using DDefaultArena = DNodeArena<Payload, DFullNaryLinkPolicy>;

// default_arena
//   type: DDefaultArena's old name, until 0.9.0-rc.1.
template<typename Payload>
using default_arena = DDefaultArena<Payload>;

// DLcrsArena
//   type: an arena with the two left-child/right-sibling links: the
// smallest node.
template<typename Payload>
using DLcrsArena = DNodeArena<Payload, DLcrsLinkPolicy>;

// lcrs_arena
//   type: DLcrsArena's old name, until 0.9.0-rc.1.
template<typename Payload>
using lcrs_arena = DLcrsArena<Payload>;

// DParentedArena
//   type: an arena with left-child/right-sibling links and a parent link.
template<typename Payload>
using DParentedArena = DNodeArena<Payload, DParentedLcrsLinkPolicy>;

// parented_arena
//   type: DParentedArena's old name, until 0.9.0-rc.1.
template<typename Payload>
using parented_arena = DParentedArena<Payload>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_CONTAINER_ARENA_HPP
