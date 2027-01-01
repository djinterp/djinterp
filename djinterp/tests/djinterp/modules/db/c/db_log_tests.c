/*******************************************************************************
* djinterp [db]                                                   db_log_tests.c
*
*   The suite of db's codes for the log (db_log.h), in DTest's C face: both
* tables' rows against their enumerations and against the classes and grades
* ruled for them (the log's decisions 57, 75, 78 and 81), their templates,
* their registration, and the vendor's message as the knob allows it; the
* kinds' OpenTelemetry names and the status code each product's conventions
* name; and db's own djin, its rows, its registration, and the vendor's
* message as the run's setting allows it within the knob.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/db_log_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./db_log_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp
// djinterp
#include "../../../../../inc/djinterp/modules/db/c/db_log.h"  // under test
#include "../../../../../inc/djinterp/c/option/option_env.h"  // reading
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // own
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint16_t,
                                                          // INT32_MIN


//==============================================================================
// HARNESS
//==============================================================================

// D_TESTS_DB_LOG_CHECK
//   macro: records one check against the open test.
#define D_TESTS_DB_LOG_CHECK(_cond)  D_TEST_CHECK(dj_internal_suite, _cond)

// dj_internal_suite
//   state: the suite every check goes to, set by the section.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_tests_db_log_row
//   struct: what a row must be: its enumerator, its code, its class and
// grade as ruled.
struct dj_tests_db_log_row
{
    int32_t                   number;
    const struct dj_msg_code* code;
    uint16_t                  class_id;
    uint16_t                  grade;
};

/*
d_tests_db_log_rows
  Every row against what it must be: numbered as its enumerator, of its
table, with a name, its class and its grade; and the table holds them all,
in their order.
*/
static
void
d_tests_db_log_rows(
    const struct dj_msg_module*       _module,
    const struct dj_tests_db_log_row* _rows,
    size_t                            _count
)
{
    D_TESTS_DB_LOG_CHECK(_module->count == _count);

    for (size_t i = 0u; i < _count; ++i)
    {
        const struct dj_msg_code* code = _rows[i].code;

        D_TESTS_DB_LOG_CHECK( (code->number == _rows[i].number)      &&
                              (code->module == _module)              &&
                              (code->class_id == _rows[i].class_id)  &&
                              (code->grade == _rows[i].grade) );
        D_TESTS_DB_LOG_CHECK( (i < _module->count) &&
                              (_module->codes[i] == code) );
#if D_CFG_LOG_CODES
        D_TESTS_DB_LOG_CHECK( (code->name != NULL)  &&
                              (code->text != NULL)  &&
                              (code->facts != NULL) );
#endif  // D_CFG_LOG_CODES
    }

    return;
}

/*
d_tests_db_log_templates
  Every template compiles against its facts.
*/
static
void
d_tests_db_log_templates(
    const struct dj_msg_module* _module
)
{
    const struct dj_msg_code*       bad = NULL;
    struct dj_ostream_template_error error;  // filled before it is read

    D_TESTS_DB_LOG_CHECK(d_log_module_check(_module,
                                            &bad,
                                            &error) ==
                          D_OSTREAM_TEMPLATE_OK);
    D_TESTS_DB_LOG_CHECK(bad == NULL);

    return;
}


//==============================================================================
// TESTS
//==============================================================================

