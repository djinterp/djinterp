/*******************************************************************************
* djinterp [option]                                                 option_env.h
*
*   An abstract machine's environment: the variables a machine - a printer,
* a parser, a test runner - is configured by. They are named and typed, and
* their defaults are pinned in the machine's schema, from its D_CFG_* knobs.
* Frames hold bindings, which can be set at run time, and frames nest. Built
* on the option core: a frame's bindings are dj_option cells in a
* dj_option_set.
*
*   A machine declares, a program binds. A machine declares its variables once,
* in a constant table of struct dj_option_env_var - name, kind, default, the
* values it accepts, one line of help - and reads them through this header.
* A program changes only what it wants changed:
*     d_option_env_put(&env, "key_width=30");                   // by text
*     d_option_env_load(&env, "style=json; select=-cpp_*", NULL);  // a script
*     d_option_env_import(&env, "DJINTERP_ENV_PRINTER_");      // from getenv
*     d_option_env_set_int(&env, 0u, var, 30);                 // by value
* Nothing is copied at start: a variable with no binding reads its schema's
* default, so a frame holds what was set and nothing else.
*
*   Local means two things, and both are here.
*   A frame is local to the machine that owns it. A frame may name a parent,
* whose bindings and declarations it sees through its own, so one shared
* configuration can sit under any number of machines, each overriding what it
* likes. Any frame may declare variables and scopes of its own; they are
* visible to it and to the frames beneath it, and a name is found innermost
* first. The program's root frame, the djin registry, is the top of every
* chain that wants one (option_env_registry.h).
*   A scope is local to a part of a machine: a printer's section, a parser's
* phase. A frame names its scopes, and a binding made in one - by text,
* "cpp_features.key_width=40" - is seen only there, ahead of the frame's
* unscoped binding.
*
*   Every binding says where it came from. A binding is made from a source -
* the program, a file, the process's environment, the command line, or an
* override - and a frame keeps one binding per source. The value in force is
* the one with the highest standing; among equals, the innermost frame's,
* and in it the scoped binding before the unscoped one; with none, the
* default, which names the knob it came from. So the order in which sources
* are applied cannot change the outcome, and removing one source's binding
* gives back the next one's.
*
*   A module makes its djin from tables. A module with settings of its own
* writes them as two tables, its settings' rows and its scopes, and two
* lines make its djin from them, sized by them (2.5).
*
*   Every change bumps a generation. A machine that compiled something from
* its variables, or caches one on a hot path (dj_option_env_cache), keeps
* d_option_env_generation and reads again when it moves, which covers the
* frame's parents too.
*
*   By default (D_CFG_OPTION_THREADSAFE 0) a frame belongs to one thread at a
* time while it is written; frames that are only read may be shared: set
* them up, then run. With 1 a change takes a lock and waits for any other,
* and a read takes none: it reads again when a change ran across it, so it
* never answers half of one. With 2 a mutex covers every read and change.
* Either way the lock covers every frame at once, a read walks parents
* under it, and a frame's text stays where it was written until the frame
* is initialized again, so a reader may keep what d_option_env_text gave
* it. A frame is still made, declared and given its parent before it is
* shared, and outlives its readers. Nothing here allocates.
*
*   The option core's 64-bit floor holds here: below it this header compiles
* to nothing (option_common.h).
*
* HOW TO USE
* ----------
*   Include option_env.h to give a machine settings. Declare its variables as a
* table of rows (D_OPTION_ENV_INT, _BOOL, _TEXT, _CHOICE, _FLAGS and their _KNOB
* forms), make a frame over storage the caller owns, and read each variable by
* id: d_option_env_int, _bool, _real, _text. A module with settings of its own
* declares its djin from two tables, D_OPTION_ENV_DJIN_DECLARE in its header and
* D_OPTION_ENV_DJIN_DEFINE in its unit, and registers it.
*
* OPTIONS
* -------
*   Every variable a program declares, bound by name from the environment, a
* settings file, a statement or the command line, each source of its own
* standing, in any scope the machine declares. The header declares none of its
* own.
*
* CONFIGURATION
* -------------
*   The D_CFG_OPTION_ENV_* knobs of config/c/option/cfg_option_env.h: the
* longest value read, the build's reader and whether the stock one is built
* (with 0, a build links no d_getenv_copy), the stock report of an import's
* failures, scoped imports and a djin's text arena; and D_CFG_OPTION_THREADSAFE,
* reading while a thread changes a frame (with 1 or 2, a build links c/sync's
* datomic.c and dmutex.c).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/option/option_env.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DECLARATIONS
    ------------
    1.  Variables
         1.  dj_option_env_kind
         2.  dj_option_env_name
         3.  dj_option_env_var
         4.  dj_option_env_true
    2.  Declaring a variable
         1.  D_OPTION_ENV_ROW
         2.  D_OPTION_ENV_BOOL
         3.  D_OPTION_ENV_INT
         4.  D_OPTION_ENV_INT_RANGE
         5.  D_OPTION_ENV_REAL
         6.  D_OPTION_ENV_TEXT
         7.  D_OPTION_ENV_CHOICE
         8.  D_OPTION_ENV_FLAGS
         9.  D_OPTION_ENV_INT_RANGE_NAMED
         10. D_OPTION_ENV_ROW_REFUSING
         11. D_OPTION_ENV_REFUSES
         12. D_OPTION_ENV_REFUSES_CALLER
    3.  Declaring a variable from a knob
         1.  D_OPTION_ENV_BOOL_KNOB
         2.  D_OPTION_ENV_INT_KNOB
         3.  D_OPTION_ENV_INT_RANGE_KNOB
         4.  D_OPTION_ENV_CHOICE_KNOB
         5.  D_OPTION_ENV_FLAGS_KNOB
         6.  D_OPTION_ENV_INT_RANGE_KNOB_NAMED
         7.  D_OPTION_ENV_TEXT_KNOB
         8.  D_OPTION_ENV_BOOL_CAP_KNOB
2.  FRAMES
    ------
    1.  The frame
         1.  fn_option_env_getenv
         2.  dj_option_env
         3.  D_OPTION_ENV_GLOBAL
         4.  D_OPTION_ENV_NONE
         5.  D_OPTION_ENV_DEPTH_MAX
         6.  D_OPTION_ENV_ID
         7.  D_OPTION_ENV_ID_DEPTH
         8.  D_OPTION_ENV_ID_INDEX
    2.  Where a value came from
         1.  dj_option_env_source
         2.  dj_option_env_value
         3.  dj_option_env_layer
    3.  Storage
         1.  D_OPTION_ENV_DECLARE
         2.  D_OPTION_ENV_STORAGE_INIT
         3.  D_OPTION_ENV_VIEW
    4.  Setting up
    5.  A module's own djin
         1.  D_OPTION_ENV_DJIN_SOURCES
         2.  D_OPTION_ENV_DJIN_BINDINGS
         3.  D_OPTION_ENV_DJIN_DECLARE
         4.  D_OPTION_ENV_DJIN_DEFINE
         5.  D_OPTION_ENV_DJIN_DEFINE_TEXT
         6.  D_OPTION_ENV_DJIN_VAR
         7.  D_OPTION_ENV_DJIN_SCOPE
3.  VARIABLES AT RUN TIME
    ---------------------
    1.  Finding
    2.  Reading
    3.  Binding by value
    4.  Binding by text
         1.  dj_option_env_reason
         2.  dj_option_env_report
         3.  fn_option_env_report
    5.  Writing as text
         1.  dj_option_env_checked
    6.  Reading on a hot path
         1.  dj_option_env_cache
         2.  D_OPTION_ENV_CACHE_INIT
*/

#ifndef DJINTERP_C_OPTION_ENV_H
#define DJINTERP_C_OPTION_ENV_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"                           // framework root
#include "./option_common.h"                       // struct dj_option,
                                                   // dj_option_result
#include "./option_set_common.h"                   // struct dj_option_set
#include "../../config/c/option/cfg_option_env.h"  // the import's report,
                                                   // the threads' lock
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: the floor;
                                                // int64_t, uint32_t, int32_t,
                                                // INT64_MIN, INT64_MAX

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DECLARATIONS
//==============================================================================

// 1.1    Variables
//------------------------------------------------------------------------------
// 1.1.1
// dj_option_env_kind
//   enum: what a variable holds.
enum dj_option_env_kind
{
    D_OPTION_ENV_KIND_BOOL   = 1,  // bool: 1/0, true/false, yes/no, on/off
    D_OPTION_ENV_KIND_INT    = 2,  // int64_t: decimal, 0x, 0o or 0b
    D_OPTION_ENV_KIND_REAL   = 3,  // double, read in the C locale's form
    D_OPTION_ENV_KIND_TEXT   = 4,  // const char*, NUL-terminated; may be null
    D_OPTION_ENV_KIND_CHOICE = 5,  // int64_t: one of the variable's names
    D_OPTION_ENV_KIND_FLAGS  = 6   // int64_t: an OR of the variable's names
};

// 1.1.2
// dj_option_env_name
//   struct: one named value of a CHOICE or FLAGS variable: a choice's value,
// or the bits a flag name stands for - one bit, or several, as "all" does.
// An INT may name values too, as "unbounded" for a depth guard: text may give
// one by name, it is written back by name, and it is taken even outside the
// INT's range.
struct dj_option_env_name
{
    const char* name;
    int64_t     value;
};

