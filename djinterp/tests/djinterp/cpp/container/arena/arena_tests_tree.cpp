/*******************************************************************************
* djinterp [container]                                      arena_tests_tree.cpp
*
* tree/arena_tree.hpp: root tracking, the allocate-and-link helpers, single
* and subtree removal (on a parented and an unparented policy), clear, swap,
* equality and equivalence, the four aliases, and the binary tree.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/arena/arena_tests_tree.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./arena_tests.hpp"  // corresponding header

// std
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include <djinterp/cpp/container/arena/tree/arena_tree.hpp>  // under test


NS_DJINTERP
NS_TESTING

/**
 * @brief The children of a node, in order.
 *
 * @param[in] _tree    the tree.
 * @param[in] _parent  the node.
 * @return the children's ids.
 */
template<typename Tree>
static
std::vector<DNodeId>
an_kids(
    const Tree& _tree,
    DNodeId     _parent
)
{
    std::vector<DNodeId> out;

    _tree.collect_children(_parent,
                           out);

    return out;
}

/*
tests_arena_tree_root
  root tracking: create, query, set
  Tests the following:
  - a new tree has no root, and root() is null_node
  - create_root allocates the root and records it; is_root names it only
  - create_root with a stable id keeps that id
  - set_root moves the root to another node
*/
bool
tests_arena_tree_root()
{
    DArenaNaryTree<int> t;

    D_AN_CHECK(!t.has_root());
    D_AN_CHECK(t.root() == null_node);

    const DNodeId r = t.create_root(5);

    D_AN_CHECK(t.has_root());
    D_AN_CHECK(t.root()  == r);
    D_AN_CHECK(t.is_root(r));
    D_AN_CHECK(t.data(r) == 5);
    D_AN_CHECK(t.size()  == 1);

    const DNodeId c = t.add_child(r,
                                  6);

    D_AN_CHECK(!t.is_root(c));

    t.set_root(c);

    D_AN_CHECK(t.root() == c);
    D_AN_CHECK(t.is_root(c));
    D_AN_CHECK(!t.is_root(r));

    DArenaNaryTree<int> u;

    const DNodeId s = u.create_root(77,
                                    3);

    D_AN_CHECK(u.stable_id(s)     == 77);
    D_AN_CHECK(u.next_stable_id() == 78);

    return true;
}

/*
tests_arena_tree_add
  add_child, add_child_first and add_sibling_after
  Tests the following:
  - add_child appends, add_child_first prepends, add_sibling_after inserts
    after the given sibling, each allocating the node and returning it
  - each new node's parent is the right one
  - add_child with a stable id keeps the id
*/
bool
tests_arena_tree_add()
{
    DArenaNaryTree<int> t;

    const DNodeId r = t.create_root(0);
    const DNodeId a = t.add_child(r,
                                  1);
    const DNodeId b = t.add_child(r,
                                  2);
    const DNodeId f = t.add_child_first(r,
                                        3);
    const DNodeId s = t.add_sibling_after(a,
                                          4);
    const DNodeId k = t.add_child(r,
                                  50,
                                  5);

    D_AN_CHECK(an_kids(t,
                       r) == std::vector<DNodeId>({ f, a, s, b, k }));
    D_AN_CHECK(t[s].parent()  == r);
    D_AN_CHECK(t[f].parent()  == r);
    D_AN_CHECK(t.data(s)      == 4);
    D_AN_CHECK(t.stable_id(k) == 50);
    D_AN_CHECK(t.size()       == 6);

    return true;
}

/*
tests_arena_tree_remove
  remove takes one node and orphans its children
  Tests the following:
  - removing a leaf frees it and leaves its siblings in order
  - removing a node with children frees only it; each child stays live, as a
    root of its own: no parent, no siblings, depth 0
  - when the freed slot is reused, the orphans are still roots
  - removing the root clears it
*/
bool
tests_arena_tree_remove()
{
    DArenaNaryTree<int> t;

    const DNodeId r  = t.create_root(0);
    const DNodeId a  = t.add_child(r,
                                   1);
    const DNodeId b  = t.add_child(r,
                                   2);
    const DNodeId c1 = t.add_child(a,
                                   3);
    const DNodeId c2 = t.add_child(a,
                                   4);

    t.remove(b);

    D_AN_CHECK(!t.valid(b));
    D_AN_CHECK(an_kids(t,
                       r) == std::vector<DNodeId>({ a }));

    t.remove(a);

    D_AN_CHECK(!t.valid(a));
    D_AN_CHECK(t.valid(c1));
    D_AN_CHECK(t.valid(c2));
    D_AN_CHECK(t[c1].parent()       == null_node);
    D_AN_CHECK(t[c1].next_sibling() == null_node);
    D_AN_CHECK(t[c2].prev_sibling() == null_node);
    D_AN_CHECK(t.depth(c2)          == 0);
    D_AN_CHECK(t.child_count(r)     == 0);
    D_AN_CHECK(t.size()             == 3);

    // a new child reuses a freed slot
    t.add_child(r,
                9);

    D_AN_CHECK(t.depth(c1) == 0);
    D_AN_CHECK(t.depth(c2) == 0);

    t.remove(r);

    D_AN_CHECK(!t.has_root());

    return true;
}

