/*******************************************************************************
* djinterp [parsegen]                                                  grammar.h
*
* The notation-neutral grammar: what every frontend produces and every family
* consumes.
*   This is the interchange format, so the cost of getting it wrong is paid by
* everything on both sides of it. Four decisions carry that weight.
*
*   IT IS A TREE, NOT TWO LISTS. A rule whose body is a list of alternatives
* each of which is a list of terms cannot express `a (b | c)* d`, and both EBNF
* and ABNF have grouping. So a rule body is an expression, and an expression
* has children.
*
*   IT IS AN ARENA, NOT A POINTER GRAPH. Nodes live in one flat array and refer
* to each other by index, exactly as instructions refer to pool entries. That
* is what keeps a grammar copyable, hashable as a cache key, serialisable, and
* handed to C without a fix-up - the same properties the instruction stream
* has, for the same reasons.
*
*   ORDERED AND UNORDERED CHOICE ARE DIFFERENT NODE KINDS. Not one kind with a
* flag, and emphatically not one kind with a default. PEG's `/` commits to the
* first alternative that matches and BNF's `|` does not, so collapsing them
* would silently change which language a grammar denotes - and the damage
* would surface as a wrong parse rather than as an error. Having no neutral
* `choice` node means a frontend cannot build one without saying which it meant.
*
*   REPETITION CARRIES BOUNDS. `{min, max}`, not a star flag. `?` is {0,1}, `*`
* is {0, unbounded}, `+` is {1, unbounded}, and ABNF's `3*5x` is {3,5} - one
* representation for all of them, so adding ABNF costs a frontend and no change
* here or below.
*
*   FEATURES ACCUMULATE AS YOU BUILD. Every construction updates the grammar's
* capability set from the kind descriptor table, so a frontend cannot forget to
* declare what it emitted. A grammar that contains an unordered choice reports
* UNORDERED_CHOICE whether or not its frontend meant to.
*   The exception, deliberately: LEFT_RECURSION is a derived property, not a
* syntactic one, and is set by analysis rather than by building.
*
*   TERMINALS ARE BYTES OR TOKENS, NEVER BOTH. A byte grammar writes CLASS,
* LITERAL and ANY; a token grammar writes TOKEN, whose operand is an id in the
* grammar's terminal table, declared with a name. Verification refuses a
* grammar that mixes the two, since no one alphabet would run it.
*
*   A HANDLE IS A POD, NOT CODE. An alternative may carry a uint32_t index into
* its frontend's side table. Lowering carries it onto every production
* made from the alternative, so a frontend's constructs - lists, costs,
* constraints - need no node kind of their own: they lower to REPEAT and
* SEQUENCE, and the rest rides on the handle.
*
*   A GRAMMAR MAY COME FROM SEVERAL SOURCES. Every node and rule records
* the source it was built from; a rule marked open may be extended by another
* source, a sealed one by none, and an unmarked one only by its own. The
* identity is defined over what the grammar means, so the order the
* sources were read in changes neither it nor anything built from it.
*
*   PROVISIONAL. What this header gained in 0.9 is provisional through
* it and may change before 1.0: token terminals and handles, sources, their
* priorities and the open and sealed marks on rules, the expected-conflict
* declarations, bound tables, and d_parsegen_expr_hash. The rest is held as
* before.
*
*   Requires: parsegen/c/feature.h, parse/c/charset.h, parse/c/pool.h,
*             parse/c/diagnostic.h.
*
* HOW TO USE
* ----------
*   Initialise a grammar empty (d_parsegen_grammar_init) or over storage it owns
* (d_parsegen_grammar_init_heap), build expressions with d_parsegen_empty
* through d_parsegen_action, and declare rules with d_parsegen_rule_add, or with
* d_parsegen_rule_define and d_parsegen_rule_extend under a source from
* d_parsegen_grammar_source. Then d_parsegen_grammar_resolve binds the
* references and d_parsegen_grammar_verify checks the whole;
* d_parsegen_grammar_hash and d_parsegen_grammar_render give its identity and
* its text. Release a heap grammar with d_parsegen_grammar_release.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What a grammar holds is
* what was built into it.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSEGEN_GRAMMAR_HEAP, with parse's pool heap, compiles the heap
* grammar, sized from D_PARSEGEN_GRAMMAR_DEFAULT_NODES and
* D_PARSEGEN_GRAMMAR_DEFAULT_RULES (cfg_parsegen.h). D_PARSEGEN_MAX_DEPTH bounds
* how deeply expressions nest. The header declares only where the build has a
* 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/grammar.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE EXPRESSION
    --------------
    1.  Constants
         1.  D_PARSEGEN_NO_NODE
         2.  D_PARSEGEN_UNBOUNDED
         3.  D_PARSEGEN_NO_HANDLE
         4.  D_PARSEGEN_MAX_DEPTH
    2.  Node kinds
         1.  dj_parsegen_node_kind
    3.  The node
         1.  dj_parsegen_node
    4.  Kind descriptors
         1.  dj_parsegen_arity
         2.  dj_parsegen_node_info
2.  THE GRAMMAR
    -----------
    1.  The rule
         1.  dj_parsegen_rule
         2.  Rule flags
              1.  D_PARSEGEN_RULE_EXPORTED
              2.  D_PARSEGEN_RULE_INLINE
              3.  D_PARSEGEN_RULE_OPEN
              4.  D_PARSEGEN_RULE_SEALED
              5.  D_PARSEGEN_RULE_GENERATED
              6.  D_PARSEGEN_RULE_PENDING
              7.  D_PARSEGEN_RULE_CAPTURE
    2.  Sources and declarations
         1.  dj_parsegen_source
         2.  dj_parsegen_expect
    3.  The container
         1.  dj_parsegen_grammar
         2.  Grammar flags
              1.  D_PARSEGEN_GRAMMAR_OWNS_NODES
              2.  D_PARSEGEN_GRAMMAR_OWNS_RULES
              3.  D_PARSEGEN_GRAMMAR_RESOLVED
              4.  D_PARSEGEN_GRAMMAR_VERIFIED
              5.  D_PARSEGEN_GRAMMAR_OWNS_TABLES
              6.  D_PARSEGEN_GRAMMAR_LOWERED
    4.  Diagnostic codes
         1.  dj_parsegen_grammar_diag
3.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Expression construction
    3.  Rule construction
    4.  Access
    5.  Resolution and verification
    6.  Identity
    7.  Rendering
    8.  Tokens and handles
    9.  Composition
*/

