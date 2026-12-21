/*******************************************************************************
* djinterp [parsegen]                                                 registry.h
*
* The table of stages a pipeline can be built from, and how one is chosen.
*   A frontend reads a notation. A pass rewrites a grammar. A family plans a
* program. A backend turns one into something runnable. All four are the same
* kind of thing from the outside - something with a name, a declared
* capability profile, and a function table - so they live in one registry and
* differ by a kind field.
*
*   SELECTION IS SET ARITHMETIC, NOT A DECISION TREE. A stage declares three
* masks: what it needs present, what it cannot cope with, and what it can
* produce or handle. A stage accepts a grammar when the grammar uses nothing
* the stage rejects and supplies everything the stage needs. That is two
* instructions, and - the point - adding the LR family later is a row of
* declarations, not an edit to whatever was choosing between the families that
* already existed. This is the op_set idea one level up: behaviour is
* registered, never branched on.
*
*   WHY THIS IS NOT AN op_set. An opcode space is dense and private, so a
* registry over it is an array indexed by opcode. Stages are keyed by name,
* queried by capability, and enumerated for diagnostics; none of that is an
* indexed load. The two registries share an idea and no code, which is the
* right amount.
*
*   DIAGNOSTICS ARE THE PRODUCT. When no stage fits, the useful output is not
* NULL - it is "no family accepts this grammar: peg rejects LEFT_RECURSION;
* lr needs TOKEN_STREAM". Every query here takes a sink and says exactly that.
*
*   Requires: parsegen/c/parsegen.h, parsegen/c/feature.h, parse/c/diagnostic.h.
*
* HOW TO USE
* ----------
*   Initialise a registry over a caller table (d_parsegen_registry_init) or one
* it grows (d_parsegen_registry_init_heap), and register each stage with
* d_parsegen_registry_add. Choose one by name with d_parsegen_registry_find, or
* by what a grammar uses with d_parsegen_registry_select, which reports through
* the sink why nothing fits; d_parsegen_stage_accepts asks one stage. Release a
* heap registry with d_parsegen_registry_release.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A stage declares what it
* needs, rejects and provides, and selection reads only that.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSEGEN_REGISTRY_HEAP, with parse's heap, compiles the heap registry
* (cfg_parsegen.h). The header declares only where the build has a 64-bit
* integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/registry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STAGES
    ------
    1.  Kinds
         1.  dj_parsegen_stage_kind
    2.  The stage
         1.  dj_parsegen_stage
         2.  Stage flags
              1.  D_PARSEGEN_STAGE_DEFAULT
              2.  D_PARSEGEN_STAGE_EXPERIMENTAL
    3.  Acceptance
         1.  d_parsegen_stage_accepts
2.  THE REGISTRY
    ------------
    1.  The table
         1.  dj_parsegen_registry
         2.  Registry flags
              1.  D_PARSEGEN_REGISTRY_OWNS_STAGES
    2.  Diagnostic codes
         1.  dj_parsegen_registry_diag
3.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Registration
    3.  Enumeration
    4.  Selection
*/

#ifndef DJINTERP_C_PARSEGEN_REGISTRY_H
#define DJINTERP_C_PARSEGEN_REGISTRY_H 1

// std
#include <stddef.h>                    // size_t, NULL
// djinterp
#include "../../parse/c/diagnostic.h"  // the channel a failed query explains itself through
#include "./feature.h"                 // dj_parsegen_features,
                                       // and the subsystem umbrella
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint16_t,
                                                   // uint8_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  STAGES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_parsegen_stage_kind
//   enum: what part of the pipeline a stage occupies. The kind also decides
// how to read the stage's function table, since this level stores it as an
// opaque pointer - a registry that knew every stage's signature would have to
// be edited to admit a new kind, which is the thing being avoided. stage.h
// defines the table each of the four kinds has.
enum dj_parsegen_stage_kind
{
    D_PARSEGEN_STAGE_FRONTEND = 0,
    D_PARSEGEN_STAGE_PASS     = 1,
    D_PARSEGEN_STAGE_FAMILY   = 2,
    D_PARSEGEN_STAGE_BACKEND  = 3,
    D_PARSEGEN_STAGE_KIND_COUNT = 4,
    D_PARSEGEN_STAGE_KIND_USER  = 64
};

// 1.2    The stage
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_stage
//   struct: one registrable stage. Everything except `table` and `ctx` is
// declaration - the profile a query matches against - so a registry can be
// searched, filtered, and explained without any stage being invoked.
//   `provides` means different things per kind and the same thing in each
// case: what this stage can put into the pipeline. A frontend provides the
// features its notation can express; a pass provides what it introduces; a
// family provides what it supports; a backend provides the opcode space it
// can lower. `needs` and `rejects` are uniform: what must be present, and what
// must not.
struct dj_parsegen_stage
{
    const char*          name;
    const char*          summary;
    uint32_t             kind;
    dj_parsegen_features provides;
    dj_parsegen_features needs;
    dj_parsegen_features rejects;
    const void*          table;
    void*                ctx;
    uint16_t             family;
    uint16_t             flags;
};

