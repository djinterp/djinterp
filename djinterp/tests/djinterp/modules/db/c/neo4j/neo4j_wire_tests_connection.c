/*******************************************************************************
* djinterp [db]                                    neo4j_wire_tests_connection.c
*
* neo4j_connection.h over a scripted server: agreeing on a version of Bolt,
* signing in, the settings and the addresses, what the server says of itself,
* and how a handle is let go.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_connection.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <string.h>  // strcmp, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection


// D_TESTS_NEO4J_AGENT
//   constant: the user agent a connection has where no setting names one.
#define D_TESTS_NEO4J_AGENT "'djinterp/" D_VERSION_STRING "'"

// D_TESTS_NEO4J_LIBRARY
//   constant: what HELLO says of the library from Bolt 5.3 on.
#define D_TESTS_NEO4J_LIBRARY                                                  \
    "bolt_agent: {product: " D_TESTS_NEO4J_AGENT ", language: 'C'}"

/*
d_tests_neo4j_connection_versions
  each version of Bolt the layer speaks
  Tests the following:
  - what opens the connection: the preamble, the manifest asked for, 5.8 and
    whatever is below it
  - the answer to a server that lists its versions, and that there is none to
    one that names a single one
  - the sign-in, in HELLO before 5.1 and in a LOGON since; the library's name
    from 5.3 on
  - what each version has; and a statement, whose answers follow the sign-in's
*/
bool
d_tests_neo4j_connection_versions(void)
{
    static const struct
    {
        unsigned    bolt;
        bool        lists;     // the server lists its versions
        const char* answer;    // what the layer then answers
        bool        logs_on;   // a LOGON of its own
        bool        library;   // the library's name
        unsigned    features;  // how many of the four it has
    } rows[] =
    {
        { 500u, false, "",               false, false, 0u },
        { 501u, false, "",               true,  false, 0u },
        { 502u, false, "",               true,  false, 1u },
        { 503u, false, "",               true,  true,  1u },
        { 504u, false, "",               true,  true,  1u },
        { 506u, false, "",               true,  true,  1u },
        { 507u, true,  "00 00 07 05 00", true,  true,  2u },
        { 508u, true,  "00 00 08 05 00", true,  true,  2u },
        { 600u, true,  "00 00 00 06 00", true,  true,  3u },
        { 601u, true,  "00 00 01 06 00", true,  true,  4u }
    };
    const struct dj_neo4j_options options = { NULL, "ada", "secret", NULL, 0u,
                                              NULL };
    struct dj_tests_neo4j_server server;  // filled before it is read

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        struct dj_neo4j* db = NULL;
        char             want[256];  // filled before it is read

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_welcome(&server,
                                  rows[i].bolt);
        D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                     false,
                                     &options,
                                     NULL,
                                     0u,
                                     &db,
                                     NULL) == 0);
        D_TEST_EXPECT(d_neo4j_bolt_version(db) == rows[i].bolt);
        D_TEST_EXPECT_TEXT(
            d_test_text_cstr(d_tests_neo4j_heard_bytes(&server,
                                                       20u)),
            d_test_text_cstr("60 60 B0 17 00 00 01 FF 00 08 08 05 00 00 00 00 "
                             "00 00 00 00"));

        if (rows[i].lists)
        {
            D_TEST_EXPECT_TEXT(d_test_text_cstr(d_tests_neo4j_heard_bytes(
                                                    &server,
                                                    5u)),
                               d_test_text_cstr(rows[i].answer));
        }

        snprintf(want,
                 sizeof(want),
                 "HELLO {user_agent: %s%s%s}%s%s",
                 D_TESTS_NEO4J_AGENT,
                 (rows[i].library) ? ", " D_TESTS_NEO4J_LIBRARY
                                   : "",
                 (rows[i].logs_on) ? ""
                                   : ", scheme: 'basic', principal: 'ada', "
                                     "credentials: 'secret'",
                 (rows[i].logs_on) ? "\n"
                                   : "",
                 (rows[i].logs_on) ? "LOGON {scheme: 'basic', principal: "
                                     "'ada', credentials: 'secret'}"
                                   : "");
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          want));

        for (unsigned j = 0u; j < 4u; ++j)
        {
            static const enum dj_neo4j_feature features[4] =
            {
                D_NEO4J_FEATURE_NOTIFICATIONS, D_NEO4J_FEATURE_GQL_STATUS,
                D_NEO4J_FEATURE_VECTOR, D_NEO4J_FEATURE_UUID
            };

            D_TEST_EXPECT(d_neo4j_supports(db,
                                           features[j]) ==
                          (j < rows[i].features));
        }

        D_TEST_EXPECT(!d_neo4j_supports(db,
                                        (enum dj_neo4j_feature)99));
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "X") == 0);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}"));
        D_TEST_EXPECT(d_tests_neo4j_done(db,
                                         &server));
    }

    return true;
}

