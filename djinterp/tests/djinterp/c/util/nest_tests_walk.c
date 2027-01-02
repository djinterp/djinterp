/*******************************************************************************
* djinterp [utility]                                           nest_tests_walk.c
*
* The nest suite: every block. Each test builds a small tree by hand, describes
* its node, and holds the walker's answers to the links that were written.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/nest_tests_walk.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./nest_tests.h"  // corresponding header

// std
#include <stddef.h>  // offsetof, size_t
#include <string.h>  // memcpy
// djinterp
#include "../../../../inc/djinterp/c/util/nest.h"                // d_nest_*
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// dj_tests_nest_linked
//   struct: a node that keeps its parent, first child and both siblings by
// address, in an order of its own, with the payload among them.
struct dj_tests_nest_linked
{
    struct dj_tests_nest_linked* next;
    int                          value;
    struct dj_tests_nest_linked* parent;
    struct dj_tests_nest_linked* first;
    struct dj_tests_nest_linked* previous;
};

// dj_tests_nest_listed
//   struct: a node that points to an array of its children's addresses, with
// the array's count beside it.
struct dj_tests_nest_listed
{
    const char*                   name;
    struct dj_tests_nest_listed*  parent;
    struct dj_tests_nest_listed** children;
    size_t                        count;
};

// dj_tests_nest_slotted
//   struct: a node that holds its children's addresses itself, four at most.
struct dj_tests_nest_slotted
{
    struct dj_tests_nest_slotted* children[4];
    struct dj_tests_nest_slotted* parent;
    uint8_t                       count;
};

// dj_tests_nest_indexed
//   struct: a node of an arena, its neighbours kept as 16-bit subscripts.
struct dj_tests_nest_indexed
{
    uint16_t parent;
    uint16_t first;
    uint16_t next;
    uint16_t value;
};

// dj_tests_nest_placed
//   struct: a node whose neighbours are kept as 32-bit displacements.
struct dj_tests_nest_placed
{
    int32_t value;
    int32_t parent;
    int32_t first;
    int32_t next;
};

// dj_tests_nest_computed
//   struct: a node that keeps the function its next sibling comes from.
struct dj_tests_nest_computed
{
    int             value;
    fn_nest_resolve resolve;
};

// dj_tests_nest_computing
//   struct: a node that points to an array of functions, one for each child.
struct dj_tests_nest_computing
{
    const fn_nest_resolve* resolvers;
    size_t                 count;
};

/*
d_tests_nest_siblings
  Tests the following:
  - a root's three children are counted, and reached by position, by either
    sibling's link and by each loop, in order
  - each child's parent is the root, which has none
  - a node without children is a leaf; one past the last child is none
*/
bool
d_tests_nest_siblings(void)
{
    struct dj_tests_nest_linked nodes[4] = { { NULL, 0, NULL, NULL, NULL } };
    struct dj_nest_desc         shape    = D_NEST_DESC_CHILD_SIBLING(
        struct dj_tests_nest_linked, value, 0, parent, first, next,
        D_NEST_KIND_POINTER, D_NEST_FLAG_NONE);

    shape.links[D_NEST_SLOT_PREV_SIBLING] =
        d_nest_link_make((uint32_t)offsetof(struct dj_tests_nest_linked,
                                            previous),
                         (uint32_t)sizeof(void*),
                         D_NEST_KIND_POINTER,
                         false);

    const struct dj_nest_view view = d_nest_view_make(&shape,
                                                      NULL,
                                                      0u,
                                                      0u,
                                                      0u);

    nodes[0].first = &nodes[1];

    // the three children, each beside the last
    for (size_t i = 1u; i < 4u; ++i)
    {
        nodes[i].parent   = &nodes[0];
        nodes[i].next     = (i < 3u) ? &nodes[i + 1u] : NULL;
        nodes[i].previous = (i > 1u) ? &nodes[i - 1u] : NULL;
    }

    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &nodes[0]) == 3u);
    D_TEST_EXPECT(d_nest_is_root(&view,
                                 &nodes[0]));
    D_TEST_EXPECT(!d_nest_is_leaf(&view,
                                  &nodes[0]));
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &nodes[0],
                                  3u) == NULL);

    for (size_t i = 1u; i < 4u; ++i)
    {
        D_TEST_EXPECT(d_nest_child_at(&view,
                                      &nodes[0],
                                      i - 1u) == &nodes[i]);
        D_TEST_EXPECT(d_nest_parent(&view,
                                    &nodes[i]) == &nodes[0]);
        D_TEST_EXPECT(d_nest_next_sibling(&view,
                                          &nodes[i]) == nodes[i].next);
        D_TEST_EXPECT(d_nest_prev_sibling(&view,
                                          &nodes[i]) == nodes[i].previous);
        D_TEST_EXPECT(d_nest_is_leaf(&view,
                                     &nodes[i]));
    }

    const void* child = NULL;
    size_t      index = 0u;
    size_t      seen  = 0u;

    D_NEST_FOR_EACH_CHILD(&view, &nodes[0], index, child)
    {
        ++seen;
        D_TEST_EXPECT(child == &nodes[seen]);
    }

    D_TEST_EXPECT(seen == 3u);
    seen = 0u;

    D_NEST_FOR_EACH_SIBLING_CHILD(&view, &nodes[0], child)
    {
        ++seen;
        D_TEST_EXPECT(child == &nodes[seen]);
    }

    D_TEST_EXPECT(seen == 3u);
    seen = 0u;

    D_NEST_FOR_EACH_ANCESTOR(&view, &nodes[3], child)
    {
        ++seen;
        D_TEST_EXPECT(child == &nodes[0]);
    }

    D_TEST_EXPECT(seen == 1u);

    return true;
}

