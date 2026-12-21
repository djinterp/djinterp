/*******************************************************************************
* djinterp [container]                                     arena_tests_arena.cpp
*
* arena.hpp's section 4: DNodeArena's construction, allocation and free list,
* its topology (append, prepend, insert, detach with and without a parent
* link, move), collection, depth, traversal, identity, clear, swap, equality
* and equivalence, the payloads' lifetime, and the binary links.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/arena/arena_tests_arena.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./arena_tests.hpp"  // corresponding header

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <memory>            // std::shared_ptr
#include <utility>           // std::pair
#include <vector>            // std::vector
// djinterp
#include <djinterp/cpp/container/arena/arena.hpp>  // under test
#include <djinterp/env/cpp/env_cpp98.h>            // D_ENV_CPP98_HAS_EXCEPTION


NS_DJINTERP
NS_TESTING

// DAnThrowsOnCopy
//   struct: a payload whose copy throws, for a failed allocate; its move
// does not, so one can still be moved in.
struct DAnThrowsOnCopy
{
    /**
     * @brief Makes a payload holding a value.
     *
     * @param[in] _value  the value.
     */
    explicit
    DAnThrowsOnCopy(
        int _value
    )
        : m_value(_value)
    {}

    /**
     * @brief Throws the value, where exceptions are on.
     *
     * @param[in] _other  the payload.
     */
    DAnThrowsOnCopy(
        const DAnThrowsOnCopy& _other
    )
        : m_value(_other.m_value)
    {
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
        throw _other.m_value;
#endif  // D_ENV_CPP98_HAS_EXCEPTION
    }

    /**
     * @brief Moves a payload; never throws.
     *
     * @param[in] _other  the payload.
     */
    DAnThrowsOnCopy(
        DAnThrowsOnCopy&& _other
    ) D_NOEXCEPT
        : m_value(_other.m_value)
    {}

    int m_value;  // the value
};

/**
 * @brief The children of a node, in order.
 *
 * @param[in] _arena   the arena.
 * @param[in] _parent  the node.
 * @return the children's ids.
 */
template<typename Arena>
static
std::vector<DNodeId>
an_children(
    const Arena& _arena,
    DNodeId      _parent
)
{
    std::vector<DNodeId> out;

    _arena.collect_children(_parent,
                            out);

    return out;
}

/**
 * @brief A vector of node ids, to compare a collection with.
 *
 * @param[in] _ids  the ids.
 * @return the ids, as a vector.
 */
static
std::vector<DNodeId>
an_ids(
    std::initializer_list<DNodeId> _ids
)
{
    return std::vector<DNodeId>(_ids);
}

/**
 * @brief Allocates a root, with payload 0, and appends `_count` children to
 *        it, with payloads 1 to `_count`.
 *
 * @param[in,out] _arena  the arena; empty, the children take its slots 1 to
 *                        `_count`.
 * @param[in]     _count  how many children.
 * @return the root's id.
 */
template<typename Arena>
static
DNodeId
an_fan(
    Arena&      _arena,
    std::size_t _count
)
{
    const DNodeId root = _arena.allocate(0);

    // each child, appended after the ones before it
    for (std::size_t payload = 1; payload <= _count; ++payload)
    {
        _arena.append_child(root,
                            _arena.allocate(static_cast<int>(payload)));
    }

    return root;
}

/*
tests_arena_construction
  a new arena is empty, with stable ids from 1
  Tests the following:
  - size, arena_size and empty agree on an empty arena
  - next_stable_id starts at 1
  - the reserve constructor reserves without allocating nodes
  - nothing is valid in an empty arena
*/
bool
tests_arena_construction()
{
    const DNodeArena<int> fresh;

    D_AN_CHECK(fresh.size()           == 0);
    D_AN_CHECK(fresh.arena_size()     == 0);
    D_AN_CHECK(fresh.empty());
    D_AN_CHECK(fresh.next_stable_id() == 1);
    D_AN_CHECK(!fresh.valid(0));
    D_AN_CHECK(!fresh.valid(null_node));

    const DNodeArena<int> reserved(16);

    D_AN_CHECK(reserved.size()     == 0);
    D_AN_CHECK(reserved.empty());
    D_AN_CHECK(reserved.capacity() >= 16);

    return true;
}