#ifndef DJINTERP_C_PARSEGEN_GRAMMAR_H
#define DJINTERP_C_PARSEGEN_GRAMMAR_H 1

// std
#include <stddef.h>                    // size_t, NULL
// djinterp
#include "../../parse/c/charset.h"     // dj_parse_charset, the class terminal
#include "../../parse/c/diagnostic.h"  // the channel resolution and verification report through
#include "../../parse/c/pool.h"        // dj_parse_pool, names and literals
#include "./feature.h"                 // dj_parsegen_features,
                                       // and the subsystem umbrella
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, int32_t,
                                                   // uint32_t, uint8_t, ...


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE EXPRESSION
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSEGEN_NO_NODE
//   constant: the node index meaning "none" - an absent child, an absent
// sibling, an unresolved reference, or a construction that failed.
#define D_PARSEGEN_NO_NODE          (-1)

// 1.1.2
// D_PARSEGEN_UNBOUNDED
//   constant: the repetition maximum meaning "no limit". `*` is {0, this} and
// `+` is {1, this}, so the three classic forms and an explicit range are one
// representation rather than four.
#define D_PARSEGEN_UNBOUNDED        0xFFFFFFFFu

// 1.1.3
// D_PARSEGEN_NO_HANDLE
//   constant: the handle meaning "none" - what a production lowering made for
// itself carries, and what a handle node's operand reads as when its
// alternative has none.
#define D_PARSEGEN_NO_HANDLE        0xFFFFFFFFu

// 1.1.4
// D_PARSEGEN_MAX_DEPTH
//   constant: how deeply expressions may nest. Hashing and lowering walk a
// grammar recursively, and a grammar may come from outside the program,
// so the depth is bounded here and verification refuses anything
// deeper rather than letting a walker exhaust the stack.
#ifndef D_PARSEGEN_MAX_DEPTH
#   define D_PARSEGEN_MAX_DEPTH     256u
#endif  // D_PARSEGEN_MAX_DEPTH

// 1.2    Node kinds
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_node_kind
//   enum: what an expression node is. Kinds that differ in MEANING are
// separate kinds rather than one kind with a modifier flag - see the banner
// on ordered versus unordered choice, which is the case that matters.
enum dj_parsegen_node_kind
{
    D_PARSEGEN_NODE_EMPTY            = 0,
    D_PARSEGEN_NODE_ANY              = 1,
    D_PARSEGEN_NODE_CLASS            = 2,
    D_PARSEGEN_NODE_LITERAL          = 3,
    D_PARSEGEN_NODE_REF              = 4,
    D_PARSEGEN_NODE_SEQUENCE         = 5,
    D_PARSEGEN_NODE_ORDERED_CHOICE   = 6,
    D_PARSEGEN_NODE_UNORDERED_CHOICE = 7,
    D_PARSEGEN_NODE_REPEAT           = 8,
    D_PARSEGEN_NODE_CAPTURE          = 9,
    D_PARSEGEN_NODE_AND_PREDICATE    = 10,
    D_PARSEGEN_NODE_NOT_PREDICATE    = 11,
    D_PARSEGEN_NODE_ACTION           = 12,
    D_PARSEGEN_NODE_TOKEN            = 13,
    D_PARSEGEN_NODE_HANDLE           = 14,
    D_PARSEGEN_NODE_KIND_COUNT       = 15,
    D_PARSEGEN_NODE_KIND_USER        = 64
};

// 1.3    The node
//------------------------------------------------------------------------------
// 1.3.1
// dj_parsegen_node
//   struct: one expression node. Children hang off `child` and chain through
// `next`, so a sequence or a choice of any width costs one index per member and
// a builder can nest without knowing a width in advance.
//   `a` and `b` mean what the node's kind descriptor says they mean: a pool
// index for a class, literal, or reference; the bounds for a repetition; the
// tag for a capture; the terminal id for a token; the handle for a handle,
// whose `b` is the node a lowering made it from. `offset` and `length` say
// where in the source text the expression came from, and `source` which text
// that was, so a diagnostic can point at it - byte positions only, with
// line and column derived when something is actually rendered.
struct dj_parsegen_node
{
    uint16_t kind;
    uint16_t flags;
    int32_t  child;
    int32_t  next;
    int32_t  a;
    int32_t  b;
    uint32_t offset;
    uint32_t length;
    uint32_t source;
};

