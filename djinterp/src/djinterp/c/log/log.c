/*******************************************************************************
* djinterp [log]                                                           log.c
*
*   The log's levels, codes, settings, records and destinations. The
* writers are log_writers.c's. The threshold and each grade's level are
* cached per module, and read again only when the djin's generation moves,
* so the level check is a comparison; settings are written before the
* program starts its threads (knob_and_option.html, point 4).
*
*
* path:      /src/djinterp/c/log/log.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../inc/djinterp/c/log/log.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <errno.h>   // EILSEQ
#include <stdio.h>   // stderr, snprintf
#include <stdlib.h>  // strtod
#include <string.h>  // memcmp, strcmp, strlen
#include <time.h>    // clock_gettime, timespec_get, time
// djinterp
#include "../../../../inc/djinterp/c/event/event_common.h"         // keys
#include "../../../../inc/djinterp/c/log/log_codes.h"              // below
#include "../../../../inc/djinterp/c/log/codes/archive_codes.h"    // archive
#include "../../../../inc/djinterp/c/log/codes/compress_codes.h"   // compress
#include "../../../../inc/djinterp/c/log/codes/container_codes.h"  // container
#include "../../../../inc/djinterp/c/log/codes/ostream_codes.h"    // the stream
#include "../../../../inc/djinterp/c/util/ostream/ostream_console.h"  // stderr
#include "../../../../inc/djinterp/c/util/ostream/ostream_file.h"  // files
#include "../../../../inc/djinterp/config/c/text/cfg_ostream_template.h"  // UTF-8
#if D_CFG_LOG_THREADSAFE
    #include "../../../../inc/djinterp/c/sync/dmutex.h"            // the lock
#endif

#if !D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)
    #error "the log collects facts with desc's collecting machine: build it"
#endif

// D_INTERNAL_LOG_SCOPE_NAME
//   constant: the room for a module's scope name: its name, '.' as '_'.
#define D_INTERNAL_LOG_SCOPE_NAME  40u

// D_INTERNAL_LOG_OPTIONS
//   constant: 1 when the log has its djin.
#define D_INTERNAL_LOG_OPTIONS  (D_CFG_LOG_OPTIONS)


//==============================================================================
// 1.  THE STATE
//==============================================================================

// dj_internal_log_cache
//   struct: what the level check reads, per scope: the threshold, and each
// grade's level.
struct dj_internal_log_cache
{
    uint8_t threshold;
    uint8_t grades[D_LOG_GRADE_COUNT];
};

// dj_internal_log_state
//   struct: the log's state, one per program.
struct dj_internal_log_state
{
    const struct dj_log_module*  modules[D_CFG_LOG_MODULES_MAX];
    size_t                       module_count;
    char                         scope_names[D_CFG_LOG_SCOPES]
                                            [D_INTERNAL_LOG_SCOPE_NAME];
    const char*                  scopes[D_CFG_LOG_SCOPES];
    uint64_t                     generation;  // the djin's, cached at; +1
    struct dj_internal_log_cache cache[D_CFG_LOG_SCOPES + 1];
    struct dj_log_level          levels[D_CFG_LOG_LEVELS_MAX];
    size_t                       level_count;
    struct dj_ostream*           program_os;
    struct dj_ostream            own_os;
    struct dj_ostream_console    console;
    int                          own_open;    // 1 when own_os is made
    int                          own_file;    // 1 when it is a file
    int                          none;        // 1 for log.destination=none
    unsigned char                buffer[D_CFG_LOG_BUFFER + 1];
    const struct dj_log_writer*  writer;
    void*                        writer_context;
    fn_log_clock                 clock;
    void*                        clock_context;
    uint64_t                     failures;
#if D_CFG_LOG_THREADSAFE
    dj_mutex_t                   lock;
    int                          lock_ready;
#endif
};

static struct dj_internal_log_state dj_internal_log;

#if D_CFG_LOG_THREADSAFE
// the lock, and the first cache, are each made once, by whichever thread
// logs first
static dj_once_flag_t dj_internal_log_once       = D_ONCE_FLAG_INIT;
static dj_once_flag_t dj_internal_log_cache_once = D_ONCE_FLAG_INIT;
#endif


//==============================================================================
// 2.  LEVELS
//==============================================================================

// D_INTERNAL_LOG_EXTRA_LEVEL
//   macro: a level of D_CFG_LOG_LEVELS_EXTRA as a row of
// dj_internal_log_built_in.
#define D_INTERNAL_LOG_EXTRA_LEVEL(name, severity)  { #name, (severity) },

// dj_internal_log_built_in
//   variable: the seven levels, and a program's own (D_CFG_LOG_LEVELS 2, 3).
static const struct dj_log_level dj_internal_log_built_in[] =
{
    { "trace",   D_LOG_TRACE   },
    { "debug",   D_LOG_DEBUG   },
    { "info",    D_LOG_INFO    },
    { "notice",  D_LOG_NOTICE  },
    { "warning", D_LOG_WARNING },
    { "error",   D_LOG_ERROR   },
    { "fatal",   D_LOG_FATAL   },
#if D_CFG_LOG_LEVELS >= 2
    D_CFG_LOG_LEVELS_EXTRA(D_INTERNAL_LOG_EXTRA_LEVEL)
#endif
};

// D_INTERNAL_LOG_BUILT_IN
//   macro: the number of levels built in, dj_internal_log_built_in's rows.
#define D_INTERNAL_LOG_BUILT_IN                                                \
    (sizeof(dj_internal_log_built_in) / sizeof(dj_internal_log_built_in[0]))

/**
 * @brief Whether a counted name is a NUL-terminated one, ignoring ASCII case.
 *
 * @param[in] _name   the counted name; need not end in a NUL.
 * @param[in] _size   its length.
 * @param[in] _other  the NUL-terminated name.
 * @return 1 when they match, 0 otherwise.
 */
static
int
d_internal_log_same(
    const char* _name,
    size_t      _size,
    const char* _other
)
{
    // compare the counted name with the terminated one, byte by byte
    for (size_t at = 0u; at < _size; ++at)
    {
        char a = _name[at];
        char b = _other[at];

        a = ( (a >= 'A') &&
              (a <= 'Z') ) ? (char)(a - 'A' + 'a') : a;
        b = ( (b >= 'A') &&
              (b <= 'Z') ) ? (char)(b - 'A' + 'a') : b;

        if ( (b == '\0') ||
             (a != b) )
        {
            return 0;
        }
    }

    return (_other[_size] == '\0') ? 1 : 0;
}

/**
 * @brief The i-th level: the built-in ones first, then those added.
 *
 * @param[in] _index  the place, from 0.
 * @return the level; null past the last.
 */
static
const struct dj_log_level*
d_internal_log_level_at(
    size_t _index
)
{
    // the built-in levels come first, then the added ones
    if (_index < D_INTERNAL_LOG_BUILT_IN)
    {
        return &dj_internal_log_built_in[_index];
    }

    _index -= D_INTERNAL_LOG_BUILT_IN;

    return (_index < dj_internal_log.level_count)
               ? &dj_internal_log.levels[_index] : NULL;
}

/*
d_log_level_find
  A name is matched against every level, built in or added, ignoring case;
failing that, it is read as a decimal number, which stops being read once it
passes 24.
*/
uint32_t
d_log_level_find(
    const char* _name,
    size_t      _size
)
{
    const struct dj_log_level* level = NULL;
    uint32_t                   number = 0u;

    if ( (_name == NULL) ||
         (_size == 0u) )
    {
        return 0u;
    }

    // a level known by its name
    for (size_t index = 0u;
         (level = d_internal_log_level_at(index)) != NULL;
         ++index)
    {
        if (d_internal_log_same(_name,
                                _size,
                                level->name) != 0)
        {
            return level->severity;
        }
    }

    // else the name may be a severity written in digits
    for (size_t index = 0u; index < _size; ++index)
    {
        if ( (_name[index] < '0') ||
             (_name[index] > '9') ||
             (number > 24u) )
        {
            return 0u;
        }

        number = number * 10u + (uint32_t)(_name[index] - '0');
    }

    return ( (number >= 1u) &&
             (number <= 24u) ) ? number : 0u;
}

/*
d_log_level_name
  Every level is walked for the highest severity at or below the one asked for,
so an added level between two built-in ones names its own severities.
*/
const char*
d_log_level_name(
    uint32_t _severity
)
{
    const struct dj_log_level* level = NULL;
    const struct dj_log_level* best = NULL;

    // the closest level at or below the severity
    for (size_t index = 0u;
         (level = d_internal_log_level_at(index)) != NULL;
         ++index)
    {
        if ( (level->severity <= _severity) &&
             ( (best == NULL) ||
               (level->severity > best->severity) ) )
        {
            best = level;
        }
    }

    return (best != NULL) ? best->name : "unset";
}

#if D_CFG_LOG_LEVELS >= 3

/*
d_log_level_add
  The name must be an identifier and the severity 1 to 24. A name already known
answers by its severity, the same or not; a new one takes the next place in the
table the registry keeps, borrowed, while D_CFG_LOG_LEVELS_MAX leaves room.
*/
int
d_log_level_add(
    const char* _name,
    uint32_t    _severity
)
{
    const size_t size  = (_name != NULL) ? strlen(_name) : 0u;

    // refused: an empty name, one starting with a digit, a bad severity
    if ( (size == 0u) ||
         (_severity < 1u) ||
         (_severity > 24u) ||
         ( (_name[0] >= '0') &&
           (_name[0] <= '9') ) )
    {
        return -1;
    }

    // the name must be an identifier
    for (size_t at = 0u; at < size; ++at)
    {
        const char c = _name[at];

        if ( !( ( (c >= 'a') &&
                  (c <= 'z') ) ||
                ( (c >= 'A') &&
                  (c <= 'Z') ) ||
                ( (c >= '0') &&
                  (c <= '9') ) ||
                (c == '_') ) )
        {
            return -1;
        }
    }

    uint32_t found = d_log_level_find(_name,
                                      size);

    // a name already known keeps its severity
    if (found != 0u)
    {
        return (found == _severity) ? 0 : -1;
    }

    // no room for another level
    if (D_INTERNAL_LOG_BUILT_IN + dj_internal_log.level_count >=
        (size_t)D_CFG_LOG_LEVELS_MAX)
    {
        return -1;
    }

    dj_internal_log.levels[dj_internal_log.level_count].name     = _name;
    dj_internal_log.levels[dj_internal_log.level_count].severity = _severity;
    ++dj_internal_log.level_count;

    return 0;
}

