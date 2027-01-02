/*******************************************************************************
* djinterp [log]                                                     log_tests.c
*
*   The suite of c/log, in DTest's C face. A toy module, "t.net", declares
* three codes; records go to a fixed stream, at a fixed time, so each test
* compares what a writer wrote byte for byte. Expectations follow the knobs a
* build has, so the suite runs under each.
*
*
* requires:  C17
* path:      /tests/djinterp/c/log/log_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./log_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, fread, remove
#include <stdlib.h>  // setenv, unsetenv
#include <string.h>  // strcmp, strstr, strlen, strchr
#include <time.h>    // tzset
// djinterp
#include "../../../../inc/djinterp/c/log/log.h"                    // the log
#include "../../../../inc/djinterp/c/log/log_codes.h"              // below it
#include "../../../../inc/djinterp/c/log/codes/archive_codes.h"    // a table
#include "../../../../inc/djinterp/c/log/codes/compress_codes.h"   // a table
#include "../../../../inc/djinterp/c/log/codes/container_codes.h"  // a table
#include "../../../../inc/djinterp/c/log/codes/ostream_codes.h"    // a table
#include "../../../../inc/djinterp/c/event/event_common.h"         // keys
#include "../../../../inc/djinterp/c/filesys/file_open.h"          // the file
#include "../../../../inc/djinterp/c/option/option_env.h"          // the reader

#if D_ENV_COMPILER_MSVC_FAMILY
    // std
    #include <process.h>  // _getpid
#elif defined(__unix__) || defined(__APPLE__)
    // std
    #include <unistd.h>   // getpid
#endif

#if D_ENV_COMPILER_MSVC_FAMILY
    // D_TESTS_LOG_PID
    //   macro: the process's id, as log_writers.c reads it for the
    // resource's process.pid.
    #define D_TESTS_LOG_PID() ((long)_getpid())
#elif defined(__unix__) || defined(__APPLE__)
    // D_TESTS_LOG_PID
    //   macro: the process's id, as log_writers.c reads it for the
    // resource's process.pid.
    #define D_TESTS_LOG_PID() ((long)getpid())
#endif


//==============================================================================
// 1.  THE MODULE
//==============================================================================

// D_TESTS_NET_LOG_CODES
//   table: the toy module's codes.
#define D_TESTS_NET_LOG_CODES(X, m)                                            \
    X(m, 207, connect_timeout, RESOURCE_BUDGET, FAILED,                        \
      "connecting to {host} took over {timeout_ms} ms", (host, timeout_ms))    \
    X(m, 3, not_found, LOOKUP_NOT_FOUND, SOFT, "no route to {host}", (host))   \
    X(m, 4, bad_port, ARGUMENT_INVALID, REJECTED,                              \
      "port {port} is not one{?why}: {why}{/}", (port, why))

D_LOG_CODES_DECLARE(tnet,
                    D_TESTS_NET_LOG_CODES)
D_LOG_CODES_DEFINE(tnet,
                   "t.net",
                   D_TESTS_NET_LOG_CODES)

// D_TESTS_DUP_LOG_CODES
//   x-macro: a module with a number twice, a row each: X(m, number, name,
// class, grade, template, (facts)).
#define D_TESTS_DUP_LOG_CODES(X, m)                                            \
    X(m, 1, first, NONE, OK, "first", ())                                      \
    X(m, 1, second, NONE, OK, "second", ())

// D_TESTS_TWIN_LOG_CODES
//   table: a module whose full names are t.net's.
#define D_TESTS_TWIN_LOG_CODES(X, m)                                           \
    X(m, 9, connect_timeout, NONE, OK, "twin", ())

D_LOG_CODES_DECLARE(tdup,
                    D_TESTS_DUP_LOG_CODES)
D_LOG_CODES_DEFINE(tdup,
                   "t.dup",
                   D_TESTS_DUP_LOG_CODES)
D_LOG_CODES_DECLARE(ttwin,
                    D_TESTS_TWIN_LOG_CODES)
D_LOG_CODES_DEFINE(ttwin,
                   "t.net",
                   D_TESTS_TWIN_LOG_CODES)

// D_TESTS_BAD_LOG_CODES
//   x-macro: a module one of whose templates names a fact it does not list, a
// row each: X(m, number, name, class, grade, template, (facts)).
#define D_TESTS_BAD_LOG_CODES(X, m)                                            \
    X(m, 1, fine, NONE, OK, "{host} is fine", (host))                          \
    X(m, 2, unknown, NONE, OK, "{nope} is not a fact", (host))

// D_TESTS_OPEN_LOG_CODES
//   table: a module one of whose templates leaves a block unclosed.
#define D_TESTS_OPEN_LOG_CODES(X, m)                                           \
    X(m, 1, unclosed, NONE, OK, "{?host}{host} is never closed", (host))

D_LOG_CODES_DECLARE(tbad,
                    D_TESTS_BAD_LOG_CODES)
D_LOG_CODES_DEFINE(tbad,
                   "t.bad",
                   D_TESTS_BAD_LOG_CODES)
D_LOG_CODES_DECLARE(topen,
                    D_TESTS_OPEN_LOG_CODES)
D_LOG_CODES_DEFINE(topen,
                   "t.open",
                   D_TESTS_OPEN_LOG_CODES)

// D_TESTS_DB_LOG_CODES
//   x-macro: codes numbered below zero, as a module's enum gives them, a row
// each: X(m, number, name, class, grade, template, (facts)).
#define D_TESTS_DB_LOG_CODES(X, m)                                             \
    X(m, -6, wait, SYNC_BUSY, FAILED, "waited on {table}", (table))            \
    X(m, -1, closed, LIFECYCLE_FROZEN, REJECTED, "the pool is frozen", ())

D_LOG_CODES_DECLARE(tdb,
                    D_TESTS_DB_LOG_CODES)
D_LOG_CODES_DEFINE(tdb,
                   "t.db",
                   D_TESTS_DB_LOG_CODES)

// D_TESTS_NAMED_LOG_NAMES
//   x-macro: OpenTelemetry's names for two of t.net's facts, for a twin of its
// table, "t.named": the host, and the nested peer as a whole, a row each: X(m,
// key, "name").
#define D_TESTS_NAMED_LOG_NAMES(X, m)                                          \
    X(m, host, "server.address")                                               \
    X(m, peer, "test.peer")

D_LOG_CODES_DECLARE(tnamed,
                    D_TESTS_NET_LOG_CODES)
D_LOG_CODES_DEFINE_NAMED(tnamed,
                         "t.named",
                         D_TESTS_NET_LOG_CODES,
                         D_TESTS_NAMED_LOG_NAMES)

// D_TESTS_TIME
//   constant: the fixed clock's time: 2025-11-13T15:04:05.123456789Z.
#define D_TESTS_TIME  ((uint64_t)1763046245u * 1000000000u + 123456789u)

/**
 * @brief The fixed clock.
 *
 * @param[in] _context  unused.
 * @return the fixed time, in nanoseconds since 1970.
 */
static
uint64_t
d_internal_log_clock(
    void* _context
)
{
    (void)_context;

    return D_TESTS_TIME;
}

/**
 * @brief A clock a second later at each reading.
 *
 * @param[in,out] _context  the readings so far, an unsigned, counted.
 * @return the time, a second past the last reading's.
 */
static
uint64_t
d_internal_log_step(
    void* _context
)
{
    unsigned* const readings = (unsigned*)_context;

    ++*readings;

    return D_TESTS_TIME + (uint64_t)*readings * 1000000000u;
}

// dj_tests_log_out
//   struct: the log's destination in a test: a fixed stream over a buffer.
struct dj_tests_log_out
{
    char                    text[4096];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
};

static struct dj_tests_log_out dj_internal_log_out;

/**
 * @brief Puts the log back to its defaults: every setting unbound, the fixed
 *        clock, and an empty destination.
 */
static
void
d_internal_log_reset(void)
{
    // the log's djin, where it is built, back to its defaults
    if (d_log_djin() != NULL)
    {
        d_option_env_clear(d_log_djin());
    }

    (void)d_ostream_init_fixed(&dj_internal_log_out.os,
                               &dj_internal_log_out.fixed,
                               dj_internal_log_out.text,
                               sizeof(dj_internal_log_out.text),
                               1);
    d_log_set_stream(&dj_internal_log_out.os);
    d_log_set_writer(NULL,
                     NULL);
    d_log_set_clock(d_internal_log_clock,
                    NULL);

    return;
}

/**
 * @brief Binds a setting of the log's djin.
 *
 * @param[in] _statement  the binding, as "name=value".
 * @return 1 when bound, 0 otherwise or where the log has no djin.
 */
static
int
d_internal_log_put(
    const char* _statement
)
{
    return ( (d_log_djin() != NULL) &&
             (d_option_env_put(d_log_djin(),
                               _statement).is_ok) ) ? 1 : 0;
}

/**
 * @brief Whether what the log wrote is the text expected; prints both when it
 *        is not.
 *
 * @param[in] _expected  the text expected.
 * @return 1 when it is, 0 otherwise.
 */