/*
d_tests_nest_array_by_pointer
  Tests the following:
  - a node that points to its children's array is described by one macro, its
    children counted by the member beside the array and reached in order
  - one past the count is none, though the array has more
  - a node with no array and no count is a leaf
  - an array of displacements from the node is measured from the node, and not
    from the array
*/
bool
d_tests_nest_array_by_pointer(void)
{
    static const struct dj_nest_desc SHAPE = D_NEST_DESC_CHILD_ARRAY(
        struct dj_tests_nest_listed, name, 0, parent, children, count,
        struct dj_tests_nest_listed*, D_NEST_KIND_POINTER,
        D_NEST_FLAG_ARRAY_INDIRECT);

    struct dj_tests_nest_listed  root     = { "root", NULL, NULL, 0u };
    struct dj_tests_nest_listed  one      = { "one", &root, NULL, 0u };
    struct dj_tests_nest_listed  two      = { "two", &root, NULL, 0u };
    struct dj_tests_nest_listed* listed[] = { &one, &two, &root };
    const struct dj_nest_view    view     = d_nest_view_make(&SHAPE,
                                                             NULL,
                                                             0u,
                                                             0u,
                                                             0u);

    root.children = listed;
    root.count    = 2u;

    D_TEST_EXPECT(d_nest_desc_has_children_array(&SHAPE));
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &root) == 2u);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &root,
                                  0u) == &one);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &root,
                                  1u) == &two);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &root,
                                  2u) == NULL);
    D_TEST_EXPECT(d_nest_parent(&view,
                                &two) == &root);
    D_TEST_EXPECT(d_nest_is_leaf(&view,
                                 &one));

    // the same shape over a run of nodes, its array holding displacements
    struct dj_tests_nest_listed run[3]  = { { "run", NULL, NULL, 2u } };
    int64_t                     away[2] = { (int64_t)sizeof(run[0]),
                                            (int64_t)(2u * sizeof(run[0])) };
    struct dj_nest_desc         shape   = SHAPE;
    struct dj_nest_view         along   = d_nest_view_make(&shape,
                                                           NULL,
                                                           0u,
                                                           0u,
                                                           0u);
    void*                       held    = away;

    memcpy(&run[0].children,
           &held,
           sizeof(held));
    shape.children.kind   = D_NEST_KIND_SELF_OFFSET;
    shape.children.stride = (uint32_t)sizeof(away[0]);

    D_TEST_EXPECT(d_nest_child_at(&along,
                                  &run[0],
                                  0u) == &run[1]);
    D_TEST_EXPECT(d_nest_child_at(&along,
                                  &run[0],
                                  1u) == &run[2]);

    return true;
}

/*
d_tests_nest_array_inside
  Tests the following:
  - children whose addresses are in the node itself are reached in order
  - a count that says more than the node has room for reaches no further than
    the node
*/
bool
d_tests_nest_array_inside(void)
{
    static const struct dj_nest_desc SHAPE = D_NEST_DESC_CHILD_ARRAY(
        struct dj_tests_nest_slotted, count, 0, parent, children, count,
        struct dj_tests_nest_slotted*, D_NEST_KIND_POINTER, D_NEST_FLAG_NONE);

    struct dj_tests_nest_slotted nodes[3] = { { { NULL }, NULL, 0u } };
    const struct dj_nest_view    view     = d_nest_view_make(&SHAPE,
                                                             NULL,
                                                             0u,
                                                             0u,
                                                             0u);

    nodes[0].children[0] = &nodes[1];
    nodes[0].children[1] = &nodes[2];
    nodes[0].count       = 2u;

    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &nodes[0]) == 2u);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &nodes[0],
                                  0u) == &nodes[1]);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &nodes[0],
                                  1u) == &nodes[2]);

    nodes[0].count = 200u;

    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &nodes[0],
                                  100u) == NULL);

    return true;
}

