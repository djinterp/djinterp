/*******************************************************************************
* djinterp [parsegen]                                                    stage.h
*
* The operations table each kind of stage has.
*   registry.h stores a stage's function table as `const void*`, read by the
* stage's kind, so that admitting a new kind never edits the registry. This
* is the other half: what the table IS for each of the four kinds parsegen
* names - what the stage takes, what it returns, and how it reports.
*
*     FRONTEND  reads text in a notation into a grammar
*     PASS      rewrites one grammar into another
*     FAMILY    plans a grammar into what a parser runs (an LR family: tables)
*     BACKEND   turns a plan into bytes or a program
*
*   EVERY TABLE STARTS WITH ITS SIZE. A table may grow an entry later; a stage
* compiled against the smaller table still works, because the invokers below
* call only what the table's size says it has.
*
*   EVERY CALL REPORTS THROUGH THE SINK. A stage returns 0 or -1 and says why
* through parse's diagnostic channel, under its own domain, as every stage in
* parsegen does. The invokers add one thing: a stage that has no table, or the
* wrong kind, is reported under the registry's domain rather than crashing.
*
*   A STAGE WRITTEN OUTSIDE PARSEGEN IS A ROW. A program declares a
* dj_parsegen_stage with its masks, points `table` at one of these, and
* registers it; selection by capability then finds it beside parsegen's own.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/registry.h, parsegen/c/grammar.h, memory/arena.h.
*
* HOW TO USE
* ----------
*   Point a stage's table at the operations table of its kind, and register it.
* Run a stage through its invoker: d_parsegen_frontend_read,
* d_parsegen_pass_apply, d_parsegen_family_plan or d_parsegen_backend_emit, each
* of which checks the stage's kind and table before it calls.
*
* OPTIONS
* -------
*   A stage's own, as it defines them: a family's go through
* d_parsegen_family_plan's options pointer, and a pass carries its own as its
* table's context.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header declares only where the
* build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/stage.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TABLES
    ----------
    1.  Frontend
         1.  dj_parsegen_frontend_ops
    2.  Pass
         1.  dj_parsegen_pass_ops
    3.  Family
         1.  dj_parsegen_family_ops
    4.  Backend
         1.  dj_parsegen_backend_ops
2.  OPERATIONS
    ----------
    1.  Invocation
*/

#ifndef DJINTERP_C_PARSEGEN_STAGE_H
#define DJINTERP_C_PARSEGEN_STAGE_H 1

// std
#include <stddef.h>               // size_t
// djinterp
#include "../../parse/c/diagnostic.h"  // the channel every stage reports through
#include "./grammar.h"            // what frontends make and passes rewrite
#include "./registry.h"           // dj_parsegen_stage, which points here
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE TABLES
//==============================================================================

// 1.1    Frontend
//------------------------------------------------------------------------------
// 1.1.1
// dj_parsegen_frontend_ops
//   struct: a frontend's table. `read` parses `_length` bytes of text in the
// frontend's notation and builds what they define into `_grammar` - which may
// already hold other sources' rules - recording them under the source
// named `_source`, or the default source when that is NULL.
struct dj_parsegen_frontend_ops
{
    uint32_t size;
    int    (*read)(void*                       _ctx,
                   const char*                 _text,
                   size_t                      _length,
                   const char*                 _source,
                   struct dj_parsegen_grammar* _grammar,
                   struct dj_parse_diag_sink*  _diag);
};

// 1.2    Pass
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_pass_ops
//   struct: a pass's table. `apply` reads `_in` and builds the rewritten
// grammar into `_out`, which it empties first; the two are never the same
// grammar, so a pass that fails leaves its input as it was.
struct dj_parsegen_pass_ops
{
    uint32_t size;
    int    (*apply)(void*                             _ctx,
                    const struct dj_parsegen_grammar* _in,
                    struct dj_parsegen_grammar*       _out,
                    struct dj_parse_diag_sink*        _diag);
};

// 1.3    Family
//------------------------------------------------------------------------------
// 1.3.1
// dj_parsegen_family_ops
//   struct: a family's table. `plan` turns a grammar - in the normal form the
// family needs, which its `needs` mask says - into the family's plan, drawn
// from `_arena`, and hands it back through `_plan`. `_options` is the
// family's own options struct, or NULL for its defaults.
struct dj_parsegen_family_ops
{
    uint32_t size;
    int    (*plan)(void*                             _ctx,
                   const struct dj_parsegen_grammar* _grammar,
                   const void*                       _options,
                   struct dj_arena*                  _arena,
                   const void**                      _plan,
                   struct dj_parse_diag_sink*        _diag);
};

