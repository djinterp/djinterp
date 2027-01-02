/*******************************************************************************
* djinterp [db]                                       neo4j_wire_tests_catalog.c
*
* What a database holds, over a scripted server: the text of every statement
* neo4j_database.h, neo4j_schema.h, neo4j_settings.h and neo4j_maintenance.h
* send, and what they make of each answer. Creating and dropping a database, and
* a server's settings, are here alone, since Neo4j Community has neither.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_catalog.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <string.h>  // strcmp, strstr
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_C


//==============================================================================
// WHAT IS SENT
//==============================================================================

// D_TESTS_NEO4J_FORBIDDEN
//   constant: the code of what a test's server refuses.
#define D_TESTS_NEO4J_FORBIDDEN D_NEO4J_ERROR_SECURITY_FORBIDDEN

// D_TESTS_NEO4J_CLIENT_FAILURE
//   constant: what a server says of a statement it refuses.
#define D_TESTS_NEO4J_CLIENT_FAILURE                                           \
    "FAILURE {code: 'Neo.ClientError.Security.Forbidden', message: 'no'}\n"    \
    "IGNORED\nSUCCESS {}"

/**
 * @brief Whether the layer sent a statement, and asked for its records.
 *
 * @param[in,out] _server  the server.
 * @param[in]     _run     the statement and its parameters, as RUN has them.
 * @return whether it did; what it sent instead is noted.
 */
static
bool
d_internal_tests_neo4j_sent(
    struct dj_tests_neo4j_server* _server,
    const char*                   _run
)
{
    struct dj_tests_neo4j_bytes text = { NULL, 0u, 0u };

    (void)d_tests_neo4j_add(&text,
                            "RUN ",
                            1u);
    (void)d_tests_neo4j_add(&text,
                            _run,
                            1u);

    const bool sent =
        d_tests_neo4j_hears(_server,
                            d_tests_neo4j_add(&text,
                                              " {}\nPULL {n: 1000}",
                                              1u));

    d_tests_neo4j_bytes_free(&text);

    return sent;
}

/**
 * @brief Has the server answer a statement with one record of one value.
 *
 * @param[in,out] _server  the server.
 * @param[in]     _value   the value.
 */
static
void
d_internal_tests_neo4j_say_one(
    struct dj_tests_neo4j_server* _server,
    const char*                   _value
)
{
    struct dj_tests_neo4j_bytes text = { NULL, 0u, 0u };

    (void)d_tests_neo4j_add(&text,
                            "SUCCESS {fields: ['a']}\nRECORD [",
                            1u);
    (void)d_tests_neo4j_add(&text,
                            _value,
                            1u);
    d_tests_neo4j_say(_server,
                      d_tests_neo4j_add(&text,
                                        "]\nSUCCESS {}",
                                        1u));
    d_tests_neo4j_bytes_free(&text);

    return;
}


//==============================================================================
// WHAT THERE IS
//==============================================================================

// dj_internal_tests_neo4j_has
//   struct: a question whether there is something of a name.
struct dj_internal_tests_neo4j_has
{
    bool        (*plain)(struct dj_neo4j*, const char*);
    int         (*full)(struct dj_neo4j*, const char*, bool*);
    const char* sent;  // the statement for the name "It's"
};