/*
tests_arena_allocation
  allocation assigns slots, stable ids and version 1
  Tests the following:
  - slots are handed out 0, 1, 2 and stable ids 1, 2, 3
  - each new node is live, version 1, with its payload and no links
  - an explicit stable id is kept, and moves the counter past it
  - an explicit stable id below the counter leaves the counter alone
*/
bool
tests_arena_allocation()
{
    DNodeArena<int> a;

    const DNodeId x = a.allocate(10);
    const DNodeId y = a.allocate(20);
    const DNodeId z = a.allocate(30);

    D_AN_CHECK(x == 0);
    D_AN_CHECK(y == 1);
    D_AN_CHECK(z == 2);
    D_AN_CHECK(a.stable_id(x) == 1);
    D_AN_CHECK(a.stable_id(z) == 3);
    D_AN_CHECK(a.version(y)   == 1);
    D_AN_CHECK(a.data(y)      == 20);
    D_AN_CHECK(a.valid(y));
    D_AN_CHECK(a[y].parent()  == null_node);
    D_AN_CHECK(a.size()       == 3);
    D_AN_CHECK(!a.empty());

    const DNodeId w = a.allocate(100,
                                 40);

    D_AN_CHECK(a.stable_id(w)     == 100);
    D_AN_CHECK(a.next_stable_id() == 101);

    const DNodeId v = a.allocate(50,
                                 50);

    D_AN_CHECK(a.stable_id(v)      == 50);
    D_AN_CHECK(a.next_stable_id()  == 101);
    D_AN_CHECK(a.node_at(v).data() == 50);

    return true;
}

/*
tests_arena_free_list
  a freed slot is reused first, with a fresh identity
  Tests the following:
  - deallocate makes a node invalid and lowers size, not arena_size
  - the most recently freed slot is reused first (a LIFO free list)
  - the reused node gets the next stable id, version 1 and no links
*/
bool
tests_arena_free_list()
{
    DNodeArena<int> a;

    // the root, slot 0, with children 1 and 2
    const DNodeId root = an_fan(a,
                                2);

    a.detach(1);
    a.deallocate(1);

    D_AN_CHECK(!a.valid(1));
    D_AN_CHECK(a.size()       == 2);
    D_AN_CHECK(a.arena_size() == 3);

    a.detach(2);
    a.deallocate(2);

    D_AN_CHECK(a.size() == 1);

    const DNodeId p = a.allocate(7);
    const DNodeId q = a.allocate(8);

    // freed last, reused first
    D_AN_CHECK(p == 2);
    D_AN_CHECK(q == 1);
    D_AN_CHECK(a.arena_size()      == 3);
    D_AN_CHECK(a.stable_id(p)      == 4);
    D_AN_CHECK(a.stable_id(q)      == 5);
    D_AN_CHECK(a.version(p)        == 1);
    D_AN_CHECK(a.data(p)           == 7);
    D_AN_CHECK(a[p].parent()       == null_node);
    D_AN_CHECK(a[p].next_sibling() == null_node);
    D_AN_CHECK(a.child_count(root) == 0);

    return true;
}

/*
tests_arena_append_prepend
  append_child and prepend_child keep every link
  Tests the following:
  - appending three children gives them in order, with parent, first_child,
    last_child, next_sibling and prev_sibling all consistent
  - prepending puts a child first and keeps last_child
*/
bool
tests_arena_append_prepend()
{
    DNodeArena<int> a;

    // children 1, 2 and 3
    const DNodeId root = an_fan(a,
                                3);

    D_AN_CHECK(an_children(a,
                           root) == an_ids({ 1, 2, 3 }));
    D_AN_CHECK(a[root].first_child() == 1);
    D_AN_CHECK(a[root].last_child()  == 3);
    D_AN_CHECK(a[2].parent()         == root);
    D_AN_CHECK(a[2].prev_sibling()   == 1);
    D_AN_CHECK(a[2].next_sibling()   == 3);
    D_AN_CHECK(a[1].prev_sibling()   == null_node);
    D_AN_CHECK(a[3].next_sibling()   == null_node);

    const DNodeId p = a.allocate(9);

    a.prepend_child(root,
                    p);

    D_AN_CHECK(an_children(a,
                           root) == an_ids({ p, 1, 2, 3 }));
    D_AN_CHECK(a[root].first_child() == p);
    D_AN_CHECK(a[root].last_child()  == 3);
    D_AN_CHECK(a[1].prev_sibling()   == p);
    D_AN_CHECK(a[p].parent()         == root);
    D_AN_CHECK(a.child_count(root)   == 4);

    return true;
}

