/*******************************************************************************
* djinterp [parsegen]                                                      glr.h
*
* The generalized parser: RNGLR over LR tables, reading a lattice, building a
* shared packed parse forest, and evaluating it.
*   RNGLR (Scott and Johnstone) is correct on every context-free grammar,
* empty rules and hidden left recursion included, and on a grammar with no
* conflicts its work grows linearly with the input. It runs the tables
* lr.h builds - their right-nulled reductions are what it needs - and any
* number of parses may run one set of tables at once: a parse's state
* lives in the arena it is given.
*
*   THE INPUT IS A LATTICE. Positions 0 to n - 1; the parse starts at 0
* and must end at n - 1. An edge is (from, to, terminal, cost, payload,
* value): a position may have several, one for each class a token is in, and
* an edge may span several positions - a token made of several, or something
* the caller parsed beforehand. An edge's value becomes its leaf's attribute
* value. A string is the lattice of its single tokens or bytes.
*
*   SKIP EDGES. An edge whose terminal is D_PARSEGEN_SKIP reads nothing:
* it passes over its positions at its cost. Input that may or may not be
* there costs something when it is skipped and nothing when it is read, so
* tolerant parsing and optional filler words are the same mechanism. A skip
* before a token is charged to that token's leaf, which spans it; a skip
* before the end of the input, to the reading.
*
*   SEVERAL STARTS. Tables built with several start rules are read as
* each of them at once; the forest's top node has one family per reading,
* whose production is the start's index.
*
*   THE REDUCE HOOK. Called at each reduction with the production's
* handle and its children's attribute values, the hook rejects the reduction
* or gives the new node's value and a cost. A constraint between children
* therefore prunes during the parse, not after it. Values are PODs of a size
* the caller sets, at least 64 bits; with no hook there are none. The hook's
* answer must be a function of its arguments: a reduction found on several
* stacks at once - the same production over the same children - may be
* offered to it once, and its answer then stands for every stack.
*
*   THE FOREST is keyed by symbol, span and value: reductions whose
* values differ are never packed into one node, so a constraint checked at a
* reduction still holds when the forest is read.
*
*   A BINARIZED FOREST. A parse may walk a production of three symbols or
* more an edge at a time, after the BRNGLR algorithm of Scott, Johnstone and
* Economopoulos: its work, and its forest, then grow at worst as the cube of
* the input on any grammar. Such a production's families have two children:
* its first symbol's node and an intermediate node, which stands for the
* symbols after a dot, the last two of them its own two children. The
* binarize slider (glr_options.h) chooses the shortest production binarized;
* its default keeps every production whole. d_parsegen_forest_runs reads a
* family's whole runs of children either way.
*
*   EVALUATION. The forest is evaluated in semirings: Boolean,
* counting, min-plus over costs, and lazy k-best (Huang and Chiang), or a
* caller's own. Ties between readings of equal cost are broken by the
* productions' priorities, then by their canonical order - never by the order
* rules or sources were added.
*
*   FAILURE IS EXACT, LIMITS ARE A STATUS. When nothing parses,
* the forest gives the furthest position reached, the terminals that could
* have come there, and the stacks alive there: each node's LR state, and its
* edges back, each labelled with the forest node - and so the value - of what
* was read between its two nodes. A caller can then say what was read when it
* says what was expected. A parse that reaches a cap stops with a status of
* its own: neither a failure nor a partial result.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/lr.h, memory/arena.h.
*
* HOW TO USE
* ----------
*   Parse a lattice with d_parsegen_parse, or bytes with d_parsegen_parse_bytes,
* given tables from lr.h and an arena the parse lives in. Read the forest with
* d_parsegen_forest_value, d_parsegen_forest_child and d_parsegen_forest_handle,
* and a family's whole runs of children with d_parsegen_forest_runs; evaluate
* it with d_parsegen_forest_recognized, d_parsegen_forest_count or a
* semiring of the caller's (d_parsegen_forest_evaluate), checking
* d_parsegen_forest_cyclic first; walk its best derivations with
* d_parsegen_kbest_init, d_parsegen_kbest_get, d_parsegen_kbest_family and
* d_parsegen_kbest_child. On a failure, read the stacks alive where the parse
* stopped from the forest's `stacks`, following their edges back with
* d_parsegen_forest_stack_edge.
*
* OPTIONS
* -------
*   dj_parsegen_parse_options, in glr_options.h, which this header includes:
* the reduce hook and its context, the size of a value, caps on stack
* nodes, forest nodes, empty values and partial reductions, 0 for the
* default, and the binarize slider, 0 for the build's. A NULL options parses
* with no hook, the default caps and the build's slider. The default an
* option of 0 stands for is the djin parsegen's row, once d_parsegen_register
* has run (settings.h), and its knob otherwise: d_parsegen_parse_settings
* gives them as they stand, and d_parsegen_parse_settings_from installs the
* reader.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_PARSE_DEFAULT_NODES, D_PARSEGEN_PARSE_DEFAULT_FOREST,
* D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES and D_PARSEGEN_PARSE_DEFAULT_PARTIALS
* are the caps a zero selects, each overridable before this header is
* included; the arena's max_bytes caps bytes. D_CFG_PARSEGEN_GLR_BINARIZE_FROM
* is the slider's default, and D_CFG_PARSEGEN_GLR_BINARIZED compiles the
* binarized walk (cfg_parsegen.h).
* The header declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/glr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INPUT
    -----
    1.  dj_parsegen_edge
        dj_parsegen_lattice
         1.  D_PARSEGEN_SKIP
         2.  D_PARSEGEN_NO_POSITION
         3.  dj_parsegen_edge
         4.  dj_parsegen_lattice
2.  THE FOREST
    ----------
    1.  Nodes and families
         1.  dj_parsegen_parse_status
         2.  Node flags
              1.  D_PARSEGEN_FOREST_LEAF
              2.  D_PARSEGEN_FOREST_EMPTY
              3.  D_PARSEGEN_FOREST_TOP
              4.  D_PARSEGEN_FOREST_INTERMEDIATE
         3.  dj_parsegen_forest_node
         4.  dj_parsegen_forest_family
    2.  dj_parsegen_stacks
         1.  dj_parsegen_stack_node
         2.  dj_parsegen_stack_edge
         3.  dj_parsegen_stacks
    3.  dj_parsegen_forest
3.  EVALUATION
    ----------
    1.  dj_parsegen_semiring
    2.  dj_parsegen_kbest
    3.  dj_parsegen_run_fn
4.  OPERATIONS
    ----------
    1.  Parsing
    2.  Walking
    3.  Evaluation
*/

