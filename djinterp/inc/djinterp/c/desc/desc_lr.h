/*******************************************************************************
* djinterp [desc]                                                      desc_lr.h
*
*   desc's grammar as parsegen's, and its LR tables (desc's parser plan, steps 3
* and 4). Each category is a rule and each construction a production of it, its
* handle the construction's number. Each piece of a pattern ([the], {a|b},
* {is|are@1}, {many X}, {list X and}, {join X ;}) is a rule of its own, named as
* the piece is named (d_desc_internal_piece_name), and every production made of
* it has the piece's handle: a list's helper, {list X and}.tail, too. Each word,
* mark, word slot and lemma is a terminal, named as
* d_desc_internal_terminal_name names it ("on", {noun.pl}, {=be.past}). The
* tables are IELR(1)'s (L17 A) or LALR(1)'s, over S and Q.
*
*   A grammar's expect lines (DS3 A) are declared to parsegen, a construction
* or a piece by its handle. What a build finds is a list: each conflict of
* the grammar's own that no line declares, with a sentence it reads two ways,
* in words from the session's lexicons; each conflict a line declares; each
* word of a line that answers no conflict; each name of a line that is no
* construction or piece the grammar reads; each word that is no terminal;
* and each construction no reading can use, since a category it needs has no
* construction to read. A gate fails on all but the declared conflicts.
*
*   The tables, and the pieces' and terminals' names, are what step 5's
* parser runs: a production's handle says which construction or piece made
* it, and a terminal's name which tokens it takes.
*
* HOW TO USE
* ----------
*   d_desc_lr_build builds a session's grammar as it stands; d_desc_lr_failing
* says whether a gate passes, d_desc_lr_findings gives what it found and
* d_desc_lr_report writes it; d_desc_lr_free frees the build. The session
* must outlive it. tests/djinterp/c/desc/probe/desc_conflicts.c is the gate
* over English's grammars.
*
* OPTIONS
* -------
*   A build's flags: IELR(1) or LALR(1) tables, and whether a declared
* conflict has a sentence too (D_DESC_LR_EXAMPLES).
*
*   A host built with headers of another day than the library's checks this
* header's structs with D_DESC_LR_CHECK(), as D_DESC_CHECK() checks
* desc_session.h's (DS157 A).
*
* CONFIGURATION
* -------------
*   parsegen's grammars and parse's sinks must allocate
* (D_CFG_PARSEGEN_GRAMMAR_HEAP and D_CFG_PARSE_DIAG_HEAP, on by default);
* with either off, a build is refused. A pattern's pieces and a piece's
* name are bounded as a grammar's line is (D_CFG_DESC_LINE).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_lr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A BUILD FINDS
    ------------------
    1.  What a build makes
    2.  Findings
    3.  The finding
    4.  Counts
2.  BUILDING
    --------
    1.  Building
    2.  Freeing
3.  WHAT IT MADE
    ------------
    1.  Findings
    2.  What fails
    3.  Counts
    4.  The report
    5.  The grammar as BNF
    6.  Labels
    7.  Tables
4.  A HOST'S BUILD
    --------------
    1.  D_DESC_LR_STRUCTS
    2.  D_DESC_LR_CHECK
    3.  D_DESC_LR_CHECK_WHY
    4.  d_desc_lr_check_sizes
*/

#ifndef DJINTERP_C_DESC_LR_H
#define DJINTERP_C_DESC_LR_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_session.h"  // sessions


D_EXTERN_C_BEGIN

struct dj_parsegen_tables;
struct dj_desc_lr;


//==============================================================================
// 1.  WHAT A BUILD FINDS
//==============================================================================

// 1.1    What a build makes
//------------------------------------------------------------------------------
//   IELR(1)'s tables, whose conflicts are the grammar's own (L17 A), or
// LALR(1)'s, which may add some their merged states make, which no expect line
// answers for. A conflict no line declares always has a sentence; with
// D_DESC_LR_EXAMPLES a declared one has one too, which a search costs.

// D_DESC_LR_IELR
//   constant: IELR(1)'s tables.
#define D_DESC_LR_IELR          0x0000u

// D_DESC_LR_LALR
//   constant: LALR(1)'s tables.
#define D_DESC_LR_LALR          0x0001u

// D_DESC_LR_EXAMPLES
//   constant: a sentence for every conflict, declared or not.
#define D_DESC_LR_EXAMPLES      0x0002u

// D_DESC_LR_NO_EXACT
//   constant: LALR(1)'s tables without the second build that marks which
// conflicts are the grammar's own, for a session that only reads (DS147 A):
// the same tables, each conflict the grammar's.
#define D_DESC_LR_NO_EXACT      0x0004u

// D_DESC_LR_BUDGETED
//   constant: the build stops at the session's budget of items (DS142 C:
// D_CFG_DESC_LR_BUDGET, d_desc_set_lr_budget), as the reader's tables do;
// past it, no tables, and D_DESC_BUDGET.
#define D_DESC_LR_BUDGETED      0x0008u

