/*******************************************************************************
* djinterp [tools]                                                cli_settings.c
*
* The command-line kit's settings, declared in cli_settings.h.
*   The kit's djin is made at its first use, over static storage: a run
* makes it before it starts any thread, as it parses before it works. The
* command line's settings are the parser's to offer: its setting hook is
* offered each long option the parse does not know, where the parse reads
* it, so that a setting is only ever taken where an option could stand:
* in a response file, after an abbreviated option's value, never in a
* prefix command's arguments, by the parser's own rules.
*   Which rows the djin declares is chosen when it is made, from the
* build's knobs, whether the run is privileged and the program's say: the
* rows are const, so nothing is skipped when a setting is read.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/cli/c/cli_settings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/tools/cli/c/cli_settings.h"  // corresponding header
// std
#include <errno.h>    // ENOENT, ENOMEM, ENOTDIR
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // the hooks' free
#include <string.h>   // memchr, memcpy, strchr, strcmp, strcspn, strlen,
                      // strncmp
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../../inc/djinterp/config/tools/cli/cfg_cli.h"  // the knobs
#include "../../../../../inc/djinterp/tools/cli/c/cli_io.h"  // d_cli_read_file
#include "../../../../../inc/djinterp/tools/cli/c/cli_plugin.h"  // dj_cli_plugin_versions
#include "./cli_internal.h"  // d_cli_internal_getenv
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64

// djinterp
#include "../../../../../inc/djinterp/c/option/option_env.h"           // frames
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // registry


//==============================================================================
// 1.  THE DJIN
//==============================================================================

// D_INTERNAL_CLI_SETTINGS_ROOM
//   constant: the room for a full name, a value or a path the kit composes
// or says, with its NUL; a longer one is cut short.
#define D_INTERNAL_CLI_SETTINGS_ROOM 256u

// dj_internal_cli_settings_storage
//   struct: the djin's storage: a binding per source for each of its few
// variables, and the text their values take.
D_OPTION_ENV_DECLARE(dj_internal_cli_settings_storage,
                     32u,
                     8u,
                     2048u);

// D_INTERNAL_CLI_PLUGIN_REFUSED
//   constant: the sources the plugin rows refuse. None where the caller may
// choose where modules come from (D_CFG_CLI_PLUGIN_VARIABLE 1); where it may
// not, every source the caller controls - the user's file, the environment
// and the command line - so that only the program and an override bind
// them (D_OPTION_ENV_REFUSES_CALLER, option_env's decision 69). A builder
// who trusts one of those defines D_OPTION_ENV_REFUSES_CALLER as its own set.
#if (D_INTERNAL_CLI_PLUGIN_VARIABLE == 1)
    #define D_INTERNAL_CLI_PLUGIN_REFUSED 0u
#else
    #define D_INTERNAL_CLI_PLUGIN_REFUSED D_OPTION_ENV_REFUSES_CALLER
#endif

// D_INTERNAL_CLI_SETTINGS_FIXED
//   constant: the sources `cli.settings_sections` refuses: the user's file,
// which it says how to read, and the command line, read after the file.
#define D_INTERNAL_CLI_SETTINGS_FIXED                                          \
    ( D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_FILE) |                         \
      D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_COMMAND_LINE) )

// dj_internal_cli_settings_unknown_names, _refusal_names, _djin_names
//   constants: the words `cli.unknown_settings`, `cli.shared_refusals` and
// `cli.unknown_djin` take (cfg_cli.h, 1.5).
static
const struct dj_option_env_name dj_internal_cli_settings_unknown_names[] =
{
    { "none",  D_CLI_UNKNOWN_SETTINGS_NONE  },
    { "typos", D_CLI_UNKNOWN_SETTINGS_TYPOS },
    { "all",   D_CLI_UNKNOWN_SETTINGS_ALL   },
    { "error", D_CLI_UNKNOWN_SETTINGS_ERROR }
};

static
const struct dj_option_env_name dj_internal_cli_settings_refusal_names[] =
{
    { "none",    D_CLI_SHARED_REFUSALS_NONE    },
    { "verbose", D_CLI_SHARED_REFUSALS_VERBOSE },
    { "warn",    D_CLI_SHARED_REFUSALS_WARN    },
    { "error",   D_CLI_SHARED_REFUSALS_ERROR   }
};

static
const struct dj_option_env_name dj_internal_cli_settings_djin_names[] =
{
    { "reason", D_CLI_UNKNOWN_DJIN_REASON },
    { "lookup", D_CLI_UNKNOWN_DJIN_LOOKUP }
};

// D_INTERNAL_CLI_SETTINGS_PRIVILEGED_ROW
//   macro: `cli.privileged_refuse`, refusing `_refused`, where the build
// declares it (cfg_cli.h, 1.6.2); nothing where it does not.
#if (D_INTERNAL_CLI_PRIVILEGED_OPTION == 1)
    #define D_INTERNAL_CLI_SETTINGS_PRIVILEGED_ROW(_refused)                   \
        , D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_BOOL,                    \
                                    "privileged_refuse",                       \
                                    NULL,                                      \
                                    0u,                                        \
                                    NULL,                                      \
                                    0u,                                        \
                                    NULL,                                      \
                                    (D_CFG_CLI_PRIVILEGED_REFUSE != 0) ? 1 : 0,\
                                    INT64_MIN,                                 \
                                    INT64_MAX,                                 \
                                    0.0,                                       \
                                    NULL,                                      \
                                    "D_CFG_CLI_PRIVILEGED_REFUSE",             \
                                    "whether a run with privileges its "       \
                                    "caller lacks refuses the caller the "     \
                                    "plugin settings",                         \
                                    (_refused))
#else
    #define D_INTERNAL_CLI_SETTINGS_PRIVILEGED_ROW(_refused)
#endif

// D_INTERNAL_CLI_SETTINGS_ROWS
//   macro: the kit's variables, each defaulting to its knob: the plugin
// rows refusing `_plugins`, and `cli.privileged_refuse` `_privileged`.
#define D_INTERNAL_CLI_SETTINGS_ROWS(_plugins, _privileged)                    \
{                                                                              \
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_TEXT,                          \
                              "plugin_search",                                 \
                              NULL,                                            \
                              0u,                                              \
                              NULL,                                            \
                              0u,                                              \
                              D_CFG_CLI_PLUGIN_SEARCH,                         \
                              0,                                               \
                              INT64_MIN,                                       \
                              INT64_MAX,                                       \
                              0.0,                                             \
                              NULL,                                            \
                              "D_CFG_CLI_PLUGIN_SEARCH",                       \
                              "the directories a command's module is looked "  \
                              "for in, after the run's and plugin_path's",     \
                              (_plugins)),                                     \
    D_OPTION_ENV_BOOL_KNOB("plugin_strict_version",                            \
                           D_CFG_CLI_PLUGIN_STRICT_VERSION,                    \
                           "whether a module of another version of the "       \
                           "program is refused, or loaded with a warning"),    \
    D_OPTION_ENV_CHOICE_KNOB("unknown_settings",                               \
                             dj_internal_cli_settings_unknown_names,           \
                             D_CFG_CLI_UNKNOWN_SETTINGS,                       \
                             "what is said of a line of the user's file "      \
                             "that names no setting here: none, typos, all "   \
                             "or error"),                                      \
    D_OPTION_ENV_CHOICE_KNOB("shared_refusals",                                \
                             dj_internal_cli_settings_refusal_names,           \
                             D_CFG_CLI_SHARED_REFUSALS,                        \
                             "what is said when the user's file or "           \
                             "DJINTERP_ sets a setting that refuses it: "      \
                             "none, verbose, warn or error"),                  \
    D_OPTION_ENV_CHOICE_KNOB("unknown_djin",                                   \
                             dj_internal_cli_settings_djin_names,              \
                             D_CFG_CLI_UNKNOWN_DJIN,                           \
                             "how a name for a djin not registered here is "   \
                             "told: by the registry's reason, or by the "      \
                             "kit's lookup of its first part"),                \
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_BOOL,                          \
                              "settings_sections",                             \
                              NULL,                                            \
                              0u,                                              \
                              NULL,                                            \
                              0u,                                              \
                              NULL,                                            \
                              (D_CFG_CLI_SETTINGS_SECTIONS != 0) ? 1 : 0,      \
                              INT64_MIN,                                       \
                              INT64_MAX,                                       \
                              0.0,                                             \
                              NULL,                                            \
                              "D_CFG_CLI_SETTINGS_SECTIONS",                   \
                              "whether the user's file is read in sections, "  \
                              "[PROGRAM] the lines for one program alone",     \
                              D_INTERNAL_CLI_SETTINGS_FIXED)                   \
    D_INTERNAL_CLI_SETTINGS_PRIVILEGED_ROW(_privileged)                        \
}

// dj_internal_cli_settings_rows, _closed, _trusted
//   constants: the rows of an ordinary run, which refuse what the build
// says; of a privileged run that refuses the caller the plugin settings
// (cfg_cli.h, 1.6); and of a privileged run whose program, or build,
// trusts the caller with them. In either privileged run only the program
// sets `cli.privileged_refuse`.
static const struct dj_option_env_var dj_internal_cli_settings_rows[] =
    D_INTERNAL_CLI_SETTINGS_ROWS(D_INTERNAL_CLI_PLUGIN_REFUSED,
                                 0u);

static const struct dj_option_env_var dj_internal_cli_settings_rows_closed[] =
    D_INTERNAL_CLI_SETTINGS_ROWS(D_OPTION_ENV_REFUSES_CALLER,
                                 D_OPTION_ENV_REFUSES_CALLER);

static const struct dj_option_env_var dj_internal_cli_settings_rows_trusted[] =
    D_INTERNAL_CLI_SETTINGS_ROWS(D_INTERNAL_CLI_PLUGIN_REFUSED,
                                 D_OPTION_ENV_REFUSES_CALLER);

// D_INTERNAL_CLI_SETTINGS_ROW_COUNT
//   constant: how many rows each of the three holds.
#define D_INTERNAL_CLI_SETTINGS_ROW_COUNT                                      \
    ((uint32_t)(sizeof(dj_internal_cli_settings_rows) /                        \
                sizeof(dj_internal_cli_settings_rows[0])))

// D_INTERNAL_CLI_SETTINGS_PATH_ROW
//   macro: the program's own `plugin_path`, on the registry's root, read as
// PROGRAM_PLUGIN_PATH: directories looked in before the build's, refusing
// `_refused`.
#define D_INTERNAL_CLI_SETTINGS_PATH_ROW(_refused)                             \
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_TEXT,                          \
                              "plugin_path",                                   \
                              NULL,                                            \
                              0u,                                              \
                              NULL,                                            \
                              0u,                                              \
                              NULL,                                            \
                              0,                                               \
                              INT64_MIN,                                       \
                              INT64_MAX,                                       \
                              0.0,                                             \
                              NULL,                                            \
                              NULL,                                            \
                              "the directories a command's module is looked "  \
                              "for in first, separated as PATH separates "     \
                              "them",                                          \
                              (_refused))

// dj_internal_cli_settings_path_row, _path_row_closed
//   constants: `plugin_path` as the build says, and as a privileged run that
// refuses the caller declares it.
static const struct dj_option_env_var dj_internal_cli_settings_path_row =
    D_INTERNAL_CLI_SETTINGS_PATH_ROW(D_INTERNAL_CLI_PLUGIN_REFUSED);

static const struct dj_option_env_var dj_internal_cli_settings_path_row_closed =
    D_INTERNAL_CLI_SETTINGS_PATH_ROW(D_OPTION_ENV_REFUSES_CALLER);

// dj_internal_cli_settings_frame, _room, _made, _started
//   variables: the djin, its storage, whether it is made, and whether the
// run's settings are started.
static struct dj_option_env                    dj_internal_cli_settings_frame;
static struct dj_internal_cli_settings_storage dj_internal_cli_settings_room;
static bool                                    dj_internal_cli_settings_made;
static bool                                    dj_internal_cli_settings_started;

// dj_internal_cli_settings_say, _privileged, _closed
//   variables: the program's say on a privileged run, a
// dj_cli_plugin_privileged; and, from when the djin is made, whether the run
// is privileged, and whether the plugin rows refuse the caller.
static int  dj_internal_cli_settings_say = (int)D_CLI_PLUGIN_PRIVILEGED_DEFAULT;
static bool dj_internal_cli_settings_privileged;
static bool dj_internal_cli_settings_closed;

// D_INTERNAL_CLI_SETTINGS_HELD
//   constant: the most notes the run's start holds; past them, counted.
#define D_INTERNAL_CLI_SETTINGS_HELD 32u

// dj_internal_cli_settings_kind
//   enum: what a held note is about, which decides what says it.
enum dj_internal_cli_settings_kind
{
    D_INTERNAL_CLI_HELD_FOREIGN    = 0,  // a djin not registered here
    D_INTERNAL_CLI_HELD_UNKNOWN    = 1,  // a near miss, or a djin's unknown
    D_INTERNAL_CLI_HELD_SHARED     = 2,  // refused from a shared source
    D_INTERNAL_CLI_HELD_OWN        = 3,  // refused from the program's prefix
    D_INTERNAL_CLI_HELD_VALUE      = 4,  // a value the setting does not take
    D_INTERNAL_CLI_HELD_PRIVILEGED = 5   // a privileged run trusts the caller
};

// dj_internal_cli_settings_note
//   struct: a note the run's start held: its kind and words as each way of
// telling an unknown djin reads it (cfg_cli.h, 1.5.3), the two the same for
// any other note, so the way the run ends with decides; and its line in the
// user's file, 0 for the environment.
struct dj_internal_cli_settings_note
{
    int  kind[2];
    long line;
    char text[2][D_INTERNAL_CLI_SETTINGS_ROOM];
};

// dj_internal_cli_settings_notes, _count, _past, _path
//   variables: the held notes, how many, how many more there were, and the
// user's file's path, which a file's notes name.
static struct dj_internal_cli_settings_note
    dj_internal_cli_settings_notes[D_INTERNAL_CLI_SETTINGS_HELD];
static size_t dj_internal_cli_settings_count;
static size_t dj_internal_cli_settings_past;
static char   dj_internal_cli_settings_path[D_INTERNAL_CLI_SETTINGS_ROOM];

// dj_internal_cli_settings_refusal, _refused_argument, _refused_size
//   variables: the words for the setting the hook last refused; the
// argument it was offered, as typed, by which the parse's error is known
// for the hook's, and its length; 0 when none is held.
static char   dj_internal_cli_settings_refusal[D_INTERNAL_CLI_SETTINGS_ROOM *
                                               2u];
static char   dj_internal_cli_settings_refused_argument[
                  D_INTERNAL_CLI_SETTINGS_ROOM];
static size_t dj_internal_cli_settings_refused_size;

/**
 * @brief Holds a note for d_cli_settings_report, as each way of telling an
 *        unknown djin reads it.
 *
 * @param[in] _kind         what the note is about, told by the registry's
 *                          reason.
 * @param[in] _kind_lookup  what it is about, told by looking the djin up.
 * @param[in] _line         the file's line it is on; 0 for none.
 * @param[in] _text         the note, told the first way.
 * @param[in] _text_lookup  the note, told the second.
 *
 * Past the room, D_INTERNAL_CLI_SETTINGS_HELD notes, a note is counted, not
 * kept.
 */
