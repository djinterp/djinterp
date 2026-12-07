/*******************************************************************************
* djinterp [c][test]                                               test_object.h
*
*   The shared test node: type identity, status, a deferred-callable handle,
* and a metadata container.  The verdict is read out of the status, not stored
* beside it.  Compiled by both C and C++.  Step E of the relay, the last leaf
* before the tree.
*
*   What a node is, and what it deliberately is not. test_object.hpp is
* unusually explicit about its own negative space, and every one of those
* decisions survives coalescence unchanged because they are semantic rather than
* notational:
*
*     No unique ID and no depth.  Both are facts of a node's position in the
*     owning tree, not properties of the node.  Structural identity is the
*     node's address - its path from the root - and depth is that path's
*     length; the handler computes and tracks them during the walk.  A node is
*     anonymous.  This is why the parity body for a tree can record a node's
*     path without the node having ever carried one.
*
*     No classification.  Leaf-vs-interior is resolved through a DTestKind set
*     held by the tree.  In isolation the type_id acts as the rank.
*
*     No inline closure.  A node carries a callable ID - a 1-based index into
*     an out-of-line table - and never the thunk.  That is what keeps the node
*     flat, trivially copyable and memcpy-able, and it is the same reason the
*     framework's payload bytes use offsets rather than pointers.
*
*   The metadata container is borrowed rows. This is the one real decision in
* the step, and it is the substrate wall arriving three steps early.
*
*   The C++ default container is DBasicMetadata<> - a std::string-keyed,
* std::vector-backed key/value store.  Its own header specifies the contract:
* a back-insertable sequence of DKvPair rows, lookup by linear scan, keys
* compared with operator==, and get() returning a value-initialised mapped
* type on a miss.  Nothing in that contract requires ownership, ordering, or
* an allocator; it requires a sequence and a scan.
*
*   So the kernel takes the rows as caller-provided storage - the pattern
* step C fixed for the child arrays, and which dj_pack_sink, d_archive_extract
* and counter.h's counters already use - with borrowed const char* keys and
* values.  A miss returns the empty string rather than null, which is what a
* value-initialised std::string is, so the two languages agree about the miss
* case without either one special-casing it.
*
*   What is lost is ownership, and it is lost on purpose. A node cannot own a
* name it computed at runtime until dj_string exists at step J. Every name in a
* suite is a literal in the source, because a suite is a spec and a spec is
* written down - so the bound is knowable, exactly as the child-array bound is.
* When dj_string lands, an owning container becomes one more way to supply the
* rows and nothing in this header changes.
*
*   The alternative was to block this step on j, and it was rejected for the
* reason the roadmap gives for the spine generally: it would strand DTestTree,
* DTestHandler and DTestSession behind three thousand lines none of them need.
*
*   Status is claimed twice, again. test_object.hpp declares its own status
* constants - status_passed = 0 through status_error = 4 - as static members of
* the template, independent of test_common's D_TEST_STATUS_* macros. They agree
* today. Nothing made them agree, and nothing would have reported it if they
* stopped: the node's constants are read at the node's call sites and the macros
* at everyone else's, so a drift would surface as a status that reported wrong
* in exactly one of the two vocabularies.
*
*   The static assertions below tie them, and the parity body at step F must
* record both sides.  This is the third instance of roadmap §3's corollary in
* four modules, which is less a coincidence than a characteristic of the
* codebase: it states things twice, in good faith, and never checks.
*
* HOW TO USE
* ----------
*   Make a node, give it its result, and read its status:
*
*     struct dj_test_object leaf = d_test_make(MY_KIND, 0);
*
*     d_test_object_evaluate(&leaf, passed);
*     d_test_object_status(&leaf);         // D_TEST_STATUS_*
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Set before dconfig.h is included, or with -D; each defaults in
* modules/test/config/c/cfg_test_object.h: D_CFG_TEST_TYPE_ID_TYPE,
* D_CFG_TEST_STATUS_TYPE, D_CFG_TEST_CALLABLE_ID_TYPE and
* D_CFG_TEST_OBJECT_VALIDATE_STATUS.
*
*
* path:      /inc/djinterp/modules/test/c/test_object.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.31
*                                                            revised: 2026.12.04
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  RESULT
    ------
2.  THE NODE
    --------
3.  LAYOUT AND VALUE ASSERTIONS
    ---------------------------
4.  OPERATIONS
    ----------
    1.  The node
    2.  Construction helpers
*/

