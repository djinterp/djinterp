/*******************************************************************************
* djinterp [desc]                                             desc_of_db_tests.c
*
*   The suite of desc's describers of db's common types
* (desc/of/db_desc.h), in DTest's C face: each type against its describer's
* record of it; then a column to create, a column of a table, the two lists,
* a call's wait, and a query's value, field and rows, each in facts and in
* each ring; and the type's words against db's own. Expectations follow the
* knobs a build has.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_db_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp
// djinterp
#include "../../../../inc/djinterp/c/desc/of/db_desc.h"  // describers


//==============================================================================
// 1.  HELPERS
//==============================================================================

#if D_INTERNAL_DESC_OF_DB

/**
 * @brief Whether the kept fact of a key at a depth is a text.
 *
 * @param[in] _keep   the keeper.
 * @param[in] _key    the key.
 * @param[in] _depth  the depth.
 * @param[in] _value  the text.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_tests_db_text_at(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key,
    uint32_t                       _depth,
    const char*                    _value
)
{
    const struct dj_desc_fact* fact = d_tests_of_find(_keep,
                                                      _key,
                                                      _depth);

    return ( (fact != NULL)                                       &&
             (fact->value.kind == (int32_t)D_OSTREAM_VALUE_TEXT)  &&
             (fact->value.text != NULL)                           &&
             (strcmp(fact->value.text,
                     _value) == 0) ) ? 1 : 0;
}

/**
 * @brief How many kept facts have a key, at any depth.
 *
 * @param[in] _keep  the keeper.
 * @param[in] _key   the key.
 * @return the count.
 */
static
size_t
d_internal_tests_db_count(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key
)
{
    size_t count = 0u;

    for (size_t index = 0u; index < _keep->count; ++index)
    {
        // a fact of the key
        if ( (_keep->facts[index].key != NULL) &&
             (strcmp(_keep->facts[index].key,
                     _key) == 0) )
        {
            ++count;
        }
    }

    return count;
}

#endif  // D_INTERNAL_DESC_OF_DB


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_of_db_layout
  db's records against its types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_db_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t count = d_desc_of_db_layout_here(&rows);
    size_t index = count;
    int    agree = d_desc_of_db_agrees(&index);

    d_tests_of_layout(_suite,
                      "db",
                      D_INTERNAL_DESC_OF_DB,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

#if D_INTERNAL_DESC_OF_DB

/*
d_tests_desc_of_db_column
  A column to create.
  Tests the following:
  - its facts read its flags one by one; a size, a scale and a place of 0,
    and strings left null, are none
  - its noun is its type's; NOT NULL and UNIQUE stand before it, its name
    after it, at the line
  - its key, its default and a vendor type are its sentence; a length, or a
    decimal's precision and scale, its detail
  - a vendor type stands in for the type's noun; a type db does not name
    reads as unknown
*/
static
void
d_tests_desc_of_db_column(
    struct dj_test_suite* _suite
)
{
    struct dj_db_column     column    = { "email", D_DB_TYPE_STRING,
                                          (D_DB_COLUMN_NOT_NULL |
                                           D_DB_COLUMN_UNIQUE),
                                          NULL, 255u, 0u, NULL, 0u };
    struct dj_db_column     key       = { "id", D_DB_TYPE_BIG_INTEGER,
                                          (D_DB_COLUMN_PRIMARY_KEY |
                                           D_DB_COLUMN_AUTO_INCREMENT),
                                          NULL, 0u, 0u, NULL, 0u };
    struct dj_db_column     price     = { "price", D_DB_TYPE_DECIMAL,
                                          D_DB_COLUMN_PRIMARY_KEY, "0",
                                          10u, 2u, NULL, 2u };
    struct dj_db_column     vendor    = { "doc", D_DB_TYPE_JSON, 0u, NULL,
                                          0u, 0u, "JSONB", 0u };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[320] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a column to create");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column),
                                     &column,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "name",
                                    "email"))      &&
                   (d_tests_of_text(&keep,
                                    "data_type",
                                    "string"))     &&
                   (d_tests_of_flag(&keep,
                                    "not_null",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "unique",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "primary_key",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "size",
                                  0u,
                                  255u))           &&
                   (d_tests_of_text(&keep,
                                    "scale",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "default",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "key_place",
                                    NULL)) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column),
                                     &price,
                                     &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "scale",
                                  0u,
                                  2u))             &&
                   (d_tests_of_is(&keep,
                                  "key_place",
                                  0u,
                                  2u))             &&
                   (d_tests_of_text(&keep,
                                    "default",
                                    "0")) ));

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_column),
                         &column,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "string column");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column),
                         &column,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the detail",
                    text,
                    D_TESTS_OF_A "not-null unique string column named "
                    "email. Its length is at most 255.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column),
                         &key,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a key",
                    text,
                    D_TESTS_OF_A "big integer column named id. It is in the "
                    "primary key. It auto-increments.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column),
                         &price,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a decimal",
                    text,
                    D_TESTS_OF_A "decimal column named price. It is place 2 "
                    "of the primary key. Its default is 0. Its precision is "
                    "10 and its scale 2.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column),
                         &vendor,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a vendor type",
                    text,
                    D_TESTS_OF_A "column named doc. Its type is written "
                    "JSONB.");
