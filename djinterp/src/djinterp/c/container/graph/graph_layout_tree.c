/*******************************************************************************
* djinterp [container]                                       graph_layout_tree.c
*
*   Trees (graph_layout_internal.h): tidy ones, and ones wound about their
* root.
*   Any part has a tree in it. A search breadth first from the roots gives each
* node the first one that leads to it as its parent; a node no link leads to is
* a root, unless one asks to be, and a part with several is hung from a node
* that is not drawn. Links the tree does not follow are drawn between the
* places it gives.
*   The tidy tree is Buchheim, Juenger and Leipert's, which draws Walker's in
* one pass over the nodes: subtrees are pushed together until their outlines
* are a gap apart, and what a subtree is pushed is shared among those between.
* The wound one gives each node the angle its own box or its children's need,
* whichever is more, and makes its circles larger until every angle fits.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_tree.c
* link(s):   https://link.springer.com/chapter/10.1007/3-540-36151-0_32
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_internal.h"  // corresponding header
// std
#include <math.h>     // acos, asin, cos, sin, fmax, fmin, sqrt
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// FULL_TURN
//   constant: a whole turn, in radians.
static const double FULL_TURN = 6.28318530717958647692;

// dj_internal_layout_tree
//   struct: a part's tree. Its nodes are the part's and, where the part has
// more than one root, a hidden one after them that the roots hang from.
struct dj_internal_layout_tree
{
    const struct dj_graph_layout_part* part;
    uint32_t                           node_count;
    uint32_t                           root;
    bool                               hidden;    // the root is not drawn
    uint32_t*                          parent;
    struct dj_graph_layout_ends        children;  // each node's, in order
    uint32_t*                          order;     // level by level
    uint32_t*                          level;     // each node's, the root's 0
    uint32_t                           level_count;
};

// dj_internal_layout_walk
//   struct: what Buchheim's method keeps for each node.
struct dj_internal_layout_walk
{
    const struct dj_internal_layout_tree* tree;
    uint32_t*                             number;    // its place among its
                                                     // siblings
    uint32_t*                             thread;    // the next node on its
                                                     // subtree's outline
    uint32_t*                             ancestor;
    uint32_t*                             fallback;  // for a parent: whom to
                                                     // move where the ancestor
                                                     // is no sibling
    double*                               prelim;
    double*                               mod;
    double*                               change;
    double*                               shift;
};

/**
 * @brief A node's size across; the hidden root has none.
 *
 * @param[in] _tree  the tree.
 * @param[in] _node  the node.
 * @return the size.
 */
static
double
d_internal_layout_tree_breadth(
    const struct dj_internal_layout_tree* _tree,
    uint32_t                              _node
)
{
    return (_node < _tree->part->node_count)
           ? _tree->part->breadth[_node]
           : 0.0;
}

/**
 * @brief Goes on with a search breadth first until it finds nothing new.
 *
 * @param[in]     _part    the part.
 * @param[in]     _out     each node's links as their first end.
 * @param[in]     _in      each node's links as their second.
 * @param[in]     _both    whether links are followed backward too.
 * @param[in,out] _found   the nodes met, in order.
 * @param[in]     _count   how many.
 * @param[in,out] _parent  each node's parent; its own number until it is met.
 * @param[in,out] _met     whether each node is met.
 * @return how many nodes are met now.
 */
static
uint32_t
d_internal_layout_tree_search(
    const struct dj_graph_layout_part* _part,
    const struct dj_graph_layout_ends* _out,
    const struct dj_graph_layout_ends* _in,
    bool                               _both,
    uint32_t*                          _found,
    uint32_t                           _count,
    uint32_t*                          _parent,
    bool*                              _met
)
{
    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t node = _found[at];
        const uint32_t outs = _out->first[node + 1u] - _out->first[node];
        const uint32_t ins  =
            (_both) ? (_in->first[node + 1u] - _in->first[node]) : 0u;

        for (uint32_t each = 0u; each < (outs + ins); ++each)
        {
            const uint32_t other =
                (each < outs)
                ? _part->to[_out->link[_out->first[node] + each]]
                : _part->from[_in->link[_in->first[node] + (each - outs)]];

            if (!_met[other])
            {
                _met[other]      = true;
                _parent[other]   = node;
                _found[_count++] = other;
            }
        }
    }

    return _count;
}

