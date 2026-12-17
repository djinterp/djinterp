/*******************************************************************************
* djinterp [parsegen]                                                 registry.c
*
*   Definitions for the non-inline declarations in registry.h.
*
*
* path:      /src/djinterp/modules/parsegen/c/registry.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.12
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/registry.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"                // d_ckd_mul
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow, the shared growth policy
#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)
#include <stdlib.h>  // malloc, free

#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP


// D_INTERNAL_REGISTRY_REASON
//   macro: the size of the buffer a selection failure explains itself in.
#define D_INTERNAL_REGISTRY_REASON  256u

// D_INTERNAL_REGISTRY_CAUSE
//   macro: the size of the buffer one candidate's ruling-out capability is
// rendered in. Smaller than the note it is folded into, so composing the two
// is provably within bounds rather than merely usually so.
#define D_INTERNAL_REGISTRY_CAUSE   160u

/*
d_parsegen_registry_init
  Zeroes the registry and keeps the table, which is zeroed too; a NULL table
counts as capacity 0.
*/
void
d_parsegen_registry_init(
    struct dj_parsegen_registry* _registry,
    struct dj_parsegen_stage*    _stages,
    uint32_t                     _capacity
)
{
    if (!_registry)
    {
        return;
    }

    memset(_registry,
           0,
           sizeof(*_registry));

    _registry->stages   = _stages;
    _registry->capacity = (_stages != NULL) ? _capacity : 0u;

    // clear the table, so an unregistered slot cannot be mistaken for a stage
    if ( (_stages != NULL) &&
         (_capacity > 0u) )
    {
        memset(_stages,
               0,
               (size_t)_capacity * sizeof(*_stages));
    }

    return;
}

#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)

/*
d_parsegen_registry_init_heap
  Starts empty and owning. A capacity of 0 allocates nothing; any other is
checked against size_t before the zeroed table is allocated.
*/
int
d_parsegen_registry_init_heap(
    struct dj_parsegen_registry* _registry,
    uint32_t                     _capacity
)
{
    if (!_registry)
    {
        return -1;
    }

    d_parsegen_registry_init(_registry,
                             NULL,
                             0u);

    _registry->flags = (uint8_t)D_PARSEGEN_REGISTRY_OWNS_STAGES;

    // an empty reservation is valid; the first registration will allocate
    if (_capacity == 0u)
    {
        return 0;
    }

    size_t table_bytes = 0u;

    // refuse a size that does not fit in a size_t
    if (d_ckd_mul(&table_bytes,
                  (size_t)_capacity,
                  sizeof(struct dj_parsegen_stage)))
    {
        return -1;
    }

    struct dj_parsegen_stage* table =
        (struct dj_parsegen_stage*)malloc(table_bytes);

    // check if memory allocation was successful
    if (!table)
    {
        return -1;
    }

    memset(table,
           0,
           table_bytes);

    _registry->stages   = table;
    _registry->capacity = _capacity;

    return 0;
}

#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP

/*
d_parsegen_registry_release
  On a heap build, frees the table when the registry owns it; the registry is
then zeroed.
*/
void
d_parsegen_registry_release(
    struct dj_parsegen_registry* _registry
)
{
    if (!_registry)
    {
        return;
    }

#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)
    // free only what this registry allocated; caller storage is never touched
    if ( (_registry->stages != NULL) &&
         ((_registry->flags & D_PARSEGEN_REGISTRY_OWNS_STAGES) != 0u) )
    {
        free(_registry->stages);
    }
#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP

    memset(_registry,
           0,
           sizeof(*_registry));

    return;
}

#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)

/**
 * @brief Grows an owned stage table so one more stage fits.
 *
 * @param[in,out] _registry  the registry to grow.
 * @return 0 on success; -1 when the registry does not own its table or the
 *         reallocation was refused.
 */
static int
d_parsegen_registry_internal_grow(
    struct dj_parsegen_registry* _registry
)
{
    void* const grown = d_parse_grow(_registry->stages,
                                     &_registry->capacity,
                                     _registry->count + 1u,
                                     (uint32_t)sizeof(*_registry->stages),
                                     (_registry->flags &
                                      D_PARSEGEN_REGISTRY_OWNS_STAGES) != 0u);

    // check if memory allocation was successful
    if (!grown)
    {
        return -1;
    }

    _registry->stages = (struct dj_parsegen_stage*)grown;

    return 0;
}

#else

/**
 * @brief Refuses to grow the stage table: without the registry's heap, a
 *        registry holds what its caller's table holds.
 *
 * @param[in] _registry  the registry.
 * @return -1.
 */