/*
tests_arena_insert
  insert_after and insert_before keep every link
  Tests the following:
  - inserting after the middle child links both neighbours
  - inserting after the last child makes it the parent's last child
  - inserting before the first child makes it the parent's first child
*/
bool
tests_arena_insert()
{
    DNodeArena<int> a;

    // children 1 and 2
    const DNodeId root = an_fan(a,
                                2);
    const DNodeId m    = a.allocate(5);

    a.insert_after(1,
                   m);

    D_AN_CHECK(an_children(a,
                           root) == an_ids({ 1, m, 2 }));
    D_AN_CHECK(a[m].parent()       == root);
    D_AN_CHECK(a[m].prev_sibling() == 1);
    D_AN_CHECK(a[2].prev_sibling() == m);

    const DNodeId t = a.allocate(6);

    a.insert_after(2,
                   t);

    D_AN_CHECK(a[root].last_child() == t);
    D_AN_CHECK(an_children(a,
                           root) == an_ids({ 1, m, 2, t }));

    const DNodeId h = a.allocate(7);

    a.insert_before(1,
                    h);

    D_AN_CHECK(a[root].first_child() == h);
    D_AN_CHECK(a[1].prev_sibling()   == h);
    D_AN_CHECK(an_children(a,
                           root) == an_ids({ h, 1, m, 2, t }));

    return true;
}

/*
tests_arena_insert_unparented
  insert_before and insert_after keep the parent's end links without a parent
  link
  Tests the following:
  - first_child, next_sibling and prev_sibling, no parent: a node inserted
    before the first child becomes the parent's first child (it fell out of
    the children before 2026.12.05)
  - first_child, next_sibling and last_child, no parent: a node inserted
    after the last child becomes the parent's last child, so a later append
    goes after it (the append cut it out of the chain before 2026.12.05)
  - a node inserted beside a root changes no other node's links
*/
bool
tests_arena_insert_unparented()
{
    using fnp = DTreeLinkPolicy<DTreeLink::first_child  |
                                DTreeLink::next_sibling |
                                DTreeLink::prev_sibling>;
    using fnl = DTreeLinkPolicy<DTreeLink::first_child  |
                                DTreeLink::next_sibling |
                                DTreeLink::last_child>;

    DNodeArena<int, fnp> p;

    // children 1 and 2
    const DNodeId pr = an_fan(p,
                              2);
    const DNodeId ph = p.allocate(7);

    p.insert_before(1,
                    ph);

    D_AN_CHECK(an_children(p,
                           pr) == an_ids({ ph, 1, 2 }));
    D_AN_CHECK(p[pr].first_child() == ph);
    D_AN_CHECK(p[1].prev_sibling()  == ph);

    DNodeArena<int, fnl> l;

    // children 1 and 2
    const DNodeId lr = an_fan(l,
                              2);
    const DNodeId lt = l.allocate(8);

    l.insert_after(2,
                   lt);

    D_AN_CHECK(l[lr].last_child() == lt);

    const DNodeId la = l.allocate(9);

    l.append_child(lr,
                   la);

    D_AN_CHECK(an_children(l,
                           lr) == an_ids({ 1, 2, lt, la }));

    // a root: no node links to it, so only it and the new node change
    const DNodeId solo = l.allocate(10);

    l.insert_after(lr,
                   solo);

    D_AN_CHECK(l[lr].next_sibling() == solo);
    D_AN_CHECK(l[lr].last_child()   == la);
    D_AN_CHECK(an_children(l,
                           lr) == an_ids({ 1, 2, lt, la }));

    return true;
}

