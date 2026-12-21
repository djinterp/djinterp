/*******************************************************************************
* djinterp [parse]                                                    settings.c
*
* Parse's settings group (settings.h): the schema, the djin over storage of
* its own, its registration, and the readers expression core v2 and the
* diagnostics consult.
*   The djin's frame is made over its storage the first time it is
* registered, before the program's threads start, and keeps its variables
* when it is taken off and registered again. The reader reads each row
* through a cache, which reads the frame again only when a binding anywhere
* in its chain has moved the generation.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/settings.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/settings.h"  // corresponding header

#if (D_INTERNAL_PARSE_SETTINGS == 1)

// std
#include <stddef.h>  // NULL
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the switches
#include "../../../../../inc/djinterp/modules/parse/c/expr/parse.h"  // the core's settings


//==============================================================================
// 1.  THE dj_internal_schema
//==============================================================================

// D_INTERNAL_PARSE_SETTINGS_BINDINGS
//   constant: the djin's room for bindings: one per source, per row bound,
// for the six sources and the six rows, with room to spare.
#define D_INTERNAL_PARSE_SETTINGS_BINDINGS  48u

// D_INTERNAL_PARSE_SETTINGS_TEXT
//   constant: the djin's text arena; its rows hold no text of their own.
#define D_INTERNAL_PARSE_SETTINGS_TEXT      64u

// dj_internal_expr_depths
//   constant: the depth guard's named value.
static const struct dj_option_env_name dj_internal_expr_depths[] =
{
    { "unbounded", (int64_t)D_PARSE_EXPR_DEPTH_UNBOUNDED }
};

// dj_internal_expr_orders
//   constant: the error order's names, the values cfg_parse.h gives the knob.
static const struct dj_option_env_name dj_internal_expr_orders[] =
{
    { "leftmost",        (int64_t)D_PARSE_EXPR_ORDER_LEFTMOST        },
    { "structure_first", (int64_t)D_PARSE_EXPR_ORDER_STRUCTURE_FIRST }
};

// dj_internal_schema
//   constant: the rows, in enum dj_parse_setting's order.
static const struct dj_option_env_var dj_internal_schema[D_PARSE_SETTINGS] =
{
    D_OPTION_ENV_INT_RANGE_KNOB_NAMED("expr_max_depth",
                                      D_CFG_PARSE_EXPR_MAX_DEPTH,
                                      1,
                                      65535,
                                      dj_internal_expr_depths,
                                      "the depth guard: 1 to 65535, or "
                                      "unbounded"),
    D_OPTION_ENV_INT_RANGE_KNOB("expr_max_errors",
                                D_CFG_PARSE_EXPR_MAX_ERRORS,
                                1,
                                65535,
                                "errors before a parse stops: 1 to 65535"),
    D_OPTION_ENV_CHOICE_KNOB("expr_error_order",
                             dj_internal_expr_orders,
                             D_CFG_PARSE_EXPR_ERROR_ORDER,
                             "which error is the error: leftmost or "
                             "structure_first"),
    D_OPTION_ENV_BOOL_KNOB("diag_text",
                           D_CFG_PARSE_DIAG_TEXT,
                           "whether diagnostics carry their text; on only "
                           "where the build has it (D_CFG_PARSE_DIAG_TEXT)"),
    D_OPTION_ENV_BOOL_KNOB("diag_facts",
                           D_CFG_PARSE_DIAG_FACTS,
                           "whether diagnostics carry their facts; on only "
                           "where the build has them "
                           "(D_CFG_PARSE_DIAG_FACTS)"),
    D_OPTION_ENV_BOOL_KNOB("log",
                           D_CFG_PARSE_LOG,
                           "whether parse's diagnostics are written to the "
                           "log; on only where the build has parse's log "
                           "unit (D_CFG_PARSE_LOG)")
};


//==============================================================================
// 2.  THE DJIN
//==============================================================================

// dj_internal_parse_djin_storage
//   struct: the djin's storage.
D_OPTION_ENV_DECLARE(dj_internal_parse_djin_storage,
                     D_INTERNAL_PARSE_SETTINGS_BINDINGS,
                     D_PARSE_SETTINGS,
                     D_INTERNAL_PARSE_SETTINGS_TEXT);

// dj_internal_parse_djin_state
//   struct: the djin: its frame, the storage the frame points into, whether
// the frame is made, its first row's id as the frame stands, the registry
// it is in, and a cache per row.
struct dj_internal_parse_djin_state
{
    struct dj_option_env                  frame;
    struct dj_internal_parse_djin_storage storage;
    bool                                  made;
    uint32_t                              base;
    struct dj_option_env_registry*        registry;
    struct dj_option_env_cache            cache[D_PARSE_SETTINGS];
};

// dj_internal_parse_djin
//   variable: the djin `parse`.
static struct dj_internal_parse_djin_state dj_internal_parse_djin;

/**
 * @brief The first row's id, found by name: a frame's ids change with its
 *        depth, so it is found again whenever the frame gains or loses a
 *        parent.
 *
 * @return the first row's id, or D_OPTION_ENV_NONE when the frame does not hold
 *         it.
 */