#else
    (void)text;
    (void)key;
    (void)vendor;
#endif

    vendor.type     = (enum dj_db_type)99;
    vendor.type_sql = NULL;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column),
                                     &vendor,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "data_type",
                                    "unknown")) ));

    return;
}

/*
d_tests_desc_of_db_type_words
  A column's type words against db's own.
  Tests the following:
  - for every type db names, and one past them, the data_type fact reads
    as d_db_type_name names it
*/
static
void
d_tests_desc_of_db_type_words(
    struct dj_test_suite* _suite
)
{
    struct dj_db_column     column = { "c", D_DB_TYPE_NONE, 0u, NULL, 0u, 0u,
                                       NULL, 0u };
    struct dj_tests_of_keep keep   = { 0 };
    bool                    agree  = true;

    (void)d_test_suite_test(_suite,
                            "a type reads as db names it");

    for (int type = 0; type <= 15; ++type)
    {
        column.type = (enum dj_db_type)type;

        // the type's fact, and db's name for it
        if ( (d_tests_of_facts(D_DESC_OF(dj_db_column),
                               &column,
                               &keep) == 0) &&
             (!d_tests_of_text(&keep,
                               "data_type",
                               d_db_type_name(column.type))) )
        {
            agree = false;
        }
    }

    D_TESTS_FACT(_suite,
                 agree);

    return;
}

/*
d_tests_desc_of_db_column_info
  A column of a table.
  Tests the following:
  - an empty declared type is none, as is a place in the key of 0
  - NOT NULL and generated stand before the noun, its name after it, at
    the line; its declared type, its key and its default are its sentence
*/
static
void
d_tests_desc_of_db_column_info(
    struct dj_test_suite* _suite
)
{
    struct dj_db_column_info id        = { "id", "INTEGER", NULL, 1, true,
                                           false };
    struct dj_db_column_info total     = { "total", "", "0", 0, false,
                                           true };
    struct dj_tests_of_keep  keep      = { 0 };
    char                     text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a column of a table");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column_info),
                                     &id,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "declared_type",
                                    "INTEGER"))    &&
                   (d_tests_of_is(&keep,
                                  "primary_key",
                                  0u,
                                  1u))             &&
                   (d_tests_of_flag(&keep,
                                    "not_null",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "generated",
                                    0u)) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column_info),
                                     &total,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "declared_type",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "primary_key",
                                    NULL))         &&
                   (d_tests_of_flag(&keep,
                                    "generated",
                                    1u)) ));

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_column_info),
                         &id,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a key",
                    text,
                    D_TESTS_OF_A "not-null column named id. Its declared "
                    "type is INTEGER. It is place 1 of the primary key.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column_info),
                         &total,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "generated",
                    text,
                    D_TESTS_OF_A "generated column named total. Its default "
                    "is 0.");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_db_lists
  A column list and a name list.
  Tests the following:
  - a list's noun is its name; its count is its line, or that it is
    empty
  - a column list's facts nest its columns, a level each, with a table
    column's facts; a name list's its names, a fact each
  - in JSON both are arrays, so every name is there to read
  - where the sink allows one level, the columns' facts are left out, and
    the describer does not say that the sink stopped
