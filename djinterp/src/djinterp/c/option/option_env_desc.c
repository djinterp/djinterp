/*******************************************************************************
* djinterp [option]                                            option_env_desc.c
*
*   A frame's settings as desc facts: each visible variable a level, with its
* value in force, source, default, knob, help and refused sources, and on
* request its layers, what it accepts, and each scope's settings.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/option/option_env_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/option/option_env_desc.h"  // corresponding header

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  NAMES
//==============================================================================

// dj_internal_option_env_kind_names, dj_internal_option_env_source_names,
// dj_internal_option_env_index_keys
//   variables: the words a kind and a source are written by, and the keys of
// a setting's layers, by number; every one static, so a collecting machine
// may keep them.
static const char* const dj_internal_option_env_kind_names[] =
{
    "none", "bool", "int", "real", "text", "choice", "flags"
};

static const char* const dj_internal_option_env_source_names[] =
{
    "default", "program", "file", "environment", "command_line", "override"
};

static const char* const
dj_internal_option_env_index_keys[D_OPTION_ENV_DESC_LAYERS_MAX] =
{
    "0", "1", "2",  "3",  "4",  "5",  "6",  "7",
    "8", "9", "10", "11", "12", "13", "14", "15"
};

/**
 * @brief A kind's or a source's word, by number.
 *
 * @param[in] _table  the words.
 * @param[in] _count  how many there are.
 * @param[in] _at     the number.
 * @return the word, or "?" for a number past the table or below it.
 */
static
const char*
d_internal_option_env_desc_word(
    const char* const* _table,
    size_t             _count,
    int32_t            _at
)
{
    return ( (_at >= 0) &&
             ((size_t)_at < _count) ) ? _table[_at] : "?";
}


//==============================================================================
// 2.  VALUES
//==============================================================================

/**
 * @brief The name a row gives an integer, among its names.
 *
 * @param[in] _decl     the row.
 * @param[in] _integer  the integer.
 * @return the name, borrowed from the row; null for none.
 */
static
const char*
d_internal_option_env_desc_name_of(
    const struct dj_option_env_var* _decl,
    int64_t                         _integer
)
{
    // the name a value is known by, where it has one
    for (uint32_t i = 0u;
         ( (_decl->names != NULL) &&
           (i < _decl->name_count) );
         ++i)
    {
        if (_decl->names[i].value == _integer)
        {
            return _decl->names[i].name;
        }
    }

    return NULL;
}

/**
 * @brief One value as a fact of its kind: a bool, an integer or its name, a
 *        real, text.
 *
 * @param[in,out] _sink        the sink.
 * @param[in]     _key         the fact's key.
 * @param[in]     _decl        the row.
 * @param[in]     _value       the value.
 * @param[in]     _layer       the fact's layer.
 * @param[in]     _importance  its importance.
 * @param[in]     _truth       where it comes from.
 * @return 1 when the sink stopped, else 0.
 *
 * Flags become a level with a true fact for each name whose bits are all set,
 * entered only where its facts are wanted, so no empty level is written.
 */