static uint32_t
d_internal_parse_base(void)
{
    const struct dj_option_result r =
        d_option_env_find(&dj_internal_parse_djin.frame,
                          dj_internal_schema[0].name,
                          strlen(dj_internal_schema[0].name));

    return (r.is_ok) ? r.payload.value : D_OPTION_ENV_NONE;
}

/**
 * @brief Makes the djin's frame over its storage, named `parse`, with the
 *        schema declared, once.
 *
 * @return a success once the frame is made, at once when it was made before;
 *         otherwise the failure making it.
 */
static struct dj_option_result
d_internal_parse_make(void)
{
    struct dj_internal_parse_djin_state* const d = &dj_internal_parse_djin;

    // made once
    if (d->made)
    {
        return d_option_ok(0u);
    }

    struct dj_option_result r = D_OPTION_ENV_VIEW(&d->frame,
                                                  d->storage);

    // the frame named
    if (r.is_ok)
    {
        r = d_option_env_set_name(&d->frame,
                                  "parse");
    }

    // and its schema declared
    if (r.is_ok)
    {
        r = d_option_env_declare_all(&d->frame,
                                     dj_internal_schema,
                                     (uint32_t)D_PARSE_SETTINGS);
    }

    d->made = r.is_ok;
    d->base = (d->made) ? d_internal_parse_base() : D_OPTION_ENV_NONE;

    return r;
}

/**
 * @brief The reader the core consults: each row through its cache.
 *
 * @param[in,out] _settings  receives each setting's value in force.
 */
static void
d_internal_parse_read(
    struct dj_parse_expr_settings* _settings
)
{
    struct dj_internal_parse_djin_state* const d    = &dj_internal_parse_djin;
    const uint32_t                             base = d->base;

    // not registered: the reader leaves the knobs' values
    if (base == D_OPTION_ENV_NONE)
    {
        return;
    }

    _settings->max_depth   =
        (uint32_t)d_option_env_cached(&d->frame,
                                      D_OPTION_ENV_GLOBAL,
                                      base + D_PARSE_SETTING_EXPR_MAX_DEPTH,
                                      &d->cache[0])->integer;
    _settings->max_errors  =
        (uint32_t)d_option_env_cached(&d->frame,
                                      D_OPTION_ENV_GLOBAL,
                                      base + D_PARSE_SETTING_EXPR_MAX_ERRORS,
                                      &d->cache[1])->integer;
    _settings->error_order =
        (uint8_t)d_option_env_cached(&d->frame,
                                     D_OPTION_ENV_GLOBAL,
                                     base + D_PARSE_SETTING_EXPR_ERROR_ORDER,
                                     &d->cache[2])->integer;

    return;
}

/**
 * @brief One of the diagnostics' switches, through its row's cache.
 *
 * @param[in,out] _d    the djin, whose frame is read and whose cache is kept.
 * @param[in]     _row  the switch's row, as an offset from the djin's base.
 * @return 1 when the switch is on, 0 when it is off.
 */