*/
static
void
d_tests_desc_of_db_lists(
    struct dj_test_suite* _suite
)
{
    struct dj_db_column_info columns[2] =
    {
        { "id", "INTEGER", NULL, 1, true, false },
        { "name", "TEXT", NULL, 0, false, false }
    };
    char*                    names[3]  = { (char*)"users", (char*)"orders",
                                           NULL };
    struct dj_db_column_list list      = { 2u, columns };
    struct dj_db_name_list   named     = { 2u, names };
    struct dj_db_column_list none      = { 0u, NULL };
    struct dj_tests_of_keep  keep      = { 0 };
    char                     text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a column list and a name list");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_column_list),
                                     &list,
                                     &keep) == 0)       &&
                   (d_tests_of_is(&keep,
                                  "count",
                                  0u,
                                  2u))                  &&
                   (d_internal_tests_db_text_at(&keep,
                                                "name",
                                                2u,
                                                "id"))  &&
                   (d_internal_tests_db_count(&keep,
                                              "not_null") == 2u) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts_within(D_DESC_OF(dj_db_column_list),
                                            &list,
                                            1u,
                                            &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "count",
                                  0u,
                                  2u))                    &&
                   (d_internal_tests_db_count(&keep,
                                              "not_null") == 0u) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_name_list),
                                     &named,
                                     &keep) == 0)          &&
                   (d_tests_of_is(&keep,
                                  "count",
                                  0u,
                                  2u))                     &&
                   (d_internal_tests_db_text_at(&keep,
                                                "name",
                                                1u,
                                                "users"))  &&
                   (d_internal_tests_db_count(&keep,
                                              "name") == 2u) ));

#if D_TESTS_OF_FULL_BUILD
    #if D_TESTS_OF_JSON
    (void)d_tests_of_json(D_DESC_OF(dj_db_name_list),
                          &named,
                          text,
                          sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "names, in JSON",
                    text,
                    "{\"type\":\"name list\",\"count\":2,"
                    "\"names\":[\"users\",\"orders\"]}");
    #endif  // D_TESTS_OF_JSON
    (void)d_tests_of_say(D_DESC_OF(dj_db_column_list),
                         &list,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "columns",
                    text,
                    D_TESTS_OF_A "column list with 2 columns");
    (void)d_tests_of_say(D_DESC_OF(dj_db_column_list),
                         &none,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "no columns",
                    text,
                    D_TESTS_OF_AN "empty column list");
    (void)d_tests_of_say(D_DESC_OF(dj_db_name_list),
                         &named,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "names",
                    text,
                    D_TESTS_OF_A "name list with 2 names");
    (void)d_tests_of_say(D_DESC_OF(dj_db_name_list),
                         &named,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a list's name",
                    text,
                    "name list");
#else
    (void)text;
    (void)none;
#endif

    return;
}

/*
d_tests_desc_of_db_pending
  What a call waits for.
  Tests the following:
  - no socket is none, and so is a timeout that is not asked for
  - what it waits for, and a timeout, are its line; its socket and the
    layer's deadline its detail; a wait for nothing is idle
*/
static
void
d_tests_desc_of_db_pending(
    struct dj_test_suite* _suite
)
{
    struct dj_db_pending    wait      = { 7u,
                                          (D_DB_WAIT_READ |
                                           D_DB_WAIT_TIMEOUT),
                                          500u, 0.0, 0u };
    struct dj_db_pending    idle      = { D_DB_SOCKET_NONE, 0u, 0u, 0.0,
                                          0u };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a call's wait");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_pending),
                                     &wait,
                                     &keep) == 0)  &&
                   (d_tests_of_is(&keep,
                                  "socket",
                                  0u,
                                  7u))             &&
                   (d_tests_of_flag(&keep,
                                    "read",
                                    1u))           &&
                   (d_tests_of_flag(&keep,
                                    "write",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "timeout_ms",
                                  0u,
                                  500u))           &&
                   (d_tests_of_text(&keep,
                                    "deadline",
                                    NULL)) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_pending),
                                     &idle,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "socket",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "timeout_ms",
                                    NULL)) ));

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_pending),
                         &wait,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a read",
                    text,
                    D_TESTS_OF_A "database wait to read, with a 500 ms "
                    "timeout. Its socket is 7.");
    wait.events = (D_DB_WAIT_READ | D_DB_WAIT_WRITE);
    (void)d_tests_of_say(D_DESC_OF(dj_db_pending),
                         &wait,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "either",
                    text,
                    D_TESTS_OF_A "database wait to read or write");
    wait.events   = D_DB_WAIT_WRITE;
    wait.deadline = 12.5;
    (void)d_tests_of_say(D_DESC_OF(dj_db_pending),
                         &wait,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a write",
                    text,
                    D_TESTS_OF_A "database wait to write. Its socket is 7. "
                    "The layer's deadline is at 12.5 seconds.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_pending),
                         &idle,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "idle",
                    text,
                    D_TESTS_OF_AN "idle database wait");
