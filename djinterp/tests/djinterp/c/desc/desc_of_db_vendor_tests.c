/*******************************************************************************
* djinterp [desc]                                      desc_of_db_vendor_tests.c
*
*   The suite of desc's describers of db's vendors' types
* (desc/of/db_vendor_desc.h), in DTest's C face: each type against its
* describer's record of it; then the connection options of PostgreSQL,
* MariaDB, MongoDB and Neo4j, the last three's settings, a Neo4j
* transaction's options, MongoDB's write counts, and Neo4j's counters and
* summary, each in facts and in each ring; and every secret, which shows only
* as far as D_CFG_DESC_OF_DB_SECRETS lets it, in prose and in facts. The
* suite passes at each of its settings.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_db_vendor_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <stdio.h>    // snprintf
#include <string.h>   // memcpy, memset, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/of/db_vendor_desc.h"  // describers
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, int64_t


//==============================================================================
// 1.  HELPERS
//==============================================================================

#if D_INTERNAL_DESC_OF_DB_VENDORS

// D_TESTS_VENDOR_SECRETS
//   constant: the secrets setting the suite is built at.
#define D_TESTS_VENDOR_SECRETS  D_CFG_DESC_OF_DB_SECRETS

#if (D_TESTS_VENDOR_SECRETS < 2)
/**
 * @brief Whether no kept fact's text holds a secret. A text value is its
 *        size's bytes, which need not end in a terminator, so it is
 *        searched by its size.
 *
 * @param[in] _keep    the keeper.
 * @param[in] _secret  the secret; not empty.
 * @return true when none does.
 */
static
bool
d_internal_tests_vendor_keeps_none(
    const struct dj_tests_of_keep* _keep,
    const char*                    _secret
)
{
    for (size_t index = 0u; index < _keep->count; ++index)
    {
        const struct dj_ostream_value* value = &_keep->facts[index].value;

        // not text
        if ( (value->kind != (int32_t)D_OSTREAM_VALUE_TEXT) ||
             (value->text == NULL) )
        {
            continue;
        }

        // each place the secret could start
        for (size_t at = 0u; at < value->size; ++at)
        {
            size_t length = 0u;

            // as far as the secret matches
            while ( (_secret[length] != '\0')      &&
                    ((at + length) < value->size)  &&
                    (value->text[at + length] == _secret[length]) )
            {
                ++length;
            }

            if (_secret[length] == '\0')
            {
                return false;
            }
        }
    }

    return true;
}
#endif  // D_TESTS_VENDOR_SECRETS < 2

#endif  // D_INTERNAL_DESC_OF_DB_VENDORS


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_of_db_vendor_layout
  The vendors' records against their types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_db_vendor_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t count = d_desc_of_db_vendor_layout_here(&rows);
    size_t index = count;
    int    agree = d_desc_of_db_vendor_agrees(&index);

    d_tests_of_layout(_suite,
                      "db's vendors",
                      D_INTERNAL_DESC_OF_DB_VENDORS,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

#if D_INTERNAL_DESC_OF_DB_VENDORS

/*
d_tests_desc_of_db_vendor_sql_options
  PostgreSQL's and MariaDB's connection options.
  Tests the following:
  - the host, the user and whether a password is set are the line; the
    database, the port and the vendor's own field the sentence
  - the password shows only where the build shows secrets (2), in a fact
    and in detail; elsewhere neither prose nor facts hold it
*/
static
void
d_tests_desc_of_db_vendor_sql_options(
    struct dj_test_suite* _suite
)
{
    struct dj_postgres_options postgres  = { "db.example", "app", "hunter2",
                                             "shop", 5433u, "require" };
    struct dj_mariadb_options  mariadb   = { "localhost", "root", NULL, NULL,
                                             0u, "/run/mysqld.sock" };
    struct dj_tests_of_keep    keep      = { 0 };
    char                       text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "PostgreSQL's and MariaDB's options");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_postgres_options),
                                     &postgres,
                                     &keep) == 0)   &&
                   (d_tests_of_text(&keep,
                                    "host",
                                    "db.example"))  &&
                   (d_tests_of_flag(&keep,
                                    "password_set",
                                    1u))            &&
                   (d_tests_of_is(&keep,
                                  "port",
                                  0u,
                                  5433u))           &&
                   (d_tests_of_text(&keep,
                                    "sslmode",
                                    "require")) ));
#if (D_TESTS_VENDOR_SECRETS == 2)
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "password",
                                 "hunter2"));
#else
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "password",
                                    NULL)) &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "hunter2")) ));
#endif
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_options),
                                     &mariadb,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "password_set",
                                    0u))           &&
                   (d_tests_of_text(&keep,
                                    "port",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "unix_socket",
                                    "/run/mysqld.sock")) ));

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_postgres_options),
                         &postgres,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the line",
                    text,
                    D_TESTS_OF_A "PostgreSQL connection to db.example, with "
                    "user app and a password");
    (void)d_tests_of_say(D_DESC_OF(dj_postgres_options),
                         &postgres,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 2)
    D_TESTS_OF_SAYS(_suite,
                    "the detail",
                    text,
                    D_TESTS_OF_A "PostgreSQL connection to db.example, with "
                    "user app and a password. Its database is shop. Its port "
                    "is 5433. Its SSL mode is require. Its password is "
                    "hunter2.");
#else
    D_TESTS_OF_SAYS(_suite,
                    "the detail",
                    text,
                    D_TESTS_OF_A "PostgreSQL connection to db.example, with "
                    "user app and a password. Its database is shop. Its port "
                    "is 5433. Its SSL mode is require.");
#endif
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_options),
                         &mariadb,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "MariaDB",
                    text,
                    D_TESTS_OF_A "MariaDB connection to localhost, with user "
                    "root. Its socket is /run/mysqld.sock.");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_db_vendor_mongodb_options
  MongoDB's connection options and its connection string.
  Tests the following:
  - a connection string is given at the line; the auth source and the
    replica set are the sentence
  - the string shows not at all by default; with its password masked at 1,
    its user, scheme and the rest as facts; in full at 2
  - a string without a password shows in full from 1; one without a scheme
    is all rest
