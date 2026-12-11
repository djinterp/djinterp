/*******************************************************************************
* djinterp [log]                                                           log.h
*
*   The log: a record is an event, a message code and desc facts, written by
* a writer (docs/djinterp/c/log/log_design.html).
*     D_LOG(net, connect_timeout, D_LOG_FACT_TEXT("host", host),
*                                 D_LOG_FACT_INT("timeout_ms", ms));
* writes, in text,
*     2026-11-13T15:04:05.123Z warning net.connect_timeout: connecting to
*     db1 took over 500 ms host=db1 timeout_ms=500
* and the same record as JSON lines or otlp/JSON, with OpenTelemetry's names.
*
*   A code says what happened. Each module keeps a table of its codes beside
* it - a number, a name, a class, a grade, a template and the facts the
* template names - written once as a macro of rows (section 2.4); the codes'
* constants and their table come from it. The class says what kind of fault
* it is, from one vocabulary across modules; the grade what the event did,
* which sets the record's level (D_CFG_LOG_GRADE_LEVEL, log.grade_<grade>).
* Text may be reworded; a code's meaning may not.
*
*   A fact keeps its key, and otlp may name it as opentelemetry does. A module
* may give its facts OpenTelemetry's names in a second macro of rows beside
* its codes, sqlstate as db.response.status_code (D_LOG_CODES_DEFINE_NAMED).
* Text and JSON lines write the keys; the otlp writer writes the names, and
* any other key under its module, db.vendor.message (the log's decision 92,
* log.otlp_names).
*
*   The level check comes first, and costs a cached read. A record below the
* threshold - log.<module>.level, else log.level, else D_CFG_LOG_LEVEL -
* builds nothing; one below D_CFG_LOG_LEVEL_MIN is not even compiled. Facts
* are collected on the caller's stack through desc's collecting machine, up
* to log.facts_max and log.depth_max; past them, counted. The body is the
* code's template written from the facts. Nothing allocates.
*
*   A writer is a machine: begin, record, end, flush, which a program may
* replace (d_log_set_writer). Text, JSON lines and otlp/JSON are built in.
* The destination is a stream: standard error, a file, or none
* (log.destination), or a program's own (d_log_set_stream). With
* D_CFG_LOG_THREADSAFE a lock keeps records whole; call d_log_init before
* the program starts its threads.
*
*   On the option core's 64-bit floor, as option_env.h is.
*
* HOW TO USE
* ----------
*   Include log.h for the log. A module writes its codes as a table of rows
* (section 2.4), declares them in its header with D_LOG_CODES_DECLARE, defines
* them in one source with D_LOG_CODES_DEFINE, and registers the table with
* d_log_module_add. A record is D_LOG(module, code, facts...), or d_log_open,
* its facts through d_log_sink, and d_log_close. A program registers the log's
* djin (d_log_register) and calls d_log_init before it starts its threads.
*
* OPTIONS
* -------
*   The log's djin, "log", holds its settings (section 5.2): log.level and
* log.<module>.level, log.levels, log.format, log.destination, log.code_style,
* log.facts_max, log.depth_max, log.nesting, the grades' levels, log.time,
* log.service, log.real_digits, log.otlp_names, log.json_utf8 and the writers'
* switches. Each has a knob, an environment variable and a command-line option.
* Each module whose codes are registered is a scope of it, so log.net.level sets
* net's alone.
*
* CONFIGURATION
* -------------
*   The D_CFG_LOG_* knobs of cfg_log.h, each described where it is defined: what
* a build has (D_CFG_LOG_ENABLED, D_CFG_LOG_LEVELS, D_CFG_LOG_CODES,
* D_CFG_LOG_FORMATS, D_CFG_LOG_OPTIONS, D_CFG_LOG_THREADSAFE), each option's
* default, and the room a record takes.
*
*
* path:      /inc/djinterp/c/log/log.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LEVELS
    ------
    1.  The levels
    2.  Finding and adding levels
2.  CODES
    -----
    1.  Classes
    2.  Grades
    3.  Codes and modules
    4.  Code tables
    5.  Finding codes
3.  RECORDS
    -------
    1.  Facts
    2.  The record
    3.  Writing a record
    4.  A record in one statement
4.  WRITERS
    -------
    1.  Formats and their choices
    2.  Settings
    3.  Entries
    4.  Writers
    5.  The built-in writers
5.  THE LOG
    -------
    1.  Setting up
    2.  The djin
    3.  Destinations, writers and the clock
*/

#ifndef DJINTERP_C_LOG_H
#define DJINTERP_C_LOG_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../djinterp.h"                    // framework root
#include "../desc/desc_machines.h"          // facts, collecting
#include "../option/option_env_registry.h"  // the djin
#include "../text/ostream_template.h"       // values
#include "../util/ostream/ostream.h"        // struct dj_ostream
#include "../../config/c/log/cfg_log.h"     // D_CFG_LOG_*
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64, uint64_t

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LEVELS
//==============================================================================

// 1.1    The levels
//------------------------------------------------------------------------------
//   the seven levels built in, by severity on OpenTelemetry's scale of 1 to
// 24, so a threshold is one comparison.

// D_LOG_TRACE
//   constant: severity 1: the finest: each step a program takes.
#define D_LOG_TRACE  1u

// D_LOG_DEBUG
//   constant: severity 5: what a developer reads.
#define D_LOG_DEBUG  5u

// D_LOG_INFO
//   constant: severity 9: what an operator reads: the threshold by default.
#define D_LOG_INFO  9u

// D_LOG_NOTICE
//   constant: severity 10: something normal but worth noting.
#define D_LOG_NOTICE  10u

// D_LOG_WARNING
//   constant: severity 13: something that may need a look.
#define D_LOG_WARNING  13u