static uint8_t
d_internal_parse_switch(
    struct dj_internal_parse_djin_state* _d,
    uint32_t                             _row
)
{
    return (uint8_t)(d_option_env_cached(&_d->frame,
                                         D_OPTION_ENV_GLOBAL,
                                         _d->base + _row,
                                         &_d->cache[_row])->integer != 0);
}

/**
 * @brief The reader the diagnostics consult (d_parse_diag_settings): the three
 *        switches' rows through their caches. diagnostic.c keeps each to what
 *        the build has.
 *
 * @param[in,out] _settings  receives the three switches' values in force.
 */
static void
d_internal_parse_read_diag(
    struct dj_parse_diag_settings* _settings
)
{
    struct dj_internal_parse_djin_state* const d    = &dj_internal_parse_djin;
    const uint32_t                             base = d->base;

    // not registered: the reader leaves the knobs' values
    if (base == D_OPTION_ENV_NONE)
    {
        return;
    }

    _settings->text  = d_internal_parse_switch(d,
                                               D_PARSE_SETTING_DIAG_TEXT);
    _settings->facts = d_internal_parse_switch(d,
                                               D_PARSE_SETTING_DIAG_FACTS);
    _settings->log   = d_internal_parse_switch(d,
                                               D_PARSE_SETTING_LOG);

    return;
}


//==============================================================================
// 3.  REGISTERING
//==============================================================================

/*
d_parse_register
  Makes the djin once, adds it to the registry, and installs the reader.
*/
struct dj_option_result
d_parse_register(
    struct dj_option_env_registry* _registry
)
{
    struct dj_internal_parse_djin_state* const d        =
        &dj_internal_parse_djin;
    struct dj_option_env_registry* const       registry =
        (_registry) ? _registry : d_option_env_registry();
    struct dj_option_result                    r        =
        d_internal_parse_make();

    // the frame could not be made
    if (!r.is_ok)
    {
        return r;
    }

    r = d_option_env_registry_add(registry,
                                  &d->frame);

    // registered: readers installed, the cache cleared
    if (r.is_ok)
    {
        d->registry = registry;
        d->base     = d_internal_parse_base();
        memset(d->cache,
               0,
               sizeof(d->cache));
        d_parse_expr_settings_from(d_internal_parse_read);
        d_parse_diag_settings_from(d_internal_parse_read_diag);
    }

    return r;
}

/*
d_parse_unregister
  The registry's remove, and the core back on its knobs.
*/
struct dj_option_result
d_parse_unregister(void)
{
    struct dj_internal_parse_djin_state* const d = &dj_internal_parse_djin;

    // nothing registered to take off
    if (!d->registry)
    {
        return d_option_fail(D_OPTION_STATUS_KEY_ABSENT);
    }

    d_parse_expr_settings_from(NULL);
    d_parse_diag_settings_from(NULL);
    struct dj_option_result r = d_option_env_registry_remove(d->registry,
                                                             &d->frame);
    d->registry = NULL;
    d->base     = d_internal_parse_base();
    memset(d->cache,
           0,
           sizeof(d->cache));

    return r;
}

/*
d_parse_djin
  The frame, made if it is not yet.
*/
struct dj_option_env*
d_parse_djin(void)
{
    (void)d_internal_parse_make();

    return &dj_internal_parse_djin.frame;
}

/*
d_parse_setting_id
  The first row's id plus the row's place: a schema's ids are consecutive.
*/
uint32_t
d_parse_setting_id(
    int _setting
)
{
    (void)d_internal_parse_make();

    // a setting out of range, or the djin not registered
    if ( (_setting < 0)                       ||
         (_setting >= (int)D_PARSE_SETTINGS)  ||
         (dj_internal_parse_djin.base == D_OPTION_ENV_NONE) )
    {
        return D_OPTION_ENV_NONE;
    }

    return dj_internal_parse_djin.base + (uint32_t)_setting;
}


#endif  // D_INTERNAL_PARSE_SETTINGS
