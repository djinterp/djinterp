/*******************************************************************************
* djinterp [functional]                                                   free.c
*
* TBA
*
*
* path:      /src/djinterp/c/functional/free.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/free.h"  // corresponding header


/*
d_value_arena_init
  Initialises a bump arena for the values a map or traverse produces.
*/
bool
d_value_arena_init(
    struct dj_value_arena* _arena,
    void*                  _bytes,
    size_t                 _value_size,
    size_t                 _capacity
)
{
    // an unusable request leaves the arena untouched
    if ( (!_arena)         ||
         (!_bytes)         ||
         (_value_size == 0) )
    {
        return false;
    }

    _arena->bytes      = (unsigned char*)_bytes;
    _arena->value_size = _value_size;
    _arena->capacity   = _capacity;
    _arena->used       = 0;

    return true;
}

/*
d_value_arena_take
  Bumps one value slot off the arena.
*/
void*
d_value_arena_take(
    struct dj_value_arena* _arena
)
{

    // an exhausted or unusable arena yields nothing
    if ( (!_arena)                        ||
         (!_arena->bytes)                 ||
         (_arena->used >= _arena->capacity) )
    {
        return NULL;
    }

    unsigned char* slot = _arena->bytes + (_arena->used * _arena->value_size);

    _arena->used = _arena->used + 1;

    return (void*)slot;
}

/*
d_free_arena_init
  Initialises a node arena over caller-owned storage.
*/
bool
d_free_arena_init(
    struct dj_free_arena* _arena,
    struct dj_free*       _nodes,
    size_t                _capacity
)
{
    // an unusable request leaves the arena untouched
    if ( (!_arena) ||
         (!_nodes) )
    {
        return false;
    }

    _arena->nodes    = _nodes;
    _arena->capacity = _capacity;
    _arena->used     = 0;

    return true;
}

/*
d_free_arena_rewind
  Releases every node at once. Individual nodes are never freed, so this is the
only deallocation the arena has.
*/
void
d_free_arena_rewind(
    struct dj_free_arena* _arena
)
{
    // a NULL arena has nothing to rewind
    if (!_arena)
    {
        return;
    }

    _arena->used = 0;

    return;
}

/**
 * @brief Bumps one node off the arena.
 *
 * @param[in,out] _arena  the arena to take from.
 * @return A pointer to the node, or NULL when the arena is exhausted.
 */
static
struct dj_free*
d_internal_free_take(
    struct dj_free_arena* _arena
)
{

    // an exhausted or unusable arena yields nothing
    if ( (!_arena)                          ||
         (!_arena->nodes)                   ||
         (_arena->used >= _arena->capacity) )
    {
        return NULL;
    }

    struct dj_free* node = &_arena->nodes[_arena->used];

    _arena->used = _arena->used + 1;

    return node;
}

/*
d_free_hole
  Builds a hole carrying a borrowed value. This is `pure` for the free monad.
*/
struct dj_free*
d_free_hole(
    struct dj_free_arena* _arena,
    const void*           _value
)
{

    struct dj_free* node = d_internal_free_take(_arena);

    // an exhausted arena cannot hold another hole
    if (!node)
    {
        return NULL;
    }

    node->is_hole     = true;
    node->value       = _value;
    node->label       = NULL;
    node->children    = NULL;
    node->child_count = 0;

    return node;
}

/*
d_free_node
  Builds a node carrying a borrowed label and a borrowed array of children. Both
must outlive the tree; the arena owns only the node itself.
*/
struct dj_free*
d_free_node(
    struct dj_free_arena* _arena,
    const void*           _label,
    struct dj_free*       _children,
    size_t                _child_count
)
{

    // a node claiming children must have them
    if ( (!_children) &&
         (_child_count > 0) )
    {
        return NULL;
    }

    struct dj_free* node = d_internal_free_take(_arena);

    // an exhausted arena cannot hold another node
    if (!node)
    {
        return NULL;
    }

    node->is_hole     = false;
    node->value       = NULL;
    node->label       = _label;
    node->children    = _children;
    node->child_count = _child_count;

    return node;
}