/*
d_tests_db_log_own
  db's own table.
  Tests the following:
  - six rows, numbered as dj_db_status numbers them, negative, in order, of
    the table "db"
  - each row's class and grade as ruled
  - every template compiles against its facts
*/
static
void
d_tests_db_log_own(void)
{
    static const struct dj_tests_db_log_row rows[] =
    {
        { D_DB_UNSUPPORTED, &dj_log_code_db_unsupported,
          D_MSG_CLASS_OPERATION_UNSUPPORTED, D_MSG_GRADE_REJECTED },
        { D_DB_EXISTS, &dj_log_code_db_exists,
          D_MSG_CLASS_CONSTRAINT_VIOLATED, D_MSG_GRADE_FAILED },
        { D_DB_NOT_FOUND, &dj_log_code_db_not_found,
          D_MSG_CLASS_LOOKUP_NOT_FOUND, D_MSG_GRADE_FAILED },
        { D_DB_INVALID_ARGUMENT, &dj_log_code_db_invalid_argument,
          D_MSG_CLASS_ARGUMENT_INVALID, D_MSG_GRADE_REJECTED },
        { D_DB_MISMATCH, &dj_log_code_db_mismatch,
          D_MSG_CLASS_TYPE_MISMATCH, D_MSG_GRADE_FAILED },
        { D_DB_WAIT, &dj_log_code_db_wait,
          D_MSG_CLASS_IO_WOULD_BLOCK, D_MSG_GRADE_SOFT }
    };

    (void)d_test_suite_block(dj_internal_suite,
                             "db_log");
    (void)d_test_suite_test(dj_internal_suite,
                            "db's own");

    D_TESTS_DB_LOG_CHECK(strcmp(dj_log_module_db.name,
                                "db") == 0);
    d_tests_db_log_rows(&dj_log_module_db,
                        rows,
                        sizeof(rows) / sizeof(rows[0]));
    d_tests_db_log_templates(&dj_log_module_db);

    return;
}

/*
d_tests_db_log_vendor
  The kinds' table.
  Tests the following:
  - ten rows, one for each kind but none, numbered as dj_db_vendor_kind
    numbers them, in order, of the table "db.vendor"
  - each row's class and grade as ruled
  - every template compiles against its facts
*/
static
void
d_tests_db_log_vendor(void)
{
    static const struct dj_tests_db_log_row rows[] =
    {
        { D_DB_VENDOR_KIND_CONNECTION, &dj_log_code_db_vendor_connection,
          D_MSG_CLASS_IO_FAILED, D_MSG_GRADE_FAILED },
        { D_DB_VENDOR_KIND_AUTH, &dj_log_code_db_vendor_auth,
          D_MSG_CLASS_ACCESS_UNAUTHENTICATED, D_MSG_GRADE_FAILED },
        { D_DB_VENDOR_KIND_CONSTRAINT, &dj_log_code_db_vendor_constraint,
          D_MSG_CLASS_CONSTRAINT_VIOLATED, D_MSG_GRADE_FAILED },
        { D_DB_VENDOR_KIND_SYNTAX, &dj_log_code_db_vendor_syntax,
          D_MSG_CLASS_SYNTAX_UNEXPECTED, D_MSG_GRADE_REJECTED },
        { D_DB_VENDOR_KIND_NOT_FOUND, &dj_log_code_db_vendor_not_found,
          D_MSG_CLASS_LOOKUP_NOT_FOUND, D_MSG_GRADE_REJECTED },
        { D_DB_VENDOR_KIND_BUSY, &dj_log_code_db_vendor_busy,
          D_MSG_CLASS_SYNC_BUSY, D_MSG_GRADE_SOFT },
        { D_DB_VENDOR_KIND_DATA, &dj_log_code_db_vendor_data,
          D_MSG_CLASS_VALUE_RANGE, D_MSG_GRADE_REJECTED },
        { D_DB_VENDOR_KIND_UNSUPPORTED, &dj_log_code_db_vendor_unsupported,
          D_MSG_CLASS_OPERATION_UNSUPPORTED, D_MSG_GRADE_REJECTED },
        { D_DB_VENDOR_KIND_INTERNAL, &dj_log_code_db_vendor_internal,
          D_MSG_CLASS_GENERIC_CALLEE, D_MSG_GRADE_FAILED },
        { D_DB_VENDOR_KIND_DENIED, &dj_log_code_db_vendor_denied,
          D_MSG_CLASS_ACCESS_DENIED, D_MSG_GRADE_FAILED }
    };

    (void)d_test_suite_test(dj_internal_suite,
                            "the kinds");

    D_TESTS_DB_LOG_CHECK(strcmp(dj_log_module_db_vendor.name,
                                "db.vendor") ==
                         0);
    d_tests_db_log_rows(&dj_log_module_db_vendor,
                        rows,
                        sizeof(rows) / sizeof(rows[0]));
    d_tests_db_log_templates(&dj_log_module_db_vendor);

    return;
}