#else

/*
d_log_level_add
  With fewer than three levels built, the table has no room for one: -1.
*/
int
d_log_level_add(
    const char* _name,
    uint32_t    _severity
)
{
    (void)_name;
    (void)_severity;

    return -1;
}

#endif  // D_CFG_LOG_LEVELS >= 3


//==============================================================================
// 3.  CODES
//==============================================================================

// D_INTERNAL_LOG_CLASS_NAME
//   macro: a class's row as its dotted name, a row of
// dj_internal_log_class_names.
#define D_INTERNAL_LOG_CLASS_NAME(id, name)  name,

// dj_internal_log_class_names, dj_internal_log_grade_names
//   variables: the vocabulary's names, by number.
static const char* const dj_internal_log_class_names[] =
{
    D_LOG_CLASSES(D_INTERNAL_LOG_CLASS_NAME)
    D_CFG_LOG_CLASSES_EXTRA(D_INTERNAL_LOG_CLASS_NAME)
};

static const char* const dj_internal_log_grade_names[] =
{
    "ok", "note", "caveat", "soft", "rejected", "failed", "broken"
};

/*
d_log_class_name
  An index into the class names the classes' X-macro table writes; "?" past
them.
*/
const char*
d_log_class_name(
    uint32_t _class
)
{
    return (_class < (uint32_t)D_LOG_CLASS_COUNT)
               ? dj_internal_log_class_names[_class]
               : "?";
}

/*
d_log_grade_name
  An index into the grade names; "?" past them.
*/
const char*
d_log_grade_name(
    uint32_t _grade
)
{
    return (_grade < (uint32_t)D_LOG_GRADE_COUNT)
               ? dj_internal_log_grade_names[_grade]
               : "?";
}

/*
d_log_code_key
  FNV-1a 64 over "module.name", or "module:number" where names are not built,
fed a part at a time, as d_event_key_of_name over the whole text would be. A
number is written backwards into a small buffer, its sign first, so no text is
built.
*/
uint64_t
d_log_code_key(
    const struct dj_log_code* _code
)
{
    char        digits[13] = { 0 };
    const char* parts[3] = { 0 };
    size_t      at = 0u;
    uint64_t    hash = D_EVENT_FNV1A64_OFFSET;
    uint32_t    number = 0u;

    if ( (_code == NULL) ||
         (_code->module == NULL) )
    {
        return 0u;
    }

    parts[0] = _code->module->name;
    parts[1] = (_code->name != NULL) ? "." : ":";
    parts[2] = _code->name;

    // a code without a name is keyed by its number, written in decimal
    if (_code->name == NULL)
    {
        // the magnitude, unsigned, so INT32_MIN's has a value too
        at     = sizeof(digits) - 1u;
        number = (_code->number < 0) ? (0u - (uint32_t)_code->number)
                                     : (uint32_t)_code->number;
        digits[at] = '\0';

        do
        {
            digits[--at] = (char)('0' + (number % 10u));
            number      /= 10u;
        }
        while (number != 0u);

        // a negative number keeps its sign
        if (_code->number < 0)
        {
            digits[--at] = '-';
        }

        parts[2] = digits + at;
    }

    // an FNV-1a hash of the module, the separator and the name or number
    for (size_t part = 0u; part < 3u; ++part)
    {
        for (at = 0u;
             ( (parts[part] != NULL) &&
               (parts[part][at] != '\0') );
             ++at)
        {
            hash ^= (uint64_t)(unsigned char)parts[part][at];
            hash *= D_EVENT_FNV1A64_PRIME;
        }
    }

    return (hash != 0u) ? hash : 1u;
}

#if (D_CFG_EVENT_KEY_CHECK == 2) ||                                            \
    ( (D_CFG_EVENT_KEY_CHECK == 1) && !defined(NDEBUG) )

/**
 * @brief Whether a code of one module has the key a code of another has.
 *
 * @param[in] _module  the module being added.
 * @param[in] _other   a module registered.
 * @return 1 when two keys meet, 0 otherwise.
 */