/**
 * @brief The middle of a part's longest path, near enough: the node farthest
 *        from the first, the one farthest from that, and the one half way
 *        between.
 *
 * @param[in]     _part    the part.
 * @param[in]     _out     each node's links as their first end.
 * @param[in]     _in      each node's links as their second.
 * @param[in,out] _found   room for the nodes.
 * @param[in,out] _parent  room for the nodes.
 * @param[in,out] _met     room for the nodes.
 * @return the node.
 */
static
uint32_t
d_internal_layout_tree_middle(
    const struct dj_graph_layout_part* _part,
    const struct dj_graph_layout_ends* _out,
    const struct dj_graph_layout_ends* _in,
    uint32_t*                          _found,
    uint32_t*                          _parent,
    bool*                              _met
)
{
    uint32_t node = 0u;

    for (uint32_t pass = 0u; pass < 2u; ++pass)
    {
        for (uint32_t each = 0u; each < _part->node_count; ++each)
        {
            _met[each] = false;
        }

        _found[0]     = node;
        _parent[node] = node;
        _met[node]    = true;
        node          = _found[d_internal_layout_tree_search(_part,
                                                             _out,
                                                             _in,
                                                             true,
                                                             _found,
                                                             1u,
                                                             _parent,
                                                             _met) - 1u];
    }

    // the path back, and half of it
    uint32_t length = 0u;

    for (uint32_t at = node; _parent[at] != at; at = _parent[at])
    {
        length += 1u;
    }

    for (uint32_t step = 0u; step < (length / 2u); ++step)
    {
        node = _parent[node];
    }

    return node;
}

/**
 * @brief Finds a part's roots.
 *
 * @param[in]     _part    the part.
 * @param[in]     _out     each node's links as their first end.
 * @param[in]     _in      each node's links as their second.
 * @param[in,out] _found   receives the roots; room for the nodes.
 * @param[in,out] _parent  room for the nodes.
 * @param[in,out] _met     room for the nodes.
 * @return how many: at least 1.
 */
static
uint32_t
d_internal_layout_tree_roots(
    const struct dj_graph_layout_part* _part,
    const struct dj_graph_layout_ends* _out,
    const struct dj_graph_layout_ends* _in,
    uint32_t*                          _found,
    uint32_t*                          _parent,
    bool*                              _met
)
{
    const bool undirected =
        ((_part->options->flags & D_GRAPH_LAYOUT_FLAG_UNDIRECTED) != 0u);
    uint32_t   count      = 0u;

    // those that ask
    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        if ((_part->flags[node] & D_GRAPH_LAYOUT_NODE_FIRST) != 0u)
        {
            _found[count++] = node;
        }
    }

    // those no link leads to, where links have a direction
    for (uint32_t node = 0u; ( (count == 0u)  &&
                               (!undirected)  &&
                               (node < _part->node_count) ); ++node)
    {
        if (_in->first[node] == _in->first[node + 1u])
        {
            _found[count++] = node;

            // and the rest like it
            for (uint32_t other = node + 1u; other < _part->node_count; ++other)
            {
                if (_in->first[other] == _in->first[other + 1u])
                {
                    _found[count++] = other;
                }
            }
        }
    }

    if (count == 0u)
    {
        _found[count++] =
            (undirected) ? d_internal_layout_tree_middle(_part,
                                                         _out,
                                                         _in,
                                                         _found,
                                                         _parent,
                                                         _met) : 0u;
    }

    return count;
}