/*
d_tests_db_log_add
  Registering, and the vendor's message.
  Tests the following:
  - both tables register, and again without harm
  - then a code of each is found by its number, and none for success or
    for no kind
  - a vendor's message comes back as the knob allows: itself by default
*/
static
void
d_tests_db_log_add(void)
{
    const char* const message = "duplicate key value";

    (void)d_test_suite_test(dj_internal_suite,
                            "registering");

    D_TESTS_DB_LOG_CHECK(d_db_log_add() == 0);
    D_TESTS_DB_LOG_CHECK(d_db_log_add() == 0);
    D_TESTS_DB_LOG_CHECK(d_log_code_find("db",
                                         2u,
                                         (int32_t)D_DB_NOT_FOUND) ==
                         &dj_log_code_db_not_found);
    D_TESTS_DB_LOG_CHECK(d_log_code_find("db",
                                         2u,
                                         (int32_t)D_DB_OK) == NULL);
    D_TESTS_DB_LOG_CHECK(
        d_log_code_find("db.vendor",
                        9u,
                        (int32_t)D_DB_VENDOR_KIND_CONSTRAINT) ==
        &dj_log_code_db_vendor_constraint);
    D_TESTS_DB_LOG_CHECK(
        d_log_code_find("db.vendor",
                        9u,
                        (int32_t)D_DB_VENDOR_KIND_NONE) == NULL);

    (void)d_test_suite_test(dj_internal_suite,
                            "the vendor's message");

#if (D_INTERNAL_DB_LOG_VENDOR_MESSAGE == 1)
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == message);
#else
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == NULL);
#endif  // D_INTERNAL_DB_LOG_VENDOR_MESSAGE
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(NULL) == NULL);

    return;
}

/*
d_tests_db_log_names
  OpenTelemetry's names for the kinds' facts.
  Tests the following:
  - system is db.system.name and status_code db.response.status_code
  - code, sqlstate and message have no name; db's own table names none
*/
static
void
d_tests_db_log_names(void)
{
    const char* name = NULL;

    (void)d_test_suite_test(dj_internal_suite,
                            "the kinds' names");

    name = d_log_fact_otel_name(&dj_log_module_db_vendor,
                                "system",
                                6u);
    D_TESTS_DB_LOG_CHECK( (name != NULL) &&
                          (strcmp(name,
                                  "db.system.name") == 0) );
    name = d_log_fact_otel_name(&dj_log_module_db_vendor,
                                "status_code",
                                11u);
    D_TESTS_DB_LOG_CHECK( (name != NULL) &&
                          (strcmp(name,
                                  "db.response.status_code") == 0) );
    D_TESTS_DB_LOG_CHECK(d_log_fact_otel_name(&dj_log_module_db_vendor,
                                              "code",
                                              4u) == NULL);
    D_TESTS_DB_LOG_CHECK(d_log_fact_otel_name(&dj_log_module_db_vendor,
                                              "sqlstate",
                                              8u) ==
                         NULL);
    D_TESTS_DB_LOG_CHECK(d_log_fact_otel_name(&dj_log_module_db_vendor,
                                              "message",
                                              7u) == NULL);
    D_TESTS_DB_LOG_CHECK(d_log_fact_otel_name(&dj_log_module_db,
                                              "system",
                                              6u) == NULL);

    return;
}

/*
d_tests_db_log_status_is
  1 when the product's status code is the text given, its length returned.
*/
static int
d_tests_db_log_status_is(
    const char* _system,
    int32_t     _code,
    const char* _sqlstate,
    const char* _want
)
{
    char         text[D_DB_LOG_STATUS_CODE_SIZE];  // filled before it is read
    const size_t length = d_db_log_status_code(_system,
                                               _code,
                                               _sqlstate,
                                               text,
                                               sizeof(text));

    return ( (length == strlen(_want)) &&
             (strcmp(text,
                     _want) == 0) ) ? 1 : 0;
}