static
int
d_internal_log_is(
    const char* _expected
)
{
    (void)d_ostream_flush(&dj_internal_log_out.os);

    // the text written so far, against the text expected
    if (strcmp(dj_internal_log_out.text,
               _expected) == 0)
    {
        return 1;
    }

    printf("      wrote:    [%s]\n      expected: [%s]\n",
           dj_internal_log_out.text,
           _expected);

    return 0;
}

/**
 * @brief A describer of one level: a peer, its address and its round trip.
 *
 * @param[in]     _object  unused; a describer takes one.
 * @param[in,out] _sink    the sink.
 * @return 0.
 */
static
int
d_internal_log_nested(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    (void)_object;

    // a level refused, past the depth cap, ends the description here
    if (d_desc_enter(_sink,
                     "peer",
                     "peer") == 0)
    {
        return 0;
    }

    (void)d_desc_emit(_sink,
                      "addr",
                      NULL,
                      d_ostream_value_text("10.0.0.1"),
                      D_DESC_LAYER_STATE,
                      0u,
                      D_DESC_TRUTH_OBSERVED);
    (void)d_desc_emit(_sink,
                      "rtt",
                      NULL,
                      d_ostream_value_real(1.5),
                      D_DESC_LAYER_STATE,
                      0u,
                      D_DESC_TRUTH_OBSERVED);
    d_desc_leave(_sink);

    return 0;
}

/**
 * @brief Writes a record of a code with a host, a count, and the nested peer.
 *
 * @param[in] _code  the code.
 */
static
void
d_internal_log_peer_of(
    const struct dj_msg_code* _code
)
{
    struct dj_log_record record = { 0 };

    if (d_log_open(&record,
                   _code,
                   0u) != 0)
    {
        (void)d_desc_emit(d_log_sink(&record),
                          "host",
                          NULL,
                          d_ostream_value_text("h"),
                          D_DESC_LAYER_STATE,
                          0u,
                          D_DESC_TRUTH_OBSERVED);
        (void)d_desc_emit(d_log_sink(&record),
                          "timeout_ms",
                          NULL,
                          d_ostream_value_long(500L),
                          D_DESC_LAYER_STATE,
                          0u,
                          D_DESC_TRUTH_OBSERVED);
        (void)d_internal_log_nested(NULL,
                                    d_log_sink(&record));
        (void)d_log_close(&record);
    }

    return;
}

/**
 * @brief Writes t.net's connect_timeout, as d_internal_log_peer_of writes it.
 */
static
void
d_internal_log_peer_record(void)
{
    d_internal_log_peer_of(&dj_log_code_tnet_connect_timeout);

    return;
}

/**
 * @brief Whether what the log wrote holds a text; prints both when it does
 *        not.
 *
 * @param[in] _part  the text.
 * @return 1 when it does, 0 otherwise.
 */
static
int
d_internal_log_has(
    const char* _part
)
{
    (void)d_ostream_flush(&dj_internal_log_out.os);

    if (strstr(dj_internal_log_out.text,
               _part) != NULL)
    {
        return 1;
    }

    printf("      wrote:   [%s]\n      lacking: [%s]\n",
           dj_internal_log_out.text,
           _part);

    return 0;
}

/**
 * @brief Whether a module's table names a key as expected.
 *
 * @param[in] _module    the module.
 * @param[in] _key       the fact's key.
 * @param[in] _expected  OpenTelemetry's name expected; null expects none.
 * @return 1 when it does, 0 otherwise.
 */
static
int
d_internal_log_named_is(
    const struct dj_msg_module* _module,
    const char*                 _key,
    const char*                 _expected
)
{
    const char* const name = d_log_fact_otel_name(_module,
                                                  _key,
                                                  (_key != NULL)
                                                      ? strlen(_key) : 0u);

    // no name, or none expected: both must be none
    if ( (name == NULL) ||
         (_expected == NULL) )
    {
        return (name == _expected) ? 1 : 0;
    }

    return (strcmp(name,
                   _expected) == 0) ? 1 : 0;
}

// D_TESTS_LOG_DEFAULTS
//   macro: whether the build is the default: every format and feature, names
// and levels built in.
#define D_TESTS_LOG_DEFAULTS                                                   \
    ( (D_CFG_LOG_ENABLED)          &&                                          \
      (D_CFG_LOG_LEVELS == 1)      &&                                          \
      (D_CFG_LOG_CODES)            &&                                          \
      (D_CFG_LOG_FORMATS == 0x7)   &&                                          \
      (D_CFG_LOG_FORMAT == 0)      &&                                          \
      (D_CFG_LOG_LEVEL == 9)       &&                                          \
      (D_CFG_LOG_LEVEL_MIN == 0)   &&                                          \
      (D_CFG_LOG_TIME == 1)        &&                                          \
      (D_CFG_LOG_CODE_STYLE == 0)  &&                                          \
      (D_CFG_LOG_SCOPE)            &&                                          \
      (D_CFG_LOG_OPTIONS)          &&                                          \
      (D_CFG_LOG_FACTS_MAX >= 8)   &&                                          \
      (D_CFG_LOG_DEPTH_MAX >= 2)   &&                                          \
      (D_CFG_LOG_OTLP_NAMES == 2)  &&                                          \
      (D_CFG_LOG_JSON_UTF8 == 0) )

// D_TESTS_LOG_TEXT
//   constant: the default text record of connect_timeout.
#define D_TESTS_LOG_TEXT                                                       \
    "2025-11-13T15:04:05.123Z error t.net.connect_timeout: connecting to "     \
    "db 1 took over 500 ms host=\"db 1\" timeout_ms=500\n"


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_log_any_build
  What holds under any knobs: the threshold and the grades.
  Tests the following:
  - a record is wanted exactly when its grade's level reaches the threshold
    and D_CFG_LOG_LEVEL_MIN, or always without levels, never without a log
  - a record wanted is written, and one not wanted is not
*/
static
void
d_tests_log_any_build(
    struct dj_test_suite* _suite
)
{
    const int level = D_CFG_LOG_GRADE_LEVEL(D_MSG_GRADE_FAILED);
    const int wanted = ( (D_CFG_LOG_ENABLED) &&
                         ( (D_CFG_LOG_LEVELS == 0) ||
                           ( (level >= D_CFG_LOG_LEVEL) &&
                             (level >= D_CFG_LOG_LEVEL_MIN) ) ) );

    (void)d_test_suite_test(_suite,
                            "a record wanted is written, any build");
    d_internal_log_reset();
    (void)d_log_module_add(&dj_log_module_tnet);
    D_TEST_CHECK(_suite,
                 d_log_wants(&dj_log_code_tnet_connect_timeout,
                             0u) ==
                 wanted);
    d_internal_log_peer_record();
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 (dj_internal_log_out.text[0] != '\0') == (wanted != 0));
    D_TEST_CHECK(_suite,
                 (d_log_djin() != NULL) == (D_CFG_LOG_OPTIONS != 0));

    // helpers that only some builds call, named here so that no build finds
    // them unused
    if ( (wanted == 0) ||
         (d_log_djin() == NULL) )
    {
        (void)d_internal_log_is;
        (void)d_internal_log_has;
        (void)d_internal_log_put;
    }

    return;
}

/*
d_tests_log_levels
  The levels: finding, naming and adding them.
  Tests the following:
  - a level by its name, any case, or by its severity's number
  - the name a severity is written with: its level's, or the nearest below
  - adding a level at run time, where the registry is built
*/
static
void
d_tests_log_levels(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "levels");

    D_TEST_CHECK(_suite,
                 ( (d_log_level_find("WARNING",
                                     7u) == D_MSG_LEVEL_WARNING)  &&
                   (d_log_level_find("info",
                                     4u) == D_MSG_LEVEL_INFO)     &&
                   (d_log_level_find("14",
                                     2u) == 14u)                  &&
                   (d_log_level_find("25",
                                     2u) == 0u)                   &&
                   (d_log_level_find("nope",
                                     4u) == 0u)                   &&
                   (d_log_level_find(NULL,
                                     0u) == 0u) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_log_level_name(13u),
                           "warning") == 0)  &&
                   (strcmp(d_log_level_name(24u),
                           "fatal") == 0)    &&
                   (strcmp(d_log_level_name(0u),
                           "unset") == 0) ));
    // 14 is written as warning, or as a level a build added at 14
    D_TEST_CHECK(
        _suite,
        ( (d_log_level_find(d_log_level_name(14u),
                            strlen(d_log_level_name(14u))) == 13u) ||
          ( (D_CFG_LOG_LEVELS >= 2) &&
            (d_log_level_find(d_log_level_name(14u),
                              strlen(d_log_level_name(14u))) == 14u) ) ));
#if D_CFG_LOG_LEVELS >= 3
    D_TEST_CHECK(_suite,
                 ( (d_log_level_add("audit",
                                    14u) == 0)   &&
                   (d_log_level_add("audit",
                                    14u) == 0)   &&
                   (d_log_level_add("audit",
                                    15u) == -1)  &&
                   (d_log_level_add("9x",
                                    3u) == -1)   &&
                   (d_log_level_add("x y",
                                    3u) == -1)   &&
                   (d_log_level_add("big",
                                    25u) == -1) ));
    D_TEST_CHECK(_suite,
                 ( (d_log_level_find("Audit",
                                     5u) == 14u) &&
                   (strcmp(d_log_level_name(14u),
                           "audit") == 0) ));
