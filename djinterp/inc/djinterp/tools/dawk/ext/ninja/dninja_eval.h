/*******************************************************************************
* djinterp [c][tools]                                              dninja_eval.h
*
* A Ninja build, loaded as ninja loads it.
*   A manifest is read with dninja, and each statement taken as ninja's
* manifest parser takes it, in order: variables bound in their scope as
* they are read, a subninja's scope within its parent's and an include's
* the same as its parent's; rules and pools defined; each build's paths
* evaluated in its scope and made canonical, its outputs and inputs made
* the nodes of a graph, its pool and its dyndep found; the defaults found
* among the nodes. What ninja refuses as it loads is refused, in ninja's
* words, at the line ninja names: a rule or a pool not defined or defined
* twice, a path that comes to nothing, an output two builds make, a default
* no build names, a file that cannot be read, a version the build requires
* that the ninja acted as is too old for.
*   A build's bindings are evaluated as ninja's EdgeEnv evaluates them:
* $in, $in_newline and $out from its paths, then the build's own bindings,
* then its rule's, evaluated in turn in the build's sense, then the scopes
* about it; a cycle among a rule's bindings is reported as ninja reports it.
* $in and $out are written shell-escaped where ninja escapes them.
*   The ninja acted as is a version: what it reads and how it words what it
* refuses follow the version, from 1.11 to 1.14, as the banner of dninja.h
* and each operation here say.
*
* HOW TO USE
* ----------
*   A build is loaded from its manifest, its edges and nodes read, and freed:
*     struct dj_ninja_graph* g = d_ninja_load("build.ninja", &options,
*                                             problem, sizeof(problem));
*     for (e = 0; e < d_ninja_edge_count(g); ++e)
*         rule = d_ninja_edge_rule(g, e);
*     d_ninja_graph_free(g);
*
* OPTIONS
* -------
*   What a load takes as ninja's own, in its dj_ninja_options: the directory
* paths are read from, the ninja version to load as, and whether it runs on
* Windows.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/tools/dawk/ext/ninja/dninja_eval.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.20
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Constants
         1.  D_NINJA_VERSION
    2.  Loading
         1.  dj_ninja_options
         2.  dj_ninja_graph
2.  OPERATIONS
    ----------
    1.  Loading
    2.  Edges
    3.  Nodes
    4.  Targets
    5.  Rules, pools and variables
    6.  Files and warnings
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_H
#define DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_H 1

// std
#include <stdbool.h>   // bool
#include <stddef.h>    // size_t
// djinterp
#include "./dninja.h"  // dj_ninja_section


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_NINJA_VERSION
//   constant: the ninja acted as when none is named: the newest, whose
//   reading the others' are measured against.
#define D_NINJA_VERSION "1.14.0"

// 1.2    Loading
//------------------------------------------------------------------------------
// 1.2.1
// dj_ninja_options
//   struct: how a build is loaded: the directory ninja runs in, which the
//   paths of the manifest and of its includes are read from, NULL or "" for
//   the process's; the version of ninja acted as, NULL for D_NINJA_VERSION;
//   and whether paths and escaping are Windows'.
struct dj_ninja_options
{
    const char* directory;
    const char* version;
    bool        win32;
};

// 1.2.2
// dj_ninja_graph
//   struct: a build loaded: its files, scopes, rules, pools, edges and
//   nodes, and its defaults.  Layout is private.
struct dj_ninja_graph;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Loading
//------------------------------------------------------------------------------
/**
 * @brief Loads a build from its manifest, as ninja loads one.
 *
 * @param[in]  _path      the manifest, as ninja would be given it.
 * @param[in]  _options   how; may be `NULL` for the defaults.
 * @param[out] _problem   receives why it could not be loaded, as ninja's
 *                        first line says it: "file:line: message", or
 *                        "loading 'file': why", or a version's refusal.
 * @param[in]  _capacity  the size of `_problem`.
 * @post   The caller frees the build with d_ninja_graph_free.
 * @return the build, or `NULL` when ninja would not load it, or memory ran
 *         out.
 */
