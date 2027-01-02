/*******************************************************************************
* djinterp [log]                                           log_contracts_tests.c
*
*   The log's contracts, in DTest's C face. log.h: a level's severity by
* name or number and its name, and a level added where the build has no
* registry; a code's event key, named and by number, the most negative
* number among them; OpenTelemetry's name for a fact, by a key that need not
* end in a NUL; a module registered, found, refused and checked; records
* opened, given facts and closed, a null code and a record never opened
* among them; a body longer than its room, cut where a character starts;
* failures counted when the destination does not take a record whole; and
* each kind of value the OTLP writer writes, an integer past int64's range
* among them. log_options.h: the djin, its
* registration in a registry of the suite's own, and the settings read.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/log/log_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./log_contracts_tests.h"  // corresponding header

// std
#include <math.h>     // INFINITY, NAN
#include <stdbool.h>  // bool
#include <stdio.h>    // printf
#include <string.h>   // memset, strcmp, strstr
// djinterp
#include "../../../../inc/djinterp/c/log/log.h"  // under test
#include "../../../../inc/djinterp/c/event/event_common.h"          // the keys
#include "../../../../inc/djinterp/c/event/event_options.h"         // key_check
#include "../../../../inc/djinterp/c/option/option_env_registry.h"  // djins
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"        // streams


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_LC_CODES
//   table: the suite's module: a code with facts and one without.
#define D_TESTS_LC_CODES(X, m)                                                 \
    X(m, 5, said, RESOURCE_BUDGET, FAILED, "{host} said {what}",              \
      (host, what))                                                           \
    X(m, -2, quiet, NONE, OK, "nothing to say", ())

// D_TESTS_LC_NAMES
//   table: OpenTelemetry's names for one of the module's facts.
#define D_TESTS_LC_NAMES(X, m)                                                 \
    X(m, host, "server.address")

// D_TESTS_LC_TWICE_NAMES
//   x-macro: one key named twice, a row each: X(m, key, name).
#define D_TESTS_LC_TWICE_NAMES(X, m)                                           \
    X(m, host, "server.address")                                               \
    X(m, host, "server.other")

// D_TESTS_LC_EMPTY_NAMES
//   table: a key with an empty name.
#define D_TESTS_LC_EMPTY_NAMES(X, m)                                           \
    X(m, host, "")

D_LOG_CODES_DECLARE(tlc,
                    D_TESTS_LC_CODES)
D_LOG_CODES_DEFINE_NAMED(tlc,
                         "t.lc",
                         D_TESTS_LC_CODES,
                         D_TESTS_LC_NAMES)
D_LOG_CODES_DECLARE(tlc_twice,
                    D_TESTS_LC_CODES)
D_LOG_CODES_DEFINE_NAMED(tlc_twice,
                         "t.lc_twice",
                         D_TESTS_LC_CODES,
                         D_TESTS_LC_TWICE_NAMES)
D_LOG_CODES_DECLARE(tlc_empty,
                    D_TESTS_LC_CODES)
D_LOG_CODES_DEFINE_NAMED(tlc_empty,
                         "t.lc_empty",
                         D_TESTS_LC_CODES,
                         D_TESTS_LC_EMPTY_NAMES)

#if D_CFG_LOG_CODES
// dj_internal_lc_twin
//   variable: a module of another name, one of whose codes has the full name,
// and so the key, of the first one's: "t" and "lc.said".
extern const struct dj_msg_module dj_internal_lc_twin;

static const struct dj_msg_code dj_internal_lc_twin_code =
{
    &dj_internal_lc_twin, "lc.said", "said again", NULL, 9, 0u, 0u
};

static const struct dj_msg_code* const dj_internal_lc_twin_codes[] =
{
    &dj_internal_lc_twin_code
};

const struct dj_msg_module dj_internal_lc_twin =
{
    "t", dj_internal_lc_twin_codes, 1u, NULL, 0u
};
#endif

// D_TESTS_LC_SAID
//   constant: how a text record names the code said: by name where names
// are built, else by number.
#if D_CFG_LOG_CODES
    #define D_TESTS_LC_SAID  "t.lc.said"
#else
    #define D_TESTS_LC_SAID  "t.lc:5"
#endif

// D_TESTS_LC_TIME
//   constant: the fixed clock's time, 2025-11-13T15:04:05.123456789Z.
#define D_TESTS_LC_TIME  ((uint64_t)1763046245u * 1000000000u + 123456789u)

// dj_tests_lc_out
//   struct: the log's destination: a fixed stream over a buffer.
struct dj_tests_lc_out
{
    char                    text[8192];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
};

static struct dj_tests_lc_out dj_internal_lc_out;

// dj_tests_lc_seen
//   struct: what the suite's own writer last saw of a record.
struct dj_tests_lc_seen
{
    char   body[D_CFG_LOG_BODY_MAX + 1];
    size_t body_size;
    int    records;
};

static struct dj_tests_lc_seen dj_internal_lc_seen;

/**
 * @brief The fixed clock.
 *
 * @param[in] _context  unused.
 * @return the fixed time.
 */