/*
d_tests_neo4j_catalog_has
  whether there is a database, a label, a type, a constraint, an index
  Tests the following:
  - each question's statement, the name a parameter
  - a count above 0 is yes, 0 is no; a failure is no, and the server's code
*/
bool
d_tests_neo4j_catalog_has(void)
{
    static const struct dj_internal_tests_neo4j_has rows[] =
    {
        { d_neo4j_has_database, d_neo4j_has_database_s,
          "'SHOW DATABASES YIELD name, aliases WHERE name = toLower($name) "
          "OR toLower($name) IN aliases RETURN count(*)' {name: 'It\\'s'}" },
        { d_neo4j_has_label, d_neo4j_has_label_s,
          "'CALL db.labels() YIELD label WHERE label = $name "
          "RETURN count(*)' {name: 'It\\'s'}" },
        { d_neo4j_has_relationship_type, d_neo4j_has_relationship_type_s,
          "'CALL db.relationshipTypes() YIELD relationshipType "
          "WHERE relationshipType = $name RETURN count(*)' {name: 'It\\'s'}" },
        { d_neo4j_has_constraint, d_neo4j_has_constraint_s,
          "'SHOW CONSTRAINTS YIELD name WHERE name = $name "
          "RETURN count(*)' {name: 'It\\'s'}" },
        { d_neo4j_has_index, d_neo4j_has_index_s,
          "'SHOW INDEXES YIELD name WHERE name = $name "
          "RETURN count(*)' {name: 'It\\'s'}" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        bool exists = false;

        d_internal_tests_neo4j_say_one(&server,
                                       "3");
        D_TEST_EXPECT(rows[i].full(db,
                                   "It's",
                                   &exists) == 0);
        D_TEST_EXPECT(exists);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  rows[i].sent));
        d_internal_tests_neo4j_say_one(&server,
                                       "0");
        D_TEST_EXPECT(rows[i].full(db,
                                   "It's",
                                   &exists) == 0);
        D_TEST_EXPECT(!exists);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  rows[i].sent));
        d_internal_tests_neo4j_say_one(&server,
                                       "1");
        D_TEST_EXPECT(rows[i].plain(db,
                                    "It's"));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  rows[i].sent));
        d_internal_tests_neo4j_say_one(&server,
                                       "0");
        D_TEST_EXPECT(!rows[i].plain(db,
                                     "It's"));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  rows[i].sent));

        // a failure
        exists = true;
        d_tests_neo4j_say(&server,
                          D_TESTS_NEO4J_CLIENT_FAILURE);
        D_TEST_EXPECT(rows[i].full(db,
                                   "It's",
                                   &exists) == D_TESTS_NEO4J_FORBIDDEN);
        D_TEST_EXPECT(!exists);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  rows[i].sent));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RESET"));

        // what is missing
        exists = true;
        D_TEST_EXPECT(rows[i].full(db,
                                   NULL,
                                   &exists) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(!exists);
        D_TEST_EXPECT(rows[i].full(db,
                                   "a",
                                   NULL) == D_DB_INVALID_ARGUMENT);
        exists = true;
        D_TEST_EXPECT(rows[i].full(NULL,
                                   "a",
                                   &exists) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(!exists);
        D_TEST_EXPECT(!rows[i].plain(NULL,
                                     "a"));
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_has_property
  whether a label's nodes, or a type's relationships, have a property
  Tests the following:
  - the statement, both names quoted; yes, no, a failure, what is missing
*/
bool
d_tests_neo4j_catalog_has_property(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db     = d_tests_neo4j_open(&server,
                                                             508u,
                                                             NULL,
                                                             0u);
    bool                         exists = false;

    D_TEST_REQUIRE(db != NULL);
    d_internal_tests_neo4j_say_one(&server,
                                   "1");
    D_TEST_EXPECT( (d_neo4j_has_property_s(db,
                                           "Per`son",
                                           "born",
                                           0u,
                                           &exists) == 0) &&
                   (exists) );
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'MATCH (n:`Per``son`) WHERE n.`born` IS NOT NULL WITH n LIMIT 1 "
        "RETURN count(n)' {}"));
    d_internal_tests_neo4j_say_one(&server,
                                   "1");
    D_TEST_EXPECT(d_neo4j_has_property(db,
                                       "KNOWS",
                                       "since",
                                       D_NEO4J_RELATIONSHIPS));
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
                      &server,
                      "'MATCH ()-[n:`KNOWS`]->() WHERE n.`since` IS NOT NULL "
                      "WITH n LIMIT 1 RETURN count(n)' {}"));
    d_internal_tests_neo4j_say_one(&server,
                                   "0");
    D_TEST_EXPECT(!d_neo4j_has_property(db,
                                        "a",
                                        "b",
                                        0u));
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_CLIENT_FAILURE);
    exists = true;
    D_TEST_EXPECT(d_neo4j_has_property_s(db,
                                         "a",
                                         "b",
                                         0u,
                                         &exists) == D_TESTS_NEO4J_FORBIDDEN);
    D_TEST_EXPECT(!exists);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));
    exists = true;
    D_TEST_EXPECT( (d_neo4j_has_property_s(db,
                                           NULL,
                                           "b",
                                           0u,
                                           &exists) == D_DB_INVALID_ARGUMENT) &&
                   (!exists) );
    D_TEST_EXPECT(d_neo4j_has_property_s(db,
                                         "a",
                                         NULL,
                                         0u,
                                         &exists) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_has_property_s(db,
                                         "a",
                                         "b",
                                         0u,
                                         NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_has_property_s(NULL,
                                         "a",
                                         "b",
                                         0u,
                                         &exists) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(!d_neo4j_has_property(NULL,
                                        "a",
                                        "b",
                                        0u));

    return d_tests_neo4j_done(db,
                              &server);
}


//==============================================================================
// LISTS
//==============================================================================

// dj_internal_tests_neo4j_list
//   enum: every call that lists names.
enum dj_internal_tests_neo4j_list
{
    D_INTERNAL_TESTS_NEO4J_DATABASES = 0,
    D_INTERNAL_TESTS_NEO4J_LABELS,
    D_INTERNAL_TESTS_NEO4J_TYPES,
    D_INTERNAL_TESTS_NEO4J_PROPERTIES,
    D_INTERNAL_TESTS_NEO4J_CONSTRAINTS,
    D_INTERNAL_TESTS_NEO4J_INDEXES
};

/**
 * @brief Calls one of them.
 *
 * @param[in]     _which  which.
 * @param[in,out] _db     the handle.
 * @param[in]     _label  for those that take one.
 * @param[in]     _flags  the same.
 * @param[out]    _names  receives the names.
 * @return what it returned.
 */
static
int
d_internal_tests_neo4j_call_list(
    enum dj_internal_tests_neo4j_list _which,
    struct dj_neo4j*                  _db,
    const char*                       _label,
    unsigned                          _flags,
    struct dj_db_name_list*           _names
)
{
    switch (_which)
    {
        case D_INTERNAL_TESTS_NEO4J_DATABASES:
            return d_neo4j_list_databases(_db,
                                          _names);

        case D_INTERNAL_TESTS_NEO4J_LABELS:
            return d_neo4j_list_labels(_db,
                                       _names);

        case D_INTERNAL_TESTS_NEO4J_TYPES:
            return d_neo4j_list_relationship_types(_db,
                                                   _names);

        case D_INTERNAL_TESTS_NEO4J_PROPERTIES:
            return d_neo4j_list_properties(_db,
                                           _label,
                                           _flags,
                                           _names);

        case D_INTERNAL_TESTS_NEO4J_CONSTRAINTS:
            return d_neo4j_list_constraints(_db,
                                            _label,
                                            _flags,
                                            _names);

        case D_INTERNAL_TESTS_NEO4J_INDEXES:
        default:
            return d_neo4j_list_indexes(_db,
                                        _label,
                                        _flags,
                                        _names);
    }
}

// dj_internal_tests_neo4j_list_row
//   struct: one call of one of them, and what it sends.
struct dj_internal_tests_neo4j_list_row
{
    enum dj_internal_tests_neo4j_list which;
    const char*                       label;
    unsigned                          flags;
    const char*                       sent;
};

/*
d_tests_neo4j_catalog_lists
  every list of names
  Tests the following:
  - what each sends, for all, for a label, for a type
  - its names in the server's order, a null passed over; none is an empty list
  - a failure in the middle gives no list; what is missing
*/
bool
d_tests_neo4j_catalog_lists(void)
{
    static const struct dj_internal_tests_neo4j_list_row rows[] =
    {
        { D_INTERNAL_TESTS_NEO4J_DATABASES, NULL, 0u,
          "'SHOW DATABASES YIELD name RETURN DISTINCT name "
          "ORDER BY name' {}" },
        { D_INTERNAL_TESTS_NEO4J_LABELS, NULL, 0u,
          "'CALL db.labels() YIELD label RETURN label ORDER BY label' {}" },
        { D_INTERNAL_TESTS_NEO4J_TYPES, NULL, 0u,
          "'CALL db.relationshipTypes() YIELD relationshipType "
          "RETURN relationshipType ORDER BY relationshipType' {}" },
        { D_INTERNAL_TESTS_NEO4J_PROPERTIES, NULL, 0u,
          "'CALL db.propertyKeys() YIELD propertyKey "
          "RETURN propertyKey ORDER BY propertyKey' {}" },
        { D_INTERNAL_TESTS_NEO4J_PROPERTIES, "A b", 0u,
          "'MATCH (n:`A b`) UNWIND keys(n) AS key "
          "RETURN DISTINCT key ORDER BY key' {}" },
        { D_INTERNAL_TESTS_NEO4J_PROPERTIES, "KNOWS", D_NEO4J_RELATIONSHIPS,
          "'MATCH ()-[n:`KNOWS`]->() UNWIND keys(n) AS key "
          "RETURN DISTINCT key ORDER BY key' {}" },
        { D_INTERNAL_TESTS_NEO4J_CONSTRAINTS, NULL, D_NEO4J_RELATIONSHIPS,
          "'SHOW CONSTRAINTS YIELD name RETURN name ORDER BY name' {}" },
        { D_INTERNAL_TESTS_NEO4J_CONSTRAINTS, "A", 0u,
          "'SHOW CONSTRAINTS YIELD name, entityType, labelsOrTypes "
          "WHERE entityType = $entity AND $label IN labelsOrTypes "
          "RETURN name ORDER BY name' {entity: 'NODE', label: 'A'}" },
        { D_INTERNAL_TESTS_NEO4J_INDEXES, NULL, 0u,
          "'SHOW INDEXES YIELD name RETURN name ORDER BY name' {}" },
        { D_INTERNAL_TESTS_NEO4J_INDEXES, "R", D_NEO4J_RELATIONSHIPS,
          "'SHOW INDEXES YIELD name, entityType, labelsOrTypes "
          "WHERE entityType = $entity AND $label IN labelsOrTypes "
          "RETURN name ORDER BY name' {entity: 'RELATIONSHIP', "
          "label: 'R'}" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db    = d_tests_neo4j_open(&server,
                                                            508u,
                                                            NULL,
                                                            0u);
    struct dj_db_name_list       names = { 0u, NULL };

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        const struct dj_internal_tests_neo4j_list_row* const row = &rows[i];

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['name']}\nRECORD ['b']\n"
                          "RECORD [null]\nRECORD ['a c']\nSUCCESS {}");
        D_TEST_REQUIRE(d_internal_tests_neo4j_call_list(row->which,
                                                        db,
                                                        row->label,
                                                        row->flags,
                                                        &names) == 0);
        D_TEST_EXPECT( (names.count == 2u)   &&
                       (strcmp(names.names[0],
                               "b") == 0)    &&
                       (strcmp(names.names[1],
                               "a c") == 0)  &&
                       (names.names[2] == NULL) );
        d_db_name_list_free(&names);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  row->sent));

        // none
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['name']}\nSUCCESS {}");
        D_TEST_REQUIRE(d_internal_tests_neo4j_call_list(row->which,
                                                        db,
                                                        row->label,
                                                        row->flags,
                                                        &names) == 0);
        D_TEST_EXPECT( (names.count == 0u) &&
                       (names.names != NULL) );
        d_db_name_list_free(&names);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  row->sent));

        // a failure past the first
        names.count = 7u;
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['name']}\nRECORD ['b']\n"
                          "FAILURE {code: 'Neo.ClientError.Security."
                          "Forbidden', message: 'no'}\nSUCCESS {}");
        D_TEST_EXPECT(d_internal_tests_neo4j_call_list(
                          row->which,
                          db,
                          row->label,
                          row->flags,
                          &names) == D_TESTS_NEO4J_FORBIDDEN);
        D_TEST_EXPECT(names.count == 7u);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  row->sent));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RESET"));

        // what is missing
        D_TEST_EXPECT(
            d_internal_tests_neo4j_call_list(row->which,
                                             db,
                                             row->label,
                                             row->flags,
                                             NULL) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(
            d_internal_tests_neo4j_call_list(row->which,
                                             NULL,
                                             row->label,
                                             row->flags,
                                             &names) == D_DB_INVALID_ARGUMENT);
        names.count = 0u;
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_describes
  constraints and indexes, described
  Tests the following:
  - what each sends, for all and for one; its columns and its rows
  - what is missing
*/
bool
d_tests_neo4j_catalog_describes(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db   = d_tests_neo4j_open(&server,
                                                           508u,
                                                           NULL,
                                                           0u);
    struct dj_db_rows            rows = { 0u, 0u, NULL, NULL };

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['name', 'labelsOrTypes']}\n"
                      "RECORD ['c', ['A', 'B']]\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_describe_constraints(db,
                                                NULL,
                                                0u,
                                                &rows) == 0);
    D_TEST_EXPECT( (rows.row_count == 1u)          &&
                   (rows.column_count == 2u)       &&
                   (strcmp(rows.columns[1].name,
                           "labelsOrTypes") == 0)  &&
                   (strcmp(rows.values[1].as.text,
                           "[\"A\",\"B\"]") == 0) );
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'SHOW CONSTRAINTS YIELD name, type, entityType, labelsOrTypes, "
        "properties, ownedIndex, createStatement RETURN name, type, "
        "entityType, labelsOrTypes, properties, ownedIndex, "
        "createStatement ORDER BY name' {}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['name']}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_describe_constraints(db,
                                                "R",
                                                D_NEO4J_RELATIONSHIPS,
                                                &rows) == 0);
    D_TEST_EXPECT(rows.row_count == 0u);
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'SHOW CONSTRAINTS YIELD name, type, entityType, labelsOrTypes, "
        "properties, ownedIndex, createStatement WHERE entityType = "
        "$entity AND $label IN labelsOrTypes RETURN name, type, "
        "entityType, labelsOrTypes, properties, ownedIndex, "
        "createStatement ORDER BY name' {entity: 'RELATIONSHIP', "
        "label: 'R'}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['name']}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_describe_indexes(db,
                                            NULL,
                                            0u,
                                            &rows) == 0);
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'SHOW INDEXES YIELD name, type, entityType, labelsOrTypes, "
        "properties, state, populationPercent, owningConstraint, "
        "createStatement RETURN name, type, entityType, labelsOrTypes, "
        "properties, state, populationPercent, owningConstraint, "
        "createStatement ORDER BY name' {}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['name']}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_describe_indexes(db,
                                            "A",
                                            0u,
                                            &rows) == 0);
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'SHOW INDEXES YIELD name, type, entityType, labelsOrTypes, "
        "properties, state, populationPercent, owningConstraint, "
        "createStatement WHERE entityType = $entity AND $label IN "
        "labelsOrTypes RETURN name, type, entityType, labelsOrTypes, "
        "properties, state, populationPercent, owningConstraint, "
        "createStatement ORDER BY name' {entity: 'NODE', label: 'A'}"));
    D_TEST_EXPECT(d_neo4j_describe_constraints(db,
                                               NULL,
                                               0u,
                                               NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_describe_indexes(NULL,
                                           NULL,
                                           0u,
                                           &rows) == D_DB_INVALID_ARGUMENT);

    return d_tests_neo4j_done(db,
                              &server);
}