#else
    D_TEST_CHECK(_suite,
                 d_log_level_add("audit",
                                 14u) == -1);
#endif

    return;
}

/*
d_tests_log_codes
  The codes: registering a module, finding a code, and a code's key.
  Tests the following:
  - a module registers once; a table with a number twice is refused, and,
    in a debug build, one whose full names another module has
  - a code by its module's name and its number; its key is the event
    system's key of its full name
  - the vocabulary's names
  - the tables of the modules below the log register, and again, none
    refused
*/
static
void
d_tests_log_codes(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "codes, their keys, and the vocabulary");

    D_TEST_CHECK(_suite,
                 ( (d_log_module_add(&dj_log_module_tnet) == 0) &&
                   (d_log_module_add(&dj_log_module_tnet) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_log_module_add(&dj_log_module_tdup) == -1) &&
                   (d_log_module_add(NULL) == -1) ));
#if D_CFG_LOG_CODES &&                                                        \
    ( (D_CFG_EVENT_KEY_CHECK == 2) ||                                         \
      ( (D_CFG_EVENT_KEY_CHECK == 1) && !defined(NDEBUG) ) )
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_ttwin) == -1);
#else
    (void)dj_log_module_ttwin;
#endif
    D_TEST_CHECK(_suite,
                 ( (d_log_code_find("t.net",
                                    5u,
                                    207) ==
                   &dj_log_code_tnet_connect_timeout)  &&
                   (d_log_code_find("t.net",
                                    5u,
                                    99) == NULL)       &&
                   (d_log_code_find("t.ne",
                                    4u,
                                    207) == NULL) ));
#if D_CFG_LOG_CODES
    D_TEST_CHECK(_suite,
                 d_log_code_key(&dj_log_code_tnet_connect_timeout) ==
                 d_event_key_of_name("t.net.connect_timeout"));
#else
    D_TEST_CHECK(_suite,
                 d_log_code_key(&dj_log_code_tnet_connect_timeout) ==
                 d_event_key_of_name("t.net:207"));
#endif
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_msg_class_name(D_MSG_CLASS_POSITION_INDEX),
                           "position.index") == 0)  &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_SYNTAX_ARITY),
                           "syntax.arity") == 0)    &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_COUNT),
                           "?") == 0)               &&
                   (strcmp(d_msg_grade_name(D_MSG_GRADE_REJECTED),
                           "rejected") == 0)        &&
                   (strcmp(d_msg_grade_name(D_MSG_GRADE_COUNT),
                           "?") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_log_codes_add() == 0) &&
                   (d_log_codes_add() == 0) ));

    return;
}

/*
d_tests_log_threshold
  The threshold, by grade and by setting.
  Tests the following:
  - a record is wanted at its grade's level against the threshold: soft is
    debug, below info; failed is error
  - log.level lowers the threshold; log.<module>.level sets one module's
  - log.grade_<grade> changes a grade's level
  - a record not wanted is not written
*/
static
void
d_tests_log_threshold(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the threshold and the grades");
    d_internal_log_reset();
    (void)d_log_module_add(&dj_log_module_tnet);

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    D_TEST_CHECK(_suite,
                 ( (d_log_wants(&dj_log_code_tnet_not_found,
                                0u) == 0)                 &&
                   (d_log_wants(&dj_log_code_tnet_connect_timeout,
                                0u)
                    == 1)                                 &&
                   (d_log_wants(&dj_log_code_tnet_not_found,
                                D_MSG_LEVEL_ERROR) == 1)  &&
                   (d_log_wants(NULL,
                                0u) == 0) ));
    D_LOG(tnet,
          not_found,
          D_LOG_FACT_TEXT("host",
                          "x"));
    D_TEST_CHECK(_suite,
                 d_internal_log_is(""));

    D_TEST_CHECK(_suite,
                 d_internal_log_put("t_net.level=debug"));
    D_TEST_CHECK(_suite,
                 d_log_wants(&dj_log_code_tnet_not_found,
                             0u) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_log_put("-t_net.level"));
    D_TEST_CHECK(_suite,
                 d_internal_log_put("level=5"));
    D_TEST_CHECK(_suite,
                 d_log_wants(&dj_log_code_tnet_not_found,
                             0u) == 1);
    D_TEST_CHECK(_suite,
                 d_internal_log_put("level=error"));
    D_TEST_CHECK(_suite,
                 ( (d_log_wants(&dj_log_code_tnet_bad_port,
                                0u) == 0)                        &&
                   (d_internal_log_put("grade_rejected=fatal"))  &&
                   (d_log_wants(&dj_log_code_tnet_bad_port,
                                0u) == 1) ));
    D_TEST_CHECK(_suite,
                 ( (!d_internal_log_put("level=loud")) &&
                   (!d_internal_log_put("level=25")) ));
#endif

    return;
}

/*
d_tests_log_text
  The text writer.
  Tests the following:
  - the text writer: time, level, code, body, then the facts as key=value
  - a template's conditional, and a fact it names that is missing
  - a nested fact dotted; the code by number and both
*/
static
void
d_tests_log_text(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the text writer");
    d_internal_log_reset();

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "db 1"),
          D_LOG_FACT_INT("timeout_ms",
                         500));
    D_TEST_CHECK(_suite,
                 d_internal_log_is(D_TESTS_LOG_TEXT));

    d_internal_log_reset();
    D_LOG(tnet,
          bad_port,
          D_LOG_FACT_INT("port",
                         70000),
          D_LOG_FACT_TEXT("why",
                          "too big"));
    D_LOG(tnet,
          bad_port,
          D_LOG_FACT_INT("port",
                         0));
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "2025-11-13T15:04:05.123Z warning t.net.bad_port: port 70000 is "
            "not one: too big port=70000 why=\"too big\"\n"
            "2025-11-13T15:04:05.123Z warning t.net.bad_port: port 0 is not "
            "one port=0\n"));

    d_internal_log_reset();
    d_internal_log_peer_record();
    (void)d_internal_log_put("code_style=both");
    D_LOG(tnet,
          connect_timeout);
    (void)d_internal_log_put("code_style=number");
    D_LOG(tnet,
          connect_timeout);
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "2025-11-13T15:04:05.123Z error t.net.connect_timeout: connecting "
            "to h took over 500 ms host=h timeout_ms=500 peer.addr=10.0.0.1 "
            "peer.rtt=1.5\n"
            "2025-11-13T15:04:05.123Z error t.net.connect_timeout(207): "
            "connecting to  took over  ms\n"
            "2025-11-13T15:04:05.123Z error t.net:207: connecting to  took "
            "over  ms\n"));
#endif

    return;
}

/*
d_tests_log_classes
  The classes and their names.
  Tests the following:
  - the four classes of the log's decision 81 by their names
  - every class has a name of its own, dotted but for "none", and a
    number past the vocabulary is written "?"
*/
static
void
d_tests_log_classes(
    struct dj_test_suite* _suite
)
{
    bool        named  = true;
    bool        unique = true;
    const char* name = NULL;

    (void)d_test_suite_test(_suite,
                            "the class vocabulary");

    D_TEST_CHECK(_suite,
                 ( (strcmp(d_msg_class_name(D_MSG_CLASS_IO_INTERRUPTED),
                           "io.interrupted") == 0)   &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_RESOURCE_IN_USE),
                           "resource.in_use") == 0)  &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_ACCESS_DENIED),
                           "access.denied") == 0)    &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_ACCESS_UNAUTHENTICATED),
                           "access.unauthenticated") == 0) ));

    // every class has a dotted name, and no two the same
    for (uint32_t i = 0u; i < (uint32_t)D_MSG_CLASS_COUNT; ++i)
    {
        name = d_msg_class_name(i);

        if ( (name == NULL) ||
             ( (i != (uint32_t)D_MSG_CLASS_NONE) &&
               (strchr(name,
                       '.') == NULL) ) )
        {
            named = false;
        }

        // no earlier class has the same name
        for (uint32_t j = 0u;
             ( (name != NULL) &&
               (j < i) );
             ++j)
        {
            if (strcmp(name,
                       d_msg_class_name(j)) == 0)
            {
                unique = false;
            }
        }
    }

    D_TEST_CHECK(_suite,
                 named);
    D_TEST_CHECK(_suite,
                 unique);
    D_TEST_CHECK(_suite,
                 strcmp(d_msg_class_name((uint32_t)D_MSG_CLASS_COUNT),
                        "?") == 0);

    return;
}