/*
d_tests_db_log_status_code
  The status code each product's conventions name.
  Tests the following:
  - postgresql's is its SQLSTATE, and it has none without one
  - mysql's, mariadb's, sqlite's and mongodb's is the vendor's own code,
    with a SQLSTATE or without
  - another product's, or none named, is SQLSTATE/code with both, either
    alone, and the SQLSTATE alone beside a code of 0
  - a SQLSTATE not five characters long counts as none; a negative code
    and INT32_MIN are spelled whole
  - too little room gives 0 and an empty text
*/
static
void
d_tests_db_log_status_code(void)
{
    char text[8];  // filled before it is read

    (void)d_test_suite_test(dj_internal_suite,
                            "the status code");

    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("postgresql",
                                                  7,
                                                  "23505",
                                                  "23505"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("postgresql",
                                                  7,
                                                  NULL,
                                                  ""));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("postgresql",
                                                  7,
                                                  "2350",
                                                  ""));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("mysql",
                                                  1062,
                                                  "23000",
                                                  "1062"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("mariadb",
                                                  1045,
                                                  NULL,
                                                  "1045"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("sqlite",
                                                  19,
                                                  NULL,
                                                  "19"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("mongodb",
                                                  11000,
                                                  NULL,
                                                  "11000"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("other_sql",
                                                  1071,
                                                  "42000",
                                                  "42000/1071"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("other_sql",
                                                  0,
                                                  "42000",
                                                  "42000"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is(NULL,
                                                  5,
                                                  NULL,
                                                  "5"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is(NULL,
                                                  5,
                                                  "4200",
                                                  "5"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("sqlite",
                                                  -7,
                                                  NULL,
                                                  "-7"));
    D_TESTS_DB_LOG_CHECK(d_tests_db_log_status_is("mysql",
                                                  INT32_MIN,
                                                  NULL,
                                                  "-2147483648"));

    text[0] = 'x';
    D_TESTS_DB_LOG_CHECK( (d_db_log_status_code("other_sql",
                                                1071,
                                                "42000",
                                                text,
                                                sizeof(text)) == 0u) &&
                          (text[0] == '\0') );
    D_TESTS_DB_LOG_CHECK(d_db_log_status_code("sqlite",
                                              19,
                                              NULL,
                                              NULL,
                                              0u) ==
                         0u);

    return;
}

/*
d_tests_db_log_settings
  db's own djin, as db_log.h declares it and db_log.c defines it.
  Tests the following:
  - the djin is named "db", with one setting and one scope, log, and its
    rows are well formed (d_option_env_verify)
  - vendor_message reads the knob, D_CFG_DB_LOG_VENDOR_MESSAGE, by default,
    and names it as its default's knob
*/
static
void
d_tests_db_log_settings(void)
{
    struct dj_option_env* const djin = d_db_djin();

    (void)d_test_suite_test(dj_internal_suite,
                            "db's djin");

    D_TESTS_DB_LOG_CHECK(djin != NULL);
    D_TESTS_DB_LOG_CHECK(d_option_env_verify(djin).is_ok);
    D_TESTS_DB_LOG_CHECK( (djin->name != NULL)  &&
                          (strcmp(djin->name,
                                  "db") == 0)   &&
                          (djin->scope_count == 1u) );
    D_TESTS_DB_LOG_CHECK( (d_db_settings == 1)                &&
                          (d_db_setting_vendor_message == 0)  &&
                          (d_db_scopes == 1)                  &&
                          (d_db_scope_log == 0) );
    D_TESTS_DB_LOG_CHECK(
        d_option_env_bool(djin,
                          D_OPTION_ENV_DJIN_SCOPE(db,
                                                  log),
                          D_OPTION_ENV_DJIN_VAR(db,
                                                vendor_message)) ==
        (D_CFG_DB_LOG_VENDOR_MESSAGE != 0));
    D_TESTS_DB_LOG_CHECK(
        d_option_env_source(djin,
                            D_OPTION_ENV_DJIN_SCOPE(db,
                                                    log),
                            D_OPTION_ENV_DJIN_VAR(db,
                                                  vendor_message)) ==
        (int32_t)D_OPTION_ENV_SOURCE_DEFAULT);

    return;
}

/*
d_tests_db_log_register
  db's djin in a registry of the suite's own, and the vendor's message as a
run's setting allows it.
  Tests the following:
  - d_db_register lists the djin, and a second time is KEY_DUPLICATE
  - db.log.vendor_message=false, from a file, keeps the message out; true,
    from the command line, lets it back in, where the knob does
  - db.vendor_message, the global binding, yields to the scope's own of
    higher standing, and wins over it with higher standing still
  - where the knob leaves messages out, true is refused from every source,
    and the message stays out
  - taken off the registry, the djin reads its default again
*/
static
void
d_tests_db_log_register(void)
{
    static struct dj_option_env_registry registry;
    static const char* const  message = "UNIQUE constraint failed: t.c";

    (void)d_test_suite_test(dj_internal_suite,
                            "db's djin in a registry");

    struct dj_option_result result = d_option_env_registry_init(&registry,
                                                                "tests");
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    result = d_db_register(&registry);
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_option_env_registry_find(&registry,
                                                    "db",
                                                    2u) ==
                         d_db_djin());
    result = d_db_register(&registry);
    D_TESTS_DB_LOG_CHECK(d_option_result_status(&result) ==
                         (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);

    // the scope's own binding
    result = d_option_env_registry_put(&registry,
                                       "db.log.vendor_message=false",
                                       D_OPTION_ENV_SOURCE_FILE);
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == NULL);

#if D_CFG_DB_LOG_VENDOR_MESSAGE
    result = d_option_env_registry_put(&registry,
                                       "db.log.vendor_message=true",
                                       D_OPTION_ENV_SOURCE_COMMAND_LINE);
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == message);

    // a global binding from a file yields to the scope's from the command
    // line; one from an override outranks it
    result = d_option_env_registry_put(&registry,
                                       "db.vendor_message=false",
                                       D_OPTION_ENV_SOURCE_FILE);
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == message);
    result = d_option_env_registry_put(&registry,
                                       "db.vendor_message=false",
                                       D_OPTION_ENV_SOURCE_OVERRIDE);
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == NULL);
#else
    // true is refused as not built, and nothing changes
    result = d_option_env_registry_put(&registry,
                                       "db.log.vendor_message=true",
                                       D_OPTION_ENV_SOURCE_COMMAND_LINE);
    D_TESTS_DB_LOG_CHECK(!result.is_ok);
    result = d_option_env_registry_put(&registry,
                                       "db.vendor_message=true",
                                       D_OPTION_ENV_SOURCE_OVERRIDE);
    D_TESTS_DB_LOG_CHECK(!result.is_ok);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) == NULL);
#endif

    // off the registry: the default again
    result = d_option_env_registry_remove(&registry,
                                          d_db_djin());
    D_TESTS_DB_LOG_CHECK(result.is_ok);
    D_TESTS_DB_LOG_CHECK(
        d_option_env_source(d_db_djin(),
                            D_OPTION_ENV_DJIN_SCOPE(db,
                                                    log),
                            D_OPTION_ENV_DJIN_VAR(db,
                                                  vendor_message)) ==
        (int32_t)D_OPTION_ENV_SOURCE_DEFAULT);
    D_TESTS_DB_LOG_CHECK(d_db_log_vendor_message(message) ==
                         ((D_CFG_DB_LOG_VENDOR_MESSAGE != 0) ? message
                                                             : NULL));

    return;
}


//==============================================================================
// RUN
//==============================================================================

/*
d_tests_db_log
  The suite's section.
*/
void
d_tests_db_log(
    struct dj_test_suite* _suite
)
{
    dj_internal_suite = _suite;

    (void)d_test_suite_module(_suite,
                              "db_log");
    (void)d_test_suite_describe(_suite,
                                "db's codes for the log");

    d_tests_db_log_own();
    d_tests_db_log_vendor();
    d_tests_db_log_add();
    d_tests_db_log_names();
    d_tests_db_log_status_code();
    d_tests_db_log_settings();
    d_tests_db_log_register();

    dj_internal_suite = NULL;

    return;
}