// 1.2.2
// Stage flags

// 1.2.2.1
// D_PARSEGEN_STAGE_DEFAULT
//   constant: prefer this stage when several of its kind accept. Selection is
// otherwise registration order, which makes a build's choice depend on link
// order - this is how a build says which one it meant.
#define D_PARSEGEN_STAGE_DEFAULT        0x0001u

// 1.2.2.2
// D_PARSEGEN_STAGE_EXPERIMENTAL
//   constant: never selected automatically; usable only when named. A stage
// can then be registered and exercised without becoming anyone's default.
#define D_PARSEGEN_STAGE_EXPERIMENTAL   0x0002u

// 1.3    Acceptance
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Whether a stage can handle a grammar with a given capability profile.
 *
 * @note The whole selection rule, in one expression: nothing used that the
 *       stage rejects, and everything present that the stage needs.
 *
 * @param[in] _stage     the stage to test; may be NULL, which accepts nothing.
 * @param[in] _features  what the grammar uses.
 * @return 1 if the stage can handle it; 0 otherwise.
 */
D_INLINE
int
d_parsegen_stage_accepts(
    const struct dj_parsegen_stage* _stage,
    dj_parsegen_features            _features
)
{
    // no stage accepts nothing
    if (!_stage)
    {
        return 0;
    }

    return ( (!d_parsegen_features_any(_features,
                                       _stage->rejects)) &&
             (d_parsegen_features_has(_features,
                                      _stage->needs)) )
           ? 1
           : 0;
}


//==============================================================================
// 2.  THE REGISTRY
//==============================================================================

// 2.1    The table
//------------------------------------------------------------------------------
// 2.1.1
// dj_parsegen_registry
//   struct: the stages available to build a pipeline from. Storage may be
// caller-supplied or owned, as everywhere else here - and a static array is
// the common case, since a build usually links in exactly the stages it wants
// and registers them once.
struct dj_parsegen_registry
{
    struct dj_parsegen_stage* stages;
    uint32_t                  count;
    uint32_t                  capacity;
    uint8_t                   flags;
    uint8_t                   reserved[3];
};

// 2.1.2
// Registry flags

// 2.1.2.1
// D_PARSEGEN_REGISTRY_OWNS_STAGES
//   constant: the table was allocated by the registry and is freed by
// d_parsegen_registry_release.
#define D_PARSEGEN_REGISTRY_OWNS_STAGES 0x01u

