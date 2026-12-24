/*******************************************************************************
* djinterp [container]                                               file_tree.h
*
*   A file-system tree container built on the N-ary tree infrastructure.
* Represents hierarchical directory structures with typed nodes (files,
* directories, symlinks) and supports path-based navigation using string
* paths (e.g. "src/core/main.c").
*   Provides operations for building trees manually, populating from an
* actual filesystem directory, querying by path, and depth-first or
* breadth-first traversal.
*
* HOW TO USE
* ----------
*   Include file_tree.h for a tree of files and folders:
* d_file_tree_new_with_separator makes one, d_file_tree_add_file and
* d_file_tree_mkdir_p add to it, d_file_tree_get_parent and the other accessors
* walk it, and d_file_tree_clear and d_file_tree_free empty and release it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer type
* and compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/tree/file/file_tree.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILE TREE
    ---------
    1.  Types
         1.  dj_file_node_type
         2.  dj_file_tree_node
         3.  dj_file_tree
         4.  fn_file_tree_visitor
    2.  Node creation and destruction
         1.  d_file_tree_node_new_file
         2.  d_file_tree_node_new_dir
         3.  d_file_tree_node_new_dir_with_capacity
         4.  d_file_tree_node_new_symlink
         5.  d_file_tree_node_free
    3.  Tree creation and destruction
         1.  d_file_tree_new
         2.  d_file_tree_new_with_separator
         3.  d_file_tree_new_from_path
         4.  d_file_tree_new_copy
         5.  d_file_tree_free
    4.  Navigation
         1.  d_file_tree_get_root
         2.  d_file_tree_get_node
         3.  d_file_tree_get_parent
         4.  d_file_tree_get_child
         5.  d_file_tree_get_child_by_name
    5.  Modification
         1.  d_file_tree_add_file
         2.  d_file_tree_add_dir
         3.  d_file_tree_add_symlink
         4.  d_file_tree_mkdir_p
         5.  d_file_tree_remove
         6.  d_file_tree_move
         7.  d_file_tree_clear
    6.  Query
         1.  d_file_tree_is_empty
         2.  d_file_tree_size
         3.  d_file_tree_contains
         4.  d_file_tree_is_file
         5.  d_file_tree_is_dir
         6.  d_file_tree_child_count
         7.  d_file_tree_depth
    7.  Traversal
         1.  d_file_tree_traverse_preorder
         2.  d_file_tree_traverse_postorder
         3.  d_file_tree_traverse_breadth_first
    8.  Utility
         1.  d_file_tree_node_path
         2.  d_file_tree_node_name
         3.  d_file_tree_print
*/

#ifndef DJINTERP_C_CONTAINER_TREE_FILE_TREE_H
#define DJINTERP_C_CONTAINER_TREE_FILE_TREE_H 1

// std
#include <stdbool.h>  // bool
#include <stdlib.h>   // size_t
// djinterp
#include "../../../djinterp.h"       // framework root
#include "../../container.h"         // dj_merge_conflict_flag,
                                     // dj_container_batch
#include "../../container_codes.h"   // dj_container_status_t
#include "../../../dstring.h"        // dj_string
#include "../../../filesys/dfile.h"  // D_FILE_PATH_SEP, dj_stat64_t
                                     // (file_tree.c)
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t,


D_EXTERN_C_BEGIN

                                                      // uint64_t

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FILE TREE
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_file_node_type
//   enum: classifies a file tree node as a regular file, directory, or
// symbolic link.
enum dj_file_node_type
{
    D_FILE_NODE_TYPE_FILE    = 0x00,
    D_FILE_NODE_TYPE_DIR,
    D_FILE_NODE_TYPE_SYMLINK
};