*/
static
void
d_tests_desc_of_db_vendor_mongodb_options(
    struct dj_test_suite* _suite
)
{
    struct dj_mongodb_options options   = { NULL, "app", NULL, "shop", 0u,
                                            "admin", "rs0",
                                            "mongodb://app:s3cret@db1.example,"
                                            "db2.example/shop?replicaSet=rs0"
                                          };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "MongoDB's options and connection string");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "uri_set",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "uri_password",
                                    1u))           &&
                   (d_tests_of_text(&keep,
                                    "auth_source",
                                    "admin"))      &&
                   (d_tests_of_text(&keep,
                                    "replica_set",
                                    "rs0")) ));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "uri",
                                    NULL))  &&
                   (d_tests_of_text(&keep,
                                    "uri_user",
                                    NULL))  &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "s3cret")) ));
#elif (D_TESTS_VENDOR_SECRETS == 1)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "uri",
                                    NULL))              &&
                   (d_tests_of_text(&keep,
                                    "uri_user",
                                    "app"))             &&
                   (d_tests_of_text(&keep,
                                    "uri_scheme",
                                    "mongodb"))         &&
                   (d_tests_of_text(&keep,
                                    "uri_rest",
                                    "db1.example,db2.example/shop?"
                                    "replicaSet=rs0"))  &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "s3cret")) ));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "uri",
                                 "mongodb://app:s3cret@db1.example,"
                                 "db2.example/shop?replicaSet=rs0"));
#endif

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "withheld",
                    text,
                    D_TESTS_OF_A "MongoDB connection with user app and a "
                    "connection string. Its database is shop. Its users are "
                    "defined in admin. Its replica set is rs0.");
#elif (D_TESTS_VENDOR_SECRETS == 1)
    D_TESTS_OF_SAYS(_suite,
                    "masked",
                    text,
                    D_TESTS_OF_A "MongoDB connection with user app and a "
                    "connection string. Its database is shop. Its users are "
                    "defined in admin. Its replica set is rs0. Its connection "
                    "string is mongodb://app:****@db1.example,db2.example/"
                    "shop?replicaSet=rs0.");
#else
    D_TESTS_OF_SAYS(_suite,
                    "shown",
                    text,
                    D_TESTS_OF_A "MongoDB connection with user app and a "
                    "connection string. Its database is shop. Its users are "
                    "defined in admin. Its replica set is rs0. Its connection "
                    "string is mongodb://app:s3cret@db1.example,db2.example/"
                    "shop?replicaSet=rs0.");
#endif
#endif  // D_TESTS_OF_FULL_BUILD

    options.uri = "mongodb+srv://cluster.example/shop";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_flag(&keep,
                                    "uri_password",
                                    0u)) ));
#if (D_TESTS_VENDOR_SECRETS >= 1)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "uri",
                                    "mongodb+srv://cluster.example/shop"))  &&
                   (d_tests_of_text(&keep,
                                    "uri_user",
                                    NULL))                                  &&
                   (d_tests_of_text(&keep,
                                    "uri_scheme",
                                    "mongodb+srv")) ));
#endif

    options.uri = "db.example:27017";
#if (D_TESTS_VENDOR_SECRETS >= 1)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "uri_scheme",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "uri_rest",
                                    "db.example:27017")) ));
#endif
    (void)text;

    return;
}

/*
d_tests_desc_of_db_vendor_hidden
  Secrets a connection string holds where its userinfo's password isn't.
  Tests the following:
  - an option that is a password, whatever its case, its separator or its
    encoding: at 1 the string shows without its options, and says so
  - a string with no scheme, and one with a "://" further on
  - a string that isn't valid, its password written with a '/', a '?' or a
    '#' in it: at 1 none of it shows
  - at 0 and 1 no fact and no prose, in detail, holds the secret; at 2 the
    string is there whole
  - a setting that gives such an option is withheld as it is
*/
static
void
d_tests_desc_of_db_vendor_hidden(
    struct dj_test_suite* _suite
)
{
    static const char* const strings[][2] =
    {
        { "mongodb://h.example/db?tlsCertificateKeyFilePassword=s3cret&w=1",
          ". Its connection string is mongodb://h.example/db. Its connection "
          "string's options are left out: one is a password." },
        { "mongodb://app:s3cret@h.example/?w=1;PROXYPASSWORD=s3cret",
          ". Its connection string is mongodb://app:****@h.example/. Its "
          "connection string's options are left out: one is a password." },
        { "mongodb://h.example/?ssl%50EMKeyPwd=s3cret",
          ". Its connection string is mongodb://h.example/. Its connection "
          "string's options are left out: one is a password." },
        { "app:s3cret@h.example/db",
          ". Its connection string is app:****@h.example/db." },
        { "app:s3cret@h.example/db?appName=a://b",
          ". Its connection string is "
          "app:****@h.example/db?appName=a://b." },
        { "mongodb://app:s3cret/x@h.example/db", "" },
        { "mongodb://app:s3cret?x@h.example/db", "" },
        { "mongodb://app:s3cret#x@h.example/db", "" }
    };
    struct dj_mongodb_options options   = { NULL, NULL, NULL, NULL, 0u, NULL,
                                            NULL, NULL };
    struct dj_neo4j_options   neo4j     = { NULL, NULL, NULL, NULL, 0u, NULL };
    struct dj_mongodb_setting setting   = { D_MONGODB_SETTING_URI_OPTION, 0ul,
                                            "tlsCertificateKeyFilePassword",
                                            "s3cret" };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "secrets elsewhere in a connection string");

    // each string's facts and prose, MongoDB's then Neo4j's, as the build
    // allows
    for (size_t turn = 0u;
         turn < (2u * (sizeof(strings) / sizeof(strings[0])));
         ++turn)
    {
        const size_t               row    = turn / 2u;
        const bool                 second = ( (turn % 2u) == 1u );
        const struct dj_desc_type* type   =
            (second) ? D_DESC_OF(dj_neo4j_options)
                     : D_DESC_OF(dj_mongodb_options);
        const void*                object =
            (second) ? (const void*)&neo4j
                     : (const void*)&options;

        options.uri = strings[row][0];
        neo4j.uri   = strings[row][0];
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_facts(type,
                                         object,
                                         &keep) == 0) &&
                       (d_tests_of_flag(&keep,
                                        "uri_set",
                                        1u)) ));