static
uint64_t
d_internal_lc_clock(
    void* _context
)
{
    (void)_context;

    return D_TESTS_LC_TIME;
}

/**
 * @brief The suite's writer: keeps the record's body.
 *
 * @param[in] _context  unused.
 * @param[in] _os       the stream; unused.
 * @param[in] _entry    the record.
 * @return 0.
 */
static
int
d_internal_lc_record(
    void*                       _context,
    struct dj_ostream*          _os,
    const struct dj_log_entry*  _entry
)
{
    size_t size = (_entry->body_size < D_CFG_LOG_BODY_MAX)
                      ? _entry->body_size
                      : (size_t)D_CFG_LOG_BODY_MAX;

    (void)_context;
    (void)_os;

    memset(dj_internal_lc_seen.body,
           0,
           sizeof(dj_internal_lc_seen.body));

    // the body as given, within the room the suite keeps
    for (size_t i = 0u; (_entry->body != NULL) && (i < size); ++i)
    {
        dj_internal_lc_seen.body[i] = _entry->body[i];
    }

    dj_internal_lc_seen.body_size = _entry->body_size;
    ++dj_internal_lc_seen.records;

    return 0;
}

static const struct dj_log_writer dj_internal_lc_writer =
{
    NULL,
    d_internal_lc_record,
    NULL,
    NULL
};

/**
 * @brief A destination that takes a number of bytes, then fails: each write
 *        past them is short.
 *
 * @param[in,out] _context  the bytes it still takes, a size_t.
 * @param[in]     _data     the bytes; unused.
 * @param[in]     _size     their count.
 * @return the bytes taken.
 */
static
size_t
d_internal_lc_failing(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    size_t* left  = (size_t*)_context;
    size_t  taken = (_size < *left) ? _size : *left;

    (void)_data;
    *left -= taken;

    return taken;
}

/**
 * @brief The log back to its defaults: settings unbound, the fixed clock, a
 *        destination of a given room.
 *
 * @param[in] _room  the destination's room in bytes, at most its buffer's.
 */
static
void
d_internal_lc_reset(
    size_t _room
)
{
    // the log's djin, where it is built, back to its defaults
    if (d_log_djin() != NULL)
    {
        d_option_env_clear(d_log_djin());
    }

    memset(dj_internal_lc_out.text,
           0,
           sizeof(dj_internal_lc_out.text));
    (void)d_ostream_init_fixed(&dj_internal_lc_out.os,
                               &dj_internal_lc_out.fixed,
                               dj_internal_lc_out.text,
                               _room,
                               1);
    d_log_set_stream(&dj_internal_lc_out.os);
    d_log_set_writer(NULL,
                     NULL);
    d_log_set_clock(d_internal_lc_clock,
                    NULL);

    return;
}

/**
 * @brief Whether what the log wrote holds a text; prints both when not.
 *
 * @param[in] _part  the text.
 * @return true when it does.
 */
static
bool
d_internal_lc_has(
    const char* _part
)
{
    (void)d_ostream_flush(&dj_internal_lc_out.os);

    if (strstr(dj_internal_lc_out.text,
               _part) != NULL)
    {
        return true;
    }

    printf("      wrote:   [%s]\n      lacking: [%s]\n",
           dj_internal_lc_out.text,
           _part);

    return false;
}

/**
 * @brief Whether a text is valid UTF-8, its last character whole.
 *
 * @param[in] _text  the bytes.
 * @param[in] _size  their count.
 * @return true when it is.
 */