/*
tests_arena_detach_linked
  detach with a parent link unlinks the node and keeps its subtree
  Tests the following:
  - full n-ary (O(1)): the middle, the first and the last child, each
    leaving the parent's first_child, last_child and siblings consistent
  - parented LCRS (no prev_sibling: the parent's chain is walked): the
    middle and the first child
  - the detached node's own links outward are cleared, and its children stay
*/
bool
tests_arena_detach_linked()
{
    DNodeArena<int> a;

    // children 1, 2 and 3, and a grandchild under 2
    const DNodeId root = an_fan(a,
                                3);
    const DNodeId g    = a.allocate(9);

    a.append_child(2,
                   g);
    a.detach(2);

    D_AN_CHECK(an_children(a,
                           root) == an_ids({ 1, 3 }));
    D_AN_CHECK(a[1].next_sibling() == 3);
    D_AN_CHECK(a[3].prev_sibling() == 1);
    D_AN_CHECK(a[2].parent()       == null_node);
    D_AN_CHECK(a[2].next_sibling() == null_node);
    D_AN_CHECK(a[2].prev_sibling() == null_node);
    D_AN_CHECK(an_children(a,
                           2) == an_ids({ g }));

    a.detach(1);

    D_AN_CHECK(a[root].first_child() == 3);

    a.detach(3);

    D_AN_CHECK(a[root].first_child() == null_node);
    D_AN_CHECK(a[root].last_child()  == null_node);

    DNodeArena<int, DParentedLcrsLinkPolicy> p;

    const DNodeId pr = an_fan(p,
                              3);

    p.detach(2);

    D_AN_CHECK(an_children(p,
                           pr) == an_ids({ 1, 3 }));

    p.detach(1);

    D_AN_CHECK(an_children(p,
                           pr) == an_ids({ 3 }));
    D_AN_CHECK(p[3].parent() == pr);

    return true;
}

/*
tests_arena_detach_unparented
  detach without a parent link unlinks correctly
  Tests the following:
  - LCRS (first_child, next_sibling): the middle child, then the first; the
    others keep their order (it once cut the sibling chain at the node)
  - first_child, next_sibling and prev_sibling, no parent: the first child
    (whose parent nothing on the node names)
  - first_child, next_sibling and last_child, no parent: the last child,
    whose parent's last_child moves back
  - detaching a node nothing links to changes nothing
*/
bool
tests_arena_detach_unparented()
{
    using fnp = DTreeLinkPolicy<DTreeLink::first_child  |
                                DTreeLink::next_sibling |
                                DTreeLink::prev_sibling>;
    using fnl = DTreeLinkPolicy<DTreeLink::first_child  |
                                DTreeLink::next_sibling |
                                DTreeLink::last_child>;

    DNodeArena<int, DLcrsLinkPolicy> l;

    const DNodeId lr = an_fan(l,
                              3);

    l.detach(2);

    D_AN_CHECK(an_children(l,
                           lr) == an_ids({ 1, 3 }));
    D_AN_CHECK(l[2].next_sibling() == null_node);

    l.detach(1);

    D_AN_CHECK(an_children(l,
                           lr) == an_ids({ 3 }));

    // a root: nothing links to it
    l.detach(lr);

    D_AN_CHECK(an_children(l,
                           lr) == an_ids({ 3 }));

    DNodeArena<int, fnp> p;

    const DNodeId pr = an_fan(p,
                              3);

    p.detach(1);

    D_AN_CHECK(an_children(p,
                           pr) == an_ids({ 2, 3 }));
    D_AN_CHECK(p[2].prev_sibling() == null_node);

    DNodeArena<int, fnl> t;

    const DNodeId tr = an_fan(t,
                              3);

    t.detach(3);

    D_AN_CHECK(an_children(t,
                           tr) == an_ids({ 1, 2 }));
    D_AN_CHECK(t[tr].last_child() == 2);

    t.detach(1);
    t.detach(2);

    D_AN_CHECK(t[tr].first_child() == null_node);
    D_AN_CHECK(t[tr].last_child()  == null_node);

    return true;
}