/*
d_tests_neo4j_connection_handshakes
  what else a server may answer the handshake with
  Tests the following:
  - lists of several ranges, of which the best is taken; ranges the layer has a
    part of; numbers written longer than they need be, and one of 64 bits
  - servers with no version in common: older, newer, none, a web server, which
    is told apart
  - a list that is too long, or does not end, breaks the protocol
  - one that hangs up, which on plain text may mean TLS, however it does; and
    one that is gone before the handshake is written
*/
bool
d_tests_neo4j_connection_handshakes(void)
{
    static const struct
    {
        const char* said;
        int         result;
        unsigned    bolt;
        const char* words;  // in the reason; NULL: any
    } rows[] =
    {
        { "00 00 01 FF 03 00 08 08 05 00 01 01 06 00 02 04 04 00", 0, 601u,
          NULL },
        { "00 00 01 FF 01 00 03 09 05 00", 0, 508u, NULL },
        { "00 00 01 FF 01 00 01 02 06 00", 0, 601u, NULL },
        { "00 00 01 FF 81 00 00 00 08 05 81 80 01", 0, 508u, NULL },
        { "00 00 01 FF 01 00 00 08 05 FF FF FF FF FF FF FF FF FF 01", 0, 508u,
          NULL },
        { "00 08 08 05", 0, 508u, NULL },
        { "00 00 04 04", D_NEO4J_LAYER_VERSION, 0u, "no version" },
        { "00 00 05 05", D_NEO4J_LAYER_VERSION, 0u, "no version" },
        { "00 00 00 07", D_NEO4J_LAYER_VERSION, 0u, "no version" },
        { "00 00 00 00", D_NEO4J_LAYER_VERSION, 0u, "no version" },
        { "48 54 54 50", D_NEO4J_LAYER_VERSION, 0u, "HTTP" },
        { "00 00 01 FF 01 00 00 00 07 00", D_NEO4J_LAYER_VERSION, 0u,
          "no version" },
        { "00 00 01 FF 00 00", D_NEO4J_LAYER_VERSION, 0u, "no version" },
        { "00 00 01 FF FF 7F", D_NEO4J_LAYER_PROTOCOL, 0u, "more versions" },
        { "00 00 01 FF FF FF FF FF FF FF FF FF FF FF FF",
          D_NEO4J_LAYER_PROTOCOL, 0u, "does not end" },
        { "", D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED, 0u, "TLS alone" },
        { "00 00 01", D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED, 0u,
          "TLS alone" },
        { "00 00 01 FF 02 00 00 08 05",
          D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED, 0u, NULL }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        struct dj_neo4j* db  = NULL;
        char*            why = NULL;

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_bytes(&server,
                                rows[i].said);

        if (rows[i].result == 0)
        {
            d_tests_neo4j_say(&server,
                              "SUCCESS {}\nSUCCESS {}");
        }

        const int result = d_neo4j_adopt(&server.base,
                                         false,
                                         NULL,
                                         NULL,
                                         0u,
                                         &db,
                                         &why);

        if (!D_TEST_EXPECT( (result == rows[i].result)                  &&
                            (d_neo4j_bolt_version(db) == rows[i].bolt)  &&
                            ((db != NULL) == (result == 0))             &&
                            ((why != NULL) == (result != 0)) ))
        {
            D_TEST_NOTE("for %s: %d, %u, %s",
                        rows[i].said,
                        result,
                        d_neo4j_bolt_version(db),
                        (why) ? why
                              : "no reason");
        }

        if ( (why) &&
             (rows[i].words) )
        {
            D_TEST_EXPECT(strstr(why,
                                 rows[i].words) != NULL);
        }

        d_db_free(why);
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    for (int i = 0; i < 2; ++i)
    {
        struct dj_neo4j* db  = NULL;
        char*            why = NULL;

        d_tests_neo4j_server_init(&server);
        server.ending = D_NET_ERROR_CONNECTION_RESET;
        server.limit  = (i == 0) ? 0u : 3u;
        D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                    false,
                                    NULL,
                                    NULL,
                                    0u,
                                    &db,
                                    &why) > D_NEO4J_LAYER_NET);
        D_TEST_EXPECT( (why) &&
                       (strstr(why,
                               (i == 0) ? "TLS alone" : "writing to") !=
                        NULL) );
        d_db_free(why);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_connection_sign_in
  as whom a connection is made
  Tests the following:
  - nobody; a user without a password; a token without a user; a scheme of the
    server's own, with its realm
  - the program's own user agent, and the notifications it wants
*/
bool
d_tests_neo4j_connection_sign_in(void)
{
    static const struct
    {
        const char*             user;
        const char*             password;
        struct dj_neo4j_setting settings[2];
        size_t                  count;
        const char*             hello;  // after the user agent's name
        const char*             logon;
    } rows[] =
    {
        { NULL, NULL, { { D_NEO4J_SETTING_TLS, 0ul, NULL },
                        { D_NEO4J_SETTING_TLS, 0ul, NULL } }, 0u,
          D_TESTS_NEO4J_AGENT ", " D_TESTS_NEO4J_LIBRARY, "scheme: 'none'" },
        { "ada", NULL, { { D_NEO4J_SETTING_TLS, 0ul, NULL },
                         { D_NEO4J_SETTING_TLS, 0ul, NULL } }, 2u,
          D_TESTS_NEO4J_AGENT ", " D_TESTS_NEO4J_LIBRARY,
          "scheme: 'basic', principal: 'ada', credentials: ''" },
        { NULL, "tok", { { D_NEO4J_SETTING_AUTH_SCHEME, 0ul, "bearer" },
                         { D_NEO4J_SETTING_USER_AGENT, 0ul, "films/2" } }, 2u,
          "'films/2', " D_TESTS_NEO4J_LIBRARY,
          "scheme: 'bearer', credentials: 'tok'" },
        { "ada", "pw", { { D_NEO4J_SETTING_AUTH_SCHEME, 0ul, "ldap" },
                         { D_NEO4J_SETTING_AUTH_REALM, 0ul, "staff" } }, 2u,
          D_TESTS_NEO4J_AGENT ", " D_TESTS_NEO4J_LIBRARY,
          "scheme: 'ldap', principal: 'ada', credentials: 'pw', realm: "
          "'staff'" },
        { "ada", "pw", { { D_NEO4J_SETTING_NOTIFICATIONS, 0ul, "OFF" },
                         { D_NEO4J_SETTING_NOTIFICATIONS, 0ul, "WARNING" } },
          2u,
          D_TESTS_NEO4J_AGENT ", " D_TESTS_NEO4J_LIBRARY
          ", notifications_minimum_severity: 'WARNING'",
          "scheme: 'basic', principal: 'ada', credentials: 'pw'" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        const struct dj_neo4j_options options = { NULL, rows[i].user,
                                                  rows[i].password, NULL, 0u,
                                                  NULL };
        struct dj_neo4j* db = NULL;
        char             want[384];  // filled before it is read

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_welcome(&server,
                                  508u);
        D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                     false,
                                     &options,
                                     rows[i].settings,
                                     rows[i].count,
                                     &db,
                                     NULL) == 0);
        (void)d_tests_neo4j_heard_bytes(&server,
                                        25u);
        snprintf(want,
                 sizeof(want),
                 "HELLO {user_agent: %s}\nLOGON {%s}",
                 rows[i].hello,
                 rows[i].logon);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          want));
        D_TEST_EXPECT(d_tests_neo4j_done(db,
                                         &server));
    }

    return true;
}