#ifndef DJINTERP_C_PARSEGEN_GLR_H
#define DJINTERP_C_PARSEGEN_GLR_H 1

// std
#include <stddef.h>               // size_t
// djinterp
#include "../../parse/c/diagnostic.h"  // the channel a parse reports through
#include "./lr.h"                      // the tables a parse runs
#include "./termset.h"                 // the expected set
#include "./glr_options.h"             // dj_parsegen_parse_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  INPUT
//==============================================================================

// 1.1    dj_parsegen_edge, dj_parsegen_lattice
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSEGEN_SKIP
//   constant: the terminal of a skip edge, which reads nothing.
#define D_PARSEGEN_SKIP                 0xFFFFFFFEu

// 1.1.2
// D_PARSEGEN_NO_POSITION
//   constant: the span of an empty derivation, which is shared by every
// position it occurs at: its position is its parent's.
#define D_PARSEGEN_NO_POSITION          0xFFFFFFFFu

// 1.1.3
// dj_parsegen_edge
//   struct: one edge of a lattice. `terminal` is a table terminal (lr.h's
// numbering), or D_PARSEGEN_SKIP. `value` points to the leaf's attribute
// value, of the parse's value size, or is NULL for zeros; `payload` is the
// caller's own, never read here. `from` < `to`.
struct dj_parsegen_edge
{
    uint32_t    from;
    uint32_t    to;
    uint32_t    terminal;
    uint32_t    reserved;
    uint64_t    cost;
    const void* payload;
    const void* value;
};

// 1.1.4
// dj_parsegen_lattice
//   struct: the edges, in any order, over `positions` positions.
struct dj_parsegen_lattice
{
    const struct dj_parsegen_edge* edges;
    uint32_t                       edge_count;
    uint32_t                       positions;
};


//==============================================================================
// 2.  THE FOREST
//==============================================================================

// 2.1    Nodes and families
//------------------------------------------------------------------------------
// 2.1.1
// dj_parsegen_parse_status
//   enum: how a parse ended.
enum dj_parsegen_parse_status
{
    D_PARSEGEN_PARSE_OK     = 0,
    D_PARSEGEN_PARSE_FAILED = 1,
    D_PARSEGEN_PARSE_LIMIT  = 2
};