/**
 * @brief Lists each node's children, and the nodes level by level.
 *
 * @param[in,out] _tree   the tree, its parents known.
 * @param[in]     _found  the nodes in the order they were met.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_tree_list(
    struct dj_internal_layout_tree* _tree,
    const uint32_t*                 _found
)
{
    struct dj_arena* arena    = _tree->part->arena;
    const uint32_t   count    = _tree->node_count;
    uint32_t*        child    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                              uint32_t,
                                                              count);
    uint32_t*        above    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                              uint32_t,
                                                              count);
    uint32_t         children = 0u;

    _tree->order = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 count);
    _tree->level = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 count);

    if ( (!child)         ||
         (!above)         ||
         (!_tree->order)  ||
         (!_tree->level) )
    {
        return false;
    }

    // every node but the root is a child, in the order it was met
    for (uint32_t at = 0u; at < _tree->part->node_count; ++at)
    {
        if (_found[at] != _tree->root)
        {
            child[children]   = _found[at];
            above[children++] = _tree->parent[_found[at]];
        }
    }

    if (!d_graph_internal_layout_ends_make(arena,
                                           count,
                                           above,
                                           children,
                                           &_tree->children))
    {
        return false;
    }

    for (uint32_t each = 0u; each < children; ++each)
    {
        _tree->children.link[each] = child[_tree->children.link[each]];
    }

    uint32_t filled = 1u;

    _tree->order[0] = _tree->root;

    for (uint32_t at = 0u; at < filled; ++at)
    {
        const uint32_t node = _tree->order[at];

        _tree->level_count = _tree->level[node] + 1u;

        for (uint32_t each = _tree->children.first[node];
             each < _tree->children.first[node + 1u];
             ++each)
        {
            _tree->level[_tree->children.link[each]] = _tree->level[node] + 1u;
            _tree->order[filled++]                   =
                _tree->children.link[each];
        }
    }

    return true;
}

/**
 * @brief Finds the tree in a part.
 *
 * @param[in]  _part  the part.
 * @param[out] _tree  receives the tree.
 * @return true, or false without memory.
 *
 * Links are followed forward first; what that does not reach is reached
 * backward, which a part that links hold together always is.
 */
static
bool
d_internal_layout_tree_make(
    const struct dj_graph_layout_part* _part,
    struct dj_internal_layout_tree*    _tree
)
{
    const uint32_t              nodes = _part->node_count;
    struct dj_graph_layout_ends out;  // filled before it is read
    struct dj_graph_layout_ends in;   // filled before it is read
    uint32_t*                   found = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                            _part->arena,
                                            uint32_t,
                                            (size_t)nodes + 1u);
    bool*                       met   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                            _part->arena,
                                            bool,
                                            nodes);

    _tree->part        = _part;
    _tree->level_count = 0u;
    _tree->parent      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                       uint32_t,
                                                       (size_t)nodes + 1u);

    if ( (!found)                                    ||
         (!met)                                      ||
         (!_tree->parent)                            ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             nodes,
                                             _part->from,
                                             _part->link_count,
                                             &out))  ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             nodes,
                                             _part->to,
                                             _part->link_count,
                                             &in)) )
    {
        return false;
    }

    const bool     undirected =
        ((_part->options->flags & D_GRAPH_LAYOUT_FLAG_UNDIRECTED) != 0u);
    const uint32_t roots      = d_internal_layout_tree_roots(_part,
                                                             &out,
                                                             &in,
                                                             found,
                                                             _tree->parent,
                                                             met);

    _tree->hidden     = (roots > 1u);
    _tree->root       = (_tree->hidden) ? nodes : found[0];
    _tree->node_count = nodes + ((_tree->hidden) ? 1u : 0u);

    for (uint32_t node = 0u; node < nodes; ++node)
    {
        met[node] = false;
    }

    for (uint32_t at = 0u; at < roots; ++at)
    {
        met[found[at]]           = true;
        _tree->parent[found[at]] = _tree->root;
    }

    const uint32_t reached = d_internal_layout_tree_search(_part,
                                                           &out,
                                                           &in,
                                                           undirected,
                                                           found,
                                                           roots,
                                                           _tree->parent,
                                                           met);

    if (reached < nodes)
    {
        (void)d_internal_layout_tree_search(_part,
                                            &out,
                                            &in,
                                            true,
                                            found,
                                            reached,
                                            _tree->parent,
                                            met);
    }

    return d_internal_layout_tree_list(_tree,
                                       found);
}

/**
 * @brief The next node down one side of a subtree's outline.
 *
 * @param[in] _walk  the walk.
 * @param[in] _node  the node.
 * @param[in] _last  true for the far side, false for the near one.
 * @return the first or last child, or the thread; D_INTERNAL_GRAPH_LAYOUT_NIL
 *         at the outline's end.
 */
static
uint32_t
d_internal_layout_walk_down(
    const struct dj_internal_layout_walk* _walk,
    uint32_t                              _node,
    bool                                  _last
)
{
    const struct dj_graph_layout_ends* children = &_walk->tree->children;

    if (children->first[_node] == children->first[_node + 1u])
    {
        return _walk->thread[_node];
    }

    return children->link[(_last)
                          ? (children->first[_node + 1u] - 1u)
                          : children->first[_node]];
}

