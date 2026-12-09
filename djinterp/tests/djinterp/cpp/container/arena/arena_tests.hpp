/*******************************************************************************
* djinterp [cpp][container]                                      arena_tests.hpp
*
* The container arena's suite, the floor suite: arena.hpp, arena_traits.hpp
* and arena_concepts.hpp, and tree/'s arena_tree.hpp, arena_tree_traits.hpp
* and arena_tree_concepts.hpp, a block each, tree/'s traits and concepts
* sharing one. Two faces, chosen by DTEST_SPEC_MODE: normal mode, the section
* files', has the fixtures; spec mode, the runner's, has arena_spec(). Each
* section includes its own header and nothing else of the arena, so every
* header is compiled alone.
*   The section files that define the tests:
*     arena_tests_links.cpp        - arena.hpp 1 and 2: ids and policies
*     arena_tests_node.cpp         - arena.hpp 3: DArenaNode
*     arena_tests_arena.cpp        - arena.hpp 4: DNodeArena
*     arena_tests_traits.cpp       - arena_traits.hpp
*     arena_tests_concepts.cpp     - arena_concepts.hpp (C++20)
*     arena_tests_tree.cpp         - tree/arena_tree.hpp
*     arena_tests_tree_traits.cpp  - tree/arena_tree_traits.hpp and
*                                    tree/arena_tree_concepts.hpp
*
*
* path:      /tests/djinterp/cpp/container/arena/arena_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHECKS
    ------
2.  FIXTURES
    --------
    1.  Payloads
    2.  Structural look-alikes
3.  TESTS
    -----
    1.  The links
    2.  The node
    3.  The arena
    4.  The traits
    5.  The concepts
    6.  The tree
    7.  The tree's traits and concepts
4.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_CPP_CONTAINER_ARENA_TESTS_HPP
#define DJINTERP_TESTS_CPP_CONTAINER_ARENA_TESTS_HPP 1

// std
#include <cstdio>  // std::printf
#ifndef DTEST_SPEC_MODE
    #include <memory>  // std::unique_ptr
#endif  // DTEST_SPEC_MODE
// djinterp
#include <djinterp/cpp/djinterp.hpp>  // framework root
#include <djinterp/env/env.h>         // D_ENV_PP_VARIADIC_QUIET_BEGIN, _END
#ifdef DTEST_SPEC_MODE
    #include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec
#endif  // DTEST_SPEC_MODE


// the name ::djinterp::test exists in both faces, for the dt alias below
NS_DJINTERP
NS_TEST
NS_END  // test
NS_END  // djinterp


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  CHECKS
//==============================================================================


// dt
//   namespace: DTest's entities, djinterp::test.
namespace dt = ::djinterp::test;

/**
 * @brief Routes one D_AN_CHECK: prints the expression that failed and where
 *        it is, and hands the condition back.
 *
 * @param[in] _condition   the condition's value.
 * @param[in] _expression  the condition's text.
 * @param[in] _file        the file the check is in.
 * @param[in] _line        the line the check is on.
 * @return `_condition`.
 */
inline
bool
arena_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    // a failure is printed
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n",
                    _file,
                    _line,
                    _expression);
    }

    return _condition;
}

D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_AN_CHECK
//   macro: fails the current test, returning false from the predicate it is
// in, unless the condition holds, and prints the expression that failed. A
// macro, so the text and the place are the caller's; variadic, so a
// condition may hold top-level commas. AN, the suite's letters, keeps the
// name apart from the other suites' checks.
#define D_AN_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::arena_check((__VA_ARGS__),                  \
                                              #__VA_ARGS__,                   \
                                              __FILE__,                       \
                                              __LINE__))                      \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 2.  FIXTURES
//==============================================================================
#ifndef DTEST_SPEC_MODE


// 2.1    Payloads
//------------------------------------------------------------------------------
// DAnPayload
//   struct: a small payload with equality, for the node and arena tests.
struct DAnPayload
{
    /**
     * @brief Whether two payloads hold the same value.
     *
     * @param[in] _a  a payload.
     * @param[in] _b  another.
     * @return `true` when they do.
     */
    friend
    bool operator==(
        const DAnPayload& _a,
        const DAnPayload& _b
    )
    {
        return (_a.m_value == _b.m_value);
    }

    int m_value;  // the value
};

// DAnCounted
//   struct: a payload with no default constructor that counts its live
// instances, so a test sees the moment one is made or destroyed.
struct DAnCounted
{
    /**
     * @brief How many DAnCounted exist now.
     *
     * @return the count, which the constructors and the destructor keep.
     */
    static
    int& live()
    {
        static int count = 0;

        return count;
    }

    /**
     * @brief Makes a payload holding a value.
     *
     * @param[in] _value  the value.
     */
    explicit
    DAnCounted(
        int _value
    )
        : m_value(_value)
    {
        ++live();
    }