#if (D_TESTS_VENDOR_SECRETS < 2)
        D_TESTS_FACT(_suite,
                     d_internal_tests_vendor_keeps_none(&keep,
                                                        "s3cret"));
#else
        D_TESTS_FACT(_suite,
                     d_tests_of_text(&keep,
                                     "uri",
                                     strings[row][0]));
#endif
#if D_TESTS_OF_FULL_BUILD
        (void)d_tests_of_say(type,
                             object,
                             D_DESC_RING_DETAILED,
                             text,
                             sizeof(text));
#if (D_TESTS_VENDOR_SECRETS < 2)
        {
            char wanted[320] = { 0 };

            (void)snprintf(wanted,
                           sizeof(wanted),
                           "%s%s connection with a connection string%s",
                           D_TESTS_OF_A,
                           (second) ? "Neo4j" : "MongoDB",
                           (D_TESTS_VENDOR_SECRETS == 1) ? strings[row][1]
                                                         : "");
            D_TESTS_OF_SAYS(_suite,
                            "withheld or masked",
                            text,
                            wanted);
        }
#else
        D_TEST_CHECK(_suite,
                     strstr(text,
                            strings[row][0]) != NULL);
#endif
#endif  // D_TESTS_OF_FULL_BUILD
    }

    // whether the options hold one is told at every setting
    options.uri = strings[0][0];
    (void)d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                           &options,
                           &keep);
    D_TESTS_FACT(_suite,
                 d_tests_of_flag(&keep,
                                 "uri_options_password",
                                 1u));
    options.uri = strings[3][0];
    (void)d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                           &options,
                           &keep);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_flag(&keep,
                                    "uri_options_password",
                                    0u)) &&
                   (d_tests_of_flag(&keep,
                                    "uri_password",
                                    1u)) ));

    // the same option as a setting
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_flag(&keep,
                                    "value_set",
                                    1u)) ));
#if (D_TESTS_VENDOR_SECRETS < 2)
    D_TESTS_FACT(_suite,
                 d_internal_tests_vendor_keeps_none(&keep,
                                                    "s3cret"));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "value",
                                 "s3cret"));
#endif
    (void)text;
    (void)strings;

    return;
}

/*
d_tests_desc_of_db_vendor_neo4j_options
  Neo4j's connection options and its connection string.
  Tests the following:
  - the fields every vendor's options share, and a connection string given,
    in each ring; a token is a password
  - the string not at all by default; with its password masked at 1, its
    user, its scheme with +s, and its hosts, database and routing context as
    facts; in full at 2
  - no connection string, and none of its parts
*/
static
void
d_tests_desc_of_db_vendor_neo4j_options(
    struct dj_test_suite* _suite
)
{
    struct dj_neo4j_options options   = { "db.example", "neo4j", "t0ken",
                                          "orders", 7688u, NULL };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "Neo4j's options and connection string");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_options),
                                     &options,
                                     &keep) == 0)                        &&
                   (d_tests_of_text(&keep, "host", "db.example"))        &&
                   (d_tests_of_text(&keep, "user", "neo4j"))             &&
                   (d_tests_of_flag(&keep, "password_set", 1u))          &&
                   (d_tests_of_text(&keep, "database", "orders"))        &&
                   (d_tests_of_is(&keep, "port", 0u, 7688u))             &&
                   (d_tests_of_flag(&keep, "uri_set", 0u))               &&
                   (d_tests_of_flag(&keep, "uri_password", 0u))          &&
                   (d_tests_of_flag(&keep, "uri_options_password", 0u))  &&
                   (d_tests_of_text(&keep, "uri_scheme", NULL))          &&
                   (d_tests_of_text(&keep, "uri", NULL)) ));
#if (D_TESTS_VENDOR_SECRETS < 2)
    D_TESTS_FACT(_suite,
                 d_internal_tests_vendor_keeps_none(&keep,
                                                    "t0ken"));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "password",
                                 "t0ken"));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_options),
                         &options,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "Neo4j connection");
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a host",
                    text,
                    D_TESTS_OF_A "Neo4j connection to db.example, with user "
                    "neo4j and a password. Its database is orders. Its port "
                    "is 7688.");
#endif

    options.host     = NULL;
    options.user     = NULL;
    options.password = NULL;
    options.database = NULL;
    options.port     = 0u;
    options.uri      = "neo4j+s://app:s3cret@db.example/orders?region=eu";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_options),
                                     &options,
                                     &keep) == 0)           &&
                   (d_tests_of_flag(&keep, "uri_set", 1u))  &&
                   (d_tests_of_flag(&keep, "uri_password", 1u)) ));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "uri", NULL))         &&
                   (d_tests_of_text(&keep, "uri_scheme", NULL))  &&
                   (d_tests_of_text(&keep, "uri_rest", NULL))    &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "s3cret")) ));
#elif (D_TESTS_VENDOR_SECRETS == 1)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "uri", NULL))              &&
                   (d_tests_of_text(&keep, "uri_user", "app"))        &&
                   (d_tests_of_text(&keep, "uri_scheme", "neo4j+s"))  &&
                   (d_tests_of_text(&keep, "uri_rest",
                                    "db.example/orders?region=eu"))   &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "s3cret")) ));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "uri",
                                 options.uri));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "withheld",
                    text,
                    D_TESTS_OF_A "Neo4j connection with a connection string");