/*
d_tests_nest_index
  Tests the following:
  - in an arena whose first node is kept empty, an index of 0 is no neighbour
  - in one that counts from 0, an index of all ones is none, at the width of
    the field and not of a wider one, and 0 is the first node
  - an index past the arena's count is none
  - a stride wider than the node reaches nodes that lie in something larger
*/
bool
d_tests_nest_index(void)
{
    struct dj_tests_nest_indexed arena[4] =
    {
        { 0u, 0u, 0u, 0u },
        { 0u, 2u, 0u, 10u },
        { 1u, 0u, 3u, 20u },
        { 1u, 0u, 9u, 30u }
    };
    struct dj_nest_desc shape = D_NEST_DESC_CHILD_SIBLING(
        struct dj_tests_nest_indexed, value, 0, parent, first, next,
        D_NEST_KIND_INDEX, D_NEST_FLAG_NONE);
    struct dj_nest_view view  = d_nest_view_make(&shape,
                                                 arena,
                                                 4u,
                                                 0u,
                                                 0u);

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &arena[1]) == &arena[2]);
    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &arena[2]) == &arena[3]);
    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &arena[3]) == NULL);
    D_TEST_EXPECT(d_nest_is_root(&view,
                                 &arena[1]));
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &arena[1]) == 2u);

    shape.flags     = D_NEST_FLAG_INDEX_SENTINEL_MAX;
    arena[2].parent = 0u;
    arena[2].first  = 0xFFFFu;

    D_TEST_EXPECT(d_nest_parent(&view,
                                &arena[2]) == &arena[0]);
    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &arena[2]) == NULL);

    // every other node, as of an arena whose nodes are twice as wide
    view = d_nest_view_make(&shape,
                            arena,
                            2u,
                            (uint32_t)(2u * sizeof(arena[0])),
                            0u);

    D_TEST_EXPECT(d_nest_arena_at(&view,
                                  1u) == &arena[2]);
    D_TEST_EXPECT(d_nest_arena_at(&view,
                                  2u) == NULL);

    return true;
}

/*
d_tests_nest_offset
  Tests the following:
  - a displacement from the arena's base reaches a node, and 0 none; one that
    leads out of an arena whose count is known is none either
  - a displacement from the node reaches one before it and one after it
  - a tree whose links are displacements from the node is walked in a copy of
    it elsewhere, to the copy's own nodes
*/
bool
d_tests_nest_offset(void)
{
    const int32_t               size     =
        (int32_t)sizeof(struct dj_tests_nest_placed);
    struct dj_tests_nest_placed nodes[3] =
    {
        { 1, 0, size, 0 },
        { 2, 0, 0, 2 * size },
        { 3, size, 0, 0 }
    };
    struct dj_tests_nest_placed moved[3] = { { 0, 0, 0, 0 } };
    struct dj_nest_desc         shape    = D_NEST_DESC_CHILD_SIBLING(
        struct dj_tests_nest_placed, value, 0, parent, first, next,
        D_NEST_KIND_OFFSET, D_NEST_FLAG_NONE);
    struct dj_nest_view         view     = d_nest_view_make(&shape,
                                                            nodes,
                                                            3u,
                                                            0u,
                                                            0u);

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &nodes[0]) == &nodes[1]);
    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &nodes[1]) == &nodes[2]);
    D_TEST_EXPECT(d_nest_parent(&view,
                                &nodes[2]) == &nodes[1]);
    D_TEST_EXPECT(d_nest_parent(&view,
                                &nodes[1]) == NULL);

    nodes[2].next = 3 * size;

    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &nodes[2]) == NULL);

    nodes[2].next = -size;

    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &nodes[2]) == NULL);

    nodes[2].next = 0;

    // the same tree, each link measured from its own node
    shape.links[D_NEST_SLOT_PARENT].kind       = D_NEST_KIND_SELF_OFFSET;
    shape.links[D_NEST_SLOT_FIRST_CHILD].kind  = D_NEST_KIND_SELF_OFFSET;
    shape.links[D_NEST_SLOT_NEXT_SIBLING].kind = D_NEST_KIND_SELF_OFFSET;
    nodes[1].parent                            = -size;
    nodes[1].next                              = size;
    nodes[2].parent                            = -2 * size;

    memcpy(moved,
           nodes,
           sizeof(moved));
    view = d_nest_view_make(&shape,
                            NULL,
                            0u,
                            0u,
                            0u);

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &moved[0]) == &moved[1]);
    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &moved[1]) == &moved[2]);
    D_TEST_EXPECT(d_nest_parent(&view,
                                &moved[1]) == &moved[0]);
    D_TEST_EXPECT(d_nest_parent(&view,
                                &moved[2]) == &moved[0]);
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &moved[0]) == 2u);

    return true;
}

