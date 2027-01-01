/*******************************************************************************
* djinterp [container]                                               file_tree.c
*
*   The dj_file_tree functions file_tree.h declares: nodes for files,
* directories and symlinks; path resolution by the tree's separator; building
* a tree (add, mkdir_p, move, remove, copy); queries; and pre-order,
* post-order and breadth-first traversal.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/tree/file/file_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.22
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/c/container/tree/file/file_tree.h"  // corresponding header
// std
#include <stdio.h>   // FILE, fprintf
#include <stdlib.h>  // calloc, realloc, free, malloc
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/dckdint.h"    // d_ckd_mul
#include "../../../../../../inc/djinterp/c/string_fn.h"  // d_strdup, d_strtok_r


// D_FILE_TREE_DEFAULT_CHILD_CAPACITY
//   constant: default number of child slots allocated for a new directory node.
#define D_FILE_TREE_DEFAULT_CHILD_CAPACITY 8


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Allocates and zero-initializes a dj_file_tree_node.
 *
 * @return the new node, or NULL if the allocation fails.
 */
static
struct dj_file_tree_node*
d_internal_file_tree_node_alloc(void)
{
    struct dj_file_tree_node* node =
        (struct dj_file_tree_node*)calloc(1,
                                          sizeof(struct dj_file_tree_node));

    return node;
}

/**
 * @brief Initializes the children array of a directory node to the given
 *        capacity.
 *
 * @param[in,out] _node      the directory node whose children array to
 *                           initialize.
 * @param[in]     _capacity  the initial number of child slots to allocate.
 * @return 0 on success, -1 on allocation failure.
 */
static
int
d_internal_file_tree_dir_init_children(
    struct dj_file_tree_node* _node,
    size_t                    _capacity
)
{
    if (!_node)
    {
        return -1;
    }

    if (_capacity == 0)
    {
        _capacity = D_FILE_TREE_DEFAULT_CHILD_CAPACITY;
    }

    _node->children =
        (struct dj_file_tree_node**)calloc(_capacity,
                                           sizeof(struct dj_file_tree_node*));

    if (!_node->children)
    {
        return -1;
    }

    _node->count    = 0;
    _node->capacity = _capacity;

    return 0;
}

/**
 * @brief Doubles the children array capacity of a directory node when full.
 *
 * @param[in,out] _node  the directory node whose children array to grow.
 * @return 0 on success, -1 on failure.
 */
static
int
d_internal_file_tree_dir_grow(
    struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return -1;
    }

    size_t new_capacity = 0;

    // a doubled capacity or a size that wraps would shrink the children
    if (d_ckd_mul(&new_capacity,
                  _node->capacity,
                  2))
    {
        return -1;
    }

    if (new_capacity == 0)
    {
        new_capacity = D_FILE_TREE_DEFAULT_CHILD_CAPACITY;
    }

    size_t bytes = 0;

    // a size that wraps would shrink the children
    if (d_ckd_mul(&bytes,
                  new_capacity,
                  sizeof(struct dj_file_tree_node*)))
    {
        return -1;
    }

    struct dj_file_tree_node** new_children =
        (struct dj_file_tree_node**)realloc(_node->children,
                                            bytes);

    if (!new_children)
    {
        return -1;
    }

    _node->children = new_children;
    _node->capacity = new_capacity;

    return 0;
}

/**
 * @brief Appends a child node to a directory node, growing the array if
 *        necessary. Sets the child's parent pointer.
 *
 * @param[in,out] _parent  the directory node to add the child to.
 * @param[in,out] _child   the child node to add.
 * @return 0 on success, -1 on failure.
 */
static
int
d_internal_file_tree_dir_add_child(
    struct dj_file_tree_node* _parent,
    struct dj_file_tree_node* _child
)
{
    if ( (!_parent)  ||
         (!_child)   ||
         (_parent->type != D_FILE_NODE_TYPE_DIR) )
    {
        return -1;
    }

    // grow if at capacity
    if (_parent->count >= _parent->capacity)
    {
        if (d_internal_file_tree_dir_grow(_parent) != 0)
        {
            return -1;
        }
    }

    _parent->children[_parent->count] = _child;
    _parent->count++;
    _child->parent = _parent;

    return 0;
}

/**
 * @brief Removes a child from a directory node by pointer identity. Does not
 *        free the removed child.
 *
 * @param[in,out] _parent  the directory node to remove from.
 * @param[in,out] _child   the child node to detach.
 * @return 0 on success, -1 if the child was not found.
 */
static
int
d_internal_file_tree_dir_remove_child(
    struct dj_file_tree_node* _parent,
    struct dj_file_tree_node* _child
)
{

    if ( (!_parent)  ||
         (!_child)   ||
         (_parent->type != D_FILE_NODE_TYPE_DIR) )
    {
        return -1;
    }

    size_t i = 0;
    while (i < _parent->count)
    {
        if (_parent->children[i] == _child)
        {
            // shift remaining children down
            _parent->count--;
            while (i < _parent->count)
            {
                _parent->children[i] = _parent->children[i + 1];
                i++;
            }

            _parent->children[_parent->count] = NULL;
            _child->parent = NULL;

            return 0;
        }

        i++;
    }

    return -1;
}

/**
 * @brief Walks from the root of the tree along the given slash-separated path,
 *        returning the node at the final component, or NULL if any component is
 *        missing.
 *
 * @param[in] _tree  the file tree to search.
 * @param[in] _path  the slash-separated path string (e.g. "src/core/main.c").
 * @return A pointer to the resolved node, or NULL if the path does not exist.
 */