/*
tests_arena_move_subtree
  move_subtree re-parents a whole subtree
  Tests the following:
  - the moved node becomes the new parent's last child
  - it leaves its old parent's children
  - its own children come with it, one level deeper
*/
bool
tests_arena_move_subtree()
{
    DNodeArena<int> a;

    // children 1 and 2, and a grandchild under 1
    const DNodeId root = an_fan(a,
                                2);
    const DNodeId g    = a.allocate(9);

    a.append_child(1,
                   g);

    D_AN_CHECK(a.depth(g) == 2);

    a.move_subtree(1,
                   2);

    D_AN_CHECK(an_children(a,
                           root) == an_ids({ 2 }));
    D_AN_CHECK(an_children(a,
                           2) == an_ids({ 1 }));
    D_AN_CHECK(an_children(a,
                           1) == an_ids({ g }));
    D_AN_CHECK(a[1].parent() == 2);
    D_AN_CHECK(a.depth(g)    == 3);

    return true;
}

/*
tests_arena_collection_and_depth
  subtree, children, ancestors, depth and child count
  Tests the following:
  - collect_subtree gathers the root and its descendants breadth-first
  - collect_ancestors gathers the parents up to the root, nearest first,
    without the node itself
  - depth counts the links to the root (the root is 0)
  - child_count counts immediate children only
*/
bool
tests_arena_collection_and_depth()
{
    DNodeArena<int> a;

    // children 1 and 2, and a grandchild, slot 3, under 1
    const DNodeId root = an_fan(a,
                                2);
    const DNodeId g    = a.allocate(9);

    a.append_child(1,
                   g);

    std::vector<DNodeId> sub;

    a.collect_subtree(root,
                      sub);

    D_AN_CHECK(sub == an_ids({ root, 1, 2, g }));

    std::vector<DNodeId> up;

    a.collect_ancestors(g,
                        up);

    D_AN_CHECK(up == an_ids({ 1, root }));
    D_AN_CHECK(a.depth(root)       == 0);
    D_AN_CHECK(a.depth(2)          == 1);
    D_AN_CHECK(a.depth(g)          == 2);
    D_AN_CHECK(a.child_count(root) == 2);
    D_AN_CHECK(a.child_count(1)    == 1);
    D_AN_CHECK(a.child_count(g)    == 0);

    return true;
}

/*
tests_arena_traversal
  depth-first visits in pre-order, breadth-first by level, each with depth
  Tests the following:
  - visit_depth_first: root, then each child's subtree in order
  - visit_breadth_first: the root, then level 1, then level 2
  - the depth handed to the visitor matches depth()
*/
bool
tests_arena_traversal()
{
    using an_visit = std::pair<DNodeId, std::size_t>;

    DNodeArena<int> a;

    // children 1 and 2, and a grandchild, slot 3, under 1
    const DNodeId root = an_fan(a,
                                2);
    const DNodeId g    = a.allocate(9);

    a.append_child(1,
                   g);

    std::vector<an_visit> dfs;

    a.visit_depth_first(root,
                        [&dfs](DNodeId     _id,
                               std::size_t _depth)
                        {
                            dfs.push_back(an_visit{ _id, _depth });
                        });

    std::vector<an_visit> bfs;

    a.visit_breadth_first(root,
                          [&bfs](DNodeId     _id,
                                 std::size_t _depth)
                          {
                              bfs.push_back(an_visit{ _id, _depth });
                          });

    D_AN_CHECK(dfs.size() == 4);
    D_AN_CHECK(dfs[0] == an_visit{ root, 0 });
    D_AN_CHECK(dfs[1] == an_visit{ 1, 1 });
    D_AN_CHECK(dfs[2] == an_visit{ g, 2 });
    D_AN_CHECK(dfs[3] == an_visit{ 2, 1 });

    D_AN_CHECK(bfs.size() == 4);
    D_AN_CHECK(bfs[0] == an_visit{ root, 0 });
    D_AN_CHECK(bfs[1] == an_visit{ 1, 1 });
    D_AN_CHECK(bfs[2] == an_visit{ 2, 1 });
    D_AN_CHECK(bfs[3] == an_visit{ g, 2 });

    return true;
}