static
void
d_internal_cli_settings_hold_both(
    int         _kind,
    int         _kind_lookup,
    long        _line,
    const char* _text,
    const char* _text_lookup
)
{
    // past the room: counted, not kept
    if (dj_internal_cli_settings_count >= D_INTERNAL_CLI_SETTINGS_HELD)
    {
        ++dj_internal_cli_settings_past;

        return;
    }

    struct dj_internal_cli_settings_note* const note =
        &dj_internal_cli_settings_notes[dj_internal_cli_settings_count];
    note->kind[0] = _kind;
    note->kind[1] = _kind_lookup;
    note->line    = _line;
    (void)snprintf(note->text[0],
                   sizeof(note->text[0]),
                   "%s",
                   _text);
    (void)snprintf(note->text[1],
                   sizeof(note->text[1]),
                   "%s",
                   _text_lookup);
    ++dj_internal_cli_settings_count;

    return;
}

/**
 * @brief Holds a note either way of telling an unknown djin reads alike.
 *
 * @param[in] _kind  what the note is about, a dj_internal_cli_settings_kind
 *                   value.
 * @param[in] _line  the file's line it is on; 0 for none.
 * @param[in] _text  the note.
 */
static
void
d_internal_cli_settings_hold(
    int         _kind,
    long        _line,
    const char* _text
)
{
    d_internal_cli_settings_hold_both(_kind,
                                      _kind,
                                      _line,
                                      _text,
                                      _text);

    return;
}

/*
d_internal_cli_settings_refusing
  Whether a privileged run refuses the caller the plugin settings: the
program's say, where it gave one and the build declares the setting; else
the knob.
*/
static
bool
d_internal_cli_settings_refusing(void)
{
    // the program said refuse, where the build declares the setting
    if ( (D_INTERNAL_CLI_PRIVILEGED_OPTION == 1) &&
         (dj_internal_cli_settings_say ==
          (int)D_CLI_PLUGIN_PRIVILEGED_REFUSE) )
    {
        return true;
    }

    // the program said trust, where the build declares the setting
    if ( (D_INTERNAL_CLI_PRIVILEGED_OPTION == 1) &&
         (dj_internal_cli_settings_say == (int)D_CLI_PLUGIN_PRIVILEGED_TRUST) )
    {
        return false;
    }

    return (D_INTERNAL_CLI_PRIVILEGED_REFUSE == 1);
}

/*
d_cli_settings_djin
  Made at the first call: the frame over its storage, named, the rows the
run calls for declared (cfg_cli.h, 1.6).
*/
struct dj_option_env*
d_cli_settings_djin(void)
{
    // made already
    if (dj_internal_cli_settings_made)
    {
        return &dj_internal_cli_settings_frame;
    }

    dj_internal_cli_settings_privileged = d_cli_internal_privileged();
    dj_internal_cli_settings_closed     =
        ( (D_INTERNAL_CLI_PLUGIN_VARIABLE == 0) ||
          ( (dj_internal_cli_settings_privileged) &&
            (d_internal_cli_settings_refusing()) ) );

    const struct dj_option_env_var* rows = dj_internal_cli_settings_rows;

    // a privileged run's rows, as it refuses the caller or trusts
    if (dj_internal_cli_settings_privileged)
    {
        rows = (d_internal_cli_settings_refusing())
               ? dj_internal_cli_settings_rows_closed
               : dj_internal_cli_settings_rows_trusted;
    }

    memset(&dj_internal_cli_settings_room,
           0,
           sizeof(dj_internal_cli_settings_room));
    dj_internal_cli_settings_made =
        ( (D_OPTION_ENV_VIEW(&dj_internal_cli_settings_frame,
                             dj_internal_cli_settings_room).is_ok)  &&
          (d_option_env_set_name(&dj_internal_cli_settings_frame,
                                 "cli").is_ok)                      &&
          (d_option_env_declare_all(&dj_internal_cli_settings_frame,
                                    rows,
                                    D_INTERNAL_CLI_SETTINGS_ROW_COUNT)
               .is_ok) );

    return (dj_internal_cli_settings_made)
           ? &dj_internal_cli_settings_frame
           : NULL;
}

/*
d_cli_settings_privileged
  Kept until the djin is made, which reads it; too late after.
*/
bool
d_cli_settings_privileged(
    int _say
)
{
    // too late, or a say this build does not declare
    if ( (dj_internal_cli_settings_made) ||
         ( (D_INTERNAL_CLI_PRIVILEGED_OPTION == 0) &&
           (_say != (int)D_CLI_PLUGIN_PRIVILEGED_DEFAULT) ) )
    {
        return false;
    }

    dj_internal_cli_settings_say =
        ( (_say == (int)D_CLI_PLUGIN_PRIVILEGED_REFUSE) ||
          (_say == (int)D_CLI_PLUGIN_PRIVILEGED_TRUST) )
        ? _say
        : (int)D_CLI_PLUGIN_PRIVILEGED_DEFAULT;

    return true;
}