static int
d_parsegen_registry_internal_grow(
    struct dj_parsegen_registry* _registry
)
{
    (void)_registry;

    return -1;
}

#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP

/*
d_parsegen_registry_add
  Looks for the same kind and name first and overwrites that entry; otherwise
appends, growing the table on a heap build and refusing on a fixed one.
*/
int
d_parsegen_registry_add(
    struct dj_parsegen_registry*    _registry,
    const struct dj_parsegen_stage* _stage
)
{
    // reject a missing registry, a missing stage, and a stage with no name -
    // a nameless stage could never be found, named, or explained
    if ( (!_registry)     ||
         (!_stage)        ||
         (!_stage->name)  ||
         (_stage->name[0] == '\0') )
    {
        return -1;
    }

    // replace an existing registration of the same kind and name, so a build
    // may override a framework stage simply by registering after it
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        // a stage of the same kind and name is a duplicate
        if ( (_registry->stages[index].kind == _stage->kind) &&
             (strcmp(_registry->stages[index].name,
                     _stage->name) == 0) )
        {
            _registry->stages[index] = *_stage;

            return 0;
        }
    }

    // make room, or refuse
    if ( (_registry->count >= _registry->capacity) &&
         (d_parsegen_registry_internal_grow(_registry) != 0) )
    {
        return -1;
    }

    _registry->stages[_registry->count] = *_stage;
    _registry->count++;

    return 0;
}

/*
d_parsegen_registry_count_of
  A count over the table.
*/
uint32_t
d_parsegen_registry_count_of(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind
)
{
    if (!_registry)
    {
        return 0u;
    }

    uint32_t total = 0u;

    // count the stages of the kind
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        if (_registry->stages[index].kind == _kind)
        {
            total++;
        }
    }

    return total;
}

/*
d_parsegen_registry_render
  snprintf over a moving cursor; once the buffer is full the cursor is dropped
and the count goes on, so the return is the full length. A missing registry, or
a kind with no stages, writes `none`.
*/
size_t
d_parsegen_registry_render(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    char*                              _out,
    size_t                             _size
)
{
    if (!_registry)
    {
        const int written = snprintf(_out,
                                     _size,
                                     "none");

        return (written < 0) ? 0u : (size_t)written;
    }

    size_t needed    = 0u;
    char*  cursor    = _out;
    size_t remaining = _size;
    int    first     = 1;

    // each stage of the kind, listed
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        const struct dj_parsegen_stage* const stage = &_registry->stages[index];

        if (stage->kind != _kind)
        {
            continue;
        }

        const int    written = snprintf(cursor,
                                        remaining,
                                        "%s%s",
                                        first ? "" : ", ",
                                        stage->name);
        const size_t grew    = (written < 0) ? 0u : (size_t)written;

        first   = 0;
        needed += grew;

        // keep counting after the buffer fills, so the return stays correct
        if (grew < remaining)
        {
            cursor    += grew;
            remaining -= grew;
        }
        else
        {
            cursor    = NULL;
            remaining = 0u;
        }
    }

    // a kind with nothing registered has a name of its own
    if (first)
    {
        const int written = snprintf(_out,
                                     _size,
                                     "none");

        return (written < 0) ? 0u : (size_t)written;
    }

    return needed;
}

/*
d_parsegen_registry_find
  A linear search; on a miss, the listing comes from d_parsegen_registry_render
and goes into one error.
*/
const struct dj_parsegen_stage*
d_parsegen_registry_find(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    const char*                        _name,
    struct dj_parse_diag_sink*         _diag
)
{
    if ( (!_registry) ||
         (!_name)     )
    {
        return NULL;
    }

    // the first stage of the kind with the name
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        const struct dj_parsegen_stage* const stage = &_registry->stages[index];

        if ( (stage->kind == _kind) &&
             (strcmp(stage->name,
                     _name) == 0) )
        {
            return stage;
        }
    }

    char available[D_INTERNAL_REGISTRY_CAUSE] = {0};

    (void)d_parsegen_registry_render(_registry,
                                     _kind,
                                     available,
                                     sizeof(available));

    char message[D_INTERNAL_REGISTRY_REASON] = {0};

    (void)snprintf(message,
                   sizeof(message),
                   "no stage named '%s' is registered; available: %s",
                   _name,
                   available);

    (void)d_parse_diag_emit(_diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                            (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NO_SUCH_STAGE,
                            d_parse_span_unknown(),
                            message);

    return NULL;
}