#ifndef DJINTERP_C_TEST_OBJECT_H
#define DJINTERP_C_TEST_OBJECT_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../config/c/cfg_test_object.h"  // D_INTERNAL_TEST_OBJECT_*
#include "./test_common.h"                // status, type_id, callable_id


//   the framework root above is load-bearing, not conventional. This header
// used to open with
//
//     #if !defined(D_EXTERN_C_BEGIN)
//         #error "<this file> needs D_EXTERN_C_BEGIN; define it or set ..."
//     #endif
//
// and revision.md §8 removed it: the macro is assumed present-or-empty. That
// trades a compile-time diagnostic naming this file for a link error naming
// nothing, so djinterp.h must stay mandatory and first here. Moving it, or
// letting it become conditional, is how a caller ends up debugging a missing
// symbol three headers away from the cause.
//
//   The block form is kept. revision.md §8 also says to spell the opener
// D_EXTERN_C and leave D_EXTERN_C_END unchanged. That pairing does not
// compile: djinterp.h defines D_EXTERN_C as a linkage specification on one
// declaration and D_EXTERN_C_BEGIN/_END as the block form, and flags the
// asymmetry itself: "`extern "C" { ... }` is a linkage block, `extern "C"
// decl;` is a linkage specification on one declaration." Swapping only the
// opener leaves `extern "C"` applied to the next declaration and an unmatched
// `}` at the end of the file. The guard removal, which is what §8 is actually
// for, is done; the token swap is not. See the log.

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RESULT
//==============================================================================


// dj_test_object_result
//   enum: the outcome of a node or metadata operation. Pinned; recorded by
// name.
enum dj_test_object_result
{
    D_TEST_OBJECT_OK       = 0,
    D_TEST_OBJECT_FULL     = 1,  // no room in the caller's row array
    D_TEST_OBJECT_INVALID  = 2,  // null argument, or a null key
    D_TEST_OBJECT_REPLACED = 3   // set() found the key, and replaced it
};

// D_TEST_OBJECT_RESULT_COUNT
//   constant: the number of enumerators in dj_test_object_result.
#define D_TEST_OBJECT_RESULT_COUNT 4

//   REPLACED is reported rather than folded into OK because a suite that sets
// the same metadata key twice is usually a builder bug, and a caller counting
// them needs the distinction. It is not an error.
//   It is a noted condition, not a kind of update (decided 2026.10.31). The
// condition is that the key already exists (content.exists, on the key), and
// D_CFG_TEST_METADATA_REPLACE grades it: at 1 the row is replaced and the
// condition is noted, as REPLACED; at 0 a second row is appended and the
// condition is absorbed, as OK. Both values answer one condition, so a code
// built under the message-code rules carries one identity for both.


//==============================================================================
// 2.  THE NODE
//==============================================================================


// dj_test_object
//   struct: one test element. Plain data, trivially copyable, identical under
// both languages.
//
//   The verdict is not stored; it is derived. The node carried a `bool result`
// beside the status until it did not, and the two were never independent:
// init and evaluate wrote them in lockstep, so the only way to hold a result
// that disagreed with the status was to call set_status afterwards and strand
// the old verdict in the struct. That stranded value was the whole of what the
// member added.
//
//   The two forks had already diverged over it, which is what settled this.
// C++ `skip()` cleared the verdict as it set the status; C had no skip at all,
// so the same operation was set_status(SKIPPED), which preserved it. One
// operation, two answers about what the node then held, and nothing compared
// them: roadmap §3's corollary again, in the same struct that already supplied
// three instances of it. d_test_object_result_of now reads the status, so
// there is one stored fact and one answer.
//
//   The node holds no pointers at all, and that is the point of it. Three
// scalars: memcpy-safe, memcmp-comparable, no borrowed storage, no lifetime
// coupled to anything, and copying one cannot alias.
//
//   Metadata is not here, and this header knows nothing about it. It was an
// embedded member, then a borrowed pointer (revision.md 6, so the layout would
// stop depending on the container's), and it is now an association the owning
// tree keeps, beside the unique id and the depth this node already declines to
// carry, for the same reason: those are facts of position, not properties of
// the node.
//
//   The two forks had drifted past repair, which is what settled it. C stored
// uint32 -> void*, borrowed and never freed. C++ stored std::string ->
// std::string, owning and allocating. Same field name, different data
// structure, opposite ownership, and no parity relation left between them once
// the C key became an interned id. Decoupling is what lets the C++ tree use
// RAII properly instead of mirroring a borrowed pointer it gains nothing from.
struct dj_test_object
{
    dj_test_status      status;       // int32_t; a D_TEST_STATUS_* value
    dj_test_type_id     type_id;      // int32_t
    dj_test_callable_id callable_id;  // uint32_t; 0 == none
};

