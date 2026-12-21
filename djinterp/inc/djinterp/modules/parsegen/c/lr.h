/*******************************************************************************
* djinterp [parsegen]                                                       lr.h
*
* LR table generation: LR(0), SLR(1), LALR(1) and IELR(1), with exact conflict
* reports.
*   The generator reads a grammar in BNF normal form - what d_parsegen_lower
* leaves - and builds the tables a parser runs: actions and gotos per state,
* plus what a generalized parser needs beyond them. It is a library call,
* made at run time as readily as at build time, in C99, from a caller's
* arena.
*
*   FOUR KINDS OF TABLE, ONE AUTOMATON. Every kind starts from the LR(0)
* automaton and differs in where a reduction applies. LR(0) reduces on every
* terminal; SLR(1) on the FOLLOW set of the production's rule; LALR(1) on
* DeRemer and Pennello's lookaheads; IELR(1) splits states as below and takes
* LALR(1)'s lookaheads over the result. Each is a subset of the one before it,
* so a generalized parser runs any of them and finds the same parses; the
* later kinds have fewer conflicts and fewer dead branches.
*
*   IELR(1), SO EVERY CONFLICT IS THE GRAMMAR'S OWN. LALR(1) merges LR(1)
* states by core, and a merge can make a conflict canonical LR(1) does not
* have - Denny and Malloy's "mysterious conflicts". IELR(1) splits exactly the
* states whose merge would change which actions a conflict's token selects,
* so its conflicts are canonical LR(1)'s, and it is otherwise LALR(1)-sized.
* LALR(1) stays available, for comparison and for size.
*
*   THE TABLES ARE CANONICAL. Terminals and nonterminals are
* numbered by name, productions by what they are, states in the order a
* breadth-first construction meets them. Nothing depends on the order rules,
* terminals or sources were added, so the same grammar gives the same tables,
* and the same bytes when they are written, on every platform.
*
*   RIGHT-NULLED REDUCTIONS ARE IN THE TABLE. For each item [A -> a . b] whose
* rest b can derive nothing, a state holds a reduction by A of length |a| on
* the item's lookaheads, as Scott and Johnstone's RNGLR needs. A
* reduction of length |rhs| is the ordinary one; only those take part in
* conflicts.
*
*   CONFLICT REPORTS ARE EXACT, WHATEVER THE KIND. A conflict of LR(0),
* SLR(1) or LALR(1) tables is checked against IELR(1)'s, which are canonical
* LR(1)'s. One the grammar has is its own, whatever the kind; one only the
* kind's lookaheads make is reported apart, as the tables', and needs no
* declaration. So declarations, and what counts as undeclared, are the same
* for every kind.
*
*   CONFLICTS ARE REPORTED AS SENTENCES. Each gives its state's items,
* its two actions, the productions involved with their spans and handles,
* and a counterexample: a string of terminals with both derivations -
* unifying where the grammar is ambiguous, non-unifying where one more
* terminal of lookahead would decide. A caller's hook renders each terminal
* as example text. A conflict a source declared is expected; one it did
* not is an error; one declared and gone is a warning.
*
*   THE TABLES ARE SHARED. Built, they are read-only: any number of
* parses in any number of threads may run one set at once.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/grammar.h, parsegen/c/termset.h, memory/arena.h,
*             parse/c/diagnostic.h.
*
* HOW TO USE
* ----------
*   Build tables from a lowered grammar with d_parsegen_lr_build. Read them with
* the d_parsegen_tables_* accessors; carry them with d_parsegen_tables_write and
* d_parsegen_tables_read, keyed by d_parsegen_tables_key and checked against
* their grammar with d_parsegen_tables_check. For a conflict,
* d_parsegen_conflict_render gives the sentence and d_parsegen_lr_counterexample
* with d_parsegen_counterexample_render the example. d_parsegen_lr_stage is the
* family as a stage to register.
*
* OPTIONS
* -------
*   dj_parsegen_lr_options: kind (D_PARSEGEN_LR_IELR, _LALR, _SLR or _LR0);
* flags (D_PARSEGEN_LR_NO_EXAMPLES, _STRICT, _QUIET_DECLARED); the start rules;
* caps on states, items and annotations; the counterexample budget; and the hook
* that renders a terminal as example text. A zeroed struct, or NULL, is the
* default.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_LR_DEFAULT_STATES, D_PARSEGEN_LR_DEFAULT_ITEMS,
* D_PARSEGEN_LR_DEFAULT_ANNOTATIONS and D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET are
* the caps a zero selects, each overridable before this header is included. The
* header declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/lr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Constants
         1.  Kinds of table
              1.  D_PARSEGEN_LR_IELR
              2.  D_PARSEGEN_LR_LALR
              3.  D_PARSEGEN_LR_SLR
              4.  D_PARSEGEN_LR_LR0
         2.  Generation flags
              1.  D_PARSEGEN_LR_NO_EXAMPLES
              2.  D_PARSEGEN_LR_STRICT
              3.  D_PARSEGEN_LR_QUIET_DECLARED
         3.  Default caps
              1.  D_PARSEGEN_LR_DEFAULT_STATES
              2.  D_PARSEGEN_LR_DEFAULT_ITEMS
              3.  D_PARSEGEN_LR_DEFAULT_ANNOTATIONS
              4.  D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET
         4.  D_PARSEGEN_LR_NONE
         5.  D_PARSEGEN_LR_END
    2.  The example hook
         1.  dj_parsegen_example_fn
    3.  dj_parsegen_lr_options
2.  THE TABLES
    ----------
    1.  Entries
         1.  dj_parsegen_action_kind
         2.  dj_parsegen_action
         3.  dj_parsegen_goto
         4.  dj_parsegen_item
         5.  Symbol flags
              1.  D_PARSEGEN_SYMBOL_NULLABLE
              2.  D_PARSEGEN_SYMBOL_GENERATED
              3.  D_PARSEGEN_SYMBOL_CAPTURE
    2.  Conflicts
         1.  dj_parsegen_conflict
    3.  dj_parsegen_tables
         1.  dj_parsegen_tables
         2.  D_PARSEGEN_TABLES_BYTES
    4.  Diagnostic codes
         1.  dj_parsegen_family_diag
3.  COUNTEREXAMPLES
    ---------------
    1.  dj_parsegen_derivation
    2.  dj_parsegen_counterexample
4.  OPERATIONS
    ----------
    1.  Generation
    2.  Queries
    3.  Carrying
    4.  Review
    5.  The family, as a stage
*/