/*
d_cli_settings_closed
  The build's knob, or a privileged run that refuses the caller.
*/
bool
d_cli_settings_closed(void)
{
    (void)d_cli_settings_djin();

    return dj_internal_cli_settings_closed;
}


//==============================================================================
// 2.  WHAT WENT WRONG
//==============================================================================

/**
 * @brief Asks the registry's check why it refuses a setting given a value from
 *        a source.
 *
 * @param[in] _name    the setting's full name.
 * @param[in] _size    its length.
 * @param[in] _value   the value.
 * @param[in] _source  the source, a D_OPTION_ENV_SOURCE_ value.
 * @return a D_OPTION_ENV_REASON_ value: FRAME for a dotted name whose first
 *         part names no djin, and that the root takes neither as a name nor as
 *         a scope; NONE where the check passes.
 */
static
int32_t
d_internal_cli_settings_reason(
    const char* _name,
    size_t      _size,
    const char* _value,
    int32_t     _source
)
{
    struct dj_option_env_checked checked = {0};

    memset(&checked,
           0,
           sizeof(checked));
    checked.size   = (uint32_t)sizeof(checked);
    checked.reason = (int32_t)D_OPTION_ENV_REASON_NONE;

    struct dj_option_result result = {0};

    // no name, or one the check passes
    if ( (_name == NULL) ||
         (d_option_env_registry_check_from(
              d_option_env_registry(),
              _name,
              _size,
              (_value != NULL) ? _value : "",
              (_value != NULL) ? strlen(_value) : 0u,
              _source,
              NULL,
              0u,
              &result,
              &checked) != (size_t)-1) )
    {
        return (int32_t)D_OPTION_ENV_REASON_NONE;
    }

    return checked.reason;
}

// forward declarations
/**
 * @brief Reads a choice of the kit's djin, by name.
 *
 * @param[in] _name      the setting's name within the kit's djin.
 * @param[in] _fallback  its knob: the value before the settings are started,
 *                       or where the djin has no such row.
 * @return the binding in force, or `_fallback`.
 */
static
int64_t
d_internal_cli_settings_choice_of(
    const char* _name,
    int64_t     _fallback
);

/**
 * @brief Reads a bool of the kit's djin, by name.
 *
 * @param[in] _name      the setting's name within the kit's djin.
 * @param[in] _fallback  its knob: the value before the settings are started,
 *                       or where the djin has no such row.
 * @return the binding in force, or `_fallback`.
 */
static
bool
d_internal_cli_settings_flag(
    const char* _name,
    bool        _fallback
);

/**
 * @brief Tells whether a name names a djin not registered here.
 *
 * @param[in] _name   the setting's full name.
 * @param[in] _size   its length.
 * @param[in] _value  the value it was given.
 * @param[in] _way    how an unknown djin is told (cfg_cli.h, 1.5.3).
 * @return true for the registry's reason FRAME, or for no djin here having the
 *         name's first part, as `_way` says; false for a name with no '.',
 *         which names a root setting, never a djin.
 */
static
bool
d_internal_cli_settings_foreign(
    const char* _name,
    size_t      _size,
    const char* _value,
    int64_t     _way
)
{
    const char* const dot = (_name != NULL)
                            ? (const char*)memchr(_name,
                                                  '.',
                                                  _size)
                            : NULL;

    // no '.': a root setting
    if (dot == NULL)
    {
        return false;
    }

    // by lookup: no djin here has the first part
    if (_way == D_CLI_UNKNOWN_DJIN_LOOKUP)
    {
        return (d_option_env_registry_find(d_option_env_registry(),
                                           _name,
                                           (size_t)(dot - _name)) == NULL);
    }

    return (d_internal_cli_settings_reason(_name,
                                           _size,
                                           _value,
                                           (int32_t)D_OPTION_ENV_SOURCE_FILE)
            == (int32_t)D_OPTION_ENV_REASON_FRAME);
}

/**
 * @brief Names a source where a setting refuses it.
 *
 * @param[in] _source  the source, a D_OPTION_ENV_SOURCE_ value.
 * @return the source's words, a static string.
 */
static
const char*
d_internal_cli_settings_source_word(
    int32_t _source
)
{
    return (_source == (int32_t)D_OPTION_ENV_SOURCE_COMMAND_LINE)
           ? "the command line"
           : (_source == (int32_t)D_OPTION_ENV_SOURCE_ENVIRONMENT)
             ? "the environment"
             : "the user's settings file";
}

/**
 * @brief Says why a setting given from a source was refused, as
 *        d_cli_settings_why does, an unknown djin told as `_way` says.
 *
 * @param[in]  _status    the registry's status for the setting.
 * @param[in]  _name      the setting's full name.
 * @param[in]  _size      its length.
 * @param[in]  _value     the value it was given.
 * @param[in]  _source    the source, a D_OPTION_ENV_SOURCE_ value.
 * @param[in]  _way       how an unknown djin is told (cfg_cli.h, 1.5.3).
 * @param[out] _buffer    receives the reason.
 * @param[in]  _capacity  the buffer's size.
 *
 * A refusal because the setting does not take that source says so; a policy
 * that refuses the value, that the build does.
 */
static
void
d_internal_cli_settings_why_by(
    int32_t     _status,
    const char* _name,
    size_t      _size,
    const char* _value,
    int32_t     _source,
    int64_t     _way,
    char*       _buffer,
    size_t      _capacity
)
{
    char      near[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};
    size_t    found = 0u;
    const int shown = (_size < (size_t)D_INTERNAL_CLI_SETTINGS_ROOM)
                   ? (int)_size
                   : (int)D_INTERNAL_CLI_SETTINGS_ROOM;

    // a name no setting has: near one, a djin's, or no djin's
    if (_status == (int32_t)D_OPTION_STATUS_KEY_ABSENT)
    {
        found = d_option_env_registry_suggest(d_option_env_registry(),
                                              _name,
                                              _size,
                                              near,
                                              sizeof(near));

        // no djin by the first part, and none near: the djin is said
        if ( (found == 0u) &&
             (d_internal_cli_settings_foreign(_name,
                                              _size,
                                              _value,
                                              _way)) )
        {
            (void)snprintf(_buffer,
                           _capacity,
                           "no djin is named '%.*s'",
                           (int)((const char*)memchr(_name,
                                                     '.',
                                                     _size) -
                                 _name),
                           _name);

            return;
        }

        (void)snprintf(_buffer,
                       _capacity,
                       ( (found > 0u) &&
                         (found < sizeof(near)) )
                       ? "no setting is named '%.*s'; did you mean '%s'?"
                       : "no setting is named '%.*s'%s",
                       shown,
                       _name,
                       ( (found > 0u) &&
                         (found < sizeof(near)) ) ? near : "");
    }
    else if ( (_status == (int32_t)D_OPTION_STATUS_POLICY_REJECTED) &&
              (d_internal_cli_settings_reason(_name,
                                              _size,
                                              _value,
                                              _source) ==
               (int32_t)D_OPTION_ENV_REASON_SOURCE) )
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "'%.*s' is not taken from %s",
                       shown,
                       _name,
                       d_internal_cli_settings_source_word(_source));
    }
    else if (_status == (int32_t)D_OPTION_STATUS_POLICY_REJECTED)
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "'%.*s' cannot be '%s' in this build",
                       shown,
                       _name,
                       (_value != NULL) ? _value : "");
    }
    else if (_value != NULL)
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "'%s' is not a value '%.*s' takes",
                       _value,
                       shown,
                       _name);
    }
    else if (_status == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)
    {
        // text with no '=' where a statement was to be
        (void)snprintf(_buffer,
                       _capacity,
                       "'%.*s' is not a statement: NAME = VALUE",
                       shown,
                       _name);
    }
    else
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "'%.*s' cannot be set so (%s)",
                       shown,
                       _name,
                       d_option_status_name((enum dj_option_status)_status));
    }

    return;
}

/*
d_cli_settings_why
  As the user's file gives it, an unknown djin told as the run says now.
*/
void
d_cli_settings_why(
    int32_t     _status,
    const char* _name,
    size_t      _size,
    const char* _value,
    char*       _buffer,
    size_t      _capacity
)
{
    d_internal_cli_settings_why_by(
        _status,
        _name,
        _size,
        _value,
        (int32_t)D_OPTION_ENV_SOURCE_FILE,
        d_internal_cli_settings_choice_of("unknown_djin",
                                          D_CFG_CLI_UNKNOWN_DJIN),
        _buffer,
        _capacity);

    return;
}

/*
d_cli_settings_foreign
  As the user's file's lines are told: the run's `cli.unknown_djin`.
*/
bool
d_cli_settings_foreign(
    const char* _name,
    size_t      _size,
    const char* _value
)
{
    return d_internal_cli_settings_foreign(
               _name,
               _size,
               _value,
               d_internal_cli_settings_choice_of("unknown_djin",
                                                 D_CFG_CLI_UNKNOWN_DJIN));
}


//==============================================================================
// 3.  THE USER'S FILE
//==============================================================================

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/**
 * @brief Writes the user's file's name: APPDATA's djinterp\\settings.
 *
 * @param[out] _buffer    receives the name.
 * @param[in]  _capacity  its room, with the NUL.
 * @return snprintf's count; -1 where APPDATA is unset or unread.
 */
static
int
d_internal_cli_settings_place(
    char*  _buffer,
    size_t _capacity
)
{
    char* base   = NULL;
    int   length = -1;

    // APPDATA, where it is set
    if ( (d_cli_internal_getenv("APPDATA",
                                &base) == 0)  &&
         (base != NULL)                       &&
         (base[0] != '\0') )
    {
        length = snprintf(_buffer,
                          _capacity,
                          "%s\\djinterp\\settings",
                          base);
    }

    D_INTERNAL_CLI_FREE(base);

    return length;
}