// 1.1.2
// dj_file_tree_node
//   struct: a single node in a file tree. Every node stores its name, type,
// and optional metadata. Directory nodes additionally maintain an array of
// child pointers.
struct dj_file_tree_node
{
    struct dj_string*          name;       // filename component
    enum dj_file_node_type     type;       // file, dir, or symlink
    struct dj_file_tree_node*  parent;     // NULL for root
    uint64_t                   file_size;  // size in bytes (files)
    uint32_t                   mode;       // permissions
    int64_t                    mtime;      // modification time (Unix seconds)
    void*                      user_data;  // arbitrary payload

    // directory-only fields
    struct dj_file_tree_node** children;   // child node array
    size_t                     count;      // number of children
    size_t                     capacity;   // allocated slots

    // symlink-only field
    struct dj_string*          link_target;
};

// 1.1.3
// dj_file_tree
//   struct: a file-system tree rooted at a single directory node. Tracks total
// node count and the separator character used when parsing or formatting
// string paths.
struct dj_file_tree
{
    struct dj_file_tree_node* root;
    size_t                    size;       // total node count
    char                      separator;  // path separator ('/' or '\\')
};

// 1.1.4
// fn_file_tree_visitor
//   typedef: callback invoked during traversal. Receives the current node, its
// depth in the tree, and an opaque context pointer.
typedef void (*fn_file_tree_visitor)(struct dj_file_tree_node* _node,
                                     size_t                    _depth,
                                     void*                     _context);

// 1.2    Node creation and destruction
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Creates a new file node with the given name.
 *
 * @param[in]  _name  the filename for this node; must not be NULL.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         file node; NULL_ARGUMENT if _name or _out is NULL; NO_MEMORY if an
 *         allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_new_file(
    const char*                _name,
    struct dj_file_tree_node** _out
);

// 1.2.2
/**
 * @brief Creates a new directory node with the given name and default child
 *        capacity.
 *
 * @param[in]  _name  the directory name for this node; must not be NULL.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         directory node; NULL_ARGUMENT if _out is NULL; NO_MEMORY if an
 *         allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_new_dir(
    const char*                _name,
    struct dj_file_tree_node** _out
);

// 1.2.3
/**
 * @brief Creates a new directory node with the given name and specified initial
 *        child capacity.
 *
 * @param[in]  _name      the directory name; must not be NULL.
 * @param[in]  _capacity  the initial number of child slots.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         directory node; NULL_ARGUMENT if _name or _out is NULL; NO_MEMORY if
 *         an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_new_dir_with_capacity(
    const char*                _name,
    size_t                     _capacity,
    struct dj_file_tree_node** _out
);

// 1.2.4
/**
 * @brief Creates a new symbolic link node with the given name and target path.
 *
 * @param[in]  _name    the link name; must not be NULL.
 * @param[in]  _target  the target path the symlink points to; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         symlink node; NULL_ARGUMENT if _name, _target or _out is NULL;
 *         NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_new_symlink(
    const char*                _name,
    const char*                _target,
    struct dj_file_tree_node** _out
);

// 1.2.5
/**
 * @brief Frees a single file tree node and its owned strings. Does NOT free
 *        children; use d_file_tree_free or the internal recursive free for
 *        that.
 *
 * @param[in,out] _node  the node to free; may be NULL.
 */
void
d_file_tree_node_free(
    struct dj_file_tree_node* _node
);

// 1.3    Tree creation and destruction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Creates a new file tree with a root directory node of the given name,
 *        using the platform default path separator.
 *
 * @param[in]  _root_name  the name for the root directory; must not be NULL.
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         file tree; NULL_ARGUMENT if _out is NULL; NO_MEMORY if an allocation
 *         fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_new(
    const char*           _root_name,
    struct dj_file_tree** _out
);

