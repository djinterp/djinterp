/*******************************************************************************
* djinterp [option]                                     option_override_common.h
*
* The merge engine: two sets in, one set out, under a policy. Tier 0. Both
* languages compile it; cpp/option/option_override.hpp is a separate
* implementation of the same engine over types, and does not use it.
*
* The walk is the same walk in both languages.
*   `option_override.hpp` states the engine in three lines, and they are
* language-neutral:
*
*     for each option in A:
*         if its key is in B  ->  policy.on_both(A_opt, B_opt)
*         else                ->  policy.on_base_only(A_opt)
*     for each option in B whose key is not in A:
*                             ->  policy.on_delta_only(B_opt)
*
*   That is a fold over two flat sequences with a policy parameter. C++ runs it
* at translation time over types; C runs it at run time over cells. Phase is
* not semantics - the answer is the same set either way, and the differential
* test is over the answer.
*
* A policy is a dictionary.
*   The C++ policy is a type with three nested template aliases. Its C image is
* the standard dictionary encoding: a struct of function pointers plus a
* context. This is exactly what functional_types.tex prescribes for a protocol
* at kind `*`, and it is mechanical rather than clever - there is no higher-
* kinded structure here to lose.
*
* The laziness is free in C, and that is the point.
*   The C++ engine carries a `lazy_delta_only` SFINAE wrapper whose only job is
* to stop `on_delta_only` being instantiated for keys that are not actually
* delta-only - otherwise `strict`'s static_assert fires for every key, and the
* policy concept probe fires it again. None of that machinery has a C analogue,
* because a C loop calls a function pointer only when it reaches the branch
* that calls it. The elaborate half of the C++ header is notation for an
* eagerness problem C does not have. Recording this is worth more than the code
* it saves: it is the clearest small example in the subframework of the
* framework's central claim, and a reader who does not know it will look for
* the missing laziness and conclude the C side is incomplete.
*
* What has no C form, and correctly so.
*   `DArgUnionDelta` merges two options' arg packs - it concatenates types.
* Args are opaque types that carry no runtime bytes, so they do not survive
* lowering and there is nothing in C for the policy to concatenate. Per goal
* 11 this is declared C++-only rather than approximated: an approximation would
* be a second implementation of an object the core does not contain. The same
* reasoning retires `merge_args_union` from the shared surface.
*   What does survive lowering is the value, and `d_option_policy_replace`
* takes the delta's value. That is the operation a C caller wanted.
*
* The strict policy errors rather than asserting.
*   C++ `DStrictSubset` fires a static_assert on an extension, which is a
// `-D_OPTION_STATUS_POLICY_REJECTED`, and the engine stops and reports
// it. Keeping verdicts non-negative and errors negative means one
// comparison distinguishes them, and no verdict can collide with a status.
* formal, so it lands in the formal status range and a caller can tell it from
* a full buffer. Same invariant, different enforcement tier, per goal 2.
*
* HOW TO USE
* ----------
*   Include option_override.h rather than this header. A policy is three hooks;
* d_option_policy_replace, _keep, _subset, _strict and _filter make the named
* ones, and d_option_merge_mode_policy the one a merge mode names.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/option/option_override_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VERDICT
    -----------
2.  THE POLICY DICTIONARY
    ---------------------
3.  THE NAMED POLICIES
    ------------------
4.  MERGE MODES
    -----------
5.  THE ALGEBRAIC LAWS
    ------------------
6.  THE ENGINE
    ----------
*/

#ifndef DJINTERP_C_OPTION_OVERRIDE_COMMON_H
#define DJINTERP_C_OPTION_OVERRIDE_COMMON_H 1

// djinterp
#include "../djinterp.h"          // framework root
#include "./option_common.h"      // struct dj_option, fn_option_project
#include "./option_set_common.h"  // struct dj_option_set
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE VERDICT
//==============================================================================

// D_OPTION_KEEP
//   constant: the policy produced an option; append it to the result. The hook
// has written `_out` and, when the option carries a value, `_out_value`.
#define D_OPTION_KEEP       ((int32_t)0)

// D_OPTION_DROP
//   constant: the policy filtered this position out. The C++ image is the
// `dropped` sentinel, and it means the same thing: no error, no output.
#define D_OPTION_DROP       ((int32_t)1)

// D_OPTION_VERDICT_IS_ERROR
//   macro: whether a verdict is an error.
//   Any NEGATIVE return is a status from option_common.h section I, negated.
// A policy that refuses an input - `strict` meeting an extension - returns
// `-D_OPTION_STATUS_POLICY_REJECTED`, and the engine stops and reports it.
// Keeping verdicts non-negative and errors negative means one comparison
// distinguishes them, and no verdict can ever collide with a status.
#define D_OPTION_VERDICT_IS_ERROR(v)    ((int32_t)(v) < (int32_t)0)