// 1.4    Backend
//------------------------------------------------------------------------------
// 1.4.1
// dj_parsegen_backend_ops
//   struct: a backend's table. `emit` turns a family's plan into bytes drawn
// from `_arena` - tables in their carried form, or a program - and hands back
// where they are and how many.
struct dj_parsegen_backend_ops
{
    uint32_t size;
    int    (*emit)(void*                      _ctx,
                   const void*                _plan,
                   struct dj_arena*           _arena,
                   const void**               _bytes,
                   size_t*                    _size,
                   struct dj_parse_diag_sink* _diag);
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Invocation
//------------------------------------------------------------------------------
//   each checks the stage's kind and table and then calls it with the stage's
// own context. A missing table, an entry the table's size does not reach, or
// a stage of another kind is reported, and the call returns -1.
/**
 * @brief Reads text through a frontend stage.
 *
 * @param[in]     _stage    a FRONTEND stage.
 * @param[in]     _text     the text; may be NULL with a length of 0.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _source   the source name the rules are recorded under; may be
 *                          NULL.
 * @param[in,out] _grammar  the grammar to build into; may not be NULL.
 * @param[in,out] _diag     the sink; may be NULL.
 * @return What the frontend returns: 0 on success, -1 otherwise; -1 also when
 *         the stage cannot be called.
 */
D_NODISCARD
int
d_parsegen_frontend_read(
    const struct dj_parsegen_stage* _stage,
    const char*                     _text,
    size_t                          _length,
    const char*                     _source,
    struct dj_parsegen_grammar*     _grammar,
    struct dj_parse_diag_sink*      _diag
);

/**
 * @brief Rewrites a grammar through a pass stage.
 *
 * @param[in]     _stage  a PASS stage.
 * @param[in]     _in     the grammar to read; may not be NULL.
 * @param[out]    _out    the grammar to build into; may not be NULL, or the
 *                        same as _in.
 * @param[in,out] _diag   the sink; may be NULL.
 * @return What the pass returns; -1 also when the stage cannot be called.
 */
D_NODISCARD
int
d_parsegen_pass_apply(
    const struct dj_parsegen_stage*   _stage,
    const struct dj_parsegen_grammar* _in,
    struct dj_parsegen_grammar*       _out,
    struct dj_parse_diag_sink*        _diag
);

/**
 * @brief Plans a grammar through a family stage.
 *
 * @param[in]     _stage    a FAMILY stage.
 * @param[in]     _grammar  the grammar; may not be NULL.
 * @param[in]     _options  the family's options, or NULL for its defaults.
 * @param[in,out] _arena    where the plan is drawn from; may not be NULL.
 * @param[out]    _plan     receives the plan; may not be NULL.
 * @param[in,out] _diag     the sink; may be NULL.
 * @return What the family returns; -1 also when the stage cannot be called.
 */
D_NODISCARD
int
d_parsegen_family_plan(
    const struct dj_parsegen_stage*   _stage,
    const struct dj_parsegen_grammar* _grammar,
    const void*                       _options,
    struct dj_arena*                  _arena,
    const void**                      _plan,
    struct dj_parse_diag_sink*        _diag
);

/**
 * @brief Emits a plan through a backend stage.
 *
 * @param[in]     _stage  a BACKEND stage.
 * @param[in]     _plan   a family's plan; may not be NULL.
 * @param[in,out] _arena  where the bytes are drawn from; may not be NULL.
 * @param[out]    _bytes  receives where they are; may not be NULL.
 * @param[out]    _size   receives how many; may not be NULL.
 * @param[in,out] _diag   the sink; may be NULL.
 * @return What the backend returns; -1 also when the stage cannot be called.
 */
D_NODISCARD
int
d_parsegen_backend_emit(
    const struct dj_parsegen_stage* _stage,
    const void*                     _plan,
    struct dj_arena*                _arena,
    const void**                    _bytes,
    size_t*                         _size,
    struct dj_parse_diag_sink*      _diag
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_STAGE_H