// 1.4    Kind descriptors
//------------------------------------------------------------------------------
// 1.4.1
// dj_parsegen_arity
//   enum: how many children a kind takes, which is what verification checks
// and what rendering needs to know before it walks.
enum dj_parsegen_arity
{
    D_PARSEGEN_ARITY_NONE = 0,
    D_PARSEGEN_ARITY_ONE  = 1,
    D_PARSEGEN_ARITY_MANY = 2
};

// 1.4.2
// dj_parsegen_node_info
//   struct: everything this level knows about a node kind - its name, its
// arity, what its operands mean, how tightly it binds when rendered, and which
// capabilities using it implies.
//   One table drives feature accumulation, verification, and rendering. Adding
// a node kind is adding a row, which is the same bargain the operator registry
// makes one level down.
struct dj_parsegen_node_info
{
    const char*          name;
    uint8_t              arity;
    uint8_t              precedence;
    uint8_t              reserved[2];
    dj_parsegen_features implies;
};


//==============================================================================
// 2.  THE GRAMMAR
//==============================================================================

// 2.1    The rule
//------------------------------------------------------------------------------
// 2.1.1
// dj_parsegen_rule
//   struct: one named production. The body is a node index rather than a list
// of alternatives, because a body is an expression and a choice is one shape an
// expression can take. `source` is the source that defined it.
struct dj_parsegen_rule
{
    uint32_t name;
    int32_t  body;
    uint16_t flags;
    uint16_t source;
    uint32_t offset;
    uint32_t length;
};

// 2.1.2
// Rule flags

// 2.1.2.1
// D_PARSEGEN_RULE_EXPORTED
//   constant: this rule is part of the grammar's public surface and must
// survive a pass that would otherwise inline or drop it.
#define D_PARSEGEN_RULE_EXPORTED    0x0001u

// 2.1.2.2
// D_PARSEGEN_RULE_INLINE
//   constant: a hint that this rule exists for readability and may be expanded
// at its use sites. A hint, never an obligation.
#define D_PARSEGEN_RULE_INLINE      0x0002u

// 2.1.2.3
// D_PARSEGEN_RULE_OPEN
//   constant: another source may add alternatives to this rule.
#define D_PARSEGEN_RULE_OPEN        0x0004u

// 2.1.2.4
// D_PARSEGEN_RULE_SEALED
//   constant: no source may add alternatives to this rule, its own included.
// Neither bit: only the source that defined it may.
#define D_PARSEGEN_RULE_SEALED      0x0008u

// 2.1.2.5
// D_PARSEGEN_RULE_GENERATED
//   constant: a pass made this rule for itself - a lowering's helper - so it
// has no counterpart in any source.
#define D_PARSEGEN_RULE_GENERATED   0x0010u

// 2.1.2.6
// D_PARSEGEN_RULE_PENDING
//   constant: alternatives were added to this rule before any source defined
// it. A composed grammar with a pending rule left is refused.
#define D_PARSEGEN_RULE_PENDING     0x0020u

// 2.1.2.7
// D_PARSEGEN_RULE_CAPTURE
//   constant: a lowering made this rule for a capture; the capture's tag and
// name ride on the rule's one production's handle node.
#define D_PARSEGEN_RULE_CAPTURE     0x0040u

// 2.2    Sources and declarations
//------------------------------------------------------------------------------
// 2.2.1
// dj_parsegen_source
//   struct: one source a grammar was built from - a file, a pack - by name,
// with the priority that breaks a tie between readings of equal cost.
// Source 0 is the unnamed default every grammar starts in.
struct dj_parsegen_source
{
    uint32_t name;
    int32_t  priority;
};

// 2.2.2
// dj_parsegen_expect
//   struct: one conflict a source declares it expects. It is named by its
// productions and its lookahead terminal - pool indices of their canonical
// text, `lhs = rhs...` or `@handle` - never by a state number, so the
// declaration survives edits and travels with its source. `second` is
// D_PARSE_POOL_NONE for a shift-reduce conflict.
struct dj_parsegen_expect
{
    uint32_t first;
    uint32_t second;
    uint32_t terminal;
    uint32_t source;
};

// 2.3    The container
//------------------------------------------------------------------------------
// 2.3.1
// dj_parsegen_grammar
//   struct: the nodes, the rules, the pool their names and terminals live in,
// and the capability set the whole thing uses.
//   `origin` is the byte range the CURRENT construction is attributed to. A
// frontend sets it once per token and every node built afterwards inherits it,
// which is the shape a frontend already has - rather than threading a span
// through every construction call. `source` is the same cursor for the
// source.
//   The side tables - terminals, sources, declared conflicts - grow on the
// heap from empty where the build has one, whoever owns the arena, and are
// bound by d_parsegen_grammar_bind_tables where it does not. `bytemap` is the
// pool index of the byte-to-terminal map a lowered byte grammar carries, or
// D_PARSE_POOL_NONE.
struct dj_parsegen_grammar
{
    struct dj_parsegen_node*   nodes;
    uint32_t                   node_count;
    uint32_t                   node_capacity;
    struct dj_parsegen_rule*   rules;
    uint32_t                   rule_count;
    uint32_t                   rule_capacity;
    struct dj_parse_pool       pool;
    dj_parsegen_features       features;
    uint32_t                   start;
    uint32_t                   notation;
    uint32_t                   origin_offset;
    uint32_t                   origin_length;
    uint8_t                    flags;
    uint8_t                    reserved[3];
    uint32_t*                  terminals;
    uint32_t                   terminal_count;
    uint32_t                   terminal_capacity;
    struct dj_parsegen_source* sources;
    uint32_t                   source_count;
    uint32_t                   source_capacity;
    uint32_t                   source;
    struct dj_parsegen_expect* expects;
    uint32_t                   expect_count;
    uint32_t                   expect_capacity;
    uint32_t                   bytemap;
};