#else

/**
 * @brief Writes the user's file's name: XDG_CONFIG_HOME's
 *        djinterp/settings, or the home's .config/djinterp/settings.
 *
 * @param[out] _buffer    receives the name.
 * @param[in]  _capacity  its room, with the NUL.
 * @return snprintf's count; -1 where neither variable says.
 */
static
int
d_internal_cli_settings_place(
    char*  _buffer,
    size_t _capacity
)
{
    char* base   = NULL;
    int   length = -1;

    // XDG_CONFIG_HOME, where it is an absolute path
    if ( (d_cli_internal_getenv("XDG_CONFIG_HOME",
                                &base) == 0)  &&
         (base != NULL)                       &&
         (base[0] == '/') )
    {
        length = snprintf(_buffer,
                          _capacity,
                          "%s/djinterp/settings",
                          base);
    }
    else
    {
        D_INTERNAL_CLI_FREE(base);
        base = NULL;

        // else the home's .config
        if ( (d_cli_internal_getenv("HOME",
                                    &base) == 0)  &&
             (base != NULL)                       &&
             (base[0] != '\0') )
        {
            length = snprintf(_buffer,
                              _capacity,
                              "%s/.config/djinterp/settings",
                              base);
        }
    }

    D_INTERNAL_CLI_FREE(base);

    return length;
}

#endif  // D_ENV_IS_OS_WINDOWS

/*
d_cli_settings_file
  The XDG directory, or the home's .config; APPDATA on Windows.
*/
size_t
d_cli_settings_file(
    char*  _buffer,
    size_t _capacity
)
{
    const int length = d_internal_cli_settings_place(_buffer,
                                                     _capacity);

    return (length > 0) ? (size_t)length : 0u;
}

/**
 * @brief Finds the name of a script's statement.
 *
 * @param[in]  _script  the script.
 * @param[in]  _at      where the statement begins.
 * @param[in]  _end     where it ends.
 * @param[out] _name    receives where the name begins.
 * @return the name's length.
 *
 * From the statement's first character not a space to before its '=' or its
 * end, spaces after it left off. A '-' that unbinds is part of it, as the
 * statement wrote it.
 */
static
size_t
d_internal_cli_settings_name_at(
    const char*  _script,
    size_t       _at,
    size_t       _end,
    const char** _name
)
{
    size_t from = _at;

    // past the blanks before the name
    while ( (from < _end) &&
            ( (_script[from] == ' ') ||
              (_script[from] == '\t') ) )
    {
        ++from;
    }

    size_t to = from;

    // on to the '=' or the end
    while ( (to < _end) &&
            (_script[to] != '=') )
    {
        ++to;
    }

    // back over the blanks before it
    while ( (to > from) &&
            ( (_script[to - 1u] == ' ') ||
              (_script[to - 1u] == '\t') ) )
    {
        --to;
    }

    *_name = _script + from;

    return to - from;
}

/**
 * @brief Reads the value of the statement from `_at` to `_end`: the text after
 *        its '=', spaces at either end left off.
 *
 * @param[in]  _script    the script.
 * @param[in]  _at        where the statement begins.
 * @param[in]  _end       where it ends.
 * @param[out] _buffer    receives the value, ended by a NUL, cut short to its
                          room.
 * @param[in]  _capacity  the room at `_buffer`.
 * @return `_buffer`, or NULL for a statement with no '='.
 */
static
const char*
d_internal_cli_settings_value_at(
    const char* _script,
    size_t      _at,
    size_t      _end,
    char*       _buffer,
    size_t      _capacity
)
{
    const char* const equals = (const char*)memchr(_script + _at,
                                                   '=',
                                                   _end - _at);

    // no '=': no value
    if (equals == NULL)
    {
        return NULL;
    }

    size_t from = (size_t)(equals - _script) + 1u;
    size_t to   = _end;

    // past the blanks after the '='
    while ( (from < to) &&
            ( (_script[from] == ' ') ||
              (_script[from] == '\t') ) )
    {
        ++from;
    }

    // back over the blanks at the end
    while ( (to > from) &&
            ( (_script[to - 1u] == ' ')   ||
              (_script[to - 1u] == '\t')  ||
              (_script[to - 1u] == '\r') ) )
    {
        --to;
    }

    // cut short to the room
    if ((to - from) >= _capacity)
    {
        to = from + _capacity - 1u;
    }

    memcpy(_buffer,
           _script + from,
           to - from);
    _buffer[to - from] = '\0';

    return _buffer;
}

/**
 * @brief Tells what a statement's failure is about.
 *
 * @param[in] _status  the registry's status for the statement.
 * @param[in] _name    the setting's name.
 * @param[in] _size    its length.
 * @param[in] _value   the value it was given.
 * @param[in] _way     how an unknown djin is told (cfg_cli.h, 1.5.3).
 * @return a dj_internal_cli_settings_kind value: a name no setting here has -
 *         from a djin not registered here, as `_way` tells it, or near one or a
 *         djin's that is, the two kinds `cli.unknown_settings` tells apart
 *         (cfg_cli.h, 1.5.1); a source the setting refuses; or a value it does
 *         not take.
 */
static
int
d_internal_cli_settings_kind_of(
    int32_t     _status,
    const char* _name,
    size_t      _size,
    const char* _value,
    int64_t     _way
)
{
    char near[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};

    // a djin not registered here, where no name is near
    if (_status == (int32_t)D_OPTION_STATUS_KEY_ABSENT)
    {
        const size_t found =
            d_option_env_registry_suggest(d_option_env_registry(),
                                          _name,
                                          _size,
                                          near,
                                          sizeof(near));

        return ( (found == 0u) &&
                 (d_internal_cli_settings_foreign(_name,
                                                  _size,
                                                  _value,
                                                  _way)) )
               ? (int)D_INTERNAL_CLI_HELD_FOREIGN
               : (int)D_INTERNAL_CLI_HELD_UNKNOWN;
    }

    // a value from a source the setting refuses
    if ( (_status == (int32_t)D_OPTION_STATUS_POLICY_REJECTED)  &&
         (_value != NULL)                                       &&
         (d_internal_cli_settings_reason(_name,
                                         _size,
                                         _value,
                                         (int32_t)D_OPTION_ENV_SOURCE_FILE) ==
          (int32_t)D_OPTION_ENV_REASON_SOURCE) )
    {
        return (int)D_INTERNAL_CLI_HELD_SHARED;
    }

    return (int)D_INTERNAL_CLI_HELD_VALUE;
}

/**
 * @brief Reads the section header at a place in the file.
 *
 * @param[in]  _text    the file's text.
 * @param[in]  _at      where the header's '[' is.
 * @param[out] _header  receives where its line ends and what its brackets hold.
 *
 * Its `size` is 0 where the line is not `[NAME]` or `[*]`, blanks and a comment
 * after it allowed, NAME of letters, digits, '_', '-' and '.'.
 */
static
void
d_internal_cli_settings_header(
    const char*                    _text,
    size_t                         _at,
    struct dj_cli_settings_header* _header
)
{
    size_t end = _at;

    // on to the line's end
    while ( (_text[end] != '\0') &&
            (_text[end] != '\n') )
    {
        ++end;
    }

    size_t close = _at + 1u;
    bool   good  = true;

    // the name up to the ']', each character one a name takes
    while ( (close < end) &&
            (_text[close] != ']') )
    {
        const char c = _text[close];

        good = ( (good) &&
                 ( ( (c >= 'a') &&
                     (c <= 'z') )  ||
                   ( (c >= 'A') &&
                     (c <= 'Z') )  ||
                   ( (c >= '0') &&
                     (c <= '9') )  ||
                   (c == '_')      ||
                   (c == '-')      ||
                   (c == '.')      ||
                   ( (c == '*')           &&
                     (close == _at + 1u)  &&
                     (_text[close + 1u] == ']') ) ) );
        ++close;
    }

    _header->at   = _at;
    _header->end  = end;
    _header->name = _text + _at + 1u;
    _header->size = ( (good)         &&
                      (close < end)  &&
                      (close > _at + 1u) )
                    ? (close - _at - 1u)
                    : 0u;

    // after the ']', only blanks and a comment
    for (size_t at = close + 1u;
         ( (_header->size > 0u) &&
           (at < end) );
         ++at)
    {
        // a comment ends the line
        if (_text[at] == '#')
        {
            break;
        }

        // anything else but a blank
        if ( (_text[at] != ' ')   &&
             (_text[at] != '\t')  &&
             (_text[at] != '\r') )
        {
            _header->size = 0u;
        }
    }

    return;
}

/**
 * @brief Holds a failing statement of the user's file.
 *
 * @param[in] _script  the file's text.
 * @param[in] _at      where the statement begins.
 * @param[in] _end     where it ends.
 * @param[in] _line    the line it is on.
 * @param[in] _done    the registry's result for it.
 *
 * Held both ways an unknown djin can be told, the run's end to choose; or,
 * where it is a section's header in a file read without sections, held as that.
 */
