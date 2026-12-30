/*******************************************************************************
* djinterp [desc]                                               db_vendor_desc.h
*
*   desc's describers of db's vendors' types (desc's decisions 34, 82 and
* 118): the connection options of PostgreSQL, MariaDB, MongoDB and Neo4j
* (struct dj_postgres_options, dj_mariadb_options, dj_mongodb_options and
* dj_neo4j_options), a setting of each of the last three (dj_mariadb_setting,
* dj_mongodb_setting and dj_neo4j_setting), how a Neo4j transaction is begun
* (dj_neo4j_transaction_options), what a MongoDB write counted
* (dj_mongodb_write_counts), what a Neo4j statement changed
* (dj_neo4j_counters) and what its server said of it (dj_neo4j_summary), each
* a struct dj_desc_type, so d_desc_units_say writes it in prose and
* d_desc_facts as facts. They are desc's, beside db's common ones (db_desc.h),
* in djinterp_c_desc_of.
*   Each describer reads the record's fields and calls none of db's
* functions: the library needs the vendors' option, document and query
* headers, and no client library. A setting's fields are read as its name
* reads them: a number as seconds, milliseconds, bytes, records, a switch,
* flags or a mode; a text as a file, a name, SQL or an option's name.
*   Some fields can hold secrets: a password, a key's passphrase, a
* connection string, auth-mechanism properties, a connection-string option's
* value, MariaDB's init command. D_CFG_DESC_OF_DB_SECRETS says how much of
* them prose and facts show (ruled 2026.12.22): by default only whether each
* is set. A connection string shown masked, at 1, is written from slices of
* the caller's string, so nothing is copied and nothing kept. MariaDB's
* NATIVE argument, which need not be text, shows only whether it is given,
* at every setting, and so does what a Neo4j transaction's or summary's
* metadata holds. None of these types holds a lock or a field another
* thread writes. The fields each describer reads are recorded beside it
* (section 2), and the layout rows check the records against the types
* (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_postgres_options), &options, ring, layers,
* 0, put, context) writes "a PostgreSQL connection to db.example, with user
* app and a password"; d_desc_facts(D_DESC_OF(dj_mongodb_setting),
* &setting, sink) gives a setting's facts, its secret only as the build
* allows.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.postgres_options
* .ring and its kin, once d_desc_declare has declared the type. No run-time
* option shows a secret: only the build can.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_DB, D_CFG_DESC_OF_DB_VENDORS and
* D_CFG_DESC_OF_DB_SECRETS (cfg_desc_of.h); desc's knobs. The write counts,
* and Neo4j's counters and summary, need a 64-bit integer type, as MongoDB's
* document header and Neo4j's query header do.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/db_vendor_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  Connection options
         1.  dj_desc_type_dj_postgres_options
         2.  dj_desc_type_dj_mariadb_options
         3.  dj_desc_type_dj_mongodb_options
         4.  dj_desc_type_dj_neo4j_options
    2.  Settings
         1.  dj_desc_type_dj_mariadb_setting
         2.  dj_desc_type_dj_mongodb_setting
         3.  dj_desc_type_dj_neo4j_setting
    3.  Transactions
         1.  dj_desc_type_dj_neo4j_transaction_options
    4.  What a statement did
         1.  dj_desc_type_dj_mongodb_write_counts
         2.  dj_desc_type_dj_neo4j_counters
         3.  dj_desc_type_dj_neo4j_summary
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_DB_VENDOR_DESC_H
#define DJINTERP_C_DESC_OF_DB_VENDOR_DESC_H 1

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./desc_of.h"  // the layout row, the knobs
#include "../../../modules/db/c/postgres/postgres_connection_options.h"  // options
#include "../../../modules/db/c/mariadb/mariadb_connection_options.h"  // options
#include "../../../modules/db/c/mongodb/mongodb_connection_options.h"  // options
#include "../../../modules/db/c/mongodb/mongodb_document.h"  // write counts
#include "../../../modules/db/c/neo4j/neo4j_connection_options.h"  // options
#include "../../../modules/db/c/neo4j/neo4j_query.h"  // counters, summary
#include "../../../modules/db/c/neo4j/neo4j_transaction_options.h"  // options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_DB_VENDORS

// D_DB_VENDOR_DESC_COUNTS_BUILT
//   constant: 1 when MongoDB's document header builds its counts, and Neo4j's
// query header its counters and summary, and with them their describers;
// else 0.
#if defined(INT64_MAX)
    #define D_DB_VENDOR_DESC_COUNTS_BUILT 1
#else
    #define D_DB_VENDOR_DESC_COUNTS_BUILT 0
#endif


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    Connection options
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_postgres_options
//   constant: where and as whom to connect to PostgreSQL: "a PostgreSQL
// connection to db.example, with user app and a password", its database,
// port and SSL mode in the sentence. Its facts: host, user, password_set,
// database, port and sslmode; password where the build shows secrets (2).
extern const struct dj_desc_type dj_desc_type_dj_postgres_options;

// 1.1.2
// dj_desc_type_dj_mariadb_options
//   constant: the same for MariaDB, with its socket in the sentence. Its
// facts: host, user, password_set, database, port and unix_socket; password
// where the build shows secrets (2).
extern const struct dj_desc_type dj_desc_type_dj_mariadb_options;

// 1.1.3
// dj_desc_type_dj_mongodb_options
//   constant: the same for MongoDB, with where its users are defined, its
// replica set and its connection string in the sentence. Its facts: host,
// user, password_set, database, port, auth_source, replica_set, uri_set;
// uri_user and uri, the string's user and all but its userinfo, where the
// build masks secrets (1); uri and password where it shows them (2).
extern const struct dj_desc_type dj_desc_type_dj_mongodb_options;

// 1.1.4
// dj_desc_type_dj_neo4j_options
//   constant: the same for Neo4j: "a Neo4j connection with user neo4j, a
// password and a connection string", its connection string in the sentence.
// Its facts: host, user, password_set, password, database and port, and the
// connection string's, as MongoDB's options have them.
extern const struct dj_desc_type dj_desc_type_dj_neo4j_options;

// 1.2    Settings
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_mariadb_setting
//   constant: one MariaDB client setting: "a MariaDB read timeout setting of
// 30 seconds". Its facts: setting, number, mode, text, text_set, value and
// value_set, each where the setting's name reads it; a secret's text as the
// build allows.
extern const struct dj_desc_type dj_desc_type_dj_mariadb_setting;

// 1.2.2
// dj_desc_type_dj_mongodb_setting
//   constant: one MongoDB setting: "a MongoDB TLS setting turned on". Its
// facts as a MariaDB setting's, without mode.
extern const struct dj_desc_type dj_desc_type_dj_mongodb_setting;

// 1.2.3
// dj_desc_type_dj_neo4j_setting
//   constant: one Neo4j setting: "a Neo4j fetch size setting of 200 records",
// "a Neo4j TLS setting set to verify". Its facts as a MariaDB setting's; mode
// is the TLS mode's or the access's word.
extern const struct dj_desc_type dj_desc_type_dj_neo4j_setting;

// 1.3    Transactions
//------------------------------------------------------------------------------
// 1.3.1
// dj_desc_type_dj_neo4j_transaction_options
//   constant: how a Neo4j transaction is begun: "a Neo4j transaction that
// only reads, with a timeout of 5000 ms", its retries in the sentence. Its
// facts: access, timeout_ms, metadata_count, retries and retry_ms.
extern const struct dj_desc_type dj_desc_type_dj_neo4j_transaction_options;

#if D_DB_VENDOR_DESC_COUNTS_BUILT
// 1.4    What a statement did
//------------------------------------------------------------------------------
// 1.4.1
// dj_desc_type_dj_mongodb_write_counts
//   constant: what a MongoDB write did: "a MongoDB write with 3 matched, 1
// modified and 1 upserted", "a MongoDB write that changed nothing". Its
// facts: inserted, matched, modified, deleted and upserted.
extern const struct dj_desc_type dj_desc_type_dj_mongodb_write_counts;

// 1.4.2
// dj_desc_type_dj_neo4j_counters
//   constant: what a Neo4j statement changed: "a Neo4j statement with 2 nodes
// created and 1 property set", "a Neo4j statement that changed nothing". Its
// facts: changed, whether anything was; then each count, by its field's name.
extern const struct dj_desc_type dj_desc_type_dj_neo4j_counters;

// 1.4.3
// dj_desc_type_dj_neo4j_summary
//   constant: what Neo4j said of a statement: "a Neo4j write statement with 2
// nodes created", the database it ran in and how long it took in the
// sentence. Its facts: query_type; the counters' counts; database,
// available_ms, consumed_ms and metadata_set.
extern const struct dj_desc_type dj_desc_type_dj_neo4j_summary;
#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as db's common ones are
// (db_desc.h): the type's fields, in its order. Every field of each is read
// but the one marked.

// dj_db_vendor_desc_postgres_options_record
//   struct: struct dj_postgres_options as its describer knows it.
struct dj_db_vendor_desc_postgres_options_record
{
    const char* host;
    const char* user;
    const char* password;
    const char* database;
    unsigned    port;
    const char* sslmode;
};

// dj_db_vendor_desc_mariadb_options_record
//   struct: struct dj_mariadb_options as its describer knows it.
struct dj_db_vendor_desc_mariadb_options_record
{
    const char* host;
    const char* user;
    const char* password;
    const char* database;
    unsigned    port;
    const char* unix_socket;
};

// dj_db_vendor_desc_mongodb_options_record
//   struct: struct dj_mongodb_options as its describer knows it.
struct dj_db_vendor_desc_mongodb_options_record
{
    const char* host;
    const char* user;
    const char* password;
    const char* database;
    unsigned    port;
    const char* auth_source;
    const char* replica_set;
    const char* uri;
};

// dj_db_vendor_desc_neo4j_options_record
//   struct: struct dj_neo4j_options as its describer knows it.
struct dj_db_vendor_desc_neo4j_options_record
{
    const char* host;
    const char* user;
    const char* password;
    const char* database;
    unsigned    port;
    const char* uri;
};

// dj_db_vendor_desc_mariadb_setting_record
//   struct: struct dj_mariadb_setting as its describer knows it.
struct dj_db_vendor_desc_mariadb_setting_record
{
    enum dj_mariadb_setting_name name;
    unsigned long                number;
    const char*                  text;
    const void*                  value;
};

// dj_db_vendor_desc_mongodb_setting_record
//   struct: struct dj_mongodb_setting as its describer knows it.
struct dj_db_vendor_desc_mongodb_setting_record
{
    enum dj_mongodb_setting_name name;
    unsigned long                number;
    const char*                  text;
    const void*                  value;
};

// dj_db_vendor_desc_neo4j_setting_record
//   struct: struct dj_neo4j_setting as its describer knows it.
struct dj_db_vendor_desc_neo4j_setting_record
{
    enum dj_neo4j_setting_name name;
    unsigned long              number;
    const char*                text;
};

// dj_db_vendor_desc_neo4j_transaction_record
//   struct: struct dj_neo4j_transaction_options as its describer knows it.
struct dj_db_vendor_desc_neo4j_transaction_record
{
    enum dj_neo4j_access         access;
    long                         timeout_ms;
    const struct dj_neo4j_entry* metadata;        // not read
    size_t                       metadata_count;
    long                         retry_ms;
};

#if D_DB_VENDOR_DESC_COUNTS_BUILT
// dj_db_vendor_desc_write_counts_record
//   struct: struct dj_mongodb_write_counts as its describer knows it.
struct dj_db_vendor_desc_write_counts_record
{
    int64_t inserted;
    int64_t matched;
    int64_t modified;
    int64_t deleted;
    int64_t upserted;
};

// dj_db_vendor_desc_neo4j_counters_record
//   struct: struct dj_neo4j_counters as its describer knows it.
struct dj_db_vendor_desc_neo4j_counters_record
{
    int64_t nodes_created;
    int64_t nodes_deleted;
    int64_t relationships_created;
    int64_t relationships_deleted;
    int64_t properties_set;
    int64_t labels_added;
    int64_t labels_removed;
    int64_t indexes_added;
    int64_t indexes_removed;
    int64_t constraints_added;
    int64_t constraints_removed;
    int64_t system_updates;
};

// dj_db_vendor_desc_neo4j_summary_record
//   struct: struct dj_neo4j_summary as its describer knows it.
struct dj_db_vendor_desc_neo4j_summary_record
{
    enum dj_neo4j_query_type                       type;
    struct dj_db_vendor_desc_neo4j_counters_record counters;
    const char*                                    database;
    int64_t                                        available_ms;
    int64_t                                        consumed_ms;
    const struct dj_neo4j_value*                   metadata;
};
#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT

#endif  // D_INTERNAL_DESC_OF_DB_VENDORS


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_DB_VENDOR_DESC_OPTIONS_ROWS
//   macro: the layout rows of the four fields every vendor's options share,
// by the type's tag and its record's.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_OPTIONS_ROWS(type_, record_)                          \
    D_DESC_OF_LAYOUT_SIZE(type_,                                               \
                          record_),                                            \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, host),                              \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, user),                              \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, password),                          \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, database),                          \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, port)

// D_DB_VENDOR_DESC_OPTION_ROW
//   macro: the layout row of a field that one vendor's options have, by the
// vendor's name.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_OPTION_ROW(vendor_, field_)                           \
    D_DESC_OF_LAYOUT_FIELD(dj_##vendor_##_options,                             \
                           dj_db_vendor_desc_##vendor_##_options_record,       \
                           field_)

// D_DB_VENDOR_DESC_WRITE_ROW
//   macro: the layout row of one of MongoDB's write counts.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_WRITE_ROW(field_)                                     \
    D_DESC_OF_LAYOUT_FIELD(dj_mongodb_write_counts,                            \
                           dj_db_vendor_desc_write_counts_record,              \
                           field_)

// D_DB_VENDOR_DESC_SETTING_ROWS
//   macro: the layout rows of a vendor's setting that has a value, by the
// type's tag and its record's.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_SETTING_ROWS(type_, record_)                          \
    D_DESC_OF_LAYOUT_SIZE(type_,                                               \
                          record_),                                            \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, name),                              \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, number),                            \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, text),                              \
    D_DESC_OF_LAYOUT_FIELD(type_, record_, value)

// D_DB_VENDOR_DESC_NEO4J_ROW
//   macro: a layout row of one of Neo4j's types, by what its record's tag
// ends in.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_NEO4J_ROW(type_, record_, field_)                     \
    D_DESC_OF_LAYOUT_FIELD(type_,                                              \
                           dj_db_vendor_desc_neo4j_##record_##_record,         \
                           field_)

// D_DB_VENDOR_DESC_COUNTER_ROW
//   macro: the layout row of one of Neo4j's counters.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_COUNTER_ROW(field_)                                   \
    D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_counters, counters, field_)

/**
 * @brief The vendors' layout rows as the caller is built: each described
 *        type's size, and the offset and width of each field its describer
 *        reads, as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when the vendors'
 *                    describers are not built. May be null.
 * @return the rows' count; 0 when the vendors' describers are not built.
 */