/*
tests_arena_identity
  versions, stable ids and the next id
  Tests the following:
  - bump_version raises a node's version by one, and only its own
  - set_next_stable_id sets the id the next allocation takes
*/
bool
tests_arena_identity()
{
    DNodeArena<int> a;

    const DNodeId x = a.allocate(1);
    const DNodeId y = a.allocate(2);

    a.bump_version(x);
    a.bump_version(x);

    D_AN_CHECK(a.version(x) == 3);
    D_AN_CHECK(a.version(y) == 1);

    a.set_next_stable_id(500);

    D_AN_CHECK(a.next_stable_id()         == 500);
    D_AN_CHECK(a.stable_id(a.allocate(3)) == 500);
    D_AN_CHECK(a.next_stable_id()         == 501);

    return true;
}

/*
tests_arena_clear_and_swap
  clear resets everything; swap exchanges everything
  Tests the following:
  - clear empties the arena, its slots and its free list, and restarts the
    stable ids at 1
  - swap exchanges the nodes, the live counts, the free lists and the
    next stable ids
*/
bool
tests_arena_clear_and_swap()
{
    DNodeArena<int> a;

    an_fan(a,
           3);
    a.detach(3);
    a.deallocate(3);

    DNodeArena<int> b;

    b.allocate(7);
    a.swap(b);

    D_AN_CHECK(a.size()           == 1);
    D_AN_CHECK(b.size()           == 3);
    D_AN_CHECK(a.data(0)          == 7);
    D_AN_CHECK(a.next_stable_id() == 2);
    D_AN_CHECK(b.next_stable_id() == 5);

    // b kept a's free list
    D_AN_CHECK(b.allocate(8) == 3);

    b.clear();

    D_AN_CHECK(b.empty());
    D_AN_CHECK(b.arena_size()     == 0);
    D_AN_CHECK(b.next_stable_id() == 1);
    D_AN_CHECK(b.allocate(9)      == 0);
    D_AN_CHECK(b.stable_id(0)     == 1);

    return true;
}

/*
tests_arena_equality
  arenas compare everything a caller can observe
  Tests the following:
  - two arenas built the same way are equal, and so are two empty ones
  - a different payload, link or live count makes them unequal
  - the same live nodes with a different free-list head are unequal (the
    next allocate would differ)
*/
bool
tests_arena_equality()
{
    DNodeArena<DAnPayload> a;
    DNodeArena<DAnPayload> b;

    D_AN_CHECK(a == b);

    a.allocate(DAnPayload{ 1 });
    b.allocate(DAnPayload{ 1 });

    D_AN_CHECK(a == b);
    D_AN_CHECK(!(a != b));

    a.data(0).m_value = 2;

    D_AN_CHECK(a != b);

    a.data(0).m_value = 1;
    a.allocate(DAnPayload{ 3 });

    D_AN_CHECK(a != b);

    b.allocate(DAnPayload{ 3 });
    a.append_child(0,
                   1);

    D_AN_CHECK(a != b);

    b.append_child(0,
                   1);

    D_AN_CHECK(a == b);

    DNodeArena<DAnPayload> c;
    DNodeArena<DAnPayload> d;

    c.allocate(DAnPayload{ 1 });
    c.allocate(DAnPayload{ 2 });
    d.allocate(DAnPayload{ 1 });
    d.allocate(DAnPayload{ 2 });

    // c's free list: 1, then 0
    c.deallocate(0);
    c.deallocate(1);

    // d's free list: 0, then 1
    d.deallocate(1);
    d.deallocate(0);

    D_AN_CHECK(c.size() == d.size());
    D_AN_CHECK(c != d);

    return true;
}