static
bool
d_internal_lc_utf8(
    const char* _text,
    size_t      _size
)
{
    const unsigned char* text = (const unsigned char*)_text;
    size_t               at   = 0u;

    while (at < _size)
    {
        size_t need = ((text[at] & 0x80u) == 0x00u) ? 1u
                    : ((text[at] & 0xE0u) == 0xC0u) ? 2u
                    : ((text[at] & 0xF0u) == 0xE0u) ? 3u
                    : ((text[at] & 0xF8u) == 0xF0u) ? 4u : 0u;

        // a lead byte, then its continuation bytes, all within the text
        if ( (need == 0u) ||
             ((at + need) > _size) )
        {
            return false;
        }

        for (size_t k = 1u; k < need; ++k)
        {
            if ((text[at + k] & 0xC0u) != 0x80u)
            {
                return false;
            }
        }

        at += need;
    }

    return true;
}

#if !defined(D_INTERNAL_EVENT_KEY_HASH_STOCK)
/*
D_CFG_EVENT_KEY_HASH
  The hash a build of this suite names for its keys: Bernstein's, by 33, in
64 bits. event_common.h declares it.
*/
uint64_t
D_CFG_EVENT_KEY_HASH(
    uint64_t    _digest,
    const char* _text
)
{
    // every byte, in order
    for (size_t at = 0u; ( (_text != NULL) && (_text[at] != '\0') ); ++at)
    {
        _digest = (_digest * 33u) + (uint64_t)(unsigned char)_text[at];
    }

    return _digest;
}
#endif  // D_INTERNAL_EVENT_KEY_HASH_STOCK

/**
 * @brief A code's key as the header defines it: the build's hash, FNV-1a 64
 *        unless it names another, over the whole text.
 *
 * @param[in] _full  the full name, "t.lc.said" or "t.lc:5".
 * @return the key.
 */
static
uint64_t
d_internal_lc_key_of(
    const char* _full
)
{
    return D_CFG_EVENT_KEY_HASH(D_CFG_EVENT_KEY_BASIS,
                                _full);
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_lc_levels
  Levels.
  Tests the following:
  - a level found by name, ignoring case, and by a number, whose length need
    not reach a NUL; 0 for a name that is none, an empty one and a number
    past 24 among them
  - a severity's name is the level at it, or the nearest below it; "unset"
    below every level
  - a level added is refused where the build has no registry of its own
*/
static
void
d_tests_lc_levels(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "levels");
    (void)d_test_suite_describe(_suite,
                                "found by name or number; named; added");

    D_TEST_CHECK(_suite,
                 d_log_level_find("WARNING", 7u) ==
                 (uint32_t)D_MSG_LEVEL_WARNING);
    D_TEST_CHECK(_suite,
                 d_log_level_find("warnings", 7u) ==
                 (uint32_t)D_MSG_LEVEL_WARNING);
    D_TEST_CHECK(_suite,
                 d_log_level_find("warn", 4u) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("13", 2u) == 13u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("130", 2u) == 13u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("25", 2u) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("0", 1u) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("nonesuch", 8u) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_level_find("", 0u) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_level_find(NULL, 0u) == 0u);
    D_TEST_CHECK(_suite,
                 strcmp(d_log_level_name(0u), "unset") == 0);
    D_TEST_CHECK(_suite,
                 strcmp(d_log_level_name((uint32_t)D_MSG_LEVEL_WARNING + 1u),
                        "warning") == 0);
#if (D_CFG_LOG_LEVELS < 3)
    D_TEST_CHECK(_suite,
                 d_log_level_add("audit", 15u) == -1);
#endif

    return;
}

