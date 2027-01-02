/*******************************************************************************
* djinterp [tools]                                                     cfg_cli.h
*
* Configuration of the command-line kit.
*   Which optional parts of the kit are compiled - the plugin loader, colour,
* its own layout of help, and wide writes to a Windows console - the widths
* help is laid out to, and where a program looks for its modules and which it
* takes, resolved into D_INTERNAL_CLI_*.
*   Every feature knob is a BRANCH knob: it removes code, never a struct
* member, so a structure has one layout whatever the knobs say, and a C unit
* and a C++ one built with different settings still agree on it. A knob
* turned off leaves the kit's behaviour defined: without plugins a plugin
* command says the program was built without them and exits 2; without
* colour no stream is coloured; without the kit's layout help is the
* argument parser's own.
*   The plugin knobs of 1.4, the shared file's of 1.5 and the privileged
* run's of 1.6 are DEFAULTS: each sets what a program does when nothing at
* run time says otherwise. The program's own say - d_cli_program_set_
* plugin_path, _plugin_versions and _plugin_privileged - and the settings
* of cli_settings.h, read from the user's file, the environment and the
* command line, override it per run.
*   targets:  the C headers in tools/cli/c/, their sources, and the C++ faces
*             beside them -> D_INTERNAL_CLI_*
*   requires: cfg_common.h; env_cli.h, for what the platform can do
*
* HOW TO USE
* ----------
*   Define a knob before the kit's headers are included - on the compiler's
* command line, as -DD_CFG_CLI_PLUGINS=0, so that every unit sees the
* same - and the kit reads the D_INTERNAL_CLI_* it resolves to. The kit's
* headers include it; a program on the kit reads its D_INTERNAL_CLI_*
* through them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. This header holds
* build-time knobs alone. The run-time settings whose defaults they are -
* `cli.plugin_strict_version`, `cli.plugin_search`, `plugin_path`,
* `cli.unknown_settings`, `cli.shared_refusals`, `cli.unknown_djin`,
* `cli.settings_sections` and `cli.privileged_refuse` - are cli_settings.h's.
*
* CONFIGURATION
* -------------
*   Section 1's knobs: the parts compiled (D_CFG_CLI_PLUGINS, colour, the
* kit's help layout, a Windows console's wide writes), help's widths, the
* plugin defaults of 1.4, what 1.5 says of the shared settings file, and
* what 1.6 does in a run with privileges its caller lacks.
* Each is checked where it is resolved, and a value it does not take is an
* #error.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/tools/cli/cfg_cli.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Aggregate
         1.  D_CFG_CLI_ALL
    2.  Features
         1.  D_CFG_CLI_PLUGINS
         2.  D_CFG_CLI_COLOUR
         3.  D_CFG_CLI_FORMATTER
         4.  D_CFG_CLI_CONSOLE_WIDE
    3.  Sizes
         1.  D_CFG_CLI_HELP_WIDTH
         2.  D_CFG_CLI_HELP_WIDTH_MAX
         3.  D_CFG_CLI_HELP_COLUMN_MAX
    4.  Plugins
         1.  D_CFG_CLI_PLUGIN_SEARCH
         2.  D_CFG_CLI_PLUGIN_VARIABLE
         3.  D_CFG_CLI_PLUGIN_STRICT_VERSION
    5.  The shared settings file
         1.  D_CLI_UNKNOWN_SETTINGS_*
             D_CFG_CLI_UNKNOWN_SETTINGS
         2.  D_CLI_SHARED_REFUSALS_*
             D_CFG_CLI_SHARED_REFUSALS
         3.  D_CLI_UNKNOWN_DJIN_*
             D_CFG_CLI_UNKNOWN_DJIN
         4.  D_CFG_CLI_SETTINGS_SECTIONS
    6.  Privileged runs
         1.  D_CFG_CLI_PRIVILEGED_REFUSE
         2.  D_CFG_CLI_PRIVILEGED_OPTION
    7.  Validation
2.  RESOLVED VALUES
    ---------------
    1.  Features
         1.  D_INTERNAL_CLI_PLUGINS
         2.  D_INTERNAL_CLI_COLOUR
         3.  D_INTERNAL_CLI_FORMATTER
         4.  D_INTERNAL_CLI_CONSOLE_WIDE
    2.  Sizes
         1.  D_INTERNAL_CLI_HELP_WIDTH
         2.  D_INTERNAL_CLI_HELP_WIDTH_MAX
         3.  D_INTERNAL_CLI_HELP_COLUMN_MAX
    3.  Plugins
         1.  D_INTERNAL_CLI_PLUGIN_SEARCH
             D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT
         2.  D_INTERNAL_CLI_PLUGIN_VARIABLE
         3.  D_INTERNAL_CLI_PLUGIN_STRICT_VERSION
    4.  Allocation
         1.  D_INTERNAL_CLI_MALLOC / D_INTERNAL_CLI_REALLOC /
             D_INTERNAL_CLI_FREE
    5.  Linkage
         1.  D_CLI_API
    6.  Settings
         1.  D_INTERNAL_CLI_SETTINGS_SECTIONS
         2.  D_INTERNAL_CLI_PRIVILEGED_REFUSE
         3.  D_INTERNAL_CLI_PRIVILEGED_OPTION
*/