D_INLINE
size_t
d_desc_of_db_vendor_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
#if D_INTERNAL_DESC_OF_DB_VENDORS
    static const struct dj_desc_of_layout rows[] =
    {
        D_DB_VENDOR_DESC_OPTIONS_ROWS(
            dj_postgres_options,
            dj_db_vendor_desc_postgres_options_record),
        D_DB_VENDOR_DESC_OPTION_ROW(postgres, sslmode),
        D_DB_VENDOR_DESC_OPTIONS_ROWS(
            dj_mariadb_options,
            dj_db_vendor_desc_mariadb_options_record),
        D_DB_VENDOR_DESC_OPTION_ROW(mariadb, unix_socket),
        D_DB_VENDOR_DESC_OPTIONS_ROWS(
            dj_mongodb_options,
            dj_db_vendor_desc_mongodb_options_record),
        D_DB_VENDOR_DESC_OPTION_ROW(mongodb, auth_source),
        D_DB_VENDOR_DESC_OPTION_ROW(mongodb, replica_set),
        D_DB_VENDOR_DESC_OPTION_ROW(mongodb, uri),
        D_DB_VENDOR_DESC_SETTING_ROWS(
            dj_mariadb_setting,
            dj_db_vendor_desc_mariadb_setting_record),
        D_DB_VENDOR_DESC_SETTING_ROWS(
            dj_mongodb_setting,
            dj_db_vendor_desc_mongodb_setting_record),
        D_DB_VENDOR_DESC_OPTIONS_ROWS(
            dj_neo4j_options,
            dj_db_vendor_desc_neo4j_options_record),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_options, options, uri),
        D_DESC_OF_LAYOUT_SIZE(dj_neo4j_setting,
                              dj_db_vendor_desc_neo4j_setting_record),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_setting, setting, name),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_setting, setting, number),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_setting, setting, text),
        D_DESC_OF_LAYOUT_SIZE(dj_neo4j_transaction_options,
                              dj_db_vendor_desc_neo4j_transaction_record),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_transaction_options, transaction,
                                   access),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_transaction_options, transaction,
                                   timeout_ms),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_transaction_options, transaction,
                                   metadata_count),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_transaction_options, transaction,
                                   retry_ms)