/**
 * @brief A resolver: the address after the node's, counted in the slot's
 *        number, and in the context's own where there is one.
 *
 * @param[in] _node     the node.
 * @param[in] _slot     the slot asked for.
 * @param[in] _context  a `size_t` to add, or NULL.
 * @return the address.
 */
static
const void*
d_internal_tests_nest_after(
    const void* _node,
    uint32_t    _slot,
    void*       _context
)
{
    const size_t more = (_context) ? *(const size_t*)_context : 0u;

    return (const unsigned char*)_node + _slot + more;
}

/*
d_tests_nest_resolver
  Tests the following:
  - a link with no field asks the view's function, which is given the node, the
    slot and the view's context
  - a link whose field holds a function asks that one, and not the view's
  - without either there is no neighbour
  - a function that a child array holds is given the node too, not the array
*/
bool
d_tests_nest_resolver(void)
{
    struct dj_tests_nest_computed node  = { 0, d_internal_tests_nest_after };
    unsigned char* const          at    = (unsigned char*)&node;
    size_t                        more  = 7u;
    struct dj_nest_desc           shape =
        D_NEST_DESC_INIT(struct dj_tests_nest_computed);
    struct dj_nest_view           view  = d_nest_view_make(&shape,
                                                           NULL,
                                                           0u,
                                                           0u,
                                                           0u);

    shape.links[D_NEST_SLOT_FIRST_CHILD] = d_nest_link_make(
        0u,
        0u,
        D_NEST_KIND_RESOLVER,
        false);

    D_TEST_EXPECT(d_nest_link_is_present(&shape.links[D_NEST_SLOT_FIRST_CHILD]));
    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &node) == NULL);

    view.resolve = d_internal_tests_nest_after;
    view.context = &more;

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &node) ==
                  at + D_NEST_SLOT_FIRST_CHILD + more);

    shape.links[D_NEST_SLOT_NEXT_SIBLING] = d_nest_link_make(
        (uint32_t)offsetof(struct dj_tests_nest_computed, resolve),
        (uint32_t)sizeof(fn_nest_resolve),
        D_NEST_KIND_RESOLVER,
        false);
    view.resolve                          = NULL;

    D_TEST_EXPECT(d_nest_next_sibling(&view,
                                      &node) ==
                  at + D_NEST_SLOT_NEXT_SIBLING + more);

    // a node that points to an array of one function
    struct dj_tests_nest_computing family = { &node.resolve, 1u };

    shape = (struct dj_nest_desc)
        D_NEST_DESC_INIT(struct dj_tests_nest_computing);
    shape.children.array  = d_kv_field_make(
        (uint32_t)offsetof(struct dj_tests_nest_computing, resolvers),
        (uint32_t)sizeof(family.resolvers),
        0,
        D_KV_FLAG_NONE);
    shape.children.count  = d_kv_field_make(
        (uint32_t)offsetof(struct dj_tests_nest_computing, count),
        (uint32_t)sizeof(family.count),
        0,
        D_KV_FLAG_NONE);
    shape.children.stride = (uint32_t)sizeof(fn_nest_resolve);
    shape.children.kind   = D_NEST_KIND_RESOLVER;
    shape.children.flags  = D_NEST_FLAG_ARRAY_INDIRECT;
    view                  = d_nest_view_make(&shape,
                                             NULL,
                                             0u,
                                             0u,
                                             0u);

    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &family,
                                  0u) ==
                  (unsigned char*)&family + D_NEST_SLOT_FIRST_CHILD);

    return true;
}