// 2.2    Diagnostic codes
//------------------------------------------------------------------------------
// 2.2.1
// dj_parsegen_registry_diag
//   enum: the conditions a registry query reports, under
// D_PARSEGEN_DIAG_DOMAIN_REGISTRY - the registry's own domain, since a failed
// query is about the registry whichever kind of stage was asked for. REJECTED
// is the continuation note under NONE_ACCEPTS, one per candidate. Append-only.
enum dj_parsegen_registry_diag
{
    D_PARSEGEN_DIAG_REGISTRY_NO_SUCH_STAGE = 0,
    D_PARSEGEN_DIAG_REGISTRY_NONE_ACCEPTS  = 1,
    D_PARSEGEN_DIAG_REGISTRY_REJECTED      = 2,
    D_PARSEGEN_DIAG_REGISTRY_NO_OPERATIONS = 3,
    D_PARSEGEN_DIAG_REGISTRY_WRONG_KIND    = 4
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 3.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises a registry over a caller-supplied table.
 *
 * @note A static array is the usual shape: a build links in the stages it wants
 *       and registers them once, so nothing here need allocate at all.
 *
 * @param[out] _registry  the registry to initialise; ignored if NULL.
 * @param[out] _stages    storage for the stage table; may be NULL for an empty
 *                        registry.
 * @param[in]  _capacity  how many stages _stages holds.
 */
void
d_parsegen_registry_init(
    struct dj_parsegen_registry* _registry,
    struct dj_parsegen_stage*    _stages,
    uint32_t                     _capacity
);
#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)
/**
 * @brief Initialises a registry over a table it allocates and owns, which then
 *        grows on demand.
 *
 * @param[out] _registry  the registry to initialise; ignored if NULL.
 * @param[in]  _capacity  stages to reserve room for; 0 reserves nothing and
 *                        defers the first allocation to the first registration.
 * @return 0 on success; -1 if _registry is NULL or the allocation was refused.
 */
D_NODISCARD
int
d_parsegen_registry_init_heap(
    struct dj_parsegen_registry* _registry,
    uint32_t                     _capacity
);
#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP
/**
 * @brief Releases any table the registry owns and leaves it empty.
 *
 * @warning A registry holds stages by value but their names, summaries, and
 *          function tables by pointer. Those belong to whoever registered them
 *          and must outlive the registry; releasing it frees nothing of theirs.
 *
 * @param[in,out] _registry  the registry to release; ignored if NULL.
 */
void
d_parsegen_registry_release(
    struct dj_parsegen_registry* _registry
);

// 3.2    Registration
//------------------------------------------------------------------------------
/**
 * @brief Registers a stage.
 *
 * @note A stage is copied by value, so the caller may register from a
 *       temporary; the pointers inside it are not, so the name, summary, and
 *       function table must outlive the registry. Registering the same kind and
 *       name twice replaces the earlier entry, which is what lets a build
 *       override a framework stage with its own without unregistering anything.
 *
 * @param[in,out] _registry  the registry to register into; may be NULL.
 * @param[in]     _stage     the stage to register; may be NULL. Must carry a
 *                           name and a kind.
 * @return 0 on success; -1 on an invalid argument or when the table cannot
 *         grow.
 */
D_NODISCARD
int
d_parsegen_registry_add(
    struct dj_parsegen_registry*    _registry,
    const struct dj_parsegen_stage* _stage
);

// 3.3    Enumeration
//------------------------------------------------------------------------------
/**
 * @brief The stage at an index.
 *
 * @param[in] _registry  the registry to read; may be NULL.
 * @param[in] _index     zero-based index in registration order.
 * @return A pointer to the stage, or NULL when the index names none.
 */
D_INLINE
const struct dj_parsegen_stage*
d_parsegen_registry_at(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _index
)
{
    // reject a missing registry, absent storage, and an index past the table
    if ( (!_registry)                  ||
         (!_registry->stages)          ||
         (_index >= _registry->count)  )
    {
        return NULL;
    }

    return &_registry->stages[_index];
}

/**
 * @brief How many stages of one kind are registered.
 *
 * @param[in] _registry  the registry to read; may be NULL.
 * @param[in] _kind      the stage kind to count.
 * @return The count, which is 0 for a missing registry.
 */
uint32_t
d_parsegen_registry_count_of(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind
);

/**
 * @brief Writes the names of every stage of one kind, separated by ", ".
 *
 * @note This is the second half of a useful "no such stage" diagnostic: telling
 *       a caller that `abnf` is not registered is only half an answer, and the
 *       other half is which frontends are.
 *
 * @param[in]  _registry  the registry to read; may be NULL.
 * @param[in]  _kind      the stage kind to list.
 * @param[out] _out       the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size      the size of _out in bytes, including the terminator.
 * @return The number of characters the full listing would occupy, excluding the
 *         terminator.
 */
size_t
d_parsegen_registry_render(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    char*                              _out,
    size_t                             _size
);

// 3.4    Selection
//------------------------------------------------------------------------------
//   find names a stage explicitly; select asks the registry to choose. Both
// explain a failure through the sink rather than merely returning NULL, since
// "which of my stages could have done this, and what stopped each of them" is
// the only question a caller has at that point.
/**
 * @brief The stage of one kind registered under a name.
 *
 * @note This is the caller saying which stage it wants. When there is no such
 *       stage the diagnostic lists the ones there are, because the next thing
 *       the caller needs is the spelling it should have used.
 *
 * @param[in]     _registry  the registry to search; may be NULL.
 * @param[in]     _kind      the stage kind to search.
 * @param[in]     _name      the name to match exactly; may be NULL.
 * @param[in,out] _diag      the sink to explain a failure through; may be NULL.
 * @return The stage, or NULL when none matches.
 */
const struct dj_parsegen_stage*
d_parsegen_registry_find(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    const char*                        _name,
    struct dj_parse_diag_sink*         _diag
);

/**
 * @brief The stage of one kind best suited to a capability profile.
 *
 * @note Registration order decides between stages that all accept, unless one
 *       is marked default - so a build's choice is a declaration rather than an
 *       accident of link order. An experimental stage is never selected; it
 *       must be named.
 *       When nothing accepts, every candidate is reported with the reason it
 *       was ruled out. That listing is the actual product of this function: "no
 *       family accepts this grammar" is not an answer, and "peg rejects
 *       LEFT_RECURSION; lr needs TOKEN_STREAM" is.
 *
 * @param[in]     _registry  the registry to search; may be NULL.
 * @param[in]     _kind      the stage kind to select from.
 * @param[in]     _features  what the grammar uses.
 * @param[in,out] _diag      the sink to explain a failure through; may be NULL.
 * @return The selected stage, or NULL when none accepts.
 */
const struct dj_parsegen_stage*
d_parsegen_registry_select(
    const struct dj_parsegen_registry* _registry,
    uint32_t                           _kind,
    dj_parsegen_features               _features,
    struct dj_parse_diag_sink*         _diag
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_REGISTRY_H