/*
d_free_is_hole
  Reports whether a node is a hole.
*/
bool
d_free_is_hole(
    const struct dj_free* _tree
)
{
    // a NULL tree is not a hole
    if (!_tree)
    {
        return false;
    }

    return _tree->is_hole;
}

/*
d_free_size
  Counts every node in the tree, holes included.
*/
size_t
d_free_size(
    const struct dj_free* _tree
)
{
    // a NULL tree has no nodes
    if (!_tree)
    {
        return 0;
    }

    size_t total = 1;

    // a hole has no children to descend into
    if (_tree->is_hole)
    {
        return total;
    }

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        total = total + d_free_size(&_tree->children[index]);
    }

    return total;
}

/*
d_free_depth
  Measures the longest root-to-leaf path, so a caller handling untrusted input
can bound the recursion the other traversals will perform.
*/
size_t
d_free_depth(
    const struct dj_free* _tree
)
{
    // a NULL tree has no depth
    if (!_tree)
    {
        return 0;
    }

    // a hole is a leaf
    if (_tree->is_hole)
    {
        return 1;
    }

    size_t deepest = 0;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        size_t candidate = d_free_depth(&_tree->children[index]);

        if (candidate > deepest)
        {
            deepest = candidate;
        }
    }

    return deepest + 1;
}

/*
d_free_hole_count
  Counts the holes, which is how many gaps a substitution would fill.
*/
size_t
d_free_hole_count(
    const struct dj_free* _tree
)
{
    // a NULL tree has no holes
    if (!_tree)
    {
        return 0;
    }

    // a hole is exactly one hole
    if (_tree->is_hole)
    {
        return 1;
    }

    size_t total = 0;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        total = total + d_free_hole_count(&_tree->children[index]);
    }

    return total;
}

/**
 * @brief The catamorphism proper, recursing under a bump-allocated scratch
 *        region. Child results are laid down contiguously so the node arm
 *        receives them as an array, and the region unwinds as the recursion
 *        returns.
 *
 * @param[in]     _tree         the subtree being folded.
 * @param[in]     _on_hole      the hole arm.
 * @param[in]     _on_node      the node arm.
 * @param[in]     _context      context forwarded to both arms.
 * @param[out]    _out          destination for this subtree's result.
 * @param[in]     _result_size  the width of a result.
 * @param[in,out] _scratch      the bump region.
 * @param[in,out] _used         how much of the region is taken; updated in
 *                              place.
 * @param[in]     _capacity     the region's size in results.
 * @return A boolean value corresponding to whether the subtree folded.
 */
static
bool
d_internal_free_fold(
    const struct dj_free* _tree,
    fn_transformer        _on_hole,
    fn_free_on_node       _on_node,
    void*                 _context,
    void*                 _out,
    size_t                _result_size,
    unsigned char*        _scratch,
    size_t*               _used,
    size_t                _capacity
)
{
    // a NULL subtree cannot be folded
    if (!_tree)
    {
        return false;
    }

    // a hole is answered directly by its arm
    if (_tree->is_hole)
    {
        return _on_hole(_tree->value,
                        _out,
                        _context);
    }

    // the children's results are laid down from here, and released on return
    size_t base = *_used;

    // the scratch must hold one result per child of this node
    if ((base + _tree->child_count) > _capacity)
    {
        return false;
    }

    *_used = base + _tree->child_count;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        if (!d_internal_free_fold(&_tree->children[index],
                                  _on_hole,
                                  _on_node,
                                  _context,
                                  (void*)(_scratch +
                                          ((base + index) * _result_size)),
                                  _result_size,
                                  _scratch,
                                  _used,
                                  _capacity))
        {
            *_used = base;

            return false;
        }
    }

    if (!_on_node(_tree->label,
                  (const void*)(_scratch + (base * _result_size)),
                  _tree->child_count,
                  _result_size,
                  _out,
                  _context))
    {
        *_used = base;

        return false;
    }

    // the children's results are no longer needed
    *_used = base;

    return true;
}