#ifndef DJINTERP_CONFIG_TOOLS_CLI_CFG_CLI_H
#define DJINTERP_CONFIG_TOOLS_CLI_CFG_CLI_H 1

// djinterp
#include "../../cfg_common.h"                      // D_CFG_NORM, D_CFG_IS_BOOL
#include "../../c/filesys/cfg_file_common.h"       // D_CFG_FILE_MALLOC,
                                                   // D_CFG_FILE_REALLOC,
                                                   // D_CFG_FILE_FREE
#include "../../../env/tools/cli/env_cli.h"        // D_ENV_CLI_*
#include "../../../env/c/env_vendor_attributes.h"  // D_EXPORT, D_IMPORT


//==============================================================================
// 1.  KNOBS
//==============================================================================
// Each is #ifndef-guarded, so a value defined earlier - by -D, a prefix
// header, or cfg_custom.h - wins. Feature knobs fall back to the aggregate
// before their own default.

// 1.1    Aggregate
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_CLI_ALL
//   knob: optional aggregate for the feature knobs of 1.2. NOT defaulted - its
// absence is meaningful. Define it to 0 or 1, and every feature knob with no
// value of its own falls back to it: 0 builds the smallest kit, the grammar's
// conventions over the argument parser and nothing more.

// 1.2    Features
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_CLI_PLUGINS
//   knob: 1 compiles the plugin loader - finding a program's module, loading
// it, checking it belongs to the program, and running it - where the
// platform has loadable modules (D_ENV_CLI_MODULES); 0 removes it, and a
// plugin command then says the program was built without plugins. Default 1.
#ifndef D_CFG_CLI_PLUGINS
    #if defined(D_CFG_CLI_ALL)
        #define D_CFG_CLI_PLUGINS        D_CFG_CLI_ALL
    #else
        #define D_CFG_CLI_PLUGINS        1
    #endif
#endif  // D_CFG_CLI_PLUGINS

// 1.2.2
// D_CFG_CLI_COLOUR
//   knob: 1 colours diagnostics on a terminal, as `--color` and NO_COLOR
// allow; 0 never colours, and `--color` is still accepted. Default 1.
#ifndef D_CFG_CLI_COLOUR
    #if defined(D_CFG_CLI_ALL)
        #define D_CFG_CLI_COLOUR         D_CFG_CLI_ALL
    #else
        #define D_CFG_CLI_COLOUR         1
    #endif
#endif  // D_CFG_CLI_COLOUR