/*
d_tests_lc_keys
  Codes' event keys.
  Tests the following:
  - a named code's key is the build's hash over "module.name", taken in
    pieces as it is whole, and d_event_key_of_name's of it
  - a code without a name is keyed by its number, in decimal, after a ':':
    a negative number keeps its sign, the most negative among them
  - 0 for a null code, and for a code with no module
*/
static
void
d_tests_lc_keys(
    struct dj_test_suite* _suite
)
{
    struct dj_msg_code unnamed = { &dj_log_module_tlc, NULL, NULL, NULL, 207,
                                   0u, 0u };
    struct dj_msg_code orphan  = { NULL, "said", NULL, NULL, 5, 0u, 0u };

    (void)d_test_suite_test(_suite,
                            "codes' keys");
    (void)d_test_suite_describe(_suite,
                                "by full name, or by number without one");

#if D_CFG_LOG_CODES
    D_TEST_CHECK(_suite,
                 ( (d_log_code_key(&dj_log_code_tlc_said) ==
                    d_internal_lc_key_of("t.lc.said")) &&
                   (d_log_code_key(&dj_log_code_tlc_said) ==
                    d_event_key_of_name("t.lc.said")) ));
#endif
    D_TEST_CHECK(_suite,
                 d_log_code_key(&unnamed) == d_internal_lc_key_of("t.lc:207"));
    unnamed.number = -6;
    D_TEST_CHECK(_suite,
                 d_log_code_key(&unnamed) == d_internal_lc_key_of("t.lc:-6"));
    unnamed.number = 0;
    D_TEST_CHECK(_suite,
                 d_log_code_key(&unnamed) == d_internal_lc_key_of("t.lc:0"));
    unnamed.number = INT32_MIN;
    D_TEST_CHECK(_suite,
                 d_log_code_key(&unnamed) ==
                 d_internal_lc_key_of("t.lc:-2147483648"));
    unnamed.number = INT32_MAX;
    D_TEST_CHECK(_suite,
                 d_log_code_key(&unnamed) ==
                 d_internal_lc_key_of("t.lc:2147483647"));
    D_TEST_CHECK(_suite,
                 d_log_code_key(NULL) == 0u);
    D_TEST_CHECK(_suite,
                 d_log_code_key(&orphan) == 0u);

    return;
}

/*
d_tests_lc_modules
  Modules: registered, found, named and checked.
  Tests the following:
  - a module is registered once, and again is 0; a null table and a names
    table with a key twice or a name empty are -1
  - a code is found by its module's name, which need not end in a NUL, and
    its number; null for another number, another module or a name's prefix
  - OpenTelemetry's name for a fact, by a key that need not end in a NUL;
    null for a key unnamed, a null module or key, and a module naming none
  - a module's templates checked: OK and no bad code; INVALID for a null
    table; the outputs may be null
*/
static
void
d_tests_lc_modules(
    struct dj_test_suite* _suite
)
{
    const struct dj_msg_code*         bad   = &dj_log_code_tlc_said;
    struct dj_ostream_template_error  error;

    memset(&error,
           0,
           sizeof(error));
    (void)d_test_suite_test(_suite,
                            "modules");
    (void)d_test_suite_describe(_suite,
                                "registered, found, named and checked");

    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tlc) == 0);
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tlc) == 0);
    D_TEST_CHECK(_suite,
                 d_log_module_add(NULL) == -1);
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tlc_twice) == -1);
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tlc_empty) == -1);

    D_TEST_CHECK(_suite,
                 d_log_code_find("t.lcX", 4u, 5) == &dj_log_code_tlc_said);
    D_TEST_CHECK(_suite,
                 d_log_code_find("t.lc", 4u, -2) == &dj_log_code_tlc_quiet);
    D_TEST_CHECK(_suite,
                 d_log_code_find("t.lc", 4u, 6) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_code_find("t.l", 3u, 5) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_code_find("t.lc_twice", 10u, 5) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_code_find(NULL, 0u, 5) == NULL);

    D_TEST_CHECK(_suite,
                 ( (d_log_fact_otel_name(&dj_log_module_tlc,
                                         "hostname",
                                         4u) != NULL) &&
                   (strcmp(d_log_fact_otel_name(&dj_log_module_tlc,
                                                "hostname",
                                                4u),
                           "server.address") == 0) ));
    D_TEST_CHECK(_suite,
                 d_log_fact_otel_name(&dj_log_module_tlc,
                                      "hostname",
                                      8u) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_fact_otel_name(&dj_log_module_tlc,
                                      "what",
                                      4u) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_fact_otel_name(NULL,
                                      "host",
                                      4u) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_fact_otel_name(&dj_log_module_tlc,
                                      NULL,
                                      0u) == NULL);

    D_TEST_CHECK(_suite,
                 ( (d_log_module_check(&dj_log_module_tlc,
                                       &bad,
                                       &error) ==
                    (int32_t)D_OSTREAM_TEMPLATE_OK) &&
                   (bad == NULL) ));
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_tlc,
                                    NULL,
                                    NULL) == (int32_t)D_OSTREAM_TEMPLATE_OK);
    D_TEST_CHECK(_suite,
                 d_log_module_check(NULL,
                                    NULL,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_INVALID);

    return;
}