// 1.1.3
// dj_option_env_var
//   struct: a variable's declaration: one row of a machine's schema, and of
// the djin registry. Rows are constant and borrowed; section 1.2 builds them.
//
//   The default is pinned here and nowhere else (option.h: "DEFAULTS ARE
// PINNED IN THE SCHEMA"): `integer` for BOOL, INT, CHOICE and FLAGS, `real`
// for REAL, `text` for TEXT; `knob` names the D_CFG_* it is, when it is one.
// A name, and an alias, must be an identifier - letters, digits,
// underscores - so it can be written in text and in a template.
//   What a row accepts is checked on every binding: an INT within [minimum,
// maximum], or one of its named values; a CHOICE's names, a FLAGS's bits; and
// a default must be one of these. A name in `unbuilt` is ruled
// but not built: refused by name, with D_OPTION_STATUS_POLICY_REJECTED,
// never accepted and ignored.
//   A row may refuse sources, too (1.2.10): a binding from one fails with
// D_OPTION_STATUS_POLICY_REJECTED, by name, as an unbuilt value does. A row
// whose value chooses what code a program loads refuses ENVIRONMENT, say, so
// that only the program, a file it reads and its command line set it.
// DEFAULT cannot be refused.
struct dj_option_env_var
{
    const char*                      name;           // "key_width"
    const char*                      help;           // one line; may be null
    const char*                      alias;          // an older name, or null
    const char*                      knob;           // the default's D_CFG_*,
                                                     // or null
    const struct dj_option_env_name* names;          // CHOICE and FLAGS; an
                                                     // INT's named values
    const struct dj_option_env_name* unbuilt;        // ruled, not built; or
                                                     // null
    const char*                      text;           // TEXT's default
    int64_t                          integer;        // the others' default
    int64_t                          minimum;        // INT: the least taken
    int64_t                          maximum;        // INT: the most taken
    double                           real;           // REAL's default
    uint32_t                         name_count;     // entries in names
    uint32_t                         unbuilt_count;  // entries in unbuilt
    int32_t                          kind;           // enum dj_option_env_kind
    uint32_t                         refused;        // sources it refuses:
                                                     // D_OPTION_ENV_REFUSES
                                                     // bits; 0 for none
};

// 1.1.4
// dj_option_env_true
//   variable: the one name "true", of value 1: the value a bool's row lists
// as not built where the build leaves its thing out
// (D_OPTION_ENV_BOOL_CAP_KNOB). A bool's row that lists it refuses true,
// from every source, as POLICY_REJECTED, its reason
// D_OPTION_ENV_REASON_UNBUILT.
extern const struct dj_option_env_name dj_option_env_true[1];

// 1.2    Declaring a variable
//------------------------------------------------------------------------------
//   brace initialisers for a constant schema table, which C++98 cannot build
// member by member. Each argument is evaluated once; a knob's is also
// stringised, which evaluates nothing.

// 1.2.1
// D_OPTION_ENV_ROW
//   macro: a whole row, every member given: what the macros below build
// from, and what a row with an alias, an unbuilt list or a range of its own
// is written with.
#define D_OPTION_ENV_ROW(kind,                                                 \
                         name,                                                 \
                         names,                                                \
                         name_count,                                           \
                         unbuilt,                                              \
                         unbuilt_count,                                        \
                         text,                                                 \
                         integer,                                              \
                         minimum,                                              \
                         maximum,                                              \
                         real,                                                 \
                         alias,                                                \
                         knob,                                                 \
                         help)                                                 \
    { (name), (help), (alias), (knob), (names), (unbuilt), (text),             \
      (int64_t)(integer), (int64_t)(minimum), (int64_t)(maximum),              \
      (double)(real), (uint32_t)(name_count), (uint32_t)(unbuilt_count),       \
      (int32_t)(kind), 0u }

// 1.2.2
// D_OPTION_ENV_BOOL
//   macro: a bool variable.
#define D_OPTION_ENV_BOOL(name, dflt, help)                                    \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     ((dflt) != 0) ? 1 : 0,                                    \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.3
// D_OPTION_ENV_INT
//   macro: an int variable, any value accepted.
#define D_OPTION_ENV_INT(name, dflt, help)                                     \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     dflt,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.4
// D_OPTION_ENV_INT_RANGE
//   macro: an int variable that accepts [minimum, maximum] only.
#define D_OPTION_ENV_INT_RANGE(name, dflt, minimum, maximum, help)             \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     dflt,                                                     \
                     minimum,                                                  \
                     maximum,                                                  \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.5
// D_OPTION_ENV_REAL
//   macro: a real variable.
#define D_OPTION_ENV_REAL(name, dflt, help)                                    \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_REAL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0,                                                        \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     dflt,                                                     \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.6
// D_OPTION_ENV_TEXT
//   macro: a text variable; its default may be NULL.
#define D_OPTION_ENV_TEXT(name, dflt, help)                                    \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_TEXT,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     dflt,                                                     \
                     0,                                                        \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.7
// D_OPTION_ENV_CHOICE
//   macro: a choice variable over an array of struct dj_option_env_name.
#define D_OPTION_ENV_CHOICE(name, names, dflt, help)                           \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,                                 \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     dflt,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.8
// D_OPTION_ENV_FLAGS
//   macro: a flags variable over an array of struct dj_option_env_name.
#define D_OPTION_ENV_FLAGS(name, names, dflt, help)                            \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_FLAGS,                                  \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     dflt,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.9
// D_OPTION_ENV_INT_RANGE_NAMED
//   macro: an int variable that accepts [minimum, maximum], and the values an
// array of struct dj_option_env_name names, inside the range or out of it.
// Text gives a named value by its name, ignoring case, or by its number; it
// is written back by its name. The default may be a named value.
#define D_OPTION_ENV_INT_RANGE_NAMED(name,                                     \
                                     dflt,                                     \
                                     minimum,                                  \
                                     maximum,                                  \
                                     names,                                    \
                                     help)                                     \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     dflt,                                                     \
                     minimum,                                                  \
                     maximum,                                                  \
                     0.0,                                                      \
                     NULL,                                                     \
                     NULL,                                                     \
                     help)

// 1.2.10
// D_OPTION_ENV_ROW_REFUSING
//   macro: a whole row as D_OPTION_ENV_ROW, which also names the sources it
// refuses: D_OPTION_ENV_REFUSES bits, joined by '|'; DEFAULT's is not one.
#define D_OPTION_ENV_ROW_REFUSING(kind,                                        \
                                  name,                                        \
                                  names,                                       \
                                  name_count,                                  \
                                  unbuilt,                                     \
                                  unbuilt_count,                               \
                                  text,                                        \
                                  integer,                                     \
                                  minimum,                                     \
                                  maximum,                                     \
                                  real,                                        \
                                  alias,                                       \
                                  knob,                                        \
                                  help,                                        \
                                  refused)                                     \
    { (name), (help), (alias), (knob), (names), (unbuilt), (text),             \
      (int64_t)(integer), (int64_t)(minimum), (int64_t)(maximum),              \
      (double)(real), (uint32_t)(name_count), (uint32_t)(unbuilt_count),       \
      (int32_t)(kind), (uint32_t)(refused) }

// 1.2.11
// D_OPTION_ENV_REFUSES
//   macro: the bit of a row's refused sources that stands for one source.
#define D_OPTION_ENV_REFUSES(source)                                           \
    ((uint32_t)1u << (uint32_t)(source))

// 1.2.12
// D_OPTION_ENV_REFUSES_CALLER
//   macro: the sources a program's caller controls, refused together: its
// environment, the settings file the program finds through that environment,
// and its command line. Only the program's own code, and a test's override,
// then set the row: what a row whose value chooses the code a privileged
// program loads refuses (option_env's decision 69). A program whose builder
// trusts one of them defines its own set first.
#ifndef D_OPTION_ENV_REFUSES_CALLER
    #define D_OPTION_ENV_REFUSES_CALLER                                        \
        ( D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_FILE)        |              \
          D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_ENVIRONMENT) |              \
          D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_COMMAND_LINE) )
#endif  // D_OPTION_ENV_REFUSES_CALLER

// 1.3    Declaring a variable from a knob
//------------------------------------------------------------------------------
//   the knob-and-option pattern's first half: the default is the knob, and
// the row records the knob's name, so a reader asked where a value came from
// can say "the default, D_CFG_ENV_PRINTER_STYLE". The knob's cascade (its
// cfg_*.h) decides its value at compile time; a binding overrides it at run
// time.

// 1.3.1
// D_OPTION_ENV_BOOL_KNOB
//   macro: a bool variable whose default is a knob.
#define D_OPTION_ENV_BOOL_KNOB(name, knob, help)                               \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     ((knob) != 0) ? 1 : 0,                                    \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.2
// D_OPTION_ENV_INT_KNOB
//   macro: an int variable whose default is a knob.
#define D_OPTION_ENV_INT_KNOB(name, knob, help)                                \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     knob,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.3
// D_OPTION_ENV_INT_RANGE_KNOB
//   macro: an int variable of a range, whose default is a knob.
#define D_OPTION_ENV_INT_RANGE_KNOB(name, knob, minimum, maximum, help)        \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     knob,                                                     \
                     minimum,                                                  \
                     maximum,                                                  \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.4