static
int
d_internal_log_keys_meet(
    const struct dj_log_module* _module,
    const struct dj_log_module* _other
)
{
    // every pair of codes across the two modules
    for (size_t a = 0u; a < _module->count; ++a)
    {
        for (size_t b = 0u; b < _other->count; ++b)
        {
            if (d_log_code_key(_module->codes[a]) ==
                d_log_code_key(_other->codes[b]))
            {
                return 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Whether the module's keys meet a key of a module registered.
 *
 * @param[in] _module  the module being added.
 * @return 1 when two keys meet, 0 otherwise.
 */
static
int
d_internal_log_keys_collide(
    const struct dj_log_module* _module
)
{
    // each registered module's keys against the new one's
    for (size_t m = 0u; m < dj_internal_log.module_count; ++m)
    {
        // a key two modules share would make two codes one
        if (d_internal_log_keys_meet(_module,
                                     dj_internal_log.modules[m]) != 0)
        {
            return 1;
        }
    }

    return 0;
}

#else

/**
 * @brief Whether the module's keys meet a key of a module registered, in a
 *        build that does not compare them.
 *
 * @param[in] _module  the module being added, unused.
 * @return 0.
 */
static
int
d_internal_log_keys_collide(
    const struct dj_log_module* _module
)
{
    (void)_module;

    return 0;
}

#endif  // D_CFG_EVENT_KEY_CHECK

/**
 * @brief Whether a module's codes collide: two numbers alike in it, or a key
 *        another registered code has.
 *
 * @param[in] _module  the module.
 * @return 1 when they collide, 0 otherwise.
 *
 * The keys are compared only where D_CFG_EVENT_KEY_CHECK asks: 1 in debug
 * builds, 2 always.
 */
static
int
d_internal_log_collides(
    const struct dj_log_module* _module
)
{
    // every pair of codes in the module
    for (size_t a = 0u; a < _module->count; ++a)
    {
        for (size_t b = a + 1u; b < _module->count; ++b)
        {
            // two codes with one number collide
            if (_module->codes[a]->number == _module->codes[b]->number)
            {
                return 1;
            }
        }
    }

    return d_internal_log_keys_collide(_module);
}

/**
 * @brief A module's scope name: its name, each '.' as '_', as option_env's
 *        scopes are identifiers.
 *
 * @param[out] _scope  the name, D_INTERNAL_LOG_SCOPE_NAME bytes at most, its
 *                     NUL among them.
 * @param[in]  _name   the module's name.
 */
static
void
d_internal_log_scope_name(
    char*       _scope,
    const char* _name
)
{
    size_t at = 0u;

    // copy the name, '.' made '_', as far as the scope name holds
    for (at = 0u;
         ( (_name[at] != '\0') &&
           (at + 1u < D_INTERNAL_LOG_SCOPE_NAME) );
         ++at)
    {
        _scope[at] = (_name[at] == '.') ? '_' : _name[at];
    }

    _scope[at] = '\0';

    return;
}


//==============================================================================
// 4.  THE DJIN
//==============================================================================

#if D_INTERNAL_LOG_OPTIONS

// D_INTERNAL_LOG_EXTRA_NAME
//   macro: a level of D_CFG_LOG_LEVELS_EXTRA as a row of
// dj_internal_log_level_names.
#define D_INTERNAL_LOG_EXTRA_NAME(name, severity)  { #name, (severity) },

// dj_internal_log_level_names
//   variable: the names log.level and the grades' rows take, with numbers.
static const struct dj_option_env_name dj_internal_log_level_names[] =
{
    { "trace",   (int64_t)D_LOG_TRACE   },
    { "debug",   (int64_t)D_LOG_DEBUG   },
    { "info",    (int64_t)D_LOG_INFO    },
    { "notice",  (int64_t)D_LOG_NOTICE  },
    { "warning", (int64_t)D_LOG_WARNING },
    { "error",   (int64_t)D_LOG_ERROR   },
    { "fatal",   (int64_t)D_LOG_FATAL   },
#if D_CFG_LOG_LEVELS >= 2
    D_CFG_LOG_LEVELS_EXTRA(D_INTERNAL_LOG_EXTRA_NAME)
#endif
};

// D_INTERNAL_LOG_HAS
//   macro: whether the build has a format's writer, by its bit in
// D_CFG_LOG_FORMATS.
#define D_INTERNAL_LOG_HAS(format)  (((D_CFG_LOG_FORMATS) >> (format)) & 1)

// dj_internal_log_formats_built
//   variable: log.format's names for the writers built.
static const struct dj_option_env_name dj_internal_log_formats_built[] =
{
#if D_INTERNAL_LOG_HAS(0)
    { "text", (int64_t)D_LOG_FORMAT_TEXT },
#endif
#if D_INTERNAL_LOG_HAS(1)
    { "json", (int64_t)D_LOG_FORMAT_JSON },
#endif
#if D_INTERNAL_LOG_HAS(2)
    { "otlp", (int64_t)D_LOG_FORMAT_OTLP },
#endif
};

#if (D_CFG_LOG_FORMATS != 0x7)
// dj_internal_log_formats_unbuilt
//   variable: log.format's names for the writers left out, which are refused
// by name.
static const struct dj_option_env_name dj_internal_log_formats_unbuilt[] =
{
#if !D_INTERNAL_LOG_HAS(0)
    { "text", (int64_t)D_LOG_FORMAT_TEXT },
#endif
#if !D_INTERNAL_LOG_HAS(1)
    { "json", (int64_t)D_LOG_FORMAT_JSON },
#endif
#if !D_INTERNAL_LOG_HAS(2)
    { "otlp", (int64_t)D_LOG_FORMAT_OTLP },
#endif
};

    // D_INTERNAL_LOG_UNBUILT
    //   macro: dj_internal_log_formats_unbuilt and its count, for log.format's
    // row.
    #define D_INTERNAL_LOG_UNBUILT                                             \
        dj_internal_log_formats_unbuilt,                                       \
        (sizeof(dj_internal_log_formats_unbuilt) /                             \
         sizeof(dj_internal_log_formats_unbuilt[0]))
#else
    // D_INTERNAL_LOG_UNBUILT
    //   macro: no names left out, and none counted.
    #define D_INTERNAL_LOG_UNBUILT  NULL, 0u
#endif

// dj_internal_log_code_styles, dj_internal_log_nestings, dj_internal_log_times,
// dj_internal_log_integers, dj_internal_log_nonfinites
//   variables: the other choices' names.
static const struct dj_option_env_name dj_internal_log_code_styles[] =
{
    { "name", 0 }, { "number", 1 }, { "both", 2 }
};

static const struct dj_option_env_name dj_internal_log_nestings[] =
{
    { "nested", 0 }, { "dotted", 1 }
};

static const struct dj_option_env_name dj_internal_log_times[] =
{
    { "utc", 0 },   { "utc_ms", 1 },   { "utc_us", 2 },   { "utc_ns", 3 },
    { "local", 4 }, { "local_ms", 5 }, { "local_us", 6 }, { "local_ns", 7 }
};

static const struct dj_option_env_name dj_internal_log_integers[] =
{
    { "number", 0 }, { "string", 1 }
};

static const struct dj_option_env_name dj_internal_log_nonfinites[] =
{
    { "null", 0 }, { "string", 1 }
};

static const struct dj_option_env_name dj_internal_log_otlp_names[] =
{
    { "keys", 0 }, { "otel", 1 }, { "scoped", 2 }
};

static const struct dj_option_env_name dj_internal_log_json_utf8s[] =
{
    { "stream", 0 }, { "replace", 1 }, { "refuse", 2 }
};

// D_INTERNAL_LOG_FORMAT_ROW
//   macro: log.format's row, its unbuilt names a pair given whole, so they
// are two of D_OPTION_ENV_ROW's arguments once expanded.
#define D_INTERNAL_LOG_FORMAT_ROW(unbuilt)                                     \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,                                 \
                     "format",                                                 \
                     dj_internal_log_formats_built,                            \
                     sizeof(dj_internal_log_formats_built) /                   \
                         sizeof(dj_internal_log_formats_built[0]),             \
                     unbuilt,                                                  \
                     NULL,                                                     \
                     D_CFG_LOG_FORMAT,                                         \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     "D_CFG_LOG_FORMAT",                                       \
                     "the writer: text, json or otlp")

// D_INTERNAL_LOG_GRADE_ROW
//   macro: a grade's level, a row whose default is the knob's.
#define D_INTERNAL_LOG_GRADE_ROW(name, grade)                                  \
    D_OPTION_ENV_INT_RANGE_KNOB_NAMED(name,                                    \
                                      D_CFG_LOG_GRADE_LEVEL(grade),            \
                                      1,                                       \
                                      24,                                      \
                                      dj_internal_log_level_names,             \
                                      "this grade's level: a level's name "    \
                                      "or a severity")

// dj_internal_log_schema
//   variable: the djin's variables, in D_LOG_VAR_*'s order, their defaults
// the knobs.
static const struct dj_option_env_var dj_internal_log_schema[D_LOG_VARS] =
{
    D_OPTION_ENV_INT_RANGE_KNOB_NAMED("level",
                                      D_CFG_LOG_LEVEL,
                                      1,
                                      24,
                                      dj_internal_log_level_names,
                                      "the threshold: a level's name or a "
                                      "severity, 1 to 24"),
    D_OPTION_ENV_TEXT("levels",
                      NULL,
                      "levels added, name=severity joined by ','"),
    D_INTERNAL_LOG_FORMAT_ROW(D_INTERNAL_LOG_UNBUILT),
    D_OPTION_ENV_TEXT("destination",
                      "stderr",
                      "where records go: stderr, none, or a file's path"),
    D_OPTION_ENV_CHOICE_KNOB("code_style",
                             dj_internal_log_code_styles,
                             D_CFG_LOG_CODE_STYLE,
                             "a code in text: name, number or both"),
    D_OPTION_ENV_INT_RANGE_KNOB("facts_max",
                                D_CFG_LOG_FACTS_MAX,
                                0,
                                D_CFG_LOG_FACTS_MAX,
                                "the facts a record keeps"),
    D_OPTION_ENV_INT_RANGE_KNOB("depth_max",
                                D_CFG_LOG_DEPTH_MAX,
                                0,
                                D_CFG_LOG_DEPTH_MAX,
                                "the deepest a record's facts nest"),
    D_OPTION_ENV_CHOICE_KNOB("nesting",
                             dj_internal_log_nestings,
                             D_CFG_LOG_NESTING,
                             "nested facts in JSON: nested or dotted"),
    D_INTERNAL_LOG_GRADE_ROW("grade_ok",
                             0),
    D_INTERNAL_LOG_GRADE_ROW("grade_note",
                             1),
    D_INTERNAL_LOG_GRADE_ROW("grade_caveat",
                             2),
    D_INTERNAL_LOG_GRADE_ROW("grade_soft",
                             3),
    D_INTERNAL_LOG_GRADE_ROW("grade_rejected",
                             4),
    D_INTERNAL_LOG_GRADE_ROW("grade_failed",
                             5),
    D_INTERNAL_LOG_GRADE_ROW("grade_broken",
                             6),
    D_OPTION_ENV_BOOL("severity_number",
                      1,
                      "write the severity's number"),
    D_OPTION_ENV_BOOL_KNOB("scope",
                           D_CFG_LOG_SCOPE,
                           "write the module as the scope"),
    D_OPTION_ENV_BOOL("resource",
                      0,
                      "write the resource on every record; OTLP always does"),
    D_OPTION_ENV_BOOL_KNOB("context",
                           D_CFG_LOG_CONTEXT,
                           "write trace and span ids, where built"),
    D_OPTION_ENV_BOOL("observed_time",
                      0,
                      "write when the log saw a record, where built"),
    D_OPTION_ENV_BOOL("dropped_count",
                      1,
                      "write the facts not kept"),
    D_OPTION_ENV_CHOICE_KNOB("time",
                             dj_internal_log_times,
                             D_CFG_LOG_TIME,
                             "UTC or local, to s, ms, us or ns"),
    D_OPTION_ENV_CHOICE_KNOB("json_integers",
                             dj_internal_log_integers,
                             D_CFG_LOG_JSON_INTEGERS,
                             "integers in JSON lines: number or string"),
    D_OPTION_ENV_CHOICE_KNOB("json_nonfinite",
                             dj_internal_log_nonfinites,
                             D_CFG_LOG_JSON_NONFINITE,
                             "NaN and infinities in JSON lines: null or "
                             "string"),
    D_OPTION_ENV_TEXT("service",
                      NULL,
                      "the resource's service.name"),
    D_OPTION_ENV_INT_RANGE_KNOB("real_digits",
                                D_CFG_LOG_REAL_DIGITS,
                                0,
                                17,
                                "a real's significant digits: 0 all, read "
                                "back exactly; 1 to 17 rounds"),
    D_OPTION_ENV_CHOICE_KNOB("otlp_names",
                             dj_internal_log_otlp_names,
                             D_CFG_LOG_OTLP_NAMES,
                             "a fact in OTLP under its key, OpenTelemetry's "
                             "name, or the name else the key under its "
                             "module: keys, otel or scoped"),
    D_OPTION_ENV_CHOICE_KNOB("json_utf8",
                             dj_internal_log_json_utf8s,
                             D_CFG_LOG_JSON_UTF8,
                             "invalid UTF-8 in JSON lines and OTLP: as the "
                             "stream says, replace, or refuse the record")
};

// dj_internal_log_djin_storage
//   struct: the djin's storage.
D_OPTION_ENV_DECLARE(dj_internal_log_djin_storage,
                     D_CFG_LOG_BINDINGS,
                     D_LOG_VARS,
                     D_CFG_LOG_TEXT_ROOM);

// dj_internal_log_djin_state
//   struct: the djin and its storage.
struct dj_internal_log_djin_state
{
    struct dj_option_env                frame;
    struct dj_internal_log_djin_storage storage;
};

// dj_internal_log_djin
//   variable: the djin "log", its variables declared by its initialiser, so
// it is ready before the program runs.
static struct dj_internal_log_djin_state dj_internal_log_djin =
{
    .frame =
    {
        .set =
        {
            .options        = dj_internal_log_djin.storage.option_block,
            .values         = (unsigned char*)
                                  dj_internal_log_djin.storage.value_block,
            .count          = 0u,
            .capacity       = (uint32_t)D_CFG_LOG_BINDINGS,
            .value_used     = 0u,
            .value_capacity = (uint32_t)(sizeof(uint64_t) *
                                         D_CFG_LOG_BINDINGS)
        },
        .vars          = dj_internal_log_djin.storage.var_block,
        .scopes        = (const char* const*)dj_internal_log.scopes,
        .name          = "log",
        .text          = dj_internal_log_djin.storage.text_block,
        .text_capacity = (uint32_t)D_CFG_LOG_TEXT_ROOM,
        .var_count     = (uint32_t)D_LOG_VARS,
        .var_capacity  = (uint32_t)D_LOG_VARS,
        .scope_count   = 0u
    },
    .storage =
    {
        // one a variable, D_LOG_VARS of them; the suite checks none is
        // missing
        .var_block =
        {
            &dj_internal_log_schema[0],  &dj_internal_log_schema[1],
            &dj_internal_log_schema[2],  &dj_internal_log_schema[3],
            &dj_internal_log_schema[4],  &dj_internal_log_schema[5],
            &dj_internal_log_schema[6],  &dj_internal_log_schema[7],
            &dj_internal_log_schema[8],  &dj_internal_log_schema[9],
            &dj_internal_log_schema[10], &dj_internal_log_schema[11],
            &dj_internal_log_schema[12], &dj_internal_log_schema[13],
            &dj_internal_log_schema[14], &dj_internal_log_schema[15],
            &dj_internal_log_schema[16], &dj_internal_log_schema[17],
            &dj_internal_log_schema[18], &dj_internal_log_schema[19],
            &dj_internal_log_schema[20], &dj_internal_log_schema[21],
            &dj_internal_log_schema[22], &dj_internal_log_schema[23],
            &dj_internal_log_schema[24], &dj_internal_log_schema[25],
            &dj_internal_log_schema[26], &dj_internal_log_schema[27]
        }
    }
};

/*
d_log_djin
  The djin's frame, made when the unit is; where the log's options are not
built, there is no djin, and null.
*/
struct dj_option_env*
d_log_djin(void)
{
    return &dj_internal_log_djin.frame;
}

/*
d_log_register
  The log's own tables are added first where they are built in
(D_CFG_LOG_CODES_BELOW), so their modules are scopes before the djin is; then
the djin goes in the registry given, or the program's. Without the log's
options there is nothing to register.
*/
struct dj_option_result
d_log_register(
    struct dj_option_env_registry* _registry
)
{
    // the tables below the log first, so their scopes are there when the
    // registry's settings reach the djin
#if D_CFG_LOG_CODES_BELOW
    (void)d_log_codes_add();
#endif

    return d_option_env_registry_add((_registry != NULL)
                                         ? _registry
                                         : d_option_env_registry(),
                                     &dj_internal_log_djin.frame);
}

/**
 * @brief An int setting in a scope, through the djin: the scope's own binding,
 *        else the global one, else the default.
 *
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for the global one.
 * @param[in] _var    the setting, D_LOG_VAR_*.
 * @return the value.
 */
static
int64_t
d_internal_log_int(
    uint32_t _scope,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = &dj_internal_log_djin.frame;

    return d_option_env_int(frame,
                            _scope,
                            D_OPTION_ENV_ID(frame->depth,
                                            _var));
}

/**
 * @brief A text setting, globally.
 *
 * @param[in] _var  the setting, D_LOG_VAR_*.
 * @return the text, the djin's; null for none.
 */
static
const char*
d_internal_log_text(
    uint32_t _var
)
{
    const struct dj_option_env* const frame = &dj_internal_log_djin.frame;

    return d_option_env_text(frame,
                             D_OPTION_ENV_GLOBAL,
                             D_OPTION_ENV_ID(frame->depth,
                                             _var));
}

/**
 * @brief A bool setting in a scope.
 *
 * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL for the global one.
 * @param[in] _var    the setting, D_LOG_VAR_*.
 * @return 1 when true, 0 otherwise.
 */
static
uint32_t
d_internal_log_bool(
    uint32_t _scope,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = &dj_internal_log_djin.frame;

    return d_option_env_bool(frame,
                             _scope,
                             D_OPTION_ENV_ID(frame->depth,
                                             _var)) ? 1u : 0u;
}

#else  // !D_INTERNAL_LOG_OPTIONS: the knobs decide alone

/*
d_log_djin
  The djin's frame, made when the unit is; where the log's options are not
built, there is no djin, and null.
*/
struct dj_option_env*
d_log_djin(void)
{
    return NULL;
}

/*
d_log_register
  The log's own tables are added first where they are built in
(D_CFG_LOG_CODES_BELOW), so their modules are scopes before the djin is; then
the djin goes in the registry given, or the program's. Without the log's
options there is nothing to register.
*/
struct dj_option_result
d_log_register(
    struct dj_option_env_registry* _registry
)
{
    (void)_registry;

    return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
}

#endif  // D_INTERNAL_LOG_OPTIONS

/**
 * @brief The djin's scope for a module, and the cache's slot for it.
 *
 * @param[in]  _module  the module; null for none.
 * @param[out] _slot    the cache's slot: the module's place and 1, or 0 for
 *                      the global.
 * @return the module's own scope when it is registered and has one; else
 *         D_OPTION_ENV_GLOBAL.
 */
static
uint32_t
d_internal_log_scope_of(
    const struct dj_log_module* _module,
    size_t*                     _slot
)
{
    *_slot = 0u;

    // the module's slot among the registered, where it has a scope
    for (size_t index = 0u;
         ( (_module != NULL) &&
           (index < dj_internal_log.module_count) );
         ++index)
    {
        if ( (dj_internal_log.modules[index] == _module) &&
             (index < (size_t)D_CFG_LOG_SCOPES) )
        {
            *_slot = index + 1u;
#if D_INTERNAL_LOG_OPTIONS
            {
                const struct dj_option_result found = d_option_env_find_scope(
                    &dj_internal_log_djin.frame,
                    dj_internal_log.scopes[index],
                    strlen(dj_internal_log.scopes[index]));

                return found.is_ok ? found.payload.value
                                   : D_OPTION_ENV_GLOBAL;
            }
#else
            return D_OPTION_ENV_GLOBAL;
#endif
        }
    }

    return D_OPTION_ENV_GLOBAL;
}

static
void
d_internal_log_lock(void);

static
void
d_internal_log_unlock(void);

/**
 * @brief Makes the cache again, for the global scope and each module's, when
 *        the djin's generation has moved since it was made.
 *
 * It runs under the lock, so two threads that find it stale make it once.
 * Settings are written before the program's threads start, and d_log_init
 * makes the cache, so threads then only read.
 */
static
void
d_internal_log_refresh(void)
{
#if D_INTERNAL_LOG_OPTIONS
    const uint64_t generation =
        d_option_env_generation(&dj_internal_log_djin.frame) + 1u;
#else
    const uint64_t generation = 1u;
#endif

    // the cache is current
    if (dj_internal_log.generation == generation)
    {
        return;
    }

    d_internal_log_lock();

    // rebuild each slot's cache, the global one first
    for (size_t slot = 0u;
         ( (dj_internal_log.generation != generation) &&
           (slot <= dj_internal_log.module_count) );
         ++slot)
    {
        struct dj_internal_log_cache* const cache =
            &dj_internal_log.cache[slot];
        uint32_t scope = D_OPTION_ENV_GLOBAL;
        size_t   unused = 0u;

        // modules past the scopes share the global cache
        if (slot > (size_t)D_CFG_LOG_SCOPES)
        {
            break;
        }

        // a module's slot reads its own scope
        if (slot != 0u)
        {
            scope = d_internal_log_scope_of(dj_internal_log.modules[slot - 1u],
                                            &unused);
        }

#if D_INTERNAL_LOG_OPTIONS
        cache->threshold = (uint8_t)d_internal_log_int(scope,
                                                       D_LOG_VAR_LEVEL);

        // each grade's level, from the djin
        for (uint32_t grade = 0u; grade < (uint32_t)D_LOG_GRADE_COUNT; ++grade)
        {
            cache->grades[grade] = (uint8_t)d_internal_log_int(
                                                scope,
                                                D_LOG_VAR_GRADE_OK + grade);
        }
#else
        (void)scope;
        cache->threshold = (uint8_t)D_CFG_LOG_LEVEL;

        // each grade's level, from the knobs alone
        for (uint32_t grade = 0u; grade < (uint32_t)D_LOG_GRADE_COUNT; ++grade)
        {
            cache->grades[grade] = (uint8_t)D_CFG_LOG_GRADE_LEVEL(grade);
        }
#endif
    }

    dj_internal_log.generation = generation;
    d_internal_log_unlock();

    return;
}

/**
 * @brief Whether a module's table of OpenTelemetry's names is bad.
 *
 * @param[in] _module  the module.
 * @return 1 for a table null with a count, or a key or a name null, empty, or
 *         given twice among them (the log's decision 92); 0 otherwise.
 *
 * Two keys under one name would write one attribute twice.
 */
static
int
d_internal_log_names_bad(
    const struct dj_log_module* _module
)
{
    // a module without fact names is fine
    if (_module->name_count == 0u)
    {
        return 0;
    }

    if (_module->names == NULL)
    {
        return 1;
    }

    // each row must have a key and a name, neither repeated
    for (size_t index = 0u; index < _module->name_count; ++index)
    {
        const struct dj_log_fact_name* const row = &_module->names[index];

        if ( (row->key == NULL) ||
             (row->key[0] == '\0') ||
             (row->name == NULL) ||
             (row->name[0] == '\0') )
        {
            return 1;
        }

        // against every row before it
        for (size_t other = 0u; other < index; ++other)
        {
            if ( (strcmp(_module->names[other].key,
                         row->key) == 0) ||
                 (strcmp(_module->names[other].name,
                         row->name) == 0) )
            {
                return 1;
            }
        }
    }

    return 0;
}

#if D_INTERNAL_LOG_OPTIONS

/**
 * @brief Gives the djin the log's first scopes, the modules' names.
 *
 * A scope that would make one of the log's settings' environment names twice
 * is refused (option_env's decision 47), and the scopes are as they were.
 *
 * @param[in] _count  how many of the log's scopes the djin takes.
 * @return 0 when taken, 1 when refused.
 */
static
int
d_internal_log_scopes_take(
    uint32_t _count
)
{
    const struct dj_option_result taken =
        d_option_env_set_scopes(&dj_internal_log_djin.frame,
                                dj_internal_log.scopes,
                                _count);

    return (taken.is_ok) ? 0 : 1;
}

#else

/**
 * @brief Gives the djin the log's first scopes, in a build with no djin.
 *
 * @param[in] _count  how many scopes, unused.
 * @return 0.
 */
static
int
d_internal_log_scopes_take(
    uint32_t _count
)
{
    (void)_count;

    return 0;
}

#endif  // D_INTERNAL_LOG_OPTIONS

/*
d_log_module_add
  A module is checked before anything changes: its codes, its names
(d_internal_log_names_bad) and, past the room, its collisions
(d_internal_log_collides). One already added answers 0 again. While
D_CFG_LOG_SCOPES leaves room it becomes a scope of the djin, its name made an
identifier. The generation is reset, so the next record makes the cache again.
*/
int
d_log_module_add(
    const struct dj_log_module* _module
)
{
    size_t index = 0u;

    if ( (_module == NULL) ||
         (_module->name == NULL) ||
         ( (_module->codes == NULL) &&
           (_module->count != 0u) ) ||
         (d_internal_log_names_bad(_module) != 0) )
    {
        return -1;
    }

    // a module already added answers 0 again
    for (index = 0u; index < dj_internal_log.module_count; ++index)
    {
        if (dj_internal_log.modules[index] == _module)
        {
            return 0;
        }
    }

    // no room, or codes that collide, refuse the module
    if ( (dj_internal_log.module_count >= (size_t)D_CFG_LOG_MODULES_MAX) ||
         (d_internal_log_collides(_module) != 0) )
    {
        return -1;
    }

    // while there is room, the module becomes a scope of the djin
    if (dj_internal_log.module_count < (size_t)D_CFG_LOG_SCOPES)
    {
        index = dj_internal_log.module_count;
        d_internal_log_scope_name(dj_internal_log.scope_names[index],
                                  _module->name);
        dj_internal_log.scopes[index] = dj_internal_log.scope_names[index];

        // a scope the djin refuses refuses the module with it
        if (d_internal_log_scopes_take((uint32_t)(index + 1u)) != 0)
        {
            return -1;
        }
    }

    dj_internal_log.modules[dj_internal_log.module_count] = _module;
    ++dj_internal_log.module_count;
    dj_internal_log.generation = 0u;

    return 0;
}

/*
d_log_fact_otel_name
  A walk over the module's table of names, comparing each key with the counted
one.
*/
const char*
d_log_fact_otel_name(
    const struct dj_log_module* _module,
    const char*                 _key,
    size_t                      _size
)
{
    if ( (_module == NULL) ||
         (_key == NULL) ||
         (_module->names == NULL) )
    {
        return NULL;
    }

    // the module's names, by key
    for (size_t index = 0u; index < _module->name_count; ++index)
    {
        const char* const key = _module->names[index].key;

        if ( (key != NULL) &&
             (strlen(key) == _size) &&
             (memcmp(key,
                     _key,
                     _size) == 0) )
        {
            return _module->names[index].name;
        }
    }

    return NULL;
}

// dj_internal_log_codes_below
//   variable: the code tables of the modules below the log (log_codes.h),
// a row a module as its table lands, each with its header above and its
// unit in log_codes.cmake; the null ends it.
static const struct dj_log_module* const dj_internal_log_codes_below[] =
{
    &dj_log_module_container,
    &dj_log_module_ostream,
    &dj_log_module_compress,
    &dj_log_module_archive,
    NULL
};

/*
d_log_codes_add
  Each table below the log through d_log_module_add; the rest are still tried
after a refusal.
*/
int
d_log_codes_add(void)
{
    int    failed = 0;

    // add each module the log knows below its own, noting any refusal
    for (size_t index = 0u; dj_internal_log_codes_below[index] != NULL; ++index)
    {
        if (d_log_module_add(dj_internal_log_codes_below[index]) != 0)
        {
            failed = -1;
        }
    }

    return failed;
}

/*
d_log_code_find
  The registered modules are walked for the one of that name, and its codes for
the number.
*/
const struct dj_log_code*
d_log_code_find(
    const char* _module,
    size_t      _size,
    int32_t     _number
)
{
    // the module named, among the registered
    for (size_t index = 0u;
         ( (_module != NULL) &&
           (index < dj_internal_log.module_count) );
         ++index)
    {
        const struct dj_log_module* const module =
            dj_internal_log.modules[index];

        if ( (strlen(module->name) != _size) ||
             (memcmp(module->name,
                     _module,
                     _size) != 0) )
        {
            continue;
        }

        // its code with the number
        for (size_t code = 0u; code < module->count; ++code)
        {
            if (module->codes[code]->number == _number)
            {
                return module->codes[code];
            }
        }
    }

    return NULL;
}

/*
d_log_settings
  Each setting is read through the djin for the module's scope: its own
binding, else the global one, else the default. A few are masked by their
knobs, so a part the build leaves out stays out. Where the log's options are
not built, the knobs alone; a module that is not registered reads the global
settings.
*/
void
d_log_settings(
    struct dj_log_settings*     _settings,
    const struct dj_log_module* _module
)
{
    size_t         slot = 0u;
    const uint32_t scope = d_internal_log_scope_of(_module,
                                                   &slot);

    if (_settings == NULL)
    {
        return;
    }

#if D_INTERNAL_LOG_OPTIONS
    _settings->format          = (uint32_t)d_internal_log_int(scope,
                                                              D_LOG_VAR_FORMAT);
    _settings->code_style      = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_CODE_STYLE);
    _settings->nesting         = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_NESTING);
    _settings->json_integers   = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_JSON_INTEGERS);
    _settings->json_nonfinite  = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_JSON_NONFINITE);
    _settings->time            = (uint32_t)d_internal_log_int(scope,
                                                              D_LOG_VAR_TIME);
    _settings->severity_number = d_internal_log_bool(scope,
                                                     D_LOG_VAR_SEVERITY_NUMBER);
    _settings->scope           = d_internal_log_bool(
                                     scope,
                                     D_LOG_VAR_SCOPE) & (D_CFG_LOG_SCOPE);
    _settings->resource        = d_internal_log_bool(scope,
                                                     D_LOG_VAR_RESOURCE) &
                                 (D_CFG_LOG_RESOURCE);
    _settings->context         = d_internal_log_bool(
                                     scope,
                                     D_LOG_VAR_CONTEXT) & (D_CFG_LOG_CONTEXT);
    _settings->observed_time   = d_internal_log_bool(scope,
                                                     D_LOG_VAR_OBSERVED_TIME) &
                                 (D_CFG_LOG_OBSERVED_TIME);
    _settings->dropped_count   = d_internal_log_bool(scope,
                                                     D_LOG_VAR_DROPPED_COUNT);
    _settings->service         = d_internal_log_text(D_LOG_VAR_SERVICE);
    _settings->real_digits     = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_REAL_DIGITS);
    _settings->otlp_names      = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_OTLP_NAMES);
    _settings->json_utf8       = (uint32_t)d_internal_log_int(
                                               scope,
                                               D_LOG_VAR_JSON_UTF8);