/*
d_free_fold
  Folds a free tree to a single value: the catamorphism, and the operation the
carrier exists for. Every other summary here is this with different arms.
*/
bool
d_free_fold(
    const struct dj_free* _tree,
    fn_transformer        _on_hole,
    fn_free_on_node       _on_node,
    void*                 _context,
    void*                 _out,
    size_t                _result_size,
    void*                 _scratch,
    size_t                _scratch_size
)
{

    // an unusable request folds nothing
    if ( (!_tree)          ||
         (!_on_hole)       ||
         (!_on_node)       ||
         (!_out)           ||
         (!_scratch)       ||
         (_result_size == 0) )
    {
        return false;
    }

    size_t used = 0;

    return d_internal_free_fold(_tree,
                                _on_hole,
                                _on_node,
                                _context,
                                _out,
                                _result_size,
                                (unsigned char*)_scratch,
                                &used,
                                _scratch_size / _result_size);
}

/*
d_free_drive_holes
  The Foldable instance: pushes every hole's value at a reducer, left to right,
stopping when the reducing state latches.
*/
size_t
d_free_drive_holes(
    const struct dj_free*     _tree,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    size_t                    _value_size
)
{
    // an unusable request or a latched state delivers nothing
    if ( (!_tree)                        ||
         (!d_reducer_is_valid(_reducer)) ||
         (!_state)                       ||
         (_state->done)                  )
    {
        return 0;
    }

    // a hole is one element
    if (_tree->is_hole)
    {
        return d_reducer_drive_array(_reducer,
                                     _state,
                                     _tree->value,
                                     1,
                                     _value_size);
    }

    size_t delivered = 0;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        delivered = delivered + d_free_drive_holes(&_tree->children[index],
                                                   _reducer,
                                                   _state,
                                                   _value_size);
    }

    return delivered;
}

/**
 * @brief Rebuilds a tree with every hole's value transformed. Nodes are
 *        re-allocated from the arena and their children laid down contiguously,
 *        so the result is an independent tree sharing only the labels.
 *
 * @param[in]     _tree       the subtree to map.
 * @param[in,out] _arena      the node arena for the new tree.
 * @param[in]     _transform  the mapping applied to hole values.
 * @param[in]     _context    context forwarded to `_transform`.
 * @param[in,out] _values     the arena the new values are written into.
 * @param[out]    _out        the node to fill in.
 * @return A boolean value corresponding to whether the subtree was rebuilt.
 */
static
bool
d_internal_free_map(
    const struct dj_free*  _tree,
    struct dj_free_arena*  _arena,
    fn_transformer         _transform,
    void*                  _context,
    struct dj_value_arena* _values,
    struct dj_free*        _out
)
{
    // a NULL subtree cannot be rebuilt
    if ( (!_tree) ||
         (!_out)  )
    {
        return false;
    }

    // a hole's value is transformed into a fresh slot
    if (_tree->is_hole)
    {
        void* slot = d_value_arena_take(_values);

        if (!slot)
        {
            return false;
        }

        if (!_transform(_tree->value,
                        slot,
                        _context))
        {
            return false;
        }

        _out->is_hole     = true;
        _out->value       = slot;
        _out->label       = NULL;
        _out->children    = NULL;
        _out->child_count = 0;

        return true;
    }

    struct dj_free* children = NULL;

    // the children are taken as one contiguous block, so the node can point at
    // them the way the original did
    if (_tree->child_count > 0)
    {
        if ((_arena->used + _tree->child_count) > _arena->capacity)
        {
            return false;
        }

        children     = &_arena->nodes[_arena->used];
        _arena->used = _arena->used + _tree->child_count;

        for (size_t index = 0; index < _tree->child_count; index = index + 1)
        {
            if (!d_internal_free_map(&_tree->children[index],
                                     _arena,
                                     _transform,
                                     _context,
                                     _values,
                                     &children[index]))
            {
                return false;
            }
        }
    }

    _out->is_hole     = false;
    _out->value       = NULL;
    _out->label       = _tree->label;
    _out->children    = children;
    _out->child_count = _tree->child_count;

    return true;
}

/*
d_free_map
  The Functor instance over the hole type: rebuilds the tree with every hole's
value transformed, leaving the shape and the labels alone.
*/
struct dj_free*
d_free_map(
    const struct dj_free*  _tree,
    struct dj_free_arena*  _arena,
    fn_transformer         _transform,
    void*                  _context,
    struct dj_value_arena* _values
)
{

    // an unusable request rebuilds nothing
    if ( (!_tree)      ||
         (!_arena)     ||
         (!_transform) ||
         (!_values)    )
    {
        return NULL;
    }

    struct dj_free* root = d_internal_free_take(_arena);

    // an exhausted arena cannot hold the new root
    if (!root)
    {
        return NULL;
    }

    if (!d_internal_free_map(_tree,
                             _arena,
                             _transform,
                             _context,
                             _values,
                             root))
    {
        return NULL;
    }

    return root;
}