#ifndef DJINTERP_C_PARSEGEN_LR_H
#define DJINTERP_C_PARSEGEN_LR_H 1

// std
#include <stddef.h>               // size_t
// djinterp
#include "../../parse/c/diagnostic.h"  // the channel generation reports through
#include "./grammar.h"            // the lowered grammar tables are made from
#include "./stage.h"              // dj_parsegen_family_ops
#include "./termset.h"            // dj_parsegen_termset
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t,
                                                   // int32_t, uint64_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// Kinds of table
//   constant: which lookaheads the tables are built with. IELR(1) is the
// default; any other value is refused.

// 1.1.1.1
// D_PARSEGEN_LR_IELR
//   constant: the LR(0) automaton with exactly the states split whose merging
// would change a conflict's actions, and LALR(1)'s lookaheads over the result.
#define D_PARSEGEN_LR_IELR              0u

// 1.1.1.2
// D_PARSEGEN_LR_LALR
//   constant: the LR(0) automaton with DeRemer and Pennello's lookaheads.
#define D_PARSEGEN_LR_LALR              1u

// 1.1.1.3
// D_PARSEGEN_LR_SLR
//   constant: the LR(0) automaton reducing on FOLLOW sets.
#define D_PARSEGEN_LR_SLR               2u

// 1.1.1.4
// D_PARSEGEN_LR_LR0
//   constant: the LR(0) automaton reducing on every terminal.
#define D_PARSEGEN_LR_LR0               3u

