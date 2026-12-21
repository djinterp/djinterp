/*******************************************************************************
* djinterp [tools]                                                   dsettings.h
*
* Settings registry:
*   Every runtime flag and setting dawk has, in one place: its name, its type,
* its default, the values it accepts, and where its current value came from.
* A component registers the settings it reads; nothing reads a setting it did
* not register, and nothing registers a setting it does not read, because a
* setting that changes nothing is a silent lie about what the tool will do.
*   Values arrive from four sources, and a value only yields to one of higher
* standing: default, then sheet, then environment, then command line.  The
* order sources are applied in therefore cannot change the outcome.
*   The model is djinterp's c/container/registry: rows keyed by their first
* member, aliases, and a sorted lookup searched by bisection.  That container
* sits behind the env include-graph skew, so this is a local implementation
* shaped to be swapped onto it once the skew is resolved.  C11 only, no
* dependencies, so the conforming core may use it.
*
* HOW TO USE
* ----------
*   A component registers what it reads; values then come from a sheet, the
* environment and the command line, each set recording its source:
*     struct dj_settings* s = d_settings_new();
*     d_settings_register(s, defs, count);
*     d_settings_apply(s, "fix=true", D_SETTING_COMMAND_LINE,
*                      error, sizeof(error));
*     bool fix = d_settings_bool(s, "fix");
*     d_settings_free(s);
*
* OPTIONS
* -------
*   Every setting a component registers: its name, type, default and the values
* it accepts are its definition's, and each value records whether it came from
* the default, a sheet, the environment or the command line.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dsettings.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Enumerations
         1.  dj_setting_kind
         2.  dj_setting_source
    2.  Records
         1.  dj_setting_def
         2.  dj_settings
2.  OPERATIONS
    ----------
    1.  Lifecycle and registration
    2.  Assignment
    3.  Reading
    4.  Listing
    5.  Command line
*/

#ifndef DJINTERP_TOOLS_DAWK_DSETTINGS_H
#define DJINTERP_TOOLS_DAWK_DSETTINGS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // FILE


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// dj_setting_kind
//   enum: the type of a setting's value.
enum dj_setting_kind
{
    D_SETTING_BOOL = 0,   // true / false, and the usual spellings of each
    D_SETTING_INT,        // an integer within [minimum, maximum]
    D_SETTING_ENUM        // one word from `choices`
};

// 1.1.2
// dj_setting_source
//   enum: where a value came from, in ascending standing.
enum dj_setting_source
{
    D_SETTING_DEFAULT = 0,
    D_SETTING_SHEET,
    D_SETTING_ENVIRONMENT,
    D_SETTING_COMMAND_LINE
};

// 1.2    Records
//------------------------------------------------------------------------------
// 1.2.1
// dj_setting_def
//   struct: one setting's definition.  The name is the first member, as the
// djinterp registry requires of its rows.  `unbuilt` lists values that are
// ruled but not yet implemented; they are refused by name rather than
// accepted and ignored.
struct dj_setting_def
{
    const char*          name;
    enum dj_setting_kind kind;
    const char*          fallback;   // the default, written as its text
    const char* const*   choices;    // ENUM: NULL-terminated
    const char* const*   unbuilt;    // ENUM: NULL-terminated, or NULL
    long                 minimum;    // INT
    long                 maximum;    // INT
    const char*          alias;      // an older name, or NULL
    const char*          summary;    // one line, for listings
};

// 1.2.2
// dj_settings
//   struct: the registry.
struct dj_settings;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Lifecycle and registration
//------------------------------------------------------------------------------
/**
 * @brief Allocates an empty registry.
 *
 * @return the registry; NULL when it cannot be allocated.
 */
struct dj_settings*
d_settings_new(void);

/**
 * @brief Releases a registry.
 *
 * @param[in,out] _settings  the registry; NULL is accepted.
 */
void
d_settings_free(
    struct dj_settings* _settings
);

/**
 * @brief Adds definitions, and gives each its default.
 *
 * @param[in,out] _settings  the settings.
 * @param[in]     _defs      the definitions; they must outlive the registry.
 * @param[in]     _count     how many `_defs` holds.
 * @return true when all were added; false, adding none, when a name or alias is
 *         already taken or a default fails its own definition.
 */
bool
d_settings_register(
    struct dj_settings*          _settings,
    const struct dj_setting_def* _defs,
    size_t                       _count
);

// 2.2    Assignment
//------------------------------------------------------------------------------
/**
 * @brief Sets a setting from a source, by name or alias.
 *
 * @param[in]  _settings    the settings.
 * @param[in]  _name        the name.
 * @param[in]  _value       the value, as written.
 * @param[in]  _source      where the value comes from: it yields only to a
 *                          source of equal or higher standing.
 * @param[out] _error       receives why the value was refused.
 * @param[in]  _error_size  the size of `_error`.
 * @return true when the value was accepted, whether or not it took effect;
 *         false when refused.
 */