// D_LOG_ERROR
//   constant: severity 17: something failed.
#define D_LOG_ERROR  17u

// D_LOG_FATAL
//   constant: severity 21: the program cannot go on.
#define D_LOG_FATAL  21u

// dj_log_level
//   struct: a level: its name and its severity.
struct dj_log_level
{
    const char* name;
    uint32_t    severity;
};

// 1.2    Finding and adding levels
//------------------------------------------------------------------------------
/**
 * @brief A level's severity by its name, ignoring case, or a severity
 *        written as a number.
 *
 * @param[in] _name  the name; need not end in a NUL.
 * @param[in] _size  its length.
 * @return the severity, 1 to 24; 0 for a name that is none.
 */
uint32_t
d_log_level_find(
    const char* _name,
    size_t      _size
);

/**
 * @brief The name a record of a severity is written with: the level at it,
 *        or the nearest below it.
 *
 * @param[in] _severity  the severity.
 * @return the name; "unset" below every level.
 */
const char*
d_log_level_name(
    uint32_t _severity
);

/**
 * @brief Adds a level while the program runs, with D_CFG_LOG_LEVELS 3. The
 *        name is borrowed and must outlive the log.
 *
 * @param[in] _name      the name: an identifier.
 * @param[in] _severity  1 to 24.
 * @return 0 when added, or when it is already, the same; -1 for a bad name
 *         or severity, a name already at another severity, no room
 *         (D_CFG_LOG_LEVELS_MAX), or a build without the registry.
 */
int
d_log_level_add(
    const char* _name,
    uint32_t    _severity
);


//==============================================================================
// 2.  CODES
//==============================================================================

// 2.1    Classes
//------------------------------------------------------------------------------
// D_LOG_CLASSES
//   macro: the vocabulary of classes, a row X(ID, "dotted.name") each, in
// order; dj_log_class and the classes' names are made from it.
#define D_LOG_CLASSES(X)                                                       \
    X(NONE,                 "none")                                            \
    X(ACCESS_DENIED,        "access.denied")                                   \
    X(ACCESS_UNAUTHENTICATED, "access.unauthenticated")                        \
    X(ARGUMENT_NULL,        "argument.null")                                   \
    X(ARGUMENT_INVALID,     "argument.invalid")                                \
    X(ARGUMENT_UNMET,       "argument.unmet")                                  \
    X(GENERIC_CALLEE,       "generic.callee")                                  \
    X(HANDLE_RELEASED,      "handle.released")                                 \
    X(HANDLE_STALE,         "handle.stale")                                    \
    X(INTEGRITY_INVARIANT,  "integrity.invariant")                             \
    X(LIFECYCLE_UNINITIALIZED, "lifecycle.uninitialized")                      \
    X(LIFECYCLE_CLOSED,     "lifecycle.closed")                                \
    X(LIFECYCLE_FROZEN,     "lifecycle.frozen")                                \
    X(LOOKUP_NOT_FOUND,     "lookup.not_found")                                \
    X(POSITION_FROM_END,    "position.from_end")                               \
    X(POSITION_INDEX,       "position.index")                                  \
    X(POSITION_MISALIGNED,  "position.misaligned")                             \
    X(POSITION_OFFSET,      "position.offset")                                 \
    X(POSITION_RANGE,       "position.range")                                  \
    X(QUANTITY_ARITY,       "quantity.arity")                                  \
    X(QUANTITY_COUNT,       "quantity.count")                                  \
    X(QUANTITY_DEPTH,       "quantity.depth")                                  \
    X(QUANTITY_SIZE,        "quantity.size")                                   \
    X(RESOURCE_BUDGET,      "resource.budget")                                 \
    X(RESOURCE_IN_USE,      "resource.in_use")                                 \
    X(RESOURCE_MEMORY,      "resource.memory")                                 \
    X(SPAN_EMPTY,           "span.empty")                                      \
    X(SPAN_INVERTED,        "span.inverted")                                   \
    X(SPAN_OVERLAPPING,     "span.overlapping")                                \
    X(SYNC_BUSY,            "sync.busy")                                       \
    X(SYNC_WOULD_BLOCK,     "sync.would_block")                                \
    X(SYNC_DEADLOCK,        "sync.deadlock")                                   \
    X(TYPE_MISMATCH,        "type.mismatch")                                   \
    X(VALUE_NON_FINITE,     "value.non_finite")                                \
    X(VALUE_PRECISION,      "value.precision")                                 \
    X(VALUE_RANGE,          "value.range")                                     \
    X(SYNTAX_UNEXPECTED,    "syntax.unexpected")                               \
    X(SYNTAX_MISSING,       "syntax.missing")                                  \
    X(SYNTAX_UNBALANCED,    "syntax.unbalanced")                               \
    X(SYNTAX_AMBIGUOUS,     "syntax.ambiguous")                                \
    X(SYNTAX_ARITY,         "syntax.arity")                                    \
    X(CONSTRAINT_VIOLATED,  "constraint.violated")                             \
    X(OPERATION_UNSUPPORTED, "operation.unsupported")                          \
    X(IO_FAILED,            "io.failed")                                       \
    X(IO_TIMED_OUT,         "io.timed_out")                                    \
    X(IO_REFUSED,           "io.refused")                                      \
    X(IO_UNREACHABLE,       "io.unreachable")                                  \
    X(IO_RESET,             "io.reset")                                        \
    X(IO_WOULD_BLOCK,       "io.would_block")                                  \
    X(IO_INTERRUPTED,       "io.interrupted")                                  \
    X(FORMAT_MALFORMED,     "format.malformed")                                \
    X(FORMAT_UNSUPPORTED,   "format.unsupported")                              \
    X(FORMAT_TRUNCATED,     "format.truncated")                                \
    X(FORMAT_CHECKSUM,      "format.checksum")

