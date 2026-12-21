/*******************************************************************************
* djinterp [interp]                                                  djin_desc.c
*
*   A djin, a frame and a djin's command as desc's facts, declared in
* djin_desc.h. The settings are the option core's own reading of them
* (option_env_desc.h), so that describe, help and `get --show-origin` cannot
* disagree; this unit adds only what a djin record holds.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/interp/c/djin_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/interp/c/djin_desc.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/option/option_env_desc.h"  // d_option_env_describe
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t,
                                                          // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  THE FACTS
//==============================================================================

/**
 * @brief Gives one text fact, or nothing where the text is null.
 *
 * @param[in,out] _sink        the sink.
 * @param[in]     _key         the fact's key.
 * @param[in]     _text        its text, or NULL for no fact.
 * @param[in]     _layer       its layer.
 * @param[in]     _importance  its importance.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static
int
d_internal_djin_desc_text(
    struct dj_desc_sink* _sink,
    const char*          _key,
    const char*          _text,
    uint32_t             _layer,
    uint32_t             _importance
)
{
    // no text, no fact
    if (_text == NULL)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    return d_desc_emit(_sink,
                       _key,
                       NULL,
                       d_ostream_value_text(_text),
                       _layer,
                       _importance,
                       (uint32_t)D_DESC_TRUTH_IMPLEMENTATION);
}

/**
 * @brief Gives a frame's settings, a level of their own, with what each
 *        accepts; nothing for a null frame.
 *
 * @param[in]     _frame  the frame, or NULL.
 * @param[in,out] _sink   the sink.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static
int
d_internal_djin_desc_settings(
    const struct dj_option_env* _frame,
    struct dj_desc_sink*        _sink
)
{
    // no frame, or a sink that stopped before its level
    if ( (_frame == NULL) ||
         (d_desc_enter(_sink,
                       "settings",
                       NULL) == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    const int stopped = d_option_env_describe(_frame,
                                              _sink,
                                              D_OPTION_ENV_DESC_ACCEPTS);
    d_desc_leave(_sink);

    return ( (stopped == 1) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

/**
 * @brief Gives each of a djin's commands as a level keyed by its name, holding
 *        its summary; nothing for a djin with none.
 *
 * @param[in]     _djin  the djin.
 * @param[in,out] _sink  the sink.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static
int
d_internal_djin_desc_commands(
    const struct dj_djin* _djin,
    struct dj_desc_sink*  _sink
)
{
    // no commands, or a sink that stopped before their level
    if ( (_djin->commands == NULL)     ||
         (_djin->command_count == 0u)  ||
         (d_desc_enter(_sink,
                       "commands",
                       NULL) == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    int stopped = 0;

    // each command a level of its own, while the sink takes them
    for (size_t i = 0u;
         ( (stopped == 0) &&
           (i < _djin->command_count) );
         ++i)
    {
        // its summary in its level
        if (d_desc_enter(_sink,
                         _djin->commands[i].name,
                         NULL) != 0)
        {
            stopped = d_internal_djin_desc_text(_sink,
                                                "summary",
                                                _djin->commands[i].summary,
                                                (uint32_t)D_DESC_LAYER_INTENT,
                                                0u);
            d_desc_leave(_sink);
        }

        stopped = (_sink->stopped != 0u) ? 1 : stopped;
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}


//==============================================================================
// 2.  THE DESCRIBERS
//==============================================================================

/*
d_djin_describer
  Identity, intent, the commands, the settings, then the djin's own.
*/
int
d_djin_describer(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_djin* const djin = (const struct dj_djin*)_object;

    // parameter validation
    if ( (djin == NULL) ||
         (_sink == NULL) )
    {
        return -1;
    }

    // the record's own facts
    if ( (d_internal_djin_desc_text(_sink,
                                    "name",
                                    djin->name,
                                    (uint32_t)D_DESC_LAYER_IDENTITY,
                                    0u) != 0)         ||
         (d_internal_djin_desc_text(_sink,
                                    "version",
                                    djin->version,
                                    (uint32_t)D_DESC_LAYER_IDENTITY,
                                    0u) != 0)         ||
         (d_internal_djin_desc_text(_sink,
                                    "summary",
                                    djin->summary,
                                    (uint32_t)D_DESC_LAYER_INTENT,
                                    0u) != 0)         ||
         (d_internal_djin_desc_commands(djin,
                                        _sink) != 0)  ||
         (d_internal_djin_desc_settings(djin->settings,
                                        _sink) != 0) )
    {
        return 1;
    }

    // and its describe slot's
    if (djin->describe != NULL)
    {
        (void)djin->describe(djin,
                             _sink);
    }

    return (_sink->stopped != 0u) ? 1 : 0;
}

/*
d_djin_frame_describer
  A frame's name, then its settings.
*/
int
d_djin_frame_describer(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_option_env* const frame =
        (const struct dj_option_env*)_object;

    // parameter validation
    if ( (frame == NULL) ||
         (_sink == NULL) )
    {
        return -1;
    }

    // its name, then its settings
    if (d_internal_djin_desc_text(_sink,
                                  "name",
                                  frame->name,
                                  (uint32_t)D_DESC_LAYER_IDENTITY,
                                  0u) != 0)
    {
        return 1;
    }

    return d_internal_djin_desc_settings(frame,
                                         _sink);
}

/*
d_djin_command_describer
  The djin's name, then the command's name and summary.
*/
int
d_djin_command_describer(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_djin_command_of* const of =
        (const struct dj_djin_command_of*)_object;

    // parameter validation
    if ( (of == NULL)           ||
         (of->djin == NULL)     ||
         (of->command == NULL)  ||
         (_sink == NULL) )
    {
        return -1;
    }

    // the djin's name, the command's name and its summary
    if ( (d_internal_djin_desc_text(_sink,
                                    "djin",
                                    of->djin->name,
                                    (uint32_t)D_DESC_LAYER_IDENTITY,
                                    0u) != 0) ||
         (d_internal_djin_desc_text(_sink,
                                    "name",
                                    of->command->name,
                                    (uint32_t)D_DESC_LAYER_IDENTITY,
                                    0u) != 0) )
    {
        return 1;
    }

    return d_internal_djin_desc_text(_sink,
                                     "summary",
                                     of->command->summary,
                                     (uint32_t)D_DESC_LAYER_INTENT,
                                     0u);
}


#endif  // RE_STD_HAS_INT64
