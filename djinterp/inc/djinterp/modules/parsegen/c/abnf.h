/*******************************************************************************
* djinterp [parsegen]                                                     abnf.h
*
* ABNF (RFC 5234, with RFC 7405's %s and %i) into the neutral grammar, and
* readers that run a spec over bytes.
*
*   THE FRONTEND. A spec's rules become the grammar's rules: `=` defines
* one and `=/` adds alternatives to it, so several specs compose into one
* grammar, each its own source. Alternation is unordered choice, as ABNF
* means it; concatenation, repetition with bounds, optional, groups,
* case-insensitive and case-sensitive strings, numeric values, ranges and
* dotted concatenations are read; comments are skipped. Rule names are
* case-insensitive, so the grammar names each rule in lower case. Prose
* values (`<...>`) are refused, since nothing can run them. RFC 5234's core
* rules (Appendix B) are predefined: one a spec names and does not define is
* added, as ABNF, under the source "abnf-core".
*
*   CODE POINTS. A numeric value names a Unicode code point, and the
* grammar stays over bytes: a value past 0x7F is its UTF-8 bytes, and a range
* is compiled into the byte sequences of well-formed UTF-8 for exactly its
* code points - no surrogates, no overlong forms. D_PARSEGEN_ABNF_BYTES reads
* values as bytes instead, for specs of binary formats.
*
*   CHECKS. Once its specs are read, d_parsegen_abnf_finish reports
* every rule named and never defined, every rule the first does not reach,
* every rule that reaches itself before reading anything (analysis's note),
* and every rule that derives itself outright (a warning: such a spec has
* infinitely many parses of what it matches). A rule two specs define must
* be defined the same way in each.
*
*   READERS. A reader is a spec's tables, run by the generalized
* parser over the lattice of an input's bytes, so it means exactly what the
* spec means: unordered choice, empty matches and the whole input matched,
* on every context-free spec. Its output is a tree of the rules matched,
* each with its byte span - every named rule, or those the caller lists. An
* input the spec allows two ways is an error at the span where the readings
* part, unless the caller asks for the best derivation.
* When the input does not match, the result gives the furthest byte reached,
* its line and column, and what could have come there.
*
*   CONFLICTS. d_parsegen_abnf_conflicts runs the LR conflict report
* over a spec, with counterexamples, so ambiguity is found when a spec
* is written; a spec meant to be read one way declares none.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/grammar.h, parsegen/c/glr.h, parsegen/c/stage.h,
* memory/arena.h.
*
* HOW TO USE
* ----------
*   Read each spec into one grammar with d_parsegen_abnf_read, then call
* d_parsegen_abnf_finish to add the core rules the specs named and run the
* checks. To read input by a spec, make a reader with
* d_parsegen_abnf_reader_build and run it over bytes with d_parsegen_abnf_parse;
* d_parsegen_abnf_match_name names a match's rule. d_parsegen_abnf_conflicts
* reports a spec's conflicts while it is written, and d_parsegen_abnf_stage is
* the frontend as a stage to register.
*
* OPTIONS
* -------
*   dj_parsegen_abnf_options: D_PARSEGEN_ABNF_BYTES reads numeric values as
* bytes, D_PARSEGEN_ABNF_OPEN lets a later spec add to a rule, and
* D_PARSEGEN_ABNF_NO_CORE leaves the core rules out; max_rules and max_name cap
* a grammar's rules and a rule name's length, 0 for the default. A parse takes
* D_PARSEGEN_ABNF_BEST to read an ambiguous input as its best derivation, and
* glr.h's parse options.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_ABNF_DEFAULT_RULES and D_PARSEGEN_ABNF_DEFAULT_NAME are the caps
* a zero selects, each overridable before this header is included. The header
* declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/abnf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FRONTEND
    ------------
    1.  Options
         1.  Reading flags
              1.  D_PARSEGEN_ABNF_BYTES
              2.  D_PARSEGEN_ABNF_OPEN
              3.  D_PARSEGEN_ABNF_NO_CORE
         2.  dj_parsegen_abnf_options
         3.  Default caps
              1.  D_PARSEGEN_ABNF_DEFAULT_RULES
              2.  D_PARSEGEN_ABNF_DEFAULT_NAME
    2.  Diagnostic codes
         1.  dj_parsegen_abnf_diag
2.  READERS
    -------
    1.  dj_parsegen_abnf_reader
         1.  D_PARSEGEN_ABNF_BEST
         2.  dj_parsegen_abnf_reader
    2.  dj_parsegen_abnf_match
        dj_parsegen_abnf_result
         1.  dj_parsegen_abnf_match
         2.  dj_parsegen_abnf_status
         3.  dj_parsegen_abnf_result
3.  OPERATIONS
    ----------
    1.  Reading specs
    2.  Code points
    3.  Readers
    4.  The frontend, as a stage
*/