// D_INTERNAL_LOG_CLASS_ENUM
//   macro: a class's row as its enumerator, D_LOG_CLASS_<ID>.
#define D_INTERNAL_LOG_CLASS_ENUM(id, name)  D_LOG_CLASS_##id,

// dj_log_class
//   enum: what kind of fault a code is, from one vocabulary across modules,
// so a reader treats every module's out-of-range index alike: the
// containers' table of 11-04, the syntax family, and the classes the log's
// decisions 57, 58, 66, 78 and 81 add. Each is written by its dotted name
// (d_log_class_name). A class is part of a code's meaning, fixed when it
// compiles and kept by the manifest; the tree's tables use only this
// vocabulary. A program's own tables may add classes of their own, by
// D_CFG_LOG_CLASSES_EXTRA (cfg_log.h), after these.
enum dj_log_class
{
    D_LOG_CLASSES(D_INTERNAL_LOG_CLASS_ENUM)
    D_CFG_LOG_CLASSES_EXTRA(D_INTERNAL_LOG_CLASS_ENUM)
    D_LOG_CLASS_COUNT
};

// 2.2    Grades
//------------------------------------------------------------------------------
// dj_log_grade
//   enum: what the event did, which sets its record's level.
enum dj_log_grade
{
    D_LOG_GRADE_OK       = 0,  // done
    D_LOG_GRADE_NOTE     = 1,  // done, and worth saying
    D_LOG_GRADE_CAVEAT   = 2,  // done, with something to know
    D_LOG_GRADE_SOFT     = 3,  // an expected miss: not found, empty
    D_LOG_GRADE_REJECTED = 4,  // refused; nothing changed
    D_LOG_GRADE_FAILED   = 5,  // tried, and could not
    D_LOG_GRADE_BROKEN   = 6,  // an invariant does not hold
    D_LOG_GRADE_COUNT    = 7
};

// 2.3    Codes and modules
//------------------------------------------------------------------------------
//   A code's full name is "module.name"; with D_CFG_LOG_CODES 0 its name,
// template and facts are null, and it is written "module:number". A number
// is the value the module's own enum gives the code, sign and all (the
// log's decision 76): "db:-6".
struct dj_log_module;

// dj_log_code
//   struct: one code: its table, name, template, facts, number, class and
// grade.
struct dj_log_code
{
    const struct dj_log_module* module;    // its table
    const char*                 name;      // "connect_timeout"; may be null
    const char*                 text;      // its template; may be null
    const char*                 facts;     // "(host, timeout_ms)"; may be
                                           // null
    int32_t                     number;    // unique in its module; may be
                                           // negative
    uint16_t                    class_id;  // enum dj_log_class
    uint16_t                    grade;     // enum dj_log_grade
};

// dj_log_fact_name
//   struct: one of a module's facts and OpenTelemetry's name for it.
struct dj_log_fact_name
{
    const char* key;   // the fact's key, as templates name it: "sqlstate"
    const char* name;  // OpenTelemetry's: "db.response.status_code"
};

// dj_log_module
//   struct: the table a module's codes, and its facts' names, are in.
struct dj_log_module
{
    const char*                      name;        // "net", "parse.expr"
    const struct dj_log_code* const* codes;       // the table, in its order
    size_t                           count;
    const struct dj_log_fact_name*   names;       // null when it names none
    size_t                           name_count;
};

// 2.4    Code tables
//------------------------------------------------------------------------------
//   A module writes its codes once, as a macro of two parameters whose rows
// are X(m, number, name, class, grade, template, (facts...)), beside its
// header:
//     #define D_NET_LOG_CODES(X, m)                                       ..
//         X(m, 207, connect_timeout, RESOURCE_BUDGET, FAILED,               ..
//           "connecting to {host} took over {timeout_ms} ms",               ..
//           (host, timeout_ms))
// (each ".." a line's continuing backslash)
//     D_LOG_CODES_DECLARE(net, D_NET_LOG_CODES)          // in its header
//     D_LOG_CODES_DEFINE(net, "net", D_NET_LOG_CODES)    // in one source
// Class and grade are D_LOG_CLASS_* and D_LOG_GRADE_* without their prefix,
// checked by the compiler; the facts are the names the template may use.
// A module below the log keeps only the rows; the two lines are the log's,
// and the log registers its table itself (log_codes.h).
// The declaration gives dj_log_code_<m>_<name> and dj_log_module_<m>, and a
// code's grade as a constant, d_log_grade_<m>_<name>, for D_LOG.
//   A module whose facts OpenTelemetry has names for writes those too, as a
// second macro whose rows are X(m, key, "name"), and defines its table with
// D_LOG_CODES_DEFINE_NAMED in place of D_LOG_CODES_DEFINE:
//     #define D_DB_VENDOR_LOG_NAMES(X, m)                                 ..
//         X(m, system,   "db.system.name")                                ..
//         X(m, sqlstate, "db.response.status_code")
//     D_LOG_CODES_DEFINE_NAMED(db_vendor, "db.vendor",                    ..
//                              D_DB_VENDOR_LOG_CODES, D_DB_VENDOR_LOG_NAMES)
// Only the OTLP writer reads them (log.otlp_names); the key stays what a
// template names and what text and JSON lines write.

// D_LOG_TEXT
//   macro: a code's text where names and templates are built
// (D_CFG_LOG_CODES), null where not. A module with its own knob,
// D_CFG_<MODULE>_LOG_CODES, defines its own the same way.
#if D_CFG_LOG_CODES
    #define D_LOG_TEXT(text)  (text)