//==============================================================================
// COUNTS
//==============================================================================

/*
d_tests_neo4j_catalog_counts
  nodes and relationships, counted
  Tests the following:
  - what is sent for a label, a type, and all; the count
  - a failure; what is missing
*/
bool
d_tests_neo4j_catalog_counts(void)
{
    static const char* const sent[4] =
    {
        "'MATCH (n) RETURN count(n)' {}",
        "'MATCH (n:`A`) RETURN count(n)' {}",
        "'MATCH ()-[r]->() RETURN count(r)' {}",
        "'MATCH ()-[r:`A`]->() RETURN count(r)' {}"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db    = d_tests_neo4j_open(&server,
                                                            508u,
                                                            NULL,
                                                            0u);
    int64_t                      count = 0;

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < 4u; ++i)
    {
        const char* const name = ((i % 2u) == 0u) ? NULL
                                                  : "A";

        d_internal_tests_neo4j_say_one(&server,
                                       "5000000000");
        D_TEST_EXPECT(((i < 2u) ? d_neo4j_count_nodes(db,
                                                      name,
                                                      &count)
                                : d_neo4j_count_relationships(db,
                                                              name,
                                                              &count)) == 0);
        D_TEST_EXPECT(count == INT64_C(5000000000));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));
        d_tests_neo4j_say(&server,
                          D_TESTS_NEO4J_CLIENT_FAILURE);
        D_TEST_EXPECT(((i < 2u) ? d_neo4j_count_nodes(db,
                                                      name,
                                                      &count)
                                : d_neo4j_count_relationships(
                                      db,
                                      name,
                                      &count)) == D_TESTS_NEO4J_FORBIDDEN);
        D_TEST_EXPECT(count == INT64_C(5000000000));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RESET"));
        count = 0;
    }

    D_TEST_EXPECT(d_neo4j_count_nodes(db,
                                      "A",
                                      NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_count_nodes(NULL,
                                      "A",
                                      &count) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_count_relationships(db,
                                              "A",
                                              NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_count_relationships(NULL,
                                              "A",
                                              &count) == D_DB_INVALID_ARGUMENT);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_deletes
  nodes and relationships, deleted
  Tests the following:
  - a lot at a time until one is not full, and the total; a failure in the
    second leaves the first counted
  - all at once in a transaction
  - what is missing
*/
bool
d_tests_neo4j_catalog_deletes(void)
{
    static const char* const lots[2] =
    {
        "'MATCH (n:`A`) WITH n LIMIT 10000 DETACH DELETE n "
        "RETURN count(*)' {}",
        "'MATCH ()-[r:`A`]->() WITH r LIMIT 10000 DELETE r "
        "RETURN count(*)' {}"
    };
    int                          (*const calls[2])(struct dj_neo4j*,
                                                   const char*,
                                                   int64_t*) =
    {
        d_neo4j_delete_nodes,
        d_neo4j_delete_relationships
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db      = d_tests_neo4j_open(&server,
                                                              508u,
                                                              NULL,
                                                              0u);
    int64_t                      deleted = -1;

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < 2u; ++i)
    {
        d_internal_tests_neo4j_say_one(&server,
                                       "10000");
        d_internal_tests_neo4j_say_one(&server,
                                       "10000");
        d_internal_tests_neo4j_say_one(&server,
                                       "3");
        D_TEST_EXPECT(calls[i](db, "A", &deleted) == 0);
        D_TEST_EXPECT(deleted == 20003);

        for (int j = 0; j < 3; ++j)
        {
            D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                      lots[i]));
        }

        // nobody wants to know how many
        d_internal_tests_neo4j_say_one(&server,
                                       "0");
        D_TEST_EXPECT(calls[i](db, "A", NULL) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  lots[i]));

        // the second fails
        d_internal_tests_neo4j_say_one(&server,
                                       "10000");
        d_tests_neo4j_say(&server,
                          D_TESTS_NEO4J_CLIENT_FAILURE);
        D_TEST_EXPECT(calls[i](db, "A", &deleted) == D_TESTS_NEO4J_FORBIDDEN);
        D_TEST_EXPECT(deleted == 10000);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  lots[i]));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  lots[i]));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RESET"));

        // together, in a transaction
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
        D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
        d_internal_tests_neo4j_say_one(&server,
                                       "10000");
        D_TEST_EXPECT(calls[i](db, "A", &deleted) == 0);
        D_TEST_EXPECT(deleted == 10000);
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
        D_TEST_EXPECT(d_neo4j_commit(db) == 0);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "BEGIN {}"));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(
                          &server,
                          (i == 0u) ? "'MATCH (n:`A`) DETACH DELETE n "
                                      "RETURN count(*)' {}"
                                    : "'MATCH ()-[r:`A`]->() DELETE r "
                                      "RETURN count(*)' {}"));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "COMMIT"));

        // what is missing
        D_TEST_EXPECT(calls[i](db, NULL, &deleted) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(deleted == 0);
        D_TEST_EXPECT(calls[i](NULL, "A", &deleted) == D_DB_INVALID_ARGUMENT);
    }

    return d_tests_neo4j_done(db,
                              &server);
}