    /**
     * @brief Copies a payload.
     *
     * @param[in] _other  the payload.
     */
    DAnCounted(
        const DAnCounted& _other
    )
        : m_value(_other.m_value)
    {
        ++live();
    }

    /**
     * @brief As the copy: a moved-from payload still counts until it is
     *        destroyed.
     *
     * @param[in] _other  the payload.
     */
    DAnCounted(
        DAnCounted&& _other
    ) D_NOEXCEPT
        : m_value(_other.m_value)
    {
        ++live();
    }

    DAnCounted& operator=(
        const DAnCounted& _other
    ) = default;

    DAnCounted& operator=(
        DAnCounted&& _other
    ) = default;

    /**
     * @brief Destroys the payload, which the count notes.
     */
    ~DAnCounted()
    {
        --live();
    }

    /**
     * @brief Whether two payloads hold the same value.
     *
     * @param[in] _a  a payload.
     * @param[in] _b  another.
     * @return `true` when they do.
     */
    friend
    bool operator==(
        const DAnCounted& _a,
        const DAnCounted& _b
    )
    {
        return (_a.m_value == _b.m_value);
    }

    int m_value;  // the value
};

// DAnMoveOnly
//   struct: movable but not copyable: still a payload.
struct DAnMoveOnly
{
    std::unique_ptr<int> m_pointer;  // what makes it move-only
};

// DAnImmovable
//   struct: neither copyable nor movable: not a payload.
struct DAnImmovable
{
    DAnImmovable() = default;

private:
    D_DELETED_FN(DAnImmovable(const DAnImmovable& _other))

    D_DELETED_FN(DAnImmovable(DAnImmovable&& _other))
};

// DAnIndestructible
//   struct: its destructor is deleted: not a payload.
struct DAnIndestructible
{
private:
    D_DELETED_FN(~DAnIndestructible())
};

// 2.2    Structural look-alikes
//------------------------------------------------------------------------------
// DAnArenaLike
//   struct: the three things is_arena asks for, payload_type, link_policy and
// an index operator, and nothing else of DNodeArena's.
struct DAnArenaLike
{
    using payload_type = int;
    using link_policy  = int;

    /**
     * @brief Indexes nothing: the operator's existence is what is_arena asks
     *        for.
     *
     * @param[in] _id  a node; unused.
     * @return 0.
     */
    int operator[](
        unsigned _id
    ) const
    {
        static_cast<void>(_id);

        return 0;
    }
};

// DAnRootedLike
//   struct: DAnArenaLike with root() and has_root(): the arena tree
// protocol, by structure alone.
struct DAnRootedLike : public DAnArenaLike
{
    // the root: always the first slot, and never there
    unsigned root() const
    {
        return 0;
    }

    bool has_root() const
    {
        return false;
    }
};

// DAnNodeLike
//   struct: the five members is_arena_node asks for. Its fields keep the
// protocol's names, stable_id and alive, since those are what is asked.
struct DAnNodeLike
{
    using payload_type = int;
    using link_policy  = int;

    static D_CONSTEXPR_VAR unsigned num_links = 0;

    unsigned long long stable_id;  // the protocol's identity field
    bool               alive;      // the protocol's liveness field
};


#endif  // DTEST_SPEC_MODE


//==============================================================================
// 3.  TESTS
//==============================================================================


// 3.1    The links
//------------------------------------------------------------------------------
// arena.hpp 1 and 2: the node ids, the link flags and the link policies
bool
tests_arena_node_id();

bool
tests_arena_link_flags();

bool
tests_arena_link_policy_presets();

bool
tests_arena_link_policy_indices();

// 3.2    The node
//------------------------------------------------------------------------------
// arena.hpp 3: DArenaNode
bool
tests_arena_node_default_state();

bool
tests_arena_node_constructed_state();

bool
tests_arena_node_links();

bool
tests_arena_node_equality();

bool
tests_arena_node_payload_lifetime();

// 3.3    The arena
//------------------------------------------------------------------------------
// arena.hpp 4: DNodeArena
bool
tests_arena_construction();

bool
tests_arena_allocation();

bool
tests_arena_free_list();

bool
tests_arena_append_prepend();

bool
tests_arena_insert();

bool
tests_arena_insert_unparented();

bool
tests_arena_detach_linked();

bool
tests_arena_detach_unparented();

bool
tests_arena_move_subtree();

bool
tests_arena_collection_and_depth();

bool
tests_arena_traversal();

bool
tests_arena_identity();

bool
tests_arena_clear_and_swap();

bool
tests_arena_equality();

bool
tests_arena_equivalence();

bool
tests_arena_payload_lifetime();

bool
tests_arena_binary_links();

// 3.4    The traits
//------------------------------------------------------------------------------
// arena_traits.hpp
bool
tests_arena_traits_payload();