bool
d_settings_set(
    struct dj_settings*    _settings,
    const char*            _name,
    const char*            _value,
    enum dj_setting_source _source,
    char*                  _error,
    size_t                 _error_size
);

/**
 * @brief Applies a comma-separated list of name=value pairs, as the environment
 *        supplies them.
 *
 * @param[in,out] _settings    the settings.
 * @param[in]     _list        the list.
 * @param[in]     _source      where the values come from.
 * @param[out]    _error       receives why the first bad pair was refused.
 * @param[in]     _error_size  the size of `_error`.
 * @return true when every pair was accepted; false at the first that was not.
 */
bool
d_settings_apply(
    struct dj_settings*    _settings,
    const char*            _list,
    enum dj_setting_source _source,
    char*                  _error,
    size_t                 _error_size
);

// 2.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief A setting's value, as text, by name or alias.
 *
 * @param[in] _settings  the settings.
 * @param[in] _name      the name.
 * @return the value; NULL for a name the registry does not hold.
 */
const char*
d_settings_text(
    const struct dj_settings* _settings,
    const char*               _name
);

/**
 * @brief A setting's value, as an integer.
 *
 * @param[in] _settings  the settings.
 * @param[in] _name      the name.
 * @return the value; 0 for a name the registry does not hold.
 */
long
d_settings_int(
    const struct dj_settings* _settings,
    const char*               _name
);

/**
 * @brief Whether a setting's value is true.
 *
 * @param[in] _settings  the settings.
 * @param[in] _name      the name.
 * @return true when it is; false otherwise, or for a name the registry does not
 *         hold.
 */
bool
d_settings_bool(
    const struct dj_settings* _settings,
    const char*               _name
);

/**
 * @brief Whether a setting's value is a given word.
 *
 * @param[in] _settings  the settings.
 * @param[in] _name      the name.
 * @param[in] _word      the word.
 * @return true when it is; false otherwise.
 */
bool
d_settings_is(
    const struct dj_settings* _settings,
    const char*               _name,
    const char*               _word
);

/**
 * @brief Where a setting's value came from.
 *
 * @param[in] _settings  the settings.
 * @param[in] _name      the name.
 * @return the source; D_SETTING_DEFAULT for a name the registry does not hold.
 */
enum dj_setting_source
d_settings_source(
    const struct dj_settings* _settings,
    const char*               _name
);

// 2.4    Listing
//------------------------------------------------------------------------------
/**
 * @brief How many settings a registry holds.
 *
 * @param[in] _settings  the registry; NULL holds none.
 * @return the count.
 */
size_t
d_settings_count(
    const struct dj_settings* _settings
);

/**
 * @brief A setting's definition, by index.
 *
 * @param[in] _settings  the settings.
 * @param[in] _at        the setting's index, in the order of registration.
 * @return the definition; NULL past the end.
 */
const struct dj_setting_def*
d_settings_def_at(
    const struct dj_settings* _settings,
    size_t                    _at
);

/**
 * @brief A setting's value, by index.
 *
 * @param[in] _settings  the settings.
 * @param[in] _at        the setting's index.
 * @return the value; NULL past the end.
 */
const char*
d_settings_value_at(
    const struct dj_settings* _settings,
    size_t                    _at
);

/**
 * @brief Where a setting's value came from, by index.
 *
 * @param[in] _settings  the settings.
 * @param[in] _at        the setting's index.
 * @return the source; D_SETTING_DEFAULT past the end.
 */
enum dj_setting_source
d_settings_source_at(
    const struct dj_settings* _settings,
    size_t                    _at
);

/**
 * @brief A source's name, as listings print it.
 *
 * @param[in] _source  the source.
 * @return the name; "?" for a value past the sources.
 */
const char*
d_settings_source_name(
    enum dj_setting_source _source
);

// 2.5    Command line
//------------------------------------------------------------------------------
/**
 * @brief Consumes one command-line setting: `--set name=value`, `--name=value`,
 *        `--name` for true or `--no-name` for false.
 *
 * @param[in,out] _settings    the settings.
 * @param[in]     _argc        how many arguments there are.
 * @param[in]     _argv        the arguments.
 * @param[in,out] _at          the argument's index; moved past what is
 *                             consumed.
 * @param[out]    _error       receives why the option was refused.
 * @param[in]     _error_size  the size of `_error`.
 * @return 1 when one was consumed; 0 when the argument is not a setting option,
 *         which is left to the caller; -1 when it is one and is refused.
 */
int
d_settings_take_option(
    struct dj_settings* _settings,
    int                 _argc,
    char**              _argv,
    int*                _at,
    char*               _error,
    size_t              _error_size
);

/**
 * @brief Writes every setting: its value and where it came from, what it does,
 *        what it accepts, and any older name it answers to.
 *
 * @param[in]     _settings  the settings.
 * @param[in,out] _out       the stream it is written to.
 */
void
d_settings_describe(
    const struct dj_settings* _settings,
    FILE*                     _out
);


#endif  // DJINTERP_TOOLS_DAWK_DSETTINGS_H