// 1.1.2
// Generation flags
//   flag: what an options struct's `flags` may hold.

// 1.1.2.1
// D_PARSEGEN_LR_NO_EXAMPLES
//   flag: report conflicts without searching for counterexamples.
#define D_PARSEGEN_LR_NO_EXAMPLES       0x0001u

// 1.1.2.2
// D_PARSEGEN_LR_STRICT
//   flag: an undeclared conflict of the grammar's own fails generation and no
// tables are handed back. Without it the tables are handed back - a
// generalized parser runs them - and the call still returns -1.
#define D_PARSEGEN_LR_STRICT            0x0002u

// 1.1.2.3
// D_PARSEGEN_LR_QUIET_DECLARED
//   flag: a declared conflict is not reported at all, rather than as a note.
#define D_PARSEGEN_LR_QUIET_DECLARED    0x0004u

// 1.1.3
// Default caps
//   constant: the caps a zero option selects, each overridable before this
// header is included.

// 1.1.3.1
// D_PARSEGEN_LR_DEFAULT_STATES
//   constant: the most states an automaton may have.
#ifndef D_PARSEGEN_LR_DEFAULT_STATES
#   define D_PARSEGEN_LR_DEFAULT_STATES         1000000u
#endif  // D_PARSEGEN_LR_DEFAULT_STATES

// 1.1.3.2
// D_PARSEGEN_LR_DEFAULT_ITEMS
//   constant: the most items the states' closures may hold, all together.
#ifndef D_PARSEGEN_LR_DEFAULT_ITEMS
#   define D_PARSEGEN_LR_DEFAULT_ITEMS          50000000u
#endif  // D_PARSEGEN_LR_DEFAULT_ITEMS

// 1.1.3.3
// D_PARSEGEN_LR_DEFAULT_ANNOTATIONS
//   constant: the most annotations one state may gather while IELR(1) decides
// whether to split it; past it the state stays merged, as LALR(1)'s would.
#ifndef D_PARSEGEN_LR_DEFAULT_ANNOTATIONS
#   define D_PARSEGEN_LR_DEFAULT_ANNOTATIONS    4096u
#endif  // D_PARSEGEN_LR_DEFAULT_ANNOTATIONS

// 1.1.3.4
// D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET
//   constant: how far one counterexample's search may go; past it, the
// conflict's example is two strings rather than one.
#ifndef D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET
#   define D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET 20000u
#endif  // D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET

// 1.1.4
// D_PARSEGEN_LR_NONE
//   constant: "no state", "no production", "no symbol".
#define D_PARSEGEN_LR_NONE              0xFFFFFFFFu

// 1.1.5
// D_PARSEGEN_LR_END
//   constant: the terminal for the end of the input - always terminal 0.
#define D_PARSEGEN_LR_END               0u

// 1.2    The example hook
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_example_fn
//   type: renders a terminal as example text, so a report reads as an example
// in the grammar's own language rather than as terminal names. Given
// the terminal's table index and its name; returns the text, or NULL to use
// the name. Borrowed until the next call.
typedef const char* (*dj_parsegen_example_fn)(void*       _ctx,
                                              uint32_t    _terminal,
                                              const char* _name);

// 1.3    dj_parsegen_lr_options
//------------------------------------------------------------------------------
// dj_parsegen_lr_options
//   struct: what a caller may set; a zeroed struct is the default
// configuration. `starts` names the start rules - several at once -
// or is NULL for the grammar's own. Each cap is a parameter, never a
// constant; generation that reaches one stops with a diagnostic.
struct dj_parsegen_lr_options
{
    uint32_t               kind;
    uint32_t               flags;
    const char* const*     starts;
    uint32_t               start_count;
    uint32_t               max_states;
    uint32_t               max_items;
    uint32_t               max_annotations;
    uint32_t               example_budget;
    dj_parsegen_example_fn example;
    void*                  example_ctx;
};