/**
 * @brief Reports, as a continuation note, the capability that ruled one
 *        candidate stage out.
 *
 * @param[in]     _stage     the candidate; never NULL.
 * @param[in]     _features  what the grammar uses.
 * @param[in,out] _diag      the sink to report through; may be NULL.
 *
 * The note names what the stage rejects, else what it needs, else that it is
 * experimental, because the capability is what the caller has to act on.
 */
static void
d_parsegen_registry_internal_explain(
    const struct dj_parsegen_stage* _stage,
    dj_parsegen_features            _features,
    struct dj_parse_diag_sink*      _diag
)
{
    char reason[D_INTERNAL_REGISTRY_CAUSE] = {0};

    const dj_parsegen_features blocked = _features & _stage->rejects;
    const dj_parsegen_features absent  =
        d_parsegen_features_missing(_features,
                                    _stage->needs);

    // name the specific capability that ruled this candidate out, since
    // that is what the caller has to act on
    if (blocked != D_PARSEGEN_FEATURE_NONE)
    {
        (void)d_parsegen_features_render(blocked,
                                         reason,
                                         sizeof(reason));
    }
    else if (absent != D_PARSEGEN_FEATURE_NONE)
    {
        (void)d_parsegen_features_render(absent,
                                         reason,
                                         sizeof(reason));
    }
    else
    {
        (void)snprintf(reason,
                       sizeof(reason),
                       "experimental");
    }

    char note[D_INTERNAL_REGISTRY_REASON] = {0};

    (void)snprintf(note,
                   sizeof(note),
                   "%s: %s %s",
                   _stage->name,
                   (blocked != D_PARSEGEN_FEATURE_NONE)
                   ? "rejects"
                   : ((absent != D_PARSEGEN_FEATURE_NONE)
                      ? "needs"
                      : "is"),
                   reason);

    // a continuation, so a renderer shows it under the error it explains
    // rather than as a problem of its own
    (void)d_parse_diag_emit_flagged(_diag,
                                    (int)D_PARSE_SEVERITY_NOTE,
                                    (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                                    (uint16_t)D_PARSEGEN_DIAG_REGISTRY_REJECTED,
                                    (uint8_t)D_PARSE_DIAG_FLAG_CONTINUATION,
                                    d_parse_span_unknown(),
                                    note);

    return;
}

/*
d_parsegen_registry_select
  One pass: a default stage that accepts returns at once, and otherwise the
first that accepts is kept. On failure an error names the features wanted, and
each candidate of the kind gets a continuation note from the helper above.
*/
const struct dj_parsegen_stage*
d_parsegen_registry_select(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    dj_parsegen_features               _features,
    struct dj_parse_diag_sink*         _diag
)
{
    if (!_registry)
    {
        return NULL;
    }

    const struct dj_parsegen_stage* chosen = NULL;

    // each stage of the kind that is not experimental and accepts the grammar
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        const struct dj_parsegen_stage* const stage = &_registry->stages[index];

        if ( (stage->kind != _kind) ||
             ((stage->flags & D_PARSEGEN_STAGE_EXPERIMENTAL) != 0u) )
        {
            continue;
        }

        if (!d_parsegen_stage_accepts(stage,
                                      _features))
        {
            continue;
        }

        // a stage marked default wins outright; otherwise the first to accept
        // holds the place
        if ((stage->flags & D_PARSEGEN_STAGE_DEFAULT) != 0u)
        {
            return stage;
        }

        if (!chosen)
        {
            chosen = stage;
        }
    }

    if (chosen)
    {
        return chosen;
    }

    // nothing accepted: say what was tried and what stopped each candidate
    char wanted[D_INTERNAL_REGISTRY_CAUSE] = {0};

    (void)d_parsegen_features_render(_features,
                                     wanted,
                                     sizeof(wanted));

    char message[D_INTERNAL_REGISTRY_REASON] = {0};

    (void)snprintf(message,
                   sizeof(message),
                   "no stage accepts a grammar using %s",
                   wanted);

    (void)d_parse_diag_emit(_diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                            (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NONE_ACCEPTS,
                            d_parse_span_unknown(),
                            message);

    // each stage of the kind, with what kept it out
    for (uint32_t index = 0u; index < _registry->count; index++)
    {
        const struct dj_parsegen_stage* const stage = &_registry->stages[index];

        if (stage->kind == _kind)
        {
            d_parsegen_registry_internal_explain(stage,
                                                 _features,
                                                 _diag);
        }
    }

    return NULL;
}