// D_OPTION_VERDICT_STATUS
//   macro: the status an error verdict carries.
#define D_OPTION_VERDICT_STATUS(v)      ((int32_t)(-(int32_t)(v)))


//==============================================================================
// 2.  THE POLICY DICTIONARY
//==============================================================================

// fn_option_on_both
//   function pointer: the key appears in BOTH sets. Decide what the result
// holds at that key.
//
//   THE HOOK DOES NOT MOVE BYTES. It writes the winning CELL into `_out` and
// points `*_out_bytes` at that cell's value in its own set; the engine then
// allocates the destination slot and copies. An earlier contract had the hook
// write the bytes into a buffer, which cannot work on a fixed-storage tier:
// the buffer would have to be at least as wide as the widest slot in the set,
// which is not known until the walk is over, and the engine has no allocator
// to grow one. Borrowing a pointer needs no storage at all.
//
//   A policy that SYNTHESISES a value rather than electing one keeps the bytes
// in its own `context` and points `*_out_bytes` there. None of the five named
// policies does; all five elect.
//
//   `*_out_bytes` may be left NULL for a unary cell, and is ignored when the
// verdict is D_OPTION_DROP.
// Note: `_context` may be NULL.
typedef int32_t (*fn_option_on_both)(const struct dj_option* _base,
                                     const unsigned char*   _base_values,
                                     const struct dj_option* _delta,
                                     const unsigned char*   _delta_values,
                                     struct dj_option*       _out,
                                     const void**           _out_bytes,
                                     void*                  _context);

// fn_option_on_base_only
//   function pointer: the key is in the base and not in the delta.
// Note: `_context` may be NULL.
typedef int32_t (*fn_option_on_base_only)(const struct dj_option* _base,
                                          const unsigned char*   _base_values,
                                          struct dj_option*       _out,
                                          const void**           _out_bytes,
                                          void*                  _context);

// fn_option_on_delta_only
//   function pointer: the key is in the delta and not in the base - an
// EXTENSION. Called only for keys that genuinely are one, which is where the
// C++ side needs its SFINAE wrapper and C needs nothing.
// Note: `_context` may be NULL.
typedef int32_t (*fn_option_on_delta_only)(const struct dj_option* _delta,
                                           const unsigned char*   _delta_values,
                                           struct dj_option*       _out,
                                           const void**           _out_bytes,
                                           void*                  _context);

// dj_option_policy
//   struct: the three hooks plus their shared context - the C image of a C++
// override policy. A NULL hook means "drop", so a policy that only cares about
// one branch is three words and two zeroes rather than three stubs.
struct dj_option_policy
{
    fn_option_on_both       on_both;
    fn_option_on_base_only  on_base_only;
    fn_option_on_delta_only on_delta_only;
    void*                   context;
};

/**
 * @brief A policy is usable if at least one hook is non-NULL.
 *
 * @note An all-NULL policy drops everything, which is almost certainly a
 *       mistake rather than an intention, so it is rejected here rather than
 *       silently returning empty.
 *
 * @param[in] _policy  the policy.
 * @return true when a hook is set; false for a null policy.
 */
bool
d_option_policy_is_valid(
    const struct dj_option_policy* _policy
);


//==============================================================================
// 3.  THE NAMED POLICIES
//==============================================================================
//
//   The five policies that lower cleanly, each the exact image of the C++
// alias named beside it. Returned by value from a function rather than exposed
// as a mutable global, so no translation unit can reach in and edit one.

