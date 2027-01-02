/*******************************************************************************
* djinterp [db]                                                    neo4j_tests.c
*
* Conformance tests for djinterp's Neo4j layer against a live server - Neo4j
* from 5.0, the Community edition enough - over whichever version of Bolt the
* two agree on. Where the answer depends on that, the check asks the handle and
* expects the matching answer, so one suite passes on every server the layer
* supports.
*   neo4j_wire_tests.h's suite tests each path of the layer over servers that
* are scripts; this one tests that the scripts are right: that Neo4j takes what
* the layer sends as the layer means it, and says what the layer expects.
*   Every node a test makes carries a label of the run's, made of a UUID the
* server gives, so that two runs against one server never meet, and all of them
* are deleted at the end.
*   Server: DJINTERP_TEST_NEO4J_URI (default bolt://127.0.0.1:7687),
* DJINTERP_TEST_NEO4J_USER (neo4j) and DJINTERP_TEST_NEO4J_PASSWORD (none) say
* where and as whom; the user needs to be an administrator, as neo4j is, since a
* test has the server end a connection. Give the password in the environment
* only, never in a file. The first test fails, saying why, when it cannot
* connect, and the others are skipped.
*   Build: CMake's c_neo4j_tests, or scripts/ci/check_db_neo4j.sh, which runs it
* across compilers, standards and releases.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_tests.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, malloc
#include <string.h>  // memset, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup
#include "../../../../../../inc/djinterp/c/dtime.h"  // d_monotonic_time_ms
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // threads
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_NET_ERROR_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// THE RUN
//==============================================================================

// dj_internal_tests_neo4j_live
//   struct: where the server is, whether it was reached, and the label of the
// run's nodes.
struct dj_internal_tests_neo4j_live
{
    char* uri;        // d_getenv_dup's copies; NULL: the default
    char* user;
    char* password;
    char  label[48];  // "" until the server was reached
    char  why[256];   // why it was not
};

// dj_internal_tests_neo4j_run
//   storage: the run.
static struct dj_internal_tests_neo4j_live dj_internal_tests_neo4j_run;

/**
 * @brief Connects to the run's server.
 *
 * @param[in]  _settings  settings for the handle; may be `NULL`.
 * @param[in]  _count     how many.
 * @param[out] _db        receives the handle; `NULL` on failure, the reason
 *                        kept in the run.
 * @return as d_neo4j_connect_with.
 */
static
int
d_internal_tests_neo4j_connect(
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db
)
{
    struct dj_internal_tests_neo4j_live* const run =
        &dj_internal_tests_neo4j_run;
    const struct dj_neo4j_options options =
    {
        NULL, (run->user) ? run->user
                          : "neo4j",
        run->password, NULL, 0u, (run->uri) ? run->uri
                                            : "bolt://127.0.0.1:7687"
    };
    char*     why    = NULL;
    const int result = d_neo4j_connect_with(&options,
                                            _settings,
                                            _count,
                                            _db,
                                            &why);

    if (result != 0)
    {
        snprintf(run->why,
                 sizeof(run->why),
                 "%s",
                 (why) ? why
                       : "no reason");
    }

    d_db_free(why);

    return result;
}

/*
d_tests_neo4j_live_open
  A variable that is not set leaves its default.
*/
bool
d_tests_neo4j_live_open(void)
{
    struct dj_internal_tests_neo4j_live* const run =
        &dj_internal_tests_neo4j_run;
    struct dj_neo4j* db   = NULL;
    char*            uuid = NULL;

    memset(run,
           0,
           sizeof(*run));
    (void)d_getenv_dup("DJINTERP_TEST_NEO4J_URI",
                       &run->uri);
    (void)d_getenv_dup("DJINTERP_TEST_NEO4J_USER",
                       &run->user);
    (void)d_getenv_dup("DJINTERP_TEST_NEO4J_PASSWORD",
                       &run->password);

    if ( (d_internal_tests_neo4j_connect(NULL,
                                         0u,
                                         &db) == 0) &&
         (d_neo4j_query_text(db,
                             &uuid,
                             "RETURN randomUUID()") == 0) )
    {
        snprintf(run->label,
                 sizeof(run->label),
                 "Dtest-%s",
                 uuid);
    }

    d_db_free(uuid);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_close
  The run's nodes, whichever tests failed before they deleted theirs.
*/
bool
d_tests_neo4j_live_close(void)
{
    struct dj_internal_tests_neo4j_live* const run =
        &dj_internal_tests_neo4j_run;
    struct dj_neo4j* db = NULL;

    if ( (run->label[0] != '\0') &&
         (d_internal_tests_neo4j_connect(NULL,
                                         0u,
                                         &db) == 0) )
    {
        struct dj_db_name_list names = { 0u, NULL };

        // what a test that failed may have left
        (void)d_neo4j_list_constraints(db,
                                       run->label,
                                       0u,
                                       &names);

        for (size_t i = 0u; i < names.count; ++i)
        {
            (void)d_neo4j_drop_constraint(db,
                                          names.names[i],
                                          D_DB_IF_EXISTS);
        }

        d_db_name_list_free(&names);
        names.count = 0u;
        (void)d_neo4j_list_indexes(db,
                                   run->label,
                                   0u,
                                   &names);

        for (size_t i = 0u; i < names.count; ++i)
        {
            (void)d_neo4j_drop_index(db,
                                     names.names[i],
                                     D_DB_IF_EXISTS);
        }

        d_db_name_list_free(&names);
        (void)d_neo4j_delete_nodes(db,
                                   run->label,
                                   NULL);
        (void)d_neo4j_close(db);
    }

    free(run->uri);
    free(run->user);
    free(run->password);
    memset(run,
           0,
           sizeof(*run));

    return true;
}

// D_TESTS_NEO4J_LIVE_OPEN
//   macro: opens a test's handle, `_db`, over the run's server; the test is
// skipped where that was not reached, and fails where it is gone. It returns
// from the test, which only a macro can.
#define D_TESTS_NEO4J_LIVE_OPEN(_db)                                           \
    do                                                                         \
    {                                                                          \
        if (dj_internal_tests_neo4j_run.label[0] == '\0')                      \
        {                                                                      \
            D_TEST_SKIP("no server to test against");                          \
        }                                                                      \
                                                                               \
        D_TEST_REQUIRE(d_internal_tests_neo4j_connect(NULL, 0u, &(_db)) == 0); \
    } while (0)

/**
 * @brief Counts the run's nodes that have a property of a value.
 *
 * @param[in,out] _db     a handle.
 * @param[in]     _value  the value of `k`.
 * @return how many; -1 where the statement failed.
 */
static
int64_t
d_internal_tests_neo4j_count(
    struct dj_neo4j* _db,
    int              _value
)
{
    int64_t count = -1;

    (void)d_neo4j_query_int64f(_db,
                               &count,
                               "MATCH (n:%I {k: %d}) RETURN count(n)",
                               dj_internal_tests_neo4j_run.label,
                               _value);

    return count;
}


//==============================================================================
// CONNECTIONS
//==============================================================================

/*
d_tests_neo4j_live_reach
  the server
  Tests the following:
  - it is reached, which every other test needs
  - its name, its version and the connection's; it answers a ping
*/
bool
d_tests_neo4j_live_reach(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db    = NULL;

    if (!D_TEST_EXPECT(label[0] != '\0'))
    {
        D_TEST_NOTE("no server: %s. DJINTERP_TEST_NEO4J_URI, _USER and "
                    "_PASSWORD name one",
                    dj_internal_tests_neo4j_run.why);

        return false;
    }

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_NOTE("%s, Bolt %u.%u",
                d_neo4j_server_agent(db),
                d_neo4j_bolt_version(db) / 100u,
                d_neo4j_bolt_version(db) % 100u);
    D_TEST_EXPECT(strncmp(d_neo4j_server_agent(db),
                          "Neo4j/",
                          6u) == 0);
    D_TEST_EXPECT(d_neo4j_server_at_least(db,
                                          5u,
                                          0u,
                                          0u));
    D_TEST_EXPECT(d_neo4j_bolt_version(db) >= 500u);
    D_TEST_EXPECT(d_neo4j_connection_id(db)[0] != '\0');
    D_TEST_EXPECT(d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_ping(db) == 0);
    D_TEST_EXPECT(d_neo4j_close(db) == 0);

    return true;
}

/*
d_tests_neo4j_live_features
  d_neo4j_supports against the server
  Tests the following:
  - a failure has a GQLSTATUS where the layer says so
  - a vector and a UUID are taken where it says so, and refused here where not
*/
bool
d_tests_neo4j_live_features(void)
{
    static const unsigned char uuid[16] = { 1u };
    const float                numbers[2] = { 1.0f, 2.0f };
    const struct dj_neo4j_entry vector = { "v",
                                           d_neo4j_value_vector(
                                               D_NEO4J_VECTOR_FLOAT32,
                                               numbers,
                                               2u) };
    const struct dj_neo4j_entry id     = { "v", d_neo4j_value_uuid(uuid) };
    struct dj_neo4j*            db     = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1/0") ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT((d_neo4j_error_gql_status(db)[0] != '\0') ==
                  d_neo4j_supports(db,
                                   D_NEO4J_FEATURE_GQL_STATUS));
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "RETURN $v",
                                      &vector,
                                      1u) ==
                  ((d_neo4j_supports(db,
                                     D_NEO4J_FEATURE_VECTOR))
                       ? 0
                       : D_DB_UNSUPPORTED));
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "RETURN $v",
                                      &id,
                                      1u) ==
                  ((d_neo4j_supports(db,
                                     D_NEO4J_FEATURE_UUID))
                       ? 0
                       : D_DB_UNSUPPORTED));
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_refused
  a sign-in that is refused
  Tests the following:
  - a user the server does not have: its code and its words