// 2.1.2
// Node flags
//   flag: what a forest node's flags say.

// 2.1.2.1
// D_PARSEGEN_FOREST_LEAF
//   flag: the node is a terminal's leaf, and `edge` is its lattice edge.
#define D_PARSEGEN_FOREST_LEAF          0x01u

// 2.1.2.2
// D_PARSEGEN_FOREST_EMPTY
//   flag: the node is an empty derivation, shared by every position.
#define D_PARSEGEN_FOREST_EMPTY         0x02u

// 2.1.2.3
// D_PARSEGEN_FOREST_TOP
//   flag: the node is the forest's top node.
#define D_PARSEGEN_FOREST_TOP           0x04u

// 2.1.2.4
// D_PARSEGEN_FOREST_INTERMEDIATE
//   flag: the node is a binarized production's intermediate node. Its
// `symbol` is the production and its `edge` the dot: it stands for the
// production's symbols after the dot, two or more, over its span. Each of its
// families has the production as its own and two children: the node of the
// symbol after the dot, and the intermediate node for the symbols after that
// one, or the last symbol's node where two are left. With
// D_PARSEGEN_FOREST_EMPTY too, every symbol it stands for is empty, and it is
// shared by every position. In a parse with values its value is the values of
// the symbols it stands for, one after another in the forest's values from its
// own offset: d_parsegen_forest_value gives the first.
#define D_PARSEGEN_FOREST_INTERMEDIATE  0x08u

// 2.1.3
// dj_parsegen_forest_node
//   struct: a symbol over a span with a value. A leaf's `edge` is its
// lattice edge and `cost` the edge's with any skip before it; an inner
// node's families are `family_count` consecutive entries from
// `first_family`... once the forest is sealed; `value` is an offset into
// the forest's values. An intermediate node's `symbol` is a production and
// its `edge` a dot (D_PARSEGEN_FOREST_INTERMEDIATE).
struct dj_parsegen_forest_node
{
    uint32_t symbol;
    uint32_t start;
    uint32_t end;
    uint32_t flags;
    uint32_t value;
    uint32_t edge;
    uint32_t first_family;
    uint32_t family_count;
    uint64_t cost;
};

// 2.1.4
// dj_parsegen_forest_family
//   struct: one way a node was derived: a production, its children in
// `children` from `first_child`, and the cost its reduction added. The top
// node's families have the start's index as their production and one child.
// A binarized production's family has two children, the second an
// intermediate node, and the cost is on the family that completes the
// production; an intermediate node's families cost nothing.
struct dj_parsegen_forest_family
{
    uint32_t production;
    uint32_t first_child;
    uint32_t child_count;
    uint32_t reserved;
    uint64_t cost;
};

// 2.2    dj_parsegen_stacks
//------------------------------------------------------------------------------
// 2.2.1
// dj_parsegen_stack_node
//   struct: a node of the stacks a failed parse left: an LR state at a
// position, and its edges back, `edge_count` of the stacks' edges from
// `first_edge`.
struct dj_parsegen_stack_node
{
    uint32_t state;
    uint32_t position;
    uint32_t first_edge;
    uint32_t edge_count;
};

// 2.2.2
// dj_parsegen_stack_edge
//   struct: an edge back from a stack node: the forest node it is labelled
// with - what was read between the two nodes, with its value - and the older
// node it leads to, an index into the stacks' nodes.
struct dj_parsegen_stack_edge
{
    uint32_t label;
    uint32_t target;
};

// 2.2.3
// dj_parsegen_stacks
//   struct: the stacks alive where a failed parse stopped, after the
// reductions its expected set runs. The first `top_count` nodes are those at
// the furthest position, in order of state; the rest are every node their
// edges lead back to, each once, in the order a walk back first meets them.
// A node's edges are in the order they were made. From a node whose state
// has an item [A -> a . b], every path back of |a| edges reads a: its labels,
// last first, are a's symbols. Empty unless the parse failed.
struct dj_parsegen_stacks
{
    const struct dj_parsegen_stack_node* nodes;
    const struct dj_parsegen_stack_edge* edges;
    uint32_t                             node_count;
    uint32_t                             edge_count;
    uint32_t                             top_count;
    uint32_t                             reserved;
};