/*
d_tests_lc_records
  Records: opened, given facts and closed.
  Tests the following:
  - a null code is not wanted and does not open; a null record's sink, and
    a record's not opened, is null
  - a record opened is written whole by d_log_close, which returns 0: its
    body from its template where names are built, its fact where not
  - d_log_emit with no facts writes the record; with a null code, nothing
  - a record never opened is closed as nothing, and nothing is written
  - with no log built (D_CFG_LOG_ENABLED 0), nothing opens, nothing is
    written, and nothing fails
*/
static
void
d_tests_lc_records(
    struct dj_test_suite* _suite
)
{
    struct dj_log_record record;

    memset(&record,
           0,
           sizeof(record));
    (void)d_test_suite_test(_suite,
                            "records");
    (void)d_test_suite_describe(_suite,
                                "opened, given facts and closed");
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));

    D_TEST_CHECK(_suite,
                 d_log_wants(NULL, 0u) == 0);
    D_TEST_CHECK(_suite,
                 d_log_open(&record, NULL, 0u) == 0);
    D_TEST_CHECK(_suite,
                 d_log_sink(NULL) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_sink(&record) == NULL);

    // a record never opened: nothing to write
    D_TEST_CHECK(_suite,
                 d_log_close(&record) == 0);
    (void)d_ostream_flush(&dj_internal_lc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_lc_out.text[0] == '\0');

#if D_CFG_LOG_ENABLED
    // opened, a fact, closed
    D_TEST_CHECK(_suite,
                 d_log_open(&record, &dj_log_code_tlc_said, 0u) == 1);
    D_TEST_CHECK(_suite,
                 d_log_sink(&record) != NULL);

    if (d_log_sink(&record) != NULL)
    {
        (void)d_desc_emit(d_log_sink(&record),
                          "host",
                          NULL,
                          d_ostream_value_text("db1"),
                          D_DESC_LAYER_STATE,
                          0u,
                          D_DESC_TRUTH_OBSERVED);
    }

    D_TEST_CHECK(_suite,
                 d_log_close(&record) == 0);
  #if D_CFG_LOG_CODES
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("db1 said"));
  #else
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("t.lc:5 host=db1"));
  #endif

    // emitted: no facts, and a null code
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, NULL, 0u) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(D_TESTS_LC_SAID));
#else
    // no log: nothing opens, and nothing is written or fails
    D_TEST_CHECK(_suite,
                 d_log_open(&record, &dj_log_code_tlc_said, 0u) == 0);
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, NULL, 0u) == 0);
    (void)d_ostream_flush(&dj_internal_lc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_lc_out.text[0] == '\0');
    D_TEST_CHECK(_suite,
                 d_log_failures() == 0u);
#endif
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    D_TEST_CHECK(_suite,
                 d_log_emit(NULL, 0u, NULL, 0u) == 0);
    (void)d_ostream_flush(&dj_internal_lc_out.os);
    D_TEST_CHECK(_suite,
                 dj_internal_lc_out.text[0] == '\0');

    return;
}

/*
d_tests_lc_body
  A body longer than its room.
  Tests the following:
  - a body that does not fit is cut where a character starts: no longer than
    the room less its NUL, valid UTF-8, its last character whole, for a
    two-byte and a three-byte character at the cut
*/
static
void
d_tests_lc_body(
    struct dj_test_suite* _suite
)
{
    static char           two[D_CFG_LOG_BODY_MAX * 2 + 1];
    static char           three[D_CFG_LOG_BODY_MAX * 2 + 1];
    struct dj_desc_fact   facts[2] = { D_LOG_FACT_TEXT("host", "h"),
                                       D_LOG_FACT_TEXT("what", "w") };
    size_t                at  = 0u;

    (void)d_test_suite_test(_suite,
                            "a body cut short");
    (void)d_test_suite_describe(_suite,
                                "cut where a character starts");

    // "é" (two bytes) and "€" (three), each after one byte, so the cut
    // falls inside a character
    two[0]   = 'x';
    three[0] = 'x';

    for (at = 1u; (at + 2u) < sizeof(two); at += 2u)
    {
        two[at]      = (char)0xC3;
        two[at + 1u] = (char)0xA9;
    }

    two[at] = '\0';

    for (at = 1u; (at + 3u) < sizeof(three); at += 3u)
    {
        three[at]      = (char)0xE2;
        three[at + 1u] = (char)0x82;
        three[at + 2u] = (char)0xAC;
    }

    three[at] = '\0';

#if ( (D_CFG_LOG_CODES) &&                                                     \
      (D_CFG_LOG_ENABLED) )
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    d_log_set_writer(&dj_internal_lc_writer,
                     NULL);

    for (int pass = 0; pass < 2; ++pass)
    {
        facts[0] = (struct dj_desc_fact)D_LOG_FACT_TEXT("host",
                                                        (pass == 0) ? two
                                                                    : three);
        dj_internal_lc_seen.records = 0;
        (void)d_log_emit(&dj_log_code_tlc_said, 0u, facts, 2u);
        D_TEST_CHECK(_suite,
                     dj_internal_lc_seen.records == 1);
        D_TEST_CHECK(_suite,
                     dj_internal_lc_seen.body_size < D_CFG_LOG_BODY_MAX);
        D_TEST_CHECK(_suite,
                     dj_internal_lc_seen.body_size >= D_CFG_LOG_BODY_MAX - 4);
        D_TEST_CHECK(_suite,
                     d_internal_lc_utf8(dj_internal_lc_seen.body,
                                        dj_internal_lc_seen.body_size));
    }

    d_log_set_writer(NULL,
                     NULL);