/*
d_tests_log_signed
  Codes whose numbers are below zero.
  Tests the following:
  - a code's number is its enum's, below zero too: found by it, and written
    with its sign by number ("t.db:-6")
  - the classes ruled on 11-17 by their names
  - log.real_digits rounds a real fact before every writer, and leaves NaN
*/
static
void
d_tests_log_signed(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "signed numbers, new classes, real digits");
    d_internal_log_reset();

    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tdb) == 0);
    D_TEST_CHECK(_suite,
                 ( (d_log_code_find("t.db",
                                    4u,
                                    -6) ==
                   &dj_log_code_tdb_wait)        &&
                   (d_log_code_find("t.db",
                                    4u,
                                    -1) ==
                    &dj_log_code_tdb_closed)     &&
                   (d_log_code_find("t.db",
                                    4u,
                                    6) == NULL)  &&
                   (dj_log_code_tdb_wait.number == -6) ));
    D_TEST_CHECK(_suite,
                 ( (strcmp(d_msg_class_name(D_MSG_CLASS_LIFECYCLE_FROZEN),
                           "lifecycle.frozen") == 0)     &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_CONSTRAINT_VIOLATED),
                           "constraint.violated") == 0)  &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_IO_TIMED_OUT),
                           "io.timed_out") == 0)         &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_IO_WOULD_BLOCK),
                           "io.would_block") == 0)       &&
                   (strcmp(d_msg_class_name(D_MSG_CLASS_SYNC_WOULD_BLOCK),
                           "sync.would_block") == 0) ));

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    (void)d_internal_log_put("code_style=number");
    D_LOG(tdb,
          wait,
          D_LOG_FACT_TEXT("table",
                          "jobs"));
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_log_out.text,
                        "t.db:-6") != NULL);

    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    D_TEST_CHECK(_suite,
                 d_internal_log_put("real_digits=3"));
    D_TEST_CHECK(_suite,
                 !d_internal_log_put("real_digits=18"));
    {
        const double zero = 0.0;

        D_LOG(tnet,
              bad_port,
              D_LOG_FACT_INT("port",
                             1),
              D_LOG_FACT_REAL("load",
                              12.4996),
              D_LOG_FACT_REAL("spare",
                              zero / zero));
    }
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "{\"timestamp\":\"2025-11-13T15:04:05.123Z\",\"severityText\":"
            "\"warning\",\"severityNumber\":13,\"body\":\"port 1 is not one\","
            "\"attributes\":{\"code\":\"t.net.bad_port\",\"module\":"
            "\"t.net\",\"port\":1,\"load\":12.5,\"spare\":null},"
            "\"scope\":{\"name\":\"t.net\"}}\n"));
#endif

    return;
}

/*
d_tests_log_json
  The JSON lines writer.
  Tests the following:
  - JSON lines with OpenTelemetry's data model's names; the code and its
    module first among the attributes; a quote escaped by the stream
  - nested facts as an object, or dotted (log.nesting)
  - integers as strings (log.json_integers), non-finite reals as strings
    (log.json_nonfinite), the resource (log.resource)
*/
static
void
d_tests_log_json(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the JSON lines writer");
    d_internal_log_reset();

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    D_TEST_CHECK(_suite,
                 d_internal_log_put("format=json"));
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "db\"1"),
          D_LOG_FACT_INT("timeout_ms",
                         500));
    d_internal_log_peer_record();
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "{\"timestamp\":\"2025-11-13T15:04:05.123Z\",\"severityText\":"
            "\"error\",\"severityNumber\":17,\"body\":\"connecting to db\\\"1 "
            "took over 500 ms\",\"attributes\":{\"code\":"
            "\"t.net.connect_timeout\",\"module\":\"t.net\",\"host\":"
            "\"db\\\"1\",\"timeout_ms\":500},\"scope\":{\"name\":\"t.net\"}}\n"
            "{\"timestamp\":\"2025-11-13T15:04:05.123Z\",\"severityText\":"
            "\"error\",\"severityNumber\":17,\"body\":\"connecting to h took "
            "over 500 ms\",\"attributes\":{\"code\":\"t.net.connect_timeout\","
            "\"module\":\"t.net\",\"host\":\"h\",\"timeout_ms\":500,\"peer\":"
            "{\"addr\":\"10.0.0.1\",\"rtt\":1.5}},\"scope\":{\"name\":"
            "\"t.net\"}}\n"));

    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_internal_log_put("nesting=dotted");
    (void)d_internal_log_put("json_integers=string");
    (void)d_internal_log_put("json_nonfinite=string");
    (void)d_internal_log_put("scope=false");
    (void)d_internal_log_put("severity_number=false");
    {
        const double zero = 0.0;

        D_LOG(tnet,
              bad_port,
              D_LOG_FACT_INT("port",
                             1),
              D_LOG_FACT_REAL("load",
                              zero / zero));
    }
    d_internal_log_peer_record();
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "{\"timestamp\":\"2025-11-13T15:04:05.123Z\",\"severityText\":"
            "\"warning\",\"body\":\"port 1 is not one\",\"attributes\":"
            "{\"code\":\"t.net.bad_port\",\"module\":\"t.net\",\"port\":\"1\","
            "\"load\":\"NaN\"}}\n"
            "{\"timestamp\":\"2025-11-13T15:04:05.123Z\",\"severityText\":"
            "\"error\",\"body\":\"connecting to h took over 500 ms\","
            "\"attributes\":{\"code\":\"t.net.connect_timeout\",\"module\":"
            "\"t.net\",\"host\":\"h\",\"timeout_ms\":\"500\",\"peer.addr\":"
            "\"10.0.0.1\",\"peer.rtt\":1.5}}\n"));

#if D_CFG_LOG_RESOURCE
    // the resource: the service, and the process where there is one
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_internal_log_put("resource=true");
    (void)d_internal_log_put("service=probe");
    D_LOG(tnet,
          connect_timeout);
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 strstr(dj_internal_log_out.text,
                        ",\"resource\":{\"service.name\":\"probe\"")
                 != NULL);
#endif  // D_CFG_LOG_RESOURCE
#endif

    return;
}

/*
d_tests_log_json_utf8
  Invalid UTF-8 in a record's JSON, under log.json_utf8.
  Tests the following:
  - log.json_utf8=replace: each invalid run of a text, in a fact and in the
    body, becomes U+FFFD in JSON lines and OTLP; text lines keep the bytes
  - refuse: the record is not written, is counted in d_log_failures, and
    the stream stays able to take the next record, in JSON lines and OTLP
  - stream, the default: the stream's own choice, replace or refuse, the
    same way; a refusal leaves the stream as it was
*/
static
void
d_tests_log_json_utf8(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "invalid UTF-8 in JSON: log.json_utf8");
    d_internal_log_reset();

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    // replace: U+FFFD, in the fact and the body
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_put("format=json"))        &&
                   (d_internal_log_put("json_utf8=replace"))  &&
                   (!d_internal_log_put("json_utf8=escape")) ));
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF\xC3y"));
    D_TEST_CHECK(
        _suite,
        ( (d_internal_log_has("\"host\":\"x\xEF\xBF\xBD\xEF\xBF\xBDy\"")) &&
          (strstr(dj_internal_log_out.text,
                  "x\xFF") == NULL) ));

    // text lines keep the bytes
    d_internal_log_reset();
    (void)d_internal_log_put("json_utf8=refuse");
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF\xC3y"));
    D_TEST_CHECK(_suite,
                 d_internal_log_has("x\xFF\xC3y"));

    // refuse: nothing written, a failure counted, the next record written
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_internal_log_put("json_utf8=refuse");
    uint64_t failures = d_log_failures();
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF\xC3y"));
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 ( (dj_internal_log_out.text[0] == '\0')  &&
                   (d_log_failures() == failures + 1u)    &&
                   (d_ostream_is_ok(&dj_internal_log_out.os)) ));
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "fine"));
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_has("\"host\":\"fine\"")) &&
                   (d_log_failures() == failures + 1u) ));

    // OTLP refuses the same way
    d_internal_log_reset();
    (void)d_internal_log_put("format=otlp");
    (void)d_internal_log_put("json_utf8=refuse");
    failures = d_log_failures();
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF"));
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 ( (dj_internal_log_out.text[0] == '\0')  &&
                   (d_log_failures() == failures + 1u)    &&
                   (d_ostream_is_ok(&dj_internal_log_out.os)) ));

    // stream, the default: the stream's choice
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_ostream_set_utf8(&dj_internal_log_out.os,
                             D_OSTREAM_UTF8_REFUSE);
    failures = d_log_failures();
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF"));
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 ( (dj_internal_log_out.text[0] == '\0')       &&
                   (d_log_failures() == failures + 1u)         &&
                   (d_ostream_is_ok(&dj_internal_log_out.os))  &&
                   (d_ostream_utf8(&dj_internal_log_out.os) ==
                    D_OSTREAM_UTF8_REFUSE) ));
    (void)d_ostream_set_utf8(&dj_internal_log_out.os,
                             D_OSTREAM_UTF8_REPLACE);
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF"));
    D_TEST_CHECK(_suite,
                 d_internal_log_has("\"host\":\"x\xEF\xBF\xBD\""));

    // the setting's own choice wins for the record; the stream's comes back
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_internal_log_put("json_utf8=replace");
    (void)d_ostream_set_utf8(&dj_internal_log_out.os,
                             D_OSTREAM_UTF8_REFUSE);
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "x\xFF"));
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_has("\"host\":\"x\xEF\xBF\xBD\"")) &&
                   (d_ostream_utf8(&dj_internal_log_out.os) ==
                    D_OSTREAM_UTF8_REFUSE) ));
#endif

    return;
}

/*
d_tests_log_otlp
  The OTLP writer.
  Tests the following:
  - one ExportLogsServiceRequest a line: the resource, the module's scope,
    the record; times and integers as decimal strings; a nested fact as a
    kvlistValue; a double as doubleValue
  - a record's own facts under its module, as t.net names none for
    OpenTelemetry (log.otlp_names=scoped, the default); the facts within
    the nested one under their keys
*/
static
void
d_tests_log_otlp(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the OTLP/JSON writer");
    d_internal_log_reset();

#if !D_TESTS_LOG_DEFAULTS || !(defined(__unix__) || defined(__APPLE__))
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs', with "
                            "a process id");