#ifndef DJINTERP_C_PARSEGEN_ABNF_H
#define DJINTERP_C_PARSEGEN_ABNF_H 1

// std
#include <stddef.h>               // size_t
// djinterp
#include "./glr.h"                // the parser a reader runs
#include "./grammar.h"            // the grammar a spec is read into
#include "./stage.h"              // the frontend's operations table
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE FRONTEND
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// Reading flags
//   flag: what an options struct's `flags` may hold.

// 1.1.1.1
// D_PARSEGEN_ABNF_BYTES
//   flag: numeric values are bytes, at most 0xFF, rather than code points.
#define D_PARSEGEN_ABNF_BYTES           0x0001u

// 1.1.1.2
// D_PARSEGEN_ABNF_OPEN
//   flag: the rules a spec defines are open: a later spec may add to them
// with `=/`. Without it, only the spec that defined a rule may.
#define D_PARSEGEN_ABNF_OPEN            0x0002u

// 1.1.1.3
// D_PARSEGEN_ABNF_NO_CORE
//   flag: the core rules are not predefined.
#define D_PARSEGEN_ABNF_NO_CORE         0x0004u

// 1.1.2
// dj_parsegen_abnf_options
//   struct: how specs are read; a zeroed struct reads code points, closed
// rules, with the core rules and the default caps. Each cap is a parameter:
// the rules a grammar may have, and a rule name's length.
struct dj_parsegen_abnf_options
{
    uint32_t flags;
    uint32_t max_rules;
    uint32_t max_name;
    uint32_t reserved;
};

// 1.1.3
// Default caps
//   constant: the caps a zero selects, each overridable before this header is
// included.

// 1.1.3.1
// D_PARSEGEN_ABNF_DEFAULT_RULES
//   constant: the most rules a grammar read from specs may have.
#ifndef D_PARSEGEN_ABNF_DEFAULT_RULES
#   define D_PARSEGEN_ABNF_DEFAULT_RULES        65536u
#endif  // D_PARSEGEN_ABNF_DEFAULT_RULES

// 1.1.3.2
// D_PARSEGEN_ABNF_DEFAULT_NAME
//   constant: the longest a rule's name may be, in bytes.
#ifndef D_PARSEGEN_ABNF_DEFAULT_NAME
#   define D_PARSEGEN_ABNF_DEFAULT_NAME         256u
#endif  // D_PARSEGEN_ABNF_DEFAULT_NAME

// 1.2    Diagnostic codes
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_abnf_diag
//   enum: what the frontend and its readers report, under
// D_PARSEGEN_DIAG_DOMAIN_FRONTEND. Append-only.
enum dj_parsegen_abnf_diag
{
    D_PARSEGEN_DIAG_ABNF_SYNTAX      = 0,
    D_PARSEGEN_DIAG_ABNF_PROSE       = 1,
    D_PARSEGEN_DIAG_ABNF_VALUE       = 2,
    D_PARSEGEN_DIAG_ABNF_UNDEFINED   = 3,
    D_PARSEGEN_DIAG_ABNF_CYCLE       = 4,
    D_PARSEGEN_DIAG_ABNF_LIMIT       = 5,
    D_PARSEGEN_DIAG_ABNF_NO_MATCH    = 6,
    D_PARSEGEN_DIAG_ABNF_AMBIGUOUS   = 7,
    D_PARSEGEN_DIAG_ABNF_NO_MEMORY   = 8,
    D_PARSEGEN_DIAG_ABNF_BAD_RULE    = 9
};


//==============================================================================
// 2.  READERS
//==============================================================================

// 2.1    dj_parsegen_abnf_reader
//------------------------------------------------------------------------------
// 2.1.1
// D_PARSEGEN_ABNF_BEST
//   flag: for a parse, an input the spec allows two or more ways is read as
// its best derivation, MATCHED. Without it, two or more trees are an error,
// AMBIGUOUS, at the span where they part.
#define D_PARSEGEN_ABNF_BEST            0x0001u

// 2.1.2
// dj_parsegen_abnf_reader
//   struct: a spec made runnable: its tables, and which of their symbols a
// tree reports - a byte per symbol. Read-only once built, so any number of
// parses may share one; it lives in the arena it was built in.
struct dj_parsegen_abnf_reader
{
    const struct dj_parsegen_tables* tables;
    const unsigned char*             report;
};

