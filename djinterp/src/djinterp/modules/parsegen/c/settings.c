/*******************************************************************************
* djinterp [parsegen]                                                 settings.c
*
* parsegen's settings group (settings.h): the slider's names, the djin made
* from its table, its registration, and the reader the GLR parse consults.
*   The djin is static and ready before the program runs. The reader reads
* each row through a cache, which reads the frame again only when a binding
* anywhere in its chain has moved the generation; the caches are emptied
* whenever the djin goes into a registry or comes out of one, as its rows'
* ids change with its depth.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/settings.c
* link(s):   /docs/djinterp/modules/parsegen/c/BINARIZED.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/settings.h"  // corresponding header

#if ( (D_INTERNAL_PARSEGEN_SETTINGS == 1)  &&                                  \
      defined(INT64_MAX) )

// std
#include <stddef.h>  // NULL
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // d_parsegen_parse_settings_from


//==============================================================================
// 1.  THE DJIN
//==============================================================================

// dj_internal_parsegen_slider
//   constant: the slider's names, the values cfg_parsegen.h gives them.
static const struct dj_option_env_name dj_internal_parsegen_slider[] =
{
    { "all",   (int64_t)D_PARSEGEN_BINARIZE_ALL   },
    { "auto",  (int64_t)D_PARSEGEN_BINARIZE_AUTO  },
    { "never", (int64_t)D_PARSEGEN_BINARIZE_NEVER }
};

// the djin `parsegen`, from its table
D_OPTION_ENV_DJIN_DEFINE(parsegen,
                         "parsegen",
                         D_PARSEGEN_SETTINGS,
                         D_PARSEGEN_SETTINGS_SCOPES)

// dj_internal_parsegen_state
//   struct: the registry the djin is in, NULL for none, and a cache for each
// row.
struct dj_internal_parsegen_state
{
    struct dj_option_env_registry* registry;
    struct dj_option_env_cache     cache[d_parsegen_settings];
};

// dj_internal_parsegen
//   variable: the djin's registration and caches.
static struct dj_internal_parsegen_state dj_internal_parsegen;

/**
 * @brief One row as an unsigned 32-bit value, through its cache.
 *
 * @param[in] _place  the row's place, d_parsegen_setting_<row>.
 * @return the row's value; 0 where the frame does not hold it, which the
 *         parse reads as its knob.
 */
static uint32_t
d_internal_parsegen_row(
    uint32_t _place
)
{
    const int64_t value =
        d_option_env_cached(d_parsegen_djin(),
                            D_OPTION_ENV_GLOBAL,
                            D_OPTION_ENV_ID(d_parsegen_djin()->depth,
                                            _place),
                            &dj_internal_parsegen.cache[_place])->integer;

    // a value outside a row's range is not one it holds
    return ( (value < 0)                      ||
             (value > INT64_C(4294967295)) )
           ? 0u : (uint32_t)value;
}

/**
 * @brief The reader the GLR parse consults: each row, through its cache.
 *
 * @param[in,out] _settings  the knobs' values; receives the rows'.
 */
static void
d_internal_parsegen_read(
    struct dj_parsegen_parse_settings* _settings
)
{
    // not registered: the knobs' values stand
    if (dj_internal_parsegen.registry == NULL)
    {
        return;
    }

    _settings->binarize_from    =
        d_internal_parsegen_row((uint32_t)d_parsegen_setting_glr_binarize_from);
    _settings->max_stack_nodes  =
        d_internal_parsegen_row(
            (uint32_t)d_parsegen_setting_glr_max_stack_nodes);
    _settings->max_forest_nodes =
        d_internal_parsegen_row((uint32_t)d_parsegen_setting_glr_max_forest);
    _settings->max_empty_values =
        d_internal_parsegen_row(
            (uint32_t)d_parsegen_setting_glr_max_empty_values);
    _settings->max_partials     =
        d_internal_parsegen_row((uint32_t)d_parsegen_setting_glr_max_partials);
    _settings->warnings         =
        (d_internal_parsegen_row((uint32_t)d_parsegen_setting_glr_warnings) !=
         0u) ? 1u : 0u;

    return;
}


//==============================================================================
// 2.  REGISTERING
//==============================================================================

/*
d_parsegen_register
  Adds the djin to the registry given, or the program's, then empties the
caches and installs the reader.
*/
struct dj_option_result
d_parsegen_register(
    struct dj_option_env_registry* _registry
)
{
    struct dj_option_env_registry* const registry =
        (_registry != NULL) ? _registry : d_option_env_registry();
    const struct dj_option_result        r        =
        d_option_env_registry_add(registry,
                                  d_parsegen_djin());

    // registered: the caches emptied, the reader installed
    if (r.is_ok)
    {
        dj_internal_parsegen.registry = registry;
        memset(dj_internal_parsegen.cache,
               0,
               sizeof(dj_internal_parsegen.cache));
        d_parsegen_parse_settings_from(d_internal_parsegen_read);
    }

    return r;
}

/*
d_parsegen_unregister
  The reader taken out first, then the registry's remove, and the caches
emptied.
*/
struct dj_option_result
d_parsegen_unregister(void)
{
    // nothing registered to take off
    if (dj_internal_parsegen.registry == NULL)
    {
        return d_option_fail(D_OPTION_STATUS_KEY_ABSENT);
    }

    d_parsegen_parse_settings_from(NULL);

    const struct dj_option_result r =
        d_option_env_registry_remove(dj_internal_parsegen.registry,
                                     d_parsegen_djin());
    dj_internal_parsegen.registry = NULL;
    memset(dj_internal_parsegen.cache,
           0,
           sizeof(dj_internal_parsegen.cache));

    return r;
}


#endif  // D_INTERNAL_PARSEGEN_SETTINGS && INT64_MAX