// D_TEST_OBJECT_INIT
//   macro: a pending, untyped node with no deferred work. Equal in every
// member to what d_test_object_init produces.
#define D_TEST_OBJECT_INIT                                                     \
{                                                                              \
    (dj_test_status)D_TEST_STATUS_PENDING, (dj_test_type_id)0,                 \
    (dj_test_callable_id)0                                                     \
}


//==============================================================================
// 3.  LAYOUT AND VALUE ASSERTIONS
//==============================================================================
//   the three scalars are fixed-width and are asserted exactly.


//   the node no longer stores a verdict, and that removed an assertion. A
// `bool result` member sat at offset 0 until the verdict became derived, and
// it forced `D_STATIC_ASSERT(sizeof(bool) == 1)`, because C's _Bool and C++'s
// bool are distinct types with implementation-defined size, and this struct is
// the one thing the two forks must agree on byte for byte. It was the node's
// only member whose width the standard did not fix. With it gone the three
// remaining members are all fixed-width by construction and the assertion has
// nothing left to defend, so it is deleted rather than kept as decoration.
//
//   The offsets were written as multiples of sizeof(int32_t) when every field
// in the block was one, and they are again: the one-byte member plus three
// bytes of padding that made that arithmetic an accident is gone. They stay
// stated outright regardless: an accident that comes out right is the kind
// that survives until it does not.
//
//   These four pin the default widths, and that is a real limit on three
// knobs. dj_test_status, dj_test_type_id and dj_test_callable_id each name a
// type, and each asserts a width of 1, 2, 4 or 8 bytes, but any choice other
// than the four-byte default fails here, in the block below, because the
// offsets are literals. The knobs therefore buy a named type and one place to
// change it, not a working width dial. This is not new with the status knob:
// setting D_CFG_TEST_TYPE_ID_TYPE to int64_t already fails these same
// assertions. Making the widths genuinely configurable means deriving these
// offsets from the typedefs, which is a separate job and is not done.
D_STATIC_ASSERT(offsetof(struct dj_test_object, status) == 0,
                "dj_test_object: field drift at status");
D_STATIC_ASSERT(offsetof(struct dj_test_object, type_id) == 4,
                "dj_test_object: field drift at type_id");
D_STATIC_ASSERT(offsetof(struct dj_test_object, callable_id) == 8,
                "dj_test_object: field drift at callable_id");
D_STATIC_ASSERT(sizeof(struct dj_test_object) == 12,
                "dj_test_object: the node is three scalars and nothing else");

//   two assertions have left this block, for different reasons. `count must
// follow rows` moved to test_metadata.h with the struct it describes, because
// this header no longer knows what a dj_test_metadata is. `sizeof(bool) == 1`
// was deleted outright, because the member it guarded no longer exists.
//
//   The pair test_object.hpp never checked: its per-instantiation status
// constants against test_common's macro set. Both are written by hand in
// different files; until now nothing compared them.
D_STATIC_ASSERT(D_TEST_STATUS_PASSED  == 0, "test_object: passed must be 0");
D_STATIC_ASSERT(D_TEST_STATUS_FAILED  == 1, "test_object: failed must be 1");
D_STATIC_ASSERT(D_TEST_STATUS_SKIPPED == 2, "test_object: skipped must be 2");
D_STATIC_ASSERT(D_TEST_STATUS_PENDING == 3, "test_object: pending must be 3");
D_STATIC_ASSERT(D_TEST_STATUS_ERROR   == 4, "test_object: error must be 4");


//==============================================================================
// 4.  OPERATIONS
//==============================================================================
//   the d_test_metadata_* operations are declared in test_metadata.h, not
// here. A caller that wants both includes both.


// 4.1    The node
//------------------------------------------------------------------------------
//   evaluate() turns a boolean verdict into a status: passed or failed, never
// skipped or pending, because those two are states a verdict cannot express
// and are set explicitly. It stores the status and nothing else;
// d_test_object_result_of reads the verdict back out of it.