//==============================================================================
// 2.  THE TABLES
//==============================================================================

// 2.1    Entries
//------------------------------------------------------------------------------
// 2.1.1
// dj_parsegen_action_kind
//   enum: what an action does.
enum dj_parsegen_action_kind
{
    D_PARSEGEN_ACTION_SHIFT  = 0,
    D_PARSEGEN_ACTION_REDUCE = 1,
    D_PARSEGEN_ACTION_ACCEPT = 2
};

// 2.1.2
// dj_parsegen_action
//   struct: one action of a state on a terminal. SHIFT: `value` is the state
// shifted to. REDUCE: `value` is the production and `length` how many of its
// symbols are on the stack - its whole right-hand side, or fewer for a
// right-nulled reduction, whose rest derives nothing. ACCEPT: `value` is the
// start's index.
struct dj_parsegen_action
{
    uint32_t terminal;
    uint16_t kind;
    uint16_t length;
    uint32_t value;
};

// 2.1.3
// dj_parsegen_goto
//   struct: one goto of a state on a nonterminal.
struct dj_parsegen_goto
{
    uint32_t symbol;
    uint32_t state;
};

// 2.1.4
// dj_parsegen_item
//   struct: an LR(0) item: a production and how far into it the dot is.
struct dj_parsegen_item
{
    uint32_t production;
    uint32_t dot;
};

// 2.1.5
// Symbol flags
//   flag: what a symbol's flags say.

// 2.1.5.1
// D_PARSEGEN_SYMBOL_NULLABLE
//   flag: the symbol can derive nothing.
#define D_PARSEGEN_SYMBOL_NULLABLE      0x01u

// 2.1.5.2
// D_PARSEGEN_SYMBOL_GENERATED
//   flag: the symbol is a helper a lowering made.
#define D_PARSEGEN_SYMBOL_GENERATED     0x02u

// 2.1.5.3
// D_PARSEGEN_SYMBOL_CAPTURE
//   flag: the symbol is a capture's helper.
#define D_PARSEGEN_SYMBOL_CAPTURE       0x04u

// 2.2    Conflicts
//------------------------------------------------------------------------------
// 2.2.1
// dj_parsegen_conflict
//   struct: one conflict: two actions of one state on one terminal. `first`
// is a production reduced; `second` another, or D_PARSEGEN_LR_NONE when the
// other action is the shift (or the accept). `declared` is the index of the
// grammar's declaration that expects it, or D_PARSEGEN_LR_NONE. `own` is 1
// when the grammar has the conflict - canonical LR(1) has it - and 0 when only
// these tables' lookaheads make it: a conflict of LR(0), SLR(1) or LALR(1)
// tables that IELR(1) tables do not have. Every IELR(1) conflict is the
// grammar's own.
struct dj_parsegen_conflict
{
    uint32_t state;
    uint32_t terminal;
    uint32_t first;
    uint32_t second;
    uint32_t declared;
    uint32_t own;
};