/**
 * @brief Substitutes a subtree at every hole, which is the free monad's whole
 *        point: a tree with gaps, and an arrow saying what goes in each gap.
 *
 * @param[in]     _tree     the subtree to substitute into.
 * @param[in,out] _arena    the node arena for the new tree.
 * @param[in]     _graft    the arrow producing a replacement subtree.
 * @param[in]     _context  context forwarded to `_graft`.
 * @param[out]    _out      the node to fill in.
 * @return A boolean value corresponding to whether the subtree was rebuilt.
 */
static
bool
d_internal_free_bind(
    const struct dj_free* _tree,
    struct dj_free_arena* _arena,
    fn_free_graft         _graft,
    void*                 _context,
    struct dj_free*       _out
)
{
    // a NULL subtree cannot be rebuilt
    if ( (!_tree) ||
         (!_out)  )
    {
        return false;
    }

    // a hole is where substitution happens
    if (_tree->is_hole)
    {
        struct dj_free* replacement = _graft(_tree->value,
                                             _arena,
                                             _context);

        // an arrow declining to graft leaves the hole standing
        if (!replacement)
        {
            _out->is_hole     = true;
            _out->value       = _tree->value;
            _out->label       = NULL;
            _out->children    = NULL;
            _out->child_count = 0;

            return true;
        }

        *_out = *replacement;

        return true;
    }

    struct dj_free* children = NULL;

    // the children are taken as one contiguous block
    if (_tree->child_count > 0)
    {
        if ((_arena->used + _tree->child_count) > _arena->capacity)
        {
            return false;
        }

        children     = &_arena->nodes[_arena->used];
        _arena->used = _arena->used + _tree->child_count;

        for (size_t index = 0; index < _tree->child_count; index = index + 1)
        {
            if (!d_internal_free_bind(&_tree->children[index],
                                      _arena,
                                      _graft,
                                      _context,
                                      &children[index]))
            {
                return false;
            }
        }
    }

    _out->is_hole     = false;
    _out->value       = NULL;
    _out->label       = _tree->label;
    _out->children    = children;
    _out->child_count = _tree->child_count;

    return true;
}

/*
d_free_bind
  The Monad instance: replaces every hole with a subtree. This is substitution,
and it is why templates and open documents reduce to this carrier - a template
is a tree with holes, and filling it is exactly `bind`.
*/
struct dj_free*
d_free_bind(
    const struct dj_free* _tree,
    struct dj_free_arena* _arena,
    fn_free_graft         _graft,
    void*                 _context
)
{

    // an unusable request rebuilds nothing
    if ( (!_tree)  ||
         (!_arena) ||
         (!_graft) )
    {
        return NULL;
    }

    struct dj_free* root = d_internal_free_take(_arena);

    // an exhausted arena cannot hold the new root
    if (!root)
    {
        return NULL;
    }

    if (!d_internal_free_bind(_tree,
                              _arena,
                              _graft,
                              _context,
                              root))
    {
        return NULL;
    }

    return root;
}

/*
d_free_traverse
  The narrow slice of Traversable the parity assessment scopes: `T` is `free`,
and the applicative is a failure-shaped one - `maybe` or `result`. Visits every
hole in order, rebuilding the tree, and reports failure if any visit declines.
This is deliberately NOT the general `traverse`. A general applicative would
have to hold the rebuilt tree inside the carrier, which is the (T, F) matrix the
assessment says C should avoid; the two applicatives the corpus needs collapse
to "all visits must succeed", which is what this implements.
*/
bool
d_free_traverse(
    const struct dj_free*  _tree,
    fn_transformer         _visit,
    void*                  _context,
    struct dj_free_arena*  _arena,
    struct dj_value_arena* _values,
    struct dj_free**       _out_tree
)
{

    // an unusable request traverses nothing
    if ( (!_tree)  ||
         (!_visit) ||
         (!_arena) ||
         (!_values) )
    {
        return false;
    }

    struct dj_free* root = d_free_map(_tree,
                                      _arena,
                                      _visit,
                                      _context,
                                      _values);

    // a declined visit is the failure effect, and it collapses the whole tree
    if (!root)
    {
        return false;
    }

    // handing back the tree is optional; the effect is the answer
    if (_out_tree)
    {
        *_out_tree = root;
    }

    return true;
}