// 1.3.2
/**
 * @brief Creates a new file tree with a root directory node and a specific path
 *        separator character.
 *
 * @param[in]  _root_name  the name for the root directory; must not be NULL.
 * @param[in]  _separator  the character used to delimit path components.
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         file tree; NULL_ARGUMENT if _root_name or _out is NULL; NO_MEMORY if
 *         an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_new_with_separator(
    const char*           _root_name,
    char                  _separator,
    struct dj_file_tree** _out
);

// 1.3.3
/**
 * @brief Creates a file tree by scanning an actual filesystem directory. When
 *        _recursive is true, descends into all subdirectories.
 *
 * @param[in]  _filesystem_path  the path to the directory to scan; must not be
 *                               NULL.
 * @param[in]  _recursive        if true, scan subdirectories recursively.
 * @param[out] _out              receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         file tree; NULL_ARGUMENT if _filesystem_path or _out is NULL;
 *         INVALID_ARGUMENT if _filesystem_path is not a directory; IO if it is
 *         one but cannot be read; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_new_from_path(
    const char*           _filesystem_path,
    bool                  _recursive,
    struct dj_file_tree** _out
);

// 1.3.4
/**
 * @brief Creates a deep copy of an existing file tree.
 *
 * @param[in]  _other  the file tree to copy; must not be NULL.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         copy; NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails. On
 *         a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_new_copy(
    const struct dj_file_tree* _other,
    struct dj_file_tree**      _out
);

// 1.3.5
/**
 * @brief Frees a file tree and all of its nodes.
 *
 * @param[in,out] _tree  the file tree to free; may be NULL.
 */
void
d_file_tree_free(
    struct dj_file_tree* _tree
);

// 1.4    Navigation
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Returns the root node of the file tree.
 *
 * @param[in]  _tree  the file tree; must not be NULL.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the root node;
 *         NULL_ARGUMENT if _tree or _out is NULL. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_get_root(
    const struct dj_file_tree* _tree,
    struct dj_file_tree_node** _out
);

// 1.4.2
/**
 * @brief Resolves a path string to its corresponding node in the tree.
 *
 * @param[in]  _tree  the file tree to search.
 * @param[in]  _path  the path to resolve (e.g. "src/core/main.c").
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the node at the given
 *         path; NO if not found; NULL_ARGUMENT if _tree, _path or _out is NULL.
 *         On a failure or NO, *_out is NULL.
 */
dj_container_status_t
d_file_tree_get_node(
    const struct dj_file_tree* _tree,
    const char*                _path,
    struct dj_file_tree_node** _out
);

// 1.4.3
/**
 * @brief Returns the parent of the given node.
 *
 * @param[in]  _node  the node whose parent to retrieve.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the parent node;
 *         NULL_ARGUMENT if _node or _out is NULL. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_get_parent(
    const struct dj_file_tree_node* _node,
    struct dj_file_tree_node**      _out
);

// 1.4.4
/**
 * @brief Returns the child at the given index from a directory node.
 *
 * @param[in]  _node   the directory node; must not be NULL.
 * @param[in]  _index  the zero-based index of the child.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the child node;
 *         NULL_ARGUMENT if _node or _out is NULL; INDEX_RANGE if an index or a
 *         range is past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_get_child(
    const struct dj_file_tree_node* _node,
    size_t                          _index,
    struct dj_file_tree_node**      _out
);

// 1.4.5
/**
 * @brief Searches the immediate children of a directory node for one matching
 *        the given name.
 *
 * @param[in]  _node  the directory node to search; must not be NULL.
 * @param[in]  _name  the name to match; must not be NULL.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the matching child; NO
 *         if not found; NULL_ARGUMENT if _node, _name or _out is NULL;
 *         INDEX_RANGE if an index or a range is past the end. On a failure or
 *         NO, *_out is NULL.
 */
dj_container_status_t
d_file_tree_get_child_by_name(
    const struct dj_file_tree_node* _node,
    const char*                     _name,
    struct dj_file_tree_node**      _out
);

// 1.5    Modification
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Adds a file node at the given path. All intermediate directories must
 *        already exist.
 *
 * @param[in,out] _tree  the file tree.
 * @param[in]     _path  the path for the new file (e.g. "src/main.c").
 * @return 0 on success, -1 on failure (missing parent, duplicate, etc.).
 */