// 2.3    dj_parsegen_tables
//------------------------------------------------------------------------------
// 2.3.1
// dj_parsegen_tables
//   struct: everything a parser runs, and everything a report names. Symbols
// are terminals (0 is the end of the input) then nonterminals (the first is
// $accept); every array is drawn from the arena the tables were built or read
// into, and is never written after. CSR arrays have one entry more than what
// they index, so entries of state s are [index[s], index[s + 1]).
//   Productions 0 to start_count - 1 are $accept -> S, one per start. A
// production keeps the span it was lowered from and its source's name (an
// offset in `names`); its priority is its source's. Nothing here is a
// node index or a declaration order, so the tables are the same however the
// grammar was assembled.
//   `conflict_count` counts every conflict the tables have; `undeclared_count`
// those of the grammar's own that no declaration expects.
struct dj_parsegen_tables
{
    uint64_t                           grammar_hash;
    uint64_t                           key;
    uint32_t                           kind;
    uint32_t                           terminal_count;
    uint32_t                           symbol_count;
    uint32_t                           production_count;
    uint32_t                           state_count;
    uint32_t                           start_count;
    uint32_t                           conflict_count;
    uint32_t                           undeclared_count;
    uint32_t                           names_size;
    uint32_t                           flags;
    const char*                        names;
    const uint32_t*                    symbol_name;
    const uint8_t*                     symbol_flags;
    const uint32_t*                    production_lhs;
    const uint32_t*                    production_rhs;
    const uint32_t*                    rhs;
    const uint32_t*                    production_handle;
    const int32_t*                     production_priority;
    const uint32_t*                    production_offset;
    const uint32_t*                    production_length;
    const uint32_t*                    production_source;
    const uint32_t*                    start_symbol;
    const uint32_t*                    start_state;
    const uint32_t*                    accept_state;
    const uint32_t*                    kernel_index;
    const struct dj_parsegen_item*     kernels;
    const uint32_t*                    action_index;
    const struct dj_parsegen_action*   actions;
    const uint32_t*                    goto_index;
    const struct dj_parsegen_goto*     gotos;
    const uint16_t*                    bytemap;
    const struct dj_parsegen_conflict* conflicts;
};

// 2.3.2
// D_PARSEGEN_TABLES_BYTES
//   flag: the tables were made from a byte grammar, and `bytemap` maps each
// byte to its terminal.
#define D_PARSEGEN_TABLES_BYTES         0x0001u

// 2.4    Diagnostic codes
//------------------------------------------------------------------------------
// 2.4.1
// dj_parsegen_family_diag
//   enum: the conditions generation, the tables' transport, and the
// generalized parser report, under D_PARSEGEN_DIAG_DOMAIN_FAMILY. Append-only.
// BAD_OPTION is an option no generation can honour, such as an unknown kind.
// TABLE_CONFLICT is a conflict these tables have and the grammar does not, a
// warning: a generalized parser runs past it, and IELR(1) tables lack it.
// AMBIGUOUS is reserved: a forest of several parses is a result, not an
// error, and the readers that refuse one report it under their own domain.
enum dj_parsegen_family_diag
{
    D_PARSEGEN_DIAG_FAMILY_NOT_LOWERED   = 0,
    D_PARSEGEN_DIAG_FAMILY_BAD_START     = 1,
    D_PARSEGEN_DIAG_FAMILY_NO_MEMORY     = 2,
    D_PARSEGEN_DIAG_FAMILY_LIMIT         = 3,
    D_PARSEGEN_DIAG_FAMILY_CONFLICT      = 4,
    D_PARSEGEN_DIAG_FAMILY_DECLARED      = 5,
    D_PARSEGEN_DIAG_FAMILY_EXPECTED_GONE = 6,
    D_PARSEGEN_DIAG_FAMILY_EXAMPLE       = 7,
    D_PARSEGEN_DIAG_FAMILY_BAD_TABLES    = 8,
    D_PARSEGEN_DIAG_FAMILY_STALE_TABLES  = 9,
    D_PARSEGEN_DIAG_FAMILY_SPLIT_CAPPED  = 10,
    D_PARSEGEN_DIAG_FAMILY_PARSE_FAILED  = 11,
    D_PARSEGEN_DIAG_FAMILY_PARSE_LIMIT   = 12,
    D_PARSEGEN_DIAG_FAMILY_AMBIGUOUS     = 13,
    D_PARSEGEN_DIAG_FAMILY_CYCLIC        = 14,
    D_PARSEGEN_DIAG_FAMILY_BAD_INPUT     = 15,
    D_PARSEGEN_DIAG_FAMILY_BAD_OPTION    = 16,
    D_PARSEGEN_DIAG_FAMILY_TABLE_CONFLICT = 17
};


//==============================================================================
// 3.  COUNTEREXAMPLES
//==============================================================================