// 2.3.2
// Grammar flags

// 2.3.2.1
// D_PARSEGEN_GRAMMAR_OWNS_NODES
//   constant: the node array was allocated by the grammar.
#define D_PARSEGEN_GRAMMAR_OWNS_NODES   0x01u

// 2.3.2.2
// D_PARSEGEN_GRAMMAR_OWNS_RULES
//   constant: the rule array was allocated by the grammar.
#define D_PARSEGEN_GRAMMAR_OWNS_RULES   0x02u

// 2.3.2.3
// D_PARSEGEN_GRAMMAR_RESOLVED
//   constant: every reference has been bound to a rule since the last edit.
// Cleared by any construction.
#define D_PARSEGEN_GRAMMAR_RESOLVED     0x04u

// 2.3.2.4
// D_PARSEGEN_GRAMMAR_VERIFIED
//   constant: structure has been checked since the last edit.
#define D_PARSEGEN_GRAMMAR_VERIFIED     0x08u

// 2.3.2.5
// D_PARSEGEN_GRAMMAR_OWNS_TABLES
//   constant: the side tables were allocated by the grammar.
#define D_PARSEGEN_GRAMMAR_OWNS_TABLES  0x10u

// 2.3.2.6
// D_PARSEGEN_GRAMMAR_LOWERED
//   constant: the grammar is in BNF normal form, as the lowering pass leaves
// it. Cleared by any construction.
#define D_PARSEGEN_GRAMMAR_LOWERED      0x20u