#else
    {
        char expected[2048] = { 0 };

        (void)snprintf(
            expected,
            sizeof(expected),
            "{\"resourceLogs\":[{\"resource\":{\"attributes\":[{\"key\":"
            "\"service.name\",\"value\":{\"stringValue\":\"probe\"}},{\"key\":"
            "\"process.pid\",\"value\":{\"intValue\":\"%ld\"}}]},\"scopeLogs\":"
            "[{\"scope\":{\"name\":\"t.net\"},\"logRecords\":[{"
            "\"timeUnixNano\":\"1763046245123456789\",\"severityNumber\":17,"
            "\"severityText\":\"error\",\"body\":{\"stringValue\":"
            "\"connecting to h took over 500 ms\"},\"attributes\":[{\"key\":"
            "\"code\",\"value\":{\"stringValue\":\"t.net.connect_timeout\"}},"
            "{\"key\":\"module\",\"value\":{\"stringValue\":\"t.net\"}},"
            "{\"key\":\"t.net.host\",\"value\":{\"stringValue\":\"h\"}},"
            "{\"key\":\"t.net.timeout_ms\",\"value\":{\"intValue\":\"500\"}},"
            "{\"key\":\"t.net.peer\",\"value\":{\"kvlistValue\":{\"values\":["
            "{\"key\":\"addr\",\"value\":{\"stringValue\":\"10.0.0.1\"}},"
            "{\"key\":\"rtt\",\"value\":{\"doubleValue\":1.5}}]}}}]}]}]}]}\n",
            D_TESTS_LOG_PID());
        (void)d_internal_log_put("format=otlp");
        (void)d_internal_log_put("service=probe");
        d_internal_log_peer_record();
        D_TEST_CHECK(_suite,
                     d_internal_log_is(expected));
    }
#endif

    return;
}

/**
 * @brief A describer of lists: a level that holds one of texts and one of
 *        levels, with a list of integers in it, then a fact.
 *
 * @param[in,out] _sink  the sink.
 */
static
void
d_internal_log_lists(
    struct dj_desc_sink* _sink
)
{
    // a level refused ends the description here
    if (d_desc_enter(_sink, "route", NULL) == 0)
    {
        return;
    }

    if (d_desc_enter_list(_sink, "via", NULL) != 0)
    {
        (void)d_desc_emit(_sink, "city", NULL, d_ostream_value_text("Oslo"),
                          D_DESC_LAYER_STATE, 0u, D_DESC_TRUTH_OBSERVED);
        (void)d_desc_emit(_sink, "city", NULL, d_ostream_value_text("Rome"),
                          D_DESC_LAYER_STATE, 0u, D_DESC_TRUTH_OBSERVED);
        d_desc_leave(_sink);
    }

    if (d_desc_enter_list(_sink, "legs", NULL) != 0)
    {
        for (long leg = 1L; leg <= 2L; ++leg)
        {
            if (d_desc_enter(_sink, "leg", NULL) != 0)
            {
                (void)d_desc_emit(_sink, "km", NULL,
                                  d_ostream_value_long(leg),
                                  D_DESC_LAYER_STATE, 0u,
                                  D_DESC_TRUTH_OBSERVED);
                d_desc_leave(_sink);
            }
        }

        d_desc_leave(_sink);
    }

    (void)d_desc_emit(_sink, "done", NULL, d_ostream_value_bool(1),
                      D_DESC_LAYER_STATE, 0u, D_DESC_TRUTH_OBSERVED);
    d_desc_leave(_sink);

    return;
}

/**
 * @brief Writes a record with d_internal_log_lists's lists.
 */
static
void
d_internal_log_lists_record(void)
{
    struct dj_log_record record = { 0 };

    // the record, where the log takes it
    if (d_log_open(&record,
                   &dj_log_code_tnet_connect_timeout,
                   0u) != 0)
    {
        d_internal_log_lists(d_log_sink(&record));
        (void)d_log_close(&record);
    }

    return;
}

/*
d_tests_log_lists
  A list among a record's facts.
  Tests the following:
  - JSON lines: an array, of values and of objects; and under
    log.nesting=dotted an array under its dotted key, its items nested, and
    the fact after it dotted again
  - OTLP: an arrayValue, of AnyValues, an object in it a kvlistValue
*/
static
void
d_tests_log_lists(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "a list among the facts");

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    d_internal_log_lists_record();
    D_TEST_CHECK(_suite,
                 d_internal_log_has(
                     "\"route\":{\"via\":[\"Oslo\",\"Rome\"],\"legs\":"
                     "[{\"km\":1},{\"km\":2}],\"done\":true}}"));

    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    (void)d_internal_log_put("nesting=dotted");
    d_internal_log_lists_record();
    D_TEST_CHECK(_suite,
                 d_internal_log_has(
                     "\"route.via\":[\"Oslo\",\"Rome\"],\"route.legs\":"
                     "[{\"km\":1},{\"km\":2}],\"route.done\":true}"));

    d_internal_log_reset();
    (void)d_internal_log_put("format=otlp");
    d_internal_log_lists_record();
    D_TEST_CHECK(_suite,
                 d_internal_log_has(
                     "\"value\":{\"kvlistValue\":{\"values\":[{\"key\":"
                     "\"via\",\"value\":{\"arrayValue\":{\"values\":["
                     "{\"stringValue\":\"Oslo\"},{\"stringValue\":\"Rome\"}"
                     "]}}},{\"key\":\"legs\",\"value\":{\"arrayValue\":"
                     "{\"values\":[{\"kvlistValue\":{\"values\":[{\"key\":"
                     "\"km\",\"value\":{\"intValue\":\"1\"}}]}},"
                     "{\"kvlistValue\":{\"values\":[{\"key\":\"km\","
                     "\"value\":{\"intValue\":\"2\"}}]}}]}}},{\"key\":"
                     "\"done\",\"value\":{\"boolValue\":true}}]}}}]"));
#endif

    return;
}