/*
tests_arena_tree_remove_subtree
  remove_subtree frees the whole subtree, on any n-ary policy
  Tests the following:
  - removing an inner node frees it and every descendant, and its siblings
    stay in order
  - removing the root empties the tree
  - on an LCRS tree (no parent link), removing a middle subtree keeps both
    neighbours
  - removing null_node does nothing
*/
bool
tests_arena_tree_remove_subtree()
{
    DArenaNaryTree<int> t;

    const DNodeId r = t.create_root(0);
    const DNodeId a = t.add_child(r,
                                  1);
    const DNodeId b = t.add_child(r,
                                  2);
    const DNodeId c = t.add_child(r,
                                  3);

    // two levels below b
    const DNodeId below = t.add_child(b,
                                      4);

    t.add_child(below,
                5);
    t.remove_subtree(b);

    D_AN_CHECK(t.size() == 3);
    D_AN_CHECK(an_kids(t,
                       r) == std::vector<DNodeId>({ a, c }));

    t.remove_subtree(null_node);

    D_AN_CHECK(t.size() == 3);

    t.remove_subtree(r);

    D_AN_CHECK(t.empty());
    D_AN_CHECK(!t.has_root());

    DArenaLcrsTree<int> l;

    const DNodeId lr = l.create_root(0);
    const DNodeId la = l.add_child(lr,
                                   1);
    const DNodeId lb = l.add_child(lr,
                                   2);
    const DNodeId lc = l.add_child(lr,
                                   3);

    l.add_child(lb,
                4);
    l.remove_subtree(lb);

    D_AN_CHECK(l.size() == 3);
    D_AN_CHECK(an_kids(l,
                       lr) == std::vector<DNodeId>({ la, lc }));

    return true;
}

/*
tests_arena_tree_clear_swap_equality
  clear, swap and equality include the root
  Tests the following:
  - clear empties the tree and forgets the root
  - swap exchanges the roots with the arenas
  - two trees built the same way are equal; moving one's root makes them
    unequal
*/
bool
tests_arena_tree_clear_swap_equality()
{
    DArenaNaryTree<int> t;

    const DNodeId r = t.create_root(1);

    t.add_child(r,
                2);

    DArenaNaryTree<int> u;

    u.create_root(1);
    u.add_child(u.root(),
                2);

    D_AN_CHECK(t == u);
    D_AN_CHECK(!(t != u));

    t.set_root(1);

    D_AN_CHECK(t != u);

    t.set_root(r);

    DArenaNaryTree<int> v;

    v.swap(t);

    D_AN_CHECK(!t.has_root());
    D_AN_CHECK(t.empty());
    D_AN_CHECK(v.root() == r);
    D_AN_CHECK(v.size() == 2);

    v.clear();

    D_AN_CHECK(!v.has_root());
    D_AN_CHECK(v.empty());

    return true;
}

/*
tests_arena_tree_aliases
  the four aliases name the four policies
  Tests the following:
  - DArenaNaryTree is full n-ary, DArenaLcrsTree LCRS, DArenaParentedTree
    parented LCRS, and DArenaBinaryTree parented binary
  - each is a DArenaTree of its payload, and a binary tree can hold a root
*/
bool
tests_arena_tree_aliases()
{
    D_AN_CHECK(std::is_same<DArenaNaryTree<int>::link_policy,
                            DFullNaryLinkPolicy>::value);
    D_AN_CHECK(std::is_same<DArenaLcrsTree<int>::link_policy,
                            DLcrsLinkPolicy>::value);
    D_AN_CHECK(std::is_same<DArenaParentedTree<int>::link_policy,
                            DParentedLcrsLinkPolicy>::value);
    D_AN_CHECK(std::is_same<DArenaBinaryTree<int>::link_policy,
                            DParentedBinaryLinkPolicy>::value);
    D_AN_CHECK(std::is_same<DArenaLcrsTree<char>,
                            DArenaTree<char, DLcrsLinkPolicy>>::value);
    D_AN_CHECK(std::is_same<DArenaNaryTree<int>::payload_type,
                            int>::value);

    DArenaBinaryTree<int> b;

    const DNodeId r = b.create_root(7);

    D_AN_CHECK(b.is_root(r));
    D_AN_CHECK(b.data(r) == 7);

    return true;
}