/**
 * @brief Makes a node pending, untyped and with no deferred work.
 *
 * @param[out] _object  the node.
 * @post Every member equals D_TEST_OBJECT_INIT's.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_init(
    struct dj_test_object* _object
);

/**
 * @brief Makes a node as d_test_object_init does, with a type.
 *
 * @param[out] _object   the node.
 * @param[in]  _type_id  its type.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_init_typed(
    struct dj_test_object* _object,
    dj_test_type_id        _type_id
);

/**
 * @brief Gives a node its verdict, as a status.
 *
 * @param[in,out] _object  the node.
 * @param[in]     _result  nonzero for passed, 0 for failed.
 * @post The node's status is D_TEST_STATUS_PASSED or D_TEST_STATUS_FAILED.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_evaluate(
    struct dj_test_object* _object,
    int                    _result
);

/**
 * @brief Sets a node's status.
 *
 * @note With D_CFG_TEST_OBJECT_VALIDATE_STATUS, the default and always in a
 *       test build, a status outside the dj_test_status set is stored as
 *       D_TEST_STATUS_ERROR; without it, as given.
 *
 * @param[in,out] _object  the node.
 * @param[in]     _status  the status.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_set_status(
    struct dj_test_object* _object,
    dj_test_status         _status
);

/**
 * @brief Sets a node's type.
 *
 * @param[in,out] _object   the node.
 * @param[in]     _type_id  the type.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_set_type_id(
    struct dj_test_object* _object,
    dj_test_type_id        _type_id
);

/**
 * @brief Sets a node's deferred work.
 *
 * @param[in,out] _object  the node.
 * @param[in]     _id      the callable's 1-based index, or D_TEST_NO_CALLABLE.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_object` is `NULL`.
 */
enum dj_test_object_result
d_test_object_set_callable_id(
    struct dj_test_object* _object,
    dj_test_callable_id    _id
);

/**
 * @brief Says whether a node passed, read from its status.
 *
 * @param[in] _object  the node; may be `NULL`.
 * @return `true` when the status is D_TEST_STATUS_PASSED; `false` for any
 *         other status, including one where no verdict was reached, and for
 *         `NULL`.
 */
bool
d_test_object_result_of(
    const struct dj_test_object* _object
);

/**
 * @brief Gives a node's status.
 *
 * @param[in] _object  the node; may be `NULL`.
 * @return the status, or D_TEST_STATUS_ERROR for `NULL`.
 */
dj_test_status
d_test_object_status(
    const struct dj_test_object* _object
);

/**
 * @brief d_test_object_result_of as an int.
 *
 * @param[in] _object  the node; may be `NULL`.
 * @return 1 when the status is D_TEST_STATUS_PASSED, else 0.
 */
int
d_test_object_passed(
    const struct dj_test_object* _object
);

/**
 * @brief Says whether a node has deferred work.
 *
 * @param[in] _object  the node; may be `NULL`.
 * @return 1 when its callable is not D_TEST_NO_CALLABLE, else 0, and 0 for
 *         `NULL`.
 */
int
d_test_object_is_deferred(
    const struct dj_test_object* _object
);

/**
 * @brief Names a node or metadata result.
 *
 * @param[in] _result  the result.
 * @return "ok", "full", "invalid" or "replaced", or "unknown" for any other
 *         value; a static string.
 */
const char*
d_test_object_result_name(
    enum dj_test_object_result _result
);


// 4.2    Construction helpers
//------------------------------------------------------------------------------
//   the C forms of make_test and make_interior. They return by value because
// the node is flat and trivially copyable, which is the property the whole
// design is arranged around.

/**
 * @brief Makes a leaf: a typed node with its verdict.
 *
 * @param[in] _type_id  its type.
 * @param[in] _result   nonzero for passed, 0 for failed.
 * @return the node, with no deferred work.
 */
struct dj_test_object
d_test_make(
    dj_test_type_id _type_id,
    int             _result
);

/**
 * @brief Makes an interior node: typed and pending, since its status is a
 *        fold over its children that the walk computes.
 *
 * @param[in] _type_id  its type.
 * @return the node, with no deferred work.
 */
struct dj_test_object
d_test_make_interior(
    dj_test_type_id _type_id
);


D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OBJECT_H