// D_OPTION_ENV_CHOICE_KNOB
//   macro: a choice variable whose default is a knob.
#define D_OPTION_ENV_CHOICE_KNOB(name, names, knob, help)                      \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,                                 \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     knob,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.5
// D_OPTION_ENV_FLAGS_KNOB
//   macro: a flags variable whose default is a knob.
#define D_OPTION_ENV_FLAGS_KNOB(name, names, knob, help)                       \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_FLAGS,                                  \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     knob,                                                     \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.6
// D_OPTION_ENV_INT_RANGE_KNOB_NAMED
//   macro: an int variable of a range with named values (1.2.9), whose
// default is a knob; the knob may be one of the named values.
#define D_OPTION_ENV_INT_RANGE_KNOB_NAMED(name,                                \
                                          knob,                                \
                                          minimum,                             \
                                          maximum,                             \
                                          names,                               \
                                          help)                                \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT,                                    \
                     name,                                                     \
                     names,                                                    \
                     sizeof(names) / sizeof((names)[0]),                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     knob,                                                     \
                     minimum,                                                  \
                     maximum,                                                  \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.7
// D_OPTION_ENV_TEXT_KNOB
//   macro: a text variable whose default is a knob: a string literal, or
// NULL.
#define D_OPTION_ENV_TEXT_KNOB(name, knob, help)                               \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_TEXT,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     knob,                                                     \
                     0,                                                        \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// 1.3.8
// D_OPTION_ENV_BOOL_CAP_KNOB
//   macro: a bool variable whose knob is its default and its ceiling: where
// the knob is 1 it is a D_OPTION_ENV_BOOL_KNOB; where it is 0 the build
// leaves its thing out, so false is taken and true is refused from every
// source, as not built (dj_option_env_true), rather than taken and ignored.
#define D_OPTION_ENV_BOOL_CAP_KNOB(name, knob, help)                           \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     dj_option_env_true,                                       \
                     ((knob) != 0) ? 0u : 1u,                                  \
                     NULL,                                                     \
                     ((knob) != 0) ? 1 : 0,                                    \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)


//==============================================================================
// 2.  FRAMES
//==============================================================================

// 2.1    The frame
//------------------------------------------------------------------------------
// 2.1.1
// fn_option_env_getenv
//   type: reads one environment variable for an import: writes its value
// and a NUL into _value, and its length into *_length. Returns 1 when it is
// set (empty is set), 0 when it is not, and -1 when _size is too small,
// with the length it needs in *_length; it writes nothing then. An import
// asks the frame's reader, else its parent's, else the build's
// (D_CFG_OPTION_ENV_GETENV), so a module, a sandbox or a test supplies its
// own environment (option_env's decision 83).
typedef int32_t (*fn_option_env_getenv)(void*       _context,
                                        const char* _name,
                                        char*       _value,
                                        size_t      _size,
                                        size_t*     _length);

// 2.1.2
// dj_option_env
//   struct: one frame: its bindings, its parent, its own declarations and
// scopes, its text arena. Built over caller storage by D_OPTION_ENV_VIEW; it
// points into that storage, so it is not copied.
//
//   A variable's id is its declaring frame's depth - its count of ancestors
// - in bits 20 to 27, and its index among that frame's declarations below;
// a scope's id is the same with the index plus 1, and 0 is the global scope.
// So a root's ids are plain indices, ids from different frames never meet,
// and a frame may declare while frames beneath it exist.
struct dj_option_env
{
    struct dj_option_set              set;            // the bindings
    struct dj_option_env*             parent;         // or null: a root
    const struct dj_option_env_var**  vars;           // its declarations
    const char* const*                scopes;         // scope s's name is
                                                      // scopes[s - 1]
    const char*                       name;           // or null; a djin's
    char*                             text;           // the text arena
    size_t                            text_capacity;  // its size
    size_t                            text_used;      // its high-water mark
    uint32_t                          var_count;      // declared here
    uint32_t                          var_capacity;   // room for more
    uint32_t                          scope_count;    // named here
    uint32_t                          generation;     // bumped by each change
    uint32_t                          depth;          // ancestors: 0 at a root
    uint32_t                          child_count;    // frames it is parent of
    fn_option_env_getenv              reader;         // or null: the parent's
    void*                             reader_context; // passed to it
};

// 2.1.3
// D_OPTION_ENV_GLOBAL
//   constant: the scope that is everywhere: a binding in it holds in every
// scope that has none of its own.
#define D_OPTION_ENV_GLOBAL     0u

// 2.1.4
// D_OPTION_ENV_NONE
//   constant: no variable: what d_option_env_var_id gives past the last.
#define D_OPTION_ENV_NONE       0xFFFFFFFFu

// 2.1.5
// D_OPTION_ENV_DEPTH_MAX
//   constant: the deepest a frame may be: 255 ancestors.
#define D_OPTION_ENV_DEPTH_MAX  255u

// 2.1.6
// D_OPTION_ENV_ID
//   macro: the id of a frame's own variable, or scope less 1, from the frame's
// depth and its place there: what a machine that keeps a frame's ids needs
// after the frame's depth changes (d_option_env_set_parent).
#define D_OPTION_ENV_ID(depth,                                                 \
                        index)                                                 \
    ( (((uint32_t)(depth) & 0xFFu) << 20) |                                    \
      ((uint32_t)(index) & 0x000FFFFFu) )

// 2.1.7
// D_OPTION_ENV_ID_DEPTH
//   macro: the depth of the frame an id's variable or scope belongs to.
#define D_OPTION_ENV_ID_DEPTH(id)  ( ((uint32_t)(id) >> 20) & 0xFFu )

// 2.1.8
// D_OPTION_ENV_ID_INDEX
//   macro: an id's place among its frame's own variables, or scopes from 1.
#define D_OPTION_ENV_ID_INDEX(id)  ( (uint32_t)(id) & 0x000FFFFFu )

// 2.2    Where a value came from
//------------------------------------------------------------------------------
// 2.2.1
// dj_option_env_source
//   enum: where a binding came from, in ascending standing: a binding yields
// only to one of higher standing, so the order sources are applied in cannot
// change the value in force. DEFAULT is never a binding: it is what an
// unbound variable reads, the schema's default, which a knob may have set.
enum dj_option_env_source
{
    D_OPTION_ENV_SOURCE_DEFAULT      = 0,  // the schema's; its knob's
    D_OPTION_ENV_SOURCE_PROGRAM      = 1,  // the program, in code
    D_OPTION_ENV_SOURCE_FILE         = 2,  // a configuration file or sheet
    D_OPTION_ENV_SOURCE_ENVIRONMENT  = 3,  // the process's environment
    D_OPTION_ENV_SOURCE_COMMAND_LINE = 4,  // the command line
    D_OPTION_ENV_SOURCE_OVERRIDE     = 5,  // forced: a scoped override, a test
    D_OPTION_ENV_SOURCES             = 6
};

// 2.2.2
// dj_option_env_value
//   struct: a variable's value in force, as d_option_env_get reads it, and
// where it came from.
struct dj_option_env_value
{
    const char* text;     // TEXT: the text, or null; CHOICE: its name, or
                          // null for a value with none
    int64_t     integer;  // BOOL (0 or 1), INT, CHOICE, FLAGS
    double      real;     // REAL
    int32_t     kind;     // enum dj_option_env_kind
    int32_t     bound;    // 1 when a frame bound it; 0 for the default
    int32_t     source;   // enum dj_option_env_source; DEFAULT when unbound
    uint32_t    depth;    // the binding frame's depth; D_OPTION_ENV_NONE
                          // for the default
};

// 2.2.3
// dj_option_env_layer
//   struct: one binding that bears on a variable in a scope, or the default
// under them all, as d_option_env_layers lists them: what `get
// --show-origin` shows. The default's layer is the last: its frame is the
// one that declares the variable, its value is unbound (source DEFAULT,
// depth D_OPTION_ENV_NONE), and its `knob` names the D_CFG_* it came from.
struct dj_option_env_layer
{
    const struct dj_option_env* frame;  // the frame that holds it, or
                                        // declares the variable
    struct dj_option_env_value  value;  // its value, source and depth
    uint32_t                    scope;  // the scope asked, or the global one
    int32_t                     shown;  // 1 for the one in force
    const char*                 knob;   // the default's: its D_CFG_* name,
                                        // or null; null for a binding
};

// 2.3    Storage
//------------------------------------------------------------------------------
// 2.3.1
// D_OPTION_ENV_DECLARE
//   macro: declares a frame's storage: room for `bindings` bindings - one
// per source, per scope, per variable bound - `vars` declarations (0 for a
// frame that declares none) and `text` bytes of arena. Every slot a binding
// needs is at most eight bytes and eight-aligned, so a uint64_t per binding
// is enough value block.
#define D_OPTION_ENV_DECLARE(name,                                             \
                             bindings,                                         \
                             vars,                                             \
                             text)                                             \
    struct name                                                                \
    {                                                                          \
        uint64_t                        value_block[(bindings) ? (bindings)    \
                                                               : 1u];          \
        struct dj_option                option_block[(bindings) ? (bindings)   \
                                                                : 1u];         \
        const struct dj_option_env_var* var_block[(vars) ? (vars) : 1u];       \
        char                            text_block[(text) ? (text) : 1u];      \
    }

// 2.3.2
// D_OPTION_ENV_STORAGE_INIT
//   macro: the zero initialiser for a D_OPTION_ENV_DECLARE storage object.
#define D_OPTION_ENV_STORAGE_INIT                                              \
    { { 0u }, { { 0u, 0u, 0u, 0u, 0u, 0u } }, { NULL }, { 0 } }