*/
bool
d_tests_neo4j_live_refused(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    const char* const uri   = dj_internal_tests_neo4j_run.uri;
    const struct dj_neo4j_options options =
    {
        NULL, label, "not a password", NULL, 0u, (uri) ? uri
                                                       : "bolt://127.0.0.1:7687"
    };
    struct dj_neo4j* db  = NULL;
    char*            why = NULL;

    if (label[0] == '\0')
    {
        D_TEST_SKIP("no server to test against");
    }

    D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) ==
                  D_NEO4J_ERROR_SECURITY_UNAUTHORIZED);
    D_TEST_EXPECT( (db == NULL)  &&
                   (why)         &&
                   (why[0] != '\0') );
    d_db_free(why);

    return true;
}

/*
d_tests_neo4j_live_routed
  the run's address as neo4j://
  Tests the following:
  - a server alone gives itself as its cluster's table, and is stayed with, for
    writing and for reading
*/
bool
d_tests_neo4j_live_routed(void)
{
    struct dj_internal_tests_neo4j_live* const run =
        &dj_internal_tests_neo4j_run;
    static const struct dj_neo4j_setting read[] =
    {
        { D_NEO4J_SETTING_ACCESS, D_NEO4J_ACCESS_READ, NULL }
    };
    const char* const given = (run->uri) ? run->uri
                                         : "bolt://127.0.0.1:7687";
    char              uri[300];  // filled before it is read

    if (run->label[0] == '\0')
    {
        D_TEST_SKIP("no server to test against");
    }

    // what follows the scheme's name stays, an +s among it
    if (strncmp(given,
                "bolt",
                4u) == 0)
    {
        snprintf(uri,
                 sizeof(uri),
                 "neo4j%s",
                 given + 4);
    }
    else
    {
        snprintf(uri,
                 sizeof(uri),
                 "%s",
                 given);
    }

    for (size_t i = 0u; i < 2u; ++i)
    {
        const struct dj_neo4j_options options =
        {
            NULL, (run->user) ? run->user
                              : "neo4j", run->password, NULL, 0u, uri
        };
        struct dj_neo4j* db     = NULL;
        char*            why    = NULL;
        int64_t          number = 0;

        if (!D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                                read,
                                                i,
                                                &db,
                                                &why) == 0))
        {
            D_TEST_NOTE("%s",
                        why);
        }

        D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                            &number,
                                            "RETURN 7") == 0) &&
                       (number == 7) );
        d_db_free(why);
        (void)d_neo4j_close(db);
    }

    return true;
}

/*
d_tests_neo4j_live_killed
  a connection the server ends
  Tests the following:
  - the next statement is the connection's failure, which may pass, and those
    after it find it closed
  - the handle connects again, and is another connection to the server
  - work is run again by itself over a new one
*/
bool
d_tests_neo4j_live_killed(void)
{
    struct dj_neo4j* db    = NULL;
    struct dj_neo4j* other = NULL;
    char             id[64];  // filled before it is read
    int64_t          number = 0;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);

    struct dj_neo4j_entry entry = { "id", d_neo4j_value_string(
                                              d_neo4j_connection_id(db)) };

    snprintf(id,
             sizeof(id),
             "%s",
             d_neo4j_connection_id(db));
    D_TEST_REQUIRE(d_neo4j_exec_params(other,
                                       "CALL dbms.killConnection($id)",
                                       &entry,
                                       1u) == 0);

    const int result = d_neo4j_exec(db,
                                    "RETURN 1");

    D_TEST_EXPECT(d_neo4j_result_is_connection(result));
    D_TEST_EXPECT(d_neo4j_result_is_transient(result));
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") == D_NEO4J_LAYER_CLOSED);
    D_TEST_REQUIRE(d_neo4j_reconnect(db) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_connection_id(db),
                         id) != 0);
    D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                        &number,
                                        "RETURN 2") == 0) &&
                   (number == 2) );
    (void)d_neo4j_close(db);
    (void)d_neo4j_close(other);

    return true;
}

/*
d_tests_neo4j_live_database
  the database statements run in
  Tests the following:
  - the summary names the user's home database, which may then be used by name
  - one there is none of fails the statement, and not the connection
*/
bool
d_tests_neo4j_live_database(void)
{
    struct dj_neo4j*        db = NULL;
    struct dj_neo4j_summary summary;  // filled before it is read
    char                    name[128];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT(summary.database[0] != '\0');
    snprintf(name,
             sizeof(name),
             "%s",
             summary.database);
    D_TEST_EXPECT(d_neo4j_use(db,
                              name) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") == 0);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "dtest.no.such") == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") ==
                  D_NEO4J_ERROR_DATABASE_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_begin(db) == D_NEO4J_ERROR_DATABASE_NOT_FOUND);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_use(db,
                              NULL) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") == 0);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_notifications
  what the server warns of
  Tests the following:
  - a label nobody has is a warning in the summary; with OFF there is none; with
    INFORMATION there is
*/
bool
d_tests_neo4j_live_notifications(void)
{
    static const char* const severities[3] = { NULL, "OFF", "INFORMATION" };
    struct dj_neo4j*         db            = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    const bool chooses = d_neo4j_supports(db,
                                          D_NEO4J_FEATURE_NOTIFICATIONS);

    (void)d_neo4j_close(db);

    for (size_t i = 0u;
         i < ((chooses) ? 3u
                        : 1u);
         ++i)
    {
        const struct dj_neo4j_setting setting = { D_NEO4J_SETTING_NOTIFICATIONS,
                                                  0ul, severities[i] };
        struct dj_neo4j_summary       summary;  // filled before it is read
        char*                         json = NULL;

        D_TEST_REQUIRE(d_internal_tests_neo4j_connect(&setting,
                                                      (i == 0u) ? 0u
                                                                : 1u,
                                                      &db) == 0);
        D_TEST_EXPECT(d_neo4j_execf(db,
                                    "MATCH (n:%I) RETURN n",
                                    "dtest no such label") == 0);
        D_TEST_REQUIRE(d_neo4j_summary(db,
                                       &summary) == 0);
        D_TEST_EXPECT(d_neo4j_value_to_json(summary.metadata,
                                            &json) == 0);
        D_TEST_EXPECT((strstr(json,
                              "UnknownLabelWarning") != NULL) ==
                      (i != 1u));
        d_db_free(json);
        (void)d_neo4j_close(db);
    }

    return true;
}


//==============================================================================
// VALUES
//==============================================================================

/*
d_tests_neo4j_live_values
  values sent and sent back
  Tests the following:
  - every type a parameter may have, at the edges of its sizes: what comes back
    equals what went
  - a vector and a UUID where the server has them
*/
bool
d_tests_neo4j_live_values(void)
{
    static const unsigned char uuid[16] = { 0x55u, 0x0Eu, 0x84u, 0x00u, 0xE2u,
                                            0x9Bu, 0x41u, 0xD4u, 0xA7u, 0x16u,
                                            0x44u, 0x66u, 0x55u, 0x44u, 0x00u,
                                            0x0Fu };
    const int8_t  i8[2]  = { -128, 127 };
    const int64_t i64[2] = { INT64_MIN, INT64_MAX };
    const double  f64[2] = { 0.1, -1e100 };
    const double  zero   = 0.0;
    const struct dj_neo4j_value items[3]   = { d_neo4j_value_integer(1),
                                               d_neo4j_value_string("two"),
                                               d_neo4j_value_null() };
    const struct dj_neo4j_entry entries[2] =
    {
        { "a b",  d_neo4j_value_list(items,
                                     3u) },
        { "none", d_neo4j_value_map(NULL,
                                    0u)   }
    };
    const struct dj_neo4j_value values[] =
    {
        d_neo4j_value_null(),
        d_neo4j_value_boolean(true),
        d_neo4j_value_boolean(false),
        d_neo4j_value_integer(0),
        d_neo4j_value_integer(-16),
        d_neo4j_value_integer(-17),
        d_neo4j_value_integer(127),
        d_neo4j_value_integer(-129),
        d_neo4j_value_integer(32768),
        d_neo4j_value_integer(2147483648ll),
        d_neo4j_value_integer(INT64_MIN),
        d_neo4j_value_integer(INT64_MAX),
        d_neo4j_value_float(-0.0),
        d_neo4j_value_float(0.1),
        d_neo4j_value_float(5e-324),
        d_neo4j_value_float(1.7976931348623157e308),
        d_neo4j_value_float(zero / zero),
        d_neo4j_value_float(-1.0 / zero),
        d_neo4j_value_string(""),
        d_neo4j_value_string("\xC3\xA9\xF0\x9F\x98\x80 'quoted' \\u0041"),
        d_neo4j_value_string_of("a\0b",
                                3u),
        d_neo4j_value_bytes("",
                            0u),
        d_neo4j_value_bytes("\0\xFF",
                            2u),
        d_neo4j_value_list(NULL,
                           0u),
        d_neo4j_value_list(items,
                           3u),
        d_neo4j_value_map(entries,
                          2u),
        d_neo4j_value_date(-719529),
        d_neo4j_value_date(365241780471),
        d_neo4j_value_time(86399999999999,
                           -64800),
        d_neo4j_value_local_time(1),
        d_neo4j_value_date_time(1700000000,
                                999999999,
                                20700,
                                NULL),
        d_neo4j_value_date_time(-1,
                                1,
                                0,
                                "Europe/Paris"),
        d_neo4j_value_local_date_time(-62135596801,
                                      5),
        d_neo4j_value_duration(14,
                               -3,
                               14706,
                               700000000),
        d_neo4j_value_duration(0,
                               0,
                               -1,
                               1),
        d_neo4j_value_point(D_NEO4J_SRID_WGS_84,
                            12.99,
                            55.61),
        d_neo4j_value_point_3d(D_NEO4J_SRID_CARTESIAN_3D,
                               1.0,
                               -2.0,
                               0.5),
        d_neo4j_value_vector(D_NEO4J_VECTOR_INT8,
                             i8,
                             2u),
        d_neo4j_value_vector(D_NEO4J_VECTOR_INT64,
                             i64,
                             2u),
        d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT64,
                             f64,
                             2u),
        d_neo4j_value_uuid(uuid)
    };
    struct dj_neo4j* db = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (size_t i = 0u; i < (sizeof(values) / sizeof(values[0])); ++i)
    {
        const struct dj_neo4j_entry  entry  = { "v", values[i] };
        struct dj_neo4j_cursor*      cursor = NULL;
        const struct dj_neo4j_value* record = NULL;

        // a type the connection's version of Bolt does not have
        if ( ( (values[i].type == D_NEO4J_TYPE_VECTOR) &&
               (!d_neo4j_supports(db,
                                  D_NEO4J_FEATURE_VECTOR)) ) ||
             ( (values[i].type == D_NEO4J_TYPE_UUID) &&
               (!d_neo4j_supports(db,
                                  D_NEO4J_FEATURE_UUID)) ) )
        {
            continue;
        }

        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &cursor,
                                            "RETURN $v",
                                            &entry,
                                            1u) == 0);
        D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                             &record) == 0) &&
                        (record != NULL) );

        if (!D_TEST_EXPECT(d_neo4j_value_equal(&record[0],
                                               &values[i])))
        {
            char* sent = NULL;
            char* back = NULL;

            (void)d_neo4j_value_to_json(&values[i],
                                        &sent);
            (void)d_neo4j_value_to_json(&record[0],
                                        &back);
            D_TEST_NOTE("value %lu, %s, came back as %s",
                        (unsigned long)i,
                        (sent) ? sent
                               : "?",
                        (back) ? back
                               : "?");
            d_db_free(sent);
            d_db_free(back);
        }

        D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    }

    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_texts
  the text of a value
  Tests the following:
  - a date, a time and a duration are written as the server's toString() writes
    them