#elif (D_TESTS_VENDOR_SECRETS == 1)
    D_TESTS_OF_SAYS(_suite,
                    "masked",
                    text,
                    D_TESTS_OF_A "Neo4j connection with a connection string. "
                    "Its connection string is "
                    "neo4j+s://app:****@db.example/orders?region=eu.");
#else
    D_TESTS_OF_SAYS(_suite,
                    "shown",
                    text,
                    D_TESTS_OF_A "Neo4j connection with a connection string. "
                    "Its connection string is "
                    "neo4j+s://app:s3cret@db.example/orders?region=eu.");
#endif
#endif  // D_TESTS_OF_FULL_BUILD
    (void)text;

    return;
}

/*
d_tests_desc_of_db_vendor_mariadb_setting
  MariaDB's settings.
  Tests the following:
  - each setting is read as its name reads it: seconds, a switch, a mode,
    an attribute and its value, NATIVE's option and argument
  - the init command shows from 1, and by default only that there is one
  - NATIVE's argument never shows, only that it is given; a name MariaDB
    does not have is unknown
*/
static
void
d_tests_desc_of_db_vendor_mariadb_setting(
    struct dj_test_suite* _suite
)
{
    int                       argument  = 3;
    struct dj_mariadb_setting setting   = { D_MARIADB_SETTING_READ_TIMEOUT,
                                            30ul, NULL, NULL };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "MariaDB's settings");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_setting),
                                     &setting,
                                     &keep) == 0)     &&
                   (d_tests_of_text(&keep,
                                    "setting",
                                    "read_timeout"))  &&
                   (d_tests_of_is(&keep,
                                  "number",
                                  0u,
                                  30u))               &&
                   (d_tests_of_text(&keep,
                                    "text_set",
                                    NULL))            &&
                   (d_tests_of_text(&keep,
                                    "mode",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "seconds",
                    text,
                    D_TESTS_OF_A "MariaDB read timeout setting of 30 "
                    "seconds");
    setting.name   = D_MARIADB_SETTING_SSL_MODE;
    setting.number = (unsigned long)D_MARIADB_SSL_REQUIRED;
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a mode",
                    text,
                    D_TESTS_OF_A "MariaDB SSL mode setting set to required");
    setting.name   = D_MARIADB_SETTING_COMPRESS;
    setting.number = 0ul;
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a switch",
                    text,
                    D_TESTS_OF_A "MariaDB compression setting turned off");
#endif

    setting.name   = D_MARIADB_SETTING_SSL_MODE;
    setting.number = (unsigned long)D_MARIADB_SSL_REQUIRED;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "mode",
                                    "required")) ));

    setting.name   = D_MARIADB_SETTING_INIT_COMMAND;
    setting.number = 0ul;
    setting.text   = "SET @token = 'k3y'";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_flag(&keep,
                                    "text_set",
                                    1u)) ));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "text",
                                    NULL)) &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "k3y")) ));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "text",
                                 "SET @token = 'k3y'"));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "a command withheld",
                    text,
                    D_TESTS_OF_A "MariaDB init command setting with a "
                    "command");
#else
    D_TESTS_OF_SAYS(_suite,
                    "a command",
                    text,
                    D_TESTS_OF_A "MariaDB init command setting running SET "
                    "@token = 'k3y'");
#endif

    setting.name  = D_MARIADB_SETTING_CONNECT_ATTRIBUTE;
    setting.text  = "program_name";
    setting.value = "app";
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an attribute",
                    text,
                    D_TESTS_OF_A "MariaDB connect attribute setting naming "
                    "program_name. Its value is app.");
#endif

    setting.name   = D_MARIADB_SETTING_NATIVE;
    setting.number = 7ul;
    setting.text   = NULL;
    setting.value  = &argument;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_setting),
                                     &setting,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "value",
                                    NULL))         &&
                   (d_tests_of_flag(&keep,
                                    "value_set",
                                    1u))           &&
                   (d_tests_of_is(&keep,
                                  "number",
                                  0u,
                                  7u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "native",
                    text,
                    D_TESTS_OF_A "MariaDB native option setting for option 7, "
                    "with an argument");
#endif

    setting.name = (enum dj_mariadb_setting_name)99;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mariadb_setting),
                                     &setting,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "setting",
                                    "unknown"))    &&
                   (d_tests_of_text(&keep,
                                    "number",
                                    NULL)) ));
    (void)text;

    return;
}

/*
d_tests_desc_of_db_vendor_mongodb_setting
  MongoDB's settings.
  Tests the following:
  - milliseconds, a switch, an API's version and flags
  - a key's passphrase shows only at 2; properties and an option's value
    from 1; by default, each only that it is given
*/
static
void
d_tests_desc_of_db_vendor_mongodb_setting(
    struct dj_test_suite* _suite
)
{
    struct dj_mongodb_setting setting   = { D_MONGODB_SETTING_SOCKET_TIMEOUT,
                                            5000ul, NULL, NULL };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "MongoDB's settings");
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "milliseconds",
                    text,
                    D_TESTS_OF_A "MongoDB socket timeout setting of 5000 ms");
    setting.name   = D_MONGODB_SETTING_TLS;
    setting.number = 1ul;
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a switch",
                    text,
                    D_TESTS_OF_A "MongoDB TLS setting turned on");
    setting.name   = D_MONGODB_SETTING_SERVER_API;
    setting.number = D_MONGODB_API_STRICT;
    setting.text   = "1";
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an API",
                    text,
                    D_TESTS_OF_A "MongoDB server API setting declaring "
                    "version 1. Its flags are 1.");
#endif

    setting.name   = D_MONGODB_SETTING_TLS_CERTIFICATE_KEY_PASSWORD;
    setting.number = 0ul;
    setting.text   = "pass phrase";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_flag(&keep,
                                    "text_set",
                                    1u)) ));