/*
tests_arena_equivalence
  equivalent(): the same forest of payloads, wherever it sits
  Tests the following:
  - the same tree built in another slot order is unequal but equivalent
  - stable ids, versions and freed slots don't count; a payload does
  - children in another order make another tree
  - a forest's trees match in any order; an extra node breaks the match
  - an LCRS arena, without parent links, finds its trees the same way
*/
bool
tests_arena_equivalence()
{
    // a: 1 -> {2, 3}, the root allocated first
    DNodeArena<DAnPayload> a;

    a.allocate(DAnPayload{ 1 });
    a.allocate(DAnPayload{ 2 });
    a.allocate(DAnPayload{ 3 });
    a.append_child(0,
                   1);
    a.append_child(0,
                   2);

    // b: the same tree, the root allocated last
    DNodeArena<DAnPayload> b;

    b.allocate(DAnPayload{ 2 });
    b.allocate(DAnPayload{ 3 });
    b.allocate(DAnPayload{ 1 });
    b.append_child(2,
                   0);
    b.append_child(2,
                   1);

    D_AN_CHECK(a != b);
    D_AN_CHECK(equivalent(a,
                          b));
    D_AN_CHECK(equivalent(b,
                          a));
    D_AN_CHECK(equivalent(a,
                          a));

    // other stable ids: unequal, still equivalent; a payload matters
    DNodeArena<DAnPayload> c;

    c.allocate(100,
               DAnPayload{ 1 });
    c.allocate(200,
               DAnPayload{ 2 });
    c.allocate(300,
               DAnPayload{ 3 });
    c.append_child(0,
                   1);
    c.append_child(0,
                   2);

    D_AN_CHECK(c != a);
    D_AN_CHECK(equivalent(a,
                          c));

    c.data(2).m_value = 4;

    D_AN_CHECK(!equivalent(a,
                           c));

    // the children in the other order
    DNodeArena<DAnPayload> d;

    d.allocate(DAnPayload{ 1 });
    d.allocate(DAnPayload{ 3 });
    d.allocate(DAnPayload{ 2 });
    d.append_child(0,
                   1);
    d.append_child(0,
                   2);

    D_AN_CHECK(!equivalent(a,
                           d));

    // a forest of two single-node trees, in either slot order
    DNodeArena<DAnPayload> e;
    DNodeArena<DAnPayload> f;

    e.allocate(DAnPayload{ 7 });
    e.allocate(DAnPayload{ 8 });
    f.allocate(DAnPayload{ 8 });
    f.allocate(DAnPayload{ 7 });

    D_AN_CHECK(equivalent(e,
                          f));

    f.allocate(DAnPayload{ 9 });

    D_AN_CHECK(!equivalent(e,
                           f));

    e.allocate(DAnPayload{ 9 });

    D_AN_CHECK(equivalent(e,
                          f));

    // a slot freed and reused bumps its version: unequal, equivalent
    e.deallocate(2);
    e.allocate(DAnPayload{ 9 });

    D_AN_CHECK(e != f);
    D_AN_CHECK(equivalent(e,
                          f));

    // LCRS, no parent links: the same tree in two slot orders
    DNodeArena<DAnPayload, DLcrsLinkPolicy> g;
    DNodeArena<DAnPayload, DLcrsLinkPolicy> h;

    g.allocate(DAnPayload{ 1 });
    g.allocate(DAnPayload{ 2 });
    g.append_child(0,
                   1);
    h.allocate(DAnPayload{ 2 });
    h.allocate(DAnPayload{ 1 });
    h.append_child(1,
                   0);

    D_AN_CHECK(g != h);
    D_AN_CHECK(equivalent(g,
                          h));

    h.data(0).m_value = 5;

    D_AN_CHECK(!equivalent(g,
                           h));

    return true;
}