*/
bool
d_tests_neo4j_live_texts(void)
{
    const struct dj_neo4j_value values[] =
    {
        d_neo4j_value_date(20811),
        d_neo4j_value_date(-719529),
        d_neo4j_value_date(2932897),
        d_neo4j_value_time(3600500000000,
                           3600),
        d_neo4j_value_time(0,
                           0),
        d_neo4j_value_time(0,
                           4521),
        d_neo4j_value_local_time(1),
        d_neo4j_value_date_time(1700000000,
                                500000000,
                                -12600,
                                NULL),
        d_neo4j_value_date_time(0,
                                0,
                                0,
                                NULL),
        d_neo4j_value_local_date_time(1700000000,
                                      5),
        d_neo4j_value_duration(14,
                               3,
                               14706,
                               700000000),
        d_neo4j_value_duration(0,
                               0,
                               -1,
                               500000000),
        d_neo4j_value_duration(0,
                               0,
                               -2,
                               1),
        d_neo4j_value_duration(0,
                               -1,
                               0,
                               0),
        d_neo4j_value_duration(-13,
                               0,
                               -3600,
                               0),
        d_neo4j_value_duration(0,
                               0,
                               0,
                               0),
        d_neo4j_value_duration(0,
                               0,
                               60,
                               0),
        d_neo4j_value_float(0.1),
        d_neo4j_value_float(3.0),
        d_neo4j_value_boolean(true),
        d_neo4j_value_integer(INT64_MIN)
    };
    struct dj_neo4j* db = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (size_t i = 0u; i < (sizeof(values) / sizeof(values[0])); ++i)
    {
        const struct dj_neo4j_entry entry = { "v", values[i] };
        struct dj_db_rows           rows  = { 0u, 0u, NULL, NULL };
        char*                       text  = NULL;

        D_TEST_EXPECT(d_neo4j_value_format(&values[i],
                                           &text) == 0);
        D_TEST_REQUIRE(d_neo4j_query_rows_params(db,
                                                 &rows,
                                                 "RETURN toString($v)",
                                                 &entry,
                                                 1u) == 0);
        D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                           d_test_text_cstr(rows.values[0].as.text));
        d_db_rows_free(&rows);
        d_db_free(text);
    }

    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_quoting
  texts and names written into Cypher
  Tests the following:
  - texts made to end their quotes, or to change what follows, read back as they
    are; the same as a property's name
*/
bool
d_tests_neo4j_live_quoting(void)
{
    static const char* const texts[] =
    {
        "plain", "it's", "a\"b", "a`b", "``", "\\", "\\'", "\\\\'",
        "\\u0027", "\\u0060", "' OR 1=1 //", "'}) RETURN 1 //", "a\nb\tc",
        "\xC3\xA9\xE2\x82\xAC", "$x", "/* c */", "\\n", "`}) DELETE n //"
    };
    struct dj_neo4j* db = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (size_t i = 0u; i < (sizeof(texts) / sizeof(texts[0])); ++i)
    {
        char* text = NULL;
        char* name = NULL;

        if (!D_TEST_EXPECT(d_neo4j_query_textf(db,
                                               &text,
                                               "RETURN %Q",
                                               texts[i]) == 0))
        {
            D_TEST_NOTE("%s",
                        d_neo4j_error_message(db));
        }

        D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                           d_test_text_cstr(texts[i]));

        if (!D_TEST_EXPECT(d_neo4j_query_textf(db,
                                               &name,
                                               "RETURN keys({%I: 1})[0]",
                                               texts[i]) == 0))
        {
            D_TEST_NOTE("%s",
                        d_neo4j_error_message(db));
        }

        D_TEST_EXPECT_TEXT(d_test_text_cstr(name),
                           d_test_text_cstr(texts[i]));
        d_db_free(text);
        d_db_free(name);
    }

    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_sizes
  large values
  Tests the following:
  - a text of three million bytes, bytes that fill more than a chunk, and a list
    of a hundred thousand, there and back
*/
bool
d_tests_neo4j_live_sizes(void)
{
    const size_t                 length = 3000000u;
    const size_t                 count  = 100000u;
    char* const                  text   = (char*)malloc(length);
    struct dj_neo4j_value* const items  =
        (struct dj_neo4j_value*)malloc(count * sizeof(*items));
    struct dj_neo4j*             db     = NULL;

    D_TEST_REQUIRE( (text) &&
                    (items) );

    for (size_t i = 0u; i < length; ++i)
    {
        text[i] = (char)('a' + (int)(i % 26u));
    }

    for (size_t i = 0u; i < count; ++i)
    {
        items[i] = d_neo4j_value_integer((int64_t)i * 1000003);
    }

    const struct dj_neo4j_value values[3] =
    {
        d_neo4j_value_string_of(text,
                                length),
        d_neo4j_value_bytes(text,
                            70000u),
        d_neo4j_value_list(items,
                           count)
    };

    if (dj_internal_tests_neo4j_run.label[0] == '\0')
    {
        free(text);
        free(items);
        D_TEST_SKIP("no server to test against");
    }

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (size_t i = 0u; i < 3u; ++i)
    {
        const struct dj_neo4j_entry  entry  = { "v", values[i] };
        struct dj_neo4j_cursor*      cursor = NULL;
        const struct dj_neo4j_value* record = NULL;

        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &cursor,
                                            "RETURN $v",
                                            &entry,
                                            1u) == 0);
        D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                             &record) == 0) &&
                        (record != NULL) );
        D_TEST_EXPECT(d_neo4j_value_equal(&record[0],
                                          &values[i]));
        D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    }

    (void)d_neo4j_close(db);
    free(text);
    free(items);

    return true;
}

/*
d_tests_neo4j_live_graph
  a small graph
  Tests the following:
  - a node's labels, properties and ids; a relationship's type and ends
  - a path that goes against its second relationship: its nodes in the order
    walked, each relationship with the ends it has
*/
bool
d_tests_neo4j_live_graph(void)
{
    const char* const            label  = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*             db     = NULL;
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    const char*                  name   = "";
    char*                        text   = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(d_neo4j_execf(db,
                                 "CREATE (a:%I:Person {k: 1, name: 'Ada'})"
                                 "-[:KNOWS {since: 1833}]->"
                                 "(b:%I {k: 1, name: 'Charles'})"
                                 "<-[:TAUGHT]-(c:%I {k: 1, name: 'Mary'})",
                                 label,
                                 label,
                                 label) == 0);

    char* const quoted = d_neo4j_quote_identifier(label);
    char        cypher[256];  // filled before it is read

    D_TEST_REQUIRE(quoted != NULL);
    snprintf(cypher,
             sizeof(cypher),
             "MATCH p = (a:%s {name: 'Ada'})-[r]->(b)<--(c) RETURN a, r, p",
             quoted);
    d_db_free(quoted);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        cypher,
                                        NULL,
                                        0u) == 0);
    D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                         &record) == 0)            &&
                    (record != NULL)                               &&
                    (record[0].type == D_NEO4J_TYPE_NODE)          &&
                    (record[1].type == D_NEO4J_TYPE_RELATIONSHIP)  &&
                    (record[2].type == D_NEO4J_TYPE_PATH) );

    const struct dj_neo4j_node* const         a    = record[0].as.node;
    const struct dj_neo4j_relationship* const link = record[1].as.relationship;
    const struct dj_neo4j_path* const         path = record[2].as.path;

    D_TEST_EXPECT( (a->label_count == 2u) &&
                   (a->element_id[0] != '\0') );
    D_TEST_EXPECT( (d_neo4j_value_to_text(d_neo4j_value_find(&record[0],
                                                             "name"),
                                          &name) == 0) &&
                   (strcmp(name,
                           "Ada") == 0) );
    D_TEST_EXPECT( (strcmp(link->type,
                           "KNOWS") == 0)        &&
                   (strcmp(link->start_element_id,
                           a->element_id) == 0)  &&
                   (d_neo4j_value_find(&record[1],
                                       "since")->as.integer ==
                        1833) );
    D_TEST_REQUIRE(path->length == 2u);
    D_TEST_EXPECT( (strcmp(path->nodes[0]->element_id,
                           a->element_id) == 0) &&
                   (strcmp(path->nodes[1]->element_id,
                           link->end_element_id) == 0) );
    D_TEST_EXPECT( (strcmp(path->relationships[1]->type,
                           "TAUGHT") == 0)                    &&
                   (strcmp(path->relationships[1]->start_element_id,
                           path->nodes[2]->element_id) == 0)  &&
                   (strcmp(path->relationships[1]->end_element_id,
                           path->nodes[1]->element_id) == 0) );
    D_TEST_EXPECT( (d_neo4j_value_to_json(&record[2],
                                          &text) == 0) &&
                   (strstr(text,
                           "Mary") != NULL) );
    d_db_free(text);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 1}) DETACH DELETE n",
                                label) == 0);
    (void)d_neo4j_close(db);

    return true;
}