int
d_file_tree_add_file(
    struct dj_file_tree* _tree,
    const char*          _path
);

// 1.5.2
/**
 * @brief Adds a directory node at the given path. The immediate parent
 *        directory must already exist.
 *
 * @param[in,out] _tree  the file tree.
 * @param[in]     _path  the path for the new directory (e.g. "src/core").
 * @return 0 on success, -1 on failure.
 */
int
d_file_tree_add_dir(
    struct dj_file_tree* _tree,
    const char*          _path
);

// 1.5.3
/**
 * @brief Adds a symbolic link node at the given path.
 *
 * @param[in,out] _tree    the file tree.
 * @param[in]     _path    the path for the new symlink.
 * @param[in]     _target  the target the symlink points to.
 * @return 0 on success, -1 on failure.
 */
int
d_file_tree_add_symlink(
    struct dj_file_tree* _tree,
    const char*          _path,
    const char*          _target
);

// 1.5.4
/**
 * @brief Creates all intermediate directories along the given path, similar to
 *        `mkdir -p`. Components that already exist (and are directories) are
 *        silently skipped.
 *
 * @param[in,out] _tree  the file tree.
 * @param[in]     _path  the full directory path to create.
 * @return 0 on success, -1 on failure (a non-directory component blocks the
 *         path).
 */
int
d_file_tree_mkdir_p(
    struct dj_file_tree* _tree,
    const char*          _path
);

// 1.5.5
/**
 * @brief Removes the node at the given path and all of its descendants. The
 *        root cannot be removed.
 *
 * @param[in,out] _tree  the file tree.
 * @param[in]     _path  the path of the node to remove.
 * @return 0 on success, -1 on failure.
 */
int
d_file_tree_remove(
    struct dj_file_tree* _tree,
    const char*          _path
);

// 1.5.6
/**
 * @brief Moves a node from one path to another within the tree. The destination
 *        parent must already exist and be a directory, and not be the node
 *        itself or below it.
 *
 * @param[in,out] _tree      the file tree.
 * @param[in]     _old_path  the current path of the node.
 * @param[in]     _new_path  the desired new path.
 * @return 0 on success, -1 on failure.
 */
int
d_file_tree_move(
    struct dj_file_tree* _tree,
    const char*          _old_path,
    const char*          _new_path
);

// 1.5.7
/**
 * @brief Removes all children from the root, leaving an empty tree with just
 *        the root directory.
 *
 * @param[in,out] _tree  the file tree; may be NULL.
 */
void
d_file_tree_clear(
    struct dj_file_tree* _tree
);

// 1.6    Query
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Returns true if the tree contains only the root node with no children.
 *
 * @param[in] _tree  the file tree.
 * @return D_CONTAINER_STATUS_OK if the tree has no children under the root,
 *         false otherwise; NO if not; NULL_ARGUMENT if _tree is NULL.
 */
dj_container_status_t
d_file_tree_is_empty(
    const struct dj_file_tree* _tree
);

// 1.6.2
/**
 * @brief Returns the total number of nodes in the tree, including the root.
 *
 * @param[in] _tree  the file tree.
 * @return The total node count, or 0 if the tree is NULL.
 */
size_t
d_file_tree_size(
    const struct dj_file_tree* _tree
);

// 1.6.3
/**
 * @brief Returns true if a node exists at the given path.
 *
 * @param[in] _tree  the file tree.
 * @param[in] _path  the path to check.
 * @return D_CONTAINER_STATUS_OK if the path resolves to a node, false
 *         otherwise; NO if not; NULL_ARGUMENT if _tree or _path is NULL.
 */
dj_container_status_t
d_file_tree_contains(
    const struct dj_file_tree* _tree,
    const char*                _path
);

// 1.6.4
/**
 * @brief Returns true if the node at the given path is a regular file.
 *
 * @param[in] _tree  the file tree.
 * @param[in] _path  the path to check.
 * @return D_CONTAINER_STATUS_OK if the node exists and is a file, false
 *         otherwise; NO if not; NULL_ARGUMENT if _tree or _path is NULL.
 */