/*
tests_arena_payload_lifetime
  allocate makes the payload, deallocate destroys it at once
  Tests the following:
  - deallocate releases what a payload owns then, not when its slot is
    reused: a std::shared_ptr's count drops at once
  - an arena of payloads with no default constructor counts exactly its
    live nodes, through reuse, copy and clear
  - when a payload's construction throws, allocate leaves the arena as it
    was, and the slot it took is the next one given
*/
bool
tests_arena_payload_lifetime()
{
    const int before = DAnCounted::live();

    // a shared pointer: its count shows the release
    {
        DNodeArena<std::shared_ptr<int>, DLcrsLinkPolicy> s;

        const std::shared_ptr<int> held(new int(9));
        const DNodeId              x = s.allocate(held);

        D_AN_CHECK(held.use_count() == 2);

        s.deallocate(x);

        D_AN_CHECK(held.use_count() == 1);
        D_AN_CHECK(!s[x].has_payload());
    }

    // counted payloads: the count follows the live nodes
    {
        DNodeArena<DAnCounted, DLcrsLinkPolicy> a;

        const DNodeId x = a.allocate(DAnCounted(1));
        const DNodeId y = a.allocate(DAnCounted(2));

        a.allocate(DAnCounted(3));

        D_AN_CHECK(DAnCounted::live() == before + 3);

        a.deallocate(y);

        D_AN_CHECK(DAnCounted::live() == before + 2);
        D_AN_CHECK(a.allocate(DAnCounted(4)) == y);
        D_AN_CHECK(a.data(y).m_value  == 4);
        D_AN_CHECK(DAnCounted::live() == before + 3);

        // a copy holds its own payloads, and gives them back
        {
            const DNodeArena<DAnCounted, DLcrsLinkPolicy> b(a);

            D_AN_CHECK(DAnCounted::live() == before + 6);
            D_AN_CHECK(b == a);
        }

        D_AN_CHECK(DAnCounted::live() == before + 3);

        a.deallocate(x);
        a.clear();

        D_AN_CHECK(DAnCounted::live() == before);
    }

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    // a payload whose copy throws: the arena is as it was
    {
        DNodeArena<DAnThrowsOnCopy, DLcrsLinkPolicy> t;

        const DAnThrowsOnCopy value(7);
        bool                  thrown = false;

        try
        {
            t.allocate(value);
        }
        catch (int)
        {
            thrown = true;
        }

        D_AN_CHECK(thrown);
        D_AN_CHECK(t.size()           == 0);
        D_AN_CHECK(t.next_stable_id() == 1);
        D_AN_CHECK(t.arena_size()     == 1);
        D_AN_CHECK(!t.valid(0));
        D_AN_CHECK(t.allocate(DAnThrowsOnCopy(8)) == 0);
        D_AN_CHECK(t.size() == 1);
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    D_AN_CHECK(DAnCounted::live() == before);

    return true;
}

/*
tests_arena_binary_links
  set_left, set_right and detach under the binary policies
  Tests the following:
  - set_left and set_right link a node on their side and set its parent
  - setting a side that holds a node detaches the old one, which becomes a
    root; null_node as the child only detaches
  - detach clears whichever side of the parent holds the node, with a
    parent link and, by a scan, without one
*/
bool
tests_arena_binary_links()
{
    DNodeArena<int, DParentedBinaryLinkPolicy> p;

    const DNodeId r = p.allocate(1);
    const DNodeId l = p.allocate(2);
    const DNodeId g = p.allocate(3);
    const DNodeId m = p.allocate(4);

    p.set_left(r,
               l);
    p.set_right(r,
                g);

    D_AN_CHECK(p[r].left()   == l);
    D_AN_CHECK(p[r].right()  == g);
    D_AN_CHECK(p[l].parent() == r);
    D_AN_CHECK(p[g].parent() == r);
    D_AN_CHECK(p[r].has_children());

    p.set_left(r,
               m);

    D_AN_CHECK(p[r].left()   == m);
    D_AN_CHECK(p[m].parent() == r);
    D_AN_CHECK(p[l].parent() == null_node);

    p.set_left(r,
               null_node);

    D_AN_CHECK(p[r].left()   == null_node);
    D_AN_CHECK(p[m].parent() == null_node);

    p.detach(g);

    D_AN_CHECK(p[r].right()  == null_node);
    D_AN_CHECK(p[g].parent() == null_node);
    D_AN_CHECK(p[r].is_leaf());

    // no parent link: detach finds the parent by a scan
    DNodeArena<int, DBinaryLinkPolicy> b;

    const DNodeId br = b.allocate(1);
    const DNodeId bl = b.allocate(2);
    const DNodeId bg = b.allocate(3);

    b.set_left(br,
               bl);
    b.set_right(br,
                bg);
    b.detach(bg);

    D_AN_CHECK(b[br].left()  == bl);
    D_AN_CHECK(b[br].right() == null_node);

    b.detach(bl);

    D_AN_CHECK(b[br].is_leaf());
    D_AN_CHECK(b.size() == 3);

    return true;
}

NS_END  // testing
NS_END  // djinterp