// 1.2    Findings
//------------------------------------------------------------------------------
//   what a finding is. All but D_DESC_LR_DECLARED fail a gate.

// D_DESC_LR_UNDECLARED
//   constant: a conflict no expect line declares.
#define D_DESC_LR_UNDECLARED    1u

// D_DESC_LR_DECLARED
//   constant: a conflict an expect line declares.
#define D_DESC_LR_DECLARED      2u

// D_DESC_LR_STALE
//   constant: a line's word: no conflict on it.
#define D_DESC_LR_STALE         3u

// D_DESC_LR_NO_NAME
//   constant: a line's name: nothing the grammar reads is called that.
#define D_DESC_LR_NO_NAME       4u

// D_DESC_LR_NO_TERMINAL
//   constant: a line's word: no terminal is.
#define D_DESC_LR_NO_TERMINAL   5u

// D_DESC_LR_UNREAD
//   constant: a construction no reading can use.
#define D_DESC_LR_UNREAD        6u

// 1.3    The finding
//------------------------------------------------------------------------------
// dj_desc_lr_finding
//   struct: one thing a build found. A conflict is named by what made its two
// actions, each a construction's name or a piece's ([that]), the second "shift"
// for a shift, and by its terminals, one space apart; it is one conflict of the
// tables or more, one for each state and terminal. A line's finding has its
// text (how many texts the session was given before it, d_desc_grammar) and its
// line.
struct dj_desc_lr_finding
{
    unsigned      kind;       // D_DESC_LR_*
    unsigned      text;       // a line's text
    unsigned      line;       // a line's line; 0 for none
    unsigned      conflicts;  // a conflict's, in the tables
    const char*   first;      // a construction's name or a piece's
    const char*   second;     // likewise, or "shift"; NULL for none
    const char*   words;      // terminals, one space apart; NULL for none
    const char*   example;    // a conflict's sentence, or NULL
    const char*   like;       // a like line's CORE (DS143 A): the line's,
                              // text and line, where it declared these or
                              // is stale; NULL for none
    unsigned      by_text;    // the line of CORE's it took them from: its
    unsigned      by_line;    // text and line; 0 for none
};

// 1.4    Counts
//------------------------------------------------------------------------------
// dj_desc_lr_counts
//   struct: how big what a build made is.
struct dj_desc_lr_counts
{
    size_t   constructions;   // read, each a production
    size_t   pieces;          // rules made of pieces
    size_t   rules;           // the lowered grammar's
    size_t   productions;
    size_t   terminals;
    size_t   states;
    size_t   conflicts;       // the grammar's own, state by state
    size_t   undeclared;      // of those, the ones no line declares
};


//==============================================================================
// 2.  BUILDING
//==============================================================================

// 2.1    Building
//------------------------------------------------------------------------------
/**
 * @brief Builds a session's grammar as parsegen's, lowers it, declares its
 *        expect lines, and makes its tables and findings.
 *
 * @note The session must outlive the build, and keep its grammar as it was.
 *
 * @param[in]  _session  the session; may not be NULL.
 * @param[in]  _flags    D_DESC_LR_IELR or D_DESC_LR_LALR, and
 *                       D_DESC_LR_EXAMPLES.
 * @param[out] _lr       receives the build, or NULL with no memory.
 * @return D_DESC_OK with the tables and findings; D_DESC_BAD_TEXT when
 *         parsegen refused the grammar, with why in the report and no tables;
 *         D_DESC_BUDGET when a build D_DESC_LR_BUDGETED passed the session's
 *         budget, likewise; D_DESC_BAD_ARGUMENT or D_DESC_NO_MEMORY, without a
 *         build.
 */
int
d_desc_lr_build(
    struct dj_desc*     _session,
    unsigned            _flags,
    struct dj_desc_lr** _lr
);

// 2.2    Freeing
//------------------------------------------------------------------------------
/**
 * @brief Frees a build: its grammars, its tables and its findings.
 *
 * @param[in] _lr  the build; may be NULL.
 */
void
d_desc_lr_free(
    struct dj_desc_lr* _lr
);


//==============================================================================
// 3.  WHAT IT MADE
//==============================================================================

// 3.1    Findings
//------------------------------------------------------------------------------
/**
 * @brief The findings, conflicts first (by their names), then lines' (by
 *        text and line), then constructions'.
 *
 * @param[in]  _lr        the build; may be NULL.
 * @param[out] _findings  receives them; may be NULL.
 * @return How many there are.
 */
size_t
d_desc_lr_findings(
    const struct dj_desc_lr*          _lr,
    const struct dj_desc_lr_finding** _findings
);

// 3.2    What fails
//------------------------------------------------------------------------------
/**
 * @brief How many findings fail a gate: all but the declared conflicts, and
 *         one more when parsegen refused the grammar.
 *
 * @param[in] _lr  the build; may be NULL.
 * @return The count.
 */
size_t
d_desc_lr_failing(
    const struct dj_desc_lr* _lr
);

// 3.3    Counts
//------------------------------------------------------------------------------
/**
 * @brief How big what the build made is.
 *
 * @param[in]  _lr      the build; may be NULL.
 * @param[out] _counts  receives the counts; may not be NULL.
 */
