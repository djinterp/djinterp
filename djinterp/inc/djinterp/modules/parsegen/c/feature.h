/*******************************************************************************
* djinterp [parsegen]                                                  feature.h
*
* What a grammar uses, and what a stage can cope with, as one 64-bit mask.
*   This is the vocabulary that keeps four notations times N parser families
* from being an N-by-M problem. A frontend reports what the grammar it read
* actually USES. A family declares what it SUPPORTS. A pass declares what it
* consumes and what it introduces. Selection is then set arithmetic on one
* word, and a stage added later is a row of declarations rather than an edit
* to whatever chose between the existing ones.
*
*   THE ONE THAT MATTERS MOST. D_PARSEGEN_ORDERED_CHOICE and
* D_PARSEGEN_UNORDERED_CHOICE are separate bits and neither is a default.
* PEG's `|` commits to the first alternative that matches; BNF's does not.
* Collapsing them at the grammar level would silently change which language a
* grammar denotes, and the damage would show up as a wrong parse rather than
* as an error. A pass may lower unordered to ordered, but only where the
* alternatives' first sets are disjoint - which is a proof obligation, and
* exactly the kind of thing a feature bit makes it possible to state.
*
*   A BIT IS VOCABULARY, NOT A PROMISE. Naming a feature here says the concept
* has a stable name, not that anything implements it. Whether a given pipeline
* can handle a grammar is answered by querying the registry, never by reading
* this list.
*
*   Requires: parsegen/c/parsegen.h (subsystem umbrella).
*
* HOW TO USE
* ----------
*   Combine the D_PARSEGEN_* bits into a dj_parsegen_features mask, and compare
* masks with d_parsegen_features_has, d_parsegen_features_any and
* d_parsegen_features_missing. d_parsegen_feature_name names one bit and
* d_parsegen_features_render writes a mask, for diagnostics.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A mask is a value.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header declares only where the
* build has a 64-bit integer (INT64_MAX); elsewhere it compiles to nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/feature.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VOCABULARY
    --------------
    1.  The mask
         1.  dj_parsegen_features
         2.  D_PARSEGEN_FEATURE_NONE
    2.  Grammar shape
         1.  Choice and repetition
              1.  D_PARSEGEN_ORDERED_CHOICE
              2.  D_PARSEGEN_UNORDERED_CHOICE
              3.  D_PARSEGEN_BOUNDED_REPEAT
              4.  D_PARSEGEN_EMPTY_PRODUCTION
         2.  Recursion and predicates
              1.  D_PARSEGEN_LEFT_RECURSION
              2.  D_PARSEGEN_SYNTACTIC_PREDICATE
              3.  D_PARSEGEN_PRECEDENCE
              4.  D_PARSEGEN_RULE_PARAMETERS
    3.  Grammar content
         1.  Terminals
              1.  D_PARSEGEN_CHARACTER_CLASS
              2.  D_PARSEGEN_LITERAL_STRING
              3.  D_PARSEGEN_CASE_INSENSITIVE
              4.  D_PARSEGEN_UNICODE
         2.  Semantics
              1.  D_PARSEGEN_CAPTURE
              2.  D_PARSEGEN_HOST_ACTION
              3.  D_PARSEGEN_ERROR_RECOVERY
    4.  Input and outcome
         1.  Subject
              1.  D_PARSEGEN_TOKEN_STREAM
              2.  D_PARSEGEN_INDENTATION
              3.  D_PARSEGEN_LOOKAHEAD_K
         2.  Result
              1.  D_PARSEGEN_AMBIGUITY
              2.  D_PARSEGEN_MEMOIZATION
              3.  D_PARSEGEN_INCREMENTAL
    5.  Reserved range
         1.  D_PARSEGEN_FEATURE_USER
         2.  D_PARSEGEN_FEATURE_COUNT
2.  OPERATIONS
    ----------
    1.  Set arithmetic
    2.  Naming
*/

#ifndef DJINTERP_C_PARSEGEN_FEATURE_H
#define DJINTERP_C_PARSEGEN_FEATURE_H 1

// std
#include <stddef.h>      // size_t
// djinterp
#include "./parsegen.h"  // subsystem umbrella
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE VOCABULARY
//==============================================================================

// 1.1    The mask
//------------------------------------------------------------------------------
// 1.1.1
// dj_parsegen_features
//   type: a set of capability bits. One word, so every question selection asks
// - does this stage reject anything this grammar uses, does it get everything
// it needs - is two instructions.
typedef uint64_t dj_parsegen_features;

// 1.1.2
// D_PARSEGEN_FEATURE_NONE
//   constant: the empty set.
#define D_PARSEGEN_FEATURE_NONE         ((dj_parsegen_features)0)