#else
    (void)scope;
    _settings->format          = (uint32_t)D_CFG_LOG_FORMAT;
    _settings->code_style      = (uint32_t)D_CFG_LOG_CODE_STYLE;
    _settings->nesting         = (uint32_t)D_CFG_LOG_NESTING;
    _settings->json_integers   = (uint32_t)D_CFG_LOG_JSON_INTEGERS;
    _settings->json_nonfinite  = (uint32_t)D_CFG_LOG_JSON_NONFINITE;
    _settings->real_digits     = (uint32_t)D_CFG_LOG_REAL_DIGITS;
    _settings->time            = (uint32_t)D_CFG_LOG_TIME;
    _settings->severity_number = 1u;
    _settings->scope           = (uint32_t)D_CFG_LOG_SCOPE;
    _settings->resource        = 0u;
    _settings->context         = (uint32_t)D_CFG_LOG_CONTEXT;
    _settings->observed_time   = 0u;
    _settings->dropped_count   = 1u;
    _settings->service         = NULL;
    _settings->otlp_names      = (uint32_t)D_CFG_LOG_OTLP_NAMES;
    _settings->json_utf8       = (uint32_t)D_CFG_LOG_JSON_UTF8;
#endif

    return;
}


//==============================================================================
// 5.  THE DESTINATION, THE WRITER AND THE CLOCK
//==============================================================================