static
struct dj_file_tree_node*
d_internal_file_tree_resolve_path(
    const struct dj_file_tree* _tree,
    const char*                _path
)
{
    char sep[2] = {0};

    if ( (!_tree)        ||
         (!_tree->root)  ||
         (!_path) )
    {
        return NULL;
    }

    // empty path means root
    size_t path_len = strlen(_path);
    if (path_len == 0)
    {
        return _tree->root;
    }

    char* buf = d_strdup(_path);
    if (!buf)
    {
        return NULL;
    }

    sep[0] = _tree->separator;
    sep[1] = '\0';

    struct dj_file_tree_node* current = _tree->root;
    char*                     saveptr = NULL;
    char* token = d_strtok_r(buf,
                             sep,
                             &saveptr);

    while (token)
    {
        if (current->type != D_FILE_NODE_TYPE_DIR)
        {
            // cannot descend into a non-directory
            free(buf);

            return NULL;
        }

        bool found = false;
        for (size_t i = 0; i < current->count; i++)
        {
            if ( (current->children[i])        &&
                 (current->children[i]->name)  &&
                 (d_string_equals_cstr(current->children[i]->name,
                                       token)) )
            {
                current = current->children[i];
                found   = true;
                break;
            }
        }

        if (!found)
        {
            free(buf);

            return NULL;
        }

        token = d_strtok_r(NULL,
                           sep,
                           &saveptr);
    }

    free(buf);

    return current;
}

/**
 * @brief Splits a path into the parent directory path and the final component
 *        name. The caller must free the returned strings. Separators at the
 *        path's end name nothing, as when a path is looked up, so "src/" is
 *        "src".
 *
 * @param[in]     _path        the full path to split.
 * @param[in]     _separator   the path separator character.
 * @param[out]    _parent_out  receives a newly allocated string for the parent
 *                             portion (empty string if the path has no
 *                             separator).
 * @param[out]    _child_out   receives a newly allocated string for the final
 *                             component.
 * @return 0 on success, -1 on failure, as for a path that names nothing.
 */
static
int
d_internal_file_tree_split_parent_child(
    const char* _path,
    char        _separator,
    char**      _parent_out,
    char**      _child_out
)
{
    if ( (!_path)        ||
         (!_parent_out)  ||
         (!_child_out) )
    {
        return -1;
    }

    size_t path_len = strlen(_path);

    while ( (path_len > 0) &&
            (_path[path_len - 1] == _separator) )
    {
        --path_len;
    }

    if (path_len == 0)
    {
        return -1;
    }

    // find last separator
    const char* last_sep = NULL;
    for (size_t i = 0; i < path_len; i++)
    {
        if (_path[i] == _separator)
        {
            last_sep = &_path[i];
        }
    }

    if (!last_sep)
    {
        // no separator: parent is empty, child is the whole path
        *_parent_out = d_strdup("");
        *_child_out  = d_strndup(_path,
                                 path_len);
    }
    else
    {
        size_t parent_len = (size_t)(last_sep - _path);
        *_parent_out = d_strndup(_path,
                                 parent_len);
        *_child_out  = d_strndup(last_sep + 1,
                                 path_len - parent_len - 1);
    }

    if ( (!*_parent_out) ||
         (!*_child_out) )
    {
        free(*_parent_out);
        free(*_child_out);
        *_parent_out = NULL;
        *_child_out  = NULL;

        return -1;
    }

    return 0;
}

/**
 * @brief Recursively frees a node and all of its descendants.
 *
 * @param[in,out] _node  the node to free; may be NULL.
 */
static
void
d_internal_file_tree_node_free_recursive(
    struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return;
    }

    // free children recursively for directory nodes
    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        for (size_t i = 0; i < _node->count; i++)
        {
            d_internal_file_tree_node_free_recursive(_node->children[i]);
        }

        free(_node->children);
    }

    if (_node->name)
    {
        d_string_free(_node->name);
    }

    if (_node->link_target)
    {
        d_string_free(_node->link_target);
    }

    free(_node);

    return;
}

/**
 * @brief Recursively deep-copies a node and all of its descendants.
 *
 * @param[in] _node  the node to copy.
 * @return A pointer to the newly allocated copy, or NULL on failure.
 */
static
struct dj_file_tree_node*
d_internal_file_tree_copy_node(
    const struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return NULL;
    }

    struct dj_file_tree_node* copy = d_internal_file_tree_node_alloc();
    if (!copy)
    {
        return NULL;
    }

    // copy common fields
    copy->type      = _node->type;
    copy->file_size = _node->file_size;
    copy->mode      = _node->mode;
    copy->mtime     = _node->mtime;
    copy->user_data = _node->user_data;

    if (_node->name)
    {
        copy->name = d_string_new_copy(_node->name);
        if (!copy->name)
        {
            free(copy);

            return NULL;
        }
    }

    // copy symlink target
    if ( (_node->type == D_FILE_NODE_TYPE_SYMLINK) &&
         (_node->link_target) )
    {
        copy->link_target = d_string_new_copy(_node->link_target);
        if (!copy->link_target)
        {
            d_string_free(copy->name);
            free(copy);

            return NULL;
        }
    }

    // recursively copy children for directory nodes
    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        if (d_internal_file_tree_dir_init_children(copy,
                                                   _node->capacity) != 0)
        {
            d_string_free(copy->name);
            free(copy);

            return NULL;
        }

        for (size_t i = 0; i < _node->count; i++)
        {
            struct dj_file_tree_node* child_copy =
                d_internal_file_tree_copy_node(_node->children[i]);
            if (!child_copy)
            {
                d_internal_file_tree_node_free_recursive(copy);

                return NULL;
            }

            child_copy->parent        = copy;
            copy->children[copy->count] = child_copy;
            copy->count++;
        }
    }

    return copy;
}

/**
 * @brief Recursively counts a node and all of its descendants.
 *
 * @param[in] _node  the subtree root to count from.
 * @return The total number of nodes in the subtree (including the root).
 */
static
size_t
d_internal_file_tree_count_nodes(
    const struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return 0;
    }

    size_t total = 1;

    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        for (size_t i = 0; i < _node->count; i++)
        {
            total += d_internal_file_tree_count_nodes(_node->children[i]);
        }
    }

    return total;
}

/**
 * @brief Recursive pre-order traversal helper.
 *
 * @param[in,out] _node     the current node.
 * @param[in]     _depth    the current depth.
 * @param[in]     _visitor  the callback to invoke.
 * @param[in]     _context  opaque context passed to the visitor.
 */