static
void
d_internal_cli_settings_hold_failure(
    const char*                    _script,
    size_t                         _at,
    size_t                         _end,
    long                           _line,
    const struct dj_option_result* _done
)
{
    const char*       name = NULL;
    const size_t      size = d_internal_cli_settings_name_at(_script,
                                                             _at,
                                                             _end,
                                                             &name);
    char              value[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};
    const char* const given = d_internal_cli_settings_value_at(_script,
                                                               _at,
                                                               _end,
                                                               value,
                                                               sizeof(value));
    const int32_t     status = d_option_result_status(_done);
    char              why[2][D_INTERNAL_CLI_SETTINGS_ROOM] = {0};
    int               kind[2] = {0};

    // each way of telling an unknown djin, the run's end to choose
    for (int way = 0; way < 2; ++way)
    {
        d_internal_cli_settings_why_by(status,
                                       name,
                                       size,
                                       given,
                                       (int32_t)D_OPTION_ENV_SOURCE_FILE,
                                       (int64_t)way,
                                       why[way],
                                       sizeof(why[way]));
        kind[way] = d_internal_cli_settings_kind_of(status,
                                                    name,
                                                    size,
                                                    given,
                                                    (int64_t)way);
    }

    struct dj_cli_settings_header header = {0};

    // a header, in a file read without sections
    if (_script[_at] == '[')
    {
        d_internal_cli_settings_header(_script,
                                       _at,
                                       &header);
    }

    // a header, where the file is read without sections
    if (header.size > 0u)
    {
        (void)snprintf(why[0],
                       sizeof(why[0]),
                       "'%.*s' is a section's "
                       "header, and this run reads the file without "
                       "sections (cli.settings_sections)",
                       (int)(header.size + 2u),
                       _script + _at);
        (void)memcpy(why[1],
                     why[0],
                     sizeof(why[1]));
        kind[0] = (int)D_INTERNAL_CLI_HELD_VALUE;
        kind[1] = kind[0];
    }

    d_internal_cli_settings_hold_both(kind[0],
                                      kind[1],
                                      _line,
                                      why[0],
                                      why[1]);

    return;
}

/**
 * @brief Reads the user's file's statements through the registry, from FILE.
 *
 * @param[in] _script  the file's text.
 *
 * At each failure, its line is held and the rest read on, from where the
 * failing statement ends.
 */
static
void
d_internal_cli_settings_load(
    const char* _script
)
{
    size_t offset  = 0u;
    long   line    = 1;
    size_t counted = 0u;

    // each run of statements, from where the last failure ended
    while (_script[offset] != '\0')
    {
        size_t                        failed = 0u;
        const struct dj_option_result done   =
            d_option_env_registry_load(d_option_env_registry(),
                                       _script + offset,
                                       D_OPTION_ENV_SOURCE_FILE,
                                       &failed);

        // the rest read
        if (done.is_ok)
        {
            break;
        }

        const size_t at = offset + failed;

        // the failing statement's line
        for (; counted < at; ++counted)
        {
            line += (_script[counted] == '\n') ? 1 : 0;
        }

        const size_t end = d_option_env_statement_end(_script,
                                                      at);

        d_internal_cli_settings_hold_failure(_script,
                                             at,
                                             end,
                                             line,
                                             &done);

        // on from the end of the one that failed, and never back
        offset = (end > at) ? end : (at + 1u);
    }

    return;
}

/**
 * @brief Makes a span of text blanks, its line breaks kept.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _from  where the span begins.
 * @param[in]     _to    where it ends.
 *
 * So the statements after it are found on the lines they were written on.
 */
static
void
d_internal_cli_settings_blank(
    char*  _text,
    size_t _from,
    size_t _to
)
{
    // each character but a line break, a blank
    for (size_t at = _from; at < _to; ++at)
    {
        _text[at] = (_text[at] == '\n') ? '\n' : ' ';
    }

    return;
}

/*
d_cli_settings_next_header
  A walk from `_from` over what lies between statements - blanks, line breaks,
';' and comments - and over each statement, by the option core's statement end,
to the first '[' a statement could begin with.
*/
bool
d_cli_settings_next_header(
    const char*                    _text,
    size_t                         _from,
    struct dj_cli_settings_header* _header
)
{
    // parameter validation
    if ( (_text == NULL) ||
         (_header == NULL) )
    {
        return false;
    }

    size_t at = _from;

    // each character from `_from`
    while (_text[at] != '\0')
    {
        const char c = _text[at];

        // between statements: blanks, line breaks, ';' and comments
        if ( (c == ' ')   ||
             (c == '\t')  ||
             (c == '\r')  ||
             (c == '\n')  ||
             (c == ';') )
        {
            ++at;

            continue;
        }

        // a header
        if (c == '[')
        {
            d_internal_cli_settings_header(_text,
                                           at,
                                           _header);

            return true;
        }

        const size_t end = (c == '#') ? (at + strcspn(_text + at,
                                                      "\n"))
                                      : d_option_env_statement_end(_text,
                                                                   at);
        at = (end > at) ? end : (at + 1u);
    }

    _header->at   = at;
    _header->end  = at;
    _header->name = _text + at;
    _header->size = 0u;

    return false;
}

/*
d_cli_settings_sectioned
  `cli.settings_sections` in force, or the knob before the settings are started.
*/
bool
d_cli_settings_sectioned(void)
{
    return d_internal_cli_settings_flag(
               "settings_sections",
               (D_INTERNAL_CLI_SETTINGS_SECTIONS == 1));
}

/**
 * @brief Reads the user's file in sections (cfg_cli.h, 1.5.4).
 *
 * @param[in,out] _text     the file's text: each header, and each section
 *                          another program's, made blanks.
 * @param[in]     _program  the program's name.
 *
 * A header the kit cannot read is held as a note, and the lines after it are no
 * program's until the next.
 */
static
void
d_internal_cli_settings_sections(
    char*       _text,
    const char* _program
)
{
    struct dj_cli_settings_header header = {0};
    size_t                        at     = 0u;
    bool                          mine   = true;
    bool                          found  = true;
    long                          line   = 1;
    size_t                        count  = 0u;

    // each header, and the text before it
    while (found)
    {
        found = d_cli_settings_next_header(_text,
                                           at,
                                           &header);

        // the text since the last header another program's: blanked
        if (!mine)
        {
            d_internal_cli_settings_blank(_text,
                                          at,
                                          header.at);
        }

        // no header left
        if (!found)
        {
            break;
        }

        mine = ( (header.size > 0u) &&
                 (d_cli_settings_section_reads(header.name,
                                               header.size,
                                               _program)) );

        char said[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};

        // a header the kit cannot read: held at its line
        if (header.size == 0u)
        {
            // its line, counted on from the last
            for (; count < header.at; ++count)
            {
                line += (_text[count] == '\n') ? 1 : 0;
            }

            (void)snprintf(said,
                           sizeof(said),
                           "'%.*s' is not a section's header: [PROGRAM] or "
                           "[*]",
                           (int)(header.end - header.at),
                           _text + header.at);
            d_internal_cli_settings_hold((int)D_INTERNAL_CLI_HELD_UNKNOWN,
                                         line,
                                         said);
        }

        d_internal_cli_settings_blank(_text,
                                      header.at,
                                      header.end);
        at = header.end;
    }

    return;
}

/**
 * @brief Reads the user's settings file whole into the registry.
 *
 * @param[in] _program  the program, which says what cannot be read.
 * @return D_CLI_EXIT_OK, also for a file not there, one the system names no
 *         home for, and one that cannot be read, which is said and passed over;
 *         D_CLI_EXIT_TROUBLE where there is no memory to read it.
 *
 * Read in sections where `cli.settings_sections` says so.
 */
static
int
d_internal_cli_settings_read_file(
    const struct dj_cli_program* _program
)
{
    char         path[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};
    const size_t named = d_cli_settings_file(path,
                                             sizeof(path));

    // no home for the file: nothing to read
    if ( (named == 0u) ||
         (named >= sizeof(path)) )
    {
        return D_CLI_EXIT_OK;
    }

    char*     text   = NULL;
    size_t    length = 0u;
    const int failed = d_cli_read_file(path,
                                       &text,
                                       &length);

    // no memory to read it
    if (failed == ENOMEM)
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "out of memory");

        return D_CLI_EXIT_TROUBLE;
    }

    char reason[D_INTERNAL_CLI_ERROR_TEXT] = {0};

    // a file there that cannot be read: said, and passed over
    if ( (failed != 0)       &&
         (failed != ENOENT)  &&
         (failed != ENOTDIR) )
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_WARNING,
                     "cannot read '%s': %s",
                     path,
                     d_cli_internal_error_text(failed,
                                               reason,
                                               sizeof(reason)));
    }

    // read: its path kept for the notes, and its statements loaded
    if (failed == 0)
    {
        (void)snprintf(dj_internal_cli_settings_path,
                       sizeof(dj_internal_cli_settings_path),
                       "%s",
                       path);

        // in sections, as cli.settings_sections says
        if (d_internal_cli_settings_flag(
                "settings_sections",
                (D_INTERNAL_CLI_SETTINGS_SECTIONS == 1)))
        {
            d_internal_cli_settings_sections(
                text,
                (_program != NULL) ? _program->name : NULL);
        }

        d_internal_cli_settings_load(text);
    }

    d_cli_free(text);

    return D_CLI_EXIT_OK;
}


//==============================================================================
// 4.  A RUN'S SETTINGS
//==============================================================================

/**
 * @brief Writes the program's own prefix.
 *
 * @param[in]  _name      the program's name.
 * @param[out] _buffer    receives the prefix.
 * @param[in]  _capacity  the buffer's size.
 *
 * Its name upper-cased, each '-' an '_', and an '_' after it; empty when it
 * does not fit.
 */
static
void
d_internal_cli_settings_prefix(
    const char* _name,
    char*       _buffer,
    size_t      _capacity
)
{
    size_t at = 0u;

    // the name upper-cased, while the room holds it
    for (const char* each = (_name != NULL) ? _name : "";
         ( (*each != '\0') &&
           ((at + 2u) < _capacity) );
         ++each)
    {
        _buffer[at++] = ( (*each >= 'a') &&
                          (*each <= 'z') )
                        ? (char)(*each - 'a' + 'A')
                        : (*each == '-') ? '_' : *each;
    }

    _buffer[at++] = '_';
    _buffer[at]   = '\0';

    // no name, or one cut short: none
    if ( (_name == NULL) ||
         (at != strlen(_name) + 1u) )
    {
        _buffer[0] = '\0';
    }

    return;
}

// CLI_SETTINGS_SHARED, CLI_SETTINGS_OWN
//   constants: which prefix an import's report is told of, as its context.
static const int CLI_SETTINGS_SHARED = 1;
static const int CLI_SETTINGS_OWN    = 0;

/**
 * @brief Takes an import's report, as the registry's import calls it.
 *
 * @param[in] _context  an int: nonzero where the variable came under the
 *                      shared prefix, 0 under the program's own.
 * @param[in] _report   the report.
 *
 * A value the environment set that a setting refused is held, a refused source
 * by the prefix it came under; an empty report is passed over.
 */
