/*******************************************************************************
* djinterp [cpp][container]                                 arena_tests_node.cpp
*
* arena.hpp's section 3: DArenaNode's default and constructed state, its links
* by index and by name, has_children and is_leaf, reset_links, and its
* equality.
*
*
* path:      /tests/djinterp/cpp/container/arena/arena_tests_node.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "./arena_tests.hpp"  // corresponding header

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
// djinterp
#include <djinterp/cpp/container/arena/arena.hpp>  // under test


NS_DJINTERP
NS_TESTING

/*
tests_arena_node_default_state
  a default node is dead, unlinked and anonymous
  Tests the following:
  - stable_id 0, version 0, not alive, free_next null_node
  - every link is null_node, so it has no children and is a leaf
  - num_links and the two member types follow the policy
*/
bool
tests_arena_node_default_state()
{
    using node = DArenaNode<int, DFullNaryLinkPolicy>;

    const node fresh;

    D_AN_CHECK(node::num_links == 5);
    D_AN_CHECK(std::is_same<node::payload_type, int>::value);
    D_AN_CHECK(std::is_same<node::link_policy, DFullNaryLinkPolicy>::value);
    D_AN_CHECK(std::is_same<DArenaNode<int>::link_policy,
                            DFullNaryLinkPolicy>::value);

    D_AN_CHECK(fresh.stable_id == 0);
    D_AN_CHECK(fresh.version   == 0);
    D_AN_CHECK(!fresh.alive);
    D_AN_CHECK(fresh.free_next == null_node);

    // every link of the policy is unset
    for (std::size_t index = 0; index < node::num_links; ++index)
    {
        D_AN_CHECK(fresh.links[index] == null_node);
    }

    D_AN_CHECK(!fresh.has_children());
    D_AN_CHECK(fresh.is_leaf());

    return true;
}

/*
tests_arena_node_constructed_state
  a node built from a stable id and a payload is live, version 1, unlinked
  Tests the following:
  - the copying and the moving constructors both set stable_id, version 1,
    alive and the payload
  - its links are all null_node and free_next is null_node
*/
bool
tests_arena_node_constructed_state()
{
    using node = DArenaNode<int, DLcrsLinkPolicy>;

    const int  seven = 7;
    const node copied(42,
                      seven);
    const node moved(43,
                     8);

    D_AN_CHECK(copied.stable_id == 42);
    D_AN_CHECK(copied.version   == 1);
    D_AN_CHECK(copied.alive);
    D_AN_CHECK(copied.data      == 7);
    D_AN_CHECK(copied.free_next == null_node);
    D_AN_CHECK(copied.links[0]  == null_node);
    D_AN_CHECK(copied.links[1]  == null_node);

    D_AN_CHECK(moved.stable_id == 43);
    D_AN_CHECK(moved.version   == 1);
    D_AN_CHECK(moved.alive);
    D_AN_CHECK(moved.data      == 8);

    return true;
}

/*
tests_arena_node_links
  links by index and by name, children, leaves, and reset
  Tests the following:
  - set_link<I> and get_link<I> address the slot the policy assigns
  - each named accessor reads its own slot
  - an n-ary node has children exactly when first_child is set
  - a binary node has children when either left or right is set
  - reset_links sets every link back to null_node
*/
bool
tests_arena_node_links()
{
    DArenaNode<int, DFullNaryLinkPolicy> nary;

    nary.set_link<DFullNaryLinkPolicy::first_child_idx>(1);
    nary.set_link<DFullNaryLinkPolicy::next_sibling_idx>(2);
    nary.set_link<DFullNaryLinkPolicy::parent_idx>(3);
    nary.set_link<DFullNaryLinkPolicy::prev_sibling_idx>(4);
    nary.set_link<DFullNaryLinkPolicy::last_child_idx>(5);

    D_AN_CHECK(nary.first_child()  == 1);
    D_AN_CHECK(nary.next_sibling() == 2);
    D_AN_CHECK(nary.parent()       == 3);
    D_AN_CHECK(nary.prev_sibling() == 4);
    D_AN_CHECK(nary.last_child()   == 5);
    D_AN_CHECK(nary.get_link<0>()  == 1);
    D_AN_CHECK(nary.get_link<4>()  == 5);
    D_AN_CHECK(nary.has_children());
    D_AN_CHECK(!nary.is_leaf());

    nary.reset_links();

    D_AN_CHECK(nary.first_child() == null_node);
    D_AN_CHECK(nary.last_child()  == null_node);
    D_AN_CHECK(nary.parent()      == null_node);
    D_AN_CHECK(nary.is_leaf());

    DArenaNode<int, DParentedBinaryLinkPolicy> binary;

    D_AN_CHECK(binary.is_leaf());

    binary.set_link<DParentedBinaryLinkPolicy::right_idx>(9);

    D_AN_CHECK(binary.right() == 9);
    D_AN_CHECK(binary.left()  == null_node);
    D_AN_CHECK(binary.has_children());

    binary.reset_links();
    binary.set_link<DParentedBinaryLinkPolicy::left_idx>(8);

    D_AN_CHECK(binary.left() == 8);
    D_AN_CHECK(binary.has_children());

    binary.set_link<DParentedBinaryLinkPolicy::parent_idx>(7);

    D_AN_CHECK(binary.parent() == 7);

    return true;
}

/*
tests_arena_node_equality
  nodes compare their observable state
  Tests the following:
  - two live nodes with the same links, identity and payload are equal
  - a different link, stable_id, version or payload makes them unequal
  - a live node never equals a dead one
  - two dead slots are equal when their free-list links are, whatever
    payload each still holds
*/
bool
tests_arena_node_equality()
{
    using node = DArenaNode<DAnPayload, DLcrsLinkPolicy>;

    node first(1,
               DAnPayload{ 5 });
    node second(1,
                DAnPayload{ 5 });

    D_AN_CHECK(first == second);
    D_AN_CHECK(!(first != second));

    second.set_link<0>(3);

    D_AN_CHECK(first != second);

    second.reset_links();

    D_AN_CHECK(first == second);

    second.stable_id = 2;

    D_AN_CHECK(first != second);

    second.stable_id = 1;
    second.version   = 2;

    D_AN_CHECK(first != second);

    second.version = 1;
    second.data    = DAnPayload{ 6 };

    D_AN_CHECK(first != second);

    second.alive = false;

    D_AN_CHECK(first != second);

    first.alive      = false;
    first.free_next  = 4;
    second.free_next = 4;

    // payloads 5 and 6, but both slots are dead
    D_AN_CHECK(first == second);

    second.free_next = 9;

    D_AN_CHECK(first != second);

    return true;
}

NS_END  // testing
NS_END  // djinterp