static
void
d_internal_file_tree_traverse_preorder(
    struct dj_file_tree_node* _node,
    size_t                    _depth,
    fn_file_tree_visitor      _visitor,
    void*                     _context
)
{
    if (!_node)
    {
        return;
    }

    _visitor(_node,
             _depth,
             _context);

    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        for (size_t i = 0; i < _node->count; i++)
        {
            d_internal_file_tree_traverse_preorder(_node->children[i],
                                                   _depth + 1,
                                                   _visitor,
                                                   _context);
        }
    }

    return;
}

/**
 * @brief Recursive post-order traversal helper.
 *
 * @param[in,out] _node     the current node.
 * @param[in]     _depth    the current depth.
 * @param[in]     _visitor  the callback to invoke.
 * @param[in]     _context  opaque context passed to the visitor.
 */
static
void
d_internal_file_tree_traverse_postorder(
    struct dj_file_tree_node* _node,
    size_t                    _depth,
    fn_file_tree_visitor      _visitor,
    void*                     _context
)
{
    if (!_node)
    {
        return;
    }

    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        for (size_t i = 0; i < _node->count; i++)
        {
            d_internal_file_tree_traverse_postorder(_node->children[i],
                                                    _depth + 1,
                                                    _visitor,
                                                    _context);
        }
    }

    _visitor(_node,
             _depth,
             _context);

    return;
}

/**
 * @brief Recursive helper for d_file_tree_print. Prints the tree with
 *        indentation to visualize the hierarchy.
 *
 * @param[in]     _node    the current node.
 * @param[in]     _depth   the current depth (for indentation).
 * @param[in,out] _stream  the output stream.
 */
static
void
d_internal_file_tree_print_node(
    const struct dj_file_tree_node* _node,
    size_t                          _depth,
    FILE*                           _stream
)
{
    size_t i = 0;

    if (!_node)
    {
        return;
    }

    // indent
    for (i = 0; i < _depth; i++)
    {
        fprintf(_stream,
                "  ");
    }

    // print name and type indicator
    if (_node->name)
    {
        switch (_node->type)
        {
            case D_FILE_NODE_TYPE_DIR:
                fprintf(_stream,
                        "%s/\n",
                        d_string_cstr(_node->name));
                break;

            case D_FILE_NODE_TYPE_SYMLINK:
                fprintf(_stream,
                        "%s -> %s\n",
                        d_string_cstr(_node->name),
                        _node->link_target
                            ? d_string_cstr(_node->link_target)
                            : "?");
                break;

            case D_FILE_NODE_TYPE_FILE:
            default:
                fprintf(_stream,
                        "%s\n",
                        d_string_cstr(_node->name));
                break;
        }
    }

    // recurse into children
    if (_node->type == D_FILE_NODE_TYPE_DIR)
    {
        for (i = 0; i < _node->count; i++)
        {
            d_internal_file_tree_print_node(_node->children[i],
                                            _depth + 1,
                                            _stream);
        }
    }

    return;
}


//==============================================================================
// 2.  NODE CREATION AND DESTRUCTION
//==============================================================================