/*
d_tests_log_otlp_names
  OpenTelemetry's names for a module's facts.
  Tests the following:
  - a module's table gives OpenTelemetry's name for a fact by its key, and
    none for a key it does not name, a key's prefix, another module's table,
    or a null
  - d_log_module_add refuses a names table with a key or a name given twice,
    or one empty, or none where it counts some
  - log.otlp_names: scoped writes the name, else the key under the module;
    otel the name, else the key; keys the key; a fact within another keeps
    its key, in that one's list; per module, as each setting is
  - JSON lines keep the keys
  - the djin declares each of its D_LOG_VARS variables
*/
static
void
d_tests_log_otlp_names(
    struct dj_test_suite* _suite
)
{
    static const struct dj_msg_fact_name key_twice[] =
    {
        { "a", "t.a" }, { "a", "t.b" }
    };
    static const struct dj_msg_fact_name name_twice[] =
    {
        { "a", "t.a" }, { "b", "t.a" }
    };
    static const struct dj_msg_fact_name name_empty[] =
    {
        { "a", "" }
    };
    static const struct dj_msg_module refused[] =
    {
        { "t.names_a", NULL, 0u, key_twice, 2u },
        { "t.names_b", NULL, 0u, name_twice, 2u },
        { "t.names_c", NULL, 0u, name_empty, 1u },
        { "t.names_d", NULL, 0u, NULL, 1u }
    };
    int    all_refused = 1;

    (void)d_test_suite_test(_suite,
                            "OpenTelemetry's names for facts");
    d_internal_log_reset();

    D_TEST_CHECK(_suite,
                 ( (d_internal_log_named_is(&dj_log_module_tnamed,
                                            "host",
                                            "server.address"))  &&
                   (d_internal_log_named_is(&dj_log_module_tnamed,
                                            "peer",
                                            "test.peer"))       &&
                   (d_internal_log_named_is(&dj_log_module_tnamed,
                                            "timeout_ms",
                                            NULL))              &&
                   (d_internal_log_named_is(&dj_log_module_tnamed,
                                            "hos",
                                            NULL))              &&
                   (d_internal_log_named_is(&dj_log_module_tnet,
                                            "host",
                                            NULL))              &&
                   (d_internal_log_named_is(NULL,
                                            "host",
                                            NULL))              &&
                   (d_internal_log_named_is(&dj_log_module_tnamed,
                                            NULL,
                                            NULL)) ));
    D_TEST_CHECK(_suite,
                 d_log_fact_otel_name(&dj_log_module_tnamed,
                                      "hostname",
                                      4u) != NULL);

    // every module in refused is refused
    for (size_t index = 0u;
         index < sizeof(refused) / sizeof(refused[0]);
         ++index)
    {
        if (d_log_module_add(&refused[index]) != -1)
        {
            all_refused = 0;
        }
    }

    D_TEST_CHECK(_suite,
                 all_refused);
    D_TEST_CHECK(_suite,
                 d_log_module_add(&dj_log_module_tnamed) == 0);

    // the djin declares every variable, log.otlp_names the last
    if (d_log_djin() != NULL)
    {
        const struct dj_option_env* const djin = d_log_djin();
        int                               declared = 1;

        // every setting of the log's djin is declared, with a name
        for (size_t index = 0u; index < (size_t)D_LOG_VARS; ++index)
        {
            if ( (djin->vars[index] == NULL) ||
                 (djin->vars[index]->name == NULL) )
            {
                declared = 0;
            }
        }

        D_TEST_CHECK(_suite,
                     ( (declared)                       &&
                       (djin->var_count == D_LOG_VARS)  &&
                       (strcmp(djin->vars[D_LOG_VAR_OTLP_NAMES]->name,
                               "otlp_names") == 0) ));
    }

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    // scoped, the default: the names, and t.named's other key under it
    (void)d_internal_log_put("format=otlp");
    d_internal_log_peer_of(&dj_log_code_tnamed_connect_timeout);
    D_TEST_CHECK(
        _suite,
        d_internal_log_has("{\"key\":\"module\",\"value\":{\"stringValue\":"
                           "\"t.named\"}},{\"key\":\"server.address\","
                           "\"value\":{\"stringValue\":\"h\"}},{\"key\":"
                           "\"t.named.timeout_ms\",\"value\":{\"intValue\":"
                           "\"500\"}},{\"key\":\"test.peer\",\"value\":"
                           "{\"kvlistValue\":{\"values\":[{\"key\":\"addr\","));

    // otel: the names, and the other key as it is
    d_internal_log_reset();
    (void)d_internal_log_put("format=otlp");
    D_TEST_CHECK(_suite,
                 d_internal_log_put("otlp_names=otel"));
    d_internal_log_peer_of(&dj_log_code_tnamed_connect_timeout);
    D_TEST_CHECK(
        _suite,
        d_internal_log_has("{\"key\":\"server.address\",\"value\":"
                           "{\"stringValue\":\"h\"}},{\"key\":\"timeout_ms\","
                           "\"value\":{\"intValue\":\"500\"}},{\"key\":"
                           "\"test.peer\","));

    // keys: every key as it is
    d_internal_log_reset();
    (void)d_internal_log_put("format=otlp");
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_put("otlp_names=keys")) &&
                   (!d_internal_log_put("otlp_names=dotted")) ));
    d_internal_log_peer_of(&dj_log_code_tnamed_connect_timeout);
    D_TEST_CHECK(_suite,
                 d_internal_log_has(
                     "{\"key\":\"host\",\"value\":{\"stringValue\":"
                     "\"h\"}},{\"key\":\"timeout_ms\",\"value\":"
                     "{\"intValue\":\"500\"}},{\"key\":\"peer\","));

    // per module: t.named's keys, t.net's still scoped
    d_internal_log_reset();
    (void)d_internal_log_put("format=otlp");
    D_TEST_CHECK(_suite,
                 d_internal_log_put("t_named.otlp_names=keys"));
    d_internal_log_peer_of(&dj_log_code_tnamed_connect_timeout);
    d_internal_log_peer_record();
    D_TEST_CHECK(
        _suite,
        ( (d_internal_log_has("{\"key\":\"host\",\"value\":{\"stringValue\":"
                          "\"h\"}}")) &&
          (d_internal_log_has("{\"key\":\"t.net.host\",\"value\":"
                              "{\"stringValue\":\"h\"}}")) ));

    // JSON lines: the keys
    d_internal_log_reset();
    (void)d_internal_log_put("format=json");
    d_internal_log_peer_of(&dj_log_code_tnamed_connect_timeout);
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_has("\"host\":\"h\",\"timeout_ms\":500,"
                                   "\"peer\":{\"addr\":")) &&
                   (strstr(dj_internal_log_out.text,
                           "server.address")
                    == NULL) ));
#endif

    return;
}

#if D_TESTS_LOG_DEFAULTS

/*
d_tests_log_caps_cut
  A body past D_CFG_LOG_BODY_MAX, built where the output is the default
  knobs'.
  Tests the following:
  - a body cut inside a two-byte character keeps no half of it
*/
static
void
d_tests_log_caps_cut(
    struct dj_test_suite* _suite
)
{
    char   host[D_CFG_LOG_BODY_MAX + 8] = { 0 };
    size_t at = 0u;

    d_internal_log_reset();

    // two-byte characters past the cap, so that the cut falls inside one
    for (at = 0u; at + 2u < sizeof(host); at += 2u)
    {
        host[at]      = (char)0xC3;
        host[at + 1u] = (char)0xA9;
    }

    host[at] = '\0';
    D_LOG(tnet,
          not_found,
          D_LOG_FACT_TEXT("host",
                          host));
    (void)d_internal_log_put("level=debug");
    D_LOG(tnet,
          not_found,
          D_LOG_FACT_TEXT("host",
                          host));
    (void)d_ostream_flush(&dj_internal_log_out.os);
    D_TEST_CHECK(_suite,
                 ( (strstr(dj_internal_log_out.text,
                           "no route to \xC3\xA9") != NULL) &&
                   (strstr(dj_internal_log_out.text,
                           "\xC3\xA9 host=") != NULL) ));

    return;
}

#endif  // D_TESTS_LOG_DEFAULTS

/*
d_tests_log_caps
  The caps on facts and depth.
  Tests the following:
  - past log.facts_max facts are counted, and written as the dropped count
  - past log.depth_max a describer's levels are refused
  - a body past D_CFG_LOG_BODY_MAX is cut where a character starts, by
    d_tests_log_caps_cut
*/
static
void
d_tests_log_caps(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "the caps");
    d_internal_log_reset();

#if !D_TESTS_LOG_DEFAULTS
    (void)d_test_suite_skip(_suite,
                            "its output is the default knobs'");
#else
    (void)d_internal_log_put("facts_max=1");
    D_LOG(tnet,
          connect_timeout,
          D_LOG_FACT_TEXT("host",
                          "a"),
          D_LOG_FACT_INT("timeout_ms",
                         1),
          D_LOG_FACT_BOOL("retry",
                          1));
    (void)d_internal_log_put("facts_max=8");
    (void)d_internal_log_put("depth_max=0");
    d_internal_log_peer_record();
    D_TEST_CHECK(
        _suite,
        d_internal_log_is(
            "2025-11-13T15:04:05.123Z error t.net.connect_timeout: connecting "
            "to a took over  ms host=a truncated=2\n"
            "2025-11-13T15:04:05.123Z error t.net.connect_timeout: connecting "
            "to h took over 500 ms host=h timeout_ms=500\n"));
    D_TEST_CHECK(_suite,
                 !d_internal_log_put("facts_max=100000"));
    d_tests_log_caps_cut(_suite);
#endif

    return;
}

// dj_tests_log_seen
//   struct: what a program's writer saw.
struct dj_tests_log_seen
{
    unsigned  records;
    uint32_t  severity;
    char      body[64];
    size_t    facts;
    uint64_t  time;
    uint64_t  observed;
};

/**
 * @brief A program's writer's record: it keeps what it is given.
 *
 * @param[in,out] _context  what it keeps, struct dj_tests_log_seen.
 * @param[in]     _os       unused.
 * @param[in]     _entry    the record.
 * @return 0.
 */
static
int
d_internal_log_writer_record(
    void*                      _context,
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    struct dj_tests_log_seen* const seen = (struct dj_tests_log_seen*)_context;

    (void)_os;
    ++seen->records;
    seen->severity = _entry->severity;
    seen->facts    = _entry->facts->count;
    seen->time     = _entry->time;
    seen->observed = _entry->observed;
    (void)snprintf(seen->body,
                   sizeof(seen->body),
                   "%.*s",
                   (int)_entry->body_size,
                   _entry->body);

    return 0;
}

#if D_TESTS_LOG_DEFAULTS

/*
d_tests_log_programs_destinations
  log.destination, and a stream that failed, built where the output is
  the default knobs'.
  Tests the following:
  - log.destination=none writes nothing, and fails nothing
  - a file: records appended, whole lines
  - a stream that failed counts the record as a failure
*/
static
void
d_tests_log_programs_destinations(
    struct dj_test_suite* _suite
)
{
    // none, then a file
    {
        const char* const path = "log_tests_destination.log";
        char              text[512] = { 0 };
        size_t            got = 0u;

        d_log_set_stream(NULL);
        (void)remove(path);
        D_TEST_CHECK(_suite,
                     ( (d_internal_log_put("destination=none")) &&
                       (d_log_init() == 0) ));
        D_LOG(tnet,
              connect_timeout);
        D_TEST_CHECK(_suite,
                     ( (d_internal_log_put("destination="
                                       "log_tests_destination.log")) &&
                       (d_log_init() == 0) ));
        D_LOG(tnet,
              connect_timeout,
              D_LOG_FACT_TEXT("host",
                              "db 1"),
              D_LOG_FACT_INT("timeout_ms",
                             500));
        D_LOG(tnet,
              connect_timeout,
              D_LOG_FACT_TEXT("host",
                              "db 1"),
              D_LOG_FACT_INT("timeout_ms",
                             500));
        d_log_shutdown();
        FILE* file = d_file_open_stream(path,
                                        "rb");

        // the file's text, read back where it opened
        if (file != NULL)
        {
            got = fread(text,
                        1u,
                        sizeof(text) - 1u,
                        file);
            (void)d_file_close_stream(file);
        }

        text[got] = '\0';
        D_TEST_CHECK(_suite,
                     strcmp(text,
                            D_TESTS_LOG_TEXT D_TESTS_LOG_TEXT)
                     == 0);
        (void)remove(path);
        d_internal_log_reset();
    }

    // a stream that failed
    {
        const uint64_t before = d_log_failures();

        (void)d_ostream_close(&dj_internal_log_out.os);
        D_LOG(tnet,
              connect_timeout);
        D_TEST_CHECK(_suite,
                     d_log_failures() == before + 1u);
        d_internal_log_reset();
    }

    return;
}