#else
    #define D_LOG_TEXT(text)  NULL
#endif

// D_INTERNAL_LOG_DECLARE_ROW
//   macro: a code's row as its declaration and its grade's constant, for
// D_LOG_CODES_DECLARE.
#define D_INTERNAL_LOG_DECLARE_ROW(m,                                          \
                                   number,                                     \
                                   name,                                       \
                                   class_,                                     \
                                   grade,                                      \
                                   text,                                       \
                                   facts)                                      \
    extern const struct dj_log_code dj_log_code_##m##_##name;                  \
    enum { d_log_grade_##m##_##name = D_LOG_GRADE_##grade };

// D_INTERNAL_LOG_DEFINE_ROW
//   macro: a code's row as its definition, for D_LOG_CODES_DEFINE.
#define D_INTERNAL_LOG_DEFINE_ROW(m,                                           \
                                  number,                                      \
                                  name,                                        \
                                  class_,                                      \
                                  grade,                                       \
                                  text,                                        \
                                  facts)                                       \
    const struct dj_log_code dj_log_code_##m##_##name =                        \
    {                                                                          \
        &dj_log_module_##m, D_LOG_TEXT(#name), D_LOG_TEXT(text),               \
        D_LOG_TEXT(#facts), (int32_t)(number),                                 \
        (uint16_t)D_LOG_CLASS_##class_, (uint16_t)D_LOG_GRADE_##grade          \
    };

// D_INTERNAL_LOG_POINTER_ROW
//   macro: a code's row as a pointer to it, a row of the module's table.
#define D_INTERNAL_LOG_POINTER_ROW(m,                                          \
                                   number,                                     \
                                   name,                                       \
                                   class_,                                     \
                                   grade,                                      \
                                   text,                                       \
                                   facts)                                      \
    &dj_log_code_##m##_##name,