// 1.2.3
// D_CFG_CLI_FORMATTER
//   knob: 1 lays help out as GNU programs do - `Usage:` first, then the
// description, `Arguments:`, `Commands:` and `Options:`, each option as
// `-o, --out=FILE` - through a formatter of the kit's; 0 leaves the argument
// parser's own layout, CLI11's. Default 1.
#ifndef D_CFG_CLI_FORMATTER
    #if defined(D_CFG_CLI_ALL)
        #define D_CFG_CLI_FORMATTER      D_CFG_CLI_ALL
    #else
        #define D_CFG_CLI_FORMATTER      1
    #endif
#endif  // D_CFG_CLI_FORMATTER

// 1.2.4
// D_CFG_CLI_CONSOLE_WIDE
//   knob: 1 writes text to a Windows console through WriteConsoleW, so that it
// reads correctly whatever the console's code page; 0 writes UTF-8 bytes to
// it, as to a file. Nothing elsewhere. Default 1.
#ifndef D_CFG_CLI_CONSOLE_WIDE
    #if defined(D_CFG_CLI_ALL)
        #define D_CFG_CLI_CONSOLE_WIDE   D_CFG_CLI_ALL
    #else
        #define D_CFG_CLI_CONSOLE_WIDE   1
    #endif
#endif  // D_CFG_CLI_CONSOLE_WIDE

// 1.3    Sizes
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_CLI_HELP_WIDTH
//   knob: the columns help is wrapped to when standard output is not a
// terminal, so that what a script captures does not depend on the window it
// ran in. Default 80.
#ifndef D_CFG_CLI_HELP_WIDTH
    #define D_CFG_CLI_HELP_WIDTH         80
#endif  // D_CFG_CLI_HELP_WIDTH

// 1.3.2
// D_CFG_CLI_HELP_WIDTH_MAX
//   knob: the most columns help is wrapped to on a terminal, however wide:
// a line past it is hard to read. Default 100.
#ifndef D_CFG_CLI_HELP_WIDTH_MAX
    #define D_CFG_CLI_HELP_WIDTH_MAX     100
#endif  // D_CFG_CLI_HELP_WIDTH_MAX

// 1.3.3
// D_CFG_CLI_HELP_COLUMN_MAX
//   knob: the furthest right a description in help may start; an option
// whose names and placeholder reach past it has its description on the next
// line. Default 30.
#ifndef D_CFG_CLI_HELP_COLUMN_MAX
    #define D_CFG_CLI_HELP_COLUMN_MAX    30
#endif  // D_CFG_CLI_HELP_COLUMN_MAX

// 1.4    Plugins
//------------------------------------------------------------------------------
// D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT
//   constant: 1 where D_CFG_CLI_PLUGIN_SEARCH is the default below, 0 where the
// build gave its own.
#ifndef D_CFG_CLI_PLUGIN_SEARCH
    #define D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT 1
#else
    #define D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT 0
#endif  // D_CFG_CLI_PLUGIN_SEARCH

// 1.4.1
// D_CFG_CLI_PLUGIN_SEARCH
//   knob: the directories a program looks for a command's module in after
// the ones it is told of at run time (d_cli_program_set_plugin_path) and
// PROGRAM_PLUGIN_PATH (1.4.2): a string literal, its directories separated
// as PATH separates them - ':', or ';' on Windows - each searched in turn,
// the first that holds the module winning. In a directory, `$ORIGIN` (or
// `${ORIGIN}`) stands for the directory of the program's own file, as an ELF
// run path writes it, and `$PROGRAM` (or `${PROGRAM}`) for the program's
// name; a directory that uses `$ORIGIN` is passed over where the program's
// file cannot be found, and on Windows each `/` is written `\`. Default:
// the program's directory, then `../lib/PROGRAM` from it - a build tree, a
// Windows folder and a POSIX installation, with nothing to configure
// (ruling cli-taken 14). `"$ORIGIN"` alone looks beside the program only;
// an installation whose modules live elsewhere names that directory, as
// `"/usr/lib64/$PROGRAM"`.
#ifndef D_CFG_CLI_PLUGIN_SEARCH
    #if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_CFG_CLI_PLUGIN_SEARCH  "$ORIGIN;$ORIGIN/../lib/$PROGRAM"
    #else
        #define D_CFG_CLI_PLUGIN_SEARCH  "$ORIGIN:$ORIGIN/../lib/$PROGRAM"
    #endif