/**
 * @brief Pushes a node's subtree clear of those of the siblings before it.
 *
 * @param[in,out] _walk     the walk.
 * @param[in]     _node     the node.
 * @param[in]     _before   the sibling just before it.
 * @param[in]     _eldest   its first sibling.
 *
 * The outlines that face each other are followed down together; where the gap
 * is too small, the node is moved, and what it is moved is shared with the
 * siblings between it and the one it was too near.
 */
static
void
d_internal_layout_walk_push(
    struct dj_internal_layout_walk* _walk,
    uint32_t                        _node,
    uint32_t                        _before,
    uint32_t                        _eldest
)
{
    const struct dj_internal_layout_tree* tree   = _walk->tree;
    const uint32_t                        parent = tree->parent[_node];
    // down the near side of the node's subtree
    uint32_t inner = _node;
    // and down its far side
    uint32_t outer = _node;
    // down the far side of the ones before
    uint32_t facing = _before;
    // and down their near side
    uint32_t first       = _eldest;
    double   inner_sum   = _walk->mod[inner];
    double   outer_sum   = _walk->mod[outer];
    double   facing_sum  = _walk->mod[facing];
    double   first_sum   = _walk->mod[first];
    uint32_t next_facing = d_internal_layout_walk_down(_walk,
                                                       facing,
                                                       true);
    uint32_t next_inner  = d_internal_layout_walk_down(_walk,
                                                       inner,
                                                       false);

    while ( (next_facing != D_INTERNAL_GRAPH_LAYOUT_NIL) &&
            (next_inner != D_INTERNAL_GRAPH_LAYOUT_NIL) )
    {
        facing                 = next_facing;
        inner                  = next_inner;
        first                  = d_internal_layout_walk_down(_walk,
                                                             first,
                                                             false);
        outer                  = d_internal_layout_walk_down(_walk,
                                                             outer,
                                                             true);
        _walk->ancestor[outer] = _node;

        const double apart =
            ((d_internal_layout_tree_breadth(tree,
                                             facing) +
              d_internal_layout_tree_breadth(
                                                           tree,
                                                           inner)) / 2.0) +
            tree->part->options->gap;
        const double move  =
            ((_walk->prelim[facing] + facing_sum) + apart) -
            (_walk->prelim[inner] + inner_sum);

        if (move > 0.0)
        {
            const uint32_t ancestor = _walk->ancestor[facing];
            const uint32_t near_one =
                (tree->parent[ancestor] == parent)
                ? ancestor
                : _walk->fallback[parent];
            const double   share    =
                move / (double)(_walk->number[_node] - _walk->number[near_one]);

            _walk->change[_node]    -= share;
            _walk->change[near_one] += share;
            _walk->shift[_node]     += move;
            _walk->prelim[_node]    += move;
            _walk->mod[_node]       += move;
            inner_sum               += move;
            outer_sum               += move;
        }

        facing_sum += _walk->mod[facing];
        inner_sum  += _walk->mod[inner];
        first_sum  += _walk->mod[first];
        outer_sum  += _walk->mod[outer];
        next_facing = d_internal_layout_walk_down(_walk,
                                                  facing,
                                                  true);
        next_inner  = d_internal_layout_walk_down(_walk,
                                                  inner,
                                                  false);
    }

    // the longer outline goes on from the shorter one's end
    if ( (next_facing != D_INTERNAL_GRAPH_LAYOUT_NIL) &&
         (d_internal_layout_walk_down(_walk,
                                      outer,
                                      true) == D_INTERNAL_GRAPH_LAYOUT_NIL) )
    {
        _walk->thread[outer] = next_facing;
        _walk->mod[outer]   += facing_sum - outer_sum;
    }

    if ( (next_inner != D_INTERNAL_GRAPH_LAYOUT_NIL) &&
         (d_internal_layout_walk_down(_walk,
                                      first,
                                      false) == D_INTERNAL_GRAPH_LAYOUT_NIL) )
    {
        _walk->thread[first]    = next_inner;
        _walk->mod[first]      += inner_sum - first_sum;
        _walk->fallback[parent] = _node;
    }

    return;
}

/**
 * @brief Places a node over its children, beside the sibling before it, and
 *        pushes its subtree clear.
 *
 * @param[in,out] _walk  the walk, every level below the node's done.
 * @param[in]     _node  the node.
 */