/*
tests_arena_tree_equivalence
  equivalent() on an arena tree: the arenas' forests, and the root's tree
  Tests the following:
  - two trees with no root, or the same rooted tree in other slots, are
    equivalent
  - the same forest rooted at another of its trees is not, though the two
    arenas are
*/
bool
tests_arena_tree_equivalence()
{
    using tree_type  = DArenaTree<DAnPayload>;
    using arena_type = DNodeArena<DAnPayload, tree_type::link_policy>;

    const tree_type none_a;
    const tree_type none_b;

    D_AN_CHECK(equivalent(none_a,
                          none_b));

    // t: root 1 -> {2}, and a second tree 5
    tree_type t;

    const DNodeId t_root = t.create_root(DAnPayload{ 1 });

    t.add_child(t_root,
                DAnPayload{ 2 });
    t.allocate(DAnPayload{ 5 });

    // u: the same, allocated in another order
    tree_type u;

    u.allocate(DAnPayload{ 5 });

    const DNodeId u_root = u.create_root(DAnPayload{ 1 });

    u.add_child(u_root,
                DAnPayload{ 2 });

    D_AN_CHECK(t != u);
    D_AN_CHECK(equivalent(t,
                          u));
    D_AN_CHECK(!equivalent(t,
                           none_a));

    // v: the same forest, rooted at 5
    tree_type v;

    v.create_root(DAnPayload{ 5 });

    const DNodeId other = v.allocate(DAnPayload{ 1 });

    v.append_child(other,
                   v.allocate(DAnPayload{ 2 }));

    D_AN_CHECK(!equivalent(t,
                           v));
    D_AN_CHECK(equivalent(static_cast<const arena_type&>(t),
                          static_cast<const arena_type&>(v)));

    return true;
}

/*
tests_arena_tree_binary
  a binary tree links, removes and frees through left and right
  Tests the following:
  - a root, with children linked by set_left and set_right (add_child does
    not compile for a binary tree, naming the two)
  - remove takes one node and makes its left and right roots of their own
  - remove_subtree frees a node with everything under it, left and right,
    and clears its parent's side; on the root it empties the tree
*/
bool
tests_arena_tree_binary()
{
    DArenaBinaryTree<int> t;

    const DNodeId r  = t.create_root(1);
    const DNodeId l  = t.allocate(2);
    const DNodeId g  = t.allocate(3);
    const DNodeId ll = t.allocate(4);
    const DNodeId lr = t.allocate(5);

    D_AN_CHECK(DArenaBinaryTree<int>::is_binary);
    D_AN_CHECK(!DArenaNaryTree<int>::is_binary);

    t.set_left(r,
               l);
    t.set_right(r,
                g);
    t.set_left(l,
               ll);
    t.set_right(l,
                lr);

    D_AN_CHECK(t.size()      == 5);
    D_AN_CHECK(t[l].parent() == r);

    t.remove(l);

    D_AN_CHECK(t.size()       == 4);
    D_AN_CHECK(t[r].left()    == null_node);
    D_AN_CHECK(t[ll].parent() == null_node);
    D_AN_CHECK(t[lr].parent() == null_node);
    D_AN_CHECK(t.has_root());

    // r: left n (n: left ll, right lr), right g
    const DNodeId n = t.allocate(6);

    t.set_left(r,
               n);
    t.set_left(n,
               ll);
    t.set_right(n,
                lr);
    t.remove_subtree(n);

    D_AN_CHECK(t.size()     == 2);
    D_AN_CHECK(t[r].left()  == null_node);
    D_AN_CHECK(t[r].right() == g);
    D_AN_CHECK(!t.valid(ll));
    D_AN_CHECK(!t.valid(lr));

    t.remove_subtree(r);

    D_AN_CHECK(t.empty());
    D_AN_CHECK(!t.has_root());

    return true;
}

NS_END  // testing
NS_END  // djinterp
