/*******************************************************************************
* djinterp [tools]                                                      daudit.h
*
* Repair audit:
*   Every repair states what it claims to change, and this file checks the
* claim against the line before and the line after, independently of the code
* that produced it.  A repair whose result does not match its claim is not
* written.  The check runs before the write, not after, so a wrong repair
* never reaches the file.
*   It exists because convergence is not correctness.  In the session that
* built this tool, a clean check and an idempotent fix both endorsed
* corrupted files; only an audit of what each changed line was allowed to
* become caught them.  That audit was a script run by hand afterwards.  This
* is the same audit as a gate the fixer cannot pass without.
*
* HOW TO USE
* ----------
*   A fixer states what a repair claims to change, as a dj_audit_claim, and asks
* before it writes the line:
*     if (!d_audit_verify(before, after, &claim, &reason))
*     {
*         // refused: the repair is not written; reason says why
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Each claim names its own
* kind.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/daudit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Enumerations
         1.  dj_audit_kind
    2.  Records
         1.  dj_audit_claim
2.  OPERATIONS
    ----------
    1.  Verification
*/

#ifndef DJINTERP_TOOLS_DAWK_DAUDIT_H
#define DJINTERP_TOOLS_DAWK_DAUDIT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// dj_audit_kind
//   enum: what a repair is allowed to change.
enum dj_audit_kind
{
    D_AUDIT_GEOMETRY = 0,  // whitespace only; every non-blank run identical
    D_AUDIT_FILL,          // a rule's fill run resized; nothing else changes
    D_AUDIT_SUBSTITUTE,    // one run replaced by a stated value
    D_AUDIT_SWAP,          // two runs exchanged
    D_AUDIT_INSERT         // a stated text placed at a point
};

// 1.2    Records
//------------------------------------------------------------------------------
// 1.2.1
// dj_audit_claim
//   struct: a repair's statement of what it changed.  `expect` is the text
// the repair believed sat at `head` for `run` bytes; checking it against the
// line on disk is what catches a node whose geometry has gone stale.
struct dj_audit_claim
{
    enum dj_audit_kind kind;
    size_t             head;      // 0-based start of the run
    size_t             run;       // its length on the line before
    const char*        expect;    // what the run should read; NULL to skip
    const char*        value;     // SUBSTITUTE / INSERT: the new text
    size_t             head2;     // SWAP: the second run
    size_t             run2;
    const char*        expect2;

    bool replaces;  // INSERT: discards a single-word block comment
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Verification
//------------------------------------------------------------------------------
// D_AUDIT_ENABLED
//   constant: 1 where the repair audit runs, 0 where D_AUDIT_DISABLED
// compiles it out, as the fault gate's unaudited checker does. A caller tests
// it at run time, (D_AUDIT_ENABLED) && (!d_audit_verify(...)), so that its
// code is the same, and compiles, in both builds.
#ifndef D_AUDIT_DISABLED
    #define D_AUDIT_ENABLED 1
#else
    #define D_AUDIT_ENABLED 0
#endif  // D_AUDIT_DISABLED

/**
 * @brief Checks a repair against what it claims to have done: the line before
 *        it, the line after it, and the claim must agree.
 *
 * @param[in]  _before      the line before the repair.
 * @param[in]  _after       the line after it.
 * @param[in]  _claim       what the repair claims: its kind, the run it changed
 *                          and what that run held.
 * @param[out] _out_reason  receives why the repair was refused, or NULL when it
 *                          was accepted; may be NULL.
 * @return true when the repair did only what it claims; false otherwise.
 */
bool
d_audit_verify(
    const char*                  _before,
    const char*                  _after,
    const struct dj_audit_claim* _claim,
    const char**                 _out_reason
);


#endif  // DJINTERP_TOOLS_DAWK_DAUDIT_H