bool
tests_arena_traits_link_policy();

bool
tests_arena_traits_node();

bool
tests_arena_traits_arena();

bool
tests_arena_traits_class();

// 3.5    The concepts
//------------------------------------------------------------------------------
// arena_concepts.hpp
bool
tests_arena_concepts_payload_and_policy();

bool
tests_arena_concepts_node_and_arena();

// 3.6    The tree
//------------------------------------------------------------------------------
// tree/arena_tree.hpp
bool
tests_arena_tree_root();

bool
tests_arena_tree_add();

bool
tests_arena_tree_remove();

bool
tests_arena_tree_remove_subtree();

bool
tests_arena_tree_clear_swap_equality();

bool
tests_arena_tree_equivalence();

bool
tests_arena_tree_aliases();

bool
tests_arena_tree_binary();

// 3.7    The tree's traits and concepts
//------------------------------------------------------------------------------
// tree/arena_tree_traits.hpp and tree/arena_tree_concepts.hpp
bool
tests_arena_tree_traits_identity();

bool
tests_arena_tree_traits_methods();

bool
tests_arena_tree_traits_navigation();

bool
tests_arena_tree_traits_class();

bool
tests_arena_tree_concepts();


//==============================================================================
// 4.  SPEC
//==============================================================================
#ifdef DTEST_SPEC_MODE


// 4.1    The provider
//------------------------------------------------------------------------------
/**
 * @brief The suite's description, which the runner hands to DTest: a block
 *        per section file, a row per test.
 *
 * @return the spec.
 */