// D_INTERNAL_LOG_NAME_ROW
//   macro: a name's row as a row of the module's table of names.
#define D_INTERNAL_LOG_NAME_ROW(m, key, name)                                  \
    { #key, (name) },

// D_INTERNAL_LOG_CODES_ROWS
//   macro: a module's codes defined, and its table of pointers to them.
#define D_INTERNAL_LOG_CODES_ROWS(m, table)                                    \
    table(D_INTERNAL_LOG_DEFINE_ROW,                                           \
          m)                                                                   \
    static const struct dj_log_code* const dj_internal_log_codes_##m[] =       \
    {                                                                          \
        table(D_INTERNAL_LOG_POINTER_ROW,                                      \
              m)                                                               \
    };

// D_LOG_CODES_DECLARE
//   macro: a module's codes and its table, declared, in its header.
#define D_LOG_CODES_DECLARE(m, table)                                          \
    extern const struct dj_log_module dj_log_module_##m;                       \
    table(D_INTERNAL_LOG_DECLARE_ROW,                                          \
          m)

// D_LOG_CODES_DEFINE
//   macro: a module's codes and its table, defined, in one source; `name`
// is the module's name as text ("parse.expr" for m parse_expr).
#define D_LOG_CODES_DEFINE(m, name, table)                                     \
    D_INTERNAL_LOG_CODES_ROWS(m,                                               \
                              table)                                           \
    const struct dj_log_module dj_log_module_##m =                             \
    {                                                                          \
        (name), dj_internal_log_codes_##m,                                     \
        sizeof(dj_internal_log_codes_##m) /                                    \
            sizeof(dj_internal_log_codes_##m[0]),                              \
        NULL, 0u                                                               \
    };

// D_LOG_CODES_DEFINE_NAMED
//   macro: D_LOG_CODES_DEFINE, with OpenTelemetry's names for the module's
// facts, `names` a macro of rows X(m, key, "name") (section 2.4). Each key
// and each name is given once; d_log_module_add refuses a table that gives
// one twice, or one empty.
#define D_LOG_CODES_DEFINE_NAMED(m, name, table, names)                        \
    D_INTERNAL_LOG_CODES_ROWS(m,                                               \
                              table)                                           \
    static const struct dj_log_fact_name dj_internal_log_names_##m[] =         \
    {                                                                          \
        names(D_INTERNAL_LOG_NAME_ROW,                                         \
              m)                                                               \
    };                                                                         \
    const struct dj_log_module dj_log_module_##m =                             \
    {                                                                          \
        (name), dj_internal_log_codes_##m,                                     \
        sizeof(dj_internal_log_codes_##m) /                                    \
            sizeof(dj_internal_log_codes_##m[0]),                              \
        dj_internal_log_names_##m,                                             \
        sizeof(dj_internal_log_names_##m) /                                    \
            sizeof(dj_internal_log_names_##m[0])                               \
    };

// 2.5    Finding codes
//------------------------------------------------------------------------------
/**
 * @brief Registers a module's codes: d_log_code_find finds them, a debug
 *        build checks their event keys for a collision (the log's
 *        decision 21), and the module becomes a scope of the log's djin,
 *        so log.<module>.level may be set for it. Register before reading
 *        settings, and before the program starts its threads.
 *
 * @param[in] _module  the module's table; borrowed.
 * @return 0 when registered, or already; -1 for a null or bad table (a
 *         names table with a key or name empty or given twice among them),
 *         a collision, no room (D_CFG_LOG_MODULES_MAX, D_CFG_LOG_SCOPES), or
 *         a module name whose scope would make two of the log's settings
 *         one environment name (option_env's decision 47).
 */
int
d_log_module_add(
    const struct dj_log_module* _module
);

/**
 * @brief OpenTelemetry's name for one of a module's facts, as its table
 *        gives it (D_LOG_CODES_DEFINE_NAMED): what the OTLP writer writes in
 *        the key's place, and what a program's own writer may.
 *
 * @param[in] _module  the module's table; need not be registered.
 * @param[in] _key     the fact's key; need not end in a NUL.
 * @param[in] _size    its length.
 * @return the name; null when the table names none for the key, or for a
 *         null module or key.
 */
const char*
d_log_fact_otel_name(
    const struct dj_log_module* _module,
    const char*                 _key,
    size_t                      _size
);

/**
 * @brief A registered module's code, by the module's name and the code's
 *        number: what a subscriber that knows codes only at run time uses.
 *
 * @param[in] _module  the module's name; need not end in a NUL.
 * @param[in] _size    its length.
 * @param[in] _number  the code's number.
 * @return the code; null when there is none.
 */
const struct dj_log_code*
d_log_code_find(
    const char* _module,
    size_t      _size,
    int32_t     _number
);

/**
 * @brief A code's event key: FNV-1a 64 over its full name, "net.connect_
 *        timeout", or "net:207" where names are not built (the log's decision
 *        21 (c)).
 *
 * @param[in] _code  the code.
 * @return the key; 0 for a null code.
 */
uint64_t
d_log_code_key(
    const struct dj_log_code* _code
);

/**
 * @brief Checks a module's templates: each code's compiles against its list
 *        of facts. A template that does not compile is written as it is, so
 *        a module's own tests call this to catch one.
 *
 * @param[in]  _module  the module's table.
 * @param[out] _bad     the first code whose template fails; may be null.
 * @param[out] _error   where and why it fails; may be null.
 * @return D_OSTREAM_TEMPLATE_OK when every template compiles, or none is
 *         built (D_CFG_LOG_CODES 0); the first failure's status otherwise;
 *         D_OSTREAM_TEMPLATE_INVALID for a null or bad table.
 */
int32_t
d_log_module_check(
    const struct dj_log_module*       _module,
    const struct dj_log_code**        _bad,
    struct dj_ostream_template_error* _error
);

/**
 * @brief A class's dotted name: "position.index".
 *
 * @param[in] _class  the class, enum dj_log_class.
 * @return the name, static text; "?" for a class that is none.
 */
const char*
d_log_class_name(
    uint32_t _class
);

/**
 * @brief A grade's name: "rejected".
 *
 * @param[in] _grade  the grade, enum dj_log_grade.
 * @return the name, static text; "?" for a grade that is none.
 */
const char*
d_log_grade_name(
    uint32_t _grade
);


//==============================================================================
// 3.  RECORDS
//==============================================================================

// 3.1    Facts
//------------------------------------------------------------------------------
//   A record's own facts, written where D_LOG is: each a struct
// dj_desc_fact, on the state layer, observed. Text is borrowed until the
// record is written.

// D_LOG_FACT
//   macro: a fact of a key and a value, struct dj_ostream_value.
#define D_LOG_FACT(key, value)                                                 \
    { (key), NULL, (value), 0u, (uint16_t)D_DESC_LAYER_STATE, 0u,              \
      (uint8_t)D_DESC_TRUTH_OBSERVED }

// D_LOG_FACT_TEXT
//   macro: a fact of text, borrowed.
#define D_LOG_FACT_TEXT(key, text)                                             \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_text(text))

// D_LOG_FACT_INT
//   macro: a fact of a signed integer.
#define D_LOG_FACT_INT(key, integer)                                           \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_int64((int64_t)(integer)))

// D_LOG_FACT_UINT
//   macro: a fact of an unsigned integer.
#define D_LOG_FACT_UINT(key, integer)                                          \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_uint64((uint64_t)(integer)))

// D_LOG_FACT_SIZE
//   macro: a fact of a size.
#define D_LOG_FACT_SIZE(key, size)                                             \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_size((size_t)(size)))

// D_LOG_FACT_REAL
//   macro: a fact of a real.
#define D_LOG_FACT_REAL(key, real)                                             \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_real((double)(real)))

// D_LOG_FACT_BOOL
//   macro: a fact of a bool.
#define D_LOG_FACT_BOOL(key, flag)                                             \
    D_LOG_FACT((key),                                                          \
               d_ostream_value_bool((flag) ? 1 : 0))

// 3.2    The record
//------------------------------------------------------------------------------
// dj_log_record
//   struct: a record being made, on the caller's stack: its code, its
// level, and its facts, collected. Opened by d_log_open, written by
// d_log_close.
struct dj_log_record
{
    const struct dj_log_code*    code;
    uint32_t                     severity;
    uint32_t                     open;       // 1 between open and close
    uint64_t                     time;       // when it opened: the event's
    struct dj_desc_collect_state collected;
    struct dj_desc_sink          sink;
    struct dj_desc_item          items[D_CFG_LOG_FACTS_MAX];
};

// 3.3    Writing a record
//------------------------------------------------------------------------------
/**
 * @brief Whether a record of a code, at a severity, would be written: the
 *        threshold check, a cached read.
 *
 * @param[in] _code      the code.
 * @param[in] _severity  the record's level; 0 for its grade's, as the
 *                       options say.
 * @return 1 or 0.
 */
int
d_log_wants(
    const struct dj_log_code* _code,
    uint32_t                  _severity
);

/**
 * @brief Opens a record, if the log wants it, and takes its time, when
 *        the event happened: its facts then go to d_log_sink's sink -
 *        d_desc_emit, or any describer - up to log.facts_max and
 *        log.depth_max. A record may stay open across calls, as for an
 *        error whose note comes after it: no lock is held while it is.
 *
 * @param[out] _record    the record, on the stack or in its owner's state.
 * @param[in]  _code      the code.
 * @param[in]  _severity  its level; 0 for its grade's.
 * @return 1 when opened, and d_log_close must be called; 0 when the log
 *         does not want it, and nothing more is needed.
 */
int
d_log_open(
    struct dj_log_record*     _record,
    const struct dj_log_code* _code,
    uint32_t                  _severity
);

/**
 * @brief The open record's sink, for its facts.
 *
 * @param[in,out] _record  the record.
 * @return the sink; null for a record that is not open or is null.
 */
struct dj_desc_sink*
d_log_sink(
    struct dj_log_record* _record
);

/**
 * @brief Writes an open record: its body from its code's template and its
 *        facts, then the writer's record, then a flush; and closes it. Its
 *        observed time, when the log saw it, is taken here.
 *
 * @note In JSON lines and OTLP, a text that isn't valid UTF-8 is as
 *       log.json_utf8 says: replaced, or the record refused whole before
 *       anything of it is written, which counts as a failure and leaves the
 *       stream able to take the next.
 *
 * @param[in,out] _record  the record.
 * @return 0 when written; 1 when the destination failed, or the record was
 *         refused, counted in d_log_failures.
 */
int
d_log_close(
    struct dj_log_record* _record
);

/**
 * @brief A record of flat facts, in one call: d_log_open, each fact, and
 *        d_log_close. What D_LOG expands to, and what a subscriber that
 *        knows its code only at run time calls (d_log_code_find).
 *
 * @param[in] _code      the code.
 * @param[in] _severity  its level; 0 for its grade's.
 * @param[in] _facts     the facts; may be null when _count is 0.
 * @param[in] _count     how many.
 * @return 0 when written or not wanted; 1 when the destination failed.
 */
int
d_log_emit(
    const struct dj_log_code*  _code,
    uint32_t                   _severity,
    const struct dj_desc_fact* _facts,
    size_t                     _count
);

/**
 * @brief How many records the destination refused, or did not take whole.
 *
 * @return the count, since the program started.
 */
uint64_t
d_log_failures(void);

// 3.4    A record in one statement
//------------------------------------------------------------------------------
//   D_LOG needs variadic macros: C99, or C++11; elsewhere call d_log_emit.
// The variadic definitions are the header's own, so the warning a strict
// build gives for each is quieted here, and only here.
D_ENV_PP_VARIADIC_QUIET_BEGIN
#if D_CFG_LOG_ENABLED &&                                                       \
    ( D_ENV_LANG_IS_CPP11_OR_HIGHER ||                                         \
      (!defined(__cplusplus) && D_ENV_LANG_IS_C99_OR_HIGHER) )
    // D_LOG
    //   macro: one record of a code, at its grade's level, with flat facts:
    // D_LOG(net, connect_timeout, D_LOG_FACT_TEXT("host", host)). The
    // module's codes must be declared (D_LOG_CODES_DECLARE). A record whose
    // level is below D_CFG_LOG_LEVEL_MIN compiles to nothing; one below the
    // threshold builds nothing.
    #define D_LOG(m, ...)                                                      \
        D_INTERNAL_LOG(m,                                                      \
                       __VA_ARGS__,                                            \
                       D_INTERNAL_LOG_END)
    // D_INTERNAL_LOG_END
    //   macro: the fact that ends D_LOG's list, keyless, not counted.
    #define D_INTERNAL_LOG_END  D_LOG_FACT(NULL,                               \
                                           d_ostream_value_none())
    // D_INTERNAL_LOG
    //   macro: D_LOG's body: the level checks, then d_log_emit over the
    // facts on the stack.
    #define D_INTERNAL_LOG(m, code, ...)                                       \
        do                                                                     \
        {                                                                      \
            if ( (D_CFG_LOG_GRADE_LEVEL(d_log_grade_##m##_##code) >=           \
                  D_CFG_LOG_LEVEL_MIN) &&                                      \
                 (d_log_wants(&dj_log_code_##m##_##code,                       \
                              0u) != 0) )                                      \
            {                                                                  \
                const struct dj_desc_fact d_log_facts_[] = { __VA_ARGS__ };    \
                                                                               \
                (void)d_log_emit(&dj_log_code_##m##_##code,                    \
                                 0u,                                           \
                                 d_log_facts_,                                 \
                                 (sizeof(d_log_facts_) /                       \
                                  sizeof(d_log_facts_[0])) - 1u);              \
            }                                                                  \
        }                                                                      \
        while (0)
#elif !D_CFG_LOG_ENABLED
    // D_LOG
    //   macro: nothing, where the log is not built.
    #define D_LOG(m, ...)  do { } while (0)
#endif
D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 4.  WRITERS
//==============================================================================

// 4.1    Formats and their choices
//------------------------------------------------------------------------------
//   the built-in writers are log.format's values, and the bits of
// D_CFG_LOG_FORMATS, 1 << format.

// D_LOG_FORMAT_TEXT
//   constant: text, one line a record.
#define D_LOG_FORMAT_TEXT  0u

// D_LOG_FORMAT_JSON
//   constant: JSON lines, with OpenTelemetry's data model's names.
#define D_LOG_FORMAT_JSON  1u

// D_LOG_FORMAT_OTLP
//   constant: OTLP/JSON, an ExportLogsServiceRequest a line.
#define D_LOG_FORMAT_OTLP  2u

//   what the otlp writer writes a record's facts under, log.otlp_names'
// values (the log's decision 92). Only a record's own facts are named; a
// fact within another keeps its key, in that one's list.

// D_LOG_OTLP_NAMES_KEYS
//   constant: each fact under its own key.
#define D_LOG_OTLP_NAMES_KEYS    0u

// D_LOG_OTLP_NAMES_OTEL
//   constant: the name its module's table gives it, else its key.
#define D_LOG_OTLP_NAMES_OTEL    1u

// D_LOG_OTLP_NAMES_SCOPED
//   constant: the name, else its key under its module, "db.vendor.message".
#define D_LOG_OTLP_NAMES_SCOPED  2u

//   what JSON lines and otlp do with a text that isn't valid UTF-8,
// log.json_utf8's values (the log's decision 52). Text lines write the
// bytes as they are.

// D_LOG_JSON_UTF8_STREAM
//   constant: as the stream says, else the build.
#define D_LOG_JSON_UTF8_STREAM   0u

// D_LOG_JSON_UTF8_REPLACE
//   constant: each invalid run becomes U+FFFD.
#define D_LOG_JSON_UTF8_REPLACE  1u

// D_LOG_JSON_UTF8_REFUSE
//   constant: the record is refused: not written, counted in d_log_failures,
// and the stream left as it was.
#define D_LOG_JSON_UTF8_REFUSE   2u

// 4.2    Settings
//------------------------------------------------------------------------------
// dj_log_settings
//   struct: what the log's options say for a record, read once for it: what
// a writer writes by.
struct dj_log_settings
{
    uint32_t    format;           // D_LOG_FORMAT_*
    uint32_t    code_style;       // 0 name, 1 number, 2 both
    uint32_t    nesting;          // 0 nested, 1 dotted
    uint32_t    json_integers;    // 0 numbers, 1 strings
    uint32_t    json_nonfinite;   // 0 null, 1 strings
    uint32_t    time;             // D_CFG_LOG_TIME's values
    uint32_t    severity_number;  // 1 to write it
    uint32_t    scope;            // 1 to write the module as the scope
    uint32_t    resource;         // 1 to write the resource
    uint32_t    context;          // 1 to write trace and span ids
    uint32_t    observed_time;    // 1 to write the observed time
    uint32_t    dropped_count;    // 1 to write facts not kept
    uint32_t    real_digits;      // 0 all; else a real's significant
                                  // digits kept
    const char* service;          // the resource's service.name
    uint32_t    otlp_names;       // D_LOG_OTLP_NAMES_*
    uint32_t    json_utf8;        // D_LOG_JSON_UTF8_*
};

// 4.3    Entries
//------------------------------------------------------------------------------
// dj_log_entry
//   struct: a record as a writer is given it.
struct dj_log_entry
{
    const struct dj_log_code*           code;
    uint32_t                            severity;
    const char*                         level;      // its name
    uint64_t                            time;       // ns since 1970, UTC
    uint64_t                            observed;   // the same, when seen
    const char*                         body;       // the template, written
    size_t                              body_size;
    const struct dj_desc_collect_state* facts;      // its facts, collected
    size_t                              dropped;    // facts not kept
    const struct dj_log_settings*       settings;
};

// 4.4    Writers
//------------------------------------------------------------------------------
// dj_log_writer
//   struct: a writer's operations, each of which may be null; each returns
// 0 to go on. begin and end bound a run of records (OTLP's batch); a record
// is written whole, then flushed.
struct dj_log_writer
{
    int (*begin)(void* _context, struct dj_ostream* _os);
    int (*record)(void*                      _context,
                  struct dj_ostream*         _os,
                  const struct dj_log_entry* _entry);
    int (*end)(void* _context, struct dj_ostream* _os);
    int (*flush)(void* _context, struct dj_ostream* _os);
};

// 4.5    The built-in writers
//------------------------------------------------------------------------------
//   each is null where D_CFG_LOG_FORMATS leaves it out. Their context is
// unused: pass null.

/**
 * @brief The text writer: one line a record: time, level, code, body, then the
 *        facts as key=value.
 *
 * @return the writer; null where D_CFG_LOG_FORMATS leaves it out.
 */
const struct dj_log_writer*
d_log_writer_text(void);

/**
 * @brief The JSON lines writer: one JSON object a line, with OpenTelemetry's
 *        data model's names.
 *
 * @return the writer; null where D_CFG_LOG_FORMATS leaves it out.
 */
const struct dj_log_writer*
d_log_writer_json(void);

/**
 * @brief The OTLP writer: one OTLP/JSON ExportLogsServiceRequest a line, as
 *        the specification's JSON encoding has it: what a collector's file
 *        receiver reads.
 *
 * @return the writer; null where D_CFG_LOG_FORMATS leaves it out.
 */
const struct dj_log_writer*
d_log_writer_otlp(void);

/**
 * @brief Writes a time as RFC 3339: UTC with "Z", or local with its offset,
 *        to 0, 3, 6 or 9 digits of a second (D_CFG_LOG_TIME's values).
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _time  ns since 1970, UTC.
 * @param[in]     _how   0 to 7.
 */
void
d_log_write_time(
    struct dj_ostream* _os,
    uint64_t           _time,
    uint32_t           _how
);


//==============================================================================
// 5.  THE LOG
//==============================================================================

// 5.1    Setting up
//------------------------------------------------------------------------------
/**
 * @brief Sets the log up: its lock, and its destination as log.destination
 *        says. Call it before the program starts its threads, after its
 *        settings are read; calling it again applies changed settings.
 *
 * @note With D_CFG_LOG_CODES_BELOW 1 it first registers the code tables of
 *       the modules below the log (log_codes.h), if d_log_register has not.
 *
 * @return 0; -1 when the destination could not be opened, the log then
 *         writing to standard error.
 */
int
d_log_init(void);

/**
 * @brief Flushes the destination and ends the writer's run; closes a file
 *        the log opened.
 */
void
d_log_shutdown(void);

// 5.2    The djin
//------------------------------------------------------------------------------
//   the djin's variables, by their place among its declarations.

// D_LOG_VAR_LEVEL
//   constant: log.level, the threshold.
#define D_LOG_VAR_LEVEL  0u

// D_LOG_VAR_LEVELS
//   constant: log.levels, a program's levels as name=severity pairs.
#define D_LOG_VAR_LEVELS  1u

// D_LOG_VAR_FORMAT
//   constant: log.format, the writer.
#define D_LOG_VAR_FORMAT  2u

// D_LOG_VAR_DESTINATION
//   constant: log.destination, where records go.
#define D_LOG_VAR_DESTINATION  3u

// D_LOG_VAR_CODE_STYLE
//   constant: log.code_style, a code by name, number or both.
#define D_LOG_VAR_CODE_STYLE  4u

// D_LOG_VAR_FACTS_MAX
//   constant: log.facts_max, the facts a record keeps.
#define D_LOG_VAR_FACTS_MAX  5u

// D_LOG_VAR_DEPTH_MAX
//   constant: log.depth_max, how deep a record's facts nest.
#define D_LOG_VAR_DEPTH_MAX  6u

// D_LOG_VAR_NESTING
//   constant: log.nesting, nested facts nested or dotted.
#define D_LOG_VAR_NESTING  7u

// D_LOG_VAR_GRADE_OK
//   constant: log.grade_ok, the first of the grades' seven levels, ok to
// broken, in order.
#define D_LOG_VAR_GRADE_OK  8u

// D_LOG_VAR_SEVERITY_NUMBER
//   constant: log.severity_number.
#define D_LOG_VAR_SEVERITY_NUMBER  15u

// D_LOG_VAR_SCOPE
//   constant: log.scope, the module as the scope.
#define D_LOG_VAR_SCOPE  16u

// D_LOG_VAR_RESOURCE
//   constant: log.resource.
#define D_LOG_VAR_RESOURCE  17u

// D_LOG_VAR_CONTEXT
//   constant: log.context, trace and span ids.
#define D_LOG_VAR_CONTEXT  18u

// D_LOG_VAR_OBSERVED_TIME
//   constant: log.observed_time.
#define D_LOG_VAR_OBSERVED_TIME  19u

// D_LOG_VAR_DROPPED_COUNT
//   constant: log.dropped_count.
#define D_LOG_VAR_DROPPED_COUNT  20u

// D_LOG_VAR_TIME
//   constant: log.time, the time's form.
#define D_LOG_VAR_TIME  21u

// D_LOG_VAR_JSON_INTEGERS
//   constant: log.json_integers, numbers or strings.
#define D_LOG_VAR_JSON_INTEGERS  22u

// D_LOG_VAR_JSON_NONFINITE
//   constant: log.json_nonfinite, null or strings.
#define D_LOG_VAR_JSON_NONFINITE  23u

// D_LOG_VAR_SERVICE
//   constant: log.service, the resource's service.name.
#define D_LOG_VAR_SERVICE  24u

// D_LOG_VAR_REAL_DIGITS
//   constant: log.real_digits.
#define D_LOG_VAR_REAL_DIGITS  25u

// D_LOG_VAR_OTLP_NAMES
//   constant: log.otlp_names.
#define D_LOG_VAR_OTLP_NAMES  26u

// D_LOG_VAR_JSON_UTF8
//   constant: log.json_utf8.
#define D_LOG_VAR_JSON_UTF8  27u

// D_LOG_VARS
//   constant: the number of the djin's variables.
#define D_LOG_VARS  28u

/**
 * @brief The log's djin: its frame, static, ready before the program runs.
 *
 * @return the frame; null where D_CFG_LOG_OPTIONS leaves it out.
 */
struct dj_option_env*
d_log_djin(void);

/**
 * @brief Registers the log's djin, so the registry's settings reach it.
 *
 * @note With D_CFG_LOG_CODES_BELOW 1 it first registers the code tables of
 *       the modules below the log (log_codes.h), so log.<module>.level is
 *       there for each when settings are read.
 *
 * @param[in,out] _registry  the registry; null for the program's.
 * @return as d_option_env_registry_add; INVALID_ARGUMENT without the djin.
 */
struct dj_option_result
d_log_register(
    struct dj_option_env_registry* _registry
);

/**
 * @brief What the options say for a module's records.
 *
 * @param[out] _settings  the settings.
 * @param[in]  _module    the module, whose scope applies; null for none.
 */
void
d_log_settings(
    struct dj_log_settings*     _settings,
    const struct dj_log_module* _module
);

// 5.3    Destinations, writers and the clock
//------------------------------------------------------------------------------
/**
 * @brief Writes to a program's own stream instead of log.destination's,
 *        until set back with null.
 *
 * @param[in] _os  the stream, borrowed; null for log.destination's.
 */
void
d_log_set_stream(
    struct dj_ostream* _os
);

/**
 * @brief Writes with a program's own writer instead of log.format's, until
 *        set back with null.
 *
 * @note log.json_utf8's own choice is the stream's while the writer writes
 *       a record (d_ostream_utf8). A record is refused whole only by the
 *       log's own writers; a program's writer that writes invalid UTF-8
 *       under refuse fails the stream, as the stream's rule is.
 *
 * @param[in] _writer   the writer, borrowed; null for log.format's.
 * @param[in] _context  passed to each of its operations.
 */
void
d_log_set_writer(
    const struct dj_log_writer* _writer,
    void*                       _context
);

// fn_log_clock
//   function pointer: the time now, in ns since 1970, UTC.
typedef uint64_t (*fn_log_clock)(void* _context);

/**
 * @brief Takes the time from a program's own clock - a test fixes it -
 *        until set back with null.
 *
 * @param[in] _clock    the clock; null for the system's.
 * @param[in] _context  passed to the clock.
 */
void
d_log_set_clock(
    fn_log_clock _clock,
    void*        _context
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_LOG_H