/**
 * @brief The system's time now, in nanoseconds since 1970, UTC.
 *
 * @param[in] _context  unused; a clock takes one.
 * @return the time.
 *
 * clock_gettime where POSIX gives it, C11's timespec_get where that is all
 * there is, else time(). Windows takes timespec_get: dtime.h names
 * CLOCK_REALTIME there for its own d_clock_gettime, and the Microsoft runtime
 * has no clock_gettime.
 */
static
uint64_t
d_internal_log_now(
    void* _context
)
{
    (void)_context;

#if defined(CLOCK_REALTIME) && !defined(_WIN32)
    {
        struct timespec now = { 0 };

        // the realtime clock, in nanoseconds
        if (clock_gettime(CLOCK_REALTIME,
                          &now) == 0)
        {
            return (uint64_t)now.tv_sec * 1000000000u +
                   (uint64_t)now.tv_nsec;
        }
    }
#elif defined(TIME_UTC)
    {
        struct timespec now = { 0 };

        // else the C11 clock, in nanoseconds
        if (timespec_get(&now,
                         TIME_UTC) == TIME_UTC)
        {
            return (uint64_t)now.tv_sec * 1000000000u +
                   (uint64_t)now.tv_nsec;
        }
    }
#endif

    return (uint64_t)time(NULL) * 1000000000u;
}

/**
 * @brief The time now, by the program's clock where it set one.
 *
 * @return the time, in nanoseconds since 1970.
 */
static
uint64_t
d_internal_log_clock_now(void)
{
    return (dj_internal_log.clock != NULL)
               ? dj_internal_log.clock(dj_internal_log.clock_context)
               : d_internal_log_now(NULL);
}

#if D_CFG_LOG_THREADSAFE
/**
 * @brief Makes the lock, once, through d_call_once.
 *
 * Two threads that log first at the same moment make one lock between them. It
 * lasts as long as the program.
 */
static
void
d_internal_log_lock_make(void)
{
    dj_internal_log.lock_ready = (d_mutex_init(&dj_internal_log.lock) == 0)
                                    ? 1 : -1;

    return;
}
#endif

#if D_CFG_LOG_THREADSAFE