// 1.2    Grammar shape
//------------------------------------------------------------------------------
// 1.2.1
// Choice and repetition
//   constant: how alternatives and repetition are written and what they mean.

// 1.2.1.1
// D_PARSEGEN_ORDERED_CHOICE
//   constant: alternatives are tried in order and the first that
// matches wins, as PEG's `/`.
#define D_PARSEGEN_ORDERED_CHOICE       ((dj_parsegen_features)1 << 0)

// 1.2.1.2
// D_PARSEGEN_UNORDERED_CHOICE
//   constant: every alternative that matches stands, as BNF's `|`.
#define D_PARSEGEN_UNORDERED_CHOICE     ((dj_parsegen_features)1 << 1)

// 1.2.1.3
// D_PARSEGEN_BOUNDED_REPEAT
//   constant: repetition with counted bounds, as ABNF's `2*5`.
#define D_PARSEGEN_BOUNDED_REPEAT       ((dj_parsegen_features)1 << 2)

// 1.2.1.4
// D_PARSEGEN_EMPTY_PRODUCTION
//   constant: a rule or alternative may match the empty string.
#define D_PARSEGEN_EMPTY_PRODUCTION     ((dj_parsegen_features)1 << 3)

// 1.2.2
// Recursion and predicates
//   constant: the structural properties that decide which families can run a
// grammar at all.

// 1.2.2.1
// D_PARSEGEN_LEFT_RECURSION
//   constant: a rule may derive itself at its own left edge.
#define D_PARSEGEN_LEFT_RECURSION       ((dj_parsegen_features)1 << 4)

// 1.2.2.2
// D_PARSEGEN_SYNTACTIC_PREDICATE
//   constant: a lookahead test that consumes nothing, as PEG's
// `&` and `!`.
#define D_PARSEGEN_SYNTACTIC_PREDICATE  ((dj_parsegen_features)1 << 5)

// 1.2.2.3
// D_PARSEGEN_PRECEDENCE
//   constant: precedence and associativity are declared rather than
// written into the rules.
#define D_PARSEGEN_PRECEDENCE           ((dj_parsegen_features)1 << 6)

// 1.2.2.4
// D_PARSEGEN_RULE_PARAMETERS
//   constant: rules take arguments.
#define D_PARSEGEN_RULE_PARAMETERS      ((dj_parsegen_features)1 << 7)

// 1.3    Grammar content
//------------------------------------------------------------------------------
// 1.3.1
// Terminals
//   constant: what a grammar may write where a single symbol is expected.

// 1.3.1.1
// D_PARSEGEN_CHARACTER_CLASS
//   constant: a set of characters matched as one symbol.
#define D_PARSEGEN_CHARACTER_CLASS      ((dj_parsegen_features)1 << 8)

// 1.3.1.2
// D_PARSEGEN_LITERAL_STRING
//   constant: a run of characters matched as written.
#define D_PARSEGEN_LITERAL_STRING       ((dj_parsegen_features)1 << 9)

// 1.3.1.3
// D_PARSEGEN_CASE_INSENSITIVE
//   constant: letters match in either case.
#define D_PARSEGEN_CASE_INSENSITIVE     ((dj_parsegen_features)1 << 10)

// 1.3.1.4
// D_PARSEGEN_UNICODE
//   constant: code points past ASCII, read as UTF-8.
#define D_PARSEGEN_UNICODE              ((dj_parsegen_features)1 << 11)

// 1.3.2
// Semantics
//   constant: what a grammar attaches to a match beyond the match itself.

// 1.3.2.1
// D_PARSEGEN_CAPTURE
//   constant: a match is kept as a node of the result.
#define D_PARSEGEN_CAPTURE              ((dj_parsegen_features)1 << 12)

// 1.3.2.2
// D_PARSEGEN_HOST_ACTION
//   constant: host code runs when a match is made.
#define D_PARSEGEN_HOST_ACTION          ((dj_parsegen_features)1 << 13)

// 1.3.2.3
// D_PARSEGEN_ERROR_RECOVERY
//   constant: the grammar says how a parse resumes after an error.
#define D_PARSEGEN_ERROR_RECOVERY       ((dj_parsegen_features)1 << 14)

// 1.4    Input and outcome
//------------------------------------------------------------------------------
// 1.4.1
// Subject
//   constant: what the grammar is written over, and how far ahead a decision
// may need to look.

// 1.4.1.1
// D_PARSEGEN_TOKEN_STREAM
//   constant: the grammar is written over tokens rather than
// characters.
#define D_PARSEGEN_TOKEN_STREAM         ((dj_parsegen_features)1 << 16)