// 2.3    dj_parsegen_forest
//------------------------------------------------------------------------------
// dj_parsegen_forest
//   struct: a parse's result. `top` is the top node when the status is OK.
// On failure `furthest` is the furthest position the parse was alive at,
// `expected` the terminals that could have come there, `$end` included
// where the input could have stopped, and `stacks` the stacks alive there,
// whose edges are labelled with this forest's nodes. `steps` counts the
// parse's work, for the linear-time check. `cyclic` is 1 when a derivation
// from the top reaches a node again - a grammar where a symbol derives
// itself - and the input has infinitely many parses. `binarize_from` is the
// slider the parse ran with, auto resolved: D_PARSEGEN_BINARIZE_NEVER where
// every production was kept whole, so a reader can tell the two forms apart.
struct dj_parsegen_forest
{
    const struct dj_parsegen_tables*        tables;
    const struct dj_parsegen_lattice*       lattice;
    const struct dj_parsegen_forest_node*   nodes;
    uint32_t                                node_count;
    uint32_t                                family_count;
    const struct dj_parsegen_forest_family* families;
    const uint32_t*                         children;
    const unsigned char*                    values;
    uint32_t                                value_size;
    uint32_t                                status;
    uint32_t                                top;
    uint32_t                                furthest;
    struct dj_parsegen_termset              expected;
    struct dj_parsegen_stacks               stacks;
    uint64_t                                steps;
    uint32_t                                stack_nodes;
    uint32_t                                stack_edges;
    uint32_t                                cyclic;
    uint32_t                                binarize_from;
};


//==============================================================================
// 3.  EVALUATION
//==============================================================================

// 3.1    dj_parsegen_semiring
//------------------------------------------------------------------------------
// dj_parsegen_semiring
//   struct: a caller's semiring: values of `size` bytes, its zero and
// one, sum and product, and the weight of a leaf and of a family (each may
// be NULL for one). Evaluation is over an acyclic forest. An intermediate
// node's families weigh one, unasked: a production's weight is on the family
// that completes it.
struct dj_parsegen_semiring
{
    uint32_t    size;
    const void* zero;
    const void* one;
    void      (*sum)(void*       _ctx,
                     const void* _a,
                     const void* _b,
                     void*       _out);
    void      (*product)(void*       _ctx,
                         const void* _a,
                         const void* _b,
                         void*       _out);
    void      (*leaf)(void*                            _ctx,
                      const struct dj_parsegen_forest* _forest,
                      uint32_t                         _node,
                      void*                            _out);
    void      (*family)(void*                            _ctx,
                        const struct dj_parsegen_forest* _forest,
                        uint32_t                         _family,
                        void*                            _out);
    void*       ctx;
};

// 3.2    dj_parsegen_kbest
//------------------------------------------------------------------------------
// dj_parsegen_kbest
//   struct: lazy k-best over a forest (Huang and Chiang's third algorithm):
// derivations are found in order of cost, ties broken by priority and then
// by production order, only as far as they are asked for. A derivation of
// a node is named by its rank there; d_parsegen_kbest_family and
// d_parsegen_kbest_child walk one.
struct dj_parsegen_kbest
{
    const struct dj_parsegen_forest* forest;
    struct dj_arena*                 arena;
    void*                            state;
    uint32_t                         acyclic;
    uint32_t                         reserved;
};

// 3.3    dj_parsegen_run_fn
//------------------------------------------------------------------------------
// dj_parsegen_run_fn
//   type: given each whole run of children a family stands for, in order,
// by d_parsegen_forest_runs. Returns 0 to go on; any other value stops the
// walk, which returns it.
typedef int (*dj_parsegen_run_fn)(void*           _ctx,
                                  uint32_t        _family,
                                  const uint32_t* _children,
                                  uint32_t        _count);


//==============================================================================
// 4.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 4.1    Parsing
//------------------------------------------------------------------------------
//   both return 0 with the forest filled - its status says whether anything
// parsed - or -1 on an invalid argument or input, reported.
/**
 * @brief Parses a lattice with tables: RNGLR, with the extensions glr.c's
 *        header gives.
 *
 * The forest, and everything it points to, lives in the arena.
 *
 * @param[in]     _tables   the tables.
 * @param[in]     _lattice  the input; it must outlive the forest.
 * @param[in]     _options  the options; may be NULL for no hook and the default
 *                          caps.
 * @param[in,out] _arena    where the parse and its forest live; its byte cap is
 *                          the parse's.
 * @param[out]    _forest   receives the result.
 * @param[in,out] _diag     receives a bad argument or input, a failure, or a
 *                          cap reached; may be NULL.
 * @return 0 with the forest filled - its status says whether anything parsed -
 *         or -1 on an invalid argument or input.
 */