#endif  // D_CFG_CLI_PLUGIN_SEARCH

// 1.4.2
// D_CFG_CLI_PLUGIN_VARIABLE
//   knob: 1 reads PROGRAM_PLUGIN_PATH - the program's name upper-cased,
// each `-` an `_` - and looks in its directories before the build's
// (1.4.1); 0 never reads it, for a program whose caller is not to be trusted
// with what code it loads, as one run with privileges it does not share
// with its caller: `plugin_path` and `cli.plugin_search` then refuse the
// user's file, the environment and the command line, and only the program
// and an override bind them. Default 1.
#ifndef D_CFG_CLI_PLUGIN_VARIABLE
    #define D_CFG_CLI_PLUGIN_VARIABLE    1
#endif  // D_CFG_CLI_PLUGIN_VARIABLE

// 1.4.3
// D_CFG_CLI_PLUGIN_STRICT_VERSION
//   knob: 1 refuses a module that belongs to another version of the program,
// naming both versions, and the command exits 2 (ruling cli-taken 15): the
// module runs its own copy of the core, so a sheet a newer window saves may
// be one an older program cannot read; 0 loads it, with a warning that names
// both. A module built to another plugin ABI is refused either way. A
// program's own setting overrides it per run
// (d_cli_program_set_plugin_versions). Default 1.
#ifndef D_CFG_CLI_PLUGIN_STRICT_VERSION
    #define D_CFG_CLI_PLUGIN_STRICT_VERSION 1
#endif  // D_CFG_CLI_PLUGIN_STRICT_VERSION

// 1.5    The shared settings file
//------------------------------------------------------------------------------
// 1.5.1
// D_CLI_UNKNOWN_SETTINGS_NONE
//   constant: `cli.unknown_settings` as `none`: nothing is said.
#define D_CLI_UNKNOWN_SETTINGS_NONE   0

// D_CLI_UNKNOWN_SETTINGS_TYPOS
//   constant: `cli.unknown_settings` as `typos`: a warning for a near miss
// ("did you mean") and for a djin's setting that djin does not have;
// nothing for a djin the program does not register, whose lines are
// another program's.
#define D_CLI_UNKNOWN_SETTINGS_TYPOS  1

// D_CLI_UNKNOWN_SETTINGS_ALL
//   constant: `cli.unknown_settings` as `all`: a warning for every such
// line.
#define D_CLI_UNKNOWN_SETTINGS_ALL    2

// D_CLI_UNKNOWN_SETTINGS_ERROR
//   constant: `cli.unknown_settings` as `error`: an error for every such
// line, and the run ends with 2.
#define D_CLI_UNKNOWN_SETTINGS_ERROR  3

// D_CFG_CLI_UNKNOWN_SETTINGS
//   knob: the default of `cli.unknown_settings`, what a program says of a
// line in the user's settings file - which every program shares - that
// names no setting it has: one of D_CLI_UNKNOWN_SETTINGS_*. Default
// D_CLI_UNKNOWN_SETTINGS_TYPOS.
#ifndef D_CFG_CLI_UNKNOWN_SETTINGS
    #define D_CFG_CLI_UNKNOWN_SETTINGS   D_CLI_UNKNOWN_SETTINGS_TYPOS
#endif  // D_CFG_CLI_UNKNOWN_SETTINGS