struct dj_ninja_graph*
d_ninja_load(
    const char*                    _path,
    const struct dj_ninja_options* _options,
    char*                          _problem,
    size_t                         _capacity
);

// d_ninja_load_text loads a build from a manifest's text, named `_path`;
// what it includes is read from disk.
/**
 * @brief Loads a build from a manifest's text; what it includes is read from
 *        disk.
 *
 * @param[in]  _path      the manifest's name.
 * @param[in]  _text      its text.
 * @param[in]  _length    the length of `_text`, in bytes.
 * @param[in]  _options   how to load; NULL for the defaults.
 * @param[out] _problem   receives why it did not load.
 * @param[in]  _capacity  the size of `_problem`.
 * @return the build, for the caller to free with d_ninja_graph_free; NULL when
 *         it does not load.
 */
struct dj_ninja_graph*
d_ninja_load_text(
    const char*                    _path,
    const char*                    _text,
    size_t                         _length,
    const struct dj_ninja_options* _options,
    char*                          _problem,
    size_t                         _capacity
);

/**
 * @brief Releases a build.
 *
 * @param[in,out] _graph  the build; NULL is accepted.
 */
void
d_ninja_graph_free(
    struct dj_ninja_graph* _graph
);

// 2.2    Edges
//------------------------------------------------------------------------------
// the edges in the order the manifest gives them, from 0.  A section's nodes
// are given for D_NINJA_OUTPUT, D_NINJA_IMPLICIT_OUTPUT, D_NINJA_INPUT,
// D_NINJA_IMPLICIT, D_NINJA_ORDER_ONLY and D_NINJA_VALIDATION, each an array
// the build owns; an edge's pool is "" for the default.  Its file and line
// are the build statement's.
/**
 * @brief How many edges a build has, in the order the manifest gives them.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_edge_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief The rule an edge uses.
 *
 * @param[in] _graph  the build.
 * @param[in] _edge   the edge's index.
 * @return the rule's name; "" past the edges.
 */
const char*
d_ninja_edge_rule(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge
);

/**
 * @brief Whether an edge is phony.
 *
 * @param[in] _graph  the build.
 * @param[in] _edge   the edge's index.
 * @return true when it is; false otherwise, or past the edges.
 */
bool
d_ninja_edge_phony(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge
);

/**
 * @brief An edge's nodes of a section.
 *
 * @param[in]  _graph      the build.
 * @param[in]  _edge       the edge's index.
 * @param[in]  _section    the section: D_NINJA_OUTPUT, D_NINJA_IMPLICIT_OUTPUT,
 *                         D_NINJA_INPUT, D_NINJA_IMPLICIT, D_NINJA_ORDER_ONLY
 *                         or D_NINJA_VALIDATION.
 * @param[out] _out_nodes  receives the nodes, an array the build owns.
 * @return how many there are; 0 past the edges or for another section.
 */
size_t
d_ninja_edge_nodes(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge,
    enum dj_ninja_section        _section,
    const size_t**               _out_nodes
);

/**
 * @brief The pool an edge runs in.
 *
 * @param[in] _graph  the build.
 * @param[in] _edge   the edge's index.
 * @return the name; "" for the default, and past the edges.
 */
const char*
d_ninja_edge_pool(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge
);

/**
 * @brief The file an edge's build statement is in.
 *
 * @param[in] _graph  the build.
 * @param[in] _edge   the edge's index.
 * @return the path; "" past the edges.
 */
const char*
d_ninja_edge_file(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge
);

/**
 * @brief The line of an edge's build statement.
 *
 * @param[in] _graph  the build.
 * @param[in] _edge   the edge's index.
 * @return the line, counted from 1; 0 past the edges.
 */
size_t
d_ninja_edge_line(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge
);

