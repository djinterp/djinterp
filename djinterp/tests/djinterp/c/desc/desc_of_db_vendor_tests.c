/*******************************************************************************
* djinterp [desc]                                      desc_of_db_vendor_tests.c
*
*   The suite of desc's describers of db's vendors' types
* (desc/of/db_vendor_desc.h), in DTest's C face: each type against its
* describer's record of it; then the connection options of PostgreSQL,
* MariaDB and MongoDB, MariaDB's and MongoDB's settings, and MongoDB's write
* counts, each in facts and in each ring; and every secret, which shows only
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
#include <string.h>   // strstr
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t
// djinterp
#include "../../../../inc/djinterp/c/desc/of/db_vendor_desc.h"  // describers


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
    struct dj_mongodb_setting setting   = { D_MONGODB_SETTING_URI_OPTION, 0ul,
                                            "tlsCertificateKeyFilePassword",
                                            "s3cret" };
    struct dj_tests_of_keep   keep      = { 0 };
    char                      text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "secrets elsewhere in a connection string");

    // each string's facts and prose, as the build allows
    for (size_t row = 0u; row < (sizeof(strings) / sizeof(strings[0])); ++row)
    {
        options.uri = strings[row][0];
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_facts(D_DESC_OF(dj_mongodb_options),
                                         &options,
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
        (void)d_tests_of_say(D_DESC_OF(dj_mongodb_options),
                             &options,
                             D_DESC_RING_DETAILED,
                             text,
                             sizeof(text));
#if (D_TESTS_VENDOR_SECRETS == 0)
        D_TESTS_OF_SAYS(_suite,
                        "withheld",
                        text,
                        D_TESTS_OF_A "MongoDB connection with a connection "
                        "string");
#elif (D_TESTS_VENDOR_SECRETS == 1)
        {
            char wanted[320] = { 0 };

            (void)snprintf(wanted,
                           sizeof(wanted),
                           "%s%s",
                           D_TESTS_OF_A "MongoDB connection with a "
                           "connection string",
                           strings[row][1]);
            D_TESTS_OF_SAYS(_suite,
                            "masked",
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

#if D_DB_VENDOR_DESC_COUNTS_BUILT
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
          (d_desc_declare(D_DESC_OF(dj_mongodb_setting)) == 0) );
#if D_DB_VENDOR_DESC_COUNTS_BUILT
    declared = ( (declared) &&
                 (d_desc_declare(D_DESC_OF(dj_mongodb_write_counts)) == 0) );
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
    d_tests_desc_of_db_vendor_hidden(_suite);
    d_tests_desc_of_db_vendor_mariadb_setting(_suite);
    d_tests_desc_of_db_vendor_mongodb_setting(_suite);
    d_tests_desc_of_db_vendor_shapes(_suite);
#if D_DB_VENDOR_DESC_COUNTS_BUILT
    d_tests_desc_of_db_vendor_write_counts(_suite);
#endif
    d_tests_desc_of_db_vendor_declare(_suite);
#endif

    return;
}