/**
 * @brief The delta wins at shared keys.
 *
 * @note Base-only kept; extensions added. C++ `DOverrideReplace` (=
 *       DKeepDelta). The default, because "add this option" most naturally
 *       means "this option now holds for this key".
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_policy_replace(void);

/**
 * @brief The base wins at shared keys.
 *
 * @note Extensions still added. C++ `DOverrideKeep` (= keep_base).
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_policy_keep(void);

/**
 * @brief The delta wins at shared keys.
 *
 * @note Extensions dropped. C++ `DOverrideSubset` (= DDropExtras).
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_policy_subset(void);

/**
 * @brief The delta wins at shared keys.
 *
 * @note An extension is an error. C++ `DOverrideStrict` (= DStrictSubset),
 *       where it is a static_assert. Here it is
 *       D_OPTION_STATUS_POLICY_REJECTED, which is formal - so a caller
 *       inspecting the range learns the merge was ill-formed rather than
 *       under-provisioned.
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_policy_strict(void);

/**
 * @brief Keep only keys the delta also has - base-only positions dropped,
 *        extensions added.
 *
 * @note C++ `DOverrideFilter` (= DDropUnmatchedBase).
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_policy_filter(void);


//==============================================================================
// 4.  MERGE MODES
//==============================================================================
//
//   The coarse vocabulary the runtime half of option_diff.hpp speaks. It lives
// here rather than with the diff because it selects a POLICY, and a mode that
// named a policy from a different header would be the one place the two
// vocabularies could drift apart.

// D_OPTION_MERGE_OVERWRITE
//   constant: a key both sets hold takes the delta's value.
#define D_OPTION_MERGE_OVERWRITE        ((int32_t)0)

// D_OPTION_MERGE_ADD_NEW_ONLY
//   constant: a key both sets hold keeps the base's value; one mode with
// KEEP_EXISTING.
#define D_OPTION_MERGE_ADD_NEW_ONLY     ((int32_t)1)

// D_OPTION_MERGE_KEEP_EXISTING
//   constant: ADD_NEW_ONLY's other name.
#define D_OPTION_MERGE_KEEP_EXISTING    ((int32_t)1)

/**
 * @brief The policy a merge mode names.
 *
 * @note Overwrite selects replace; ADD_NEW_ONLY and KEEP_EXISTING both select
 *       keep - they are one mode with two spellings, and share a value here so
 *       the two halves cannot disagree about whether they are the same thing.
 *       In every mode extensions are added, matching the runtime merge, which
 *       always inserts new keys.
 *
 * @param[in] _mode  D_OPTION_MERGE_*.
 * @return the policy, by value.
 */
struct dj_option_policy
d_option_merge_mode_policy(
    int32_t _mode
);


//==============================================================================
// 5.  THE ALGEBRAIC LAWS
//==============================================================================
//
//   body-options.tex proves three things about the precedence-resolved union
// `(+)`, and the framework RELIES on all three while recording none of them.
// Goal 1's Conformance law says every claim a .tex makes has a test, so each
// is stated here with the test it owes.
//
//   1. MONOID. "(+) is associative with identity {}, so (option sets, (+), {})
//      form a monoid - non-commutative in general."
//
//          (A (+) B) (+) C  ==  A (+) (B (+) C)
//          {} (+) A  ==  A  ==  A (+) {}
//
//      This is not decoration. `d_option_set_compose` - and the C++ face's
//      `compose_options_t` - is a LEFT FOLD, and a left fold over a binary
//      operator is only well defined because the operator is associative. The
//      property is being leaned on at every call site and was written down
//      nowhere.
//
//   2. COMMUTATIVITY IFF AGREEMENT. "A (+) B == B (+) A if and only if A ~ B."
//
//      The proof is short and worth keeping in view: off the overlap each side
//      is forced to the unique present option, so order cannot matter there;
//      on the overlap A (+) B yields B[k] while B (+) A yields A[k], and those
//      agree for every shared k exactly when A ~ B.
//
//      The practical reading is that `(+)` only ever "elects a winner" on
//      keys where the sets conflict - which is the same sentence as
//      "`u` is the agreement-restricted total of `(+)`" from
//      option_set_common.h section VI, seen from the other side.
//
//   3. NON-COMMUTATIVITY IS A STATED NON-PROPERTY. "non-commutative in
//      general, by the proposition." So the conformance suite must exhibit a
//      pair for which A (+) B != B (+) A, for the same reason it must exhibit
//      the non-transitivity of agreement: to stop a later maintainer
//      "simplifying" the operator into a commutative one and finding that
//      every test still passes.
//
//   These are declared rather than merely commented, so the suite calls a
// function instead of open-coding the property and drifting from it.

/**
 * @brief Whether a set is the monoid identity - the empty set.
 *
 * @note Trivial, and named so the identity law can be asserted against the
 *       document's notion rather than against `count == 0`, which is an
 *       implementation fact that happens to coincide today.
 *
 * @param[in] _set  the set.
 * @return true for the empty set.
 */
bool
d_option_set_is_identity(
    const struct dj_option_set* _set
);

/**
 * @brief Whether `(+)` commutes on this pair - which, by the .tex's
 *        proposition, is exactly whether they agree.
 *
 * @note Implemented as the agreement test rather than by computing both folds
 *       and comparing: the proposition says the two questions are the same
 *       question, so answering it twice would create the possibility of two
 *       answers.
 *
 * @param[in] _lhs      one set.
 * @param[in] _rhs      the other.
 * @param[in] _project  the projection; null for pi = id.
 * @param[in] _compare  the value comparator; null to compare bytes.
 * @param[in] _context  passed to the callbacks.
 * @return true when they agree.
 */