/**
 * @brief Takes the lock around the writer and its stream, where it is built.
 *
 * The lock is made on first use; where it could not be made, records are
 * written without it.
 */
static
void
d_internal_log_lock(void)
{
    d_call_once(&dj_internal_log_once,
                d_internal_log_lock_make);

    // the lock is taken only where it could be made
    if (dj_internal_log.lock_ready == 1)
    {
        (void)d_mutex_lock(&dj_internal_log.lock);
    }

    return;
}

#else

/**
 * @brief Takes no lock: the log is not built thread-safe.
 */
static
void
d_internal_log_lock(void)
{
    return;
}

#endif  // D_CFG_LOG_THREADSAFE

#if D_CFG_LOG_THREADSAFE

/**
 * @brief Lets go of the lock d_internal_log_lock took.
 */
static
void
d_internal_log_unlock(void)
{
    // the lock is let go only where it could be made
    if (dj_internal_log.lock_ready == 1)
    {
        (void)d_mutex_unlock(&dj_internal_log.lock);
    }

    return;
}

#else

/**
 * @brief Lets go of no lock: the log is not built thread-safe.
 */
static
void
d_internal_log_unlock(void)
{
    return;
}

#endif  // D_CFG_LOG_THREADSAFE

/**
 * @brief Closes the log's own stream: flushed, and a file it opened closed.
 */
static
void
d_internal_log_close_own(void)
{
    // an open stream is flushed, and closed when it is a file
    if (dj_internal_log.own_open != 0)
    {
        if (dj_internal_log.own_file != 0)
        {
            (void)d_ostream_close(&dj_internal_log.own_os);
        }
        else
        {
            (void)d_ostream_flush(&dj_internal_log.own_os);
        }
    }

    dj_internal_log.own_open = 0;
    dj_internal_log.own_file = 0;
    dj_internal_log.none     = 0;

    return;
}

#if D_INTERNAL_LOG_OPTIONS

/**
 * @brief Where the log's own stream goes: log.destination, else stderr.
 *
 * @return the destination's text.
 */
static
const char*
d_internal_log_destination(void)
{
    const char* const text = d_internal_log_text(D_LOG_VAR_DESTINATION);

    return (text != NULL) ? text : "stderr";
}

#else

/**
 * @brief Where the log's own stream goes, with no options built: stderr.
 *
 * @return "stderr".
 */
static
const char*
d_internal_log_destination(void)
{
    return "stderr";
}

#endif  // D_INTERNAL_LOG_OPTIONS

/**
 * @brief Opens the log's own stream as log.destination says: standard error,
 *        none, or a file, appended to.
 *
 * @return 0; -1 when a file could not be opened, which leaves standard error.
 */
static
int
d_internal_log_open_own(void)
{
    const char* destination = d_internal_log_destination();
    int         failed      = 0;

    d_internal_log_close_own();

    // a destination of "none" writes nothing
    if (strcmp(destination,
               "none") == 0)
    {
        dj_internal_log.none = 1;

        return 0;
    }

    // anything but stderr is a file, appended to
    if ( (strcmp(destination,
                 "stderr") != 0) &&
         (destination[0] != '\0') )
    {
        if (d_ostream_open_file(&dj_internal_log.own_os,
                                destination,
                                1) != 0)
        {
            dj_internal_log.own_file = 1;
        }
        else
        {
            failed = -1;
        }
    }

    // stderr, or a file that would not open
    if (dj_internal_log.own_file == 0)
    {
        (void)d_ostream_init_console(&dj_internal_log.own_os,
                                     &dj_internal_log.console,
                                     D_OSTREAM_CONSOLE_ERR,
                                     0);
    }

#if D_CFG_LOG_BUFFER > 0
    (void)d_ostream_set_buffer(&dj_internal_log.own_os,
                               dj_internal_log.buffer,
                               (size_t)D_CFG_LOG_BUFFER);
#endif
    dj_internal_log.own_open = 1;

    return failed;
}

/**
 * @brief Where a record goes: the program's stream, else the log's own, opened
 *        on first use.
 *
 * @return the stream; null for none.
 */
static
struct dj_ostream*
d_internal_log_stream(void)
{
    // a stream the program set comes first
    if (dj_internal_log.program_os != NULL)
    {
        return dj_internal_log.program_os;
    }

    // else the log's own, opened on first use
    if ( (dj_internal_log.own_open == 0) &&
         (dj_internal_log.none == 0) )
    {
        (void)d_internal_log_open_own();
    }

    return (dj_internal_log.none != 0) ? NULL : &dj_internal_log.own_os;
}

/**
 * @brief The writer: the program's, else the one log.format names.
 *
 * @param[in] _format  log.format, D_LOG_FORMAT_*.
 * @return the writer; null where the build leaves that format out
 *         (D_CFG_LOG_FORMATS).
 */
static
const struct dj_log_writer*
d_internal_log_writer(
    uint32_t _format
)
{
    // a writer the program set comes first
    if (dj_internal_log.writer != NULL)
    {
        return dj_internal_log.writer;
    }

    return (_format == D_LOG_FORMAT_JSON) ? d_log_writer_json()
         : (_format == D_LOG_FORMAT_OTLP) ? d_log_writer_otlp()
                                          : d_log_writer_text();
}

#if (D_CFG_LOG_LEVELS >= 3) && D_INTERNAL_LOG_OPTIONS

/**
 * @brief Adds the levels log.levels names: name=severity pairs joined by ','.
 *
 * The names are copied into the log's own storage, since the djin's text may
 * move.
 */
static
void
d_internal_log_levels_from_text(void)
{
    static char   names[D_CFG_LOG_LEVELS_MAX][24];
    static size_t used;
    const char*   at = d_internal_log_text(D_LOG_VAR_LEVELS);

    // each name=severity pair, while the copies have room
    while ( (at != NULL) &&
            (*at != '\0') &&
            (used < sizeof(names) /
                    sizeof(names[0])) )
    {
        const char* const end    = strchr(at,
                                          ',');
        const size_t      size   = (end != NULL) ? (size_t)(end - at)
                                                 : strlen(at);
        const char* const equals = (const char*)memchr(at,
                                                       '=',
                                                       size);

        // a pair with an = and a name that fits is copied
        if ( (equals != NULL) &&
             ((size_t)(equals - at) < sizeof(names[0])) )
        {
            const size_t name = (size_t)(equals - at);

            memcpy(names[used],
                   at,
                   name);
            names[used][name] = '\0';

            if (d_log_level_add(names[used],
                                d_log_level_find(equals + 1,
                                                 size - name - 1u)) == 0)
            {
                ++used;
            }
        }

        at = (end != NULL) ? end + 1 : NULL;
    }

    return;
}

#else

/**
 * @brief Adds no levels from log.levels: added levels, or the log's options,
 *        are not built.
 */
static
void
d_internal_log_levels_from_text(void)
{
    return;
}

#endif  // (D_CFG_LOG_LEVELS >= 3) && D_INTERNAL_LOG_OPTIONS

/*
d_log_init
  The tables below the log are added, log.levels read and the log's own stream
opened, under the lock; then the cache is made, so the program's threads only
read it.
*/
int
d_log_init(void)
{
#if D_CFG_LOG_CODES_BELOW
    // a program without the registry still finds their codes
    (void)d_log_codes_add();
#endif

    d_internal_log_lock();
    d_internal_log_levels_from_text();
    int failed = d_internal_log_open_own();
    dj_internal_log.generation = 0u;
    d_internal_log_unlock();

    // the cache made now, so threads that log afterwards only read it
    d_internal_log_refresh();

    return failed;
}

/*
d_log_shutdown
  The log's own stream is closed under the lock; a program's stream is left to
the program.
*/
void
d_log_shutdown(void)
{
    d_internal_log_lock();
    d_internal_log_close_own();
    d_internal_log_unlock();

    return;
}

/*
d_log_set_stream
  The stream is swapped under the lock, so no record is cut in two.
*/
void
d_log_set_stream(
    struct dj_ostream* _os
)
{
    d_internal_log_lock();
    dj_internal_log.program_os = _os;
    d_internal_log_unlock();

    return;
}

/*
d_log_set_writer
  The writer and its context are swapped together under the lock.
*/
void
d_log_set_writer(
    const struct dj_log_writer* _writer,
    void*                       _context
)
{
    d_internal_log_lock();
    dj_internal_log.writer         = _writer;
    dj_internal_log.writer_context = _context;
    d_internal_log_unlock();

    return;
}

/*
d_log_set_clock
  Set before the program's threads start; the clock is read without the lock.
*/
void
d_log_set_clock(
    fn_log_clock _clock,
    void*        _context
)
{
    dj_internal_log.clock         = _clock;
    dj_internal_log.clock_context = _context;

    return;
}

/*
d_log_failures
  The count d_log_close keeps, read as it stands.
*/
uint64_t
d_log_failures(void)
{
    return dj_internal_log.failures;
}


//==============================================================================
// 6.  RECORDS
//==============================================================================

/**
 * @brief The cache's slot for a code's module, made again first if the
 *        settings moved.
 *
 * @param[in] _code  the code.
 * @return the slot.
 */
static
const struct dj_internal_log_cache*
d_internal_log_cache_of(
    const struct dj_log_code* _code
)
{
    size_t slot = 0u;

    // the first cache made once, so threads that log first at the same
    // moment, before d_log_init, do not race to make it
#if D_CFG_LOG_THREADSAFE
    d_call_once(&dj_internal_log_cache_once,
                d_internal_log_refresh);
#endif
    d_internal_log_refresh();
    (void)d_internal_log_scope_of(_code->module,
                                  &slot);

    return &dj_internal_log.cache[slot];
}

#if D_CFG_LOG_ENABLED && (D_CFG_LOG_LEVELS == 0)