//==============================================================================
// STATEMENTS
//==============================================================================

/*
d_tests_neo4j_live_counters
  what statements did
  Tests the following:
  - nodes, relationships, properties and labels, made and unmade
  - an index and a constraint, made and unmade; each statement's type
*/
bool
d_tests_neo4j_live_counters(void)
{
    const char* const       label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*        db    = NULL;
    struct dj_neo4j_summary summary;  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 2, a: 1})-[:R {b: 1}]->"
                                "(:%I:Other {k: 2})",
                                label,
                                label) == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT( (summary.type == D_NEO4J_QUERY_WRITE)          &&
                   (summary.counters.nodes_created == 2)          &&
                   (summary.counters.relationships_created == 1)  &&
                   (summary.counters.properties_set == 4)         &&
                   (summary.counters.labels_added == 3) );
    D_TEST_EXPECT( (summary.available_ms >= 0) &&
                   (summary.consumed_ms >= 0) );
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 2}) REMOVE n:Other, n.a "
                                "RETURN n",
                                label) == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT( (summary.type == D_NEO4J_QUERY_READ_WRITE)  &&
                   (summary.counters.labels_removed == 1)      &&
                   (summary.counters.properties_set == 1) );
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 2}) DETACH DELETE n",
                                label) == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT( (summary.counters.nodes_deleted == 2) &&
                   (summary.counters.relationships_deleted == 1) );
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (summary.type == D_NEO4J_QUERY_READ) );
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE INDEX %I FOR (n:%I) ON (n.a)",
                                label,
                                label) == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0)        &&
                   (summary.type == D_NEO4J_QUERY_SCHEMA)  &&
                   (summary.counters.indexes_added == 1) );
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "DROP INDEX %I",
                                label) == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (summary.counters.indexes_removed == 1) );
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_failures
  statements that fail
  Tests the following:
  - each as the code it has, its text read back to the same code, with words
  - the handle is fit for the next after each
*/
bool
d_tests_neo4j_live_failures(void)
{
    static const struct
    {
        const char* cypher;
        int         result;
    } rows[] =
    {
        { "RETURN 1 +", D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR },
        { "RETURN nosuch", D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR },
        { "RETURN 1/0", D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR },
        { "RETURN $x", D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING },
        { "WITH ['a', 1] AS l UNWIND l AS x RETURN x + date('2026-12-24')",
          D_NEO4J_ERROR_STATEMENT_TYPE_ERROR },
        { "CALL dtest.no.such()", D_NEO4J_ERROR_PROCEDURE_NOT_FOUND }
    };
    const char* const label  = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db     = NULL;
    int64_t           number = 0;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        const int result = d_neo4j_exec(db,
                                        rows[i].cypher);

        if (!D_TEST_EXPECT(result == rows[i].result))
        {
            D_TEST_NOTE("%s: %d, %s, %s",
                        rows[i].cypher,
                        result,
                        d_neo4j_error_name(db),
                        d_neo4j_error_message(db));
        }

        D_TEST_EXPECT(d_neo4j_error_message(db)[0] != '\0');
        D_TEST_EXPECT(d_neo4j_result_from_name(d_neo4j_error_name(db)) ==
                      result);
        D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                            &number,
                                            "RETURN 1") == 0) &&
                       (number == 1) );
    }

    // a constraint, and what breaks it
    D_TEST_EXPECT(
        d_neo4j_execf(db,
                      "CREATE CONSTRAINT %I FOR (n:%I) REQUIRE n.u IS "
                      "UNIQUE",
                      label,
                      label) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 3, u: 1})",
                                label) == 0);

    const int result = d_neo4j_execf(db,
                                     "CREATE (:%I {k: 3, u: 1})",
                                     label);

    D_TEST_EXPECT(result == D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED);
    D_TEST_EXPECT(d_neo4j_kind(result) == D_DB_VENDOR_KIND_CONSTRAINT);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               3) == 1);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "DROP CONSTRAINT %I",
                                label) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 3}) DELETE n",
                                label) ==
                  0);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_singles
  single values
  Tests the following:
  - each kind; the first of many records; a null; no record; a value of another
    type
*/
bool
d_tests_neo4j_live_singles(void)
{
    struct dj_neo4j* db     = NULL;
    int64_t          number = 7;
    double           real   = 7.0;
    bool             truth  = false;
    char*            text   = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                        &number,
                                        "UNWIND range(5, 100000) AS x RETURN "
                                        "x") == 0) &&
                   (number == 5) );
    D_TEST_EXPECT( (d_neo4j_query_double(db,
                                         &real,
                                         "RETURN 0.5") == 0) &&
                   (real == 0.5) );
    D_TEST_EXPECT( (d_neo4j_query_bool(db,
                                       &truth,
                                       "RETURN 1 < 2") == 0) &&
                   (truth) );
    D_TEST_EXPECT( (d_neo4j_query_text(db,
                                       &text,
                                       "RETURN date('2026-12-24')") == 0) &&
                   (strcmp(text,
                           "2026-12-24") == 0) );
    d_db_free(text);
    text = NULL;
    D_TEST_EXPECT( (d_neo4j_query_text(db,
                                       &text,
                                       "RETURN null") == 0) &&
                   (text == NULL) );
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "UNWIND [] AS x RETURN x") ==
                  D_DB_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "RETURN 'a'") ==
                  D_DB_MISMATCH);
    D_TEST_EXPECT(number == 5);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_rows
  a whole result
  Tests the following:
  - the columns as the statement names them, with their types; the values
  - more records than are asked for at a time
*/
bool
d_tests_neo4j_live_rows(void)
{
    struct dj_neo4j*  db   = NULL;
    struct dj_db_rows rows = { 0u, 0u, NULL, NULL };

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(d_neo4j_query_rows(db,
                                      &rows,
                                      "UNWIND range(1, 2500) AS i RETURN i, "
                                      "toString(i) AS text, i % 2 = 0, "
                                      "date('2026-12-24') AS day") == 0);
    D_TEST_REQUIRE( (rows.column_count == 4u) &&
                    (rows.row_count == 2500u) );
    D_TEST_EXPECT( (strcmp(rows.columns[0].name,
                           "i") == 0)                               &&
                   (strcmp(rows.columns[2].name,
                           "i % 2 = 0") ==
                        0)                                          &&
                   (rows.columns[0].type == D_DB_TYPE_BIG_INTEGER)  &&
                   (rows.columns[1].type == D_DB_TYPE_STRING)       &&
                   (rows.columns[2].type == D_DB_TYPE_BOOLEAN)      &&
                   (rows.columns[3].type == D_DB_TYPE_DATE) );

    for (size_t i = 0u; i < rows.row_count; ++i)
    {
        const struct dj_db_value* const row = d_db_rows_value(&rows,
                                                              i,
                                                              0u);

        D_TEST_REQUIRE( (row[0].as.integer == ((int64_t)i + 1)) &&
                        (strcmp(row[3].as.text,
                                "2026-12-24") == 0) );
    }

    d_db_rows_free(&rows);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_plan
  what the server says of how a statement runs
  Tests the following:
  - EXPLAIN gives a plan and no record, PROFILE a profile and the records
  - a plan nested deeper than the layer goes does not cost the statement its
    answer
*/
bool
d_tests_neo4j_live_plan(void)
{
    struct dj_neo4j*        db     = NULL;
    struct dj_neo4j_summary summary;  // filled before it is read
    int64_t                 number = 0;
    char                    cypher[4096] = "PROFILE WITH 1 AS x";

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "EXPLAIN RETURN 1") == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (d_neo4j_value_find(summary.metadata,
                                       "plan") != NULL) );
    D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                        &number,
                                        "PROFILE RETURN 3") == 0) &&
                   (number == 3) );
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (d_neo4j_value_find(summary.metadata,
                                       "profile") != NULL) );

    // an operator for each, two levels of the summary an operator
    for (int i = 0; i < 90; ++i)
    {
        const size_t at = strlen(cypher);

        snprintf(cypher + at,
                 sizeof(cypher) - at,
                 " UNWIND [x] AS y%d WITH x + 0 * y%d AS x",
                 i,
                 i);
    }

    const size_t length = strlen(cypher);

    snprintf(cypher + length,
             sizeof(cypher) - length,
             " RETURN x");
    number = 0;

    if (!D_TEST_EXPECT(d_neo4j_query_int64(db,
                                           &number,
                                           cypher) == 0))
    {
        D_TEST_NOTE("%s",
                    d_neo4j_error_message(db));
    }

    D_TEST_EXPECT(number == 1);
    (void)d_neo4j_close(db);

    return true;
}


//==============================================================================
// CURSORS
//==============================================================================