#if (D_TESTS_VENDOR_SECRETS == 2)
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "text",
                                 "pass phrase"));
#else
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep,
                                    "text",
                                    NULL)) &&
                   (d_internal_tests_vendor_keeps_none(&keep,
                                                       "phrase")) ));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 2)
    D_TESTS_OF_SAYS(_suite,
                    "a passphrase",
                    text,
                    D_TESTS_OF_A "MongoDB TLS key passphrase setting set to "
                    "pass phrase");
#else
    D_TESTS_OF_SAYS(_suite,
                    "a passphrase withheld",
                    text,
                    D_TESTS_OF_A "MongoDB TLS key passphrase setting with a "
                    "passphrase");
#endif
#endif

    setting.name = D_MONGODB_SETTING_AUTH_MECHANISM_PROPERTIES;
    setting.text = "AWS_SESSION_TOKEN:t0ken";
    D_TESTS_FACT(_suite,
                 d_tests_of_facts(D_DESC_OF(dj_mongodb_setting),
                                  &setting,
                                  &keep) == 0);
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 d_internal_tests_vendor_keeps_none(&keep,
                                                    "t0ken"));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "text",
                                 "AWS_SESSION_TOKEN:t0ken"));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "properties withheld",
                    text,
                    D_TESTS_OF_A "MongoDB auth mechanism properties setting "
                    "with properties");
#else
    D_TESTS_OF_SAYS(_suite,
                    "properties",
                    text,
                    D_TESTS_OF_A "MongoDB auth mechanism properties setting "
                    "set to AWS_SESSION_TOKEN:t0ken");
#endif
#endif

    setting.name  = D_MONGODB_SETTING_URI_OPTION;
    setting.text  = "w";
    setting.value = "majority";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_setting),
                                     &setting,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "text",
                                    "w"))          &&
                   (d_tests_of_flag(&keep,
                                    "value_set",
                                    1u)) ));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "value",
                                 NULL));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "value",
                                 "majority"));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_setting),
                         &setting,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "a value withheld",
                    text,
                    D_TESTS_OF_A "MongoDB connection-string option setting "
                    "naming w, with a value");
#else
    D_TESTS_OF_SAYS(_suite,
                    "a value",
                    text,
                    D_TESTS_OF_A "MongoDB connection-string option setting "
                    "naming w. Its value is majority.");
#endif
#endif
    (void)text;

    return;
}

/*
d_tests_desc_of_db_vendor_shapes
  The rest of the settings' shapes, the name ring, and options without a
connection string.
  Tests the following:
  - bytes, flags and a name, each as its shape reads it
  - at the name ring, a setting is its noun alone
  - MongoDB's options without a connection string have none of its parts
*/
static
void
d_tests_desc_of_db_vendor_shapes(
    struct dj_test_suite* _suite
)
{
    struct dj_mariadb_setting setting   = { D_MARIADB_SETTING_MAX_PACKET,
                                            1048576ul, NULL, NULL };
    struct dj_mongodb_options options   = { "db.example", NULL, NULL, NULL,
                                            27017u, NULL, NULL, NULL };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "bytes, flags, names, and no connection string");
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "bytes",
                    text,
                    D_TESTS_OF_A "MariaDB max packet setting of 1048576 "
                    "bytes");
    setting.name   = D_MARIADB_SETTING_CLIENT_FLAGS;
    setting.number = 2ul;
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "flags",
                    text,
                    D_TESTS_OF_A "MariaDB client flags setting set to 2");
    setting.name   = D_MARIADB_SETTING_CHARSET;
    setting.number = 0ul;
    setting.text   = "utf8mb4";
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a name",
                    text,
                    D_TESTS_OF_A "MariaDB character set setting set to "
                    "utf8mb4");
    (void)d_tests_of_say(D_DESC_OF(dj_mariadb_setting),
                         &setting,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "MariaDB character set setting");
#else
    (void)text;
#endif

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "uri_set",
                                    0u))           &&
                   (d_tests_of_flag(&keep,
                                    "uri_password",
                                    0u))           &&
                   (d_tests_of_text(&keep,
                                    "uri_rest",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "uri",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "replica_set",
                                    NULL)) ));
    (void)setting;

    return;
}