/*
d_log_wants
  With D_CFG_LOG_LEVELS 0 every record of a grade the log knows is wanted.
*/
int
d_log_wants(
    const struct dj_log_code* _code,
    uint32_t                  _severity
)
{
    (void)_severity;

    // a code without a grade the log knows is never wanted
    if ( (_code == NULL) ||
         (_code->grade >= (uint16_t)D_LOG_GRADE_COUNT) )
    {
        return 0;
    }

    return 1;
}

#elif D_CFG_LOG_ENABLED

#if (D_CFG_LOG_LEVEL_MIN > 0)

/**
 * @brief Whether a severity is below the least level built.
 *
 * @param[in] _severity  the severity.
 * @return 1 when below D_CFG_LOG_LEVEL_MIN, 0 otherwise.
 */
static
int
d_internal_log_below_floor(
    uint32_t _severity
)
{
    return (_severity < (uint32_t)D_CFG_LOG_LEVEL_MIN) ? 1 : 0;
}

#else

/**
 * @brief Whether a severity is below the least level built, where none is
 *        set: never.
 *
 * @param[in] _severity  the severity, unused.
 * @return 0.
 */
static
int
d_internal_log_below_floor(
    uint32_t _severity
)
{
    (void)_severity;

    return 0;
}

#endif  // D_CFG_LOG_LEVEL_MIN

/*
d_log_wants
  The code's grade gives the severity when none is asked; then one comparison
with the cached threshold for its module, below D_CFG_LOG_LEVEL_MIN never true.
*/
int
d_log_wants(
    const struct dj_log_code* _code,
    uint32_t                  _severity
)
{
    // a code without a grade the log knows is never wanted
    if ( (_code == NULL) ||
         (_code->grade >= (uint16_t)D_LOG_GRADE_COUNT) )
    {
        return 0;
    }

    const struct dj_internal_log_cache* const cache =
        d_internal_log_cache_of(_code);

    // with no severity asked, the code's grade gives it
    if (_severity == 0u)
    {
        _severity = cache->grades[_code->grade];
    }

    // below the least level built, nothing is wanted
    if (d_internal_log_below_floor(_severity) != 0)
    {
        return 0;
    }

    return (_severity >= (uint32_t)cache->threshold) ? 1 : 0;
}

#else

/*
d_log_wants
  With the log off, no record is wanted.
*/
int
d_log_wants(
    const struct dj_log_code* _code,
    uint32_t                  _severity
)
{
    (void)_code;
    (void)_severity;

    return 0;
}

#endif  // D_CFG_LOG_ENABLED

/*
d_log_open
  A record wanted is opened on the caller's stack: its code, severity and time,
and desc's collecting machine over its items, as many as log.facts_max allows
and nested as deep as log.depth_max, each read for the code's module.
*/
int
d_log_open(
    struct dj_log_record*     _record,
    const struct dj_log_code* _code,
    uint32_t                  _severity
)
{
    size_t facts = (size_t)D_CFG_LOG_FACTS_MAX;
    size_t depth = (size_t)D_CFG_LOG_DEPTH_MAX;

    if (_record == NULL)
    {
        return 0;
    }

    _record->open = 0u;

    // a record nobody wants is not opened
    if (d_log_wants(_code,
                    _severity) == 0)
    {
        return 0;
    }

#if D_INTERNAL_LOG_OPTIONS
    {
        size_t         slot = 0u;
        const uint32_t scope = d_internal_log_scope_of(_code->module,
                                                       &slot);

        facts = (size_t)d_internal_log_int(scope,
                                           D_LOG_VAR_FACTS_MAX);
        depth = (size_t)d_internal_log_int(scope,
                                           D_LOG_VAR_DEPTH_MAX);
    }
#endif

    _record->code     = _code;
    _record->severity = (_severity != 0u)
                            ? _severity
                            : d_internal_log_cache_of(_code)
                                  ->grades[_code->grade];
    _record->open     = 1u;
    _record->time     = d_internal_log_clock_now();
    d_desc_collect_init(&_record->collected,
                        _record->items,
                        (facts < (size_t)D_CFG_LOG_FACTS_MAX)
                            ? facts : (size_t)D_CFG_LOG_FACTS_MAX);
    d_desc_sink_init(&_record->sink,
                     d_desc_collect_machine(),
                     &_record->collected);
    _record->sink.max_depth = (uint32_t)depth;

    return 1;
}

/*
d_log_sink
  The record's sink while it is open.
*/
struct dj_desc_sink*
d_log_sink(
    struct dj_log_record* _record
)
{
    return ( (_record != NULL) &&
             (_record->open != 0u) ) ? &_record->sink
                                                          : NULL;
}

// dj_internal_log_fields
//   struct: a body's fields: the code's list of fact names, and the facts.
struct dj_internal_log_fields
{
    const char*                         names;  // "(host, timeout_ms)"
    const struct dj_desc_collect_state* facts;
};

/**
 * @brief The i-th name of a list "(a, b, c)": where it starts and its length.
 *
 * @param[in]  _names  the list, as a code writes its facts.
 * @param[in]  _index  the place, from 0.
 * @param[out] _start  where the name starts.
 * @return its length; 0 when there is none.
 */
static
size_t
d_internal_log_name_at(
    const char*  _names,
    uint32_t     _index,
    const char** _start
)
{
    const char* at = _names;
    uint32_t    index = 0u;

    // the names in the field list, one at a time
    while ( (at != NULL) &&
            (*at != '\0') )
    {
        size_t size = 0u;

        // skip the list's punctuation
        while ( (*at == '(') ||
                (*at == ',') ||
                (*at == ' ') ||
                (*at == ')') )
        {
            ++at;
        }

        while ( (at[size] != '\0') &&
                (at[size] != ',') &&
                (at[size] != ' ') &&
                (at[size] != ')') )
        {
            ++size;
        }

        if (size == 0u)
        {
            return 0u;
        }

        if (index == _index)
        {
            *_start = at;

            return size;
        }

        at += size;
        ++index;
    }

    return 0u;
}

/**
 * @brief A template's field: its place in the code's list of facts.
 *
 * @param[in] _context  the fields, struct dj_internal_log_fields.
 * @param[in] _name     the field's name.
 * @param[in] _size     its length.
 * @return the place, from 0; -1 for a name the list lacks.
 */
static
int32_t
d_internal_log_lookup(
    void*       _context,
    const char* _name,
    size_t      _size
)
{
    const struct dj_internal_log_fields* const fields =
        (const struct dj_internal_log_fields*)_context;
    const char* start = NULL;
    size_t      size = 0u;

    // the field's index, by its name
    for (uint32_t index = 0u;
         (size = d_internal_log_name_at(fields->names,
                                        index,
                                        &start)) != 0u;
         ++index)
    {
        if ( (size == _size) &&
             (memcmp(start,
                     _name,
                     size) == 0) )
        {
            return (int32_t)index;
        }
    }

    return -1;
}

/**
 * @brief A field's value: the record's fact of that key, at the top level.
 *
 * @param[in]  _context  the fields, struct dj_internal_log_fields.
 * @param[in]  _field    the field's place in the code's list.
 * @param[out] _value    the value; none for a fact the record lacks.
 * @return 1: every field resolves, to none where the record lacks its fact.
 */
static
int32_t
d_internal_log_resolve(
    void*                    _context,
    uint32_t                 _field,
    struct dj_ostream_value* _value
)
{
    const struct dj_internal_log_fields* const fields =
        (const struct dj_internal_log_fields*)_context;
    const char*  start = NULL;
    const size_t size  = d_internal_log_name_at(fields->names,
                                                _field,
                                                &start);

    *_value = d_ostream_value_none();

    // the record's facts at the top level, by key
    for (size_t index = 0u;
         ( (size != 0u) &&
           (index < fields->facts->count) );
         ++index)
    {
        const struct dj_desc_item* const item = &fields->facts->items[index];

        if ( (item->kind == D_DESC_ITEM_FACT) &&
             (item->fact.depth == 0u) &&
             (item->fact.key != NULL) &&
             (strlen(item->fact.key) == size) &&
             (memcmp(item->fact.key,
                     start,
                     size) == 0) )
        {
            *_value = item->fact.value;
            break;
        }
    }

    return 1;
}

/**
 * @brief The body: the code's template written from the record's facts.
 *
 * @param[in]  _record    the record.
 * @param[out] _body      the text, NUL-terminated.
 * @param[in]  _capacity  the body's room.
 * @return its length.
 *
 * Text too long is cut where a character starts; a template that does not
 * compile is written as it is.
 */
static
size_t
d_internal_log_body(
    const struct dj_log_record* _record,
    char*                       _body,
    size_t                      _capacity
)
{
    struct dj_ostream_template_op    ops[D_CFG_LOG_TEMPLATE_OPS] = { 0 };
    struct dj_ostream_template       compiled = { 0 };
    struct dj_ostream_template_error error = { 0 };
    struct dj_internal_log_fields    fields = { 0 };
    struct dj_ostream                os = { 0 };
    struct dj_ostream_fixed          fixed = { 0 };

    // a code without text has an empty body
    if (_record->code->text == NULL)
    {
        _body[0] = '\0';

        return 0u;
    }

    fields.names = _record->code->facts;
    fields.facts = &_record->collected;
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               _body,
                               _capacity,
                               1);

    if (d_ostream_template_compile(&compiled,
                                   ops,
                                   (size_t)D_CFG_LOG_TEMPLATE_OPS,
                                   _record->code->text,
                                   d_internal_log_lookup,
                                   &fields,
                                   &error) == (int32_t)D_OSTREAM_TEMPLATE_OK)
    {
        (void)d_ostream_template_render(&os,
                                        &compiled,
                                        d_internal_log_resolve,
                                        &fields);
    }
    else
    {
        (void)d_ostream_write_cstr(&os,
                                   _record->code->text);
    }

    (void)d_ostream_close(&os);
    size_t size = d_ostream_fixed_length(&fixed);

    // a cut never falls inside a character: a last one left short goes
    if ( (d_ostream_fixed_truncated(&fixed) != 0) &&
         (size > 0u) )
    {
        size_t               lead = size - 1u;
        const unsigned char* text = (const unsigned char*)_body;

        // back to a character's lead byte, not into one
        while ( (lead > 0u) &&
                ((text[lead] & 0xC0u) == 0x80u) )
        {
            --lead;
        }

        // a character cut short by the body's end is dropped whole
        if ( (size - lead) < ( ((text[lead] & 0xE0u) == 0xC0u) ? 2u
                             : ((text[lead] & 0xF0u) == 0xE0u) ? 3u
                             : ((text[lead] & 0xF8u) == 0xF0u) ? 4u : 1u ) )
        {
            size = lead;
        }

        _body[size] = '\0';
    }

    return size;
}