/*
d_tests_neo4j_connection_refused
  a sign-in the server does not accept
  Tests the following:
  - in HELLO for Bolt 5.0, and in LOGON since: the server's code and its words
  - there is no handle, and the connection is the caller's, still open, even
    where it was given for good
*/
bool
d_tests_neo4j_connection_refused(void)
{
    static const char refusal[] =
        "FAILURE {code: 'Neo.ClientError.Security.Unauthorized', message: "
        "'The client is unauthorized'}";
    const struct dj_neo4j_options options = { NULL, "ada", "hunter2", NULL, 0u,
                                              NULL };
    struct dj_tests_neo4j_server server;  // filled before it is read

    for (unsigned i = 0u; i < 3u; ++i)
    {
        struct dj_neo4j* db  = (struct dj_neo4j*)&server;
        char*            why = NULL;

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_bytes(&server,
                                (i == 0u) ? "00 00 00 05"
                                          : "00 00 04 05");

        // refused in HELLO, or in the LOGON after it
        if (i == 2u)
        {
            d_tests_neo4j_say(&server,
                              "SUCCESS {}");
        }

        d_tests_neo4j_say(&server,
                          refusal);
        D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                    true,
                                    &options,
                                    NULL,
                                    0u,
                                    &db,
                                    &why) ==
                      D_NEO4J_ERROR_SECURITY_UNAUTHORIZED);
        D_TEST_EXPECT(db == NULL);
        D_TEST_EXPECT( (why) &&
                       (strcmp(why,
                               "The client is unauthorized") == 0) );
        D_TEST_EXPECT(server.open);
        d_db_free(why);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_connection_settings
  settings that are none
  Tests the following:
  - a name that is no setting's, a text left out or empty, a number outside its
    range, a severity the server does not have
  - settings counted and not given
  - each is refused before anything is sent, and why, by its number
  - a setting the server's version of Bolt does not have, and the first that has
    it
  - the largest numbers there may be