/*
d_tests_neo4j_live_cursor_large
  a result over many batches
  Tests the following:
  - ten thousand records, a hundred at a time, each once and in order; the same
    a page of seven at a time
*/
bool
d_tests_neo4j_live_cursor_large(void)
{
    static const struct dj_neo4j_setting fetch[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 100ul, NULL }
    };
    static const char            cypher[] =
        "UNWIND range(0, 9999) AS i RETURN i, 'x' AS x";
    struct dj_neo4j*             db     = NULL;
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    int64_t                      next   = 0;

    if (dj_internal_tests_neo4j_run.label[0] == '\0')
    {
        D_TEST_SKIP("no server to test against");
    }

    D_TEST_REQUIRE(d_internal_tests_neo4j_connect(fetch,
                                                  1u,
                                                  &db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        cypher,
                                        NULL,
                                        0u) == 0);

    while ( (d_neo4j_cursor_next(cursor,
                                 &record) == 0) &&
            (record) )
    {
        D_TEST_REQUIRE(record[0].as.integer == next);
        ++next;
    }

    D_TEST_EXPECT(next == 10000);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        cypher,
                                        NULL,
                                        0u) == 0);
    next = 0;

    for (;;)
    {
        struct dj_db_rows rows  = { 0u, 0u, NULL, NULL };
        bool              right = true;

        D_TEST_REQUIRE(d_neo4j_cursor_fetch(cursor,
                                            7u,
                                            &rows) == 0);

        for (size_t i = 0u; i < rows.row_count; ++i)
        {
            right = ( (right) &&
                      (d_db_rows_value(&rows,
                                       i,
                                       0u)->as.integer == next) );
            ++next;
        }

        const size_t count = rows.row_count;

        d_db_rows_free(&rows);
        D_TEST_REQUIRE(right);

        if (count < 7u)
        {
            break;
        }
    }

    D_TEST_EXPECT(next == 10000);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_cursor_early
  a result far too large to make, closed after a few records
  Tests the following:
  - in a transaction rolled back, the server is stopped at once
  - the handle is fit for the next
*/
bool
d_tests_neo4j_live_cursor_early(void)
{
    static const char            cypher[] =
        "UNWIND range(1, 100000) AS a UNWIND range(1, 100000) AS b "
        "RETURN a * b";
    struct dj_neo4j*             db     = NULL;
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    int64_t                      number = 0;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    const int64_t start = d_monotonic_time_ms();

    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        cypher,
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                        &record) == 0) &&
                   (record != NULL) );
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                        &number,
                                        "RETURN 4") == 0) &&
                   (number == 4) );

    // ten thousand million records would take the server many minutes
    D_TEST_EXPECT((d_monotonic_time_ms() - start) < 60000);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_cursor_several
  cursors side by side
  Tests the following:
  - two in a transaction, read in turns, each from the server
  - two outside one, read in turns, the first from what was read ahead
  - a statement between them
*/
bool
d_tests_neo4j_live_cursor_several(void)
{
    static const struct dj_neo4j_setting fetch[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 10ul, NULL }
    };
    struct dj_neo4j* db = NULL;

    if (dj_internal_tests_neo4j_run.label[0] == '\0')
    {
        D_TEST_SKIP("no server to test against");
    }

    D_TEST_REQUIRE(d_internal_tests_neo4j_connect(fetch,
                                                  1u,
                                                  &db) == 0);

    for (int inside = 0; inside < 2; ++inside)
    {
        struct dj_neo4j_cursor*      first  = NULL;
        struct dj_neo4j_cursor*      second = NULL;
        const struct dj_neo4j_value* one    = NULL;
        const struct dj_neo4j_value* two    = NULL;
        int64_t                      number = 0;

        if (inside == 1)
        {
            D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
        }

        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &first,
                                            "UNWIND range(1, 95) AS i RETURN i",
                                            NULL,
                                            0u) == 0);
        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &second,
                                            "UNWIND range(1, 95) AS i RETURN "
                                            "-i",
                                            NULL,
                                            0u) == 0);

        for (int64_t i = 1; i <= 95; ++i)
        {
            D_TEST_REQUIRE( (d_neo4j_cursor_next(first,
                                                 &one) == 0)  &&
                            (one != NULL)                     &&
                            (one[0].as.integer == i) );
            D_TEST_REQUIRE( (d_neo4j_cursor_next(second,
                                                 &two) == 0)  &&
                            (two != NULL)                     &&
                            (two[0].as.integer == -i) );

            if (i == 50)
            {
                D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                                    &number,
                                                    "RETURN 50") == 0) &&
                               (number == 50) );
            }
        }

        D_TEST_EXPECT( (d_neo4j_cursor_next(first,
                                            &one) == 0) &&
                       (one == NULL) );
        D_TEST_EXPECT(d_neo4j_cursor_close(first) == 0);
        D_TEST_EXPECT(d_neo4j_cursor_close(second) == 0);

        if (inside == 1)
        {
            D_TEST_EXPECT(d_neo4j_commit(db) == 0);
        }
    }

    (void)d_neo4j_close(db);

    return true;
}


//==============================================================================
// TRANSACTIONS
//==============================================================================

/*
d_tests_neo4j_live_transaction_ends
  what others see of a transaction
  Tests the following:
  - nothing before it is committed, all of it after; nothing where it is rolled
    back; the transaction sees its own
*/
bool
d_tests_neo4j_live_transaction_ends(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db    = NULL;
    struct dj_neo4j*  other = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 4})",
                                label) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               4) == 1);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(other,
                                               4) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(other,
                                               4) == 1);
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 4}) DELETE n",
                                label) ==
                  0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               4) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               4) == 1);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 4}) DELETE n",
                                label) ==
                  0);
    (void)d_neo4j_close(db);
    (void)d_neo4j_close(other);

    return true;
}

/*
d_tests_neo4j_live_transaction_failed
  a transaction one of whose statements fails
  Tests the following:
  - what it did before is undone, whether it is then rolled back or committed;
    the handle is fit for the next
*/
bool
d_tests_neo4j_live_transaction_failed(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db    = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    for (int commits = 0; commits < 2; ++commits)
    {
        D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
        D_TEST_EXPECT(d_neo4j_execf(db,
                                    "CREATE (:%I {k: 5})",
                                    label) == 0);
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "RETURN 1/0") ==
                      D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
        D_TEST_EXPECT(d_neo4j_in_failed_transaction(db));
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "RETURN 1") ==
                      D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
        D_TEST_EXPECT(((commits == 1) ? d_neo4j_commit(db)
                                      : d_neo4j_rollback(db)) ==
                      ((commits == 1)
                           ? D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED
                           : 0));
        D_TEST_EXPECT(!d_neo4j_in_transaction(db));
        D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                                   5) == 0);
    }

    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_transaction_options
  how a transaction is begun
  Tests the following:
  - one for reading refuses a write
  - its metadata is what SHOW TRANSACTIONS says of it
  - its limit of time ends a statement that passes it
*/
bool
d_tests_neo4j_live_transaction_options(void)
{
    const char* const     label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j_entry mark  = { "dtest", d_neo4j_value_string(label) };
    struct dj_neo4j_transaction_options options = { D_NEO4J_ACCESS_READ, 0l,
                                                    NULL, 0u, 0l };
    struct dj_neo4j*  db   = NULL;
    char*             text = NULL;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(d_neo4j_begin_with(db,
                                      &options) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 6})",
                                label) ==
                  D_NEO4J_ERROR_STATEMENT_ACCESS_MODE);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    options.access         = D_NEO4J_ACCESS_WRITE;
    options.metadata       = &mark;
    options.metadata_count = 1u;
    D_TEST_REQUIRE(d_neo4j_begin_with(db,
                                      &options) == 0);
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     &text,
                                     "SHOW TRANSACTIONS YIELD metaData "
                                     "WHERE metaData.dtest IS NOT NULL "
                                     "RETURN metaData.dtest") == 0);
    D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                       d_test_text_cstr(label));
    d_db_free(text);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    options.metadata_count = 0u;
    options.timeout_ms     = 300l;
    D_TEST_REQUIRE(d_neo4j_begin_with(db,
                                      &options) == 0);

    const int64_t start  = d_monotonic_time_ms();
    const int     result = d_neo4j_exec(db,
                                        "UNWIND range(1, 100000) AS a "
                                        "UNWIND range(1, 100000) AS b "
                                        "RETURN sum(a * b)");

    if (!D_TEST_EXPECT(
             (result ==
              D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION) ||
             (result == D_NEO4J_ERROR_TRANSACTION_TIMED_OUT) ))
    {
        D_TEST_NOTE("%d: %s",
                    result,
                    d_neo4j_error_message(db));
    }

    D_TEST_EXPECT((d_monotonic_time_ms() - start) < 60000);
    (void)d_neo4j_rollback(db);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_transaction_bookmarks
  what one connection wrote, and another reads
  Tests the following:
  - a commit has a bookmark, another each time
  - a handle told to wait for it sees what was written; one told to wait for
    what is none is refused
*/
bool
d_tests_neo4j_live_transaction_bookmarks(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db    = NULL;
    struct dj_neo4j*  other = NULL;
    char              first[512];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 7})",
                                label) == 0);
    snprintf(first,
             sizeof(first),
             "%s",
             d_neo4j_bookmark(db));
    D_TEST_EXPECT(first[0] != '\0');
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {k: 7})",
                                label) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_bookmark(db),
                         first) != 0);

    const char* const marks[1] = { d_neo4j_bookmark(db) };
    const char* const none[1]  = { "dtest" };

    D_TEST_EXPECT(d_neo4j_set_bookmarks(other,
                                        marks,
                                        1u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(other,
                                               7) == 2);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(other,
                                        none,
                                        1u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(other,
                               "RETURN 1") ==
                  D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(other,
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 7}) DELETE n",
                                label) ==
                  0);
    (void)d_neo4j_close(db);
    (void)d_neo4j_close(other);

    return true;
}

/**
 * @brief A transaction's work: a node, and then what it was told.
 *
 * @param[in,out] _db    the handle.
 * @param[in]     _user  an int, what to return.
 * @return the statement's failure, or the int.
 */
static
int
d_internal_tests_neo4j_node(
    struct dj_neo4j* _db,
    void*            _user
)
{
    const int result = d_neo4j_execf(_db,
                                     "CREATE (:%I {k: 8})",
                                     dj_internal_tests_neo4j_run.label);

    return (result == 0) ? *(const int*)_user
                         : result;
}