static
void
d_internal_cli_settings_reported(
    void*                              _context,
    const struct dj_option_env_report* _report
)
{
    // a variable set empty is taken as one not set, as `NAME= program`
    // means, and is not said
    if ( (_report->value == NULL) ||
         (_report->value[0] == '\0') )
    {
        return;
    }

    const bool shared = (*(const int*)_context != 0);
    char       why[D_INTERNAL_CLI_SETTINGS_ROOM * 2u] = {0};

    // a variable for a setting that refuses the environment
    if (_report->reason == (int32_t)D_OPTION_ENV_REASON_SOURCE)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "%s: '%s' is not taken from the environment",
                       _report->variable,
                       _report->setting);
        d_internal_cli_settings_hold((shared) ? (int)D_INTERNAL_CLI_HELD_SHARED
                                              : (int)D_INTERNAL_CLI_HELD_OWN,
                                     0L,
                                     why);

        return;
    }

    char said[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};

    // the words a file's statement is said with, after the variable's name
    d_cli_settings_why(d_option_result_status(&_report->result),
                       _report->setting,
                       strlen(_report->setting),
                       _report->value,
                       said,
                       sizeof(said));
    (void)snprintf(why,
                   sizeof(why),
                   "%s: %s",
                   _report->variable,
                   said);
    d_internal_cli_settings_hold((int)D_INTERNAL_CLI_HELD_VALUE,
                                 0L,
                                 why);

    return;
}

/*
d_internal_cli_settings_privileged_said
  The program's say on a privileged run, bound as the program's own; and,
in a privileged run that trusts the caller with the plugin settings, a
note that says so, and whose word it is: the program's, or the build's
(cfg_cli.h, 1.6).
*/
static
void
d_internal_cli_settings_privileged_said(void)
{
    // the program's say, where it gave one and the build declares the
    // setting
    if ( (D_INTERNAL_CLI_PRIVILEGED_OPTION == 1) &&
         (dj_internal_cli_settings_say !=
          (int)D_CLI_PLUGIN_PRIVILEGED_DEFAULT) )
    {
        (void)d_option_env_registry_load(d_option_env_registry(),
                                         (dj_internal_cli_settings_say ==
                                          (int)D_CLI_PLUGIN_PRIVILEGED_REFUSE)
                                         ? "cli.privileged_refuse = true"
                                         : "cli.privileged_refuse = false",
                                         D_OPTION_ENV_SOURCE_PROGRAM,
                                         NULL);
    }

    // the caller's sources cannot set cli.privileged_refuse here: it is
    // the program's say, or the build's
    if ( (dj_internal_cli_settings_privileged) &&
         (!dj_internal_cli_settings_closed) )
    {
        d_internal_cli_settings_hold(
            (int)D_INTERNAL_CLI_HELD_PRIVILEGED,
            0L,
            (dj_internal_cli_settings_say ==
             (int)D_CLI_PLUGIN_PRIVILEGED_TRUST)
            ? "running with privileges its caller lacks, and taking the "
              "plugin settings from the caller, as the program says"
            : "running with privileges its caller lacks, and taking the "
              "plugin settings from the caller, as the build says "
              "(D_CFG_CLI_PRIVILEGED_REFUSE)");
    }

    return;
}

/**
 * @brief Declares the root's `plugin_path` as a row says.
 *
 * @param[in,out] _root  the registry's root.
 * @param[in]     _row   the kit's row for it.
 *
 * Where a start before this one, in the same process, declared the kit's other
 * row, this one takes its place: the two differ in the sources they refuse
 * alone, and the root keeps every declaration it is given (option_env.h,
 * 2.1.2). A row of another's by that name is left as it is.
 */
static
void
d_internal_cli_settings_path_declare(
    struct dj_option_env*           _root,
    const struct dj_option_env_var* _row
)
{
    const struct dj_option_result found = d_option_env_find(_root,
                                                            "plugin_path",
                                                            11u);

    // no plugin_path yet: this row's
    if (!found.is_ok)
    {
        (void)d_option_env_declare(_root,
                                   _row);

        return;
    }

    const uint32_t index = D_OPTION_ENV_ID_INDEX(found.payload.value);

    // the kit's other row, from a start before: replaced
    if ( (_root->depth == 0u)          &&
         (index < _root->var_count)    &&
         (_root->vars[index] != _row)  &&
         ( (_root->vars[index] == &dj_internal_cli_settings_path_row) ||
           (_root->vars[index] == &dj_internal_cli_settings_path_row_closed) ) )
    {
        _root->vars[index] = _row;
        ++_root->generation;
    }

    return;
}

/*
d_cli_settings_start
  Once: the djin and the program's own variable, the program's say on a
privileged run, the environment under the shared prefix and then the
program's own, and the user's file, in its sections, each failure held for
d_cli_settings_report.
*/
int
d_cli_settings_start(
    const struct dj_cli_program* _program
)
{
    // started already
    if (dj_internal_cli_settings_started)
    {
        return D_CLI_EXIT_OK;
    }

    dj_internal_cli_settings_started = true;
    struct dj_option_env_registry* const registry = d_option_env_registry();
    struct dj_option_env* const          djin     = d_cli_settings_djin();

    // registered once a process, a second program's start finding it
    if ( (djin != NULL) &&
         (d_option_env_registry_find(registry,
                                     "cli",
                                     3u) == NULL) )
    {
        (void)d_option_env_registry_add(registry,
                                        djin);
    }

    d_internal_cli_settings_path_declare(
        d_option_env_registry_frame(registry),
        ( (dj_internal_cli_settings_privileged) &&
          (dj_internal_cli_settings_closed) )
        ? &dj_internal_cli_settings_path_row_closed
        : &dj_internal_cli_settings_path_row);
    d_internal_cli_settings_privileged_said();

    char prefix[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};

    // the shared prefix, then the program's own, whose binding wins
    d_internal_cli_settings_prefix((_program != NULL) ? _program->name
                                                      : NULL,
                                   prefix,
                                   sizeof(prefix));
    (void)d_option_env_registry_import_each(registry,
                                            "DJINTERP_",
                                            d_internal_cli_settings_reported,
                                            (void*)&CLI_SETTINGS_SHARED);

    // the program's own prefix, where it has one not the shared one
    if ( (prefix[0] != '\0') &&
         (strcmp(prefix,
                 "DJINTERP_") != 0) )
    {
        (void)d_option_env_registry_import_each(
                  registry,
                  prefix,
                  d_internal_cli_settings_reported,
                  (void*)&CLI_SETTINGS_OWN);
    }

    return d_internal_cli_settings_read_file(_program);
}

/**
 * @brief Tells whether an argument is shaped as a setting.
 *
 * @param[in] _argument  the argument.
 * @return true for `--set`, or a long option whose name - after `no-`, before
 *         `=` - holds a '.'. No option of the kit's is either (R5).
 */
static
bool
d_internal_cli_settings_shaped(
    const char* _argument
)
{
    // not a long option, or "--" alone
    if ( (strncmp(_argument,
                  "--",
                  2u) != 0) ||
         (_argument[2] == '\0') )
    {
        return false;
    }

    // --set names its setting in the next argument
    if (strcmp(_argument,
               "--set") == 0)
    {
        return true;
    }

    const char* const name = _argument + 2;
    const size_t      size = strcspn(name,
                                     "=");

    return (memchr(name,
                   '.',
                   size) != NULL);
}

/**
 * @brief Says what is wrong with a setting the command line named badly, as the
 *        kit says it: the option as typed, and why.
 *
 * @param[in]  _argc      the command line's count.
 * @param[in]  _argv      its arguments.
 * @param[in]  _at        the option offered; `--set` names its setting in the
 *                        argument after it.
 * @param[in]  _status    the registry's status for it.
 * @param[out] _buffer    receives the words.
 * @param[in]  _capacity  the buffer's size.
 */
static
void
d_internal_cli_settings_words(
    int                _argc,
    const char* const* _argv,
    int                _at,
    int32_t            _status,
    char*              _buffer,
    size_t             _capacity
)
{
    const bool  set  = (strcmp(_argv[_at],
                               "--set") == 0);
    const char* text = (!set) ? (_argv[_at] + 2)
                              : (_at + 1 < _argc) ? _argv[_at + 1]
                                                  : NULL;

    // --set with no NAME=VALUE after it
    if ( (text == NULL) ||
         ( (set) &&
           (strchr(text,
                   '=') == NULL) ) )
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "--set: NAME=VALUE is required");

        return;
    }

    const char* value = "true";

    // a bool's --no-NAME names NAME
    if ( (!set)              &&
         (strncmp(text,
                  "no-",
                  3u) == 0)  &&
         (strchr(text,
                 '=') == NULL) )
    {
        text  += 3;
        value = "false";
    }

    const size_t size = strcspn(text,
                                "=");

    // --NAME or --no-NAME, which only a bool takes: the registry refuses
    // either, for a setting of another kind, as an argument it cannot take
    if ( (!set)                &&
         (text[size] == '\0')  &&
         (_status == (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) )
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "%s: '%s' is not a bool: give it a value, as "
                       "--%s=VALUE",
                       _argv[_at],
                       text,
                       text);

        return;
    }

    char why[D_INTERNAL_CLI_SETTINGS_ROOM] = {0};

    // a bool's form checked as the value it gives
    d_internal_cli_settings_why_by(
        _status,
        text,
        size,
        (text[size] == '=') ? (text + size + 1u) : value,
        (int32_t)D_OPTION_ENV_SOURCE_COMMAND_LINE,
        d_internal_cli_settings_choice_of("unknown_djin",
                                          D_CFG_CLI_UNKNOWN_DJIN),
        why,
        sizeof(why));
    (void)snprintf(_buffer,
                   _capacity,
                   "%.*s: %s",
                   (int)strcspn(_argv[_at],
                                "="),
                   _argv[_at],
                   why);

    return;
}