// 2.3.3
// D_OPTION_ENV_VIEW
//   macro: makes a frame over a D_OPTION_ENV_DECLARE storage object: every
// size is read from the storage, so the frame cannot disagree with it.
#define D_OPTION_ENV_VIEW(env,                                                 \
                          storage)                                             \
    d_option_env_init((env),                                                   \
                      (storage).option_block,                                  \
                      (unsigned char*)(storage).value_block,                   \
                      (uint32_t)(sizeof((storage).option_block) /              \
                                 sizeof((storage).option_block[0])),           \
                      (uint32_t)sizeof((storage).value_block),                 \
                      (storage).var_block,                                     \
                      (uint32_t)(sizeof((storage).var_block) /                 \
                                 sizeof((storage).var_block[0])),              \
                      (storage).text_block,                                    \
                      sizeof((storage).text_block))

// 2.4    Setting up
//------------------------------------------------------------------------------
/**
 * @brief Makes an empty root frame over the caller's storage.
 *
 * @note D_OPTION_ENV_VIEW passes every argument from a storage object.
 *
 * @param[out] _env               the frame.
 * @param[in]  _options           binding storage: _binding_capacity cells.
 * @param[in]  _values            value storage: _value_capacity bytes,
 *                                eight-aligned.
 * @param[in]  _binding_capacity  the most bindings.
 * @param[in]  _value_capacity    the value storage's size.
 * @param[in]  _vars              declaration storage.
 * @param[in]  _var_capacity      the most declarations.
 * @param[in]  _text              the arena; may be null when _text_capacity
 *                                is 0.
 * @param[in]  _text_capacity     its size.
 * @return D_OPTION_STATUS_OK, or INVALID_ARGUMENT for a null pointer where
 *         storage was promised.
 */
struct dj_option_result
d_option_env_init(
    struct dj_option_env*            _env,
    struct dj_option*                _options,
    unsigned char*                   _values,
    uint32_t                         _binding_capacity,
    uint32_t                         _value_capacity,
    const struct dj_option_env_var** _vars,
    uint32_t                         _var_capacity,
    char*                            _text,
    size_t                           _text_capacity
);

/**
 * @brief Declares one variable in a frame: visible to it and to every frame
 *        beneath it, ahead of an ancestor's of the same name.
 *
 * @param[in,out] _env  the frame.
 * @param[in]     _var  the declaration; borrowed, so it must outlive the
 *                      frame.
 * @return the variable's id; KEY_DUPLICATE for a name or alias this frame
 *         already declares, INVALID_ARGUMENT for a declaration that is
 *         malformed (no name; a name or alias that is not an identifier; an
 *         unknown kind; a CHOICE or FLAGS with no names; an INT range that is
 *         empty or leaves out its default), CAPACITY when the frame is full.
 */
struct dj_option_result
d_option_env_declare(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _var
);

/**
 * @brief Declares a schema: a table of variables, in order, so their ids are
 *        consecutive.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _schema  the table; borrowed.
 * @param[in]     _count   its rows.
 * @return the first variable's id; or the first failure, as
 *         d_option_env_declare, with the rows before it declared.
 */
struct dj_option_result
d_option_env_declare_all(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _schema,
    uint32_t                        _count
);

/**
 * @brief Names a frame's scopes: its scope s, from 1, is _names[s - 1].
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _names  the names, identifiers; borrowed.
 * @param[in]     _count  how many.
 * @return the first scope's id; INVALID_ARGUMENT for a null frame, or names
 *         missing.
 */
struct dj_option_result
d_option_env_set_scopes(
    struct dj_option_env* _env,
    const char* const*    _names,
    uint32_t              _count
);

/**
 * @brief Gives a frame a parent, whose bindings and declarations it then
 *        sees through its own; null makes it a root again.
 *
 * @note The frame's own bindings are removed, since their ids may name the
 *       old chain's variables, and the ids of its own variables change with
 *       its depth.
 *
 * @param[in,out] _env     the frame; no frame may have it as parent.
 * @param[in,out] _parent  the parent; borrowed; it counts its children.
 * @return D_OPTION_STATUS_OK; INVALID_ARGUMENT for a frame with children of
 *         its own, or a parent that would make a cycle; CAPACITY past
 *         D_OPTION_ENV_DEPTH_MAX.
 * @post The generation in force is above any it had before, so a cache
 *       filled from the old chain reads again.
 */
struct dj_option_result
d_option_env_set_parent(
    struct dj_option_env* _env,
    struct dj_option_env* _parent
);

/**
 * @brief Names a frame: a djin's name, by which the registry finds it.
 *
 * @param[in,out] _env   the frame.
 * @param[in]     _name  an identifier, borrowed; or null.
 * @return D_OPTION_STATUS_OK, or INVALID_ARGUMENT for a name that is not an
 *         identifier.
 */
struct dj_option_result
d_option_env_set_name(
    struct dj_option_env* _env,
    const char*           _name
);

/**
 * @brief Checks a frame's own declarations and scopes as declaring them
 *        would: each row well formed, no name or alias twice, each scope's
 *        name an identifier and none twice, and, with scoped imports, no
 *        environment name made twice (option_env's decision 47). For a
 *        frame whose storage took its rows without declaring them, as a
 *        djin made by D_OPTION_ENV_DJIN_DEFINE does: a module's suite asks
 *        it of its djin.
 *
 * @param[in] _env  the frame.
 * @return D_OPTION_STATUS_OK; INVALID_ARGUMENT for a null frame, a row
 *         d_option_env_declare would refuse as malformed, or a scope's name
 *         that is not an identifier; KEY_DUPLICATE for a name twice.
 */
struct dj_option_result
d_option_env_verify(
    const struct dj_option_env* _env
);

/**
 * @brief Removes every binding of a frame, from every source: each variable
 *        reads its parent's value, or its default, again.
 *
 * @param[in,out] _env  the frame.
 */
void
d_option_env_clear(
    struct dj_option_env* _env
);

/**
 * @brief Lets go of the frame's parent, as d_option_env_set_parent(_env, NULL)
 *        does.
 *
 * @param[in,out] _env  the frame.
 */
void
d_option_env_detach(
    struct dj_option_env* _env
);

/**
 * @brief The generation in force: the sum of the frame's and its parents'.
 *
 * @note A machine that compiled something from the variables compiles it again
 *       when this changes.
 *
 * @param[in] _env  the frame.
 * @return the generation; 0 for a null frame.
 */
uint32_t
d_option_env_generation(
    const struct dj_option_env* _env
);

/**
 * @brief The root of a frame's chain: the frame with no parent.
 *
 * @param[in] _env  the frame.
 * @return the root; null for a null frame.
 */
const struct dj_option_env*
d_option_env_root(
    const struct dj_option_env* _env
);

/**
 * @brief A kind's name: "int" for INT.
 *
 * @param[in] _kind  the kind.
 * @return the name, static text; "unknown" for a value that is no kind.
 */
const char*
d_option_env_kind_name(
    int32_t _kind
);

/**
 * @brief A source's name: "command line" for COMMAND_LINE.
 *
 * @param[in] _source  the source.
 * @return the name, static text; "unknown" for a value that is no source.
 */
const char*
d_option_env_source_name(
    int32_t _source
);

// 2.5    A module's own djin
//------------------------------------------------------------------------------
//   A module with settings of its own makes its djin from two tables
// (option_env's decisions 96 and 100): its settings, rows X(m, id, row),
// `row` one of 1.2's and 1.3's rows named as the setting is within its
// scope, and `id` that name as an identifier; and its scopes, rows
// X(m, scope), each an identifier, the table empty for none. Its header
// declares the djin, its unit defines it, and its registration adds it:
//     #define D_DB_SETTINGS(X, m)
//         X(m, vendor_message,
//           D_OPTION_ENV_BOOL_CAP_KNOB("vendor_message",
//                                      D_CFG_DB_LOG_VENDOR_MESSAGE,
//                                      "a vendor's message in records"))
//     #define D_DB_SETTINGS_SCOPES(X, m)  X(m, log)
//
//     D_OPTION_ENV_DJIN_DECLARE(db, D_DB_SETTINGS, D_DB_SETTINGS_SCOPES);
//     D_OPTION_ENV_DJIN_DEFINE(db, "db", D_DB_SETTINGS, D_DB_SETTINGS_SCOPES)
//
//     d_option_env_registry_add(d_option_env_registry(), d_db_djin());
//     d_option_env_bool(d_db_djin(), D_OPTION_ENV_DJIN_SCOPE(db, log),
//                       D_OPTION_ENV_DJIN_VAR(db, vendor_message));
// (each table's lines ending in a backslash). The djin is ready before the
// program runs: its initialiser holds its rows, its scopes and its name.
// Its room is counted from the tables, a binding a source a scope a
// setting, so no binding is refused for want of it; its text arena is
// D_CFG_OPTION_ENV_DJIN_TEXT bytes. Its rows are not declared one by one,
// so a module's suite asks d_option_env_verify of d_<m>_djin().

// 2.5.1
// D_OPTION_ENV_DJIN_SOURCES
//   constant: the sources a binding may come from, PROGRAM to OVERRIDE; a
// frame keeps one binding of each, a scope and a variable.
#define D_OPTION_ENV_DJIN_SOURCES  5u

