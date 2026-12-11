/*******************************************************************************
* djinterp [parsegen]                                                    stage.c
*
*   Definitions for the non-inline declarations in stage.h.
*
*
* path:      /src/djinterp/modules/parsegen/c/stage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/stage.h"  // corresponding header
// std
#include <stddef.h>  // offsetof
#include <stdio.h>   // snprintf


// D_INTERNAL_STAGE_MESSAGE
//   macro: the size of the buffer a diagnostic is composed in.
#define D_INTERNAL_STAGE_MESSAGE    160u

/**
 * @brief The table a stage of a kind carries, reported when it has none that
 *        reaches the entry a call needs.
 *
 * @param[in]     _stage  the stage; may be NULL.
 * @param[in]     _kind   the kind the caller expects.
 * @param[in]     _reach  the bytes the table must span: the entry's offset plus
 *                        its size.
 * @param[in,out] _diag   the sink; may be NULL.
 * @return The table, or NULL with the reason reported.
 */
static const void*
d_parsegen_stage_internal_table(
    const struct dj_parsegen_stage* _stage,
    uint32_t                        _kind,
    size_t                          _reach,
    struct dj_parse_diag_sink*      _diag
)
{
    // no stage, no table, and nothing to report
    if (!_stage)
    {
        return NULL;
    }

    char message[D_INTERNAL_STAGE_MESSAGE] = {0};

    // a stage of another kind has no table this call can use
    if (_stage->kind != _kind)
    {
        (void)snprintf(message,
                       sizeof(message),
                       "stage '%s' is not of the kind this call needs",
                       (_stage->name != NULL) ? _stage->name : "");

        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                                (uint16_t)D_PARSEGEN_DIAG_REGISTRY_WRONG_KIND,
                                d_parse_span_unknown(),
                                message);

        return NULL;
    }

    // every table begins with its size, so the entry is reachable only when
    // the table says it is that long
    if ( (!_stage->table)                                          ||
         ((size_t)(*(const uint32_t*)_stage->table) < _reach)      )
    {
        (void)snprintf(message,
                       sizeof(message),
                       "stage '%s' has no operation for this call",
                       (_stage->name != NULL) ? _stage->name : "");

        (void)d_parse_diag_emit(
            _diag,
            (int)D_PARSE_SEVERITY_ERROR,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
            (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NO_OPERATIONS,
            d_parse_span_unknown(),
            message);

        return NULL;
    }

    return _stage->table;
}

/**
 * @brief Reports a table whose entry is NULL.
 *
 * @param[in]     _stage  the stage.
 * @param[in,out] _diag   the sink; may be NULL.
 * @return -1, always, so a caller can return the report.
 */