static
int
d_internal_option_env_desc_value(
    struct dj_desc_sink*              _sink,
    const char*                       _key,
    const struct dj_option_env_var*   _decl,
    const struct dj_option_env_value* _value,
    uint32_t                          _layer,
    uint32_t                          _importance,
    uint32_t                          _truth
)
{
    struct dj_ostream_value value = d_ostream_value_none();
    const char*             name  = NULL;
    int                     stopped = 0;

    switch (_decl->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            value = d_ostream_value_bool((_value->integer != 0) ? 1 : 0);
            break;
        case D_OPTION_ENV_KIND_INT:
        case D_OPTION_ENV_KIND_CHOICE:
            name  = d_internal_option_env_desc_name_of(_decl,
                                                       _value->integer);
            value = (name != NULL) ? d_ostream_value_text(name)
                                   : d_ostream_value_int64(_value->integer);
            break;
        case D_OPTION_ENV_KIND_REAL:
            value = d_ostream_value_real(_value->real);
            break;
        case D_OPTION_ENV_KIND_TEXT:
            value = d_ostream_value_text(_value->text);
            break;
        case D_OPTION_ENV_KIND_FLAGS:
            // a level only where its facts are wanted, so none is empty
            if ( (d_desc_wants(_sink,
                               _layer,
                               _importance) == 0) ||
                 (d_desc_enter(_sink,
                               _key,
                               NULL) == 0) )
            {
                return (_sink->stopped != 0u) ? 1 : 0;
            }

            // each named flag the value holds
            for (uint32_t i = 0u;
                 ( (stopped == 0) &&
                   (i < _decl->name_count) );
                 ++i)
            {
                if ( (_decl->names[i].value != 0) &&
                     ((_value->integer & _decl->names[i].value) ==
                      _decl->names[i].value) )
                {
                    stopped = d_desc_emit(_sink,
                                          _decl->names[i].name,
                                          NULL,
                                          d_ostream_value_bool(1),
                                          _layer,
                                          _importance,
                                          _truth);
                }
            }

            d_desc_leave(_sink);

            return (stopped != 0) ? 1 : ((_sink->stopped != 0u) ? 1 : 0);
        default:
            break;
    }

    return d_desc_emit(_sink,
                       _key,
                       NULL,
                       value,
                       _layer,
                       _importance,
                       _truth);
}

/**
 * @brief A row's default as a value.
 *
 * @param[in]  _decl   the row.
 * @param[out] _value  the value: its integer, real or text.
 */
static
void
d_internal_option_env_desc_default(
    const struct dj_option_env_var* _decl,
    struct dj_option_env_value*     _value
)
{
    _value->text    = _decl->text;
    _value->integer = _decl->integer;
    _value->real    = _decl->real;
    _value->kind    = _decl->kind;
    _value->bound   = 0;
    _value->source  = D_OPTION_ENV_SOURCE_DEFAULT;
    _value->depth   = D_OPTION_ENV_NONE;

    return;
}


//==============================================================================
// 3.  ONE SETTING
//==============================================================================

/**
 * @brief The sources a row refuses, as a level of true facts.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _decl  the row.
 * @return 1 when the sink stopped, else 0. Nothing is written for a row that
 *         refuses none.
 */