// 3.1    dj_parsegen_derivation
//------------------------------------------------------------------------------
// dj_parsegen_derivation
//   struct: one node of a derivation tree. A leaf is a terminal, with
// `production` D_PARSEGEN_LR_NONE; an inner node is a nonterminal, its
// children `child_count` consecutive entries of the counterexample's `nodes`
// from `first_child`.
struct dj_parsegen_derivation
{
    uint32_t symbol;
    uint32_t production;
    uint32_t first_child;
    uint32_t child_count;
};

// 3.2    dj_parsegen_counterexample
//------------------------------------------------------------------------------
// dj_parsegen_counterexample
//   struct: an example of a conflict. Unifying: one string of terminals,
// `example[0]`, with two derivations; the dot is before terminal `dot[0]`.
// Non-unifying: two strings that agree up to the dot and the conflict's
// terminal after it, `example[0]` by the first action and `example[1]` by the
// second. `root[i]` is derivation i's root in `nodes`.
struct dj_parsegen_counterexample
{
    uint32_t                             unifying;
    uint32_t                             found;
    const uint32_t*                      example[2];
    uint32_t                             length[2];
    uint32_t                             dot[2];
    uint32_t                             root[2];
    const struct dj_parsegen_derivation* nodes;
    uint32_t                             node_count;
};


//==============================================================================
// 4.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 4.1    Generation
//------------------------------------------------------------------------------
//   `_grammar` must be lowered (lower.h). The tables and everything they hold
// come from `_arena`; generation's own scratch comes from `_scratch`, which
// may be the same arena. Returns 0 with the tables, or -1: on an undeclared
// conflict, with the tables unless the options are strict; on anything else,
// without them. Every reason is reported.
/**
 * @brief Builds LR tables from a lowered grammar.
 *
 * @param[in]     _grammar  the lowered grammar; may not be NULL.
 * @param[in]     _options  the options; may be NULL for the defaults.
 * @param[in,out] _arena    where the tables are drawn from; may not be NULL.
 * @param[in,out] _scratch  where generation's working storage is drawn from;
 *                          may be NULL to use _arena.
 * @param[out]    _tables   receives the tables; may not be NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 with the tables; -1 on an undeclared conflict - with the tables
 *         unless the options are strict - or on any other failure, without
 *         them. Every reason is reported.
 */
D_NODISCARD
int
d_parsegen_lr_build(
    const struct dj_parsegen_grammar*    _grammar,
    const struct dj_parsegen_lr_options* _options,
    struct dj_arena*                     _arena,
    struct dj_arena*                     _scratch,
    const struct dj_parsegen_tables**    _tables,
    struct dj_parse_diag_sink*           _diag
);

// 4.2    Queries
//------------------------------------------------------------------------------
/**
 * @brief A symbol's name.
 *
 * @param[in] _tables  the tables; may be NULL.
 * @param[in] _symbol  the symbol.
 * @return The name, or "" when the symbol is out of range. Never NULL.
 */
const char*
d_parsegen_tables_symbol_name(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _symbol
);

/**
 * @brief The symbol with a name.
 *
 * @param[in] _tables  the tables; may be NULL.
 * @param[in] _name    the name.
 * @return The symbol, or D_PARSEGEN_LR_NONE.
 */
uint32_t
d_parsegen_tables_symbol(
    const struct dj_parsegen_tables* _tables,
    const char*                      _name
);

/**
 * @brief The terminal a byte is, in tables made from a byte grammar.
 *
 * @param[in] _tables  the tables; may be NULL.
 * @param[in] _byte    the byte.
 * @return The terminal, or D_PARSEGEN_LR_NONE when no class of the grammar has
 *         the byte, or the tables are over tokens.
 */
uint32_t
d_parsegen_tables_terminal_of_byte(
    const struct dj_parsegen_tables* _tables,
    unsigned char                    _byte
);

/**
 * @brief A state's actions on a terminal.
 *
 * @param[in]  _tables    the tables; may be NULL.
 * @param[in]  _state     the state.
 * @param[in]  _terminal  the terminal.
 * @param[out] _first     receives the first action; may be NULL.
 * @return How many actions there are, consecutive from *_first.
 */