#if D_DB_VENDOR_DESC_COUNTS_BUILT
        ,
        D_DESC_OF_LAYOUT_SIZE(dj_mongodb_write_counts,
                              dj_db_vendor_desc_write_counts_record),
        D_DB_VENDOR_DESC_WRITE_ROW(inserted),
        D_DB_VENDOR_DESC_WRITE_ROW(matched),
        D_DB_VENDOR_DESC_WRITE_ROW(modified),
        D_DB_VENDOR_DESC_WRITE_ROW(deleted),
        D_DB_VENDOR_DESC_WRITE_ROW(upserted),
        D_DESC_OF_LAYOUT_SIZE(dj_neo4j_counters,
                              dj_db_vendor_desc_neo4j_counters_record),
        D_DB_VENDOR_DESC_COUNTER_ROW(nodes_created),
        D_DB_VENDOR_DESC_COUNTER_ROW(nodes_deleted),
        D_DB_VENDOR_DESC_COUNTER_ROW(relationships_created),
        D_DB_VENDOR_DESC_COUNTER_ROW(relationships_deleted),
        D_DB_VENDOR_DESC_COUNTER_ROW(properties_set),
        D_DB_VENDOR_DESC_COUNTER_ROW(labels_added),
        D_DB_VENDOR_DESC_COUNTER_ROW(labels_removed),
        D_DB_VENDOR_DESC_COUNTER_ROW(indexes_added),
        D_DB_VENDOR_DESC_COUNTER_ROW(indexes_removed),
        D_DB_VENDOR_DESC_COUNTER_ROW(constraints_added),
        D_DB_VENDOR_DESC_COUNTER_ROW(constraints_removed),
        D_DB_VENDOR_DESC_COUNTER_ROW(system_updates),
        D_DESC_OF_LAYOUT_SIZE(dj_neo4j_summary,
                              dj_db_vendor_desc_neo4j_summary_record),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, type),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, counters),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, database),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, available_ms),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, consumed_ms),
        D_DB_VENDOR_DESC_NEO4J_ROW(dj_neo4j_summary, summary, metadata)
#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT
    };

    // the rows, where asked
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
#else
    // no rows in this build
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
#endif
}

#undef D_DB_VENDOR_DESC_OPTIONS_ROWS
#undef D_DB_VENDOR_DESC_OPTION_ROW
#undef D_DB_VENDOR_DESC_WRITE_ROW
#undef D_DB_VENDOR_DESC_SETTING_ROWS
#undef D_DB_VENDOR_DESC_NEO4J_ROW
#undef D_DB_VENDOR_DESC_COUNTER_ROW

/**
 * @brief The vendors' layout rows as the library was built.
 *
 * @param[out] _rows  as d_desc_of_db_vendor_layout_here.
 * @return as d_desc_of_db_vendor_layout_here.
 */
size_t
d_desc_of_db_vendor_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays the vendors' described types out as the
 *        caller does, as far as its describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has the vendors' describers; else
 *         0.
 */
D_INLINE
int
d_desc_of_db_vendor_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_db_vendor_layout(&built);
    size_t here_count  = d_desc_of_db_vendor_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_DB_VENDOR_DESC_H