// 2.5.2
// D_OPTION_ENV_DJIN_BINDINGS
//   macro: the bindings a djin of `settings` settings and `scopes` scopes
// can hold at once: one a source, a scope - the global one among them - and
// a setting.
#define D_OPTION_ENV_DJIN_BINDINGS(settings,                                   \
                                   scopes)                                     \
    ( (uint32_t)(settings) * D_OPTION_ENV_DJIN_SOURCES *                       \
      ((uint32_t)(scopes) + 1u) )

// D_INTERNAL_OPTION_ENV_DJIN_INDEX
//   macro: a setting's table row as its place, d_<m>_setting_<id>.
#define D_INTERNAL_OPTION_ENV_DJIN_INDEX(m, id, row)  d_##m##_setting_##id,

// D_INTERNAL_OPTION_ENV_DJIN_PLACE
//   macro: a scope's table row as its place, d_<m>_scope_<scope>.
#define D_INTERNAL_OPTION_ENV_DJIN_PLACE(m, scope)    d_##m##_scope_##scope,

// D_INTERNAL_OPTION_ENV_DJIN_ROW
//   macro: a setting's table row as the djin's row.
#define D_INTERNAL_OPTION_ENV_DJIN_ROW(m, id, row)    row,

// D_INTERNAL_OPTION_ENV_DJIN_VAR
//   macro: a setting's table row as a pointer to the djin's row.
#define D_INTERNAL_OPTION_ENV_DJIN_VAR(m, id, row)                             \
    &dj_internal_##m##_djin_rows[d_##m##_setting_##id],

// D_INTERNAL_OPTION_ENV_DJIN_NAME
//   macro: a scope's table row as its name.
#define D_INTERNAL_OPTION_ENV_DJIN_NAME(m, scope)     #scope,

// 2.5.3
// D_OPTION_ENV_DJIN_DECLARE
//   macro: in a module's header, ended by a semicolon, from its tables
// `setting_rows` and `scope_rows`: each setting's place,
// d_<m>_setting_<id>, and their count, d_<m>_settings; each scope's place,
// d_<m>_scope_<scope>, from 0, and their count, d_<m>_scopes; and
// d_<m>_djin, which gives the djin's frame.
#define D_OPTION_ENV_DJIN_DECLARE(m,                                           \
                                  setting_rows,                                \
                                  scope_rows)                                  \
    enum                                                                       \
    {                                                                          \
        setting_rows(D_INTERNAL_OPTION_ENV_DJIN_INDEX,                         \
                     m)                                                        \
        d_##m##_settings                                                       \
    };                                                                         \
    enum                                                                       \
    {                                                                          \
        scope_rows(D_INTERNAL_OPTION_ENV_DJIN_PLACE,                           \
                   m)                                                          \
        d_##m##_scopes                                                         \
    };                                                                         \
    struct dj_option_env* d_##m##_djin(void)

// 2.5.4
// D_OPTION_ENV_DJIN_DEFINE
//   macro: in the module's unit, after its header, with no semicolon after
// it: the djin named `djin_name`, an identifier, from the tables
// `setting_rows` and `scope_rows`, with D_CFG_OPTION_ENV_DJIN_TEXT bytes of
// text arena (D_OPTION_ENV_DJIN_DEFINE_TEXT). Its initialiser names its
// fields, as C99 does: a C unit's.
#define D_OPTION_ENV_DJIN_DEFINE(m,                                            \
                                 djin_name,                                    \
                                 setting_rows,                                 \
                                 scope_rows)                                   \
    D_OPTION_ENV_DJIN_DEFINE_TEXT(m,                                           \
                                  djin_name,                                   \
                                  setting_rows,                                \
                                  scope_rows,                                  \
                                  D_CFG_OPTION_ENV_DJIN_TEXT)