inline
dt::DModuleSpec
arena_spec()
{
    return dt::DModuleSpec{
        "arena",
        "container/arena/: the node ids, the link flags and policies, "
        "DArenaNode, DNodeArena, their traits and concepts, and the arena "
        "tree with its traits and concepts.",
        {
            dt::DBlockSpec{
                "links",
                "arena.hpp 1 and 2: the node ids, the flags, the policy "
                "generator and the presets.",
                {
                    { "tests_arena_node_id",
                      "DNodeId is 32 bits, null_node is no node, and node_id "
                      "is DNodeId's old name.",
                      &tests_arena_node_id },
                    { "tests_arena_link_flags",
                      "The seven link flags are distinct single bits.",
                      &tests_arena_link_flags },
                    { "tests_arena_link_policy_presets",
                      "Each preset has the links its name says, and only "
                      "those.",
                      &tests_arena_link_policy_presets },
                    { "tests_arena_link_policy_indices",
                      "Present links take sequential indices in flag order; "
                      "absent ones read std::size_t(-1).",
                      &tests_arena_link_policy_indices },
                }
            },
            dt::DBlockSpec{
                "node",
                "arena.hpp 3: DArenaNode.",
                {
                    { "tests_arena_node_default_state",
                      "A default node is dead, unlinked and anonymous.",
                      &tests_arena_node_default_state },
                    { "tests_arena_node_constructed_state",
                      "A constructed node is live, version 1, unlinked.",
                      &tests_arena_node_constructed_state },
                    { "tests_arena_node_links",
                      "Links by index and by name; children and leaves; "
                      "reset.",
                      &tests_arena_node_links },
                    { "tests_arena_node_equality",
                      "Nodes compare their observable state.",
                      &tests_arena_node_equality },
                    { "tests_arena_node_payload_lifetime",
                      "A node makes and destroys its payload; a dead one "
                      "holds none, so a payload needs no default "
                      "constructor.",
                      &tests_arena_node_payload_lifetime },
                }
            },
            dt::DBlockSpec{
                "arena",
                "arena.hpp 4: DNodeArena.",
                {
                    { "tests_arena_construction",
                      "A new arena is empty, with stable ids from 1.",
                      &tests_arena_construction },
                    { "tests_arena_allocation",
                      "Allocation assigns slots, stable ids and version 1.",
                      &tests_arena_allocation },
                    { "tests_arena_free_list",
                      "A freed slot is reused first, with a fresh identity.",
                      &tests_arena_free_list },
                    { "tests_arena_append_prepend",
                      "append_child and prepend_child keep every link.",
                      &tests_arena_append_prepend },
                    { "tests_arena_insert",
                      "insert_after and insert_before keep every link.",
                      &tests_arena_insert },
                    { "tests_arena_insert_unparented",
                      "Without a parent link, an insertion at either end "
                      "still moves the parent's end links.",
                      &tests_arena_insert_unparented },
                    { "tests_arena_detach_linked",
                      "detach with a parent link unlinks and keeps the "
                      "subtree.",
                      &tests_arena_detach_linked },
                    { "tests_arena_detach_unparented",
                      "detach without a parent link unlinks correctly.",
                      &tests_arena_detach_unparented },
                    { "tests_arena_move_subtree",
                      "move_subtree re-parents a whole subtree.",
                      &tests_arena_move_subtree },
                    { "tests_arena_collection_and_depth",
                      "Subtree, children, ancestors, depth and child count.",
                      &tests_arena_collection_and_depth },
                    { "tests_arena_traversal",
                      "Depth-first is pre-order, breadth-first by level.",
                      &tests_arena_traversal },
                    { "tests_arena_identity",
                      "Versions, stable ids and the next id.",
                      &tests_arena_identity },
                    { "tests_arena_clear_and_swap",
                      "clear resets everything; swap exchanges everything.",
                      &tests_arena_clear_and_swap },
                    { "tests_arena_equality",
                      "Arenas compare everything a caller can observe.",
                      &tests_arena_equality },
                    { "tests_arena_equivalence",
                      "equivalent(): the same forest, wherever it sits.",
                      &tests_arena_equivalence },
                    { "tests_arena_payload_lifetime",
                      "allocate makes the payload, deallocate destroys it "
                      "at once; a payload that throws leaves the arena as "
                      "it was.",
                      &tests_arena_payload_lifetime },
                    { "tests_arena_binary_links",
                      "set_left, set_right and detach under the binary "
                      "policies, with a parent link and without.",
                      &tests_arena_binary_links },
                }
            },
            dt::DBlockSpec{
                "traits",
                "arena_traits.hpp.",
                {
                    { "tests_arena_traits_payload",
                      "A payload is destructible and movable or copyable.",
                      &tests_arena_traits_payload },
                    { "tests_arena_traits_link_policy",
                      "Link policies, their flags and their link counts.",
                      &tests_arena_traits_link_policy },
                    { "tests_arena_traits_node",
                      "Node detection and the node's two type extractors.",
                      &tests_arena_traits_node },
                    { "tests_arena_traits_arena",
                      "Arena detection, extraction, cross-referencing.",
                      &tests_arena_traits_arena },
                    { "tests_arena_traits_class",
                      "DArenaClass reports each preset's capabilities.",
                      &tests_arena_traits_class },
                }
            },
            dt::DBlockSpec{
                "concepts",
                "arena_concepts.hpp.",
                {
                    { "tests_arena_concepts_payload_and_policy",
                      "The payload and link-policy concepts.",
                      &tests_arena_concepts_payload_and_policy },
                    { "tests_arena_concepts_node_and_arena",
                      "The node, arena and cross-arena concepts.",
                      &tests_arena_concepts_node_and_arena },
                }
            },
            dt::DBlockSpec{
                "tree",
                "tree/arena_tree.hpp.",
                {
                    { "tests_arena_tree_root",
                      "Root tracking: create, query, set.",
                      &tests_arena_tree_root },
                    { "tests_arena_tree_add",
                      "add_child, add_child_first and add_sibling_after.",
                      &tests_arena_tree_add },
                    { "tests_arena_tree_remove",
                      "remove takes one node and orphans its children.",
                      &tests_arena_tree_remove },
                    { "tests_arena_tree_remove_subtree",
                      "remove_subtree frees the whole subtree, on any "
                      "policy.",
                      &tests_arena_tree_remove_subtree },
                    { "tests_arena_tree_clear_swap_equality",
                      "clear, swap and equality include the root.",
                      &tests_arena_tree_clear_swap_equality },
                    { "tests_arena_tree_equivalence",
                      "equivalent() on a tree also compares the root's tree.",
                      &tests_arena_tree_equivalence },
                    { "tests_arena_tree_aliases",
                      "The four aliases name the four policies.",
                      &tests_arena_tree_aliases },
                    { "tests_arena_tree_binary",
                      "A binary tree links with set_left and set_right, and "
                      "remove and remove_subtree go through both sides.",
                      &tests_arena_tree_binary },
                }
            },
            dt::DBlockSpec{
                "tree traits",
                "tree/arena_tree_traits.hpp and tree/arena_tree_concepts.hpp.",
                {
                    { "tests_arena_tree_traits_identity",
                      "An arena tree is an arena with root() and has_root().",
                      &tests_arena_tree_traits_identity },
                    { "tests_arena_tree_traits_methods",
                      "set_root and create_root are detected.",
                      &tests_arena_tree_traits_methods },
                    { "tests_arena_tree_traits_navigation",
                      "Navigation follows the policy, and a non-arena has "
                      "none.",
                      &tests_arena_tree_traits_navigation },
                    { "tests_arena_tree_traits_class",
                      "DArenaTreeClass reports each alias's capabilities.",
                      &tests_arena_tree_traits_class },
                    { "tests_arena_tree_concepts",
                      "The arena tree concepts.",
                      &tests_arena_tree_concepts },
                }
            },
        }
    };
}


#endif  // DTEST_SPEC_MODE


NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_CONTAINER_ARENA_TESTS_HPP