// 1.5.2
// D_CLI_SHARED_REFUSALS_NONE
//   constant: `cli.shared_refusals` as `none`: nothing is said.
#define D_CLI_SHARED_REFUSALS_NONE     0

// D_CLI_SHARED_REFUSALS_VERBOSE
//   constant: `cli.shared_refusals` as `verbose`: a note, only at -v.
#define D_CLI_SHARED_REFUSALS_VERBOSE  1

// D_CLI_SHARED_REFUSALS_WARN
//   constant: `cli.shared_refusals` as `warn`: a warning.
#define D_CLI_SHARED_REFUSALS_WARN     2

// D_CLI_SHARED_REFUSALS_ERROR
//   constant: `cli.shared_refusals` as `error`: an error, and the run ends
// with 2.
#define D_CLI_SHARED_REFUSALS_ERROR    3

// D_CFG_CLI_SHARED_REFUSALS
//   knob: the default of `cli.shared_refusals`, what a program says when a
// shared source - the user's settings file, or the environment under
// `DJINTERP_` - sets one of its settings that refuses that source (a row's
// refused sources): one of D_CLI_SHARED_REFUSALS_*. The program's own
// prefix in the environment is always warned of, and the command line
// always refused as an error. Default D_CLI_SHARED_REFUSALS_VERBOSE.
#ifndef D_CFG_CLI_SHARED_REFUSALS
    #define D_CFG_CLI_SHARED_REFUSALS    D_CLI_SHARED_REFUSALS_VERBOSE
#endif  // D_CFG_CLI_SHARED_REFUSALS

// 1.5.3
// D_CLI_UNKNOWN_DJIN_REASON
//   constant: `cli.unknown_djin` as `reason`: the registry's own reason -
// the name's first part names no djin, and the root takes it neither as a
// name nor as a scope (option_env's D_OPTION_ENV_REASON_FRAME).
#define D_CLI_UNKNOWN_DJIN_REASON  0

// D_CLI_UNKNOWN_DJIN_LOOKUP
//   constant: `cli.unknown_djin` as `lookup`: the kit's own lookup - no
// djin registered here has the name's first part, whatever the root takes.
#define D_CLI_UNKNOWN_DJIN_LOOKUP  1

// D_CFG_CLI_UNKNOWN_DJIN
//   knob: the default of `cli.unknown_djin`, how a program tells that a
// setting's name names a djin it does not register - the line another
// program's, which 1.5.1 says nothing of at its default - from a name it
// should know: one of D_CLI_UNKNOWN_DJIN_*. The two differ only for a first
// part the root takes as a scope: REASON counts such a name as one the
// program should know, LOOKUP as another program's. Default
// D_CLI_UNKNOWN_DJIN_REASON.
#ifndef D_CFG_CLI_UNKNOWN_DJIN
    #define D_CFG_CLI_UNKNOWN_DJIN       D_CLI_UNKNOWN_DJIN_REASON
#endif  // D_CFG_CLI_UNKNOWN_DJIN

// 1.5.4
// D_CFG_CLI_SETTINGS_SECTIONS
//   knob: the default of `cli.settings_sections`, whether the user's file
// is read in sections: 1 (the default), a line `[PROGRAM]` begins the lines
// for the program of that name alone, which every other program passes
// over, and `[*]` the lines for every program again; the lines before the
// first are every program's, so a file with no section is read as one
// without sections. 0: no line is a section's, and `[PROGRAM]` is a
// statement the file cannot take.
#ifndef D_CFG_CLI_SETTINGS_SECTIONS
    #define D_CFG_CLI_SETTINGS_SECTIONS  1
#endif  // D_CFG_CLI_SETTINGS_SECTIONS