/*
d_cli_settings_hook
  The parser's offer: an argument not shaped as a setting is the parser's,
so that `--out` goes on to become `--output`; one that is goes to the
registry, which takes it with the argument `--set` names, or refuses it,
the refusal's words kept for d_cli_settings_refused.
*/
int
d_cli_settings_hook(
    void*        _ctx,
    int          _argc,
    char* const* _argv,
    int*         _at,
    int32_t*     _status
)
{
    // parameter validation, and an argument not shaped as a setting
    if ( (_argv == NULL)  ||
         (_at == NULL)    ||
         (*_at < 1)       ||
         (*_at >= _argc)  ||
         (!d_internal_cli_settings_shaped(_argv[*_at])) )
    {
        return 0;
    }

    const int                            first    = *_at;
    struct dj_option_env_registry* const registry =
        (_ctx != NULL) ? (struct dj_option_env_registry*)_ctx
                       : d_option_env_registry();

    struct dj_option_result result = d_option_ok(0u);
    const int32_t           taken  = d_option_env_registry_take_option(registry,
                                                                       _argc,
                                                                       _argv,
                                                                       _at,
                                                                       &result);

    // refused: said once the parse has ended, by the option as typed
    if (taken < 0)
    {
        d_internal_cli_settings_words(_argc,
                                      (const char* const*)_argv,
                                      first,
                                      d_option_result_status(&result),
                                      dj_internal_cli_settings_refusal,
                                      sizeof(dj_internal_cli_settings_refusal));
        (void)snprintf(dj_internal_cli_settings_refused_argument,
                       sizeof(dj_internal_cli_settings_refused_argument),
                       "%s",
                       _argv[first]);
        dj_internal_cli_settings_refused_size = strlen(_argv[first]);

        // the refusal's status, where the parser asks for it
        if (_status != NULL)
        {
            *_status = d_option_result_status(&result);
        }
    }

    return (int)taken;
}

/*
d_cli_settings_refused
  The refusal the parse ended with, if the kit's hook made it - the
parser's message is the argument as typed - said as a usage error from
the command the parse failed in, and let go of.
*/
int
d_cli_settings_refused(
    const struct dj_cli_program* _program
)
{
    const struct dj_arg_parser* const parser  = (_program != NULL)
                                                ? _program->parser
                                                : NULL;
    const char* const                 message = (parser != NULL)
                                                ? parser->error.message
                                                : NULL;
    const size_t                      kept    =
        strlen(dj_internal_cli_settings_refused_argument);

    const bool ours =
        ( (message != NULL)                                           &&
          (dj_internal_cli_settings_refused_size > 0u)                &&
          (parser->error.status == (int)D_ARG_ERROR_SETTING)          &&
          (strlen(message) == dj_internal_cli_settings_refused_size)  &&
          (strncmp(message,
                   dj_internal_cli_settings_refused_argument,
                   kept) == 0) );

    dj_internal_cli_settings_refused_size = 0u;

    // the parse's error is not the hook's
    if (!ours)
    {
        return D_CLI_EXIT_OK;
    }

    const struct dj_arg_command* const command = parser->error.command;

    return d_cli_usage_error(_program,
                             (command != &parser->command) ? command : NULL,
                             "%s",
                             dj_internal_cli_settings_refusal);
}


//==============================================================================
// 5.  WHAT THE KIT READS
//==============================================================================

/**
 * @brief Reads a text variable of the kit's djin, or of the registry's root, by
 *        name.
 *
 * @param[in] _frame     the kit's djin, or the root.
 * @param[in] _name      the variable's name.
 * @param[in] _fallback  the text to give before the settings are started, or
 *                       where it is not declared.
 * @return the variable's text; `_fallback` before the settings are started, or
 *         where it is not declared.
 */
static
const char*
d_internal_cli_settings_text(
    struct dj_option_env* _frame,
    const char*           _name,
    const char*           _fallback
)
{
    // before the start, or no frame
    if ( (!dj_internal_cli_settings_started) ||
         (_frame == NULL) )
    {
        return _fallback;
    }

    const struct dj_option_result found = d_option_env_find(_frame,
                                                            _name,
                                                            strlen(_name));

    return (found.is_ok)
           ? d_option_env_text(_frame,
                               D_OPTION_ENV_GLOBAL,
                               (uint32_t)found.payload.value)
           : _fallback;
}

/*
d_cli_settings_plugin_search
  `cli.plugin_search`, or the knob.
*/
const char*
d_cli_settings_plugin_search(void)
{
    const char* const search =
        d_internal_cli_settings_text(d_cli_settings_djin(),
                                     "plugin_search",
                                     D_CFG_CLI_PLUGIN_SEARCH);

    return (search != NULL) ? search : "";
}

/*
d_cli_settings_plugin_path
  The root's `plugin_path`.
*/
const char*
d_cli_settings_plugin_path(void)
{
    return d_internal_cli_settings_text(
               d_option_env_registry_frame(d_option_env_registry()),
               "plugin_path",
               NULL);
}

/*
d_cli_settings_plugin_strict_version
  A binding from the file, the environment or the command line stands above
the program's own say, as each source stands above PROGRAM.
*/
bool
d_cli_settings_plugin_strict_version(
    int _program_says
)
{
    struct dj_option_env* const djin  = d_cli_settings_djin();
    struct dj_option_result     found = {0};

    // started: a binding above the program's own stands
    if ( (dj_internal_cli_settings_started) &&
         (djin != NULL) )
    {
        found = d_option_env_find(djin,
                                  "plugin_strict_version",
                                  21u);

        // bound from the file, the environment or the command line
        if ( (found.is_ok) &&
             (d_option_env_source(djin,
                                  D_OPTION_ENV_GLOBAL,
                                  (uint32_t)found.payload.value) >
              (int32_t)D_OPTION_ENV_SOURCE_PROGRAM) )
        {
            return d_option_env_bool(djin,
                                     D_OPTION_ENV_GLOBAL,
                                     (uint32_t)found.payload.value);
        }
    }

    return (_program_says == (int)D_CLI_PLUGIN_VERSIONS_REFUSE)
           ? true
           : (_program_says == (int)D_CLI_PLUGIN_VERSIONS_WARN)
             ? false
             : (D_INTERNAL_CLI_PLUGIN_STRICT_VERSION == 1);
}

/*
d_internal_cli_settings_choice_of
  As declared above: the binding in force once the settings are started.
*/
static
int64_t
d_internal_cli_settings_choice_of(
    const char* _name,
    int64_t     _fallback
)
{
    struct dj_option_env* const djin = d_cli_settings_djin();

    // before the start, or no djin
    if ( (!dj_internal_cli_settings_started) ||
         (djin == NULL) )
    {
        return _fallback;
    }

    const struct dj_option_result found = d_option_env_find(djin,
                                                            _name,
                                                            strlen(_name));

    return (found.is_ok) ? d_option_env_int(djin,
                                            D_OPTION_ENV_GLOBAL,
                                            (uint32_t)found.payload.value)
                         : _fallback;
}

/*
d_internal_cli_settings_flag
  As declared above: the binding in force once the settings are started.
*/
static
bool
d_internal_cli_settings_flag(
    const char* _name,
    bool        _fallback
)
{
    struct dj_option_env* const djin = d_cli_settings_djin();

    // before the start, or no djin
    if ( (!dj_internal_cli_settings_started) ||
         (djin == NULL) )
    {
        return _fallback;
    }

    const struct dj_option_result found = d_option_env_find(djin,
                                                            _name,
                                                            strlen(_name));

    return (found.is_ok) ? d_option_env_bool(djin,
                                             D_OPTION_ENV_GLOBAL,
                                             (uint32_t)found.payload.value)
                         : _fallback;
}

/**
 * @brief Tells how a held note is said, by its kind and the two settings.
 *
 * @param[in] _kind      what the note is about, a dj_internal_cli_settings_kind
 *                       value.
 * @param[in] _unknown   `cli.unknown_settings`'s value.
 * @param[in] _refusals  `cli.shared_refusals`'s value.
 * @param[in] _verbose   whether the run is verbose.
 * @return a dj_cli_severity value; -1 for not at all.
 */
static
int
d_internal_cli_settings_severity(
    int     _kind,
    int64_t _unknown,
    int64_t _refusals,
    bool    _verbose
)
{
    switch (_kind)
    {
        case D_INTERNAL_CLI_HELD_FOREIGN:
            return (_unknown == D_CLI_UNKNOWN_SETTINGS_ERROR)
                   ? (int)D_CLI_SEVERITY_ERROR
                   : (_unknown == D_CLI_UNKNOWN_SETTINGS_ALL)
                     ? (int)D_CLI_SEVERITY_WARNING
                     : -1;
        case D_INTERNAL_CLI_HELD_UNKNOWN:
            return (_unknown == D_CLI_UNKNOWN_SETTINGS_ERROR)
                   ? (int)D_CLI_SEVERITY_ERROR
                   : (_unknown == D_CLI_UNKNOWN_SETTINGS_NONE)
                     ? -1
                     : (int)D_CLI_SEVERITY_WARNING;
        case D_INTERNAL_CLI_HELD_SHARED:
            return (_refusals == D_CLI_SHARED_REFUSALS_ERROR)
                   ? (int)D_CLI_SEVERITY_ERROR
                   : (_refusals == D_CLI_SHARED_REFUSALS_WARN)
                     ? (int)D_CLI_SEVERITY_WARNING
                     : ( (_refusals == D_CLI_SHARED_REFUSALS_VERBOSE) &&
                         (_verbose) )
                       ? (int)D_CLI_SEVERITY_NOTE
                       : -1;
        default:
            return (int)D_CLI_SEVERITY_WARNING;
    }
}