#else
    (void)text;
#endif

    return;
}

#if D_DB_DESC_ROWS_BUILT

/*
d_tests_desc_of_db_value
  A value of a row.
  Tests the following:
  - a number's and a text's value is a fact; a blob's is none, its size
    is
  - a number is equal to its value, a text and a blob have their bytes,
    at the line; a text reads at the sentence; an empty one is empty
*/
static
void
d_tests_desc_of_db_value(
    struct dj_test_suite* _suite
)
{
    struct dj_db_value      value     = { D_DB_VALUE_INTEGER, 0u, { 0 } };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a value");
    value.as.integer = 42;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_value),
                                     &value,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "value_type",
                                    "integer"))    &&
                   (d_tests_of_is(&keep,
                                  "value",
                                  0u,
                                  42u))            &&
                   (d_tests_of_text(&keep,
                                    "size",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an integer",
                    text,
                    D_TESTS_OF_AN "integer equal to 42");
#endif

    value.type    = D_DB_VALUE_TEXT;
    value.size    = 5u;
    value.as.text = "hello";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_value),
                                     &value,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "value",
                                    "hello"))      &&
                   (d_tests_of_is(&keep,
                                  "size",
                                  0u,
                                  5u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a text",
                    text,
                    D_TESTS_OF_A "text value with 5 bytes. It reads "
                    "\"hello\".");
    value.size    = 0u;
    value.as.text = "";
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an empty text",
                    text,
                    D_TESTS_OF_AN "empty text value");
#endif

    value.type    = D_DB_VALUE_BLOB;
    value.size    = 3u;
    value.as.blob = "abc";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_value),
                                     &value,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "value",
                                    NULL))         &&
                   (d_tests_of_is(&keep,
                                  "size",
                                  0u,
                                  3u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a blob",
                    text,
                    D_TESTS_OF_A "blob with 3 bytes");
    value.type    = D_DB_VALUE_REAL;
    value.size    = 0u;
    value.as.real = 1.5;
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a real",
                    text,
                    D_TESTS_OF_A "real number equal to 1.5");
    value.type = D_DB_VALUE_NULL;
    (void)d_tests_of_say(D_DESC_OF(dj_db_value),
                         &value,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a NULL",
                    text,
                    D_TESTS_OF_A "NULL value");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_db_rows
  A query's field and rows.
  Tests the following:
  - a field's name is its line; its type and the vendor's name for it its
    sentence; an empty vendor name is none
  - the rows' counts are their line, or that they are empty; their facts
    nest their columns, a level each, with a field's facts, left out where
    the sink allows one level, which is no stop