//==============================================================================
// CREATING AND DROPPING
//==============================================================================

/*
d_tests_neo4j_catalog_databases
  databases created, dropped, and the one in use
  Tests the following:
  - the commands, the name quoted, with and without the flags
  - neither is sent in a transaction, which stays open; what is missing
  - the current one is the server's answer, not the handle's
*/
bool
d_tests_neo4j_catalog_databases(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db   = d_tests_neo4j_open(&server,
                                                           508u,
                                                           NULL,
                                                           0u);
    char*                        name = NULL;

    D_TEST_REQUIRE(db != NULL);

    for (int i = 0; i < 4; ++i)
    {
        static const char* const sent[4] =
        {
            "'CREATE DATABASE `my-db` WAIT' {}",
            "'CREATE DATABASE `my-db` IF NOT EXISTS WAIT' {}",
            "'DROP DATABASE `my-db` WAIT' {}",
            "'DROP DATABASE `my-db` IF EXISTS WAIT' {}"
        };

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['address', 'state', 'message', "
                          "'success']}\nRECORD ['a:7687', 'CaughtUp', "
                          "'caught up', true]\nSUCCESS {}");
        D_TEST_EXPECT(((i < 2) ? d_neo4j_create_database(
                                     db,
                                     "my-db",
                                     (i == 0) ? 0u : D_DB_IF_NOT_EXISTS)
                               : d_neo4j_drop_database(
                                     db,
                                     "my-db",
                                     (i == 2) ? 0u : D_DB_IF_EXISTS)) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));
    }

    // the server's own refusal is its code
    d_tests_neo4j_say(&server,
                      "FAILURE {code: 'Neo.ClientError.Database."
                      "ExistingDatabaseFound', message: 'there'}\n"
                      "IGNORED\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_create_database(
                      db,
                      "movies",
                      0u) == D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND);
    D_TEST_EXPECT(
        d_internal_tests_neo4j_sent(&server,
                                    "'CREATE DATABASE `movies` WAIT' {}"));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));

    // a transaction is none of this
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_create_database(db,
                                          "movies",
                                          0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "transaction") != NULL);
    D_TEST_EXPECT(d_neo4j_drop_database(db,
                                        "movies",
                                        0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (d_neo4j_in_transaction(db)) &&
                   (!d_neo4j_in_failed_transaction(db)) );
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT"));
    D_TEST_EXPECT(d_neo4j_create_database(db,
                                          NULL,
                                          0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_drop_database(db,
                                        NULL,
                                        0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_database(NULL,
                                          "movies",
                                          0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_drop_database(NULL,
                                        "movies",
                                        0u) == D_DB_INVALID_ARGUMENT);

    // the one in use
    D_TEST_EXPECT(d_neo4j_use(db,
                              "FILMS") == 0);
    d_internal_tests_neo4j_say_one(&server,
                                   "'movies'");
    D_TEST_REQUIRE(d_neo4j_current_database(db,
                                            &name) == 0);
    D_TEST_EXPECT(strcmp(name,
                         "movies") == 0);
    d_db_free(name);
    D_TEST_EXPECT(
        d_tests_neo4j_hears(&server,
                            "RUN 'CALL db.info() YIELD name RETURN name' {} "
                            "{db: 'FILMS'}\nPULL {n: 1000}"));
    D_TEST_EXPECT(d_neo4j_current_database(db,
                                           NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_current_database(NULL,
                                           &name) == D_DB_INVALID_ARGUMENT);

    return d_tests_neo4j_done(db,
                              &server);
}

// dj_internal_tests_neo4j_create
//   struct: a constraint or an index to create, and what is sent for it.
struct dj_internal_tests_neo4j_create
{
    const char* name;
    const char* label;
    const char* of;       // the requirement, or the properties
    const char* options;  // an index's
    unsigned    flags;
    const char* sent;
};

/*
d_tests_neo4j_catalog_creates
  constraints and indexes created
  Tests the following:
  - the command for each: named or not, on a label or a type, of each kind,
    with options, idempotent
  - two kinds of index at once, and what is missing, are refused unsent
*/
bool
d_tests_neo4j_catalog_creates(void)
{
    static const struct dj_internal_tests_neo4j_create constraints[] =
    {
        { "c", "A", "n.x IS UNIQUE", NULL, 0u,
          "'CREATE CONSTRAINT `c` FOR (n:`A`) REQUIRE n.x IS UNIQUE' {}" },
        { "c", "A", "n.x IS UNIQUE", NULL, D_DB_IF_NOT_EXISTS,
          "'CREATE CONSTRAINT `c` IF NOT EXISTS FOR (n:`A`) "
          "REQUIRE n.x IS UNIQUE' {}" },
        { NULL, "A", "n.x IS UNIQUE", NULL, D_DB_IF_NOT_EXISTS,
          "'CREATE CONSTRAINT IF NOT EXISTS FOR (n:`A`) "
          "REQUIRE n.x IS UNIQUE' {}" },
        { "c", "R", "r.x IS UNIQUE", NULL, D_NEO4J_RELATIONSHIPS,
          "'CREATE CONSTRAINT `c` FOR ()-[r:`R`]-() "
          "REQUIRE r.x IS UNIQUE' {}" },
        { NULL, "R", "r.x IS UNIQUE", NULL, D_NEO4J_RELATIONSHIPS,
          "'CREATE CONSTRAINT FOR ()-[r:`R`]-() "
          "REQUIRE r.x IS UNIQUE' {}" }
    };
    static const struct dj_internal_tests_neo4j_create indexes[] =
    {
        { "i", "A", "n.x, n.y", NULL, 0u,
          "'CREATE INDEX `i` FOR (n:`A`) ON (n.x, n.y)' {}" },
        { "i", "A", "n.x", NULL, D_DB_IF_NOT_EXISTS | D_NEO4J_INDEX_TEXT,
          "'CREATE TEXT INDEX `i` IF NOT EXISTS FOR (n:`A`) ON (n.x)' {}" },
        { NULL, "A", "n.x", NULL, D_NEO4J_INDEX_POINT,
          "'CREATE POINT INDEX FOR (n:`A`) ON (n.x)' {}" },
        { "i", "A", "n.x, n.y", "{a: 1}", D_NEO4J_INDEX_FULLTEXT,
          "'CREATE FULLTEXT INDEX `i` FOR (n:`A`) ON EACH [n.x, n.y] "
          "OPTIONS {a: 1}' {}" },
        { "i", "A", "n.x", "{b: 2}", D_NEO4J_INDEX_VECTOR,
          "'CREATE VECTOR INDEX `i` FOR (n:`A`) ON (n.x) "
          "OPTIONS {b: 2}' {}" },
        { "i", "R", "r.x", NULL, D_NEO4J_RELATIONSHIPS,
          "'CREATE INDEX `i` FOR ()-[r:`R`]-() ON (r.x)' {}" },
        { NULL, "R", "r.x", NULL,
          D_NEO4J_RELATIONSHIPS | D_NEO4J_INDEX_FULLTEXT,
          "'CREATE FULLTEXT INDEX FOR ()-[r:`R`]-() ON EACH [r.x]' {}" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(constraints) / sizeof(constraints[0])); ++i)
    {
        const struct dj_internal_tests_neo4j_create* const row =
            &constraints[i];

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                                row->name,
                                                row->label,
                                                row->of,
                                                row->flags) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  row->sent));
    }

    for (size_t i = 0u; i < (sizeof(indexes) / sizeof(indexes[0])); ++i)
    {
        const struct dj_internal_tests_neo4j_create* const row = &indexes[i];

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_create_index(db,
                                           row->name,
                                           row->label,
                                           row->of,
                                           row->options,
                                           row->flags) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  row->sent));
    }

    D_TEST_EXPECT(d_neo4j_create_index(
        db,
        "i",
        "A",
        "n.x",
        NULL,
        D_NEO4J_INDEX_TEXT | D_NEO4J_INDEX_POINT) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       "i",
                                       NULL,
                                       "n.x",
                                       NULL,
                                       0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       "i",
                                       "A",
                                       NULL,
                                       NULL,
                                       0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_index(NULL,
                                       "i",
                                       "A",
                                       "n.x",
                                       NULL,
                                       0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                            "c",
                                            NULL,
                                            "n.x IS UNIQUE",
                                            0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                            "c",
                                            "A",
                                            NULL,
                                            0u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_create_constraint(NULL,
                                            "c",
                                            "A",
                                            "n.x IS UNIQUE",
                                            0u) == D_DB_INVALID_ARGUMENT);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_drops
  constraints and indexes dropped
  Tests the following:
  - the command lets the thing be gone; what the server counted says whether it
    was there
  - one that was not is the layer's to say, or a success with the flag, and a
    transaction stays open
  - the server's failure is the result; what is missing
*/
bool
d_tests_neo4j_catalog_drops(void)
{
    static const char* const sent[2] =
    {
        "'DROP CONSTRAINT `x` IF EXISTS' {}",
        "'DROP INDEX `x` IF EXISTS' {}"
    };
    static const char* const counted[2] =
    {
        "SUCCESS {fields: []}\nSUCCESS {stats: {'constraints-removed': 1}}",
        "SUCCESS {fields: []}\nSUCCESS {stats: {'indexes-removed': 1}}"
    };
    const int                    missing[2] =
    {
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND,
        D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND
    };
    int                          (*const drops[2])(struct dj_neo4j*,
                                                   const char*,
                                                   unsigned) =
    {
        d_neo4j_drop_constraint,
        d_neo4j_drop_index
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < 2u; ++i)
    {
        d_tests_neo4j_say(&server,
                          counted[i]);
        D_TEST_EXPECT(drops[i](db, "x", 0u) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));

        // not there, inside a transaction
        d_tests_neo4j_say(&server,
                          "SUCCESS {}\nSUCCESS {fields: [], qid: 0}\n"
                          "SUCCESS {}\nSUCCESS {}");
        D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
        D_TEST_EXPECT(drops[i](db, "x", 0u) == missing[i]);
        D_TEST_EXPECT(d_neo4j_error_code(db) == missing[i]);
        D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                             "\"x\"") != NULL);
        D_TEST_EXPECT( (d_neo4j_in_transaction(db)) &&
                       (!d_neo4j_in_failed_transaction(db)) );
        D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "BEGIN {}"));
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "ROLLBACK"));
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(drops[i](db, "x", D_DB_IF_EXISTS) == 0);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));

        // refused
        d_tests_neo4j_say(&server,
                          D_TESTS_NEO4J_CLIENT_FAILURE);
        D_TEST_EXPECT(drops[i](db, "x", 0u) == D_TESTS_NEO4J_FORBIDDEN);
        D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                  sent[i]));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RESET"));
        D_TEST_EXPECT(drops[i](db, NULL, 0u) == D_DB_INVALID_ARGUMENT);
        D_TEST_EXPECT(drops[i](NULL, "x", 0u) == D_DB_INVALID_ARGUMENT);
    }

    return d_tests_neo4j_done(db,
                              &server);
}