*/
bool
d_tests_neo4j_connection_settings(void)
{
    static const struct dj_neo4j_setting bad[] =
    {
        { (enum dj_neo4j_setting_name)99,    0ul,          "a"    },
        { D_NEO4J_SETTING_USER_AGENT,        0ul,          NULL   },
        { D_NEO4J_SETTING_USER_AGENT,        0ul,          ""     },
        { D_NEO4J_SETTING_AUTH_SCHEME,       0ul,          NULL   },
        { D_NEO4J_SETTING_BOOKMARK,          0ul,          NULL   },
        { D_NEO4J_SETTING_BOOKMARK,          0ul,          ""     },
        { D_NEO4J_SETTING_IMPERSONATE,       0ul,          ""     },
        { D_NEO4J_SETTING_TLS_CA_FILE,       0ul,          NULL   },
        { D_NEO4J_SETTING_CONNECT_TIMEOUT,   2147483648ul, NULL   },
        { D_NEO4J_SETTING_IO_TIMEOUT,        2147483648ul, NULL   },
        { D_NEO4J_SETTING_FETCH_SIZE,        2147483648ul, NULL   },
        { D_NEO4J_SETTING_TLS,               3ul,          NULL   },
        { D_NEO4J_SETTING_ACCESS,            2ul,          NULL   },
        { D_NEO4J_SETTING_NOTIFICATIONS,     0ul,          "LOUD" }
    };
    static const struct dj_neo4j_setting severity[] =
    {
        { D_NEO4J_SETTING_NOTIFICATIONS, 0ul, "OFF" }
    };
    static const struct dj_neo4j_setting most[] =
    {
        { D_NEO4J_SETTING_CONNECT_TIMEOUT, 2147483647ul, NULL },
        { D_NEO4J_SETTING_IO_TIMEOUT,      2147483647ul, NULL },
        { D_NEO4J_SETTING_FETCH_SIZE,      2147483647ul, NULL },
        { D_NEO4J_SETTING_BOOKMARK,        0ul,          ""   }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db  = NULL;
    char*                        why = NULL;

    for (size_t i = 0u; i < (sizeof(bad) / sizeof(bad[0])); ++i)
    {
        d_tests_neo4j_server_init(&server);

        if (!D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                         false,
                                         NULL,
                                         &bad[i],
                                         1u,
                                         &db,
                                         &why) == D_DB_INVALID_ARGUMENT))
        {
            D_TEST_NOTE("for setting %lu",
                        (unsigned long)i);
        }

        D_TEST_EXPECT( (db == NULL)      &&
                       (why)             &&
                       (why[0] != '\0')  &&
                       (server.heard.size == 0u) );
        d_db_free(why);
        d_tests_neo4j_server_free(&server);
    }

    // which of them it is
    const struct dj_neo4j_setting both[2] = { most[0], bad[12] };

    d_tests_neo4j_server_init(&server);
    D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                false,
                                NULL,
                                both,
                                2u,
                                &db,
                                &why) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (why) &&
                   (strstr(why,
                           "setting 2 of 2") != NULL) );
    d_db_free(why);
    D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                false,
                                NULL,
                                NULL,
                                1u,
                                &db,
                                NULL) == D_DB_INVALID_ARGUMENT);
    d_tests_neo4j_say_welcome(&server,
                              501u);
    D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                false,
                                NULL,
                                severity,
                                1u,
                                &db,
                                &why) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (why) &&
                   (strstr(why,
                           "5.2") != NULL) );
    d_db_free(why);
    d_tests_neo4j_server_free(&server);
    db = d_tests_neo4j_open(&server,
                            502u,
                            severity,
                            1u);
    D_TEST_EXPECT(db != NULL);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    db = d_tests_neo4j_open(&server,
                            508u,
                            most,
                            3u);
    D_TEST_EXPECT(db != NULL);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    d_tests_neo4j_server_init(&server);
    D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                false,
                                NULL,
                                most,
                                4u,
                                &db,
                                &why) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (why) &&
                   (strstr(why,
                           "setting 4 of 4") != NULL) );
    d_db_free(why);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_connection_options
  where a connection goes, said twice or not at all
  Tests the following:
  - a connection given takes no host, port or address beside it; an address
    takes no host or port
  - without a connection, or with one that cannot be read, there is no handle