/*
d_internal_cli_settings_in_order
  The held notes in the order a reader meets them: the environment's and
the run's first, as held, then the file's by line, as held within a line.
*/
static
void
d_internal_cli_settings_in_order(void)
{
    struct dj_internal_cli_settings_note* const notes =
        dj_internal_cli_settings_notes;

    // an insertion sort: stable, so a line's notes keep their order
    for (size_t i = 1u; i < dj_internal_cli_settings_count; ++i)
    {
        const struct dj_internal_cli_settings_note held = notes[i];
        size_t                                     at   = i;

        // back past each note on a later line
        while ( (at > 0u) &&
                (notes[at - 1u].line > held.line) )
        {
            notes[at] = notes[at - 1u];
            --at;
        }

        notes[at] = held;
    }

    return;
}

/*
d_cli_settings_report
  Each held note, as the two settings now say - the command line's among
them - once; an error among them makes the run's trouble.
*/
int
d_cli_settings_report(
    const struct dj_cli_program* _program
)
{
    const int64_t unknown  =
        d_internal_cli_settings_choice_of("unknown_settings",
                                          D_CFG_CLI_UNKNOWN_SETTINGS);
    const int64_t refusals =
        d_internal_cli_settings_choice_of("shared_refusals",
                                          D_CFG_CLI_SHARED_REFUSALS);
    const int     way      = (d_internal_cli_settings_choice_of(
                                  "unknown_djin",
                                  D_CFG_CLI_UNKNOWN_DJIN) ==
                              D_CLI_UNKNOWN_DJIN_LOOKUP) ? 1 : 0;
    const bool    verbose  = (d_cli_program_verbosity(_program) > 0);

    d_internal_cli_settings_in_order();

    int status = D_CLI_EXIT_OK;

    // each held note, as the settings now say
    for (size_t i = 0u; i < dj_internal_cli_settings_count; ++i)
    {
        const struct dj_internal_cli_settings_note* const note =
            &dj_internal_cli_settings_notes[i];
        const int severity = d_internal_cli_settings_severity(note->kind[way],
                                                              unknown,
                                                              refusals,
                                                              verbose);

        status = (severity == (int)D_CLI_SEVERITY_ERROR) ? D_CLI_EXIT_TROUBLE
                                                         : status;

        // one the settings say nothing of
        if (severity < 0)
        {
            continue;
        }

        // a file's note at its line; else the run's
        if (note->line > 0L)
        {
            d_cli_report_at(_program,
                            severity,
                            dj_internal_cli_settings_path,
                            note->line,
                            0L,
                            "%s",
                            note->text[way]);
        }
        else
        {
            d_cli_report(_program,
                         severity,
                         "%s",
                         note->text[way]);
        }
    }

    // the notes past the room, counted
    if (dj_internal_cli_settings_past > 0u)
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_NOTE,
                     "%lu more failures in the settings were not kept",
                     (unsigned long)dj_internal_cli_settings_past);
    }

    dj_internal_cli_settings_count = 0u;
    dj_internal_cli_settings_past  = 0u;

    return status;
}

#if defined(D_TESTING)
#if (D_TESTING == 1)

/*
d_cli_settings_reset
  The djin off the list and to be made again, as the next run calls for,
every binding gone, the program's say on a privileged run forgotten, and
the start due again.
*/
void
d_cli_settings_reset(void)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();

    // the djin made: off the list
    if (dj_internal_cli_settings_made)
    {
        (void)d_option_env_registry_remove(registry,
                                           &dj_internal_cli_settings_frame);
        d_option_env_clear(&dj_internal_cli_settings_frame);
    }

    d_option_env_clear(d_option_env_registry_frame(registry));
    dj_internal_cli_settings_made         = false;
    dj_internal_cli_settings_say          =
        (int)D_CLI_PLUGIN_PRIVILEGED_DEFAULT;
    dj_internal_cli_settings_started      = false;
    dj_internal_cli_settings_count        = 0u;
    dj_internal_cli_settings_past         = 0u;
    dj_internal_cli_settings_refused_size = 0u;

    return;
}

/*
d_cli_settings_pretend_privileged
  The pretence passed to the system layer, which answers
d_cli_internal_privileged with it.
*/
void
d_cli_settings_pretend_privileged(
    int _answer
)
{
    d_cli_internal_privileged_pretend(_answer);

    return;
}

#endif  // D_TESTING
#endif  // defined(D_TESTING)

#else  // !RE_STD_HAS_INT64


//==============================================================================
// WITHOUT THE OPTION CORE
//==============================================================================
//   No registry: the knobs, as built; nothing taken off a command line.

/*
d_cli_settings_djin
  Without the option core: no frame.
*/
struct dj_option_env*
d_cli_settings_djin(void)
{
    return NULL;
}

/*
d_cli_settings_privileged
  Without the option core: no run is taken as privileged.
*/
bool
d_cli_settings_privileged(
    int _say
)
{
    (void)_say;

    return false;
}

/*
d_cli_settings_closed
  Without the option core: closed where the build reads no plugin variable, as
with the core.
*/
bool
d_cli_settings_closed(void)
{
    return (D_INTERNAL_CLI_PLUGIN_VARIABLE == 0);
}

/*
d_cli_settings_next_header
  Without the option core: no header; `_header` says the text's end is `_from`.
*/
bool
d_cli_settings_next_header(
    const char*                    _text,
    size_t                         _from,
    struct dj_cli_settings_header* _header
)
{
    (void)_text;

    // parameter validation
    if (_header != NULL)
    {
        _header->at   = _from;
        _header->end  = _from;
        _header->name = NULL;
        _header->size = 0u;
    }

    return false;
}

/*
d_cli_settings_sectioned
  Without the option core: never in sections.
*/
bool
d_cli_settings_sectioned(void)
{
    return false;
}

/*
d_cli_settings_start
  Without the option core: nothing to start.
*/
int
d_cli_settings_start(
    const struct dj_cli_program* _program
)
{
    (void)_program;

    return D_CLI_EXIT_OK;
}

/*
d_cli_settings_hook
  Without the option core: no argument is a setting.
*/
int
d_cli_settings_hook(
    void*        _ctx,
    int          _argc,
    char* const* _argv,
    int*         _at,
    int32_t*     _status
)
{
    (void)_ctx;
    (void)_argc;
    (void)_argv;
    (void)_at;
    (void)_status;

    return 0;
}

/*
d_cli_settings_refused
  Without the option core: nothing refused.
*/
int
d_cli_settings_refused(
    const struct dj_cli_program* _program
)
{
    (void)_program;

    return D_CLI_EXIT_OK;
}

/*
d_cli_settings_file
  Without the option core: no settings file.
*/
size_t
d_cli_settings_file(
    char*  _buffer,
    size_t _capacity
)
{
    (void)_buffer;
    (void)_capacity;

    return 0u;
}

/*
d_cli_settings_why
  Without the option core: that the name cannot be set, without why.
*/
void
d_cli_settings_why(
    int32_t     _status,
    const char* _name,
    size_t      _size,
    const char* _value,
    char*       _buffer,
    size_t      _capacity
)
{
    (void)_status;
    (void)_value;

    (void)snprintf(_buffer,
                   _capacity,
                   "'%.*s' cannot be set",
                   (int)_size,
                   _name);

    return;
}

/*
d_cli_settings_foreign
  Without the option core: no name is another program's.
*/
bool
d_cli_settings_foreign(
    const char* _name,
    size_t      _size,
    const char* _value
)
{
    (void)_name;
    (void)_size;
    (void)_value;

    return false;
}

/*
d_cli_settings_plugin_search
  Without the option core: the knob, as built.
*/
const char*
d_cli_settings_plugin_search(void)
{
    return D_CFG_CLI_PLUGIN_SEARCH;
}

/*
d_cli_settings_plugin_path
  Without the option core: no program path.
*/
const char*
d_cli_settings_plugin_path(void)
{
    return NULL;
}

/*
d_cli_settings_plugin_strict_version
  Without the option core: the program's say, else the knob.
*/
bool
d_cli_settings_plugin_strict_version(
    int _program_says
)
{
    return (_program_says == (int)D_CLI_PLUGIN_VERSIONS_REFUSE)
           ? true
           : (_program_says == (int)D_CLI_PLUGIN_VERSIONS_WARN)
             ? false
             : (D_INTERNAL_CLI_PLUGIN_STRICT_VERSION == 1);
}

/*
d_cli_settings_report
  Without the option core: nothing to report.
*/
int
d_cli_settings_report(
    const struct dj_cli_program* _program
)
{
    (void)_program;

    return D_CLI_EXIT_OK;
}

#if defined(D_TESTING)
#if (D_TESTING == 1)

/*
d_cli_settings_reset
  Without the option core: nothing to reset.
*/
void
d_cli_settings_reset(void)
{
    return;
}

/*
d_cli_settings_pretend_privileged
  Without the option core: the pretence passed to the system layer, as with the
core.
*/
void
d_cli_settings_pretend_privileged(
    int _answer
)
{
    d_cli_internal_privileged_pretend(_answer);

    return;
}

#endif  // D_TESTING
#endif  // defined(D_TESTING)

#endif  // RE_STD_HAS_INT64


//==============================================================================
// IN EVERY BUILD
//==============================================================================

/*
d_cli_settings_section_reads
  `*` reads for every program; any other name for the program of that name,
compared without regard to ASCII case, as a file system without it would compare
them.
*/
bool
d_cli_settings_section_reads(
    const char* _name,
    size_t      _size,
    const char* _program
)
{
    // *: every program
    if ( (_name != NULL)  &&
         (_size == 1u)    &&
         (_name[0] == '*') )
    {
        return true;
    }

    // no name or no program, or lengths that differ
    if ( (_name == NULL)     ||
         (_program == NULL)  ||
         (strlen(_program) != _size) )
    {
        return false;
    }

    // each character, without regard to ASCII case
    for (size_t i = 0u; i < _size; ++i)
    {
        const char a = ( (_name[i] >= 'A') &&
                         (_name[i] <= 'Z') )
                       ? (char)(_name[i] - 'A' + 'a') : _name[i];
        const char b = ( (_program[i] >= 'A') &&
                         (_program[i] <= 'Z') )
                       ? (char)(_program[i] - 'A' + 'a') : _program[i];

        // one that differs
        if (a != b)
        {
            return false;
        }
    }

    return true;
}