#else
    (void)facts;
    (void)d_test_suite_skip(_suite,
                            "templates are not built (D_CFG_LOG_CODES 0)");
#endif

    return;
}

/*
d_tests_lc_failures
  Failures counted.
  Tests the following:
  - a record the destination takes is not counted, and d_log_emit returns 0
  - a record a destination does not take whole, one that fails part way, is
    counted, and d_log_emit returns 1; so is the next, which it takes none of
*/
static
void
d_tests_lc_failures(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_fact facts[2] = { D_LOG_FACT_TEXT("host", "db1"),
                                     D_LOG_FACT_TEXT("what", "hello") };
    uint64_t            before   = 0u;
    size_t              left     = 16u;
    struct dj_pack_sink failing  = { d_internal_lc_failing, &left };
    struct dj_ostream   os;

    (void)d_test_suite_test(_suite,
                            "failures");
    (void)d_test_suite_describe(_suite,
                                "a record not taken whole is counted");

#if D_CFG_LOG_ENABLED
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    before = d_log_failures();
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, facts, 2u) == 0);
    D_TEST_CHECK(_suite,
                 d_log_failures() == before);

    // a destination that takes 16 bytes, then fails
    memset(&os,
           0,
           sizeof(os));
    D_TEST_CHECK(_suite,
                 d_ostream_init(&os, failing, NULL, 0) == 1);
    d_log_set_stream(&os);
    before = d_log_failures();
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, facts, 2u) == 1);
    D_TEST_CHECK(_suite,
                 d_log_failures() == before + 1u);
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, facts, 2u) == 1);
    D_TEST_CHECK(_suite,
                 d_log_failures() == before + 2u);
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    (void)d_ostream_close(&os);
#else
    (void)facts;
    (void)before;
    (void)failing;
    (void)os;
    (void)d_test_suite_skip(_suite,
                            "no log is built (D_CFG_LOG_ENABLED 0)");
#endif

    return;
}

/*
d_tests_lc_otlp
  The OTLP writer's values.
  Tests the following:
  - a bool as boolValue, a real as doubleValue, NaN and the infinities as
    protobuf's strings, and none as an empty AnyValue
  - an integer as intValue, a decimal string, int64's least and most among
    them
*/
static
void
d_tests_lc_otlp(
    struct dj_test_suite* _suite
)
{
#if ( (D_CFG_LOG_ENABLED)         &&                                           \
      (D_CFG_LOG_OPTIONS)         &&                                           \
      (D_CFG_LOG_FACTS_MAX >= 8)  &&                                           \
      ((D_CFG_LOG_FORMATS & 0x4) != 0) )
    struct dj_desc_fact facts[7];

    facts[0] = (struct dj_desc_fact)D_LOG_FACT_BOOL("on", 1);
    facts[1] = (struct dj_desc_fact)D_LOG_FACT_REAL("rtt", 1.5);
    facts[2] = (struct dj_desc_fact)D_LOG_FACT_REAL("nan", NAN);
    facts[3] = (struct dj_desc_fact)D_LOG_FACT_REAL("inf", INFINITY);
    facts[4] = (struct dj_desc_fact)D_LOG_FACT("none",
                                               d_ostream_value_none());
    facts[5] = (struct dj_desc_fact)D_LOG_FACT_INT("least", INT64_MIN);
    facts[6] = (struct dj_desc_fact)D_LOG_FACT_UINT("most",
                                                    (uint64_t)INT64_MAX);

    (void)d_test_suite_test(_suite,
                            "the OTLP writer's values");
    (void)d_test_suite_describe(_suite,
                                "each kind of value as OTLP/JSON's AnyValue");

    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    D_TEST_CHECK(_suite,
                 d_option_env_put(d_log_djin(), "format=otlp").is_ok);
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, facts, 7u) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("\"value\":{\"boolValue\":true}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("\"value\":{\"doubleValue\":1.5}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("\"value\":{\"doubleValue\":\"NaN\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("\"value\":{\"doubleValue\":\"Infinity\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has("none\",\"value\":{}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "\"value\":{\"intValue\":\"-9223372036854775808\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "\"value\":{\"intValue\":\"9223372036854775807\"}"));
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
#else
    (void)d_test_suite_test(_suite,
                            "the OTLP writer's values");
    (void)d_test_suite_skip(_suite,
                            "needs the OTLP writer, the log's options and "
                            "room for 8 facts");