// 2.2    dj_parsegen_abnf_match, dj_parsegen_abnf_result
//------------------------------------------------------------------------------
// 2.2.1
// dj_parsegen_abnf_match
//   struct: one rule matched: its symbol in the reader's tables, the bytes
// [start, end) it matched, and the tree's links - its parent, first child
// and next sibling, or D_PARSEGEN_LR_NONE.
struct dj_parsegen_abnf_match
{
    uint32_t symbol;
    uint32_t start;
    uint32_t end;
    uint32_t parent;
    uint32_t first_child;
    uint32_t next;
};

// 2.2.2
// dj_parsegen_abnf_status
//   enum: how a reading ended.
enum dj_parsegen_abnf_status
{
    D_PARSEGEN_ABNF_MATCHED   = 0,
    D_PARSEGEN_ABNF_NO_MATCH  = 1,
    D_PARSEGEN_ABNF_AMBIGUOUS = 2,
    D_PARSEGEN_ABNF_LIMIT     = 3
};

// 2.2.3
// dj_parsegen_abnf_result
//   struct: a reading. MATCHED and AMBIGUOUS have a tree, its matches in
// order of start with the root first; AMBIGUOUS has `at` and `length`, where
// the trees part. NO_MATCH has `at`, the furthest byte reached, and
// `expected`, the terminals that could have come there ($end where the input
// could have stopped). `line` and `column` are `at`'s, from 1. `forest` is
// the parse's, for a caller who wants every reading.
struct dj_parsegen_abnf_result
{
    uint32_t                             status;
    uint32_t                             match_count;
    const struct dj_parsegen_abnf_match* matches;
    uint32_t                             at;
    uint32_t                             length;
    uint32_t                             line;
    uint32_t                             column;
    struct dj_parsegen_termset           expected;
    struct dj_parsegen_forest            forest;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 3.1    Reading specs
//------------------------------------------------------------------------------
/**
 * @brief Reads one ABNF spec into a grammar, as a source of it named `_source`:
 *        its rules are defined, or extended with `=/`, and the first rule the
 *        grammar has is its start.
 *
 * Call d_parsegen_abnf_finish once every spec is read.
 *
 * @param[in,out] _grammar  the grammar; may already hold other specs.
 * @param[in]     _text     the spec.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _source   the spec's name, for composition and reports; may be
 *                          NULL.
 * @param[in]     _options  how to read it; may be NULL for the defaults.
 * @param[in,out] _diag     receives every error, with its line and column; may
 *                          be NULL.
 * @return 0 on success; -1 if anything was wrong (reported) - the rules that
 *         were right are in the grammar.
 */
D_NODISCARD
int
d_parsegen_abnf_read(
    struct dj_parsegen_grammar*            _grammar,
    const char*                            _text,
    size_t                                 _length,
    const char*                            _source,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_parse_diag_sink*             _diag
);

/**
 * @brief Checks a grammar once every spec is read into it: adds the core rules
 *        the specs named, then reports every rule named and never defined,
 *        every rule extended and never defined, every rule the first does not
 *        reach, every rule that reaches itself before reading anything, and
 *        every rule that derives itself outright.
 *
 * Leaves the grammar resolved.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _options  as the reads'; NO_CORE leaves the core rules out.
 *                          May be NULL.
 * @param[in,out] _arena    scratch for the checks; may be NULL for one of the
 *                          function's own, made and released here.
 * @param[in,out] _diag     receives what is found; may be NULL.
 * @return 0 if the grammar is usable - warnings and notes aside; -1 otherwise.
 */
D_NODISCARD
int
d_parsegen_abnf_finish(
    struct dj_parsegen_grammar*            _grammar,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_arena*                       _arena,
    struct dj_parse_diag_sink*             _diag
);

// 3.2    Code points
//------------------------------------------------------------------------------
/**
 * @brief A match of the UTF-8 encoding of any scalar value in a range of code
 *        points; surrogates in the range are left out.
 *
 * @param[in,out] _grammar  the grammar the node is built in.
 * @param[in]     _first    the range's first code point.
 * @param[in]     _last     its last; at most 0x10FFFF.
 * @return The node, or D_PARSEGEN_NO_NODE when the range is empty, holds only
 *         surrogates or goes past 0x10FFFF, or the grammar could not grow.
 */
int32_t
d_parsegen_utf8_range(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _first,
    uint32_t                    _last
);

/**
 * @brief A scalar value's UTF-8 bytes.
 *
 * @param[in]  _code_point  the value.
 * @param[out] _out         receives up to four bytes.
 * @return How many bytes; 0 for a surrogate or a value past 0x10FFFF.
 */
uint32_t
d_parsegen_utf8_encode(
    uint32_t       _code_point,
    unsigned char* _out
);

// 3.3    Readers
//------------------------------------------------------------------------------
/**
 * @brief Makes a reader of a spec: its grammar lowered into `_scratch`, and
 *        LALR tables, which the generalized parser runs whatever their
 *        conflicts.
 *
 * Conflicts are not reported here; d_parsegen_abnf_conflicts reports them.
 *
 * @param[in]     _spec         the spec's grammar, finished
 *                              (d_parsegen_abnf_finish).
 * @param[in,out] _scratch      an initialised grammar the spec is lowered into;
 *                              emptied.
 * @param[in]     _starts       the rules a reading may match the whole input
 *                              as, in any case; NULL for the spec's first rule.
 * @param[in]     _start_count  how many.
 * @param[in]     _rules        the rules a tree reports, in any case; NULL for
 *                              every named rule. Captures
 *                              (D_PARSEGEN_RULE_CAPTURE) are reported either
 *                              way.
 * @param[in]     _rule_count   how many.
 * @param[in,out] _arena        where the reader lives.
 * @param[out]    _reader       receives the reader.
 * @param[in,out] _diag         receives what went wrong; may be NULL.
 * @return 0 on success; -1 otherwise (reported).
 */
D_NODISCARD
int
d_parsegen_abnf_reader_build(
    const struct dj_parsegen_grammar* _spec,
    struct dj_parsegen_grammar*       _scratch,
    const char* const*                _starts,
    uint32_t                          _start_count,
    const char* const*                _rules,
    uint32_t                          _rule_count,
    struct dj_arena*                  _arena,
    struct dj_parsegen_abnf_reader*   _reader,
    struct dj_parse_diag_sink*        _diag
);

/**
 * @brief Reads bytes with a reader: the whole input matched as one of the
 *        reader's start rules, by the generalized parser.
 *
 * @param[in]     _reader   the reader.
 * @param[in]     _bytes    the input; may be NULL when `_length` is 0.
 * @param[in]     _length   its length.
 * @param[in]     _flags    D_PARSEGEN_ABNF_BEST, or 0.
 * @param[in]     _options  the parse's caps; may be NULL for the defaults. A
 *                          hook in them runs as with any parse.
 * @param[in,out] _arena    where the reading lives.
 * @param[out]    _result   receives the reading.
 * @param[in,out] _diag     receives a failure to match, an ambiguity unless
 *                          D_PARSEGEN_ABNF_BEST, or a cap reached, each with
 *                          its line and column.
 * @return 0 with the result filled - its status says how the reading went - or
 *         -1 on a bad argument or when the arena refused.
 */
D_NODISCARD
int
d_parsegen_abnf_parse(
    const struct dj_parsegen_abnf_reader*   _reader,
    const void*                             _bytes,
    size_t                                  _length,
    uint32_t                                _flags,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_abnf_result*         _result,
    struct dj_parse_diag_sink*              _diag
);

/**
 * @brief The name of the rule a match is of.
 *
 * @param[in] _reader  the reader.
 * @param[in] _match   the match.
 * @return The name; "" for no match. Never NULL.
 */
const char*
d_parsegen_abnf_match_name(
    const struct dj_parsegen_abnf_reader* _reader,
    const struct dj_parsegen_abnf_match*  _match
);

/**
 * @brief The conflict report over a spec: its IELR tables' conflicts, each with
 *        a counterexample - one derivation, or two that read the same input -
 *        and the spec's declarations honoured.
 *
 * @param[in]     _spec         the spec's grammar, finished.
 * @param[in,out] _scratch      an initialised grammar the spec is lowered into;
 *                              emptied.
 * @param[in]     _starts       as d_parsegen_abnf_reader_build's.
 * @param[in]     _start_count  how many.
 * @param[in,out] _arena        where the tables are made.
 * @param[in,out] _diag         receives the report.
 * @return The number of conflicts no declaration expects, or -1 when the spec
 *         could not be made into tables (reported).
 */
D_NODISCARD
int
d_parsegen_abnf_conflicts(
    const struct dj_parsegen_grammar* _spec,
    struct dj_parsegen_grammar*       _scratch,
    const char* const*                _starts,
    uint32_t                          _start_count,
    struct dj_arena*                  _arena,
    struct dj_parse_diag_sink*        _diag
);

// 3.4    The frontend, as a stage
//------------------------------------------------------------------------------
extern const struct dj_parsegen_frontend_ops dj_parsegen_abnf_ops;

/**
 * @brief The ABNF frontend as a registrable stage: it provides unordered
 *        choice, bounded repetition, strings, classes, case-insensitive
 *        matching and code points, as a spec uses them.
 *
 * @return The stage, its context NULL for the default options.
 */
struct dj_parsegen_stage
d_parsegen_abnf_stage(void);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_ABNF_H