// 1.4.1.2
// D_PARSEGEN_INDENTATION
//   constant: indentation carries structure.
#define D_PARSEGEN_INDENTATION          ((dj_parsegen_features)1 << 17)

// 1.4.1.3
// D_PARSEGEN_LOOKAHEAD_K
//   constant: a decision may need more than one symbol of lookahead.
#define D_PARSEGEN_LOOKAHEAD_K          ((dj_parsegen_features)1 << 18)

// 1.4.2
// Result
//   constant: what the parser is expected to produce.

// 1.4.2.1
// D_PARSEGEN_AMBIGUITY
//   constant: the result holds every parse of an ambiguous input,
// not one.
#define D_PARSEGEN_AMBIGUITY            ((dj_parsegen_features)1 << 20)

// 1.4.2.2
// D_PARSEGEN_MEMOIZATION
//   constant: results are kept per position, so none is computed
// twice.
#define D_PARSEGEN_MEMOIZATION          ((dj_parsegen_features)1 << 21)

// 1.4.2.3
// D_PARSEGEN_INCREMENTAL
//   constant: a reparse redoes only the part of the input that
// changed.
#define D_PARSEGEN_INCREMENTAL          ((dj_parsegen_features)1 << 22)

// 1.5    Reserved range
//------------------------------------------------------------------------------
// 1.5.1
// D_PARSEGEN_FEATURE_USER
//   constant: the first bit djinterp will never claim. An application or an
// out-of-tree stage numbers its own capabilities upward from here, so adding
// one never collides with a framework bit added later.
#define D_PARSEGEN_FEATURE_USER         ((dj_parsegen_features)1 << 48)

// 1.5.2
// D_PARSEGEN_FEATURE_COUNT
//   constant: how many bits this level names, which bounds a rendering loop.
#define D_PARSEGEN_FEATURE_COUNT        64u


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Set arithmetic
//------------------------------------------------------------------------------
/**
 * @brief Whether a set contains every bit of another.
 *
 * @param[in] _set       the set to query.
 * @param[in] _required  the bits to look for; the empty set is always present.
 * @return 1 if every required bit is set; 0 otherwise.
 */
D_INLINE
int
d_parsegen_features_has(
    dj_parsegen_features _set,
    dj_parsegen_features _required
)
{
    return ((_set & _required) == _required) ? 1 : 0;
}

/**
 * @brief Whether a set shares any bit with another.
 *
 * @note This is the rejection test: a stage cannot run a grammar when the
 *       grammar uses anything the stage rejects.
 *
 * @param[in] _set    the set to query.
 * @param[in] _probe  the bits to look for.
 * @return 1 if any probed bit is set; 0 otherwise.
 */
D_INLINE
int
d_parsegen_features_any(
    dj_parsegen_features _set,
    dj_parsegen_features _probe
)
{
    return ((_set & _probe) != 0u) ? 1 : 0;
}

/**
 * @brief The bits a set requires that another does not supply.
 *
 * @note Not merely a predicate: this is what a diagnostic prints when a stage
 *       cannot be used, so the reader is told which capability is absent rather
 *       than that something, somewhere, did not line up.
 *
 * @param[in] _available  the bits that are present.
 * @param[in] _required   the bits that are needed.
 * @return The required bits that are absent; the empty set when none are.
 */
D_INLINE
dj_parsegen_features
d_parsegen_features_missing(
    dj_parsegen_features _available,
    dj_parsegen_features _required
)
{
    return _required & ~_available;
}

// 2.2    Naming
//------------------------------------------------------------------------------
//   every diagnostic about capability has to name one, so the names live here
// beside the bits rather than in whatever reported the problem.
/**
 * @brief The name of one capability bit.
 *
 * @note Indexed by bit position rather than by mask, so the table is a flat
 *       array and a gap in the numbering reads as the empty string rather than
 *       as a wrong name.
 *
 * @param[in] _bit  the bit position, from 0 to 63.
 * @return The name, or "" for a position this level does not name. Never NULL.
 */
const char*
d_parsegen_feature_name(
    unsigned _bit
);

/**
 * @brief Writes a capability set as its named bits, separated by `|`.
 *
 * @param[in]  _set   the set to render.
 * @param[out] _out   the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size  the size of _out in bytes, including the terminator.
 * @return The number of characters the full rendering would occupy, excluding
 *         the terminator - so a return of _size or more means the output was
 *         truncated.
 */
size_t
d_parsegen_features_render(
    dj_parsegen_features _set,
    char*                _out,
    size_t               _size
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_FEATURE_H