uint32_t
d_parsegen_tables_actions(
    const struct dj_parsegen_tables*  _tables,
    uint32_t                          _state,
    uint32_t                          _terminal,
    const struct dj_parsegen_action** _first
);

/**
 * @brief The state a state goes to on a nonterminal.
 *
 * @param[in] _tables  the tables; may be NULL.
 * @param[in] _state   the state.
 * @param[in] _symbol  the nonterminal.
 * @return The state, or D_PARSEGEN_LR_NONE.
 */
uint32_t
d_parsegen_tables_goto(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _state,
    uint32_t                         _symbol
);

/**
 * @brief How many symbols a production's right-hand side has.
 *
 * @param[in] _tables      the tables; may be NULL.
 * @param[in] _production  the production.
 * @return The length, or 0 when the production is out of range.
 */
uint32_t
d_parsegen_tables_rhs_length(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production
);

/**
 * @brief The key a cache keeps tables under: the grammar's identity and every
 *        option that changes the tables.
 *
 * @param[in] _grammar_hash  the lowered grammar's d_parsegen_grammar_hash.
 * @param[in] _options       the options; may be NULL.
 * @return The key.
 */
uint64_t
d_parsegen_tables_key(
    uint64_t                             _grammar_hash,
    const struct dj_parsegen_lr_options* _options
);

// 4.3    Carrying
//------------------------------------------------------------------------------
//   the tables as bytes, little-endian and laid out as lr_io.c defines, so
// the same grammar gives the same bytes everywhere, closed by a digest
// of the rest. Reading treats the bytes as hostile: the digest is
// checked first, then every count and index, before the tables are handed
// back; and a key that does not match `_key` (when it is not 0) is refused
// as stale.
//   A key names a grammar and cannot prove one: whoever chooses grammars can
// make two share a key. d_parsegen_tables_check compares tables with the
// grammar they are said to be for, symbols, productions, start rules and
// byte map; check tables from a cache that holds grammars from outside the
// program before running them. It does not re-derive the states, so tables
// from a writer not trusted to generate them are regenerated, not checked.
/**
 * @brief Writes tables in their carried form.
 *
 * @param[in]     _tables  the tables; may not be NULL.
 * @param[in,out] _arena   where the bytes are drawn from; may not be NULL.
 * @param[out]    _bytes   receives where they are.
 * @param[out]    _size    receives how many.
 * @return 0 on success; -1 on an invalid argument or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_tables_write(
    const struct dj_parsegen_tables* _tables,
    struct dj_arena*                 _arena,
    const void**                     _bytes,
    size_t*                          _size
);

/**
 * @brief Reads tables from their carried form, treating the bytes as hostile.
 *
 * @param[in]     _bytes   the bytes; may not be NULL.
 * @param[in]     _size    how many.
 * @param[in]     _key     the key the tables must carry, or 0 to accept any.
 * @param[in,out] _arena   where the tables are drawn from; may not be NULL.
 * @param[out]    _tables  receives the tables.
 * @param[in,out] _diag    the sink; may be NULL.
 * @return 0 on success; -1 when the bytes are not sound tables, or are stale,
 *         reported.
 */
D_NODISCARD
int
d_parsegen_tables_read(
    const void*                       _bytes,
    size_t                            _size,
    uint64_t                          _key,
    struct dj_arena*                  _arena,
    const struct dj_parsegen_tables** _tables,
    struct dj_parse_diag_sink*        _diag
);