static int
d_parsegen_stage_internal_missing(
    const struct dj_parsegen_stage* _stage,
    struct dj_parse_diag_sink*      _diag
)
{
    char message[D_INTERNAL_STAGE_MESSAGE] = {0};

    (void)snprintf(message,
                   sizeof(message),
                   "stage '%s' has no operation for this call",
                   (_stage->name != NULL) ? _stage->name : "");

    (void)d_parse_diag_emit(_diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                            (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NO_OPERATIONS,
                            d_parse_span_unknown(),
                            message);

    return -1;
}

/*
d_parsegen_frontend_read
  Finds the stage's operations table, checks it is a frontend's and long enough
to hold `read`, and calls it; a missing operation is reported, not called.
*/
int
d_parsegen_frontend_read(
    const struct dj_parsegen_stage* _stage,
    const char*                     _text,
    size_t                          _length,
    const char*                     _source,
    struct dj_parsegen_grammar*     _grammar,
    struct dj_parse_diag_sink*      _diag
)
{
    const struct dj_parsegen_frontend_ops* const ops =
        (const struct dj_parsegen_frontend_ops*)
        d_parsegen_stage_internal_table(
            _stage,
            (uint32_t)D_PARSEGEN_STAGE_FRONTEND,
            offsetof(struct dj_parsegen_frontend_ops,
                     read) +
            sizeof(ops->read),
            _diag);

    if ( (!ops)      ||
         (!_grammar) )
    {
        return -1;
    }

    // a table without the operation is reported as such
    if (!ops->read)
    {
        return d_parsegen_stage_internal_missing(_stage,
                                                 _diag);
    }

    return ops->read(_stage->ctx,
                     _text,
                     _length,
                     _source,
                     _grammar,
                     _diag);
}

/*
d_parsegen_pass_apply
  Finds the stage's operations table, checks it is a pass's and long enough to
hold `apply`, and calls it; a missing operation is reported, not called.
*/
int
d_parsegen_pass_apply(
    const struct dj_parsegen_stage*   _stage,
    const struct dj_parsegen_grammar* _in,
    struct dj_parsegen_grammar*       _out,
    struct dj_parse_diag_sink*        _diag
)
{
    const struct dj_parsegen_pass_ops* const ops =
        (const struct dj_parsegen_pass_ops*)
        d_parsegen_stage_internal_table(_stage,
                                        (uint32_t)D_PARSEGEN_STAGE_PASS,
                                        offsetof(struct dj_parsegen_pass_ops,
                                                 apply) +
                                        sizeof(ops->apply),
                                        _diag);

    if ( (!ops)                                                 ||
         (!_in)                                                 ||
         (!_out)                                                ||
         ((const struct dj_parsegen_grammar*)_out == _in)       )
    {
        return -1;
    }

    // a table without the operation is reported as such
    if (!ops->apply)
    {
        return d_parsegen_stage_internal_missing(_stage,
                                                 _diag);
    }

    return ops->apply(_stage->ctx,
                      _in,
                      _out,
                      _diag);
}

/*
d_parsegen_family_plan
  Finds the stage's operations table, checks it is a family's and long enough to
hold `plan`, and calls it; a missing operation is reported, not called.
*/
int
d_parsegen_family_plan(
    const struct dj_parsegen_stage*   _stage,
    const struct dj_parsegen_grammar* _grammar,
    const void*                       _options,
    struct dj_arena*                  _arena,
    const void**                      _plan,
    struct dj_parse_diag_sink*        _diag
)
{
    const struct dj_parsegen_family_ops* const ops =
        (const struct dj_parsegen_family_ops*)
        d_parsegen_stage_internal_table(_stage,
                                        (uint32_t)D_PARSEGEN_STAGE_FAMILY,
                                        offsetof(struct dj_parsegen_family_ops,
                                                 plan) +
                                        sizeof(ops->plan),
                                        _diag);

    if ( (!ops)      ||
         (!_grammar) ||
         (!_arena)   ||
         (!_plan)    )
    {
        return -1;
    }

    // a table without the operation is reported as such
    if (!ops->plan)
    {
        return d_parsegen_stage_internal_missing(_stage,
                                                 _diag);
    }

    return ops->plan(_stage->ctx,
                     _grammar,
                     _options,
                     _arena,
                     _plan,
                     _diag);
}

/*
d_parsegen_backend_emit
  Finds the stage's operations table, checks it is a backend's and long enough
to hold `emit`, and calls it; a missing operation is reported, not called.
*/
int
d_parsegen_backend_emit(
    const struct dj_parsegen_stage* _stage,
    const void*                     _plan,
    struct dj_arena*                _arena,
    const void**                    _bytes,
    size_t*                         _size,
    struct dj_parse_diag_sink*      _diag
)
{
    const struct dj_parsegen_backend_ops* const ops =
        (const struct dj_parsegen_backend_ops*)
        d_parsegen_stage_internal_table(_stage,
                                        (uint32_t)D_PARSEGEN_STAGE_BACKEND,
                                        offsetof(struct dj_parsegen_backend_ops,
                                                 emit) +
                                        sizeof(ops->emit),
                                        _diag);

    if ( (!ops)    ||
         (!_plan)  ||
         (!_arena) ||
         (!_bytes) ||
         (!_size)  )
    {
        return -1;
    }

    // a table without the operation is reported as such
    if (!ops->emit)
    {
        return d_parsegen_stage_internal_missing(_stage,
                                                 _diag);
    }

    return ops->emit(_stage->ctx,
                     _plan,
                     _arena,
                     _bytes,
                     _size,
                     _diag);
}