#endif

    return;
}

/*
d_tests_lc_otlp_wide
  Integers past int64's range in OTLP.
  Tests the following:
  - an unsigned integer over 2^63 - 1, and one below -2^63, are written as
    their decimal digits in stringValue, never as an intValue a collector
    would refuse; 2^63 itself, and -2^63 - 1, are past it, and -2^63 is not
*/
static
void
d_tests_lc_otlp_wide(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "integers past int64 in OTLP");
    (void)d_test_suite_describe(_suite,
                                "past int64's range, a string value");
#if ( (D_CFG_LOG_ENABLED)         &&                                           \
      (D_CFG_LOG_OPTIONS)         &&                                           \
      (D_CFG_LOG_FACTS_MAX >= 8)  &&                                           \
      ((D_CFG_LOG_FORMATS & 0x4) != 0) )
    struct dj_ostream_value most  = d_ostream_value_uint64(UINT64_MAX);
    struct dj_ostream_value over  = d_ostream_value_uint64(
                                        (uint64_t)INT64_MAX + 1u);
    struct dj_ostream_value under = d_ostream_value_uint64(
                                        (uint64_t)INT64_MAX + 2u);
    struct dj_desc_fact     facts[4];

    under.negative = 1;
    facts[0] = (struct dj_desc_fact)D_LOG_FACT("most", most);
    facts[1] = (struct dj_desc_fact)D_LOG_FACT("over", over);
    facts[2] = (struct dj_desc_fact)D_LOG_FACT("under", under);
    facts[3] = (struct dj_desc_fact)D_LOG_FACT_INT("least", INT64_MIN);

    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
    D_TEST_CHECK(_suite,
                 d_option_env_put(d_log_djin(), "format=otlp").is_ok);
    D_TEST_CHECK(_suite,
                 d_log_emit(&dj_log_code_tlc_said, 0u, facts, 4u) == 0);
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "most\",\"value\":{\"stringValue\":"
                     "\"18446744073709551615\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "over\",\"value\":{\"stringValue\":"
                     "\"9223372036854775808\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "under\",\"value\":{\"stringValue\":"
                     "\"-9223372036854775809\"}"));
    D_TEST_CHECK(_suite,
                 d_internal_lc_has(
                     "least\",\"value\":{\"intValue\":"
                     "\"-9223372036854775808\"}"));
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_lc_out.text,
                        "{\"intValue\":\"18446744073709551615\"}") == NULL);
    d_internal_lc_reset(sizeof(dj_internal_lc_out.text));
#else
    (void)d_test_suite_skip(_suite,
                            "needs the OTLP writer, the log's options and "
                            "room for 8 facts");
#endif

    return;
}

