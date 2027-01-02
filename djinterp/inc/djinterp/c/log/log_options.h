/*******************************************************************************
* djinterp [log]                                                   log_options.h
*
*   The log's djin, "log": the variables a run sets to choose among what the
* knobs built, and what they say for a record. log.level is the threshold,
* and log.<module>.level a module's own: each module whose codes are
* registered is a scope of the djin, so log.net.level sets net's alone.
* log.format picks the writer, text, JSON lines or otlp/JSON, and
* log.destination where records go; the rest say what a writer writes: a
* code by name or number, facts nested or dotted, how many and how deep, the
* grades' levels, the time's form, the resource's service.name, a real's
* digits, otlp's names for facts, and what JSON does with text that isn't
* valid UTF-8. A writer reads them once a record, as struct dj_log_settings.
*   The djin is static and ready before the program runs. A program
* registers it, then reads settings into it with the registry's calls:
*     d_log_register(NULL);                        // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
* With D_CFG_LOG_OPTIONS 0 there is no djin, and the knobs decide alone.
*
*   On the option core's 64-bit floor, as option_env.h is.
*
* HOW TO USE
* ----------
*   log.h includes this header. d_log_register adds the djin to a registry;
* d_log_djin is its frame; d_log_settings says what the options say for a
* module's records.
*
* OPTIONS
* -------
*   log.level and log.<module>.level, log.levels, log.format,
* log.destination, log.code_style, log.facts_max, log.depth_max,
* log.nesting, the grades' levels, log.time, log.service, log.real_digits,
* log.otlp_names, log.json_utf8 and the writers' switches. Each has a knob,
* an environment variable and a command-line option.
*
* CONFIGURATION
* -------------
*   D_CFG_LOG_OPTIONS (cfg_log.h): whether the djin is built; and each
* variable's knob, its default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/log/log_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CHOICES
    -----------
    1.  Formats and their choices
2.  THE SETTINGS
    ------------
    1.  Settings
3.  THE DJIN
    --------
    1.  The djin
*/

#ifndef DJINTERP_C_LOG_OPTIONS_H
#define DJINTERP_C_LOG_OPTIONS_H 1

// djinterp
#include "../djinterp.h"                    // framework root
#include "../msg/msg_code.h"                // struct dj_msg_module
#include "../option/option_env_registry.h"  // the djin
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64, uint32_t

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CHOICES
//==============================================================================

// 1.1    Formats and their choices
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
// log.json_utf8's values (the log's decision 52). A text line is never
// refused: a fact in quotes has U+FFFD for each invalid run, and one that
// needs none, as the body, goes as it is.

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


//==============================================================================
// 2.  THE SETTINGS
//==============================================================================

// 2.1    Settings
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


//==============================================================================
// 3.  THE DJIN
//==============================================================================

// 3.1    The djin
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
    const struct dj_msg_module* _module
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_LOG_OPTIONS_H