/**
 * @brief Evaluates a binding of an edge as ninja's EdgeEnv does.
 *
 * @param[in]  _graph     the build.
 * @param[in]  _edge      the edge.
 * @param[in]  _name      the binding: command, description, depfile, any.
 * @param[in]  _escape    whether $in and $out are shell-escaped, as ninja
 *                        escapes them for every binding but depfile,
 *                        dyndep and rspfile.
 * @param[out] _problem   receives why it could not be: a cycle among the
 *                        rule's bindings, as ninja words one.
 * @param[in]  _capacity  the size of `_problem`.
 * @post   The caller frees the text.
 * @return the value, "" for a binding the edge has nowhere, or `NULL` for
 *         a cycle or memory that ran out.
 */
char*
d_ninja_edge_binding(
    const struct dj_ninja_graph* _graph,
    size_t                       _edge,
    const char*                  _name,
    bool                         _escape,
    char*                        _problem,
    size_t                       _capacity
);

// 2.3    Nodes
//------------------------------------------------------------------------------
// the nodes in the order the manifest first names them, from 0, each a
// canonical path.  A node's in-edge is D_NINJA_NONE for a source; its
// out-edges are the edges it is an input of, and its validation edges
// those it validates; each array is the node's.  d_ninja_node_find finds
// a node by a path, made canonical first; D_NINJA_NONE for none.
/**
 * @brief How many nodes a build has, in the order the manifest first names
 *        them.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_node_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief A node's canonical path.
 *
 * @param[in] _graph  the build.
 * @param[in] _node   the node's index.
 * @return the path; "" past the nodes.
 */
const char*
d_ninja_node_path(
    const struct dj_ninja_graph* _graph,
    size_t                       _node
);

/**
 * @brief The edge that makes a node.
 *
 * @param[in] _graph  the build.
 * @param[in] _node   the node's index.
 * @return the edge's index; D_NINJA_NONE for a source, or past the nodes.
 */
size_t
d_ninja_node_in_edge(
    const struct dj_ninja_graph* _graph,
    size_t                       _node
);

/**
 * @brief The edges a node is an input of.
 *
 * @param[in]  _graph      the build.
 * @param[in]  _node       the node's index.
 * @param[out] _out_edges  receives the edges, an array the node owns.
 * @return how many there are; 0 past the nodes.
 */
size_t
d_ninja_node_out_edges(
    const struct dj_ninja_graph* _graph,
    size_t                       _node,
    const size_t**               _out_edges
);

/**
 * @brief The edges a node validates.
 *
 * @param[in]  _graph      the build.
 * @param[in]  _node       the node's index.
 * @param[out] _out_edges  receives the edges, an array the node owns.
 * @return how many there are; 0 past the nodes.
 */
size_t
d_ninja_node_validation_edges(
    const struct dj_ninja_graph* _graph,
    size_t                       _node,
    const size_t**               _out_edges
);

/**
 * @brief A node, by a path made canonical first.
 *
 * @param[in] _graph   the build.
 * @param[in] _path    the path.
 * @param[in] _length  the length of `_path`, in bytes.
 * @return the node's index; D_NINJA_NONE for none.
 */
size_t
d_ninja_node_find(
    const struct dj_ninja_graph* _graph,
    const char*                  _path,
    size_t                       _length
);

// 2.4    Targets
//------------------------------------------------------------------------------
// the defaults the manifest names, in its order; the roots, every output
// no edge takes as an input, in edge order, as ninja's RootNodes finds
// them.  Each array is the build's.
/**
 * @brief The defaults the manifest names, in its order.
 *
 * @param[in]  _graph      the build.
 * @param[out] _out_nodes  receives the nodes, an array the build owns.
 * @return how many there are.
 */
size_t
d_ninja_defaults(
    const struct dj_ninja_graph* _graph,
    const size_t**               _out_nodes
);