//==============================================================================
// SETTINGS AND MAINTENANCE
//==============================================================================

/*
d_tests_neo4j_catalog_settings
  what a handle's statements run with
  Tests the following:
  - reading alone, a limit, and how many records at a time: what the statements
    that follow say of them, and a transaction whose options name a limit
  - each read back, and again as it began; values that are none
*/
bool
d_tests_neo4j_catalog_settings(void)
{
    struct dj_neo4j_transaction_options options =
    {
        D_NEO4J_ACCESS_WRITE, 700l, NULL, 0u, 0l
    };
    struct dj_tests_neo4j_server        server;  // filled before it is read
    struct dj_neo4j* const              db = d_tests_neo4j_open(&server,
                                                                508u,
                                                                NULL,
                                                                0u);

    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT( (d_neo4j_get_access(db) == D_NEO4J_ACCESS_WRITE)  &&
                   (d_neo4j_get_transaction_timeout(db) == 0l)       &&
                   (d_neo4j_get_fetch_size(db) == 1000) );
    D_TEST_EXPECT(d_neo4j_set_access(db,
                                     D_NEO4J_ACCESS_READ) == 0);
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(db,
                                                  2500l) == 0);
    D_TEST_EXPECT(d_neo4j_set_fetch_size(db,
                                         20) == 0);
    D_TEST_EXPECT( (d_neo4j_get_access(db) == D_NEO4J_ACCESS_READ)  &&
                   (d_neo4j_get_transaction_timeout(db) == 2500l)   &&
                   (d_neo4j_get_fetch_size(db) == 20) );
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(
        d_tests_neo4j_hears(&server,
                            "RUN 'X' {} {mode: 'r', tx_timeout: 2500}\n"
                            "PULL {n: 20}"));

    // a transaction, by the handle's limit and by its own
    for (int i = 0; i < 2; ++i)
    {
        d_tests_neo4j_say(&server,
                          "SUCCESS {}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_begin_with(db,
                                         (i == 0) ? NULL : &options) == 0);
        D_TEST_EXPECT(d_neo4j_commit(db) == 0);
        D_TEST_EXPECT(d_tests_neo4j_hears(
                          &server,
                          (i == 0) ? "BEGIN {mode: 'r', tx_timeout: 2500}"
                                   : "BEGIN {mode: 'r', tx_timeout: 700}"));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "COMMIT"));
    }

    // as it began, but for all the records at once
    D_TEST_EXPECT(d_neo4j_set_access(db,
                                     D_NEO4J_ACCESS_WRITE) == 0);
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(db,
                                                  0l) == 0);
    D_TEST_EXPECT(d_neo4j_set_fetch_size(db,
                                         0) == 0);
    D_TEST_EXPECT(d_neo4j_get_fetch_size(db) == 0);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: -1}"));

    // values that are none leave it as it was
    D_TEST_EXPECT(
        d_neo4j_set_access(db,
                           (enum dj_neo4j_access)9) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(
        d_neo4j_set_transaction_timeout(db,
                                        -1l) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_fetch_size(db,
                                         -1) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (d_neo4j_get_access(db) == D_NEO4J_ACCESS_WRITE)  &&
                   (d_neo4j_get_transaction_timeout(db) == 0l)       &&
                   (d_neo4j_get_fetch_size(db) == 0) );
    D_TEST_EXPECT(
        d_neo4j_set_access(NULL,
                           D_NEO4J_ACCESS_READ) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(NULL,
                                                  1l) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_fetch_size(NULL,
                                         1) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (d_neo4j_get_access(NULL) == D_NEO4J_ACCESS_WRITE)  &&
                   (d_neo4j_get_transaction_timeout(NULL) == 0l)       &&
                   (d_neo4j_get_fetch_size(NULL) == -1) );

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_server_settings
  the server's settings
  Tests the following:
  - one read, by the command, and by the procedure of a server older than it;
    one there is none of; a failure
  - one changed, and put back to its default; what is missing
*/
bool
d_tests_neo4j_catalog_server_settings(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db    = d_tests_neo4j_open(&server,
                                                            508u,
                                                            NULL,
                                                            0u);
    char*                        value = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_internal_tests_neo4j_say_one(&server,
                                   "'0s'");
    D_TEST_REQUIRE(d_neo4j_get_server_setting(db,
                                              "db.x",
                                              &value) == 0);
    D_TEST_EXPECT(strcmp(value,
                         "0s") == 0);
    d_db_free(value);
    value = NULL;
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
                      &server,
                      "'SHOW SETTINGS YIELD name, value WHERE name = $name "
                      "RETURN value' {name: 'db.x'}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['value']}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_get_server_setting(db,
                                             "db.x",
                                             &value) == D_DB_NOT_FOUND);
    D_TEST_EXPECT(value == NULL);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);
    D_TEST_EXPECT(d_neo4j_get_server_setting(db,
                                             NULL,
                                             &value) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_get_server_setting(db,
                                             "db.x",
                                             NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_get_server_setting(NULL,
                                             "db.x",
                                             &value) == D_DB_INVALID_ARGUMENT);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_set_server_setting(db,
                                             "db.x",
                                             "5s") == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'CALL dbms.setConfigValue($name, $value)' {name: 'db.x', "
        "value: '5s'}"));
    d_tests_neo4j_say(&server,
                      "FAILURE {code: 'Neo.ClientError.Procedure."
                      "ProcedureNotFound', message: 'none'}\nIGNORED\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(
        d_neo4j_set_server_setting(db,
                                   "db.x",
                                   NULL) == D_NEO4J_ERROR_PROCEDURE_NOT_FOUND);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
        &server,
        "'CALL dbms.setConfigValue($name, $value)' {name: 'db.x', "
        "value: ''}"));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));
    D_TEST_EXPECT(d_neo4j_set_server_setting(db,
                                             NULL,
                                             "5s") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_server_setting(NULL,
                                             "db.x",
                                             "5s") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    // a server older than the command
    d_tests_neo4j_server_init(&server);
    d_tests_neo4j_say_bytes(&server,
                            "00 00 00 05");
    d_tests_neo4j_say(&server,
                      "SUCCESS {server: 'Neo4j/5.5.0', connection_id: 'b', "
                      "hints: {}}");
    D_TEST_REQUIRE(d_neo4j_adopt(&server.base,
                                 false,
                                 NULL,
                                 NULL,
                                 0u,
                                 &db,
                                 NULL) == 0);
    (void)d_tests_neo4j_heard_bytes(&server,
                                    20u);
    (void)d_tests_neo4j_heard(&server);
    d_internal_tests_neo4j_say_one(&server,
                                   "'old'");
    D_TEST_REQUIRE(d_neo4j_get_server_setting(db,
                                              "db.x",
                                              &value) == 0);
    D_TEST_EXPECT(strcmp(value,
                         "old") == 0);
    d_db_free(value);
    D_TEST_EXPECT(d_internal_tests_neo4j_sent(
                      &server,
                      "'CALL dbms.listConfig($name) YIELD name, value "
                      "WHERE name = $name RETURN value' {name: 'db.x'}"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_catalog_maintenance
  waiting, sampling, planning, checkpoints
  Tests the following:
  - the procedure each calls, and its arguments
  - its failure; a NULL handle
*/
bool
d_tests_neo4j_catalog_maintenance(void)
{
    static const char* const sent[] =
    {
        "'CALL db.awaitIndexes($seconds)' {seconds: 60}",
        "'CALL db.awaitIndex($name, $seconds)' {seconds: 5, name: 'i'}",
        "'CALL db.resampleOutdatedIndexes()' {}",
        "'CALL db.resampleIndex($name)' {name: 'i'}",
        "'CALL db.prepareForReplanning($seconds)' {seconds: 30}",
        "'CALL db.clearQueryCaches()' {}",
        "'CALL db.checkpoint()' {}"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       open = d_tests_neo4j_open(&server,
                                                           508u,
                                                           NULL,
                                                           0u);

    D_TEST_REQUIRE(open != NULL);

    for (size_t i = 0u; i < (3u * (sizeof(sent) / sizeof(sent[0]))); ++i)
    {
        const size_t           which = i % (sizeof(sent) / sizeof(sent[0]));
        const size_t           turn  = i / (sizeof(sent) / sizeof(sent[0]));
        struct dj_neo4j* const db    = (turn == 2u) ? NULL
                                                    : open;

        if (turn < 2u)
        {
            d_tests_neo4j_say(&server,
                              (turn == 0u) ? "SUCCESS {fields: []}\nSUCCESS {}"
                                           : D_TESTS_NEO4J_CLIENT_FAILURE);
        }

        const int result = (which == 0u)   ? d_neo4j_await_indexes(db,
                                                                   NULL,
                                                                   60u)
                           : (which == 1u) ? d_neo4j_await_indexes(db,
                                                                   "i",
                                                                   5u)
                           : (which == 2u) ? d_neo4j_analyze(db,
                                                             NULL)
                           : (which == 3u) ? d_neo4j_analyze(db,
                                                             "i")
                           : (which == 4u) ? d_neo4j_replan(db,
                                                            30u)
                           : (which == 5u) ? d_neo4j_clear_query_caches(db)
                                           : d_neo4j_checkpoint(db);

        D_TEST_EXPECT(result == ((turn == 0u)   ? 0
                                 : (turn == 1u) ? (int)D_TESTS_NEO4J_FORBIDDEN
                                                : (int)D_DB_INVALID_ARGUMENT));

        if (turn < 2u)
        {
            D_TEST_EXPECT(d_internal_tests_neo4j_sent(&server,
                                                      sent[which]));
        }

        if (turn == 1u)
        {
            D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                              "RESET"));
        }
    }

    return d_tests_neo4j_done(open,
                              &server);
}