/*
d_tests_desc_of_db_vendor_neo4j_setting
  Neo4j's settings.
  Tests the following:
  - each name, in its enumerator's order, by its key and in its words, its
    number or its text read as the name reads it; a fetch size of 0 is every
    record at once
  - a mode past its last is unknown, and so is a name past the last
  - the fields a name does not read are left out
*/
static
void
d_tests_desc_of_db_vendor_neo4j_setting(
    struct dj_test_suite* _suite
)
{
    // each setting, its key, and its line
    static const struct
    {
        struct dj_neo4j_setting setting;
        const char*             key;
        const char*             line;
    } rows[] =
    {
        { { D_NEO4J_SETTING_CONNECT_TIMEOUT, 5000ul, "x" }, "connect_timeout",
          "connect timeout setting of 5000 ms" },
        { { D_NEO4J_SETTING_IO_TIMEOUT, 250ul, NULL }, "io_timeout",
          "I/O timeout setting of 250 ms" },
        { { D_NEO4J_SETTING_USER_AGENT, 1ul, "shop/2" }, "user_agent",
          "user agent setting set to shop/2" },
        { { D_NEO4J_SETTING_FETCH_SIZE, 1ul, NULL }, "fetch_size",
          "fetch size setting of 1 record" },
        { { D_NEO4J_SETTING_TLS, 1ul, NULL }, "tls",
          "TLS setting set to verify" },
        { { D_NEO4J_SETTING_TLS_CA_FILE, 0ul, "/ca.pem" }, "tls_ca_file",
          "TLS CA file setting naming /ca.pem" },
        { { D_NEO4J_SETTING_TLS_CERTIFICATE_FILE, 0ul, "/c.pem" },
          "tls_certificate_file",
          "TLS certificate file setting naming /c.pem" },
        { { D_NEO4J_SETTING_TLS_KEY_FILE, 0ul, "/k.pem" }, "tls_key_file",
          "TLS key file setting naming /k.pem" },
        { { D_NEO4J_SETTING_AUTH_SCHEME, 0ul, "bearer" }, "auth_scheme",
          "auth scheme setting set to bearer" },
        { { D_NEO4J_SETTING_AUTH_REALM, 0ul, "native" }, "auth_realm",
          "auth realm setting set to native" },
        { { D_NEO4J_SETTING_ACCESS, 1ul, NULL }, "access",
          "access setting set to read" },
        { { D_NEO4J_SETTING_IMPERSONATE, 0ul, "ann" }, "impersonate",
          "impersonated user setting set to ann" },
        { { D_NEO4J_SETTING_BOOKMARK, 0ul, "FB:kc" }, "bookmark",
          "bookmark setting set to FB:kc" },
        { { D_NEO4J_SETTING_NOTIFICATIONS, 0ul, "OFF" }, "notifications",
          "notifications setting set to OFF" }
    };
    struct dj_neo4j_setting setting   = { D_NEO4J_SETTING_FETCH_SIZE, 0ul,
                                          NULL };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "Neo4j's settings");

    // each name, by its enumerator
    for (size_t row = 0u; row < (sizeof(rows) / sizeof(rows[0])); ++row)
    {
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_setting),
                                         &rows[row].setting,
                                         &keep) == 0)           &&
                       ((size_t)rows[row].setting.name == row)  &&
                       (d_tests_of_text(&keep,
                                        "setting",
                                        rows[row].key)) ));
#if D_TESTS_OF_FULL_BUILD
        {
            char wanted[128] = { 0 };

            (void)snprintf(wanted,
                           sizeof(wanted),
                           "%sNeo4j %s",
                           D_TESTS_OF_A,
                           rows[row].line);
            (void)d_tests_of_say(D_DESC_OF(dj_neo4j_setting),
                                 &rows[row].setting,
                                 D_DESC_RING_SENTENCE,
                                 text,
                                 sizeof(text));
            D_TESTS_OF_SAYS(_suite,
                            rows[row].key,
                            text,
                            wanted);
        }
#endif
    }

    // a number's name reads no text, a text's no number
    (void)d_tests_of_facts(D_DESC_OF(dj_neo4j_setting),
                           &rows[0].setting,
                           &keep);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_is(&keep, "number", 0u, 5000u))  &&
                   (d_tests_of_text(&keep, "text", NULL))       &&
                   (d_tests_of_text(&keep, "mode", NULL)) ));
    (void)d_tests_of_facts(D_DESC_OF(dj_neo4j_setting),
                           &rows[2].setting,
                           &keep);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "text", "shop/2")) &&
                   (d_tests_of_text(&keep, "number", NULL)) ));

    // every record at once, then a mode and a name past the last
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_setting),
                         &setting,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "every record",
                    text,
                    D_TESTS_OF_A "Neo4j fetch size setting of every record at "
                    "once");
#else
    (void)text;
#endif
    setting.name   = D_NEO4J_SETTING_TLS;
    setting.number = 3ul;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep, "mode", "unknown")) ));
    setting.name = (enum dj_neo4j_setting_name)
                       ((int)D_NEO4J_SETTING_NOTIFICATIONS + 1);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_setting),
                                     &setting,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep, "setting", "unknown")) ));

    return;
}

/*
d_tests_desc_of_db_vendor_neo4j_transaction
  How a Neo4j transaction is begun.
  Tests the following:
  - all zero is a transaction that may write, with nothing more to say
  - one that only reads, its time limit and its metadata's count are the
    line; how long it is tried again, or that it never is, the sentence
*/
static
void
d_tests_desc_of_db_vendor_neo4j_transaction(
    struct dj_test_suite* _suite
)
{
    struct dj_neo4j_transaction_options options   = { D_NEO4J_ACCESS_WRITE,
                                                      0l, NULL, 0u, 0l };
    struct dj_tests_of_keep             keep      = { 0 };
    char                                text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a Neo4j transaction's options");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_transaction_options),
                                     &options,
                                     &keep) == 0)                    &&
                   (d_tests_of_text(&keep, "access", "write"))       &&
                   (d_tests_of_text(&keep, "timeout_ms", NULL))      &&
                   (d_tests_of_is(&keep, "metadata_count", 0u, 0u))  &&
                   (d_tests_of_flag(&keep, "retries", 1u))           &&
                   (d_tests_of_text(&keep, "retry_ms", NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_transaction_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "all zero",
                    text,
                    D_TESTS_OF_A "Neo4j transaction");
#endif

    options.access         = D_NEO4J_ACCESS_READ;
    options.timeout_ms     = 5000l;
    options.metadata_count = 1u;
    options.retry_ms       = 60000l;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_transaction_options),
                                     &options,
                                     &keep) == 0)                   &&
                   (d_tests_of_text(&keep, "access", "read"))       &&
                   (d_tests_of_is(&keep, "timeout_ms", 0u, 5000u))  &&
                   (d_tests_of_is(&keep, "retry_ms", 0u, 60000u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_transaction_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "reading",
                    text,
                    D_TESTS_OF_A "Neo4j transaction that only reads, with a "
                    "timeout of 5000 ms and 1 metadata entry. It is tried "
                    "again for up to 60000 ms.");
#endif

    options.access         = D_NEO4J_ACCESS_WRITE;
    options.timeout_ms     = 0l;
    options.metadata_count = 2u;
    options.retry_ms       = -1l;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_transaction_options),
                                     &options,
                                     &keep) == 0)           &&
                   (d_tests_of_flag(&keep, "retries", 0u))  &&
                   (d_tests_of_text(&keep, "retry_ms", NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_transaction_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "never again",
                    text,
                    D_TESTS_OF_A "Neo4j transaction with 2 metadata entries. "
                    "It is never tried again.");
#else
    (void)text;
#endif

    return;
}