// 2.5.5
// D_OPTION_ENV_DJIN_DEFINE_TEXT
//   macro: D_OPTION_ENV_DJIN_DEFINE with `text_room` bytes of text arena:
// the rows and the scopes' names as constant tables, the storage sized by
// them, the djin declared by its initialiser, and d_<m>_djin.
#define D_OPTION_ENV_DJIN_DEFINE_TEXT(m,                                       \
                                      djin_name,                               \
                                      setting_rows,                            \
                                      scope_rows,                              \
                                      text_room)                               \
    D_STATIC_ASSERT(d_##m##_settings > 0,                                      \
                    "a djin made from a table has a setting at least");        \
    static const struct dj_option_env_var dj_internal_##m##_djin_rows[] =      \
    {                                                                          \
        setting_rows(D_INTERNAL_OPTION_ENV_DJIN_ROW,                           \
                     m)                                                        \
    };                                                                         \
    static const char* const dj_internal_##m##_djin_scopes[] =                 \
    {                                                                          \
        scope_rows(D_INTERNAL_OPTION_ENV_DJIN_NAME,                            \
                   m)                                                          \
        NULL                                                                   \
    };                                                                         \
    D_OPTION_ENV_DECLARE(dj_internal_##m##_djin_room,                          \
                         D_OPTION_ENV_DJIN_BINDINGS(d_##m##_settings,          \
                                                    d_##m##_scopes),           \
                         d_##m##_settings,                                     \
                         (text_room));                                         \
    static struct dj_internal_##m##_djin                                       \
    {                                                                          \
        struct dj_option_env               frame;                              \
        struct dj_internal_##m##_djin_room room;                               \
    } dj_internal_##m##_djin =                                                 \
    {                                                                          \
        .frame =                                                               \
        {                                                                      \
            .set =                                                             \
            {                                                                  \
                .options        = dj_internal_##m##_djin.room.option_block,    \
                .values         = (unsigned char*)                             \
                                      dj_internal_##m##_djin.room.value_block, \
                .count          = 0u,                                          \
                .capacity       = D_OPTION_ENV_DJIN_BINDINGS(                  \
                                      d_##m##_settings,                        \
                                      d_##m##_scopes),                         \
                .value_used     = 0u,                                          \
                .value_capacity = (uint32_t)sizeof(                            \
                                      dj_internal_##m##_djin.room.value_block) \
            },                                                                 \
            .vars          = dj_internal_##m##_djin.room.var_block,            \
            .scopes        = dj_internal_##m##_djin_scopes,                    \
            .name          = (djin_name),                                      \
            .text          = dj_internal_##m##_djin.room.text_block,           \
            .text_capacity = sizeof(dj_internal_##m##_djin.room.text_block),   \
            .var_count     = (uint32_t)d_##m##_settings,                       \
            .var_capacity  = (uint32_t)d_##m##_settings,                       \
            .scope_count   = (uint32_t)d_##m##_scopes                          \
        },                                                                     \
        .room =                                                                \
        {                                                                      \
            .var_block = { setting_rows(D_INTERNAL_OPTION_ENV_DJIN_VAR,        \
                                        m) }                                   \
        }                                                                      \
    };                                                                         \
    struct dj_option_env*                                                      \
    d_##m##_djin(void)                                                         \
    {                                                                          \
        return &dj_internal_##m##_djin.frame;                                  \
    }

// 2.5.6
// D_OPTION_ENV_DJIN_VAR
//   macro: a setting's id in its djin, by its `id`, at the djin's depth now:
// a djin the registry adds is one deeper than it was.
#define D_OPTION_ENV_DJIN_VAR(m,                                               \
                              id)                                              \
    D_OPTION_ENV_ID(d_##m##_djin()->depth,                                     \
                    d_##m##_setting_##id)

// 2.5.7
// D_OPTION_ENV_DJIN_SCOPE
//   macro: a scope's id in its djin, by its name, at the djin's depth now.
#define D_OPTION_ENV_DJIN_SCOPE(m,                                             \
                                scope)                                         \
    D_OPTION_ENV_ID(d_##m##_djin()->depth,                                     \
                    (uint32_t)d_##m##_scope_##scope + 1u)


//==============================================================================
// 3.  VARIABLES AT RUN TIME
//==============================================================================
//   every function takes a scope - D_OPTION_ENV_GLOBAL or a named one - and a
// variable's id, from d_option_env_find, a schema's first id plus a row's
// index, or d_option_env_var_id. The status vocabulary is the option core's:
// KEY_ABSENT for an id or scope the frame cannot see, VALUE_TYPE_MISMATCH for
// a value of another kind, INVALID_ARGUMENT for one the variable does not
// accept, POLICY_REJECTED for a value ruled but not built, CAPACITY and
// VALUE_CAPACITY for a frame out of bindings, BUFFER_TOO_SMALL for one out of
// arena.

// 3.1    Finding
//------------------------------------------------------------------------------
//   the variables a frame can see are its ancestors' and its own, counted
// from the root down: d_option_env_var_id gives the id of the k-th of them,
// and d_option_env_var_index the k of an id, so a machine can keep a table
// indexed by k whatever frames declared them.

/**
 * @brief How many variables a frame can see, its own and its parents'.
 *
 * @param[in] _env  the frame.
 * @return the count; 0 for a null frame.
 */
uint32_t
d_option_env_var_count(
    const struct dj_option_env* _env
);

/**
 * @brief The id of the k-th variable a frame can see, the root's first.
 *
 * @param[in] _env    the frame.
 * @param[in] _index  k.
 * @return the id; D_OPTION_ENV_NONE past the last.
 */
uint32_t
d_option_env_var_id(
    const struct dj_option_env* _env,
    uint32_t                    _index
);

/**
 * @brief The k of a variable's id: its place among those the frame can see.
 *
 * @param[in] _env  the frame.
 * @param[in] _var  the variable's id.
 * @return k; D_OPTION_ENV_NONE for an id the frame cannot see.
 */
uint32_t
d_option_env_var_index(
    const struct dj_option_env* _env,
    uint32_t                    _var
);

/**
 * @brief A variable's declaration, by id.
 *
 * @param[in] _env  the frame.
 * @param[in] _var  the variable's id.
 * @return the row; null for an id the frame cannot see.
 */
const struct dj_option_env_var*
d_option_env_var_at(
    const struct dj_option_env* _env,
    uint32_t                    _var
);

/**
 * @brief The frame that declared a variable, by id.
 *
 * @param[in] _env  the frame.
 * @param[in] _var  the variable's id.
 * @return the frame; null for an id the frame cannot see.
 */
const struct dj_option_env*
d_option_env_var_frame(
    const struct dj_option_env* _env,
    uint32_t                    _var
);

/**
 * @brief A scope's name, by id.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope's id.
 * @return the name; null for the global scope or one the frame cannot see.
 */
const char*
d_option_env_scope_name(
    const struct dj_option_env* _env,
    uint32_t                    _scope
);

/**
 * @brief A variable's id from its name or alias, innermost frame first.
 *
 * @param[in] _env   any frame.
 * @param[in] _name  the name; need not end in a NUL.
 * @param[in] _size  its length.
 * @return the id, or KEY_ABSENT.
 */
struct dj_option_result
d_option_env_find(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
);

/**
 * @brief A scope's id from its name, innermost frame first.
 *
 * @param[in] _env   any frame.
 * @param[in] _name  the name; need not end in a NUL.
 * @param[in] _size  its length.
 * @return the scope's id, or KEY_ABSENT.
 */
struct dj_option_result
d_option_env_find_scope(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
);

/**
 * @brief A variable and its scope from a name that may carry one,
 *        "cpp_features.key_width".
 *
 * @param[in]  _env    any frame.
 * @param[in]  _name   the name; need not end in a NUL.
 * @param[in]  _size   its length.
 * @param[out] _scope  the scope: D_OPTION_ENV_GLOBAL when it has none.
 * @return the variable's id, or KEY_ABSENT for an unknown name or scope.
 */
struct dj_option_result
d_option_env_resolve(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size,
    uint32_t*                   _scope
);

/**
 * @brief Did you mean: the visible name nearest a name nothing has - a
 *        variable's, an alias, or, for a name's scope part, a scope's.
 *
 * @note Nearest by edit distance, a swap of two neighbours counting one; at
 *       most 1 for a name of three characters or fewer, and 2 for a longer
 *       one, so a suggestion is a likely typo, never a guess.
 *
 * @param[in] _env   any frame.
 * @param[in] _name  the name, as written; need not end in a NUL.
 * @param[in] _size  its length.
 * @return the name to suggest, borrowed from its declaration; or null.
 */
const char*
d_option_env_suggest(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
);

/**
 * @brief The edit distance d_option_env_suggest measures by: ASCII case
 *        ignored, a swap of two neighbours counting one.
 *
 * @param[in] _name  a name, NUL-terminated.
 * @param[in] _text  the text compared with it.
 * @param[in] _size  the text's length in bytes.
 * @return the distance; 9 when either is over 63 characters.
 */
uint32_t
d_option_env_distance(
    const char* _name,
    const char* _text,
    size_t      _size
);

// 3.2    Reading
//------------------------------------------------------------------------------
/**
 * @brief The value in force for a variable in a scope, and where it came
 *        from: the binding of the highest standing; among equals, the
 *        innermost frame's, and in it the scoped one before the global; with
 *        none, the default.
 *
 * @param[in]  _env    the frame.
 * @param[in]  _scope  the scope.
 * @param[in]  _var    the variable.
 * @param[out] _value  the value.
 * @return the variable's id, or KEY_ABSENT.
 */
struct dj_option_result
d_option_env_get(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_value* _value
);

/**
 * @brief The value in force as a bool: a BOOL's.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return the value; false for a variable that does not exist.
 */
bool
d_option_env_bool(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief The value in force as an integer: an INT's, a CHOICE's or FLAGS's.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return the value; 0 for a variable that does not exist.
 */
int64_t
d_option_env_int(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief The value in force as a real: a REAL's.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return the value; 0 for a variable that does not exist.
 */
double
d_option_env_real(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief The value in force as text: a TEXT's, a CHOICE's name, or an INT's
 *        name where its value has one.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return the text, borrowed until a binding changes; null for a variable that
 *         does not exist or a value with no text.
 */
const char*
d_option_env_text(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief Where the value in force came from.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return the source, enum dj_option_env_source; DEFAULT for one unbound; -1
 *         for a variable that does not exist.
 */
int32_t
d_option_env_source(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief Whether this frame - not a parent - binds the variable in the scope,
 *        from any source.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in] _var    the variable's id.
 * @return true when it does.
 */
bool
d_option_env_is_bound(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
);

/**
 * @brief Whether any frame of the chain binds anything in the scope.
 *
 * @note When none does, every variable reads in the scope as it does globally.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope.
 * @return true when one does.
 */
bool
d_option_env_scope_is_bound(
    const struct dj_option_env* _env,
    uint32_t                    _scope
);

/**
 * @brief Every binding of the chain that bears on a variable in a scope, the
 *        one in force first and the rest in the order they would take over,
 *        then the default.
 *
 * @note The default's layer is always last and always counted, so a variable
 *       nothing binds has one layer, the one in force. The list keeps the
 *       top 64; past them, the rest are counted.
 *
 * @param[in]  _env       the frame.
 * @param[in]  _scope     the scope.
 * @param[in]  _var       the variable.
 * @param[out] _layers    where; may be null when _capacity is 0.
 * @param[in]  _capacity  its room.
 * @return how many there are, the default's included, whether or not they
 *         fitted; (size_t)-1 for a variable or scope the frame cannot see.
 */
size_t
d_option_env_layers(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_layer* _layers,
    size_t                      _capacity
);

// 3.3    Binding by value
//------------------------------------------------------------------------------
//   each binds in this frame, replacing the frame's own binding from the same
// source if it had one; the plain setters bind from the program. Text set by
// value is borrowed: it must outlive the binding.

/**
 * @brief Binds a BOOL from the program.
 *
 * @note Each setter binds in this frame, replacing the frame's own binding
 *       from the same source.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var    the variable's id.
 * @param[in]     _value  the value.
 * @return the variable's id; INVALID_ARGUMENT for a variable or scope that
 *         does not exist or a value its row refuses; VALUE_TYPE_MISMATCH for
 *         another kind's value; CAPACITY when the frame is full.
 */
struct dj_option_result
d_option_env_set_bool(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    bool                  _value
);

/**
 * @brief Binds an INT, a CHOICE or FLAGS from the program, by number.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var    the variable's id.
 * @param[in]     _value  the value.
 * @return the variable's id; INVALID_ARGUMENT for a variable or scope that
 *         does not exist or a value its row refuses; VALUE_TYPE_MISMATCH for
 *         another kind's value; CAPACITY when the frame is full.
 */
struct dj_option_result
d_option_env_set_int(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int64_t               _value
);

/**
 * @brief Binds a REAL from the program.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var    the variable's id.
 * @param[in]     _value  the value.
 * @return the variable's id; INVALID_ARGUMENT for a variable or scope that
 *         does not exist or a value its row refuses; VALUE_TYPE_MISMATCH for
 *         another kind's value; CAPACITY when the frame is full.
 */
struct dj_option_result
d_option_env_set_real(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    double                _value
);

/**
 * @brief Binds a TEXT from the program.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var    the variable's id.
 * @param[in]     _value  the text, borrowed: it must outlive the binding.
 * @return the variable's id; INVALID_ARGUMENT for a variable or scope that
 *         does not exist or a value its row refuses; VALUE_TYPE_MISMATCH for
 *         another kind's value; CAPACITY when the frame is full.
 */
struct dj_option_result
d_option_env_set_text(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value
);

/**
 * @brief Binds a value of any kind from any source.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source, PROGRAM to OVERRIDE.
 * @param[in]     _value   its kind and the member that kind reads; INT
 *                         carries CHOICE and FLAGS; TEXT is borrowed.
 * @return the variable's id; INVALID_ARGUMENT for DEFAULT or a source that is
 *         none; or as the setters.
 */
struct dj_option_result
d_option_env_set_value(
    struct dj_option_env*             _env,
    uint32_t                          _scope,
    uint32_t                          _var,
    int32_t                           _source,
    const struct dj_option_env_value* _value
);

/**
 * @brief Binds a TEXT variable to a copy of some text, kept in the frame's
 *        arena.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope.
 * @param[in]     _var    the variable.
 * @param[in]     _value  the text; need not end in a NUL.
 * @param[in]     _size   its length.
 * @return D_OPTION_STATUS_OK, or BUFFER_TOO_SMALL when even a compacted
 *         arena cannot hold it, or INVALID_ARGUMENT for a text that holds a
 *         NUL, which would be read back cut short, or as
 *         d_option_env_set_text.
 * @post A compaction may move every copy the frame holds; it bumps the
 *       generation, so a machine holding pointers to them knows.
 */
struct dj_option_result
d_option_env_set_text_copy(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value,
    size_t                _size
);

/**
 * @brief Removes this frame's bindings of a variable in a scope, from every
 *        source: it then reads what the next binding out, or the default,
 *        says.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _scope  the scope.
 * @param[in]     _var    the variable.
 * @return the variable's id, bound or not; KEY_ABSENT for a variable or scope
 *         the frame cannot see.
 */
struct dj_option_result
d_option_env_unset(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var
);

/**
 * @brief Removes this frame's binding of a variable in a scope from one
 *        source: the next binding by standing, or the default, then holds.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source.
 * @return as d_option_env_unset.
 */
struct dj_option_result
d_option_env_unset_from(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source
);

// 3.4    Binding by text
//------------------------------------------------------------------------------
//   the plain forms bind from the program; the _from forms name their source.
// d_option_env_import binds from the environment.

// 3.4.1
// dj_option_env_reason
//   enum: which rule refused a value, finer than its status: an unbuilt
// value and a refused source share POLICY_REJECTED, and a range, a choice
// and unreadable text share INVALID_ARGUMENT. Reports and checks carry one,
// so every caller words a refusal right (option_env's decision 70). FRAME
// is a registry's: a dotted name whose first part names no djin, and which
// nothing in the root takes (option_env's decision 84); NAME is then a
// known frame's unknown name, so a caller testing for an unknown name tests
// both.
enum dj_option_env_reason
{
    D_OPTION_ENV_REASON_NONE     = 0,  // nothing was refused
    D_OPTION_ENV_REASON_NAME     = 1,  // no variable or scope by that name
    D_OPTION_ENV_REASON_KIND     = 2,  // a value of another kind
    D_OPTION_ENV_REASON_SOURCE   = 3,  // a source the row refuses
    D_OPTION_ENV_REASON_UNBUILT  = 4,  // a value ruled, but not built
    D_OPTION_ENV_REASON_RANGE    = 5,  // an int outside its range
    D_OPTION_ENV_REASON_CHOICE   = 6,  // none of a choice's or flags' names
    D_OPTION_ENV_REASON_TEXT     = 7,  // text the kind does not read
    D_OPTION_ENV_REASON_ROOM     = 8,  // no room in the frame
    D_OPTION_ENV_REASON_ARGUMENT = 9,  // a null pointer, or no such source
    D_OPTION_ENV_REASON_FRAME    = 10  // no djin by a dotted name's first part
};

/**
 * @brief Which rule refused a value that binding from text answered with a
 *        status: what d_option_env_assign_from's caller asks to word it.
 *
 * @param[in] _env     the frame.
 * @param[in] _scope   the scope; anything when the name was not found.
 * @param[in] _var     the variable; anything when the name was not found.
 * @param[in] _source  the source it was bound from.
 * @param[in] _value   the text; need not end in a NUL; may be null.
 * @param[in] _size    its length.
 * @param[in] _status  the status binding answered.
 * @return D_OPTION_ENV_REASON_*; NONE for D_OPTION_STATUS_OK.
 */
int32_t
d_option_env_reason_of(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source,
    const char*                 _value,
    size_t                      _size,
    int32_t                     _status
);

/**
 * @brief A reason's stock words: "out of range", "not taken from this
 *        source". A caller with more to say - the range itself, the
 *        source's name - words its own.
 * @param[in] _reason  D_OPTION_ENV_REASON_*.
 * @return the words; "?" for no such reason; never null.
 */
const char*
d_option_env_reason_name(
    int32_t _reason
);

/**
 * @brief Whether a variable refuses a source: its row's refused bits, read
 *        as binding reads them, so help can say a source is not taken
 *        before anything is bound.
 * @param[in] _env     the frame.
 * @param[in] _scope   the scope.
 * @param[in] _var     the variable.
 * @param[in] _source  the source.
 * @return 1 refused, 0 taken, -1 for no such variable, scope or source.
 */
int
d_option_env_refuses(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source
);

// 3.4.2
// dj_option_env_report
//   struct: one value an import could not bind, and where it was to go: what
// a report is told (option_env's decision 71). `size` is the struct's size
// as the import was built, so members added later are read only when it
// covers them. Every pointer is valid only during the call.
struct dj_option_env_report
{
    uint32_t                    size;      // sizeof, as built
    int32_t                     source;    // D_OPTION_ENV_SOURCE_*
    const char*                 variable;  // as read: the name or its alias
    const char*                 value;     // as read
    const char*                 setting;   // its full name, "cli.depth"
    const struct dj_option_env* frame;     // where it was to be bound
    uint32_t                    scope;     // D_OPTION_ENV_GLOBAL for import
    uint32_t                    var;       // its id, seen from frame
    struct dj_option_result     result;    // the status binding answered
    int32_t                     reason;    // D_OPTION_ENV_REASON_*
};

// 3.4.3
// fn_option_env_report
//   type: told of each value an import could not bind; it reads on after.
typedef void (*fn_option_env_report)(
                 void*                              _context,
                 const struct dj_option_env_report* _report);

/**
 * @brief The stock report: one line through djinterp's stream for each
 *        value refused, the variable as read, its text and why, worded from
 *        the row: "DJINTERP_X=maybe: not a bool". Control bytes in the text
 *        are written as \\xNN, so a value cannot steer a terminal.
 *
 * @note What d_option_env_import uses with D_CFG_OPTION_ENV_IMPORT_REPORT 1.
 *       It is option_env_report.c, which a program that reports links with
 *       the stream's console unit (option_env's decision 86). A program
 *       with a FILE* wraps it with d_ostream_init_file.
 *
 * @param[in] _context  a struct dj_ostream*; null for standard error,
 *                      through the stream's console.
 * @param[in] _report   the refusal.
 */
void
d_option_env_report_write(
    void*                              _context,
    const struct dj_option_env_report* _report
);

/**
 * @brief Binds a variable from text, read as its kind reads it.
 *
 * @note The name may carry a scope, "cpp_features.key_width". TEXT is copied
 *       as it is, but refused where it holds a NUL, which would cut it
 *       short; FLAGS starting with '+' or '-' edits the value in force.
 *
 * @param[in,out] _env         the frame.
 * @param[in]     _name        the name; need not end in a NUL.
 * @param[in]     _name_size   its length.
 * @param[in]     _value       the text; need not end in a NUL.
 * @param[in]     _value_size  its length.
 * @param[in]     _source      the source.
 * @return the variable's id; KEY_ABSENT for an unknown name or scope (ask
 *         d_option_env_suggest), INVALID_ARGUMENT for text the kind does not
 *         read or a value it does not accept, POLICY_REJECTED for one ruled
 *         but not built, or as d_option_env_set_text_copy.
 */
struct dj_option_result
d_option_env_assign_from(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size,
    int32_t               _source
);

/**
 * @brief d_option_env_assign_from, from the program.
 *
 * @param[in,out] _env         the frame.
 * @param[in]     _name        the variable's name, scoped or not.
 * @param[in]     _name_size   its length in bytes.
 * @param[in]     _value       the value's text.
 * @param[in]     _value_size  its length in bytes.
 * @return as d_option_env_assign_from.
 */
struct dj_option_result
d_option_env_assign(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size
);

/**
 * @brief Carries out one statement: "name=value", "name" (a bool, true),
 *        "-name" (this source's binding removed), with an optional scope in
 *        the name.
 *
 * @note Space around the name and the value is ignored. A value in double
 *       quotes is read with C's escapes - a backslash before a quote, an
 *       apostrophe, a backslash, n, r, t, or x and two hexadecimal digits -
 *       and may hold anything but a NUL; otherwise it runs to the end.
 *
 * @param[in,out] _env        the frame.
 * @param[in]     _statement  the statement, NUL-terminated.
 * @param[in]     _source     the source.
 * @return as d_option_env_assign_from; INVALID_ARGUMENT for a malformed
 *         statement.
 */
struct dj_option_result
d_option_env_put_from(
    struct dj_option_env* _env,
    const char*           _statement,
    int32_t               _source
);

/**
 * @brief d_option_env_put_from, from the program.
 *
 * @param[in,out] _env        the frame.
 * @param[in]     _statement  the statement.
 * @return as d_option_env_put_from.
 */
struct dj_option_result
d_option_env_put(
    struct dj_option_env* _env,
    const char*           _statement
);

/**
 * @brief Carries out one statement given as a counted text, which need not
 *        end in a NUL.
 *
 * @param[in,out] _env        the frame.
 * @param[in]     _statement  the statement.
 * @param[in]     _size       its length.
 * @param[in]     _source     the source.
 * @return as d_option_env_put_from.
 */
struct dj_option_result
d_option_env_put_n_from(
    struct dj_option_env* _env,
    const char*           _statement,
    size_t                _size,
    int32_t               _source
);

/**
 * @brief Where a script's statement ends: at ';', a line break or '#' outside
 *        double quotes, or at the script's NUL.
 *
 * @note How d_option_env_load splits a script, for a caller that routes
 *       statements to several frames.
 *
 * @param[in] _script  the script.
 * @param[in] _at      where the statement starts.
 * @return the offset of its end.
 */
size_t
d_option_env_statement_end(
    const char* _script,
    size_t      _at
);

/**
 * @brief Carries out a script: statements as d_option_env_put reads them,
 *        separated by ';' or line breaks, with '#' starting a comment that
 *        runs to the end of its line.
 *
 * @note An unquoted value ends at ';', a line break or '#'. The script stops
 *       at its first failure; the statements before it stay done.
 *
 * @param[in,out] _env           the frame.
 * @param[in]     _script        the script, NUL-terminated.
 * @param[in]     _source        the source: FILE for a file's text.
 * @param[out]    _error_offset  where the failing statement starts; may be
 *                               null.
 * @return the number of statements done; or the first failure.
 */
struct dj_option_result
d_option_env_load_from(
    struct dj_option_env* _env,
    const char*           _script,
    int32_t               _source,
    size_t*               _error_offset
);

/**
 * @brief d_option_env_load_from, from the program.
 *
 * @param[in,out] _env           the frame.
 * @param[in]     _script        the script.
 * @param[out]    _error_offset  where the first failure starts; may be null.
 * @return as d_option_env_load_from.
 */
struct dj_option_result
d_option_env_load(
    struct dj_option_env* _env,
    const char*           _script,
    size_t*               _error_offset
);

/**
 * @brief Binds variables from the process's environment: each variable the
 *        frame can see whose name, upper-cased after a prefix, is set there
 *        - "DJINTERP_ENV_PRINTER_KEY_WIDTH" for "key_width" - is assigned
 *        its text, globally, from the environment; an alias is tried when the
 *        name is not set.
 *
 * @note Reads each name through the frame's reader (d_option_env_set_getenv),
 *       the environment by default (d_option_env_getenv_c), which is not
 *       safe against a thread calling setenv. With
 *       D_CFG_OPTION_ENV_SCOPED_IMPORT 1 a scope's settings are read too,
 *       "DJINTERP_DESC_SHELF_RING" for "shelf.ring", and bound in that
 *       scope. A value a variable does not accept, or one longer than
 *       D_CFG_OPTION_ENV_VALUE_MAX, is skipped; the rest are still read.
 *       Each refusal goes nowhere, or to d_option_env_report_write with
 *       D_CFG_OPTION_ENV_IMPORT_REPORT 1; import_each takes a report.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _prefix  the prefix; null or empty for none.
 * @return the number bound; or the first failure.
 */
struct dj_option_result
d_option_env_import(
    struct dj_option_env* _env,
    const char*           _prefix
);

/**
 * @brief d_option_env_import, telling a report of every variable it could
 *        not bind, as it reads on.
 *
 * @param[in,out] _env      the frame.
 * @param[in]     _prefix   the prefix; null or empty for none.
 * @param[in]     _report   told of each failure; may be null.
 * @param[in]     _context  passed to it.
 * @return as d_option_env_import.
 */
struct dj_option_result
d_option_env_import_each(
    struct dj_option_env* _env,
    const char*           _prefix,
    fn_option_env_report  _report,
    void*                 _context
);

#if D_CFG_OPTION_ENV_GETENV_C
/**
 * @brief The stock reader: the runtime's d_getenv_copy (dstdlib.h), getenv_s
 *        under the Microsoft runtime and getenv elsewhere, the value copied
 *        out, so nothing a later setenv does reaches a value being bound.
 *
 * @note A name no variable can have (null, empty, or holding an '=') is
 *       unset. A room too small, or a variable unset, is left as it was.
 * @note Built with D_CFG_OPTION_ENV_GETENV_C 1, the default; a build with 0
 *       has no stock reader and names its own in D_CFG_OPTION_ENV_GETENV.
 *
 * @param[in]  _context  unused.
 * @param[in]  _name     the variable's name.
 * @param[out] _value    where its value and a NUL go.
 * @param[in]  _size     its size.
 * @param[out] _length   the value's length, or the length it needs; 0 when
 *                       unset.
 * @return as fn_option_env_getenv: 1, 0 or -1.
 */
int32_t
d_option_env_getenv_c(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
);
#endif  // D_CFG_OPTION_ENV_GETENV_C

/**
 * @brief Gives a frame the reader its imports ask, and every frame beneath
 *        it that has none of its own; null gives the frame back to its
 *        parent's, or the build's.
 *
 * @param[in,out] _env      the frame.
 * @param[in]     _reader   the reader; may be null.
 * @param[in]     _context  passed to it.
 * @return 0; or INVALID_ARGUMENT for a null frame.
 */
struct dj_option_result
d_option_env_set_getenv(
    struct dj_option_env* _env,
    fn_option_env_getenv  _reader,
    void*                 _context
);

// 3.5    Writing as text
//------------------------------------------------------------------------------
/**
 * @brief Writes the value in force as text d_option_env_assign reads back:
 *        "true", "-12", "0.5", the text, a choice's name, flags' names joined
 *        by '|', and an int's name for a value that has one ("unbounded").
 *
 * @note Writes as much as fits, always NUL-terminated when _capacity is not
 *       0, as snprintf does.
 *
 * @param[in]  _env       the frame.
 * @param[in]  _scope     the scope.
 * @param[in]  _var       the variable.
 * @param[out] _buffer    where; may be null when _capacity is 0.
 * @param[in]  _capacity  its size.
 * @return the length of the whole text, without its NUL, or (size_t)-1 for a
 *         variable that does not exist.
 */
size_t
d_option_env_format(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
);

/**
 * @brief Writes the value in force as d_option_env_format does, but a TEXT
 *        value in double quotes, with d_option_env_load's escapes, where it
 *        must be: empty, with space at either end, or holding ';', '#', a
 *        line break, a quote, a backslash or another control character. A
 *        statement of the name, '=' and this text loads back the same value,
 *        for every kind: what a settings file, or a "get" a user pastes into
 *        one, is written with.
 *
 * @note A null TEXT writes nothing, as d_option_env_format does: no
 *       statement sets a TEXT to null, and "-name" unbinds instead.
 *
 * @param[in]  _env       the frame.
 * @param[in]  _scope     the scope.
 * @param[in]  _var       the variable.
 * @param[out] _buffer    where; may be null when _capacity is 0.
 * @param[in]  _capacity  its size.
 * @return as d_option_env_format.
 */
size_t
d_option_env_format_quoted(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
);

// 3.5.1
// dj_option_env_checked
//   struct: what a check resolved, besides its result: where the value would
// be bound, so a writer of settings can name the setting canonically and
// replace a line however it was spelled, and why it was refused. `size` is
// the struct's size as the caller was built. The frame is the one the name
// addressed, found or not, so a caller can say where it was looked for
// (option_env's decision 84).
struct dj_option_env_checked
{
    uint32_t                    size;    // sizeof, as the caller built it
    int32_t                     reason;  // D_OPTION_ENV_REASON_*
    const struct dj_option_env* frame;   // the frame the name addressed;
                                         // null for a bad argument
    uint32_t                    scope;   // the scope it resolved
    uint32_t                    var;     // the variable, seen from frame;
                                         // D_OPTION_ENV_NONE when none
};

/**
 * @brief Checks a value as binding it from text, from a source, would, and
 *        writes it as d_option_env_format_quoted would once bound; binds
 *        nothing, so the frame is as it was. What a program that writes a
 *        setting somewhere else - a settings file - checks it with first.
 *
 * @note The name is resolved, the text read as the kind reads it, and the
 *       value admitted by the same rules binding applies: the range, the
 *       choices, names not built, and the sources the row refuses. Binding
 *       a value that passes can still fail for room in the frame.
 *
 * @param[in]  _env         the frame.
 * @param[in]  _name        the name, with a scope if any; need not end in a
 *                          NUL.
 * @param[in]  _name_size   its length.
 * @param[in]  _value       the text; need not end in a NUL.
 * @param[in]  _value_size  its length.
 * @param[in]  _source      the source it would be bound from.
 * @param[out] _buffer      the value as text; may be null when _capacity is
 *                          0. Empty when the check fails.
 * @param[in]  _capacity    its size.
 * @param[out] _result      the variable's id, or why not, as
 *                          d_option_env_assign_from would answer; may be
 *                          null.
 * @param[out] _checked     where it resolved, and why refused; may be null;
 *                          its size set by the caller.
 * @return the text's length, as snprintf counts it; (size_t)-1 when the
 *         check failed.
 */
size_t
d_option_env_check_from(
    const struct dj_option_env*   _env,
    const char*                   _name,
    size_t                        _name_size,
    const char*                   _value,
    size_t                        _value_size,
    int32_t                       _source,
    char*                         _buffer,
    size_t                        _capacity,
    struct dj_option_result*      _result,
    struct dj_option_env_checked* _checked
);

// 3.6    Reading on a hot path
//------------------------------------------------------------------------------
//   the knob-and-option pattern's last part. a module that reads a variable
// on every call keeps a cache beside it, and d_option_env_cached reads the
// frame again only when its generation moved: one call and a walk of the
// chain's counters, then the cached value.

// 3.6.1
// dj_option_env_cache
//   struct: one variable's value, and the generation it was read at.
struct dj_option_env_cache
{
    struct dj_option_env_value value;       // the value read
    uint32_t                   generation;  // the chain's, when read
    int32_t                    filled;      // 0 until the first read
};

// 3.6.2
// D_OPTION_ENV_CACHE_INIT
//   macro: an empty cache, to be filled by the first read.
#define D_OPTION_ENV_CACHE_INIT                                                \
    { { NULL, 0, 0.0, 0, 0, 0, 0u }, 0u, 0 }

/**
 * @brief The value in force, read again only when the chain's generation
 *        moved since the cache was filled.
 *
 * @param[in]     _env    the frame.
 * @param[in]     _scope  the scope.
 * @param[in]     _var    the variable.
 * @param[in,out] _cache  the cache; one per (frame, scope, variable).
 * @return the cached value; a variable that does not exist reads as kind 0.
 */
const struct dj_option_env_value*
d_option_env_cached(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_cache* _cache
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_OPTION_ENV_H