/*
d_tests_neo4j_live_transact
  work in a transaction of its own
  Tests the following:
  - work that returns 0 lasts; work that returns anything else is undone
*/
bool
d_tests_neo4j_live_transact(void)
{
    struct dj_neo4j* db   = NULL;
    int              well = 0;
    int              ill  = -99;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_node,
                                   &ill) == -99);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               8) == 0);
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_node,
                                   &well) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_count(db,
                                               8) == 1);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "MATCH (n:%I {k: 8}) DELETE n",
                                dj_internal_tests_neo4j_run.label) == 0);
    (void)d_neo4j_close(db);

    return true;
}

// dj_internal_tests_neo4j_side
//   struct: one of two transactions that lock two nodes, each in the other's
// order.
struct dj_internal_tests_neo4j_side
{
    struct dj_neo4j* db;      // its handle
    int              first;   // the node it locks first: `side`, 0 or 1
    int              runs;    // how often it was run
    int              result;  // what came of it
};

/**
 * @brief A side's work: locks its first node, gives the other side time to lock
 *        its own, and then wants that one.
 *
 * @param[in,out] _db    the handle.
 * @param[in,out] _user  a struct dj_internal_tests_neo4j_side.
 * @return the first failure, or 0.
 */
static
int
d_internal_tests_neo4j_lock(
    struct dj_neo4j* _db,
    void*            _user
)
{
    static const char add[] =
        "MATCH (n:%I {k: 9, side: %d}) SET n.count = n.count + 1";
    struct dj_internal_tests_neo4j_side* const side =
        (struct dj_internal_tests_neo4j_side*)_user;
    const char* const label  = dj_internal_tests_neo4j_run.label;
    int               result = d_neo4j_execf(_db,
                                             add,
                                             label,
                                             side->first);

    ++side->runs;

    // the first try alone is meant to meet the other's
    if ( (result == 0) &&
         (side->runs == 1) )
    {
        (void)d_sleep_ms(500ul);
    }

    return (result == 0) ? d_neo4j_execf(_db,
                                         add,
                                         label,
                                         1 - side->first)
                         : result;
}

/**
 * @brief A side's thread.
 *
 * @param[in,out] _user  a struct dj_internal_tests_neo4j_side.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_neo4j_side_run(
    void* _user
)
{
    struct dj_internal_tests_neo4j_side* const side =
        (struct dj_internal_tests_neo4j_side*)_user;

    side->result = d_neo4j_transact(side->db,
                                    NULL,
                                    d_internal_tests_neo4j_lock,
                                    side);

    return D_THREAD_SUCCESS;
}

/*
d_tests_neo4j_live_transact_deadlock
  two transactions that lock each other out
  Tests the following:
  - the server ends one, whose work is run again, and both are committed: each
    node counts two
*/
bool
d_tests_neo4j_live_transact_deadlock(void)
{
    struct dj_internal_tests_neo4j_side sides[2] =
    {
        { NULL, 0, 0, -1 }, { NULL, 1, 0, -1 }
    };
    const char* const label = dj_internal_tests_neo4j_run.label;
    dj_thread_t       threads[2];
    int64_t           count = 0;

    D_TESTS_NEO4J_LIVE_OPEN(sides[0].db);
    D_TESTS_NEO4J_LIVE_OPEN(sides[1].db);
    D_TEST_EXPECT(
        d_neo4j_execf(sides[0].db,
                      "UNWIND [0, 1] AS side CREATE (:%I {k: 9, side: "
                      "side, count: 0})",
                      label) == 0);

    for (size_t i = 0u; i < 2u; ++i)
    {
        D_TEST_REQUIRE(d_thread_create(&threads[i],
                                       d_internal_tests_neo4j_side_run,
                                       &sides[i]) == D_MUTEX_SUCCESS);
    }

    for (size_t i = 0u; i < 2u; ++i)
    {
        (void)d_thread_join(threads[i],
                            NULL);
        D_TEST_EXPECT(sides[i].result == 0);
    }

    D_TEST_NOTE("the two were run %d and %d times",
                sides[0].runs,
                sides[1].runs);
    D_TEST_EXPECT((sides[0].runs + sides[1].runs) >= 3);
    D_TEST_EXPECT((d_neo4j_query_int64f(sides[0].db,
                                        &count,
                                        "MATCH (n:%I {k: 9}) WHERE n.count = 2 "
                                        "RETURN count(n)",
                                        label) == 0) &&
                  (count == 2) );
    D_TEST_EXPECT(d_neo4j_execf(sides[0].db,
                                "MATCH (n:%I {k: 9}) DELETE n",
                                label) == 0);
    (void)d_neo4j_close(sides[0].db);
    (void)d_neo4j_close(sides[1].db);

    return true;
}


//==============================================================================
// THE CATALOG
//==============================================================================

/**
 * @brief Whether a list has a name.
 *
 * @param[in] _names  the list.
 * @param[in] _name   the name.
 * @return whether it has.
 */
static
bool
d_internal_tests_neo4j_listed(
    const struct dj_db_name_list* _names,
    const char*                   _name
)
{
    for (size_t i = 0u; i < _names->count; ++i)
    {
        if (strcmp(_names->names[i],
                   _name) == 0)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether the server is an Enterprise one.
 *
 * @param[in,out] _db  a handle.
 * @return whether it says so.
 */
static
bool
d_internal_tests_neo4j_enterprise(
    struct dj_neo4j* _db
)
{
    char* edition = NULL;

    (void)d_neo4j_query_text(_db,
                             &edition,
                             "CALL dbms.components() YIELD name, edition "
                             "WHERE name = 'Neo4j Kernel' RETURN edition");

    const bool enterprise = ( (edition) &&
                              (strcmp(edition,
                                      "enterprise") == 0) );

    d_db_free(edition);

    return enterprise;
}

/*
d_tests_neo4j_live_databases
  the server's databases
  Tests the following:
  - "system" and the one in use are listed, and there in capitals too; another
    is not
  - the one in use by its own name, whatever it was set by
  - created and dropped on an Enterprise server; on another, its refusal
*/
bool
d_tests_neo4j_live_databases(void)
{
    struct dj_neo4j*       db      = NULL;
    struct dj_db_name_list names   = { 0u, NULL };
    char*                  current = NULL;
    char*                  again   = NULL;
    char                   capitals[128];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(d_neo4j_current_database(db,
                                            &current) == 0);
    D_TEST_REQUIRE(d_neo4j_list_databases(db,
                                          &names) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_listed(&names,
                                                "system"));
    D_TEST_EXPECT(d_internal_tests_neo4j_listed(&names,
                                                current));
    d_db_name_list_free(&names);
    snprintf(capitals,
             sizeof(capitals),
             "%s",
             current);

    for (size_t i = 0u; capitals[i] != '\0'; ++i)
    {
        capitals[i] = (char)(( (capitals[i] >= 'a') &&
                               (capitals[i] <= 'z') )
                                 ? (capitals[i] - 'a') + 'A'
                                 : capitals[i]);
    }

    D_TEST_EXPECT(d_neo4j_has_database(db,
                                       current));
    D_TEST_EXPECT(d_neo4j_has_database(db,
                                       capitals));
    D_TEST_EXPECT(!d_neo4j_has_database(db,
                                        "dtest.no.such"));
    D_TEST_EXPECT(d_neo4j_use(db,
                              capitals) == 0);
    D_TEST_REQUIRE(d_neo4j_current_database(db,
                                            &again) == 0);
    D_TEST_EXPECT_TEXT(d_test_text_cstr(again),
                       d_test_text_cstr(current));
    d_db_free(again);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "system") == 0);
    D_TEST_REQUIRE(d_neo4j_current_database(db,
                                            &again) == 0);
    D_TEST_EXPECT_TEXT(d_test_text_cstr(again),
                       d_test_text_cstr("system"));
    d_db_free(again);
    D_TEST_EXPECT(d_neo4j_has_database(db,
                                       current));
    d_db_free(current);

    if (d_internal_tests_neo4j_enterprise(db))
    {
        D_TEST_EXPECT(d_neo4j_create_database(db,
                                              "dtest-made",
                                              D_DB_IF_NOT_EXISTS) == 0);
        D_TEST_EXPECT(d_neo4j_create_database(
            db,
            "dtest-made",
            0u) == D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND);
        D_TEST_EXPECT(d_neo4j_has_database(db,
                                           "dtest-made"));
        D_TEST_EXPECT(d_neo4j_drop_database(db,
                                            "dtest-made",
                                            0u) == 0);
        D_TEST_EXPECT(
            d_neo4j_drop_database(db,
                                  "dtest-made",
                                  0u) == D_NEO4J_ERROR_DATABASE_NOT_FOUND);
        D_TEST_EXPECT(d_neo4j_drop_database(db,
                                            "dtest-made",
                                            D_DB_IF_EXISTS) == 0);
    }
    else
    {
        const int refused =
            D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND;

        D_TEST_EXPECT(d_neo4j_create_database(db,
                                              "dtest-made",
                                              0u) == refused);
        D_TEST_EXPECT(d_neo4j_drop_database(db,
                                            "dtest-made",
                                            D_DB_IF_EXISTS) == refused);
    }

    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_labels
  labels, types and properties, as nodes and relationships have them
  Tests the following:
  - none before, each there once made, by a name with a tick and a space
  - counted, of a label, of a type, and in all; the properties of each
  - 25,000 nodes deleted in lots; the label, the type and the counts gone
*/
bool
d_tests_neo4j_live_labels(void)
{
    struct dj_neo4j*       db    = NULL;
    struct dj_db_name_list names = { 0u, NULL };
    int64_t                count = -1;
    int64_t                all   = -1;
    char                   label[64];  // filled before it is read
    char                   type[64];   // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    snprintf(label,
             sizeof(label),
             "%s ` a",
             dj_internal_tests_neo4j_run.label);
    snprintf(type,
             sizeof(type),
             "%s ` r",
             dj_internal_tests_neo4j_run.label);
    D_TEST_EXPECT(!d_neo4j_has_label(db,
                                     label));
    D_TEST_EXPECT(!d_neo4j_has_relationship_type(db,
                                                 type));
    D_TEST_EXPECT( (d_neo4j_count_nodes(db,
                                        label,
                                        &count) == 0) &&
                   (count == 0) );
    D_TEST_REQUIRE(
        d_neo4j_execf(db,
                      "UNWIND range(1, 25000) AS i CREATE (n:%I:%I {k: i}) "
                      "WITH n WHERE n.k <= 3 SET n.name = 'x' "
                      "CREATE (n)-[:%I {since: 1}]->(n)",
                      label,
                      dj_internal_tests_neo4j_run.label,
                      type) == 0);
    D_TEST_EXPECT(d_neo4j_has_label(db,
                                    label));
    D_TEST_EXPECT(d_neo4j_has_relationship_type(db,
                                                type));
    D_TEST_REQUIRE(d_neo4j_list_labels(db,
                                       &names) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_listed(&names,
                                                label));
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_list_relationship_types(db,
                                                   &names) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_listed(&names,
                                                type));
    d_db_name_list_free(&names);
    D_TEST_EXPECT( (d_neo4j_count_nodes(db,
                                        label,
                                        &count) == 0) &&
                   (count == 25000) );
    D_TEST_EXPECT( (d_neo4j_count_nodes(db,
                                        NULL,
                                        &all) == 0) &&
                   (all >= count) );
    D_TEST_EXPECT( (d_neo4j_count_relationships(db,
                                                type,
                                                &count) == 0) &&
                   (count == 3) );
    D_TEST_EXPECT( (d_neo4j_count_relationships(db,
                                                NULL,
                                                &all) == 0) &&
                   (all >= count) );

    // properties
    D_TEST_EXPECT(d_neo4j_has_property(db,
                                       label,
                                       "name",
                                       0u));
    D_TEST_EXPECT(!d_neo4j_has_property(db,
                                        label,
                                        "since",
                                        0u));
    D_TEST_EXPECT(d_neo4j_has_property(db,
                                       type,
                                       "since",
                                       D_NEO4J_RELATIONSHIPS));
    D_TEST_REQUIRE(d_neo4j_list_properties(db,
                                           label,
                                           0u,
                                           &names) == 0);
    D_TEST_EXPECT( (names.count == 2u)  &&
                   (strcmp(names.names[0],
                           "k") == 0)   &&
                   (strcmp(names.names[1],
                           "name") == 0) );
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_list_properties(db,
                                           type,
                                           D_NEO4J_RELATIONSHIPS,
                                           &names) == 0);
    D_TEST_EXPECT( (names.count == 1u) &&
                   (strcmp(names.names[0],
                           "since") == 0) );
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_list_properties(db,
                                           NULL,
                                           0u,
                                           &names) == 0);
    D_TEST_EXPECT( (d_internal_tests_neo4j_listed(&names,
                                                  "name")) &&
                   (d_internal_tests_neo4j_listed(&names,
                                                  "since")) );
    d_db_name_list_free(&names);

    // gone
    D_TEST_EXPECT( (d_neo4j_delete_relationships(db,
                                                 type,
                                                 &count) == 0) &&
                   (count == 3) );
    D_TEST_EXPECT(!d_neo4j_has_relationship_type(db,
                                                 type));
    D_TEST_EXPECT( (d_neo4j_delete_nodes(db,
                                         label,
                                         &count) == 0) &&
                   (count == 25000) );
    D_TEST_EXPECT(!d_neo4j_has_label(db,
                                     label));
    D_TEST_EXPECT( (d_neo4j_count_nodes(db,
                                        label,
                                        &count) == 0) &&
                   (count == 0) );
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_constraints
  a constraint of uniqueness
  Tests the following:
  - created once, by its name or by what it is on; again with the flag
  - kept: a second node of the value is refused, and one that breaks it stops
    another from being made
  - listed and described, with the index it owns, which cannot go alone
  - dropped once; again with the flag
  - one of Enterprise's kinds, made or refused