#if D_DB_VENDOR_DESC_COUNTS_BUILT
/*
d_tests_desc_of_db_vendor_neo4j_counters
  What a Neo4j statement changed.
  Tests the following:
  - each count alone, one and many, as its own fact and in its own words
  - all of them, in the type's order; none is a statement that changed
    nothing
*/
static
void
d_tests_desc_of_db_vendor_neo4j_counters(
    struct dj_test_suite* _suite
)
{
    // each count's fact, and its words for 1 and for 2
    static const char* const counts[12][3] =
    {
        { "nodes_created", "1 node created", "2 nodes created" },
        { "nodes_deleted", "1 node deleted", "2 nodes deleted" },
        { "relationships_created", "1 relationship created",
          "2 relationships created" },
        { "relationships_deleted", "1 relationship deleted",
          "2 relationships deleted" },
        { "properties_set", "1 property set", "2 properties set" },
        { "labels_added", "1 label added", "2 labels added" },
        { "labels_removed", "1 label removed", "2 labels removed" },
        { "indexes_added", "1 index added", "2 indexes added" },
        { "indexes_removed", "1 index removed", "2 indexes removed" },
        { "constraints_added", "1 constraint added",
          "2 constraints added" },
        { "constraints_removed", "1 constraint removed",
          "2 constraints removed" },
        { "system_updates", "1 system update", "2 system updates" }
    };
    struct dj_neo4j_counters counters  = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                           0 };
    struct dj_tests_of_keep  keep      = { 0 };
    char                     text[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "Neo4j's counters");

    // each count alone, 1 and then 2
    for (size_t turn = 0u; turn < 24u; ++turn)
    {
        const size_t place = turn / 2u;
        int64_t      count = (int64_t)(turn % 2u) + 1;

        memset(&counters,
               0,
               sizeof(counters));
        // the counters are twelve int64_t and nothing else
        memcpy((unsigned char*)&counters + (place * sizeof(count)),
               &count,
               sizeof(count));
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_counters),
                                         &counters,
                                         &keep) == 0)           &&
                       (d_tests_of_flag(&keep, "changed", 1u))  &&
                       (d_tests_of_is(&keep,
                                      counts[place][0],
                                      0u,
                                      (unsigned long long)count)) ));
#if D_TESTS_OF_FULL_BUILD
        {
            char wanted[128] = { 0 };

            (void)snprintf(wanted,
                           sizeof(wanted),
                           "%sNeo4j statement with %s",
                           D_TESTS_OF_A,
                           counts[place][count]);
            (void)d_tests_of_say(D_DESC_OF(dj_neo4j_counters),
                                 &counters,
                                 D_DESC_RING_DETAILED,
                                 text,
                                 sizeof(text));
            D_TESTS_OF_SAYS(_suite,
                            counts[place][0],
                            text,
                            wanted);
        }
#endif
    }

    // several, in the type's order; then none
    memset(&counters,
           0,
           sizeof(counters));
    counters.nodes_created  = 3;
    counters.properties_set = 1;
    counters.labels_added   = 3;
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_counters),
                         &counters,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "several",
                    text,
                    D_TESTS_OF_A "Neo4j statement with 3 nodes created, 1 "
                    "property set and 3 labels added");
#endif
    memset(&counters,
           0,
           sizeof(counters));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_counters),
                                     &counters,
                                     &keep) == 0)           &&
                   (d_tests_of_flag(&keep, "changed", 0u))  &&
                   (d_tests_of_is(&keep, "nodes_created", 0u, 0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_counters),
                         &counters,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "nothing",
                    text,
                    D_TESTS_OF_A "Neo4j statement that changed nothing");
#else
    (void)text;
    (void)counts;
#endif

    return;
}

/*
d_tests_desc_of_db_vendor_neo4j_summary
  What Neo4j said of a statement.
  Tests the following:
  - each kind of statement, by its fact and its noun; one past the last is
    unknown
  - a write's counts are its line, and that it changed nothing is; a read is
    not said to have changed nothing
  - the database and the times are the sentence; a time of -1 and an empty
    database are left out
*/
static
void
d_tests_desc_of_db_vendor_neo4j_summary(
    struct dj_test_suite* _suite
)
{
    // each kind's fact and noun, enum dj_neo4j_query_type's order
    static const char* const kinds[6][2] =
    {
        { "unknown", "Neo4j statement" },
        { "read", "Neo4j read statement" },
        { "write", "Neo4j write statement" },
        { "read_write", "Neo4j read-write statement" },
        { "schema", "Neo4j schema statement" },
        { "unknown", "Neo4j statement" }
    };
    struct dj_neo4j_summary summary   = { 0 };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "Neo4j's summary of a statement");
    summary.database     = "";
    summary.available_ms = -1;
    summary.consumed_ms  = -1;

    // each kind, and one past the last
    for (int kind = 0; kind < 6; ++kind)
    {
        summary.type = (enum dj_neo4j_query_type)kind;
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_summary),
                                         &summary,
                                         &keep) == 0) &&
                       (d_tests_of_text(&keep,
                                        "query_type",
                                        kinds[kind][0])) ));
#if D_TESTS_OF_FULL_BUILD
        {
            char wanted[128] = { 0 };

            (void)snprintf(wanted,
                           sizeof(wanted),
                           "%s%s%s",
                           D_TESTS_OF_A,
                           kinds[kind][1],
                           (kind == (int)D_NEO4J_QUERY_READ)
                               ? ""
                               : " that changed nothing");
            (void)d_tests_of_say(D_DESC_OF(dj_neo4j_summary),
                                 &summary,
                                 D_DESC_RING_DETAILED,
                                 text,
                                 sizeof(text));
            D_TESTS_OF_SAYS(_suite,
                            "a kind",
                            text,
                            wanted);
        }