D_NODISCARD
int
d_parsegen_parse(
    const struct dj_parsegen_tables*        _tables,
    const struct dj_parsegen_lattice*       _lattice,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_forest*              _forest,
    struct dj_parse_diag_sink*              _diag
);

/**
 * @brief Parses bytes with tables made from a byte grammar: the lattice of the
 *        bytes' terminals, one edge per byte, positions 0 to `_length`.
 *
 * A byte no class of the grammar has is a position nothing leaves, so the parse
 * fails there.
 *
 * @param[in]     _tables   the tables; they must have a byte map.
 * @param[in]     _bytes    the bytes; may be NULL when `_length` is 0.
 * @param[in]     _length   how many.
 * @param[in]     _options  as d_parsegen_parse's.
 * @param[in,out] _arena    as d_parsegen_parse's; the lattice lives there too.
 * @param[out]    _forest   receives the result.
 * @param[in,out] _diag     as d_parsegen_parse's.
 * @return As d_parsegen_parse.
 */
D_NODISCARD
int
d_parsegen_parse_bytes(
    const struct dj_parsegen_tables*        _tables,
    const void*                             _bytes,
    size_t                                  _length,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_forest*              _forest,
    struct dj_parse_diag_sink*              _diag
);

/**
 * @brief The settings an option of 0 stands for, now: the knobs', as the
 *        installed reader changes them, if one is.
 *
 * @param[out] _settings  the settings; may not be NULL.
 */
void
d_parsegen_parse_settings(
    struct dj_parsegen_parse_settings* _settings
);

/**
 * @brief Installs the reader an option of 0 consults; NULL goes back to the
 *        knobs.
 *
 * @note d_parsegen_register installs parsegen's group's (settings.h).
 * @note Shared by every parse in the program, so it is installed before the
 *       program starts its threads, as a djin is registered; a parse never
 *       writes it.
 *
 * @param[in] _reader  the reader, or NULL.
 */
void
d_parsegen_parse_settings_from(
    dj_parsegen_parse_settings_fn _reader
);

// 4.2    Walking
//------------------------------------------------------------------------------
/**
 * @brief A forest node's attribute value.
 *
 * @param[in] _forest  the forest.
 * @param[in] _node    the node.
 * @return Its value's bytes, or NULL when the parse had no values or the node
 *         is not the forest's.
 */
const void*
d_parsegen_forest_value(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node
);

/**
 * @brief One child of a family.
 *
 * @param[in] _forest  the forest.
 * @param[in] _family  the family.
 * @param[in] _index   which child.
 * @return The child node, or D_PARSEGEN_LR_NONE when there is no such child.
 */
uint32_t
d_parsegen_forest_child(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family,
    uint32_t                         _index
);

/**
 * @brief The handle of a family's production: what the grammar's author tagged
 *        the alternative with.
 *
 * @param[in] _forest  the forest.
 * @param[in] _family  the family.
 * @return The handle, or D_PARSEGEN_NO_HANDLE when the production has none or
 *         the family is the top node's.
 */
uint32_t
d_parsegen_forest_handle(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family
);

/**
 * @brief Gives each whole run of children a family stands for to a visitor,
 *        unpacking intermediate nodes: on a forest kept whole, the family's
 *        own children, once; on a binarized one, the first child followed by
 *        each run of every intermediate node after it, in the order of their
 *        families. A family of an intermediate node gives the runs of the
 *        symbols after its dot.
 *
 * @param[in]     _forest  the forest.
 * @param[in]     _family  the family.
 * @param[in,out] _arena   scratch for the run and the walk.
 * @param[in]     _visit   the visitor.
 * @param[in]     _ctx     its context.
 * @return 0 when every run was given; the visitor's value where it stopped
 *         the walk; -1 on a bad argument or when the arena refused.
 *
 * @note An ambiguous family stands for as many runs as the product of its
 *       intermediate nodes' choices: the walk is not cubic. Evaluation reads
 *       the binary families as they are and stays cubic.
 */
int
d_parsegen_forest_runs(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family,
    struct dj_arena*                 _arena,
    dj_parsegen_run_fn               _visit,
    void*                            _ctx
);