static
void
d_internal_layout_walk_node(
    struct dj_internal_layout_walk* _walk,
    uint32_t                        _node
)
{
    const struct dj_internal_layout_tree* tree   = _walk->tree;
    const uint32_t                        first  = tree->children.first[_node];
    const uint32_t                        end    =
        tree->children.first[_node + 1u];
    double                                middle = 0.0;
    double                                shift  = 0.0;
    double                                change = 0.0;

    // what each child was moved, shared out among those before it
    for (uint32_t at = end; at > first; --at)
    {
        const uint32_t child = tree->children.link[at - 1u];

        _walk->prelim[child] += shift;
        _walk->mod[child]    += shift;
        change               += _walk->change[child];
        shift                += _walk->shift[child] + change;
    }

    if (end > first)
    {
        middle =
            (_walk->prelim[tree->children.link[first]] +
             _walk->prelim[tree->children.link[end - 1u]]) / 2.0;
    }

    // the first of its siblings, or the root
    if ( (_node == tree->root) ||
         (_walk->number[_node] == 0u) )
    {
        _walk->prelim[_node] = middle;

        return;
    }

    const uint32_t eldest = tree->children.first[tree->parent[_node]];
    const uint32_t before =
        tree->children.link[eldest + _walk->number[_node] - 1u];

    _walk->prelim[_node] = _walk->prelim[before] +
                           ((d_internal_layout_tree_breadth(
                                                         tree,
                                                         before) +
                             d_internal_layout_tree_breadth(
                                                                       tree,
                                                                       _node)) /
                            2.0) + tree->part->options->gap;
    _walk->mod[_node]    = _walk->prelim[_node] - middle;
    d_internal_layout_walk_push(_walk,
                                _node,
                                before,
                                tree->children.link[eldest]);

    return;
}

/**
 * @brief Makes a walk over a tree.
 *
 * @param[in]  _tree  the tree.
 * @param[out] _walk  receives the walk.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_walk_make(
    const struct dj_internal_layout_tree* _tree,
    struct dj_internal_layout_walk*       _walk
)
{
    struct dj_arena* arena = _tree->part->arena;
    const uint32_t   count = _tree->node_count;

    _walk->tree     = _tree;
    _walk->number   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    uint32_t,
                                                    count);
    _walk->thread   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    uint32_t,
                                                    count);
    _walk->ancestor = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    uint32_t,
                                                    count);
    _walk->fallback = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    uint32_t,
                                                    count);
    _walk->prelim   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    double,
                                                    count);
    _walk->mod      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    double,
                                                    count);
    _walk->change   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    double,
                                                    count);
    _walk->shift    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                    double,
                                                    count);

    if ( (!_walk->number)    ||
         (!_walk->thread)    ||
         (!_walk->ancestor)  ||
         (!_walk->fallback)  ||
         (!_walk->prelim)    ||
         (!_walk->mod)       ||
         (!_walk->change)    ||
         (!_walk->shift) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < count; ++node)
    {
        const uint32_t first = _tree->children.first[node];
        const uint32_t end   = _tree->children.first[node + 1u];

        _walk->thread[node]   = D_INTERNAL_GRAPH_LAYOUT_NIL;
        _walk->ancestor[node] = node;
        _walk->fallback[node] =
            (end > first) ? _tree->children.link[first] : node;

        for (uint32_t at = first; at < end; ++at)
        {
            _walk->number[_tree->children.link[at]] = at - first;
        }
    }

    return true;
}

/**
 * @brief Gives each of a tree's levels its depth, and the parts' nodes their
 *        places along it.
 *
 * @param[in]     _tree  the tree.
 * @param[in,out] _part  the part; receives each node's layer and place along.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_tree_along(
    const struct dj_internal_layout_tree* _tree,
    struct dj_graph_layout_part*          _part
)
{
    const uint32_t skipped = (_tree->hidden) ? 1u : 0u;
    double*        depth   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                           double,
                                                           _tree->level_count);
    double*        start   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                 _part->arena,
                                 double,
                                 (size_t)_tree->level_count + 1u);

    if ( (!depth) ||
         (!start) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        _part->layer[node]        = _tree->level[node] - skipped;
        depth[_part->layer[node]] = fmax(depth[_part->layer[node]],
                                         _part->depth[node]);
    }

    for (uint32_t level = 0u; level < _tree->level_count; ++level)
    {
        start[level + 1u] =
            start[level] + depth[level] + _part->options->layer_gap;
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const uint32_t level = _part->layer[node];

        _part->along[node] =
            start[level] +
            (_part->options->align * (depth[level] - _part->depth[node])) +
            (_part->depth[node] / 2.0);
    }

    return true;
}


//==============================================================================
// 2.  THE TIDY TREE
//==============================================================================

/*
d_graph_internal_layout_tree
  Buchheim's method asks that a node's children, and its siblings before it, be
done before it is: going through the levels from the last to the first, each in
order, does that, and needs no call within a call however deep the tree. Then
every node takes its own place and what its forebears were moved.
*/
bool
d_graph_internal_layout_tree(
    struct dj_graph_layout_part* _part
)
{
    struct dj_internal_layout_tree tree;  // filled before it is read
    struct dj_internal_layout_walk walk;  // filled before it is read

    if ( (!d_internal_layout_tree_make(_part,
                                       &tree))  ||
         (!d_internal_layout_walk_make(&tree,
                                       &walk))  ||
         (!d_internal_layout_tree_along(&tree,
                                        _part)) )
    {
        return false;
    }

    // a level at a time, from the last
    uint32_t end = tree.node_count;

    while (end > 0u)
    {
        uint32_t first = end - 1u;

        while ( (first > 0u) &&
                (tree.level[tree.order[first - 1u]] ==
                 tree.level[tree.order[end - 1u]]) )
        {
            first -= 1u;
        }

        for (uint32_t at = first; at < end; ++at)
        {
            d_internal_layout_walk_node(&walk,
                                        tree.order[at]);
        }

        end = first;
    }

    // from the root down, what is above a node is what it was moved
    double* above = walk.shift;

    above[tree.root] = 0.0;

    for (uint32_t at = 0u; at < tree.node_count; ++at)
    {
        const uint32_t node = tree.order[at];

        above[node] =
            (node == tree.root)
            ? 0.0
            : (above[tree.parent[node]] + walk.mod[tree.parent[node]]);

        if (node < _part->node_count)
        {
            _part->across[node] = walk.prelim[node] + above[node];
        }
    }

    return true;
}