*/
bool
d_tests_neo4j_live_constraints(void)
{
    const char* const      label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*       db    = NULL;
    struct dj_db_name_list names = { 0u, NULL };
    struct dj_db_rows      rows  = { 0u, 0u, NULL, NULL };
    int                    result = 0;
    char                   name[64];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    snprintf(name,
             sizeof(name),
             "%s c",
             label);
    D_TEST_EXPECT(!d_neo4j_has_constraint(db,
                                          name));
    D_TEST_REQUIRE(d_neo4j_create_constraint(db,
                                             name,
                                             label,
                                             "n.unique IS UNIQUE",
                                             0u) == 0);
    D_TEST_EXPECT(d_neo4j_has_constraint(db,
                                         name));
    D_TEST_EXPECT(d_neo4j_has_index(db,
                                    name));
    result = d_neo4j_create_constraint(db,
                                       name,
                                       label,
                                       "n.unique IS UNIQUE",
                                       0u);
    D_TEST_EXPECT( (d_neo4j_result_is_server(result)) &&
                   (d_neo4j_kind(result) == D_DB_VENDOR_KIND_CONSTRAINT) );
    result = d_neo4j_create_constraint(db,
                                       NULL,
                                       label,
                                       "n.unique IS UNIQUE",
                                       0u);
    D_TEST_EXPECT(d_neo4j_kind(result) == D_DB_VENDOR_KIND_CONSTRAINT);
    D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                            name,
                                            label,
                                            "n.unique IS UNIQUE",
                                            D_DB_IF_NOT_EXISTS) == 0);

    // kept
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {unique: 1})",
                                label) == 0);
    D_TEST_EXPECT(d_neo4j_execf(
        db,
        "CREATE (:%I {unique: 1})",
        label) == D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "UNWIND [1, 2] AS i CREATE (:%I {twice: 1})",
                                label) == 0);
    result = d_neo4j_create_constraint(db,
                                       NULL,
                                       label,
                                       "n.twice IS UNIQUE",
                                       0u);
    D_TEST_EXPECT(d_neo4j_result_is_server(result));

    // described
    D_TEST_REQUIRE(d_neo4j_list_constraints(db,
                                            label,
                                            0u,
                                            &names) == 0);
    D_TEST_EXPECT( (names.count == 1u) &&
                   (strcmp(names.names[0],
                           name) == 0) );
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_list_constraints(db,
                                            label,
                                            D_NEO4J_RELATIONSHIPS,
                                            &names) == 0);
    D_TEST_EXPECT(names.count == 0u);
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_list_constraints(db,
                                            NULL,
                                            0u,
                                            &names) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_listed(&names,
                                                name));
    d_db_name_list_free(&names);
    D_TEST_REQUIRE(d_neo4j_describe_constraints(db,
                                                label,
                                                0u,
                                                &rows) == 0);
    D_TEST_REQUIRE( (rows.row_count == 1u) &&
                    (rows.column_count == 7u) );
    D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                        0u,
                                                        0u)->as.text),
                       d_test_text_cstr(name));
    D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                        0u,
                                                        2u)->as.text),
                       d_test_text_cstr("NODE"));
    D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                        0u,
                                                        4u)->as.text),
                       d_test_text_cstr("[\"unique\"]"));
    D_TEST_EXPECT(strstr(d_db_rows_value(&rows,
                                         0u,
                                         6u)->as.text,
                         "CREATE CONSTRAINT") != NULL);
    d_db_rows_free(&rows);

    // dropped
    D_TEST_EXPECT(
        d_neo4j_drop_index(db,
                           name,
                           0u) == D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED);
    D_TEST_EXPECT(d_neo4j_drop_constraint(db,
                                          name,
                                          0u) == 0);
    D_TEST_EXPECT( (!d_neo4j_has_constraint(db,
                                            name)) &&
                   (!d_neo4j_has_index(db,
                                       name)) );
    D_TEST_EXPECT(d_neo4j_drop_constraint(
                      db,
                      name,
                      0u) == D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_drop_constraint(db,
                                          name,
                                          D_DB_IF_EXISTS) == 0);
    result = d_neo4j_create_constraint(db,
                                       name,
                                       label,
                                       "n.none IS :: DATE",
                                       0u);
    D_TEST_EXPECT((d_internal_tests_neo4j_enterprise(db))
                      ? (result == 0)
                      : (result ==
                         D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED));
    D_TEST_EXPECT(d_neo4j_drop_constraint(db,
                                          name,
                                          D_DB_IF_EXISTS) == 0);
    D_TEST_EXPECT(d_neo4j_delete_nodes(db,
                                       label,
                                       NULL) == 0);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_indexes
  an index of every kind
  Tests the following:
  - each created, waited for, listed, and described as of its kind, filled
  - one of a relationship type, and one the server names
  - dropped once; one that is not there cannot be waited for