/**
 * @brief An edge back from a node of a failed parse's stacks: the node it
 *        leads to, and what it is labelled with.
 *
 * @param[in]  _forest  the forest.
 * @param[in]  _node    the stack node, an index into `stacks.nodes`.
 * @param[in]  _index   which of its edges.
 * @param[out] _label   receives the forest node the edge is labelled with;
 *                      may be NULL.
 * @return The stack node it leads to, or D_PARSEGEN_LR_NONE when there is no
 *         such edge.
 */
uint32_t
d_parsegen_forest_stack_edge(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node,
    uint32_t                         _index,
    uint32_t*                        _label
);

/**
 * @brief Whether the forest has infinitely many parses: a derivation from the
 *        top reaches a node again.
 *
 * @param[in] _forest  the forest; may be NULL.
 * @return 1 if it does; 0 otherwise.
 */
int
d_parsegen_forest_cyclic(
    const struct dj_parsegen_forest* _forest
);

// 4.3    Evaluation
//------------------------------------------------------------------------------
/**
 * @brief The Boolean semiring: whether the input parsed.
 *
 * @param[in] _forest  the forest; may be NULL.
 * @return 1 if it parsed; 0 otherwise.
 */
int
d_parsegen_forest_recognized(
    const struct dj_parsegen_forest* _forest
);

/**
 * @brief The counting semiring: how many parses the forest holds, so that
 *        ambiguity is a number.
 *
 * @param[in]     _forest    the forest.
 * @param[in,out] _arena     scratch.
 * @param[out]    _count     receives the count; UINT64_MAX when it is that or
 *                           more, or infinite.
 * @param[out]    _infinite  receives 1 when there are infinitely many; may be
 *                           NULL.
 * @return 0 on success; -1 on a bad argument or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_forest_count(
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena,
    uint64_t*                        _count,
    int*                             _infinite
);

/**
 * @brief A caller's semiring over the forest: a leaf's weight, a family's
 *        weight times its children's values, and a node's value the sum over
 *        its families.
 *
 * The forest must be acyclic.
 *
 * @param[in]     _forest    the forest; it must have parsed.
 * @param[in]     _semiring  the semiring.
 * @param[in,out] _arena     scratch, a value per node.
 * @param[out]    _out       receives the top's value, `size` bytes.
 * @return 0 on success; -1 on a bad argument, a cyclic forest, or when the
 *         arena refused.
 */
D_NODISCARD
int
d_parsegen_forest_evaluate(
    const struct dj_parsegen_forest*   _forest,
    const struct dj_parsegen_semiring* _semiring,
    struct dj_arena*                   _arena,
    void*                              _out
);

/**
 * @brief Sets up lazy k-best over a forest that parsed and is acyclic, finding
 *        each node's best derivation, children first.
 *
 * @param[in,out] _kbest   the state.
 * @param[in]     _forest  the forest; it must outlive the state.
 * @param[in,out] _arena   where the state lives, and grows as ranks are asked
 *                         for.
 * @return 0 on success; -1 on a bad argument, a forest that did not parse or is
 *         cyclic, or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_kbest_init(
    struct dj_parsegen_kbest*        _kbest,
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena
);

/**
 * @brief A node's derivation of a rank: the best is rank 0.
 *
 * Finds derivations up to it, and no further.
 *
 * @param[in,out] _kbest  the state.
 * @param[in]     _node   the node; one the top reaches.
 * @param[in]     _rank   the rank.
 * @param[out]    _cost   receives the derivation's cost; may be NULL.
 * @return 1 if the node has a derivation of that rank; 0 if it has fewer; -1 on
 *         a bad argument or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_kbest_get(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank,
    uint64_t*                 _cost
);

/**
 * @brief The family of a node's derivation of a rank, found already.
 *
 * @param[in,out] _kbest  the state.
 * @param[in]     _node   the node.
 * @param[in]     _rank   the rank.
 * @return The family, or D_PARSEGEN_LR_NONE for a leaf or a rank not found.
 */
uint32_t
d_parsegen_kbest_family(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank
);

/**
 * @brief The rank of a child in a node's derivation of a rank, found already:
 *        with d_parsegen_forest_child for the child itself, it walks the
 *        derivation.
 *
 * @param[in,out] _kbest  the state.
 * @param[in]     _node   the node.
 * @param[in]     _rank   the rank.
 * @param[in]     _index  which child.
 * @return The child's rank, or D_PARSEGEN_LR_NONE when there is no such child.
 */
uint32_t
d_parsegen_kbest_child(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank,
    uint32_t                  _index
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_GLR_H