// 1.6    Privileged runs
//------------------------------------------------------------------------------
// 1.6.1
// D_CFG_CLI_PRIVILEGED_REFUSE
//   knob: the default of `cli.privileged_refuse`, whether a run with
// privileges its caller lacks - a set-user-ID or set-group-ID program, or
// one given capabilities (AT_SECURE; issetugid) - refuses to let its caller
// choose the modules it loads: 1 (the default), the plugin settings,
// `cli.plugin_search` and `plugin_path`, refuse the user's file, the
// environment and the command line in such a run, as at
// D_CFG_CLI_PLUGIN_VARIABLE 0, whatever that knob says; 0, they take them.
// An ordinary run is never changed. Where the platform cannot tell
// (D_ENV_CLI_PRIVILEGE_NONE), no run is privileged.
#ifndef D_CFG_CLI_PRIVILEGED_REFUSE
    #define D_CFG_CLI_PRIVILEGED_REFUSE  1
#endif  // D_CFG_CLI_PRIVILEGED_REFUSE

// 1.6.2
// D_CFG_CLI_PRIVILEGED_OPTION
//   knob: 1 (the default) declares the setting `cli.privileged_refuse`,
// whose default is 1.6.1's, so that a program can choose at run time; in
// a privileged run its row refuses the caller's sources too, so only the
// program (d_cli_program_set_plugin_privileged) can change it. 0 compiles
// the setting out, 1.6.1 alone deciding.
#ifndef D_CFG_CLI_PRIVILEGED_OPTION
    #define D_CFG_CLI_PRIVILEGED_OPTION  1
#endif  // D_CFG_CLI_PRIVILEGED_OPTION

// 1.7    Validation
//------------------------------------------------------------------------------
#if !D_CFG_IS_BOOL(D_CFG_CLI_PLUGINS)
    #error "cfg_cli: D_CFG_CLI_PLUGINS must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_COLOUR)
    #error "cfg_cli: D_CFG_CLI_COLOUR must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_FORMATTER)
    #error "cfg_cli: D_CFG_CLI_FORMATTER must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_CONSOLE_WIDE)
    #error "cfg_cli: D_CFG_CLI_CONSOLE_WIDE must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_PLUGIN_VARIABLE)
    #error "cfg_cli: D_CFG_CLI_PLUGIN_VARIABLE must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_PLUGIN_STRICT_VERSION)
    #error "cfg_cli: D_CFG_CLI_PLUGIN_STRICT_VERSION must be 0 or 1"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_UNKNOWN_SETTINGS) < 0) ||                         \
      (D_CFG_NORM(D_CFG_CLI_UNKNOWN_SETTINGS) > 3) )
    #error "cfg_cli: D_CFG_CLI_UNKNOWN_SETTINGS must lie in [0, 3]"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_SHARED_REFUSALS) < 0) ||                          \
      (D_CFG_NORM(D_CFG_CLI_SHARED_REFUSALS) > 3) )
    #error "cfg_cli: D_CFG_CLI_SHARED_REFUSALS must lie in [0, 3]"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_UNKNOWN_DJIN) < 0) ||                             \
      (D_CFG_NORM(D_CFG_CLI_UNKNOWN_DJIN) > 1) )
    #error "cfg_cli: D_CFG_CLI_UNKNOWN_DJIN must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_SETTINGS_SECTIONS)
    #error "cfg_cli: D_CFG_CLI_SETTINGS_SECTIONS must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_PRIVILEGED_REFUSE)
    #error "cfg_cli: D_CFG_CLI_PRIVILEGED_REFUSE must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_CLI_PRIVILEGED_OPTION)
    #error "cfg_cli: D_CFG_CLI_PRIVILEGED_OPTION must be 0 or 1"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_HELP_WIDTH) < 40) ||                              \
      (D_CFG_NORM(D_CFG_CLI_HELP_WIDTH) > 1000) )
    #error "cfg_cli: D_CFG_CLI_HELP_WIDTH must lie in [40, 1000]"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_HELP_WIDTH_MAX) < 40) ||                          \
      (D_CFG_NORM(D_CFG_CLI_HELP_WIDTH_MAX) > 1000) )
    #error "cfg_cli: D_CFG_CLI_HELP_WIDTH_MAX must lie in [40, 1000]"