*/
static
void
d_tests_desc_of_db_rows(
    struct dj_test_suite* _suite
)
{
    struct dj_db_field      fields[2] =
    {
        { "id", D_DB_TYPE_BIG_INTEGER, "int8" },
        { "name", D_DB_TYPE_NONE, "" }
    };
    struct dj_db_rows       rows      = { 2u, 3u, fields, NULL };
    struct dj_db_rows       empty     = { 0u, 0u, NULL, NULL };
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a field and the rows");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_field),
                                     &fields[1],
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "data_type",
                                    "none"))       &&
                   (d_tests_of_text(&keep,
                                    "type_name",
                                    NULL)) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_db_rows),
                                     &rows,
                                     &keep) == 0)       &&
                   (d_tests_of_is(&keep,
                                  "column_count",
                                  0u,
                                  2u))                  &&
                   (d_tests_of_is(&keep,
                                  "row_count",
                                  0u,
                                  3u))                  &&
                   (d_internal_tests_db_text_at(&keep,
                                                "name",
                                                2u,
                                                "id"))  &&
                   (d_internal_tests_db_text_at(&keep,
                                                "type_name",
                                                2u,
                                                "int8")) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts_within(D_DESC_OF(dj_db_rows),
                                            &rows,
                                            1u,
                                            &keep) == 0) &&
                   (keep.enters == 1u) ));

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_db_field),
                         &fields[0],
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a field",
                    text,
                    D_TESTS_OF_A "field named id. Its type is big integer. "
                    "The vendor calls its type int8.");
    (void)d_tests_of_say(D_DESC_OF(dj_db_rows),
                         &rows,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "rows",
                    text,
                    D_TESTS_OF_A "query result with 3 rows and 2 columns");
    #if D_TESTS_OF_JSON
    {
        // two columns of one name, as a join returns them: both are there
        char json[512] = { 0 };

        fields[1].name = fields[0].name;
        (void)d_tests_of_json(D_DESC_OF(dj_db_rows),
                              &rows,
                              json,
                              sizeof(json));
        D_TEST_CHECK_MSG(_suite,
                         "two columns of one name, in JSON",
                         ( (strstr(json,
                                   "\"columns\":[{") != NULL)  &&
                           (strstr(json,
                                   "},{") != NULL)             &&
                           (strstr(strstr(json,
                                          "},{"),
                                   "\"name\":\"id\"") != NULL) ),
                         json);
    }
    #endif  // D_TESTS_OF_JSON
    rows.row_count = 0u;
    (void)d_tests_of_say(D_DESC_OF(dj_db_rows),
                         &rows,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "no rows",
                    text,
                    D_TESTS_OF_AN "empty query result with 2 columns");
    (void)d_tests_of_say(D_DESC_OF(dj_db_rows),
                         &empty,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "nothing",
                    text,
                    D_TESTS_OF_AN "empty query result");
#else
    (void)text;
    (void)empty;
#endif

    return;
}

#endif  // D_DB_DESC_ROWS_BUILT

/*
d_tests_desc_of_db_declare
  db's types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_db_declare(
    struct dj_test_suite* _suite
)
{
    // the rows' types are chosen here, not inside D_TEST_CHECK's arguments:
    // a directive among a macro's arguments is undefined in C, and MSVC
    // refuses it
    bool declared =
        ( (d_desc_declare(D_DESC_OF(dj_db_column)) == 0)       &&
          (d_desc_declare(D_DESC_OF(dj_db_column_info)) == 0)  &&
          (d_desc_declare(D_DESC_OF(dj_db_column_list)) == 0)  &&
          (d_desc_declare(D_DESC_OF(dj_db_name_list)) == 0)    &&
          (d_desc_declare(D_DESC_OF(dj_db_pending)) == 0) );
#if D_DB_DESC_ROWS_BUILT
    declared = ( (declared)                                     &&
                 (d_desc_declare(D_DESC_OF(dj_db_value)) == 0)  &&
                 (d_desc_declare(D_DESC_OF(dj_db_field)) == 0)  &&
                 (d_desc_declare(D_DESC_OF(dj_db_rows)) == 0) );
#endif

    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 declared);

    return;
}

#endif  // D_INTERNAL_DESC_OF_DB

/*
d_tests_desc_of_db
  The suite's section for desc/of/db_desc.h, in the module d_tests_desc
opened.
*/
void
d_tests_desc_of_db(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_db");

    d_tests_desc_of_db_layout(_suite);
#if D_INTERNAL_DESC_OF_DB
    d_tests_desc_of_db_column(_suite);
    d_tests_desc_of_db_type_words(_suite);
    d_tests_desc_of_db_column_info(_suite);
    d_tests_desc_of_db_lists(_suite);
    d_tests_desc_of_db_pending(_suite);
#if D_DB_DESC_ROWS_BUILT
    d_tests_desc_of_db_value(_suite);
    d_tests_desc_of_db_rows(_suite);
#endif
    d_tests_desc_of_db_declare(_suite);
#endif

    return;
}