/*
d_cofree_arena_init
  Initialises a cofree node arena over caller-owned storage.
*/
bool
d_cofree_arena_init(
    struct dj_cofree_arena* _arena,
    struct dj_cofree*       _nodes,
    size_t                  _capacity
)
{
    // an unusable request leaves the arena untouched
    if ( (!_arena) ||
         (!_nodes) )
    {
        return false;
    }

    _arena->nodes    = _nodes;
    _arena->capacity = _capacity;
    _arena->used     = 0;

    return true;
}

/*
d_cofree_arena_rewind
  Releases every cofree node at once.
*/
void
d_cofree_arena_rewind(
    struct dj_cofree_arena* _arena
)
{
    // a NULL arena has nothing to rewind
    if (!_arena)
    {
        return;
    }

    _arena->used = 0;

    return;
}

/*
d_cofree_node
  Builds a cofree node carrying a borrowed annotation, label and children.
*/
struct dj_cofree*
d_cofree_node(
    struct dj_cofree_arena* _arena,
    const void*             _annotation,
    const void*             _label,
    struct dj_cofree*       _children,
    size_t                  _child_count
)
{

    // a node claiming children must have them
    if ( (!_arena)                          ||
         (!_arena->nodes)                   ||
         (_arena->used >= _arena->capacity) ||
         ( (!_children) &&
           (_child_count > 0) ) )
    {
        return NULL;
    }

    struct dj_cofree* node = &_arena->nodes[_arena->used];

    _arena->used = _arena->used + 1;

    node->annotation  = _annotation;
    node->label       = _label;
    node->children    = _children;
    node->child_count = _child_count;

    return node;
}

/*
d_cofree_extract
  The comonad counit: the annotation at the root. Total, because a cofree tree
always has at least one node - which is the structural difference from `maybe`,
where extraction can fail.
*/
const void*
d_cofree_extract(
    const struct dj_cofree* _tree
)
{
    // a NULL tree has no annotation
    if (!_tree)
    {
        return NULL;
    }

    return _tree->annotation;
}

/*
d_cofree_size
  Counts every node in a cofree tree.
*/
size_t
d_cofree_size(
    const struct dj_cofree* _tree
)
{
    // a NULL tree has no nodes
    if (!_tree)
    {
        return 0;
    }

    size_t total = 1;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        total = total + d_cofree_size(&_tree->children[index]);
    }

    return total;
}

/*
d_cofree_depth
  Measures a cofree tree's longest root-to-leaf path.
*/
size_t
d_cofree_depth(
    const struct dj_cofree* _tree
)
{
    // a NULL tree has no depth
    if (!_tree)
    {
        return 0;
    }

    size_t deepest = 0;

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        size_t candidate = d_cofree_depth(&_tree->children[index]);

        if (candidate > deepest)
        {
            deepest = candidate;
        }
    }

    return deepest + 1;
}

/*
d_cofree_drive
  The Foldable instance: pushes every node's annotation at a reducer in
pre-order.
*/
size_t
d_cofree_drive(
    const struct dj_cofree*   _tree,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    size_t                    _annotation_size
)
{
    // an unusable request or a latched state delivers nothing
    if ( (!_tree)                        ||
         (!d_reducer_is_valid(_reducer)) ||
         (!_state)                       ||
         (_state->done)                  )
    {
        return 0;
    }

    size_t delivered = d_reducer_drive_array(_reducer,
                                             _state,
                                             _tree->annotation,
                                             1,
                                             _annotation_size);

    for (size_t index = 0; index < _tree->child_count; index = index + 1)
    {
        delivered = delivered + d_cofree_drive(&_tree->children[index],
                                               _reducer,
                                               _state,
                                               _annotation_size);
    }

    return delivered;
}