void
d_desc_lr_counts(
    const struct dj_desc_lr*  _lr,
    struct dj_desc_lr_counts* _counts
);

// 3.4    The report
//------------------------------------------------------------------------------
/**
 * @brief The findings as text, a finding a paragraph: each conflict with its
 *        sentence and the expect line that would declare it, each line's
 *        finding as "TEXT:LINE: ...".
 *
 * @param[in]  _lr          the build; may be NULL.
 * @param[in]  _texts       the texts' names, by number; may be NULL.
 * @param[in]  _text_count  how many names there are.
 * @param[in]  _declared    nonzero to write the declared conflicts too, with
 *                          their sentences when the build has them.
 * @param[out] _out         the buffer; may be NULL when _capacity is 0.
 * @param[in]  _capacity    its size.
 * @return The characters the text needs, its NUL left out, as snprintf.
 */
size_t
d_desc_lr_report(
    const struct dj_desc_lr* _lr,
    const char* const*       _texts,
    size_t                   _text_count,
    int                      _declared,
    char*                    _out,
    size_t                   _capacity
);

// 3.5    The grammar as BNF
//------------------------------------------------------------------------------
/**
 * @brief The lowered grammar as BNF, a production a line.
 *
 * @param[in]  _lr        the build; may be NULL.
 * @param[out] _out       the buffer; may be NULL when _capacity is 0.
 * @param[in]  _capacity  its size.
 * @return The characters the text needs, its NUL left out.
 */
size_t
d_desc_lr_bnf(
    const struct dj_desc_lr* _lr,
    char*                    _out,
    size_t                   _capacity
);

// 3.6    Labels
//------------------------------------------------------------------------------
/**
 * @brief What made a production of the tables: a construction's name, a
 *        piece's, or "" for the start's.
 *
 * @param[in] _lr          the build; may be NULL.
 * @param[in] _production  the production.
 * @return The name; never NULL.
 */
const char*
d_desc_lr_label(
    const struct dj_desc_lr* _lr,
    unsigned                 _production
);

// 3.7    Tables
//------------------------------------------------------------------------------
/**
 * @brief The tables, for step 5's parser and for a report.
 *
 * @param[in] _lr  the build; may be NULL.
 * @return The tables, or NULL when none were made.
 */
const struct dj_parsegen_tables*
d_desc_lr_tables(
    const struct dj_desc_lr* _lr
);


//==============================================================================
// 4.  A HOST'S BUILD
//==============================================================================
//   This header's public structs, compared as D_DESC_CHECK compares
// desc_session.h's (DS157 A): a host that reads a build's findings checks
// them, since a finding read at its old size is read past its end. A struct is
// added to D_DESC_LR_STRUCTS at its end, so that each keeps its place.

// 4.1    D_DESC_LR_STRUCTS
//------------------------------------------------------------------------------
// D_DESC_LR_STRUCTS
//   x-macro: each public struct of this header D_DESC_LR_CHECK compares, a row
// each: _X(name), in order.
#define D_DESC_LR_STRUCTS(_X)                                                  \
    _X(dj_desc_lr_finding)                                                     \
    _X(dj_desc_lr_counts)

// 4.2    D_DESC_LR_CHECK
//------------------------------------------------------------------------------
// D_DESC_LR_CHECK
//   macro: how many of this header's public structs the host's headers give
// another size than the library's; 0 when none, -1 where their lists differ.
#define D_DESC_LR_CHECK()                                                      \
    d_desc_lr_check_sizes(NULL,                                                \
                          0u,                                                  \
                          D_DESC_LR_STRUCTS(D_DESC_SIZE_OF) (size_t)0)

// 4.3    D_DESC_LR_CHECK_WHY
//------------------------------------------------------------------------------
// D_DESC_LR_CHECK_WHY
//   macro: D_DESC_LR_CHECK, the structs that differ named in _why.
#define D_DESC_LR_CHECK_WHY(_why, _capacity)                                   \
    d_desc_lr_check_sizes((_why),                                              \
                          (_capacity),                                         \
                          D_DESC_LR_STRUCTS(D_DESC_SIZE_OF) (size_t)0)

// 4.4    d_desc_lr_check_sizes
//------------------------------------------------------------------------------
/**
 * @brief Compares a host's sizes of this header's public structs with the
 *        library's (DS157 A): D_DESC_LR_CHECK and D_DESC_LR_CHECK_WHY call
 *        it, as d_desc_check_sizes compares desc_session.h's.
 *
 * @param[out] _why       where to name each struct that differs, with both
 *                        sizes; may be `NULL` when _capacity is 0.
 * @param[in]  _capacity  _why's size in bytes.
 * @param[in]  ...        the host's sizes, as size_t, in D_DESC_LR_STRUCTS'
 *                        order, then (size_t)0.
 * @return how many differ; 0 when none; -1 where the host's list is longer or
 *         shorter than the library's.
 */
int
d_desc_lr_check_sizes(
    char*  _why,
    size_t _capacity,
    ...
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_LR_H