static
int
d_internal_option_env_desc_refuses(
    struct dj_desc_sink*            _sink,
    const struct dj_option_env_var* _decl
)
{
    int     stopped = 0;

    // no refusals, or nobody wants them at this importance
    if ( (_decl->refused == 0u)   ||
         (d_desc_wants(_sink,
                       D_DESC_LAYER_POLICY,
                       2u) == 0)  ||
         (d_desc_enter(_sink,
                       "refuses",
                       "refuses") == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each source the setting refuses
    for (int32_t source = 0;
         ( (stopped == 0) &&
           (source < (int32_t)D_OPTION_ENV_SOURCES) );
         ++source)
    {
        if ((_decl->refused & D_OPTION_ENV_REFUSES(source)) != 0u)
        {
            stopped = d_desc_emit(_sink,
                                  dj_internal_option_env_source_names[source],
                                  NULL,
                                  d_ostream_value_bool(1),
                                  D_DESC_LAYER_POLICY,
                                  2u,
                                  D_DESC_TRUTH_BUILD);
        }
    }

    d_desc_leave(_sink);

    return stopped;
}

/**
 * @brief A level of names, each with its integer.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _key    the level's key.
 * @param[in]     _names  the names.
 * @param[in]     _count  how many.
 * @return 1 when the sink stopped, else 0. Nothing is written for no names.
 *
 * Used for a row's names and for those it leaves unbuilt.
 */
static
int
d_internal_option_env_desc_names(
    struct dj_desc_sink*             _sink,
    const char*                      _key,
    const struct dj_option_env_name* _names,
    uint32_t                         _count
)
{
    int      stopped = 0;

    // no names, or nobody wants them at this importance
    if ( (_count == 0u)           ||
         (_names == NULL)         ||
         (d_desc_wants(_sink,
                       D_DESC_LAYER_POLICY,
                       3u) == 0)  ||
         (d_desc_enter(_sink,
                       _key,
                       _key) == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each name, while the sink takes them
    for (uint32_t i = 0u;
         ( (stopped == 0) &&
           (i < _count) );
         ++i)
    {
        stopped = d_desc_emit(_sink,
                              _names[i].name,
                              NULL,
                              d_ostream_value_int64(_names[i].value),
                              D_DESC_LAYER_POLICY,
                              3u,
                              D_DESC_TRUTH_BUILD);
    }

    d_desc_leave(_sink);

    return stopped;
}

/**
 * @brief What a row accepts: an int's range, and the names of an int, a choice
 *        or flags, with those ruled but not built.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _decl  the row.
 * @return 1 when the sink stopped, else 0.
 */
static
int
d_internal_option_env_desc_accepts(
    struct dj_desc_sink*            _sink,
    const struct dj_option_env_var* _decl
)
{
    int stopped = 0;

    // an int setting gives its range
    if (_decl->kind == D_OPTION_ENV_KIND_INT)
    {
        stopped = d_desc_emit(_sink,
                              "minimum",
                              "least",
                              d_ostream_value_int64(_decl->minimum),
                              D_DESC_LAYER_POLICY,
                              3u,
                              D_DESC_TRUTH_BUILD);
        stopped = (stopped != 0)
                      ? 1
                      : d_desc_emit(_sink,
                                    "maximum",
                                    "most",
                                    d_ostream_value_int64(_decl->maximum),
                                    D_DESC_LAYER_POLICY,
                                    3u,
                                    D_DESC_TRUTH_BUILD);
    }

    stopped = (stopped != 0)
                  ? 1
                  : d_internal_option_env_desc_names(_sink,
                                                     "names",
                                                     _decl->names,
                                                     _decl->name_count);

    return (stopped != 0)
               ? 1
               : d_internal_option_env_desc_names(_sink,
                                                  "unbuilt",
                                                  _decl->unbuilt,
                                                  _decl->unbuilt_count);
}

/**
 * @brief Every binding that bears on a setting, in force first, the default
 *        last.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _env    the frame.
 * @param[in]     _scope  the scope read in.
 * @param[in]     _var    the setting's id.
 * @param[in]     _decl   the row.
 * @return 1 when the sink stopped, else 0.
 *
 * Each binding is a level keyed by its place, with its source, its value and
 * whether it is the one in force; at most D_OPTION_ENV_DESC_LAYERS_MAX, the
 * default's kept last.
 */
static
int
d_internal_option_env_desc_layers(
    struct dj_desc_sink*            _sink,
    const struct dj_option_env*     _env,
    uint32_t                        _scope,
    uint32_t                        _var,
    const struct dj_option_env_var* _decl
)
{
    struct dj_option_env_layer layers[D_OPTION_ENV_DESC_LAYERS_MAX] = { 0 };
    int                        stopped = 0;

    size_t count = d_option_env_layers(_env,
                                       _scope,
                                       _var,
                                       layers,
                                       (size_t)D_OPTION_ENV_DESC_LAYERS_MAX);

    // no layers to show, or nobody wants them
    if ( (count == (size_t)-1)    ||
         (d_desc_wants(_sink,
                       D_DESC_LAYER_PROVENANCE,
                       3u) == 0)  ||
         (d_desc_enter(_sink,
                       "layers",
                       "layers") == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    count = (count < (size_t)D_OPTION_ENV_DESC_LAYERS_MAX)
                ? count : (size_t)D_OPTION_ENV_DESC_LAYERS_MAX;

    // each layer the value passed through, a level down
    for (size_t i = 0u;
         ( (stopped == 0) &&
           (i < count) );
         ++i)
    {
        if (d_desc_enter(_sink,
                         dj_internal_option_env_index_keys[i],
                         NULL) == 0)
        {
            stopped = (_sink->stopped != 0u) ? 1 : 0;

            break;
        }

        stopped = d_desc_emit(_sink,
                              "source",
                              NULL,
                              d_ostream_value_text(
                                  d_internal_option_env_desc_word(
                                      dj_internal_option_env_source_names,
                                      6u,
                                      layers[i].value.source)),
                              D_DESC_LAYER_PROVENANCE,
                              3u,
                              D_DESC_TRUTH_RUN_TIME);
        stopped = (stopped != 0)
                      ? 1
                      : d_internal_option_env_desc_value(
                            _sink,
                            "value",
                            _decl,
                            &layers[i].value,
                            D_DESC_LAYER_PROVENANCE,
                            3u,
                            D_DESC_TRUTH_RUN_TIME);
        stopped = (stopped != 0)
                      ? 1
                      : d_desc_emit(_sink,
                                    "in_force",
                                    NULL,
                                    d_ostream_value_bool(layers[i].shown),
                                    D_DESC_LAYER_PROVENANCE,
                                    3u,
                                    D_DESC_TRUTH_RUN_TIME);
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return stopped;
}

/**
 * @brief A setting's four first facts: the value in force, its source, the
 *        default and the kind.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _decl   the row.
 * @param[in]     _value  the value in force.
 * @return 1 when the sink stopped, else 0.
 */
static
int
d_internal_option_env_desc_core(
    struct dj_desc_sink*              _sink,
    const struct dj_option_env_var*   _decl,
    const struct dj_option_env_value* _value
)
{
    struct dj_option_env_value fallback = { 0 };

    d_internal_option_env_desc_default(_decl,
                                       &fallback);

    int stopped = d_internal_option_env_desc_value(_sink,
                                                   "value",
                                                   _decl,
                                                   _value,
                                                   D_DESC_LAYER_STATE,
                                                   0u,
                                                   D_DESC_TRUTH_RUN_TIME);
    stopped = (stopped != 0)
                  ? 1
                  : d_desc_emit(_sink,
                                "source",
                                NULL,
                                d_ostream_value_text(
                                    d_internal_option_env_desc_word(
                                        dj_internal_option_env_source_names,
                                        6u,
                                        _value->source)),
                                D_DESC_LAYER_PROVENANCE,
                                1u,
                                D_DESC_TRUTH_RUN_TIME);
    stopped = (stopped != 0)
                  ? 1
                  : d_internal_option_env_desc_value(_sink,
                                                     "default",
                                                     _decl,
                                                     &fallback,
                                                     D_DESC_LAYER_PROVENANCE,
                                                     1u,
                                                     D_DESC_TRUTH_BUILD);
    stopped = (stopped != 0)
                  ? 1
                  : d_desc_emit(_sink,
                                "kind",
                                NULL,
                                d_ostream_value_text(
                                    d_internal_option_env_desc_word(
                                        dj_internal_option_env_kind_names,
                                        7u,
                                        _decl->kind)),
                                D_DESC_LAYER_TYPE,
                                2u,
                                D_DESC_TRUTH_IMPLEMENTATION);

    return stopped;
}

/**
 * @brief One setting's level: its kind, value, source, default, knob and help,
 *        the sources it refuses, and what the flags ask.
 *
 * @param[in]     _env    the frame.
 * @param[in,out] _sink   the sink.
 * @param[in]     _scope  the scope read in.
 * @param[in]     _var    the setting's id.
 * @param[in]     _flags  D_OPTION_ENV_DESC_*, or 0.
 * @return 1 when the sink stopped, else 0.
 */
static
int
d_internal_option_env_desc_setting(
    const struct dj_option_env* _env,
    struct dj_desc_sink*        _sink,
    uint32_t                    _scope,
    uint32_t                    _var,
    uint32_t                    _flags
)
{
    const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                     _var);
    struct dj_option_env_value            value = { 0 };

    // a setting with no declaration or no value is not described
    if ( (decl == NULL) ||
         (!d_option_env_get(_env,
                            _scope,
                            _var,
                            &value).is_ok) )
    {
        return 0;
    }

    if (d_desc_enter(_sink,
                     decl->name,
                     decl->name) == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    int stopped = d_internal_option_env_desc_core(_sink,
                                                  decl,
                                                  &value);

    // the knob behind the default, and the help, only where there are any
    if ( (stopped == 0) &&
         (decl->knob != NULL) )
    {
        stopped = d_desc_emit(_sink,
                              "knob",
                              NULL,
                              d_ostream_value_text(decl->knob),
                              D_DESC_LAYER_PROVENANCE,
                              2u,
                              D_DESC_TRUTH_BUILD);
    }

    // its help, where it has some
    if ( (stopped == 0) &&
         (decl->help != NULL) )
    {
        stopped = d_desc_emit(_sink,
                              "help",
                              NULL,
                              d_ostream_value_text(decl->help),
                              D_DESC_LAYER_INTENT,
                              2u,
                              D_DESC_TRUTH_IMPLEMENTATION);
    }

    stopped = (stopped != 0) ? 1
                             : d_internal_option_env_desc_refuses(_sink,
                                                                  decl);

    // what it accepts, where the flags ask
    if ( (stopped == 0) &&
         ((_flags & D_OPTION_ENV_DESC_ACCEPTS) != 0u) )
    {
        stopped = d_internal_option_env_desc_accepts(_sink,
                                                     decl);
    }

    // the layers its value came through, where the flags ask
    if ( (stopped == 0) &&
         ((_flags & D_OPTION_ENV_DESC_LAYERS) != 0u) )
    {
        stopped = d_internal_option_env_desc_layers(_sink,
                                                    _env,
                                                    _scope,
                                                    _var,
                                                    decl);
    }

    d_desc_leave(_sink);

    return stopped;
}


//==============================================================================
// 4.  THE FRAME
//==============================================================================

/**
 * @brief Every setting the frame can see, in one scope, root's first.
 *
 * @param[in]     _env    the frame.
 * @param[in,out] _sink   the sink.
 * @param[in]     _scope  the scope.
 * @param[in]     _flags  D_OPTION_ENV_DESC_*, or 0.
 * @return 1 when the sink stopped, else 0.
 */
static
int
d_internal_option_env_desc_scope(
    const struct dj_option_env* _env,
    struct dj_desc_sink*        _sink,
    uint32_t                    _scope,
    uint32_t                    _flags
)
{
    const uint32_t count = d_option_env_var_count(_env);
    int            stopped = 0;

    // each setting of the scope, while the sink takes them
    for (uint32_t k = 0u;
         ( (stopped == 0) &&
           (k < count) );
         ++k)
    {
        stopped = d_internal_option_env_desc_setting(_env,
                                                     _sink,
                                                     _scope,
                                                     d_option_env_var_id(_env,
                                                                         k),
                                                     _flags);
    }

    return stopped;
}

/*
d_option_env_describe
  The global scope's settings; then, asked, each scope the frame and its
ancestors name, a level each, under its name.
*/
int
d_option_env_describe(
    const struct dj_option_env* _env,
    struct dj_desc_sink*        _sink,
    uint32_t                    _flags
)
{
    if ( (_env == NULL) ||
         (_sink == NULL) )
    {
        return -1;
    }

    int stopped = d_internal_option_env_desc_scope(_env,
                                                   _sink,
                                                   D_OPTION_ENV_GLOBAL,
                                                   _flags);

    // the scopes only where the flags ask
    if ((_flags & D_OPTION_ENV_DESC_SCOPES) == 0u)
    {
        return stopped;
    }

    // each scope each frame sees, from this frame out
    for (const struct dj_option_env* frame = _env;
         ( (stopped == 0) &&
           (frame != NULL) );
         frame = frame->parent)
    {
        for (uint32_t s = 0u;
             ( (stopped == 0) &&
               (s < frame->scope_count) );
             ++s)
        {
            const uint32_t scope = D_OPTION_ENV_ID(frame->depth,
                                                   s + 1u);
            const char*    name  = d_option_env_scope_name(_env,
                                                           scope);

            if ( (name == NULL) ||
                 (d_desc_enter(_sink,
                               name,
                               name) == 0) )
            {
                stopped = (_sink->stopped != 0u) ? 1 : 0;

                continue;
            }

            stopped = d_internal_option_env_desc_scope(
                          _env,
                          _sink,
                          scope,
                          _flags & ~(uint32_t)D_OPTION_ENV_DESC_SCOPES);
            d_desc_leave(_sink);
        }
    }

    return stopped;
}

/*
d_option_env_describer
  The frame's settings, no flags.
*/
int
d_option_env_describer(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    return d_option_env_describe((const struct dj_option_env*)_object,
                                 _sink,
                                 0u);
}


#endif  // RE_STD_HAS_INT64