/**
 * @brief The roots: every output no edge takes as an input, in edge order, as
 *        ninja's RootNodes finds them.
 *
 * @param[in]  _graph      the build.
 * @param[out] _out_nodes  receives the nodes, an array the build owns.
 * @return how many there are.
 */
size_t
d_ninja_roots(
    const struct dj_ninja_graph* _graph,
    const size_t**               _out_nodes
);

// 2.5    Rules, pools and variables
//------------------------------------------------------------------------------
// the rules of the top scope, phony among them, sorted by name, as ninja's
// rules tool lists them; d_ninja_rule_binding writes one of a rule's
// bindings as ninja's Unparse does, `NULL` for one it does not have, for
// the caller to free.  The pools, the two ninja defines first - "" and
// console - then the manifest's.  d_ninja_variable gives a variable of
// the top scope, "" for none, for the caller to free.
/**
 * @brief How many rules the top scope has, phony among them, sorted by name, as
 *        ninja's rules tool lists them.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_rule_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief A rule's name.
 *
 * @param[in] _graph  the build.
 * @param[in] _rule   the rule's index.
 * @return the name; "" past the rules.
 */
const char*
d_ninja_rule_name(
    const struct dj_ninja_graph* _graph,
    size_t                       _rule
);

/**
 * @brief Writes one of a rule's bindings as ninja's Unparse does.
 *
 * @param[in] _graph  the build.
 * @param[in] _rule   the rule's index.
 * @param[in] _name   the binding's name.
 * @return the binding, for the caller to free; NULL for one the rule does not
 *         have.
 */
char*
d_ninja_rule_binding(
    const struct dj_ninja_graph* _graph,
    size_t                       _rule,
    const char*                  _name
);

/**
 * @brief How many pools a build has: the two ninja defines first - "" and
 *        console - then the manifest's.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_pool_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief A pool's name.
 *
 * @param[in] _graph  the build.
 * @param[in] _pool   the pool's index.
 * @return the name; "" past the pools.
 */
const char*
d_ninja_pool_name(
    const struct dj_ninja_graph* _graph,
    size_t                       _pool
);

/**
 * @brief A pool's depth.
 *
 * @param[in] _graph  the build.
 * @param[in] _pool   the pool's index.
 * @return the depth; 0 past the pools.
 */
int
d_ninja_pool_depth(
    const struct dj_ninja_graph* _graph,
    size_t                       _pool
);

/**
 * @brief A variable of the top scope.
 *
 * @param[in] _graph  the build.
 * @param[in] _name   the variable's name.
 * @return its value, for the caller to free, "" for none; NULL when memory runs
 *         out.
 */
char*
d_ninja_variable(
    const struct dj_ninja_graph* _graph,
    const char*                  _name
);

// 2.6    Files and warnings
//------------------------------------------------------------------------------
// the files read, the manifest first, then each include and subninja in
// the order read; the warnings ninja would print as it loaded, in its
// words.
/**
 * @brief How many files were read: the manifest first, then each include and
 *        subninja in the order read.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_file_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief A file's path.
 *
 * @param[in] _graph  the build.
 * @param[in] _file   the file's index.
 * @return the path; "" past the files.
 */
const char*
d_ninja_file_path(
    const struct dj_ninja_graph* _graph,
    size_t                       _file
);

/**
 * @brief How many warnings ninja would have printed as it loaded.
 *
 * @param[in] _graph  the build.
 * @return the count; 0 for a missing build.
 */
size_t
d_ninja_warning_count(
    const struct dj_ninja_graph* _graph
);

/**
 * @brief A warning, in ninja's words.
 *
 * @param[in] _graph    the build.
 * @param[in] _warning  the warning's index.
 * @return the warning; "" past the warnings.
 */
const char*
d_ninja_warning(
    const struct dj_ninja_graph* _graph,
    size_t                       _warning
);

#endif  // DJINTERP_TOOLS_DAWK_EXT_NINJA_DNINJA_EVAL_H