/**
 * @brief Whether tables were made for a grammar: its symbols, productions,
 *        start rules and byte map, compared field by field with what generation
 *        would number them.
 *
 * A key names a grammar and cannot prove one, since whoever chooses grammars
 * can make two share a key; this compares instead. It does not re-derive the
 * states.
 *
 * @param[in]     _tables   the tables, as built or read; may not be NULL.
 * @param[in]     _grammar  the lowered grammar they are said to be for; may not
 *                          be NULL.
 * @param[in,out] _scratch  where the comparison's working storage is drawn
 *                          from; may not be NULL.
 * @param[in,out] _diag     receives what differs, as STALE_TABLES; may be NULL.
 * @return 1 when the tables were made for the grammar; 0 when they were not,
 *         reported; -1 on a bad argument or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_tables_check(
    const struct dj_parsegen_tables*  _tables,
    const struct dj_parsegen_grammar* _grammar,
    struct dj_arena*                  _scratch,
    struct dj_parse_diag_sink*        _diag
);

// 4.4    Review
//------------------------------------------------------------------------------
//   A dump of the states - items, actions, gotos - for review; a
// counterexample for any conflict, on demand; and its rendering, through the
// example hook.
/**
 * @brief Writes every state - its items, actions and gotos - for review.
 *
 * @note One disassembler for any tables, written from the tables alone, so a
 *       dump of carried tables reads the same as one of tables just built.
 *
 * @param[in]  _tables  the tables; may be NULL.
 * @param[out] _out     the buffer; may be NULL when _size is 0.
 * @param[in]  _size    its size.
 * @return The characters the dump needs, terminator excluded.
 */
size_t
d_parsegen_tables_dump(
    const struct dj_parsegen_tables* _tables,
    char*                            _out,
    size_t                           _size
);

/**
 * @brief A counterexample for one conflict of the tables.
 *
 * @param[in]     _tables    the tables; may not be NULL.
 * @param[in]     _conflict  the conflict's index.
 * @param[in]     _budget    the pairs the unifying search may try; 0 for the
 *                           default.
 * @param[in,out] _arena     where the counterexample is drawn from; may not be
 *                           NULL.
 * @param[out]    _out       receives it; `found` is 0 when none was found.
 * @return 0 on success, found or not; -1 on an invalid argument or when the
 *         arena refused.
 */
D_NODISCARD
int
d_parsegen_lr_counterexample(
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _conflict,
    uint32_t                           _budget,
    struct dj_arena*                   _arena,
    struct dj_parsegen_counterexample* _out
);

/**
 * @brief A counterexample as text: the example, read through the hook, and both
 *        derivations.
 *
 * @param[in]  _tables   the tables; may be NULL.
 * @param[in]  _example  the counterexample; may be NULL.
 * @param[in]  _hook     renders a terminal as example text; may be NULL for
 *                       names.
 * @param[in]  _ctx      passed to the hook.
 * @param[out] _out      the buffer; may be NULL when _size is 0.
 * @param[in]  _size     its size.
 * @return The characters the text needs, terminator excluded.
 */
size_t
d_parsegen_counterexample_render(
    const struct dj_parsegen_tables*         _tables,
    const struct dj_parsegen_counterexample* _example,
    dj_parsegen_example_fn                   _hook,
    void*                                    _ctx,
    char*                                    _out,
    size_t                                   _size
);

/**
 * @brief A conflict as a sentence: its terminal, its state, its two actions
 *        with the productions' spans and handles, and the state's kernel items.
 *
 * @param[in]  _tables    the tables; may be NULL.
 * @param[in]  _conflict  the conflict's index.
 * @param[out] _out       the buffer; may be NULL when _size is 0.
 * @param[in]  _size      its size.
 * @return The characters the text needs, terminator excluded.
 */
size_t
d_parsegen_conflict_render(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _conflict,
    char*                            _out,
    size_t                           _size
);

// 4.5    The family, as a stage
//------------------------------------------------------------------------------
// dj_parsegen_lr_ops
//   constant: the LR family's operations table; its options are a
// dj_parsegen_lr_options, and its plan a dj_parsegen_tables.
extern const struct dj_parsegen_family_ops dj_parsegen_lr_ops;

/**
 * @brief The LR family as a registrable stage.
 *
 * @note It handles everything BNF normal form says - left recursion, unordered
 *       choice, empty productions, tokens - and, run by the generalized parser,
 *       ambiguity; it rejects what lowering refuses.
 *
 * @return The stage.
 */
struct dj_parsegen_stage
d_parsegen_lr_stage(void);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_LR_H
