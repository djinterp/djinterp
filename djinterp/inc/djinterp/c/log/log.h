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
*   The log's djin, "log", holds its settings (log_options.h): log.level and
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
* a build has (levels, codes, formats, options, thread safety, or the log at
* all), each option's default, and the room a record takes.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/log/log.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LEVELS
    ------
    1.  Finding and adding levels
2.  CODES
    -----
    1.  Code tables
    2.  Finding codes
3.  RECORDS
    -------
    1.  Facts
    2.  The record
    3.  Writing a record
    4.  A record in one statement
4.  WRITERS
    -------
    1.  Entries
    2.  Writers
    3.  The built-in writers
5.  THE LOG
    -------
    1.  Setting up
    2.  Destinations, writers and the clock
*/

#ifndef DJINTERP_C_LOG_H
#define DJINTERP_C_LOG_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../djinterp.h"                    // framework root
#include "../desc/desc_machines.h"          // facts, collecting
#include "../msg/msg_code.h"                // codes, classes, grades, levels
#include "../text/ostream_template.h"       // values
#include "../util/ostream/ostream.h"        // struct dj_ostream
#include "../../config/c/log/cfg_log.h"     // D_CFG_LOG_*
#include "./log_options.h"                  // the djin, the settings
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64, uint64_t

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LEVELS
//==============================================================================

// 1.1    Finding and adding levels
//------------------------------------------------------------------------------
//   the seven built in are msg_code.h's, D_MSG_LEVEL_TRACE to
// D_MSG_LEVEL_FATAL, by severity on OpenTelemetry's scale of 1 to 24; the log
// adds a program's own, by D_CFG_LOG_LEVELS_EXTRA and d_log_level_add.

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

// 2.1    Code tables
//------------------------------------------------------------------------------
//   A code, its class and its grade are msg_code.h's: struct dj_msg_code,
// D_MSG_CLASS_* and D_MSG_GRADE_*. A module writes its codes once, as a macro
// of two parameters whose rows are X(m, number, name, class, grade, template,
// (facts...)), beside its header:
//     #define D_NET_LOG_CODES(X, m)                                       ..
//         X(m, 207, connect_timeout, RESOURCE_BUDGET, FAILED,               ..
//           "connecting to {host} took over {timeout_ms} ms",               ..
//           (host, timeout_ms))
// (each ".." a line's continuing backslash)
//     D_LOG_CODES_DECLARE(net, D_NET_LOG_CODES)          // in its header
//     D_LOG_CODES_DEFINE(net, "net", D_NET_LOG_CODES)    // in one source
// Class and grade are D_MSG_CLASS_* and D_MSG_GRADE_* without their prefix,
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
    extern const struct dj_msg_code dj_log_code_##m##_##name;                  \
    enum { d_log_grade_##m##_##name = D_MSG_GRADE_##grade };

// D_INTERNAL_LOG_DEFINE_ROW
//   macro: a code's row as its definition, for D_LOG_CODES_DEFINE.
#define D_INTERNAL_LOG_DEFINE_ROW(m,                                           \
                                  number,                                      \
                                  name,                                        \
                                  class_,                                      \
                                  grade,                                       \
                                  text,                                        \
                                  facts)                                       \
    const struct dj_msg_code dj_log_code_##m##_##name =                        \
    {                                                                          \
        &dj_log_module_##m, D_LOG_TEXT(#name), D_LOG_TEXT(text),               \
        D_LOG_TEXT(#facts), (int32_t)(number),                                 \
        (uint16_t)D_MSG_CLASS_##class_, (uint16_t)D_MSG_GRADE_##grade          \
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
    static const struct dj_msg_code* const dj_internal_log_codes_##m[] =       \
    {                                                                          \
        table(D_INTERNAL_LOG_POINTER_ROW,                                      \
              m)                                                               \
    };

// D_LOG_CODES_DECLARE
//   macro: a module's codes and its table, declared, in its header.
#define D_LOG_CODES_DECLARE(m, table)                                          \
    extern const struct dj_msg_module dj_log_module_##m;                       \
    table(D_INTERNAL_LOG_DECLARE_ROW,                                          \
          m)

// D_LOG_CODES_DEFINE
//   macro: a module's codes and its table, defined, in one source; `name`
// is the module's name as text ("parse.expr" for m parse_expr).
#define D_LOG_CODES_DEFINE(m, name, table)                                     \
    D_INTERNAL_LOG_CODES_ROWS(m,                                               \
                              table)                                           \
    const struct dj_msg_module dj_log_module_##m =                             \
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
    static const struct dj_msg_fact_name dj_internal_log_names_##m[] =         \
    {                                                                          \
        names(D_INTERNAL_LOG_NAME_ROW,                                         \
              m)                                                               \
    };                                                                         \
    const struct dj_msg_module dj_log_module_##m =                             \
    {                                                                          \
        (name), dj_internal_log_codes_##m,                                     \
        sizeof(dj_internal_log_codes_##m) /                                    \
            sizeof(dj_internal_log_codes_##m[0]),                              \
        dj_internal_log_names_##m,                                             \
        sizeof(dj_internal_log_names_##m) /                                    \
            sizeof(dj_internal_log_names_##m[0])                               \
    };

// 2.2    Finding codes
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
    const struct dj_msg_module* _module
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
    const struct dj_msg_module* _module,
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
const struct dj_msg_code*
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
    const struct dj_msg_code* _code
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
    const struct dj_msg_module*       _module,
    const struct dj_msg_code**        _bad,
    struct dj_ostream_template_error* _error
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
    const struct dj_msg_code*    code;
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
    const struct dj_msg_code* _code,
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
    const struct dj_msg_code* _code,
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
    const struct dj_msg_code*  _code,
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

// 4.1    Entries
//------------------------------------------------------------------------------
// dj_log_entry
//   struct: a record as a writer is given it.
struct dj_log_entry
{
    const struct dj_msg_code*           code;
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

// 4.2    Writers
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

// 4.3    The built-in writers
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
 * @note An integer past int64's range, an unsigned one over 2^63 - 1, is
 *       written as its decimal digits in stringValue, as OpenTelemetry's
 *       mapping of values has it: an intValue cannot hold it.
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

// 5.2    Destinations, writers and the clock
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
