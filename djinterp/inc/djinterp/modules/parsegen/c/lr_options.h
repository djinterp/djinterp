/*******************************************************************************
* djinterp [parsegen]                                               lr_options.h
*
* The LR family's options: how tables are made.
*   A dj_parsegen_lr_options says which kind of table to make (IELR(1), LALR(1),
* SLR(1) or LR(0)), with the generation flags, the start rules, caps on
* states, items and annotations, the budget of a counterexample's search, and
* the hook that renders a terminal as example text. A zeroed struct, or NULL,
* is the default configuration. lr.h, which includes this header, takes it.
*
* HOW TO USE
* ----------
*   Zero a dj_parsegen_lr_options, set what differs, and pass it to
* generation:
*         struct dj_parsegen_lr_options options;
*         memset(&options, 0, sizeof(options));
*         options.kind  = D_PARSEGEN_LR_LALR;
*         options.flags = D_PARSEGEN_LR_STRICT;
*
* OPTIONS
* -------
*   dj_parsegen_lr_options: kind, flags, starts and start_count, max_states,
* max_items, max_annotations, example_budget (each 0 for the default), and
* the example hook and its context.
*
* CONFIGURATION
* -------------
*   The D_PARSEGEN_LR_DEFAULT_* caps, here, are the ones a zero selects, each
* overridable before this header is included. The header declares only where
* the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/lr_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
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
    2.  The example hook
         1.  dj_parsegen_example_fn
    3.  dj_parsegen_lr_options
*/

#ifndef DJINTERP_C_PARSEGEN_LR_OPTIONS_H
#define DJINTERP_C_PARSEGEN_LR_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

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

// 1.1.2.4
// D_PARSEGEN_LR_NO_EXACT
//   flag: for a kind weaker than IELR(1), leave out the second build that
// marks which conflicts are the grammar's own (desc's DS147 A): a parser that
// only reads runs the same tables, and each conflict stays the grammar's,
// which is the safe reading.
#define D_PARSEGEN_LR_NO_EXACT          0x0008u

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

#endif  // INT64_MAX


#endif  // DJINTERP_C_PARSEGEN_LR_OPTIONS_H