/*
d_tests_nest_payload
  Tests the following:
  - a payload in the node has its address, its width and a copy
  - a copy is refused where the room is less than the payload
  - a payload the node points to has the address pointed to, and is not copied
  - a node type with none has no address and a width of 0
*/
bool
d_tests_nest_payload(void)
{
    struct dj_tests_nest_linked  inside  = { NULL, 1234, NULL, NULL, NULL };
    struct dj_tests_nest_listed  pointed = { "a name", NULL, NULL, 0u };
    int                          copy    = 0;
    unsigned char                narrow  = 0u;
    struct dj_nest_desc          shape   = D_NEST_DESC_CHILD_SIBLING(
        struct dj_tests_nest_linked, value, 0, parent, first, next,
        D_NEST_KIND_POINTER, D_NEST_FLAG_NONE);
    struct dj_nest_view          view    = d_nest_view_make(&shape,
                                                            NULL,
                                                            0u,
                                                            0u,
                                                            0u);

    D_TEST_EXPECT(d_nest_payload(&view,
                                 &inside) == &inside.value);
    D_TEST_EXPECT(d_nest_payload_size(&view) == sizeof(int));
    D_TEST_EXPECT( (d_nest_payload_read(&view,
                                        &inside,
                                        &copy,
                                        sizeof(copy))) &&
                   (copy == 1234) );
    D_TEST_EXPECT(!d_nest_payload_read(&view,
                                       &inside,
                                       &narrow,
                                       sizeof(narrow)));

    const struct dj_nest_desc listed = D_NEST_DESC_CHILD_ARRAY(
        struct dj_tests_nest_listed, name, 0, parent, children, count,
        struct dj_tests_nest_listed*, D_NEST_KIND_POINTER,
        D_NEST_FLAG_PAYLOAD_INDIRECT | D_NEST_FLAG_ARRAY_INDIRECT);

    view = d_nest_view_make(&listed,
                            NULL,
                            0u,
                            0u,
                            0u);

    D_TEST_EXPECT(d_nest_payload(&view,
                                 &pointed) == pointed.name);
    D_TEST_EXPECT(!d_nest_payload_read(&view,
                                       &pointed,
                                       &copy,
                                       sizeof(copy)));

    shape.payload.size = 0u;
    view.desc          = &shape;

    D_TEST_EXPECT(d_nest_payload(&view,
                                 &inside) == NULL);
    D_TEST_EXPECT(d_nest_payload_size(&view) == 0u);

    return true;
}

/*
d_tests_nest_nothing
  Tests the following:
  - a view bound to nothing, no view and no node have no neighbour, no child
    and no payload
  - a link of a kind this version does not define is none, and so is a slot
  - a link whose field lies past the node is not read
  - a chain that comes back on itself is walked as far as the view's limit, or
    as the arena's count, and no further
*/
bool
d_tests_nest_nothing(void)
{
    struct dj_tests_nest_linked node  = { NULL, 0, NULL, NULL, NULL };
    struct dj_nest_desc         shape = D_NEST_DESC_CHILD_SIBLING(
        struct dj_tests_nest_linked, value, 0, parent, first, next,
        D_NEST_KIND_POINTER, D_NEST_FLAG_NONE);
    struct dj_nest_view         view  = d_nest_view_make(NULL,
                                                         NULL,
                                                         0u,
                                                         0u,
                                                         0u);

    D_TEST_EXPECT(!d_nest_view_is_valid(&view));
    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &node) == NULL);
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &node) == 0u);
    D_TEST_EXPECT(d_nest_payload(&view,
                                 &node) == NULL);
    D_TEST_EXPECT(d_nest_first_child(NULL,
                                     &node) == NULL);

    // a chain of one node that is its own sibling
    node.first = &node;
    node.next  = &node;
    view       = d_nest_view_make(&shape,
                                  NULL,
                                  0u,
                                  0u,
                                  5u);

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     NULL) == NULL);
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &node) == 5u);
    D_TEST_EXPECT(d_nest_child_at(&view,
                                  &node,
                                  5u) == NULL);

    view.walk_limit  = 0u;
    view.arena_count = 9u;

    D_TEST_EXPECT(d_nest_walk_limit(&view) == 9u);
    D_TEST_EXPECT(d_nest_child_count(&view,
                                     &node) == 9u);

    D_TEST_EXPECT(d_nest_resolve(&view,
                                 &node,
                                 D_NEST_SLOT_COUNT) == NULL);

    const struct dj_nest_link unknown = d_nest_link_make(0u,
                                                         8u,
                                                         D_NEST_KIND_COUNT,
                                                         false);

    D_TEST_EXPECT(!d_nest_link_is_present(&unknown));

    shape.links[D_NEST_SLOT_FIRST_CHILD].field.offset = shape.node_size - 1u;

    D_TEST_EXPECT(d_nest_first_child(&view,
                                     &node) == NULL);

    return true;
}