//==============================================================================
// 3.  THE WOUND TREE
//==============================================================================

/**
 * @brief The angle each node needs: its own box's on its circle, or its
 *        children's together, whichever is more.
 *
 * @param[in]  _tree    the tree.
 * @param[in]  _half    half of each node's room, from corner to corner.
 * @param[in]  _radius  each level's circle.
 * @param[out] _need    receives the angles.
 * @return what the root's children need together.
 */
static
double
d_internal_layout_radial_need(
    const struct dj_internal_layout_tree* _tree,
    const double*                         _half,
    const double*                         _radius,
    double*                               _need
)
{
    double sum = 0.0;

    // from the last node back, so that a node's children come before it
    for (uint32_t at = _tree->node_count; at > 0u; --at)
    {
        const uint32_t node   = _tree->order[at - 1u];
        const double   radius = _radius[_tree->level[node]];

        sum = 0.0;

        for (uint32_t each = _tree->children.first[node];
             each < _tree->children.first[node + 1u];
             ++each)
        {
            sum += _need[_tree->children.link[each]];
        }

        _need[node] = (radius > 0.0) ? fmax(
            sum,
            2.0 * asin(fmin(1.0,
                            _half[node] / radius))) : FULL_TURN;
    }

    return sum;
}

/**
 * @brief Gives each level its circle: as far apart as their nodes and the gap
 *        ask, and all made larger while the angles needed pass a whole turn.
 *
 * @param[in]  _tree    the tree.
 * @param[in]  _half    half of each node's room, from corner to corner.
 * @param[out] _radius  receives each level's circle; zeroed.
 * @param[out] _need    receives the angle each node needs.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_radial_circles(
    const struct dj_internal_layout_tree* _tree,
    const double*                         _half,
    double*                               _radius,
    double*                               _need
)
{
    const struct dj_graph_layout_options* options = _tree->part->options;
    double*                               widest  =
        D_INTERNAL_GRAPH_LAYOUT_ARRAY(_tree->part->arena,
                                      double,
                                      _tree->level_count);

    if (!widest)
    {
        return false;
    }

    for (uint32_t node = 0u; node < _tree->part->node_count; ++node)
    {
        widest[_tree->level[node]] = fmax(widest[_tree->level[node]],
                                          _half[node]);
    }

    for (uint32_t level = 1u; level < _tree->level_count; ++level)
    {
        const double boxes =
            (widest[level - 1u] + widest[level]) - options->gap;

        _radius[level] = _radius[level - 1u] + boxes + options->layer_gap;
    }

    for (uint32_t pass = 0u; pass < 16u; ++pass)
    {
        const double sum = d_internal_layout_radial_need(_tree,
                                                         _half,
                                                         _radius,
                                                         _need);

        if (sum <= (FULL_TURN * (1.0 + 1e-9)))
        {
            break;
        }

        for (uint32_t level = 1u; level < _tree->level_count; ++level)
        {
            _radius[level] *= (sum / FULL_TURN);
        }
    }

    return true;
}

/**
 * @brief Shares a node's angle among its children by what each needs.
 *
 * @param[in]     _tree    the tree.
 * @param[in]     _node    the node.
 * @param[in]     _radius  each level's circle.
 * @param[in]     _need    the angle each node needs.
 * @param[in,out] _share   the angle each node has; the node's is known.
 * @param[in,out] _angle   the way each node lies; the node's is known.
 *
 * No more of the angle is shared than keeps the children's links from running
 * back through the node's own circle.
 */