/*
d_log_module_check
  Each code's template is compiled against its list of facts, as a record would
compile it, into a table on the stack; the first that fails stops the walk.
*/
int32_t
d_log_module_check(
    const struct dj_log_module*       _module,
    const struct dj_log_code**        _bad,
    struct dj_ostream_template_error* _error
)
{
    struct dj_ostream_template_op    ops[D_CFG_LOG_TEMPLATE_OPS] = { 0 };
    struct dj_ostream_template       compiled = { 0 };
    struct dj_ostream_template_error error = { 0 };
    struct dj_internal_log_fields    fields = { 0 };
    int32_t                          status = 0;

    if (_bad != NULL)
    {
        *_bad = NULL;
    }

    if ( (_module == NULL) ||
         ( (_module->codes == NULL) &&
           (_module->count != 0u) ) )
    {
        return (int32_t)D_OSTREAM_TEMPLATE_INVALID;
    }

    fields.facts = NULL;

    for (size_t index = 0u; index < _module->count; ++index)
    {
        const struct dj_log_code* const code = _module->codes[index];

        if (code == NULL)
        {
            return (int32_t)D_OSTREAM_TEMPLATE_INVALID;
        }

        if (code->text == NULL)
        {
            continue;
        }

        fields.names = code->facts;
        status       = d_ostream_template_compile(
                           &compiled,
                           ops,
                           (size_t)D_CFG_LOG_TEMPLATE_OPS,
                           code->text,
                           d_internal_log_lookup,
                           &fields,
                           &error);

        if (status != (int32_t)D_OSTREAM_TEMPLATE_OK)
        {
            if (_bad != NULL)
            {
                *_bad = code;
            }

            if (_error != NULL)
            {
                *_error = error;
            }

            return status;
        }
    }

    return (int32_t)D_OSTREAM_TEMPLATE_OK;
}

/**
 * @brief Rounds each finite real fact to log.real_digits significant digits,
 *        before any writer sees it, so every format writes the same value.
 *
 * @param[in,out] _facts   the record's facts.
 * @param[in]     _digits  the digits; 0 keeps them whole.
 *
 * snprintf and strtod read one decimal point, the locale's, so the text
 * between them reads back as written.
 */
static
void
d_internal_log_round_reals(
    struct dj_desc_collect_state* _facts,
    uint32_t                      _digits
)
{
    char   text[40] = { 0 };

    if ( (_digits == 0u) ||
         (_digits > 17u) )
    {
        return;
    }

    for (size_t index = 0u; index < _facts->count; ++index)
    {
        struct dj_ostream_value* const value =
            &_facts->items[index].fact.value;

        // NaN and the infinities have no digits to round: x - x is NaN
        if ( (value->kind == (int32_t)D_OSTREAM_VALUE_REAL) &&
             ((value->real - value->real) == 0.0) )
        {
            (void)snprintf(text,
                           sizeof(text),
                           "%.*e",
                           (int)_digits - 1,
                           value->real);
            value->real = strtod(text,
                                 NULL);
        }
    }

    return;
}

/**
 * @brief What a record's JSON does with invalid UTF-8.
 *
 * @param[in] _settings  the record's settings.
 * @param[in] _os        the stream.
 * @return D_OSTREAM_UTF8_*: the setting's choice; else the stream's; else the
 *         build's (the log's decision 52).
 */
static
int32_t
d_internal_log_utf8(
    const struct dj_log_settings* _settings,
    const struct dj_ostream*      _os
)
{
    if (_settings->json_utf8 == D_LOG_JSON_UTF8_REPLACE)
    {
        return D_OSTREAM_UTF8_REPLACE;
    }

    if (_settings->json_utf8 == D_LOG_JSON_UTF8_REFUSE)
    {
        return D_OSTREAM_UTF8_REFUSE;
    }

    int32_t stream = d_ostream_utf8(_os);

    if (stream != 0)
    {
        return stream;
    }

    return (D_CFG_OSTREAM_TEMPLATE_UTF8 == D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE)
               ? D_OSTREAM_UTF8_REFUSE
               : D_OSTREAM_UTF8_REPLACE;
}

/**
 * @brief Whether one of the log's own writers would refuse a record for
 *        invalid UTF-8.
 *
 * @param[in] _writer  the writer.
 * @param[in] _entry   the record.
 * @return 1 when it would, 0 otherwise.
 *
 * The record is written first to a stream that only counts and refuses, so a
 * refusal fails that stream and not the log's.
 */
static
int
d_internal_log_refused(
    const struct dj_log_writer* _writer,
    const struct dj_log_entry*  _entry
)
{
    struct dj_ostream       dry = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    (void)d_ostream_init_fixed(&dry,
                               &fixed,
                               NULL,
                               0u,
                               0);
    (void)d_ostream_set_utf8(&dry,
                             D_OSTREAM_UTF8_REFUSE);
    (void)_writer->record(dj_internal_log.writer_context,
                          &dry,
                          _entry);
    int refused = ( (d_ostream_status(&dry) == (int32_t)D_OSTREAM_INVALID) &&
                    (d_ostream_last_errno(&dry) == EILSEQ) ) ? 1 : 0;
    (void)d_ostream_close(&dry);

    return refused;
}

/**
 * @brief Writes a record through its writer, and flushes.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _writer  the writer.
 * @param[in]     _entry   the record.
 * @return 1 for a failure, a refusal included; 0 otherwise.
 *
 * Under log.json_utf8's own choice the stream takes it for the record and gets
 * its own back after. A record one of the log's own JSON writers would refuse
 * is not written at all, so the stream can take the next; a program's writer
 * meets the stream's rule (d_log_set_writer).
 */
static
int
d_internal_log_write(
    struct dj_ostream*          _os,
    const struct dj_log_writer* _writer,
    const struct dj_log_entry*  _entry
)
{
    const int32_t policy = d_internal_log_utf8(_entry->settings,
                                               _os);
    const int32_t kept   = d_ostream_utf8(_os);
    const int     own    = (_entry->settings->json_utf8 !=
                            D_LOG_JSON_UTF8_STREAM) ? 1 : 0;

    if ( (policy == D_OSTREAM_UTF8_REFUSE) &&
         (dj_internal_log.writer == NULL) &&
         (_entry->settings->format != D_LOG_FORMAT_TEXT) &&
         (d_internal_log_refused(_writer,
                                 _entry) != 0) )
    {
        return 1;
    }

    if (own != 0)
    {
        (void)d_ostream_set_utf8(_os,
                                 policy);
    }

    (void)_writer->record(dj_internal_log.writer_context,
                          _os,
                          _entry);
    (void)((_writer->flush != NULL)
               ? _writer->flush(dj_internal_log.writer_context,
                                _os)
               : d_ostream_flush(_os));

    if (own != 0)
    {
        (void)d_ostream_set_utf8(_os,
                                 kept);
    }

    return (d_ostream_is_ok(_os) == 0) ? 1 : 0;
}

/*
d_log_close
  The settings are read for the code's module, the reals rounded and the body
written on the stack; then, under the lock, the record goes through the writer
to the stream. A failure is counted (d_log_failures).
*/
int
d_log_close(
    struct dj_log_record* _record
)
{
    char                        body[D_CFG_LOG_BODY_MAX] = { 0 };
    struct dj_log_settings      settings = { 0 };
    struct dj_log_entry         entry = { 0 };
    int                         failed = 0;

    if ( (_record == NULL) ||
         (_record->open == 0u) )
    {
        return 0;
    }

    _record->open = 0u;
    d_log_settings(&settings,
                   _record->code->module);
    d_internal_log_round_reals(&_record->collected,
                               settings.real_digits);
    entry.code      = _record->code;
    entry.severity  = _record->severity;
    entry.level     = d_log_level_name(_record->severity);
    entry.time      = _record->time;
    entry.observed  = (settings.observed_time != 0u)
                          ? d_internal_log_clock_now()
                          : entry.time;
    entry.body_size = d_internal_log_body(_record,
                                          body,
                                          sizeof(body));
    entry.body      = body;
    entry.facts     = &_record->collected;
    entry.dropped   = _record->collected.dropped;
    entry.settings  = &settings;

    d_internal_log_lock();
    struct dj_ostream* os = d_internal_log_stream();
    const struct dj_log_writer* writer = d_internal_log_writer(settings.format);

    if ( (os != NULL) &&
         (writer != NULL) &&
         (writer->record != NULL) &&
         (d_internal_log_write(os,
                               writer,
                               &entry) != 0) )
    {
        ++dj_internal_log.failures;
        failed = 1;
    }

    d_internal_log_unlock();

    return failed;
}

/*
d_log_emit
  d_log_open, each fact through the record's sink, and d_log_close.
*/
int
d_log_emit(
    const struct dj_log_code*  _code,
    uint32_t                   _severity,
    const struct dj_desc_fact* _facts,
    size_t                     _count
)
{
    struct dj_log_record record = { 0 };

    if (d_log_open(&record,
                   _code,
                   _severity) == 0)
    {
        return 0;
    }

    for (size_t index = 0u;
         ( (_facts != NULL) &&
           (index < _count) );
         ++index)
    {
        (void)d_desc_emit(&record.sink,
                          _facts[index].key,
                          _facts[index].label,
                          _facts[index].value,
                          _facts[index].layer,
                          _facts[index].importance,
                          _facts[index].truth);
    }

    return d_log_close(&record);
}

#endif  // RE_STD_HAS_INT64