/*
d_file_tree_node_new_file
  Creates a new file node with the given name.
*/
dj_container_status_t
d_file_tree_node_new_file(
    const char*                _name,
    struct dj_file_tree_node** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_name)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree_node* node = d_internal_file_tree_node_alloc();
    if (!node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->name = d_string_new_from_cstr(_name);
    if (!node->name)
    {
        free(node);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->type = D_FILE_NODE_TYPE_FILE;

    *_out = node;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_node_new_dir
  Creates a new directory node with the given name and default child capacity.
*/
dj_container_status_t
d_file_tree_node_new_dir(
    const char*                _name,
    struct dj_file_tree_node** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_file_tree_node_new_dir_with_capacity(
               _name,
               D_FILE_TREE_DEFAULT_CHILD_CAPACITY,
               _out);
}

/*
d_file_tree_node_new_dir_with_capacity
  Creates a new directory node with the given name and specified initial child
capacity.
*/
dj_container_status_t
d_file_tree_node_new_dir_with_capacity(
    const char*                _name,
    size_t                     _capacity,
    struct dj_file_tree_node** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_name)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree_node* node = d_internal_file_tree_node_alloc();
    if (!node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->name = d_string_new_from_cstr(_name);
    if (!node->name)
    {
        free(node);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->type = D_FILE_NODE_TYPE_DIR;

    if (d_internal_file_tree_dir_init_children(node,
                                               _capacity) != 0)
    {
        d_string_free(node->name);
        free(node);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *_out = node;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_node_new_symlink
  Creates a new symbolic link node with the given name and target path.
*/
dj_container_status_t
d_file_tree_node_new_symlink(
    const char*                _name,
    const char*                _target,
    struct dj_file_tree_node** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_name) ||
         (!_target) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree_node* node = d_internal_file_tree_node_alloc();
    if (!node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->name = d_string_new_from_cstr(_name);
    if (!node->name)
    {
        free(node);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->link_target = d_string_new_from_cstr(_target);
    if (!node->link_target)
    {
        d_string_free(node->name);
        free(node);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    node->type = D_FILE_NODE_TYPE_SYMLINK;

    *_out = node;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_node_free
  Frees a single file tree node and its owned strings. Does NOT free children;
use d_file_tree_free or the internal recursive free for that.
*/
void
d_file_tree_node_free(
    struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return;
    }

    if (_node->name)
    {
        d_string_free(_node->name);
    }

    if (_node->link_target)
    {
        d_string_free(_node->link_target);
    }

    // free children array (not children themselves)
    if (_node->children)
    {
        free(_node->children);
    }

    free(_node);

    return;
}


//==============================================================================
// 3.  TREE CREATION AND DESTRUCTION
//==============================================================================

/*
d_file_tree_new
  Creates a new file tree with a root directory node of the given name, using
the platform default path separator.
*/
dj_container_status_t
d_file_tree_new(
    const char*           _root_name,
    struct dj_file_tree** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_file_tree_new_with_separator(_root_name,
                                          D_FILE_PATH_SEP,
                                          _out);
}

/*
d_file_tree_new_with_separator
  Creates a new file tree with a root directory node and a specific path
separator character.
*/
dj_container_status_t
d_file_tree_new_with_separator(
    const char*           _root_name,
    char                  _separator,
    struct dj_file_tree** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_root_name)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree* tree =
        (struct dj_file_tree*)calloc(1,
                                     sizeof(struct dj_file_tree));
    if (!tree)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dj_container_status_t status = d_file_tree_node_new_dir(_root_name,
                                                            &tree->root);
    if (d_container_failed(status))
    {
        free(tree);

        return status;
    }

    tree->size      = 1;
    tree->separator = _separator;

    *_out = tree;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief The node for one directory entry that the scan does not descend into:
 *        a directory; a symlink, with its target where it can be read and fits,
 *        or "?"; or a file or other entry, with its size, mode and modification
 *        time where they can be read.
 *
 * @param[in] _entry       the directory entry.
 * @param[in] _child_path  its full path.
 * @return The new node, or NULL if it cannot be allocated.
 */
static
struct dj_file_tree_node*
d_internal_file_tree_scan_node(
    const struct dj_dirent64_t* _entry,
    const char*                 _child_path
)
{
    char target_buf[D_FILE_PATH_MAX] = {0};

    struct dj_file_tree_node* node = NULL;

    if (_entry->d_type == DT_DIR)
    {
        (void)d_file_tree_node_new_dir(_entry->d_name,
                                       &node);

        return node;
    }

    if (_entry->d_type == DT_LNK)
    {
        target_buf[0] = '\0';
#if D_FILE_LINK_IS_AVAILABLE
        {
            const ssize_t link_len = d_file_readlink(_child_path,
                                                     target_buf,
                                                     D_FILE_PATH_MAX);

            // keep the target only when it fit, and terminate it - one
            // that filled the buffer may have been cut short, and is not
            // kept
            if ( (link_len > 0) &&
                 (link_len < (ssize_t)D_FILE_PATH_MAX) )
            {
                target_buf[link_len] = '\0';
            }
            else
            {
                target_buf[0] = '\0';
            }
        }
#endif

        (void)d_file_tree_node_new_symlink(_entry->d_name,
                                           target_buf[0] ? target_buf
                                                         : "?",
                                           &node);

        return node;
    }

    // regular file or other type, with its metadata where it can be read
    (void)d_file_tree_node_new_file(_entry->d_name,
                                    &node);

    struct dj_stat64_t st = {0};

    if ( (node) &&
         (d_file_stat64(_child_path,
                        &st) == 0) )
    {
        node->file_size = st.st_size;
        node->mode      = st.st_mode;
        node->mtime     = st.st_modified;
    }

    return node;
}

/**
 * @brief Scans the subdirectory at _child_path recursively and adds its tree's
 *        root, with everything under it, to _tree's root. A subdirectory that
 *        cannot be scanned is left out.
 *
 * @param[in,out] _tree        the tree being built.
 * @param[in]     _child_path  the subdirectory's full path.
 */
static
void
d_internal_file_tree_graft(
    struct dj_file_tree* _tree,
    const char*          _child_path
)
{
    struct dj_file_tree* subtree = NULL;

    (void)d_file_tree_new_from_path(_child_path,
                                    true,
                                    &subtree);

    if (!subtree)
    {
        return;
    }

    d_internal_file_tree_dir_add_child(_tree->root,
                                       subtree->root);
    _tree->size += subtree->size;

    // detach root from subtree so free does not destroy it
    subtree->root = NULL;
    subtree->size = 0;
    d_file_tree_free(subtree);

    return;
}

/**
 * @brief Adds each entry of the open directory _dir, other than . and .., to
 *        _tree's root; with _recursive, a subdirectory is scanned and grafted
 *        whole. An entry that cannot be examined is left out.
 *
 * @param[in,out] _tree       the tree being built.
 * @param[in,out] _dir        the directory, open; read to its end.
 * @param[in]     _dir_path   the directory's path.
 * @param[in]     _recursive  whether to descend into subdirectories.
 */
static
void
d_internal_file_tree_scan_dir(
    struct dj_file_tree* _tree,
    struct dj_dir_t*     _dir,
    const char*          _dir_path,
    bool                 _recursive
)
{
    for (struct dj_dirent64_t* entry = d_dir_read64(_dir);
         entry;
         entry = d_dir_read64(_dir))
    {
        // skip . and ..
        if ( (strcmp(entry->d_name,
                     ".") == 0) ||
             (strcmp(entry->d_name,
                     "..") == 0) )
        {
            continue;
        }

        char child_path[D_FILE_PATH_MAX] = {0};

        // build full path to child, as the kernel reads paths; an entry
        // whose path does not fit cannot be examined, and is left out
        if (!d_dir_entry_path(child_path,
                              D_FILE_PATH_MAX,
                              _dir_path,
                              entry->d_name))
        {
            continue;
        }

        if ( (entry->d_type == DT_DIR) &&
             (_recursive) )
        {
            d_internal_file_tree_graft(_tree,
                                       child_path);

            continue;
        }

        struct dj_file_tree_node* child_node =
            d_internal_file_tree_scan_node(entry,
                                           child_path);

        if (child_node)
        {
            d_internal_file_tree_dir_add_child(_tree->root,
                                               child_node);
            _tree->size++;
        }
    }

    return;
}

/*
d_file_tree_new_from_path
  Creates a file tree by scanning an actual filesystem directory. When
_recursive is true, descends into all subdirectories.
*/
dj_container_status_t
d_file_tree_new_from_path(
    const char*           _filesystem_path,
    bool                  _recursive,
    struct dj_file_tree** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_filesystem_path)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // verify the path is a directory
    if (!d_dir_exists(_filesystem_path))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    char name_buf[D_FILE_NAME_MAX] = {0};

    // extract the directory's own name for the tree root
    const char* root_name = d_path_basename(_filesystem_path,
                                            name_buf,
                                            sizeof(name_buf));

    if ( (!root_name) ||
         (root_name[0] == '\0') )
    {
        root_name = _filesystem_path;
    }

    struct dj_file_tree* tree = NULL;

    dj_container_status_t status =
        d_file_tree_new_with_separator(root_name,
                                       D_FILE_PATH_SEP,
                                       &tree);

    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_dir_t* dir = d_dir_open(_filesystem_path);

    // the directory is there but cannot be read
    if (!dir)
    {
        d_file_tree_free(tree);

        return d_container_status_of(D_CONTAINER_STATUS_IO);
    }

    d_internal_file_tree_scan_dir(tree,
                                  dir,
                                  _filesystem_path,
                                  _recursive);

    d_dir_close(dir);

    *_out = tree;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_new_copy
  Creates a deep copy of an existing file tree.
*/
dj_container_status_t
d_file_tree_new_copy(
    const struct dj_file_tree* _other,
    struct dj_file_tree**      _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree* copy =
        (struct dj_file_tree*)calloc(1,
                                     sizeof(struct dj_file_tree));
    if (!copy)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    copy->separator = _other->separator;

    if (_other->root)
    {
        copy->root = d_internal_file_tree_copy_node(_other->root);
        if (!copy->root)
        {
            free(copy);

            return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
        }
    }

    copy->size = _other->size;

    *_out = copy;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_free
  Frees a file tree and all of its nodes.
*/
void
d_file_tree_free(
    struct dj_file_tree* _tree
)
{
    if (!_tree)
    {
        return;
    }

    if (_tree->root)
    {
        d_internal_file_tree_node_free_recursive(_tree->root);
    }

    free(_tree);

    return;
}


//==============================================================================
// 4.  NAVIGATION
//==============================================================================

/*
d_file_tree_get_root
  Returns the root node of the file tree.
*/
dj_container_status_t
d_file_tree_get_root(
    const struct dj_file_tree* _tree,
    struct dj_file_tree_node** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_tree)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = _tree->root;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_get_node
  Resolves a path string to its corresponding node in the tree.
*/
dj_container_status_t
d_file_tree_get_node(
    const struct dj_file_tree* _tree,
    const char*                _path,
    struct dj_file_tree_node** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_tree) ||
         (!_path) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_internal_file_tree_resolve_path(_tree,
                                              _path);

    // no node at that path
    return d_container_status_of((*_out)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_file_tree_get_parent
  Returns the parent of the given node.
*/
dj_container_status_t
d_file_tree_get_parent(
    const struct dj_file_tree_node* _node,
    struct dj_file_tree_node**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = _node->parent;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_get_child
  Returns the child at the given index from a directory node.
*/
dj_container_status_t
d_file_tree_get_child(
    const struct dj_file_tree_node* _node,
    size_t                          _index,
    struct dj_file_tree_node**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (_node->type != D_FILE_NODE_TYPE_DIR) ||
         (_index >= _node->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = _node->children[_index];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_get_child_by_name
  Searches the immediate children of a directory node for one matching the given
name.
*/
dj_container_status_t
d_file_tree_get_child_by_name(
    const struct dj_file_tree_node* _node,
    const char*                     _name,
    struct dj_file_tree_node**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_node) ||
         (!_name) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_node->type != D_FILE_NODE_TYPE_DIR)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    for (size_t i = 0; i < _node->count; i++)
    {
        if ( (_node->children[i])        &&
             (_node->children[i]->name)  &&
             (d_string_equals_cstr(_node->children[i]->name,
                                   _name)) )
        {
            *_out = _node->children[i];

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 5.  MODIFICATION
//==============================================================================

/*
d_file_tree_add_file
  Adds a file node at the given path. All intermediate directories must already
exist.
*/
int
d_file_tree_add_file(
    struct dj_file_tree* _tree,
    const char*          _path
)
{
    if ( (!_tree) ||
         (!_path) )
    {
        return -1;
    }

    char* parent_path = NULL;
    char* child_name  = NULL;

    // split path into parent + child
    if (d_internal_file_tree_split_parent_child(_path,
                                                _tree->separator,
                                                &parent_path,
                                                &child_name) != 0)
    {
        return -1;
    }

    // resolve parent directory
    struct dj_file_tree_node* parent_node =
        d_internal_file_tree_resolve_path(_tree,
                                          parent_path);
    if ( (!parent_node) ||
         (parent_node->type != D_FILE_NODE_TYPE_DIR) )
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* existing = NULL;

    // check for duplicate
    if (d_container_yes(d_file_tree_get_child_by_name(parent_node,
                                                      child_name,
                                                      &existing)))
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* new_node = NULL;

    (void)d_file_tree_node_new_file(child_name,
                                    &new_node);
    if (!new_node)
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    if (d_internal_file_tree_dir_add_child(parent_node,
                                           new_node) != 0)
    {
        d_file_tree_node_free(new_node);
        free(parent_path);
        free(child_name);

        return -1;
    }

    _tree->size++;
    free(parent_path);
    free(child_name);

    return 0;
}

/*
d_file_tree_add_dir
  Adds a directory node at the given path. The immediate parent directory must
already exist.
*/
int
d_file_tree_add_dir(
    struct dj_file_tree* _tree,
    const char*          _path
)
{
    if ( (!_tree) ||
         (!_path) )
    {
        return -1;
    }

    char* parent_path = NULL;
    char* child_name  = NULL;

    if (d_internal_file_tree_split_parent_child(_path,
                                                _tree->separator,
                                                &parent_path,
                                                &child_name) != 0)
    {
        return -1;
    }

    struct dj_file_tree_node* parent_node =
        d_internal_file_tree_resolve_path(_tree,
                                          parent_path);
    if ( (!parent_node) ||
         (parent_node->type != D_FILE_NODE_TYPE_DIR) )
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* existing = NULL;

    // check for duplicate
    if (d_container_yes(d_file_tree_get_child_by_name(parent_node,
                                                      child_name,
                                                      &existing)))
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* new_node = NULL;

    (void)d_file_tree_node_new_dir(child_name,
                                   &new_node);
    if (!new_node)
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    if (d_internal_file_tree_dir_add_child(parent_node,
                                           new_node) != 0)
    {
        d_file_tree_node_free(new_node);
        free(parent_path);
        free(child_name);

        return -1;
    }

    _tree->size++;
    free(parent_path);
    free(child_name);

    return 0;
}

/*
d_file_tree_add_symlink
  Adds a symbolic link node at the given path.
*/
int
d_file_tree_add_symlink(
    struct dj_file_tree* _tree,
    const char*          _path,
    const char*          _target
)
{
    if ( (!_tree)  ||
         (!_path)  ||
         (!_target) )
    {
        return -1;
    }

    char* parent_path = NULL;
    char* child_name  = NULL;

    if (d_internal_file_tree_split_parent_child(_path,
                                                _tree->separator,
                                                &parent_path,
                                                &child_name) != 0)
    {
        return -1;
    }

    struct dj_file_tree_node* parent_node =
        d_internal_file_tree_resolve_path(_tree,
                                          parent_path);
    if ( (!parent_node) ||
         (parent_node->type != D_FILE_NODE_TYPE_DIR) )
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* existing = NULL;

    // check for duplicate
    if (d_container_yes(d_file_tree_get_child_by_name(parent_node,
                                                      child_name,
                                                      &existing)))
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* new_node = NULL;

    (void)d_file_tree_node_new_symlink(child_name,
                                       _target,
                                       &new_node);
    if (!new_node)
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    if (d_internal_file_tree_dir_add_child(parent_node,
                                           new_node) != 0)
    {
        d_file_tree_node_free(new_node);
        free(parent_path);
        free(child_name);

        return -1;
    }

    _tree->size++;
    free(parent_path);
    free(child_name);

    return 0;
}

/*
d_file_tree_mkdir_p
  Creates all intermediate directories along the given path, similar to `mkdir
-p`. Components that already exist (and are directories) are silently skipped.
*/
int
d_file_tree_mkdir_p(
    struct dj_file_tree* _tree,
    const char*          _path
)
{
    char sep[2] = {0};

    if ( (!_tree) ||
         (!_path) )
    {
        return -1;
    }

    char* buf = d_strdup(_path);
    if (!buf)
    {
        return -1;
    }

    sep[0]  = _tree->separator;
    sep[1]  = '\0';
    struct dj_file_tree_node* current = _tree->root;
    char*                     saveptr = NULL;
    char* token = d_strtok_r(buf,
                             sep,
                             &saveptr);

    struct dj_file_tree_node* child   = NULL;
    struct dj_file_tree_node* new_dir = NULL;

    while (token)
    {
        if (current->type != D_FILE_NODE_TYPE_DIR)
        {
            free(buf);

            return -1;
        }

        (void)d_file_tree_get_child_by_name(current,
                                            token,
                                            &child);

        if (child)
        {
            // component exists; must be a directory to continue
            if (child->type != D_FILE_NODE_TYPE_DIR)
            {
                free(buf);

                return -1;
            }

            current = child;
        }
        else
        {
            // create the missing directory
            (void)d_file_tree_node_new_dir(token,
                                           &new_dir);
            if (!new_dir)
            {
                free(buf);

                return -1;
            }

            if (d_internal_file_tree_dir_add_child(current,
                                                   new_dir) != 0)
            {
                d_file_tree_node_free(new_dir);
                free(buf);

                return -1;
            }

            _tree->size++;
            current = new_dir;
        }

        token = d_strtok_r(NULL,
                           sep,
                           &saveptr);
    }

    free(buf);

    return 0;
}

/*
d_file_tree_remove
  Removes the node at the given path and all of its descendants. The root cannot
be removed.
*/
int
d_file_tree_remove(
    struct dj_file_tree* _tree,
    const char*          _path
)
{

    if ( (!_tree) ||
         (!_path) )
    {
        return -1;
    }

    struct dj_file_tree_node* node = d_internal_file_tree_resolve_path(_tree,
                                                                       _path);
    if (!node)
    {
        return -1;
    }

    // cannot remove root
    if (node == _tree->root)
    {
        return -1;
    }

    size_t removed_count = d_internal_file_tree_count_nodes(node);

    // detach from parent
    if (node->parent)
    {
        d_internal_file_tree_dir_remove_child(node->parent,
                                              node);
    }

    d_internal_file_tree_node_free_recursive(node);
    _tree->size -= removed_count;

    return 0;
}

/**
 * @brief Whether a node is another, or stands above it.
 *
 * @param[in] _node  the node that may stand above.
 * @param[in] _from  the node looked up from.
 * @return `true` when `_node` is `_from` or one of the directories it is in.
 */
static
bool
d_internal_file_tree_holds(
    const struct dj_file_tree_node* _node,
    const struct dj_file_tree_node* _from
)
{
    const struct dj_file_tree_node* above = _from;

    while ( (above) &&
            (above != _node) )
    {
        above = above->parent;
    }

    return (above != NULL);
}

/*
d_file_tree_move
  Moves a node from one path to another within the tree. The destination parent
must already exist and be a directory.
*/
int
d_file_tree_move(
    struct dj_file_tree* _tree,
    const char*          _old_path,
    const char*          _new_path
)
{
    if ( (!_tree)      ||
         (!_old_path)  ||
         (!_new_path) )
    {
        return -1;
    }

    struct dj_file_tree_node* node =
        d_internal_file_tree_resolve_path(_tree,
                                          _old_path);
    if ( (!node) ||
         (node == _tree->root) )
    {
        return -1;
    }

    char* parent_path = NULL;
    char* child_name  = NULL;

    if (d_internal_file_tree_split_parent_child(_new_path,
                                                _tree->separator,
                                                &parent_path,
                                                &child_name) != 0)
    {
        return -1;
    }

    struct dj_file_tree_node* new_parent =
        d_internal_file_tree_resolve_path(_tree,
                                          parent_path);
    // a directory to go to, and not itself or one below it: nothing would hold
    // it any more
    if ( (!new_parent)                               ||
         (new_parent->type != D_FILE_NODE_TYPE_DIR)  ||
         (d_internal_file_tree_holds(node,
                                     new_parent)) )
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* existing = NULL;

    // check for duplicate at destination
    if (d_container_yes(d_file_tree_get_child_by_name(new_parent,
                                                      child_name,
                                                      &existing)))
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    // rename the node
    struct dj_string* new_name = d_string_new_from_cstr(child_name);
    if (!new_name)
    {
        free(parent_path);
        free(child_name);

        return -1;
    }

    struct dj_file_tree_node* const old_parent = node->parent;

    // the new parent takes it first, for that can fail
    if (d_internal_file_tree_dir_add_child(new_parent,
                                           node) != 0)
    {
        d_string_free(new_name);
        free(parent_path);
        free(child_name);

        return -1;
    }

    // then the old one lets go of it; where the two are one, of the first of
    // its two places
    d_internal_file_tree_dir_remove_child(old_parent,
                                          node);
    node->parent = new_parent;

    // update name
    d_string_free(node->name);
    node->name = new_name;

    free(parent_path);
    free(child_name);

    return 0;
}

/*
d_file_tree_clear
  Removes all children from the root, leaving an empty tree with just the root
directory.
*/
void
d_file_tree_clear(
    struct dj_file_tree* _tree
)
{
    if ( (!_tree) ||
         (!_tree->root) )
    {
        return;
    }

    if (_tree->root->type == D_FILE_NODE_TYPE_DIR)
    {
        for (size_t i = 0; i < _tree->root->count; i++)
        {
            d_internal_file_tree_node_free_recursive(_tree->root->children[i]);
            _tree->root->children[i] = NULL;
        }

        _tree->root->count = 0;
    }

    _tree->size = 1;

    return;
}


//==============================================================================
// 6.  QUERY
//==============================================================================

/*
d_file_tree_is_empty
  Returns true if the tree contains only the root node with no children.
*/
dj_container_status_t
d_file_tree_is_empty(
    const struct dj_file_tree* _tree
)
{
    if (!_tree)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_tree->size <= 1)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_file_tree_size
  Returns the total number of nodes in the tree, including the root.
*/
size_t
d_file_tree_size(
    const struct dj_file_tree* _tree
)
{
    if (!_tree)
    {
        return 0;
    }

    return _tree->size;
}

/*
d_file_tree_contains
  Returns true if a node exists at the given path.
*/
dj_container_status_t
d_file_tree_contains(
    const struct dj_file_tree* _tree,
    const char*                _path
)
{
    if ( (!_tree) ||
         (!_path) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of(
               (d_internal_file_tree_resolve_path(_tree,
                                                  _path) != NULL)
                   ? D_CONTAINER_STATUS_OK
                   : D_CONTAINER_STATUS_NO);
}

/*
d_file_tree_is_file
  Returns true if the node at the given path is a regular file.
*/
dj_container_status_t
d_file_tree_is_file(
    const struct dj_file_tree* _tree,
    const char*                _path
)
{

    if ( (!_tree) ||
         (!_path) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree_node* node = d_internal_file_tree_resolve_path(_tree,
                                                                       _path);

    return d_container_status_of(( (node) &&
                                   (node->type == D_FILE_NODE_TYPE_FILE) )
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_file_tree_is_dir
  Returns true if the node at the given path is a directory.
*/
dj_container_status_t
d_file_tree_is_dir(
    const struct dj_file_tree* _tree,
    const char*                _path
)
{

    if ( (!_tree) ||
         (!_path) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_file_tree_node* node = d_internal_file_tree_resolve_path(_tree,
                                                                       _path);

    return d_container_status_of(( (node) &&
                                   (node->type == D_FILE_NODE_TYPE_DIR) )
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_file_tree_child_count
  Returns the number of immediate children of the node at the given path.
*/
size_t
d_file_tree_child_count(
    const struct dj_file_tree* _tree,
    const char*                _path
)
{

    if ( (!_tree) ||
         (!_path) )
    {
        return 0;
    }

    struct dj_file_tree_node* node = d_internal_file_tree_resolve_path(_tree,
                                                                       _path);
    if ( (!node) ||
         (node->type != D_FILE_NODE_TYPE_DIR) )
    {
        return 0;
    }

    return node->count;
}

/*
d_file_tree_depth
  Returns the depth of a node in the tree (root is depth 0).
*/
size_t
d_file_tree_depth(
    const struct dj_file_tree_node* _node
)
{
    if (!_node)
    {
        return 0;
    }

    const struct dj_file_tree_node* current = _node;

    size_t depth = 0;

    while (current->parent)
    {
        depth++;
        current = current->parent;
    }

    return depth;
}


//==============================================================================
// 7.  TRAVERSAL
//==============================================================================

/*
d_file_tree_traverse_preorder
  Visits every node in the tree in pre-order (parent before children).
*/
void
d_file_tree_traverse_preorder(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
)
{
    if ( (!_tree) ||
         (!_visitor) )
    {
        return;
    }

    d_internal_file_tree_traverse_preorder(_tree->root,
                                           0,
                                           _visitor,
                                           _context);

    return;
}

/*
d_file_tree_traverse_postorder
  Visits every node in the tree in post-order (children before parent).
*/
void
d_file_tree_traverse_postorder(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
)
{
    if ( (!_tree) ||
         (!_visitor) )
    {
        return;
    }

    d_internal_file_tree_traverse_postorder(_tree->root,
                                            0,
                                            _visitor,
                                            _context);

    return;
}

/**
 * @brief Doubles a breadth-first traversal's queue and its depths, refusing
 *        a capacity or a size that wraps.
 *
 * @param[in,out] _queue     the queue of nodes; replaced when it grows.
 * @param[in,out] _depths    each queued node's depth; replaced when it grows.
 * @param[in,out] _capacity  the capacity of both; doubled when they grow.
 * @return true when both grew; false when the doubled capacity or a size
 *         does not fit, or an allocation failed, and then both are freed.
 *
 * The two arrays grow together, so that a queue and its depths never
 * disagree on their capacity; a failure frees whichever block each pointer
 * holds, grown or not, so the caller only returns. Given two NULL arrays
 * and a capacity of half what it wants, it makes the first ones.
 */
static
bool
d_internal_file_tree_grow_queue(
    struct dj_file_tree_node*** _queue,
    size_t**                    _depths,
    size_t*                     _capacity
)
{
    size_t capacity    = 0;
    size_t queue_bytes = 0;
    size_t depth_bytes = 0;

    // a capacity or a size that wraps would shrink the queue
    if ( (d_ckd_mul(&capacity,
                    *_capacity,
                    2))                                  ||
         (d_ckd_mul(&queue_bytes,
                    capacity,
                    sizeof(struct dj_file_tree_node*)))  ||
         (d_ckd_mul(&depth_bytes,
                    capacity,
                    sizeof(size_t))) )
    {
        free(*_queue);
        free(*_depths);

        return false;
    }

    struct dj_file_tree_node** queue =
        (struct dj_file_tree_node**)realloc(*_queue,
                                            queue_bytes);

    // a failed realloc leaves the old block, which is freed with the depths
    if (!queue)
    {
        free(*_queue);
        free(*_depths);

        return false;
    }

    *_queue = queue;

    size_t* depths = (size_t*)realloc(*_depths,
                                      depth_bytes);

    // as above, for the depths, with the grown queue
    if (!depths)
    {
        free(*_queue);
        free(*_depths);

        return false;
    }

    *_depths   = depths;
    *_capacity = capacity;

    return true;
}

/*
d_file_tree_traverse_breadth_first
  Visits every node in the tree in breadth-first (level) order using an internal
queue allocated on the heap.
*/
void
d_file_tree_traverse_breadth_first(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
)
{
    if ( (!_tree)        ||
         (!_tree->root)  ||
         (!_visitor) )
    {
        return;
    }

    // the first 16 slots come from the same checked doubling as the rest
    size_t queue_capacity = 8;

    struct dj_file_tree_node** queue  = NULL;
    size_t*                    depths = NULL;

    if (!d_internal_file_tree_grow_queue(&queue,
                                         &depths,
                                         &queue_capacity))
    {
        return;
    }

    size_t tail = 0;

    // enqueue root
    queue[tail]  = _tree->root;
    depths[tail] = 0;
    tail++;

    size_t head = 0;

    while (head < tail)
    {
        struct dj_file_tree_node* current       = queue[head];
        size_t                    current_depth = depths[head];
        head++;

        _visitor(current,
                 current_depth,
                 _context);

        // enqueue children
        if (current->type == D_FILE_NODE_TYPE_DIR)
        {
            for (size_t i = 0; i < current->count; i++)
            {
                // grow queue if necessary; a failure has freed both
                if ( (tail >= queue_capacity) &&
                     (!d_internal_file_tree_grow_queue(&queue,
                                                       &depths,
                                                       &queue_capacity)) )
                {
                    return;
                }

                queue[tail]  = current->children[i];
                depths[tail] = current_depth + 1;
                tail++;
            }
        }
    }

    free(queue);
    free(depths);

    return;
}


//==============================================================================
// 8.  UTILITY
//==============================================================================

/**
 * @brief Collects _node and each of its ancestors, nearest first, into a
 *        stack from malloc.
 *
 * @param[in]  _node   the node; not NULL.
 * @param[out] _stack  receives the stack, which the caller frees; NULL on a
 *                     failure.
 * @param[out] _size   receives the number of nodes in it.
 * @return D_CONTAINER_STATUS_OK, or OVERFLOW or NO_MEMORY when the stack
 *         cannot grow.
 */
static
dj_container_status_t
d_internal_file_tree_ancestors(
    const struct dj_file_tree_node*   _node,
    const struct dj_file_tree_node*** _stack,
    size_t*                           _size
)
{
    *_stack = NULL;
    *_size  = 0;

    //   its first size is a constant, sixteen pointers, which cannot wrap,
    // and each later one is checked
    size_t                           stack_capacity = 16;
    const struct dj_file_tree_node** stack          =
        (const struct dj_file_tree_node**)malloc(
            stack_capacity * sizeof(const struct dj_file_tree_node*));

    if (!stack)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    size_t stack_size = 0;

    for (const struct dj_file_tree_node* current = _node;
         current;
         current = current->parent)
    {
        if (stack_size >= stack_capacity)
        {
            size_t bytes = 0;

            // a capacity or a size that wraps would shrink the stack
            if ( (d_ckd_mul(&stack_capacity,
                            stack_capacity,
                            2)) ||
                 (d_ckd_mul(&bytes,
                            stack_capacity,
                            sizeof(const struct dj_file_tree_node*))) )
            {
                free((void*)stack);

                return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
            }

            const struct dj_file_tree_node** grown =
                (const struct dj_file_tree_node**)realloc((void*)stack,
                                                          bytes);

            // a failed realloc leaves the old stack, which is freed here
            if (!grown)
            {
                free((void*)stack);

                return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
            }

            stack = grown;
        }

        stack[stack_size] = current;
        stack_size++;
    }

    *_stack = stack;
    *_size  = stack_size;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_node_path
  Builds the full path string from the root to the given node by walking up the
parent chain.
*/
dj_container_status_t
d_file_tree_node_path(
    const struct dj_file_tree*      _tree,
    const struct dj_file_tree_node* _node,
    struct dj_string**              _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_tree) ||
         (!_node) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const struct dj_file_tree_node** stack      = NULL;
    size_t                           stack_size = 0;

    dj_container_status_t status = d_internal_file_tree_ancestors(_node,
                                                                  &stack,
                                                                  &stack_size);

    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_string* result = d_string_new();

    if (!result)
    {
        free((void*)stack);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // build path from root to node
    const char sep[2] = { _tree->separator, '\0' };

    bool whole = true;  // no part of the path is missing

    // walk stack in reverse (root first), skipping the root itself
    for (size_t i = stack_size;
         ( (whole) &&
           (i > 0) );
         i--)
    {
        const struct dj_file_tree_node* const node = stack[i - 1];

        if (node == _tree->root)
        {
            continue;
        }

        whole = ( ( (d_string_is_empty(result)) ||
                    (d_string_append_cstr(result,
                                          sep)) ) &&
                  ( (node->name == NULL) ||
                    (d_string_append(result,
                                     node->name)) ) );
    }

    free((void*)stack);

    // a path that lacks a name is another file's
    if (!whole)
    {
        d_string_free(result);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_node_name
  Returns the name of the given node.
*/
dj_container_status_t
d_file_tree_node_name(
    const struct dj_file_tree_node* _node,
    const struct dj_string**        _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_node)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = _node->name;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_file_tree_print
  Prints an indented textual representation of the tree to the given output
stream.
*/
void
d_file_tree_print(
    const struct dj_file_tree* _tree,
    FILE*                      _stream
)
{
    if ( (!_tree) ||
         (!_stream) )
    {
        return;
    }

    d_internal_file_tree_print_node(_tree->root,
                                    0,
                                    _stream);

    return;
}