#endif
    }

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "database", NULL))      &&
                   (d_tests_of_text(&keep, "available_ms", NULL))  &&
                   (d_tests_of_text(&keep, "consumed_ms", NULL))   &&
                   (d_tests_of_flag(&keep, "metadata_set", 0u)) ));

    summary.type                   = D_NEO4J_QUERY_WRITE;
    summary.counters.nodes_created = 2;
    summary.database               = "orders";
    summary.available_ms           = 0;
    summary.consumed_ms            = 14;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_neo4j_summary),
                                     &summary,
                                     &keep) == 0)                   &&
                   (d_tests_of_text(&keep, "query_type", "write"))  &&
                   (d_tests_of_is(&keep, "nodes_created", 0u, 2u))  &&
                   (d_tests_of_text(&keep, "database", "orders"))   &&
                   (d_tests_of_is(&keep, "available_ms", 0u, 0u))   &&
                   (d_tests_of_is(&keep, "consumed_ms", 0u, 14u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_summary),
                         &summary,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a write",
                    text,
                    D_TESTS_OF_A "Neo4j write statement with 2 nodes created. "
                    "It ran in orders. Its first record took 0 ms. Its last "
                    "took 14 ms.");
    (void)d_tests_of_say(D_DESC_OF(dj_neo4j_summary),
                         &summary,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "Neo4j write statement");
#else
    (void)text;
    (void)kinds;
#endif

    return;
}

/*
d_tests_desc_of_db_vendor_write_counts
  MongoDB's write counts.
  Tests the following:
  - each count above 0 is the line; none is a write that changed nothing
*/
static
void
d_tests_desc_of_db_vendor_write_counts(
    struct dj_test_suite* _suite
)
{
    struct dj_mongodb_write_counts counts    = { 2, 0, 0, 1, 0 };
    struct dj_tests_of_keep        keep      = { 0 };
    char                           text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "MongoDB's write counts");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_write_counts),
                                     &counts,
                                     &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "inserted",
                                  0u,
                                  2u))             &&
                   (d_tests_of_is(&keep,
                                  "deleted",
                                  0u,
                                  1u))             &&
                   (d_tests_of_is(&keep,
                                  "matched",
                                  0u,
                                  0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_write_counts),
                         &counts,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "counts",
                    text,
                    D_TESTS_OF_A "MongoDB write with 2 inserted and 1 "
                    "deleted");
    counts.inserted = 0;
    counts.deleted  = 0;
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_write_counts),
                         &counts,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "nothing",
                    text,
                    D_TESTS_OF_A "MongoDB write that changed nothing");
    (void)d_tests_of_say(D_DESC_OF(dj_mongodb_write_counts),
                         &counts,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "MongoDB write");
#else
    (void)text;
#endif

    return;
}
#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT

/*
d_tests_desc_of_db_vendor_declare
  The vendors' types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_db_vendor_declare(
    struct dj_test_suite* _suite
)
{
    // the counts are chosen here, not inside D_TEST_CHECK's arguments: a
    // directive among a macro's arguments is undefined in C, and MSVC
    // refuses it
    bool declared =
        ( (d_desc_declare(D_DESC_OF(dj_postgres_options)) == 0)  &&
          (d_desc_declare(D_DESC_OF(dj_mariadb_options)) == 0)   &&
          (d_desc_declare(D_DESC_OF(dj_mongodb_options)) == 0)   &&
          (d_desc_declare(D_DESC_OF(dj_mariadb_setting)) == 0)   &&
          (d_desc_declare(D_DESC_OF(dj_mongodb_setting)) == 0)   &&
          (d_desc_declare(D_DESC_OF(dj_neo4j_options)) == 0)     &&
          (d_desc_declare(D_DESC_OF(dj_neo4j_setting)) == 0)     &&
          (d_desc_declare(D_DESC_OF(dj_neo4j_transaction_options)) == 0) );
#if D_DB_VENDOR_DESC_COUNTS_BUILT
    declared = ( (declared)                                                 &&
                 (d_desc_declare(D_DESC_OF(dj_mongodb_write_counts)) == 0)  &&
                 (d_desc_declare(D_DESC_OF(dj_neo4j_counters)) == 0)        &&
                 (d_desc_declare(D_DESC_OF(dj_neo4j_summary)) == 0) );
#endif

    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 declared);

    return;
}

#endif  // D_INTERNAL_DESC_OF_DB_VENDORS

/*
d_tests_desc_of_db_vendor
  The suite's section for desc/of/db_vendor_desc.h, in the module
d_tests_desc opened.
*/
void
d_tests_desc_of_db_vendor(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_db_vendor");

    d_tests_desc_of_db_vendor_layout(_suite);
#if D_INTERNAL_DESC_OF_DB_VENDORS
    d_tests_desc_of_db_vendor_sql_options(_suite);
    d_tests_desc_of_db_vendor_mongodb_options(_suite);
    d_tests_desc_of_db_vendor_neo4j_options(_suite);
    d_tests_desc_of_db_vendor_hidden(_suite);
    d_tests_desc_of_db_vendor_mariadb_setting(_suite);
    d_tests_desc_of_db_vendor_mongodb_setting(_suite);
    d_tests_desc_of_db_vendor_neo4j_setting(_suite);
    d_tests_desc_of_db_vendor_shapes(_suite);
    d_tests_desc_of_db_vendor_neo4j_transaction(_suite);
#if D_DB_VENDOR_DESC_COUNTS_BUILT
    d_tests_desc_of_db_vendor_write_counts(_suite);
    d_tests_desc_of_db_vendor_neo4j_counters(_suite);
    d_tests_desc_of_db_vendor_neo4j_summary(_suite);
#endif
    d_tests_desc_of_db_vendor_declare(_suite);
#endif

    return;
}