bool
d_option_set_commutes(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
);


//==============================================================================
// 6.  THE ENGINE
//==============================================================================

/**
 * @brief `_out` becomes `_base` overridden by `_delta` under `_policy`.
 *
 * @note Under `d_option_policy_replace` this is exactly the .tex's `(+)`:
 *     K(A (+) B) = K(A) u K(B)
 *     (A (+) B)[k] = B[k] if k in K(B), else A[k]
 * @note The other policies are not `(+)`. They are engine configurations that
 *       answer a different question - keep the base, drop extensions, reject
 *       them - and none of them is claimed to satisfy the laws in section V,
 *       which are stated for `(+)` alone. A conformance test must therefore
 *       instantiate the monoid laws against `d_option_policy_replace` and not
 *       against the engine in general, or it will fail for reasons that are
 *       correct.
 * @note Order is reproducible, not semantic. The result preserves the base's
 *       order for keys the base has, with policy-permitted extensions appended
 *       in the delta's order - so two runs over the same inputs produce the
 *       same representation, which is what a line-by-line diff needs.
 * @note It is not part of the answer. An option set is a set; a permutation of
 *       this result denotes the same object and the .tex's equality says so.
 *       Where a comparison must not see the representation, canonicalise first
 *       - `d_option_set_canon` is the parity law's `canon` and exists for
 *       exactly this.
 * @note `_out` must be distinct from both inputs - merging in place would have
 *       the walk reading cells it has already rewritten. Aliasing is rejected
 *       with D_OPTION_STATUS_INVALID_ARGUMENT rather than diagnosed by the
 *       caller later.
 * @note On success the result carries the number of options written. A policy
 *       error is returned as-is, so `strict` meeting an extension surfaces as
 *       D_OPTION_STATUS_POLICY_REJECTED and not as a generic failure.
 *
 * @param[out] _out     the result; neither input.
 * @param[in]  _base    the base set.
 * @param[in]  _delta   the delta set.
 * @param[in]  _policy  the policy.
 * @return the output's count; a hook's error status; CAPACITY or
 *         VALUE_CAPACITY; INVALID_ARGUMENT for a null argument, an output that
 *         is an input, or a policy with no hook.
 */
struct dj_option_result
d_option_set_override(
    struct dj_option_set*          _out,
    const struct dj_option_set*    _base,
    const struct dj_option_set*    _delta,
    const struct dj_option_policy* _policy
);

/**
 * @brief Fold `_delta` into `_target` in place under a merge mode.
 *
 * @note This is the runtime shape the C++ Part B `option_merge` had, and it is
 *       deliberately kept alongside the engine rather than derived from it: an
 *       in-place merge over a mode needs no output set and no second buffer,
 *       which is what makes it usable on a fixed-storage tier. Returns the
 *       number of entries inserted or modified.
 *
 * @param[in,out] _target  the set merged into.
 * @param[in]     _delta   the delta set.
 * @param[in]     _mode    D_OPTION_MERGE_*.
 * @return the number of entries inserted or assigned, which under
 *         KEEP_EXISTING counts only insertions; VALUE_TYPE_MISMATCH for a
 *         shared key of another width under OVERWRITE; CAPACITY or
 *         VALUE_CAPACITY; INVALID_ARGUMENT for a null set or a target that is
 *         the delta.
 */
struct dj_option_result
d_option_set_merge(
    struct dj_option_set*       _target,
    const struct dj_option_set* _delta,
    int32_t                     _mode
);

/**
 * @brief Left fold of `_count` deltas into `_base` under one policy - the C++
 *        `with_options_t` / `compose_options_t` family lowered.
 *
 * @note Composition is repeated override, so this is a loop and not a second
 *       engine. It needs one scratch set because each step's output is the
 *       next step's base; `_scratch` must have the same capacity as `_out` and
 *       the two are swapped between rounds.
 *
 * @param[out]    _out      the result.
 * @param[in,out] _scratch  a second set of the same room, the fold's other
 *                          side.
 * @param[in]     _base     the base set.
 * @param[in]     _deltas   the deltas, in order; a null one is skipped.
 * @param[in]     _count    how many.
 * @param[in]     _policy   the policy.
 * @return the output's count, or the first step's failure; INVALID_ARGUMENT
 *         for a null argument.
 */
struct dj_option_result
d_option_set_compose(
    struct dj_option_set*          _out,
    struct dj_option_set*          _scratch,
    const struct dj_option_set*    _base,
    const struct dj_option_set**   _deltas,
    uint32_t                       _count,
    const struct dj_option_policy* _policy
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_OPTION_OVERRIDE_COMMON_H