#endif

#if ( (D_CFG_NORM(D_CFG_CLI_HELP_COLUMN_MAX) < 10) ||                         \
      (D_CFG_NORM(D_CFG_CLI_HELP_COLUMN_MAX) >                                \
       (D_CFG_NORM(D_CFG_CLI_HELP_WIDTH) - 20)) )
    #error "cfg_cli: D_CFG_CLI_HELP_COLUMN_MAX must lie in [10, \
D_CFG_CLI_HELP_WIDTH - 20]"
#endif


//==============================================================================
// 2.  RESOLVED VALUES
//==============================================================================
// What the kit's headers and sources read. Each is 0 or 1, or a number.

// 2.1    Features
//------------------------------------------------------------------------------
// 2.1.1
// D_INTERNAL_CLI_PLUGINS
//   resolved: 1 when the plugin loader is compiled: asked for, and the
// platform has loadable modules.
#if ( (D_CFG_IS_ON(D_CFG_CLI_PLUGINS)) &&                                     \
      (D_ENV_CLI_MODULES != D_ENV_CLI_MODULES_NONE) )
    #define D_INTERNAL_CLI_PLUGINS 1
#else
    #define D_INTERNAL_CLI_PLUGINS 0
#endif

// 2.1.2
// D_INTERNAL_CLI_COLOUR
//   resolved: 1 when diagnostics may be coloured.
#define D_INTERNAL_CLI_COLOUR                                                  \
    D_CFG_NORM(D_CFG_CLI_COLOUR)

// 2.1.3
// D_INTERNAL_CLI_FORMATTER
//   resolved: 1 when help takes the kit's layout.
#define D_INTERNAL_CLI_FORMATTER                                               \
    D_CFG_NORM(D_CFG_CLI_FORMATTER)

// 2.1.4
// D_INTERNAL_CLI_CONSOLE_WIDE
//   resolved: 1 when a Windows console is written through WriteConsoleW:
// asked for, and the platform's consoles are Windows'.
#if ( (D_CFG_IS_ON(D_CFG_CLI_CONSOLE_WIDE)) &&                                \
      (D_ENV_CLI_CONSOLE == D_ENV_CLI_CONSOLE_WINDOWS) )
    #define D_INTERNAL_CLI_CONSOLE_WIDE 1
#else
    #define D_INTERNAL_CLI_CONSOLE_WIDE 0
#endif

// 2.2    Sizes
//------------------------------------------------------------------------------
// 2.2.1
// D_INTERNAL_CLI_HELP_WIDTH
//   resolved: help's width off a terminal.
#define D_INTERNAL_CLI_HELP_WIDTH                                              \
    D_CFG_NORM(D_CFG_CLI_HELP_WIDTH)

// 2.2.2
// D_INTERNAL_CLI_HELP_WIDTH_MAX
//   resolved: help's widest on a terminal.
#define D_INTERNAL_CLI_HELP_WIDTH_MAX                                          \
    D_CFG_NORM(D_CFG_CLI_HELP_WIDTH_MAX)

// 2.2.3
// D_INTERNAL_CLI_HELP_COLUMN_MAX
//   resolved: the furthest right a description starts.
#define D_INTERNAL_CLI_HELP_COLUMN_MAX                                         \
    D_CFG_NORM(D_CFG_CLI_HELP_COLUMN_MAX)

// 2.3    Plugins
//------------------------------------------------------------------------------
// 2.3.1
// D_INTERNAL_CLI_PLUGIN_SEARCH / _SEARCH_DEFAULT
//   resolved: the build's directories for a module, as D_CFG_CLI_PLUGIN_SEARCH
// writes them; and 1 when that is the default, the knob not given - which
// the kit's suites read, the places they expect a module looked for being
// the default's. Defined with the knob, in 1.4.1.
#define D_INTERNAL_CLI_PLUGIN_SEARCH                                           \
    D_CFG_CLI_PLUGIN_SEARCH