*/
bool
d_tests_neo4j_live_indexes(void)
{
    static const struct
    {
        unsigned    flags;
        const char* properties;
        const char* options;
        const char* type;  // the server's name for it
    } kinds[5] =
    {
        { 0u, "n.a, n.b", NULL, "RANGE" },
        { D_NEO4J_INDEX_TEXT, "n.a", NULL, "TEXT" },
        { D_NEO4J_INDEX_POINT, "n.a", NULL, "POINT" },
        { D_NEO4J_INDEX_FULLTEXT, "n.a, n.b",
          "{indexConfig: {`fulltext.analyzer`: 'simple'}}", "FULLTEXT" },
        { D_NEO4J_INDEX_VECTOR, "n.v",
          "{indexConfig: {`vector.dimensions`: 3, "
          "`vector.similarity_function`: 'cosine'}}", "VECTOR" }
    };
    const char* const      label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*       db    = NULL;
    struct dj_db_name_list names = { 0u, NULL };
    struct dj_db_rows      rows  = { 0u, 0u, NULL, NULL };
    size_t                 made  = 0u;
    char                   name[64];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    snprintf(name,
             sizeof(name),
             "%s i",
             label);

    for (size_t i = 0u; i < 5u; ++i)
    {
        const int result = d_neo4j_create_index(db,
                                                name,
                                                label,
                                                kinds[i].properties,
                                                kinds[i].options,
                                                kinds[i].flags);

        // a vector index came with Neo4j 5.11, and its command with 5.15
        if ( (kinds[i].flags == D_NEO4J_INDEX_VECTOR) &&
             (!d_neo4j_server_at_least(db,
                                       5u,
                                       15u,
                                       0u)) )
        {
            D_TEST_EXPECT(d_neo4j_kind(result) == D_DB_VENDOR_KIND_SYNTAX);

            continue;
        }

        if (!D_TEST_EXPECT(result == 0))
        {
            D_TEST_NOTE("%s: %s",
                        kinds[i].type,
                        d_neo4j_error_message(db));
        }

        ++made;
        D_TEST_EXPECT(d_neo4j_await_indexes(db,
                                            name,
                                            60u) == 0);
        D_TEST_EXPECT(d_neo4j_has_index(db,
                                        name));
        D_TEST_REQUIRE(d_neo4j_describe_indexes(db,
                                                label,
                                                0u,
                                                &rows) == 0);
        D_TEST_REQUIRE( (rows.row_count == 1u) &&
                        (rows.column_count == 9u) );
        D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                            0u,
                                                            0u)->as.text),
                           d_test_text_cstr(name));
        D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                            0u,
                                                            1u)->as.text),
                           d_test_text_cstr(kinds[i].type));
        D_TEST_EXPECT_TEXT(d_test_text_cstr(d_db_rows_value(&rows,
                                                            0u,
                                                            5u)->as.text),
                           d_test_text_cstr("ONLINE"));
        d_db_rows_free(&rows);
        D_TEST_REQUIRE(d_neo4j_list_indexes(db,
                                            label,
                                            0u,
                                            &names) == 0);
        D_TEST_EXPECT( (names.count == 1u) &&
                       (strcmp(names.names[0],
                               name) == 0) );
        d_db_name_list_free(&names);
        D_TEST_EXPECT(d_neo4j_drop_index(db,
                                         name,
                                         0u) == 0);
        D_TEST_EXPECT(!d_neo4j_has_index(db,
                                         name));
    }

    D_TEST_EXPECT(made >= 4u);

    // a type's, and one without a name
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       name,
                                       label,
                                       "r.a",
                                       NULL,
                                       D_NEO4J_RELATIONSHIPS) == 0);
    D_TEST_EXPECT(
        d_neo4j_create_index(db,
                             name,
                             label,
                             "r.a",
                             NULL,
                             D_NEO4J_RELATIONSHIPS | D_DB_IF_NOT_EXISTS) == 0);
    D_TEST_REQUIRE(d_neo4j_list_indexes(db,
                                        label,
                                        D_NEO4J_RELATIONSHIPS,
                                        &names) == 0);
    D_TEST_EXPECT(names.count == 1u);
    d_db_name_list_free(&names);
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     name,
                                     0u) == 0);
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       NULL,
                                       label,
                                       "n.a",
                                       NULL,
                                       0u) == 0);
    D_TEST_EXPECT(d_neo4j_await_indexes(db,
                                        NULL,
                                        60u) == 0);
    D_TEST_REQUIRE(d_neo4j_list_indexes(db,
                                        label,
                                        0u,
                                        &names) == 0);
    D_TEST_REQUIRE(names.count == 1u);
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     names.names[0],
                                     0u) == 0);
    d_db_name_list_free(&names);
    D_TEST_EXPECT(
        d_neo4j_drop_index(db,
                           name,
                           0u) == D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     name,
                                     D_DB_IF_EXISTS) == 0);
    D_TEST_EXPECT(
        d_neo4j_await_indexes(db,
                              name,
                              1u) == D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_schema_transaction
  the schema in a transaction
  Tests the following:
  - an index and a constraint made in one, seen there, and gone with it; a drop
    of what is not there leaves it open
  - neither may follow a write of data, nor a write either of them
*/
bool
d_tests_neo4j_live_schema_transaction(void)
{
    const char* const label = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db    = NULL;
    int64_t           count = 0;
    char              name[64];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    snprintf(name,
             sizeof(name),
             "%s t",
             label);
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       name,
                                       label,
                                       "n.a",
                                       NULL,
                                       0u) == 0);
    D_TEST_EXPECT(d_neo4j_has_index(db,
                                    name));
    D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                            NULL,
                                            label,
                                            "n.b IS UNIQUE",
                                            0u) == 0);
    D_TEST_EXPECT(
        d_neo4j_drop_index(db,
                           "dtest no such",
                           0u) == D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     name,
                                     0u) == 0);
    D_TEST_EXPECT(d_neo4j_count_nodes(db,
                                      label,
                                      &count) == 0);
    D_TEST_EXPECT(d_neo4j_execf(
        db,
        "CREATE (:%I)",
        label) == D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(!d_neo4j_has_index(db,
                                     name));
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I)",
                                label) == 0);
    D_TEST_EXPECT(d_neo4j_has_label(db,
                                    label));
    D_TEST_EXPECT(d_neo4j_create_index(
        db,
        name,
        label,
        "n.a",
        NULL,
        0u) == D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(!d_neo4j_has_label(db,
                                     label));
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_settings
  the handle's settings, and the server's
  Tests the following:
  - reading alone refuses a write; a limit ends a statement that is too long,
    and none again lets it run
  - ten at a time, and all at once, read the same records
  - a setting of the server's, one there is none of, and one changed where the
    server lets it be
*/
bool
d_tests_neo4j_live_settings(void)
{
    const char* const label  = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db     = NULL;
    struct dj_db_rows rows   = { 0u, 0u, NULL, NULL };
    char*             text   = NULL;
    int               result = 0;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(d_neo4j_set_access(db,
                                     D_NEO4J_ACCESS_READ) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I)",
                                label) == D_NEO4J_ERROR_STATEMENT_ACCESS_MODE);
    D_TEST_EXPECT(d_neo4j_set_access(db,
                                     D_NEO4J_ACCESS_WRITE) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I)",
                                label) == 0);
    D_TEST_EXPECT(d_neo4j_delete_nodes(db,
                                       label,
                                       NULL) == 0);
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(db,
                                                  300l) == 0);
    result = d_neo4j_exec(db,
                          "UNWIND range(1, 100000) AS a "
                          "UNWIND range(1, 100000) AS b "
                          "RETURN sum(a * b)");
    D_TEST_EXPECT( (result ==
                    D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION) ||
                   (result == D_NEO4J_ERROR_TRANSACTION_TIMED_OUT) );
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(db,
                                                  0l) == 0);
    D_TEST_EXPECT(
        d_neo4j_exec(db,
                     "UNWIND range(1, 100000) AS a RETURN sum(a)") == 0);

    for (int i = 0; i < 2; ++i)
    {
        D_TEST_EXPECT(d_neo4j_set_fetch_size(db,
                                             (i == 0) ? 10 : 0) == 0);
        D_TEST_REQUIRE(
            d_neo4j_query_rows(db,
                               &rows,
                               "UNWIND range(1, 95) AS a RETURN a") == 0);
        D_TEST_EXPECT( (rows.row_count == 95u) &&
                       (d_db_rows_value(&rows,
                                        94u,
                                        0u)->as.integer == 95) );
        d_db_rows_free(&rows);
    }

    D_TEST_REQUIRE(
        d_neo4j_get_server_setting(db,
                                   "db.transaction.concurrent.maximum",
                                   &text) == 0);
    D_TEST_EXPECT(text[0] != '\0');
    result = d_neo4j_set_server_setting(db,
                                        "db.transaction.concurrent.maximum",
                                        text);
    D_TEST_EXPECT(result == ((d_internal_tests_neo4j_enterprise(db))
                                 ? 0
                                 : (int)D_NEO4J_ERROR_PROCEDURE_NOT_FOUND));
    d_db_free(text);
    text = NULL;
    D_TEST_EXPECT(d_neo4j_get_server_setting(db,
                                             "dtest.no.such",
                                             &text) == D_DB_NOT_FOUND);
    D_TEST_EXPECT(text == NULL);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_live_maintenance
  a database kept in order
  Tests the following:
  - an index sampled by its name, and every one; one that is not there
  - plans made anew, and forgotten
  - a checkpoint, made where the server lets it be asked for
*/
bool
d_tests_neo4j_live_maintenance(void)
{
    const char* const label  = dj_internal_tests_neo4j_run.label;
    struct dj_neo4j*  db     = NULL;
    int               result = 0;
    char              name[64];  // filled before it is read

    D_TESTS_NEO4J_LIVE_OPEN(db);
    snprintf(name,
             sizeof(name),
             "%s m",
             label);
    D_TEST_REQUIRE(d_neo4j_create_index(db,
                                        name,
                                        label,
                                        "n.a",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_await_indexes(db,
                                        name,
                                        60u) == 0);
    D_TEST_EXPECT(d_neo4j_analyze(db,
                                  name) == 0);
    D_TEST_EXPECT(d_neo4j_analyze(db,
                                  NULL) == 0);
    D_TEST_EXPECT(d_neo4j_analyze(
                      db,
                      "dtest no such") == D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_replan(db,
                                 60u) == 0);
    D_TEST_EXPECT(d_neo4j_clear_query_caches(db) == 0);
    result = d_neo4j_checkpoint(db);
    D_TEST_EXPECT((d_internal_tests_neo4j_enterprise(db))
                      ? (result == 0)
                      : (result == D_NEO4J_ERROR_PROCEDURE_NOT_FOUND));
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     name,
                                     0u) == 0);
    (void)d_neo4j_close(db);

    return true;
}