static
void
d_internal_layout_radial_share(
    const struct dj_internal_layout_tree* _tree,
    uint32_t                              _node,
    const double*                         _radius,
    const double*                         _need,
    double*                               _share,
    double*                               _angle
)
{
    const uint32_t level = _tree->level[_node];
    const uint32_t first = _tree->children.first[_node];
    const uint32_t end   = _tree->children.first[_node + 1u];
    double         sum   = 0.0;

    for (uint32_t each = first; each < end; ++each)
    {
        sum += _need[_tree->children.link[each]];
    }

    const bool   bounded = ( (end > first)  &&
                             (level > 0u)   &&
                             (_radius[level] < _radius[level + 1u]) );
    const double most    =
        (bounded)
        ? (2.0 * acos(_radius[level] / _radius[level + 1u]))
        : FULL_TURN;
    const double given   = fmax(sum,
                                fmin(_share[_node],
                                     most));
    double       from    = _angle[_node] - (given / 2.0);

    for (uint32_t each = first; each < end; ++each)
    {
        const uint32_t child = _tree->children.link[each];

        // nodes that need no angle at all share alike
        _share[child] =
            given * ((sum > 0.0)
                     ? (_need[child] / sum)
                     : (1.0 / (double)(end - first)));

        // the root's first child is at the top
        if ( (level == 0u) &&
             (each == first) )
        {
            from = -(FULL_TURN / 4.0) - (_share[child] / 2.0);
        }

        _angle[child] = from + (_share[child] / 2.0);
        from         += _share[child];
    }

    return;
}

/*
d_graph_internal_layout_radial
  The circles, then from the root out each node's angle shared among its
children, which gives every node its place.
*/
bool
d_graph_internal_layout_radial(
    struct dj_graph_layout_part* _part
)
{
    struct dj_internal_layout_tree tree;  // filled before it is read

    if (!d_internal_layout_tree_make(_part,
                                     &tree))
    {
        return false;
    }

    double* half   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   tree.node_count);
    double* need   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   tree.node_count);
    double* angle  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   tree.node_count);
    double* share  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   tree.node_count);
    double* radius = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   tree.level_count);

    if ( (!half)   ||
         (!need)   ||
         (!angle)  ||
         (!share)  ||
         (!radius) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const double depth   = _part->depth[node];
        const double breadth = _part->breadth[node];
        const double corner  = sqrt((depth * depth) + (breadth * breadth));

        half[node]         = (corner + _part->options->gap) / 2.0;
        _part->layer[node] = tree.level[node] - ((tree.hidden) ? 1u : 0u);
    }

    if (!d_internal_layout_radial_circles(&tree,
                                          half,
                                          radius,
                                          need))
    {
        return false;
    }

    share[tree.root] = FULL_TURN;

    for (uint32_t at = 0u; at < tree.node_count; ++at)
    {
        const uint32_t node     = tree.order[at];
        const double   distance = radius[tree.level[node]];

        d_internal_layout_radial_share(&tree,
                                       node,
                                       radius,
                                       need,
                                       share,
                                       angle);

        if (node < _part->node_count)
        {
            _part->along[node]  = distance * cos(angle[node]);
            _part->across[node] = distance * sin(angle[node]);
        }
    }

    return true;
}