dj_container_status_t
d_file_tree_is_file(
    const struct dj_file_tree* _tree,
    const char*                _path
);

// 1.6.5
/**
 * @brief Returns true if the node at the given path is a directory.
 *
 * @param[in] _tree  the file tree.
 * @param[in] _path  the path to check.
 * @return D_CONTAINER_STATUS_OK if the node exists and is a directory, false
 *         otherwise; NO if not; NULL_ARGUMENT if _tree or _path is NULL.
 */
dj_container_status_t
d_file_tree_is_dir(
    const struct dj_file_tree* _tree,
    const char*                _path
);

// 1.6.6
/**
 * @brief Returns the number of immediate children of the node at the given
 *        path.
 *
 * @param[in] _tree  the file tree.
 * @param[in] _path  the path to the directory node.
 * @return The number of children, or 0 if the path is invalid or not a
 *         directory.
 */
size_t
d_file_tree_child_count(
    const struct dj_file_tree* _tree,
    const char*                _path
);

// 1.6.7
/**
 * @brief Returns the depth of a node in the tree (root is depth 0).
 *
 * @param[in] _node  the node whose depth to compute.
 * @return The depth of the node, or 0 if the node is NULL.
 */
size_t
d_file_tree_depth(
    const struct dj_file_tree_node* _node
);

// 1.7    Traversal
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Visits every node in the tree in pre-order (parent before children).
 *
 * @param[in]     _tree     the file tree.
 * @param[in]     _visitor  the callback to invoke on each node.
 * @param[in,out] _context  opaque pointer forwarded to the visitor.
 */
void
d_file_tree_traverse_preorder(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
);

// 1.7.2
/**
 * @brief Visits every node in the tree in post-order (children before parent).
 *
 * @param[in]     _tree     the file tree.
 * @param[in]     _visitor  the callback to invoke on each node.
 * @param[in,out] _context  opaque pointer forwarded to the visitor.
 */
void
d_file_tree_traverse_postorder(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
);

// 1.7.3
/**
 * @brief Visits every node in the tree in breadth-first (level) order using an
 *        internal queue allocated on the heap.
 *
 * @param[in]     _tree     the file tree.
 * @param[in]     _visitor  the callback to invoke on each node.
 * @param[in,out] _context  opaque pointer forwarded to the visitor.
 */
void
d_file_tree_traverse_breadth_first(
    const struct dj_file_tree* _tree,
    fn_file_tree_visitor       _visitor,
    void*                      _context
);

// 1.8    Utility
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Builds the full path string from the root to the given node by walking
 *        up the parent chain.
 *
 * @param[in]  _tree  the file tree (used for the separator character).
 * @param[in]  _node  the node whose path to construct.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new dj_string
 *         containing the full path; NULL_ARGUMENT if _tree, _node or _out is
 *         NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_path(
    const struct dj_file_tree*      _tree,
    const struct dj_file_tree_node* _node,
    struct dj_string**              _out
);

// 1.8.2
/**
 * @brief Returns the name of the given node.
 *
 * @param[in]  _node  the node whose name to retrieve.
 * @param[out] _out   receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the node's name string;
 *         NULL_ARGUMENT if _node or _out is NULL. On a failure, *_out is NULL.
 */
dj_container_status_t
d_file_tree_node_name(
    const struct dj_file_tree_node* _node,
    const struct dj_string**        _out
);

// 1.8.3
/**
 * @brief Prints an indented textual representation of the tree to the given
 *        output stream.
 *
 * @param[in]     _tree    the file tree to print.
 * @param[in,out] _stream  the output stream (e.g. stdout).
 */
void
d_file_tree_print(
    const struct dj_file_tree* _tree,
    FILE*                      _stream
);

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TREE_FILE_TREE_H