// 2.4    Diagnostic codes
//------------------------------------------------------------------------------
// 2.4.1
// dj_parsegen_grammar_diag
//   enum: the conditions resolution and verification report, under
// D_PARSEGEN_DIAG_DOMAIN_GRAMMAR. A code is meaningful only alongside its
// domain, and together they are the stable identity of a diagnostic: tests and
// tools match on the pair, and the message text may be reworded freely.
// Append-only - a code once published is never renumbered.
enum dj_parsegen_grammar_diag
{
    D_PARSEGEN_DIAG_GRAMMAR_UNRESOLVED_REF = 0,
    D_PARSEGEN_DIAG_GRAMMAR_BAD_START      = 1,
    D_PARSEGEN_DIAG_GRAMMAR_UNKNOWN_KIND   = 2,
    D_PARSEGEN_DIAG_GRAMMAR_BAD_CHILD      = 3,
    D_PARSEGEN_DIAG_GRAMMAR_SIBLING_CYCLE  = 4,
    D_PARSEGEN_DIAG_GRAMMAR_BAD_ARITY      = 5,
    D_PARSEGEN_DIAG_GRAMMAR_NO_BODY        = 6,
    D_PARSEGEN_DIAG_GRAMMAR_BAD_TERMINAL   = 7,
    D_PARSEGEN_DIAG_GRAMMAR_MIXED_TERMINALS = 8,
    D_PARSEGEN_DIAG_GRAMMAR_TOO_DEEP       = 9,
    D_PARSEGEN_DIAG_GRAMMAR_REDEFINED      = 10,
    D_PARSEGEN_DIAG_GRAMMAR_NOT_OPEN       = 11,
    D_PARSEGEN_DIAG_GRAMMAR_SEALED         = 12,
    D_PARSEGEN_DIAG_GRAMMAR_UNDEFINED      = 13,
    D_PARSEGEN_DIAG_GRAMMAR_OPEN_AND_SEALED = 14,
    D_PARSEGEN_DIAG_GRAMMAR_NO_STORAGE     = 15
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 3.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises an empty grammar owning nothing.
 *
 * @param[out] _grammar  the grammar to initialise; ignored if NULL.
 */
void
d_parsegen_grammar_init(
    struct dj_parsegen_grammar* _grammar
);
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
/**
 * @brief Initialises a grammar over storage it allocates and owns - nodes,
 *        rules, and the pool their names and terminals live in - all of which
 *        grow on demand.
 *
 * @param[out] _grammar  the grammar to initialise; ignored if NULL.
 * @param[in]  _nodes    expression nodes to reserve; 0 selects a default.
 * @param[in]  _rules    rules to reserve; 0 selects a default.
 * @return 0 on success; -1 if _grammar is NULL or an allocation was refused.
 */
D_NODISCARD
int
d_parsegen_grammar_init_heap(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _nodes,
    uint32_t                    _rules
);
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
/**
 * @brief Empties a grammar for reuse, keeping its storage.
 *
 * @param[in,out] _grammar  the grammar to empty; ignored if NULL.
 */
void
d_parsegen_grammar_reset(
    struct dj_parsegen_grammar* _grammar
);

/**
 * @brief Releases any storage the grammar owns, its pool included, and leaves
 *        it empty.
 *
 * @param[in,out] _grammar  the grammar to release; ignored if NULL.
 */
void
d_parsegen_grammar_release(
    struct dj_parsegen_grammar* _grammar
);

/**
 * @brief Sets the source range every node built afterwards is attributed to.
 *
 * @note A cursor rather than a parameter on every builder, because a frontend
 *       already holds a current token position and threading a span through
 *       every construction call would be noise at each of them.
 *
 * @param[in,out] _grammar  the grammar to configure; ignored if NULL.
 * @param[in]     _offset   byte offset in the grammar's source text.
 * @param[in]     _length   byte length of the range.
 */
void
d_parsegen_grammar_at(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _offset,
    uint32_t                    _length
);

/**
 * @brief Records which notation this grammar was read from.
 *
 * @note Informational: it names the frontend for a diagnostic, and does not
 *       change how anything reads the grammar. What a family needs to know is
 *       in `features`.
 *
 * @param[in,out] _grammar  the grammar to label; ignored if NULL.
 * @param[in]     _name     the notation's name; may be NULL to clear.
 */
void
d_parsegen_grammar_notation(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
);

// 3.2    Expression construction
//------------------------------------------------------------------------------
//   every builder returns a node index, or D_PARSEGEN_NO_NODE on failure, and
// accumulates the capabilities its kind implies. Note that there is no neutral
// `choice`: a frontend must say which it means, which is the one place this
// level refuses to be convenient.
/**
 * @brief The expression matching nothing at all.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_empty(
    struct dj_parsegen_grammar* _grammar
);

/**
 * @brief The expression matching any one symbol.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_any(
    struct dj_parsegen_grammar* _grammar
);

/**
 * @brief The expression matching one symbol from a set.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _set      the set of acceptable symbols; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_class(
    struct dj_parsegen_grammar*    _grammar,
    const struct dj_parse_charset* _set
);

/**
 * @brief The expression matching an exact sequence of symbols.
 *
 * @note A literal of more than one symbol sets LITERAL_STRING, since a family
 *       that only handles single symbols can express one and not the other -
 *       which is a distinction a capability query has to be able to make.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _text     the text to match; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_literal(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _text
);

/**
 * @brief A reference to a rule by name.
 *
 * @note The second operand holds the rule this resolves to, or
 *       D_PARSEGEN_NO_NODE until d_parsegen_grammar_resolve fills it. Keeping
 *       the name and the binding in one node means a grammar can be built in
 *       any order and bound afterwards.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _name     the rule's name; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_ref(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
);

/**
 * @brief The expression matching each of its children in order.
 *
 * @param[in,out] _grammar   the grammar to build into; may be NULL.
 * @param[in]     _children  the child indices, in order.
 * @param[in]     _count     how many; 1 returns that child unwrapped.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_sequence(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
);

/**
 * @brief The expression matching the FIRST of its children that matches,
 *        committing to it.
 *
 * @note PEG's `/`. Once an alternative matches, the ones after it are never
 *       tried, even if the overall parse later fails - which is what makes a
 *       PEG unambiguous, and what makes this a different operator from the one
 *       below.
 *
 * @param[in,out] _grammar   the grammar to build into; may be NULL.
 * @param[in]     _children  the alternatives, in priority order.
 * @param[in]     _count     how many; 1 returns that child unwrapped.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_ordered(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
);

/**
 * @brief The expression matching ANY of its children, with no priority between
 *        them.
 *
 * @note BNF's `|`. The alternatives are a set, so a grammar using this may be
 *       ambiguous and the order it was written in carries no meaning. A pass
 *       may lower this to an ordered choice only where the alternatives' first
 *       sets are disjoint, which is a proof obligation and not a default.
 *
 * @param[in,out] _grammar   the grammar to build into; may be NULL.
 * @param[in]     _children  the alternatives, in no meaningful order.
 * @param[in]     _count     how many; 1 returns that child unwrapped.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_unordered(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
);

/**
 * @brief The expression matching its child between a minimum and a maximum
 *        number of times.
 *
 * @note The three classic forms are bounds rather than kinds: `?` is {0,1}, `*`
 *       is {0, unbounded}, `+` is {1, unbounded}. Anything else but {1,1},
 *       which is the child once, sets BOUNDED_REPEAT, since a family that can
 *       only loop needs to know it has been handed a count.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _child    the expression to repeat.
 * @param[in]     _minimum  the fewest acceptable repetitions.
 * @param[in]     _maximum  the most, or D_PARSEGEN_UNBOUNDED.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure, including when
 *         the bounds are reversed.
 */
int32_t
d_parsegen_repeat(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    uint32_t                    _minimum,
    uint32_t                    _maximum
);

/**
 * @brief Tags a subexpression so what it matched can be recovered.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _child    the expression to tag.
 * @param[in]     _tag      a numeric tag the family will carry through to a
 *                          capture record.
 * @param[in]     _name     an optional readable name; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_capture(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    int32_t                     _tag,
    const char*                 _name
);

/**
 * @brief Asserts that its child does or does not match here, consuming nothing
 *        either way.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _child    the expression to test.
 * @param[in]     _negated  non-zero for `!`, zero for `&`.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_predicate(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    int                         _negated
);

/**
 * @brief Attaches host-language code to a subexpression.
 *
 * @note The code is stored verbatim and never interpreted here. What language
 *       it is in, and whether any backend can emit it, is the backend's
 *       business - this level only records that the grammar has one, so a
 *       capability query can answer.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _child    the expression the action belongs to.
 * @param[in]     _code     the host code; may be NULL.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_action(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    const char*                 _code
);

// 3.3    Rule construction
//------------------------------------------------------------------------------
/**
 * @brief Declares a named production.
 *
 * @note The first rule added is the start symbol unless the grammar says
 *       otherwise, which is the convention every notation here shares.
 *
 * @param[in,out] _grammar  the grammar to add to; may be NULL.
 * @param[in]     _name     the rule's name; may be NULL, which is rejected.
 * @param[in]     _body     the rule's expression.
 * @param[in]     _flags    D_PARSEGEN_RULE_* bits.
 * @return 0 on success; -1 on an invalid argument, a duplicate name, or when
 *         the rule array could not grow.
 */
D_NODISCARD
int
d_parsegen_rule_add(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _body,
    uint16_t                    _flags
);

/**
 * @brief The index of a rule by name.
 *
 * @param[in] _grammar  the grammar to search; may be NULL.
 * @param[in] _name     the name to match exactly; may be NULL.
 * @return The rule's index, or -1 when there is no such rule.
 */
int32_t
d_parsegen_rule_index(
    const struct dj_parsegen_grammar* _grammar,
    const char*                       _name
);

// 3.4    Access
//------------------------------------------------------------------------------
/**
 * @brief Everything this level knows about a node kind.
 *
 * @param[in] _kind  a dj_parsegen_node_kind value.
 * @return A pointer to the descriptor, or NULL for a kind this level does not
 *         name - including the range reserved for out-of-tree kinds.
 */
const struct dj_parsegen_node_info*
d_parsegen_kind_info(
    int _kind
);

/**
 * @brief The node at an index.
 *
 * @param[in] _grammar  the grammar to read; may be NULL.
 * @param[in] _index    the node index a builder returned.
 * @return A pointer to the node, or NULL when the index names none.
 */
D_INLINE
const struct dj_parsegen_node*
d_parsegen_node_at(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _index
)
{
    // reject a missing grammar, absent storage, and an index outside the arena
    if ( (!_grammar)                                 ||
         (!_grammar->nodes)                          ||
         (_index < 0)                                ||
         ((uint32_t)_index >= _grammar->node_count)  )
    {
        return NULL;
    }

    return &_grammar->nodes[_index];
}

/**
 * @brief The rule at an index.
 *
 * @param[in] _grammar  the grammar to read; may be NULL.
 * @param[in] _index    the rule index, in declaration order.
 * @return A pointer to the rule, or NULL when the index names none.
 */
D_INLINE
const struct dj_parsegen_rule*
d_parsegen_rule_at(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _index
)
{
    // an index past the rules names no rule
    if ( (!_grammar)                       ||
         (!_grammar->rules)                ||
         (_index >= _grammar->rule_count)  )
    {
        return NULL;
    }

    return &_grammar->rules[_index];
}

/**
 * @brief The name of a rule.
 *
 * @param[in] _grammar  the grammar to read; may be NULL.
 * @param[in] _index    the rule index.
 * @return The name, or "" when the index names no rule. Never NULL.
 */
D_INLINE
const char*
d_parsegen_rule_name(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _index
)
{
    const struct dj_parsegen_rule* const rule = d_parsegen_rule_at(_grammar,
                                                                   _index);

    if (!rule)
    {
        return "";
    }

    return d_parse_pool_string(&_grammar->pool,
                               rule->name);
}

// 3.5    Resolution and verification
//------------------------------------------------------------------------------
//   resolve binds every reference to the rule it names; verify checks that the
// arena is well formed. Both report every problem they find rather than the
// first, because a frontend bug usually shows up more than once.
//   Neither computes LEFT_RECURSION: that is structural rather than syntactic,
// needs nullability to get right for the indirect case, and belongs to
// analysis.
/**
 * @brief Binds every reference to the rule it names.
 *
 * @note Name binding only. LEFT_RECURSION is not computed here: the indirect
 *       case needs nullability to get right, so it belongs to analysis, and a
 *       grammar's capability set is therefore complete only after that runs.
 *
 * @param[in,out] _grammar  the grammar to resolve; may be NULL.
 * @param[in,out] _diag     the sink to report unknown references through; may
 *                          be NULL.
 * @post   on success every reference node's second operand names a rule, and
 *         D_PARSEGEN_GRAMMAR_RESOLVED is set.
 * @return 0 if every reference bound; -1 otherwise, with every unbound
 *         reference reported rather than only the first.
 */
D_NODISCARD
int
d_parsegen_grammar_resolve(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
);

/**
 * @brief Checks that the arena is well formed.
 *
 * @note Structure only: that every kind is known, every child and sibling index
 *       is in range, arity matches the kind's descriptor, every rule has a
 *       body, the start rule exists, every token names a declared terminal, the
 *       grammar does not write both bytes and tokens, and no body nests deeper
 *       than D_PARSEGEN_MAX_DEPTH. What the grammar MEANS is analysis's
 *       business.
 *
 * @param[in,out] _grammar  the grammar to verify; may be NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 if the grammar is well formed; -1 otherwise, with every problem
 *         reported.
 */
D_NODISCARD
int
d_parsegen_grammar_verify(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
);

// 3.6    Identity
//------------------------------------------------------------------------------
/**
 * @brief The grammar's identity: a 64-bit digest of what it means.
 *
 * @note The algorithm and byte order are this file's banner. Two grammars that
 *       mean the same thing digest the same however their classes were spelled,
 *       wherever their text sat, and in whatever order their sources were read
 *       - which is what makes it a key a table cache can trust, and a stamp a
 *       pack can carry.
 *
 * @param[in] _grammar  the grammar; may be NULL.
 * @return The digest.
 */
uint64_t
d_parsegen_grammar_hash(
    const struct dj_parsegen_grammar* _grammar
);

// 3.7    Rendering
//------------------------------------------------------------------------------
//   canonical notation: `/` for ordered choice and `|` for unordered, so the
// distinction the model refuses to blur is visible in the text too. Renders
// what the grammar MEANS, not the spelling it arrived in, so a round trip
// through any frontend produces the same output.
/**
 * @brief Writes one expression in the canonical notation.
 *
 * @param[in]  _grammar  the grammar holding the node; may be NULL.
 * @param[in]  _node     the node to render.
 * @param[out] _out      the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size     the size of _out in bytes, including the terminator.
 * @return The number of characters the full rendering would occupy, excluding
 *         the terminator.
 */
size_t
d_parsegen_expr_render(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node,
    char*                             _out,
    size_t                            _size
);

/**
 * @brief Writes a whole grammar in the canonical notation, one rule per line.
 *
 * @note What the grammar MEANS rather than the spelling it arrived in, so a
 *       round trip through any frontend produces the same text - which makes
 *       this the natural oracle for a frontend test as well as the readable
 *       form of a grammar that was built in code.
 *
 * @param[in]  _grammar  the grammar to render; may be NULL.
 * @param[out] _out      the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size     the size of _out in bytes, including the terminator.
 * @return The number of characters the full rendering would occupy, excluding
 *         the terminator.
 */
size_t
d_parsegen_grammar_render(
    const struct dj_parsegen_grammar* _grammar,
    char*                             _out,
    size_t                            _size
);

// 3.8    Tokens and handles
//------------------------------------------------------------------------------
//   A terminal is declared once, by name, and its id is its index in the
// table; declaring a name again returns the id it already has. A frontend
// that maps a literal word to a terminal declares the word itself, so the
// table keeps the word as the terminal's name.
/**
 * @brief Gives a grammar caller storage for its side tables, emptying them.
 *
 * @note For a build with no heap; a table given as NULL then holds nothing.
 *       Tables bound here are never grown and never freed.
 *
 * @param[in,out] _grammar            the grammar; ignored if NULL.
 * @param[in,out] _terminals          storage for terminal names; may be NULL.
 * @param[in]     _terminal_capacity  how many it holds.
 * @param[in,out] _sources            storage for sources; may be NULL.
 * @param[in]     _source_capacity    how many it holds.
 * @param[in,out] _expects            storage for declared conflicts; may be
 *                                    NULL.
 * @param[in]     _expect_capacity    how many it holds.
 */
void
d_parsegen_grammar_bind_tables(
    struct dj_parsegen_grammar* _grammar,
    uint32_t*                   _terminals,
    uint32_t                    _terminal_capacity,
    struct dj_parsegen_source*  _sources,
    uint32_t                    _source_capacity,
    struct dj_parsegen_expect*  _expects,
    uint32_t                    _expect_capacity
);

/**
 * @brief Declares a terminal by name, or finds the one already declared with
 *        it.
 *
 * @note The id is the terminal's index in the table, in declaration order.
 *       Tables built from the grammar renumber terminals by name, so that order
 *       is the grammar's own business and never reaches a table.
 *
 * @param[in,out] _grammar  the grammar to declare into; may be NULL.
 * @param[in]     _name     the terminal's name; may not be NULL or empty.
 * @return The terminal's id, or -1 on an invalid argument or when the table
 *         cannot grow.
 */
int32_t
d_parsegen_terminal_declare(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
);

/**
 * @brief The id of the terminal with a name.
 *
 * @param[in] _grammar  the grammar to search; may be NULL.
 * @param[in] _name     the name to match exactly; may be NULL.
 * @return The id, or -1 when no terminal has the name.
 */
int32_t
d_parsegen_terminal_find(
    const struct dj_parsegen_grammar* _grammar,
    const char*                       _name
);

/**
 * @brief The expression matching one token of a declared terminal.
 *
 * @param[in,out] _grammar   the grammar to build into; may be NULL.
 * @param[in]     _terminal  the terminal's id, as d_parsegen_terminal_declare
 *                           returned it.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure, including when
 *         the id names no declared terminal.
 */
int32_t
d_parsegen_token(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _terminal
);

/**
 * @brief The expression matching one token of the terminal with a name,
 *        declaring the terminal if the table does not yet have it.
 *
 * @note What a frontend calls for a literal word: the word becomes the
 *       terminal's name, so diagnostics and counterexamples show the word.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _name     the terminal's name; may be NULL, which is refused.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_token_named(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
);

/**
 * @brief Gives an alternative an opaque handle into its frontend's side
 *        table.
 *
 * @note The handle is a POD and nothing reads it but the frontend that wrote
 *       it, so it needs no code - in keeping with the foundation's POD plus
 *       side tables. The second operand is the node a lowering made this one
 *       from, and is D_PARSEGEN_NO_NODE in a grammar a frontend built.
 *
 * @param[in,out] _grammar  the grammar to build into; may be NULL.
 * @param[in]     _child    the alternative.
 * @param[in]     _handle   the handle; D_PARSEGEN_NO_HANDLE marks a production
 *                          with none.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
int32_t
d_parsegen_handle(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    uint32_t                    _handle
);

/**
 * @brief The name a terminal was declared with.
 *
 * @param[in] _grammar  the grammar to read; may be NULL.
 * @param[in] _id       the terminal id.
 * @return The name, or "" when the id names no terminal. Never NULL.
 */
D_INLINE
const char*
d_parsegen_terminal_name(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _id
)
{
    if ( (!_grammar)                        ||
         (!_grammar->terminals)             ||
         (_id >= _grammar->terminal_count)  )
    {
        return "";
    }

    return d_parse_pool_string(&_grammar->pool,
                               _grammar->terminals[_id]);
}

// 3.9    Composition
//------------------------------------------------------------------------------
//   one grammar from several sources. A source is selected as the
// cursor every node and rule built afterwards records; define and extend are
// rule_add with composition's rules, reported through the sink. A caller
// rebuilds the grammar from whichever sources it wants, so there is no API to
// remove a rule.
/**
 * @brief Declares a source by name, or finds it, and makes it the one every
 *        node and rule built afterwards records.
 *
 * @note Source 0 is the unnamed default; a declared source's id counts from 1.
 *       A second call with a known name updates its priority, so a pack states
 *       its priority where it names itself.
 *
 * @param[in,out] _grammar   the grammar; may be NULL.
 * @param[in]     _name      the source's name; NULL or "" selects the default.
 * @param[in]     _priority  the tie-break priority of its productions; higher
 *                           wins.
 * @return The source's id, or -1 on an invalid argument or when the table is
 *         full.
 */
int32_t
d_parsegen_grammar_source(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _priority
);

/**
 * @brief Makes an already declared source the current one.
 *
 * @param[in,out] _grammar  the grammar; may be NULL.
 * @param[in]     _source   the source's id; 0 is the default.
 * @return 0 on success; -1 when the id names no source.
 */
D_NODISCARD
int
d_parsegen_grammar_use_source(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _source
);

/**
 * @brief The name of a source.
 *
 * @param[in] _grammar  the grammar; may be NULL.
 * @param[in] _source   the source's id.
 * @return The name; "" for the default and for an id that names no source.
 */
const char*
d_parsegen_source_name(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _source
);

/**
 * @brief The tie-break priority of a source.
 *
 * @param[in] _grammar  the grammar; may be NULL.
 * @param[in] _source   the source's id.
 * @return The priority; 0 for the default and for an id that names no source.
 */
int32_t
d_parsegen_source_priority(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _source
);

/**
 * @brief Defines a rule as a source of a composed grammar does.
 *
 * @note A name defined by two sources is an error unless the two definitions
 *       are the same, in which case the second changes nothing. A definition
 *       arriving after alternatives were added to its name settles them, so
 *       sources may be read in any order.
 *
 * @param[in,out] _grammar  the grammar; may be NULL.
 * @param[in]     _name     the rule's name; may not be NULL or empty.
 * @param[in]     _body     its expression.
 * @param[in]     _flags    D_PARSEGEN_RULE_* bits; OPEN and SEALED may not both
 *                          be set.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 on success; -1 otherwise, with the reason reported.
 */
D_NODISCARD
int
d_parsegen_rule_define(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _body,
    uint16_t                    _flags,
    struct dj_parse_diag_sink*  _diag
);

/**
 * @brief Adds an alternative to a rule, as ABNF's `=/` does.
 *
 * @note A rule nobody has defined yet is recorded as pending, and judged when
 *       its definition arrives; d_parsegen_grammar_compose_check refuses one
 *       that never does.
 *
 * @param[in,out] _grammar      the grammar; may be NULL.
 * @param[in]     _name         the rule's name; may not be NULL or empty.
 * @param[in]     _alternative  the alternative; its source is the one current
 *                              when it was built.
 * @param[in,out] _diag         the sink to report through; may be NULL.
 * @return 0 on success; -1 otherwise, with the reason reported.
 */
D_NODISCARD
int
d_parsegen_rule_extend(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _alternative,
    struct dj_parse_diag_sink*  _diag
);

/**
 * @brief Checks what composition can only check once every source has been
 *        read.
 *
 * @param[in]     _grammar  the grammar; may be NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 if every extended rule was defined by some source; -1 otherwise,
 *         with each one reported.
 */
D_NODISCARD
int
d_parsegen_grammar_compose_check(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
);

/**
 * @brief Makes a rule the grammar's start symbol.
 *
 * @param[in,out] _grammar  the grammar; may be NULL.
 * @param[in]     _name     the rule's name.
 * @return 0 on success; -1 when no rule has the name.
 */
D_NODISCARD
int
d_parsegen_grammar_set_start(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
);

/**
 * @brief Declares a conflict the current source expects.
 *
 * @note Productions are named by their canonical text - `lhs = rhs...`, as the
 *       BNF rendering writes a production - or by `\@handle`. A shift-reduce
 *       conflict gives one production and no second.
 *
 * @param[in,out] _grammar   the grammar; may be NULL.
 * @param[in]     _first     one production; may not be NULL.
 * @param[in]     _second    the other production, or NULL for the shift.
 * @param[in]     _terminal  the lookahead terminal's name; may not be NULL.
 * @return 0 on success; -1 on an invalid argument or when the table cannot
 *         grow.
 */
D_NODISCARD
int
d_parsegen_grammar_expect(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _first,
    const char*                 _second,
    const char*                 _terminal
);

/**
 * @brief The digest of one expression, by what it means and without provenance.
 *
 * @note What composition compares when two sources define one rule: two bodies
 *       that mean the same thing digest the same whichever source built them,
 *       and in whichever order their alternatives were written.
 *
 * @param[in] _grammar  the grammar; may be NULL.
 * @param[in] _node     the expression.
 * @return The digest.
 */
uint64_t
d_parsegen_expr_hash(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_GRAMMAR_H