#else

/*
d_tests_log_programs_destinations
  Where the output is not the default knobs' the destinations are left
  unchecked.
*/
static
void
d_tests_log_programs_destinations(
    struct dj_test_suite* _suite
)
{
    (void)_suite;

    return;
}

#endif  // D_TESTS_LOG_DEFAULTS

/*
d_tests_log_programs
  A program's own writer, stream and clock.
  Tests the following:
  - a program's writer replaces log.format's, and is given the record
  - a record of a code found at run time, at a level given
  - log.destination and a stream that failed, by
    d_tests_log_programs_destinations
*/
static
void
d_tests_log_programs(
    struct dj_test_suite* _suite
)
{
    static const struct dj_log_writer WRITER =
        { NULL, d_internal_log_writer_record, NULL, NULL };
    struct dj_tests_log_seen seen = { 0 };
    const struct dj_desc_fact facts[] =
    {
        D_LOG_FACT_TEXT("host",
                        "found"),
        D_LOG_FACT_UINT("timeout_ms",
                        9u)
    };

    (void)d_test_suite_test(_suite,
                            "programs' writers and destinations");
    d_internal_log_reset();
    memset(&seen,
           0,
           sizeof(seen));
    (void)d_log_module_add(&dj_log_module_tnet);

    d_log_set_writer(&WRITER,
                     &seen);
    D_TEST_CHECK(_suite,
                 d_log_emit(d_log_code_find("t.net",
                                            5u,
                                            207u),
                            D_MSG_LEVEL_FATAL,
                            facts,
                            2u) == 0);
#if D_CFG_LOG_ENABLED && (D_CFG_LOG_LEVEL_MIN <= 21)
    D_TEST_CHECK(_suite,
                 ( (seen.records == 1u)                  &&
                   (seen.severity == D_MSG_LEVEL_FATAL)  &&
                   (seen.facts == ( (D_CFG_LOG_FACTS_MAX >= 2) ? 2u
                                    : (size_t)D_CFG_LOG_FACTS_MAX )) ));
#if D_CFG_LOG_CODES && (D_CFG_LOG_FACTS_MAX >= 2)
    D_TEST_CHECK(_suite,
                 strcmp(seen.body,
                        "connecting to found took over 9 ms") == 0);
#endif
#else
    D_TEST_CHECK(_suite,
                 seen.records == 0u);
#endif
    d_log_set_writer(NULL,
                     NULL);

    d_tests_log_programs_destinations(_suite);

    return;
}

/**
 * @brief Whether a time written in a form is the text expected, through a
 *        fixed stream over text of its own.
 *
 * @param[in] _time      ns since 1970, UTC.
 * @param[in] _how       the form, 0 to 7, as d_log_write_time has it.
 * @param[in] _expected  the text expected.
 * @return 1 when it is, 0 otherwise.
 */
static
int
d_internal_log_time_is(
    uint64_t    _time,
    uint32_t    _how,
    const char* _expected
)
{
    char                    text[64] = { 0 };
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               text,
                               sizeof(text),
                               1);
    d_log_write_time(&os,
                     _time,
                     _how);
    (void)d_ostream_close(&os);

    return (strcmp(text,
                   _expected) == 0) ? 1 : 0;
}

#if defined(__unix__) || defined(__APPLE__)

/*
d_tests_log_times_zone
  Local time with its offset, where the platform sets a zone by TZ.
  Tests the following:
  - local time with its offset, in a zone of a known offset
*/
static
void
d_tests_log_times_zone(
    struct dj_test_suite* _suite
)
{
    // the zone as it was, read through option_env's own reader; a zone too
    // long to keep whole is left as it is, and these checks skipped
    char          kept[64] = { 0 };
    size_t        length = 0u;
    const int32_t zone   = d_option_env_getenv_c(NULL,
                                                 "TZ",
                                                 kept,
                                                 sizeof(kept),
                                                 &length);

    (void)length;

    // a zone kept whole: these checks, then the zone put back
    if (zone >= 0)
    {
        (void)setenv("TZ",
                     "UTC+5",
                     1);
        tzset();
        D_TEST_CHECK(_suite,
                     d_internal_log_time_is(D_TESTS_TIME,
                                            5u,
                                            "2025-11-13T10:04:05.123-05:00"));
        (void)setenv("TZ",
                     "UTC-5:30",
                     1);
        tzset();
        D_TEST_CHECK(_suite,
                     d_internal_log_time_is(D_TESTS_TIME,
                                            4u,
                                            "2025-11-13T20:34:05+05:30"));

        // the zone put back: as it was where it was set, unset where not
        if (zone == 1)
        {
            (void)setenv("TZ",
                         kept,
                         1);
        }
        else
        {
            (void)unsetenv("TZ");
        }

        tzset();
    }

    return;
}

#else

/*
d_tests_log_times_zone
  Where the platform sets no zone by TZ, local time is left unchecked.
*/
static
void
d_tests_log_times_zone(
    struct dj_test_suite* _suite
)
{
    (void)_suite;

    return;
}

#endif  // __unix__ || __APPLE__

/*
d_tests_log_times
  Times, in UTC and local time, at each precision.
  Tests the following:
  - RFC 3339 in UTC at each precision, from the epoch, across a leap day,
    and at a year's last second
  - local time with its offset, by d_tests_log_times_zone
*/
static
void
d_tests_log_times(
    struct dj_test_suite* _suite
)
{
    const uint64_t leap = (uint64_t)1709208000u * 1000000000u + 5u;

    (void)d_test_suite_test(_suite,
                            "times");

    D_TEST_CHECK(_suite,
                 d_internal_log_time_is(0u,
                                        0u,
                                        "1970-01-01T00:00:00Z"));
    D_TEST_CHECK(_suite,
                 d_internal_log_time_is(D_TESTS_TIME,
                                        1u,
                                        "2025-11-13T15:04:05.123Z"));
    D_TEST_CHECK(_suite,
                 d_internal_log_time_is(D_TESTS_TIME,
                                        2u,
                                        "2025-11-13T15:04:05.123456Z"));
    D_TEST_CHECK(_suite,
                 d_internal_log_time_is(D_TESTS_TIME,
                                        3u,
                                        "2025-11-13T15:04:05.123456789Z"));
    D_TEST_CHECK(_suite,
                 d_internal_log_time_is(leap,
                                        3u,
                                        "2024-02-29T12:00:00.000000005Z"));
    D_TEST_CHECK(_suite,
                 d_internal_log_time_is((uint64_t)4102444799u *
                                        1000000000u,
                                        0u,
                                        "2099-12-31T23:59:59Z"));

    d_tests_log_times_zone(_suite);

    return;
}

/*
d_tests_log_held
  A record held open while others are written.
  Tests the following:
  - a record held open while another is written: both written, no lock held
  - a held record's time is when it opened; its observed time, when it was
    written, where log.observed_time is on
*/
static
void
d_tests_log_held(
    struct dj_test_suite* _suite
)
{
    static const struct dj_log_writer WRITER =
        { NULL, d_internal_log_writer_record, NULL, NULL };
    struct dj_tests_log_seen seen = { 0 };
    struct dj_log_record     held = { 0 };
    struct dj_log_settings   settings = { 0 };
    unsigned                 readings = 0u;

    (void)d_test_suite_test(_suite,
                            "a record held open: its times");
    d_internal_log_reset();
    (void)d_internal_log_put("observed_time=1");
    memset(&seen,
           0,
           sizeof(seen));
    (void)d_log_module_add(&dj_log_module_tnet);
    d_log_set_writer(&WRITER,
                     &seen);
    d_log_set_clock(d_internal_log_step,
                    &readings);
    d_log_settings(&settings,
                   &dj_log_module_tnet);

    // opened at the first reading; another record, readings 2 and 3
    int opened = d_log_open(&held,
                            &dj_log_code_tnet_connect_timeout,
                            D_MSG_LEVEL_FATAL);
    (void)d_log_emit(&dj_log_code_tnet_bad_port,
                     D_MSG_LEVEL_FATAL,
                     NULL,
                     0u);
    D_TEST_CHECK(_suite,
                 seen.records == ( (opened != 0) ? 1u : 0u ));

    // where the held record opened, closing it writes it
    if (opened != 0)
    {
        (void)d_log_close(&held);
        D_TEST_CHECK(_suite,
                     seen.records == 2u);
        D_TEST_CHECK(_suite,
                     seen.time == D_TESTS_TIME + 1000000000u);
        D_TEST_CHECK(_suite,
                     seen.observed ==
                     ( (settings.observed_time != 0u)
                           ? D_TESTS_TIME + 4000000000u
                           : seen.time ));
    }

    d_log_set_writer(NULL,
                     NULL);
    d_log_set_clock(d_internal_log_clock,
                    NULL);

    return;
}