// 2.3.2
// D_INTERNAL_CLI_PLUGIN_VARIABLE
//   resolved: 1 when PROGRAM_PLUGIN_PATH is read.
#define D_INTERNAL_CLI_PLUGIN_VARIABLE                                         \
    D_CFG_NORM(D_CFG_CLI_PLUGIN_VARIABLE)

// 2.3.3
// D_INTERNAL_CLI_PLUGIN_STRICT_VERSION
//   resolved: 1 when a module of another version is refused, unless the
// program's setting says otherwise.
#define D_INTERNAL_CLI_PLUGIN_STRICT_VERSION                                   \
    D_CFG_NORM(D_CFG_CLI_PLUGIN_STRICT_VERSION)

// 2.4    Allocation
//------------------------------------------------------------------------------
// 2.4.1
// D_INTERNAL_CLI_MALLOC
//   resolved: the kit allocates through filesys's hooks, so that a block it
// returns from a filesys read and one it made itself are freed alike, by
// d_cli_free, and a host that captures filesys's allocations captures the
// kit's. Allocates through D_CFG_FILE_MALLOC.
#define D_INTERNAL_CLI_MALLOC(_size)          D_CFG_FILE_MALLOC(_size)

// D_INTERNAL_CLI_REALLOC
//   resolved: reallocates through filesys's hook, D_CFG_FILE_REALLOC.
#define D_INTERNAL_CLI_REALLOC(_ptr, _size)                                    \
    D_CFG_FILE_REALLOC(_ptr,                                                   \
                       _size)

// D_INTERNAL_CLI_FREE
//   resolved: frees through filesys's hook, D_CFG_FILE_FREE.
#define D_INTERNAL_CLI_FREE(_ptr)             D_CFG_FILE_FREE(_ptr)

// 2.5    Linkage
//------------------------------------------------------------------------------
// 2.5.1
// D_CLI_API
//   resolved: the kit's export mark, on every function its headers declare
// (env_vendor_attributes.h, 6.1.4). Empty in a static build; where the kit
// is built into a shared library - the shared core of DJINTERP_CLI_LINKAGE
// SHARED_CORE - D_CLI_SHARED is defined for the library and everything
// that links it, and D_CLI_BUILDING for the library's own sources.
#if defined(D_CLI_SHARED)
    #if defined(D_CLI_BUILDING)
        #define D_CLI_API D_EXPORT
    #else
        #define D_CLI_API D_IMPORT
    #endif
#else
    #define D_CLI_API
#endif

// 2.6    Settings
//------------------------------------------------------------------------------
// 2.6.1
// D_INTERNAL_CLI_SETTINGS_SECTIONS
//   resolved: 1 when the user's file is read in sections, unless a run's
// `cli.settings_sections` says otherwise.
#define D_INTERNAL_CLI_SETTINGS_SECTIONS                                       \
    D_CFG_NORM(D_CFG_CLI_SETTINGS_SECTIONS)

// 2.6.2
// D_INTERNAL_CLI_PRIVILEGED_REFUSE
//   resolved: 1 when a privileged run refuses its caller the plugin
// settings, unless the program says otherwise.
#define D_INTERNAL_CLI_PRIVILEGED_REFUSE                                       \
    D_CFG_NORM(D_CFG_CLI_PRIVILEGED_REFUSE)

// 2.6.3
// D_INTERNAL_CLI_PRIVILEGED_OPTION
//   resolved: 1 when `cli.privileged_refuse` is declared.
#define D_INTERNAL_CLI_PRIVILEGED_OPTION                                       \
    D_CFG_NORM(D_CFG_CLI_PRIVILEGED_OPTION)


#endif  // DJINTERP_CONFIG_TOOLS_CLI_CFG_CLI_H