/*
d_tests_lc_register
  The djin and its registration.
  Tests the following:
  - the djin is there where the build has the log's options
  - registered in a registry of the suite's own, then again, KEY_DUPLICATE;
    taken off it; where there is no djin, INVALID_ARGUMENT
  - the tables below the log are found once the log is registered, its options
    built or not
  - d_log_settings takes a null module, and does nothing for null settings
*/
static
void
d_tests_lc_register(
    struct dj_test_suite* _suite
)
{
    static struct dj_option_env_registry registry;
    struct dj_log_settings               settings;
    struct dj_option_result              result;

    memset(&settings,
           0,
           sizeof(settings));
    (void)d_test_suite_test(_suite,
                            "the djin");
    (void)d_test_suite_describe(_suite,
                                "registered once, settings read");

#if D_CFG_LOG_OPTIONS
    D_TEST_CHECK(_suite,
                 d_log_djin() != NULL);
    result = d_option_env_registry_init(&registry, "tests");
    D_TEST_CHECK(_suite,
                 result.is_ok);
    result = d_log_register(&registry);
    D_TEST_CHECK(_suite,
                 result.is_ok);
    D_TEST_CHECK(_suite,
                 d_option_env_registry_find(&registry, "log", 3u) ==
                 d_log_djin());
    result = d_log_register(&registry);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    result = d_option_env_registry_remove(&registry, d_log_djin());
    D_TEST_CHECK(_suite,
                 result.is_ok);
#else
    D_TEST_CHECK(_suite,
                 d_log_djin() == NULL);
    result = d_log_register(&registry);
    D_TEST_CHECK(_suite,
                 d_option_result_status(&result) ==
                 (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
#endif
    D_TEST_CHECK(_suite,
                 (d_log_code_find("archive", 7u, 4) != NULL) ==
                 (D_CFG_LOG_CODES_BELOW != 0));

    // the defaults, with no binding: what the build gives
    d_log_settings(&settings, NULL);
    D_TEST_CHECK(_suite,
                 settings.format == (uint32_t)D_CFG_LOG_FORMAT);
    D_TEST_CHECK(_suite,
                 settings.code_style == (uint32_t)D_CFG_LOG_CODE_STYLE);
    memset(&settings,
           0,
           sizeof(settings));
    d_log_settings(&settings, &dj_log_module_tlc);
    D_TEST_CHECK(_suite,
                 settings.format == (uint32_t)D_CFG_LOG_FORMAT);
    d_log_settings(NULL, &dj_log_module_tlc);

    return;
}

/*
d_tests_lc_key_check
  Keys compared as a module registers, and a run that leaves that out.
  Tests the following:
  - where the build compares keys, a module whose code has a key another's
    has is refused, whether or not event's djin is registered
  - with event.key_check false, in the program's registry, it registers
  - where the build compares none, it registers, and event.key_check cannot
    be true
  Codes without names, where they are not built, have no such twin.
*/
static
void
d_tests_lc_key_check(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "keys compared");
    (void)d_test_suite_describe(_suite,
                                "as the build and event.key_check have it");
    (void)d_log_module_add(&dj_log_module_tlc);

#if !D_CFG_LOG_CODES
    (void)d_test_suite_skip(_suite,
                            "names are not built");
#else
#if D_INTERNAL_EVENT_KEY_CHECK_BUILT
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_internal_lc_twin) == -1);
#endif

#if D_CFG_LOG_OPTIONS
    {
        struct dj_option_result result = d_event_register(NULL);

        D_TEST_CHECK(_suite,
                     result.is_ok);
#if D_INTERNAL_EVENT_KEY_CHECK_BUILT
        D_TEST_CHECK(_suite,
                     d_log_module_add(&dj_internal_lc_twin) == -1);
        result = d_option_env_put(d_event_djin(),
                                  "key_check=false");
        D_TEST_CHECK(_suite,
                     result.is_ok);
#else
        result = d_option_env_put(d_event_djin(),
                                  "key_check=true");
        D_TEST_CHECK(_suite,
                     !result.is_ok);
#endif
        D_TEST_CHECK(_suite,
                     d_log_module_add(&dj_internal_lc_twin) == 0);
        result = d_option_env_registry_remove(d_option_env_registry(),
                                              d_event_djin());
        D_TEST_CHECK(_suite,
                     result.is_ok);
    }
#elif !D_INTERNAL_EVENT_KEY_CHECK_BUILT
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_internal_lc_twin) == 0);
#endif
#endif  // D_CFG_LOG_CODES

    return;
}

/*
d_tests_log_contracts
  The section: log's module, the contracts' block, each part of the two
headers a test.
*/
void
d_tests_log_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "log");
    (void)d_test_suite_block(_suite,
                             "the log's contracts");

    d_tests_lc_levels(_suite);
    d_tests_lc_keys(_suite);
    d_tests_lc_modules(_suite);
    d_tests_lc_records(_suite);
    d_tests_lc_body(_suite);
    d_tests_lc_failures(_suite);
    d_tests_lc_otlp(_suite);
    d_tests_lc_otlp_wide(_suite);
    d_tests_lc_register(_suite);
    // last: the twin stays registered
    d_tests_lc_key_check(_suite);

    return;
}