/*
d_tests_log_checked
  d_log_module_check over a module's templates.
  Tests the following:
  - a module whose templates compile passes d_log_module_check
  - a template naming a fact its code does not list fails, named
  - a template with a block unclosed fails, named
  - with templates not built, every module passes
*/
static
void
d_tests_log_checked(
    struct dj_test_suite* _suite
)
{
    const struct dj_msg_code*        bad = NULL;
    struct dj_ostream_template_error error = { 0 };

    (void)d_test_suite_test(_suite,
                            "templates checked: d_log_module_check");
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_tnet,
                                    &bad,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_OK);
    D_TEST_CHECK(_suite,
                 bad == NULL);
    D_TEST_CHECK(_suite,
                 d_log_module_check(NULL,
                                    &bad,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_INVALID);
#if D_CFG_LOG_CODES
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_tbad,
                                    &bad,
                                    &error) ==
                 (int32_t)D_OSTREAM_TEMPLATE_UNKNOWN_FIELD);
    D_TEST_CHECK(_suite,
                 bad == &dj_log_code_tbad_unknown);
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_topen,
                                    &bad,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_NESTING);
    D_TEST_CHECK(_suite,
                 bad == &dj_log_code_topen_unclosed);
#else
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_tbad,
                                    &bad,
                                    &error) ==
                 (int32_t)D_OSTREAM_TEMPLATE_OK);
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_topen,
                                    &bad,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_OK);
#endif

    return;
}

/**
 * @brief Whether a table's templates all compile against their facts.
 *
 * @param[in] _module  the table.
 * @return 1 when they do, 0 otherwise.
 */
static
int
d_internal_log_below_compiles(
    const struct dj_msg_module* _module
)
{
    const struct dj_msg_code* bad = NULL;

    // a module's template that does not compile is named
    if (d_log_module_check(_module,
                           &bad,
                           NULL) !=
        (int32_t)D_OSTREAM_TEMPLATE_OK)
    {
        printf("      %s: %s does not compile\n",
               _module->name,
               ( (bad != NULL) &&
                 (bad->name != NULL) ) ? bad->name : "?");

        return 0;
    }

    return (bad == NULL) ? 1 : 0;
}

/*
d_tests_log_below
  The tables below the log.
  Tests the following:
  - the tables below the log register: d_log_codes_add
  - each one's templates compile: c/container's, the stream's, compress's
    and archive's
  - a code is found by its module and the number its enum gives it, sign
    and all; an answer (D_CONTAINER_STATUS_NO) and OK have no row
  - the stream's codes are dj_ostream_status's numbers; compress's and
    archive's are dj_pack_status's, the formal and the mechanical alike,
    each table in its own words for the same status
*/
static
void
d_tests_log_below(
    struct dj_test_suite* _suite
)
{
    const struct dj_msg_code* bad             = NULL;
    // the grades, held as int32_t before they meet D_MSG_GRADE's: MSVC 19.44
    // warns (C5287) on an operator between two enumerations' constants, even
    // where one is cast to int
    const int32_t             container_empty = d_log_grade_container_empty;
    const int32_t             ostream_failed  = d_log_grade_ostream_failed;
    const int32_t             ostream_closed  = d_log_grade_ostream_closed;

    (void)d_test_suite_test(_suite,
                            "the tables below the log");
    D_TEST_CHECK(_suite,
                 d_log_codes_add() == 0);
    D_TEST_CHECK(_suite,
                 d_log_module_check(&dj_log_module_container,
                                    &bad,
                                    NULL) ==
                 (int32_t)D_OSTREAM_TEMPLATE_OK);
    D_TEST_CHECK(_suite,
                 bad == NULL);
    D_TEST_CHECK(_suite,
                 ( (d_internal_log_below_compiles(&dj_log_module_ostream))   &&
                   (d_internal_log_below_compiles(&dj_log_module_compress))  &&
                   (d_internal_log_below_compiles(&dj_log_module_archive)) ));
    D_TEST_CHECK(_suite,
                 d_log_code_find("container",
                                 9u,
                                 (int32_t)D_CONTAINER_STATUS_INDEX_RANGE) ==
                     &dj_log_code_container_index_range);
    D_TEST_CHECK(_suite,
                 d_log_code_find("container",
                                 9u,
                                 (int32_t)D_CONTAINER_STATUS_OVERWRITTEN) ==
                     &dj_log_code_container_overwritten);
    D_TEST_CHECK(_suite,
                 d_log_code_find("container",
                                 9u,
                                 (int32_t)D_CONTAINER_STATUS_NO) == NULL);
    D_TEST_CHECK(_suite,
                 d_log_code_find("container",
                                 9u,
                                 (int32_t)D_CONTAINER_STATUS_OK) == NULL);
    D_TEST_CHECK(_suite,
                 container_empty == D_MSG_GRADE_SOFT);

    // the stream: dj_ostream_status's numbers, OK without a row
    D_TEST_CHECK(_suite,
                 ( (d_log_code_find("ostream",
                                    7u,
                                    (int32_t)D_OSTREAM_INVALID) ==
                       &dj_log_code_ostream_invalid)       &&
                   (d_log_code_find("ostream",
                                    7u,
                                    (int32_t)D_OSTREAM_UNSUPPORTED) ==
                        &dj_log_code_ostream_unsupported)  &&
                   (d_log_code_find("ostream",
                                    7u,
                                    (int32_t)D_OSTREAM_FAILED) ==
                        &dj_log_code_ostream_failed)       &&
                   (d_log_code_find("ostream",
                                    7u,
                                    (int32_t)D_OSTREAM_CLOSED) ==
                        &dj_log_code_ostream_closed)       &&
                   (d_log_code_find("ostream",
                                    7u,
                                    (int32_t)D_OSTREAM_OK) == NULL) ));
    D_TEST_CHECK(_suite,
                 ( (ostream_failed == D_MSG_GRADE_FAILED) &&
                   (ostream_closed == D_MSG_GRADE_REJECTED) ));

    // compress and archive: dj_pack_status's numbers, both kinds
    D_TEST_CHECK(_suite,
                 ( (d_log_code_find("compress",
                                    8u,
                                    (int32_t)D_PACK_STATUS_UNAVAILABLE) ==
                       &dj_log_code_compress_unavailable)        &&
                   (d_log_code_find("compress",
                                    8u,
                                    (int32_t)D_PACK_STATUS_WRONG_PASSWORD) ==
                        &dj_log_code_compress_wrong_password)    &&
                   (d_log_code_find("compress",
                                    8u,
                                    (int32_t)D_PACK_STATUS_BUFFER_TOO_SMALL) ==
                        &dj_log_code_compress_buffer_too_small)  &&
                   (d_log_code_find("compress",
                                    8u,
                                    (int32_t)D_PACK_STATUS_BACKEND_ERROR) ==
                        &dj_log_code_compress_backend_error)     &&
                   (d_log_code_find("compress",
                                    8u,
                                    (int32_t)D_PACK_STATUS_OK) == NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_log_code_find("archive",
                                    7u,
                                    (int32_t)D_PACK_STATUS_CORRUPT_INPUT) ==
                       &dj_log_code_archive_corrupt_input)  &&
                   (d_log_code_find("archive",
                                    7u,
                                    (int32_t)D_PACK_STATUS_SINK_ERROR) ==
                        &dj_log_code_archive_sink_error)    &&
                   (d_log_code_find("archive",
                                    7u,
                                    (int32_t)D_PACK_STATUS_OK) == NULL) ));
#if D_CFG_LOG_CODES
    D_TEST_CHECK(_suite,
                 strcmp(dj_log_code_archive_corrupt_input.text,
                        dj_log_code_compress_corrupt_input.text) != 0);
#endif
    D_TEST_CHECK(_suite,
                 ( (dj_log_module_compress.count == 10u)  &&
                   (dj_log_module_archive.count == 10u)   &&
                   (dj_log_module_ostream.count ==
                    (size_t)D_OSTREAM_STATUS_COUNT - 1u) ));

    return;
}


//==============================================================================
// 3.  THE SECTION
//==============================================================================

/*
d_tests_log
  The section's tests in the order the header's sections run, each under the
log's module and block.
*/
void
d_tests_log(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "log");
    (void)d_test_suite_block(_suite,
                             "log");

    d_tests_log_any_build(_suite);
    d_tests_log_levels(_suite);
    d_tests_log_codes(_suite);
    d_tests_log_signed(_suite);
    d_tests_log_classes(_suite);
    d_tests_log_threshold(_suite);
    d_tests_log_text(_suite);
    d_tests_log_json(_suite);
    d_tests_log_otlp(_suite);
    d_tests_log_lists(_suite);
    d_tests_log_otlp_names(_suite);
    d_tests_log_json_utf8(_suite);
    d_tests_log_caps(_suite);
    d_tests_log_programs(_suite);
    d_tests_log_times(_suite);
    d_tests_log_held(_suite);
    d_tests_log_checked(_suite);
    d_tests_log_below(_suite);

    d_log_set_stream(NULL);
    d_log_set_clock(NULL,
                    NULL);

    return;
}