*/
bool
d_tests_neo4j_connection_options(void)
{
    static const struct dj_net_connection_vtable none =
    {
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
    };
    const struct dj_neo4j_options given[3] =
    {
        { "a", NULL, NULL, NULL, 0u, NULL },
        { NULL, NULL, NULL, NULL, 1u, NULL },
        { NULL, NULL, NULL, NULL, 0u, "bolt://a" }
    };
    const struct dj_neo4j_options twice[3] =
    {
        { "a", NULL, NULL, NULL, 0u, "bolt://a" },
        { NULL, NULL, NULL, NULL, 1u, "bolt://a" },
        { NULL, NULL, NULL, NULL, 65536u, NULL }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_net_connection     broken;  // filled before it is read
    struct dj_neo4j*             db = NULL;

    d_tests_neo4j_server_init(&server);

    for (size_t i = 0u; i < 3u; ++i)
    {
        // whatever was there before
        db = (struct dj_neo4j*)&server;
        D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                    false,
                                    &given[i],
                                    NULL,
                                    0u,
                                    &db,
                                    NULL) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(db == NULL);
        db = (struct dj_neo4j*)&server;
        D_TEST_EXPECT(d_neo4j_connect(&twice[i],
                                      &db) ==
                      D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(db == NULL);
    }

    D_TEST_EXPECT(server.heard.size == 0u);
    D_TEST_EXPECT(d_neo4j_adopt(NULL,
                                false,
                                NULL,
                                NULL,
                                0u,
                                &db,
                                NULL) ==
                  D_DB_INVALID_ARGUMENT);
    broken        = server.base;
    broken.vtable = &none;
    D_TEST_EXPECT(d_neo4j_adopt(&broken,
                                false,
                                NULL,
                                NULL,
                                0u,
                                &db,
                                NULL) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                false,
                                NULL,
                                NULL,
                                0u,
                                NULL,
                                NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_connect(NULL,
                                  NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_connect_uri(NULL,
                                      &db) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_connect_uri("bolt://a",
                                      NULL) ==
                  D_DB_INVALID_ARGUMENT);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_connection_addresses
  texts that are no address of Neo4j's
  Tests the following:
  - no scheme, another's, and one that is nearly Neo4j's; no host; a port that
    is none; parts a scheme does not take; a routing context that is no list of
    pairs; a NUL
  - each is refused without a connection tried, and for what is wrong with it
  - no reason repeats the password
*/
bool
d_tests_neo4j_connection_addresses(void)
{
    static const struct
    {
        const char* address;
        const char* words;  // in the reason
    } bad[] =
    {
        { "",                            "begins with neither"  },
        { "localhost",                   "begins with neither"  },
        { "localhost:7687",              "begins with neither"  },
        { "//localhost",                 "begins with neither"  },
        { "http://localhost",            "begins with neither"  },
        { "bolt+x://localhost",          "begins with neither"  },
        { "bolts://localhost",           "begins with neither"  },
        { "neo4j+s+ssc://localhost",     "begins with neither"  },
        { "bolt:localhost",              "no host"              },
        { "bolt://",                     "no host"              },
        { "bolt://:7687",                "no host"              },
        { "bolt:///movies",              "no host"              },
        { "bolt://localhost:0",          "port 0"               },
        { "bolt://localhost:65536",      "malformed port"       },
        { "bolt://localhost:x",          "malformed port"       },
        { "bolt://[::1",                 "character 8"          },
        { "bolt://local host",           "character 13"         },
        { "bolt://a%b@localhost",        "character 9"          },
        { "bolt://localhost/a/b",        "a database's name"    },
        { "bolt://localhost//a",         "a database's name"    },
        { "bolt://localhost?a=b",        "a part its scheme"    },
        { "bolt://localhost#a",          "a part its scheme"    },
        { "neo4j://localhost#a",         "a part its scheme"    },
        { "neo4j://localhost?a",         "key=value"            },
        { "neo4j://localhost?=b",        "key=value"            },
        { "neo4j://localhost?a=1&a=2",   "key=value"            },
        { "neo4j://localhost?a=1&",      "key=value"            },
        { "neo4j://localhost?address=b", "key=value"            },
        { "neo4j://localhost?a=%00",     "context holds a NUL"  },
        { "neo4j://localhost?%00=a",     "context holds a NUL"  },
        { "bolt://localhost/a%00b",      "database holds a NUL" },
        { "bolt://a%00b@localhost",      "user holds a NUL"     },
        { "bolt://a:b%00c@localhost",    "password holds a NUL" }
    };
    const struct dj_neo4j_options secret = { NULL, NULL, NULL, NULL, 0u,
                                             "bolt://ada:hunter2@localhost:x" };
    struct dj_neo4j*              db  = NULL;
    char*                         why = NULL;

    for (size_t i = 0u; i < (sizeof(bad) / sizeof(bad[0])); ++i)
    {
        const struct dj_neo4j_options options = { NULL, NULL, NULL, NULL, 0u,
                                                  bad[i].address };
        const int result = d_neo4j_connect_with(&options,
                                                NULL,
                                                0u,
                                                &db,
                                                &why);

        if (!D_TEST_EXPECT( (result == D_DB_INVALID_ARGUMENT)  &&
                            (db == NULL)                       &&
                            (why)                              &&
                            (strstr(why,
                                    bad[i].words) != NULL) ))
        {
            D_TEST_NOTE("for \"%s\": %d, %s",
                        bad[i].address,
                        result,
                        (why) ? why
                              : "no reason");
        }

        d_db_free(why);
        why = NULL;
    }

    D_TEST_EXPECT(d_neo4j_connect_with(&secret,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (why) &&
                   (strstr(why,
                           "hunter2") == NULL) );
    d_db_free(why);

    return true;
}

/*
d_tests_neo4j_connection_server
  what the server says of itself
  Tests the following:
  - its name, its version, the version's number and what it is at least, of
    releases of either numbering, of one unfinished, and of other servers
  - the connection's name
  - a server that says neither
*/
bool
d_tests_neo4j_connection_server(void)
{
    static const struct
    {
        const char*   agent;
        const char*   version;
        unsigned long number;
    } rows[] =
    {
        { "Neo4j/5.26.35",          "5.26.35",          52635ul    },
        { "Neo4j/2026.11.0",        "2026.11.0",        20261100ul },
        { "Neo4j/5.27-aura",        "5.27-aura",        52700ul    },
        { "Neo4j/2027.01.0-DROP07", "2027.01.0-DROP07", 20270100ul },
        { "Neo4j/dev",              "dev",              0ul        },
        { "Other",                  "Other",            0ul        },
        { "Neo4j/99999999999.1.1",  "99999999999.1.1",  999990101ul },
        { "Neo4j/100009.1.1",       "100009.1.1",       100000101ul },
        { "",                       "",                 0ul        }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db = NULL;

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        char said[128];  // filled before it is read

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_bytes(&server,
                                "00 00 04 05");
        snprintf(said,
                 sizeof(said),
                 "SUCCESS {server: '%s', connection_id: 'bolt-%lu'}\n"
                 "SUCCESS {}",
                 rows[i].agent,
                 (unsigned long)i);
        d_tests_neo4j_say(&server,
                          said);
        D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                     false,
                                     NULL,
                                     NULL,
                                     0u,
                                     &db,
                                     NULL) == 0);
        D_TEST_EXPECT(strcmp(d_neo4j_server_agent(db),
                             rows[i].agent) == 0);
        D_TEST_EXPECT(strcmp(d_neo4j_server_version(db),
                             rows[i].version) == 0);

        if (!D_TEST_EXPECT(d_neo4j_server_version_number(db) == rows[i].number))
        {
            D_TEST_NOTE("%s is %lu",
                        rows[i].agent,
                        d_neo4j_server_version_number(db));
        }

        D_TEST_EXPECT(strncmp(d_neo4j_connection_id(db),
                              "bolt-",
                              5u) == 0);
        D_TEST_EXPECT(d_neo4j_server_at_least(db,
                                              0u,
                                              0u,
                                              0u));
        D_TEST_EXPECT(d_neo4j_server_at_least(db,
                                              5u,
                                              26u,
                                              35u) ==
                      (rows[i].number >= 52635ul));
        D_TEST_EXPECT(d_neo4j_server_at_least(db,
                                              5u,
                                              26u,
                                              36u) ==
                      (rows[i].number >= 52636ul));
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    d_tests_neo4j_server_init(&server);
    d_tests_neo4j_say_bytes(&server,
                            "00 00 04 05");
    d_tests_neo4j_say(&server,
                      "SUCCESS {server: 5, hints: [], connection_id: null}\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                 false,
                                 NULL,
                                 NULL,
                                 0u,
                                 &db,
                                 NULL) == 0);
    D_TEST_EXPECT( (d_neo4j_server_agent(db)[0] == '\0') &&
                   (d_neo4j_connection_id(db)[0] == '\0') );
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_connection_owned
  whose the program's connection is
  Tests the following:
  - given for good it is closed with the handle, after the goodbye; lent it
    stays open
  - it cannot be made again by the layer, and stands after that is refused
  - closing with a transaction open says goodbye and no more: the server rolls
    it back
*/
bool
d_tests_neo4j_connection_owned(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db = NULL;

    for (int owned = 0; owned < 2; ++owned)
    {
        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_welcome(&server,
                                  508u);
        D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                     (owned == 1),
                                     NULL,
                                     NULL,
                                     0u,
                                     &db,
                                     NULL) == 0);
        (void)d_tests_neo4j_heard_bytes(&server,
                                        25u);
        (void)d_tests_neo4j_heard(&server);
        (void)d_tests_neo4j_heard(&server);
        D_TEST_EXPECT(d_neo4j_reconnect(db) == D_DB_UNSUPPORTED);
        D_TEST_EXPECT(d_neo4j_is_open(db));
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
        D_TEST_EXPECT(d_neo4j_begin(db) == 0);
        D_TEST_EXPECT(d_neo4j_close(db) == 0);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "BEGIN {}\nGOODBYE"));
        D_TEST_EXPECT(server.open == (owned == 0));
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_connection_cut
  a server that goes while the connection is made
  Tests the following:
  - at every byte of what it says until then, by its end and by a reset: net's
    failure, a reason, and no handle
  - a request it does not take
*/
bool
d_tests_neo4j_connection_cut(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db    = NULL;
    size_t                       whole = 1u;

    for (size_t cut = 0u; cut < whole; ++cut)
    {
        char*                   why    = NULL;
        const enum dj_net_error ending = ((cut % 2u) == 0u)
                                             ? D_NET_OK
                                             : D_NET_ERROR_CONNECTION_RESET;
        const enum dj_net_error error  = ((cut % 2u) == 0u)
                                             ? D_NET_ERROR_CLOSED
                                             : D_NET_ERROR_CONNECTION_RESET;

        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_welcome(&server,
                                  601u);
        whole            = server.says.size;
        server.says.size = cut;
        server.ending    = ending;

        if (!D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                         false,
                                         NULL,
                                         NULL,
                                         0u,
                                         &db,
                                         &why) ==
                           (D_NEO4J_LAYER_NET + (int)error)))
        {
            D_TEST_NOTE("cut at %lu",
                        (unsigned long)cut);
        }

        D_TEST_EXPECT( (db == NULL)  &&
                       (why)         &&
                       (why[0] != '\0') );
        d_db_free(why);
        d_tests_neo4j_server_free(&server);
    }

    // as many bytes as the layer says while it connects
    d_tests_neo4j_server_init(&server);
    d_tests_neo4j_say_welcome(&server,
                              601u);
    D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                 false,
                                 NULL,
                                 NULL,
                                 0u,
                                 &db,
                                 NULL) == 0);
    whole = server.heard.size;
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);

    for (size_t limit = 1u; limit < whole; ++limit)
    {
        d_tests_neo4j_server_init(&server);
        d_tests_neo4j_say_welcome(&server,
                                  601u);
        server.limit = limit;
        D_TEST_EXPECT(d_neo4j_adopt(&server.base,
                                    false,
                                    NULL,
                                    NULL,
                                    0u,
                                    &db,
                                    NULL) ==
                      (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CONNECTION_RESET));
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_connection_database
  the database in use
  Tests the following:
  - the options', and the one set since; NULL and "" are the home database
  - it is a copy
*/
bool
d_tests_neo4j_connection_database(void)
{
    const struct dj_neo4j_options options = { NULL, NULL, NULL, "movies", 0u,
                                              NULL };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db      = NULL;
    char                         name[8] = "books";

    d_tests_neo4j_server_init(&server);
    d_tests_neo4j_say_welcome(&server,
                              508u);
    D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                 false,
                                 &options,
                                 NULL,
                                 0u,
                                 &db,
                                 NULL) == 0);
    (void)d_tests_neo4j_heard_bytes(&server,
                                    25u);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);
    D_TEST_EXPECT(strcmp(d_neo4j_database(db),
                         "movies") == 0);
    D_TEST_EXPECT(d_neo4j_use(db,
                              name) == 0);
    name[0] = 'l';
    D_TEST_EXPECT(strcmp(d_neo4j_database(db),
                         "books") == 0);
    D_TEST_EXPECT(d_neo4j_use(db,
                              d_neo4j_database(db)) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_database(db),
                         "books") == 0);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "") == 0);
    D_TEST_EXPECT(d_neo4j_database(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_use(db,
                              NULL) == 0);
    D_TEST_EXPECT(d_neo4j_database(db)[0] == '\0');
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1000}"));

    return d_tests_neo4j_done(db,
                              &server);
}
