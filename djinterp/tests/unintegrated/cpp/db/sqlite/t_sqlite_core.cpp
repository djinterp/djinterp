/*******************************************************************************
* djinterp [db]                                                t_sqlite_core.cpp
*
*   core/db's SQLite connection, DSqliteConnection, over the SQLite layer:
* the operations every vendor shares (t_db_core.hpp), on an in-memory
* database, DDatabaseTable among them, and what DSqliteConnection adds -
* opening files, the journal, PRAGMAs, attached databases, the schema,
* transaction modes, backups - with files in the directory it is given, and
* what DSqliteTable adds: attached databases, STRICT and WITHOUT ROWID
* tables, upkeep. Over a layer built without SQLite (D_CFG_SQLITE 0) it
* checks that nothing opens, and that a connection that did not open, and a
* table on it, refuse every operation.
*   Below C++17 core/db compiles to nothing, and so does this test.
*
*   Build: compile the layer's C sources as C, src/djinterp/modules/db/cpp/
* database.cpp, database_statement.cpp and sqlite/sqlite.cpp and this file as
* C++17 or later, and link them with SQLite - scripts/ci/check_db_sqlite.sh does.
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/sqlite/t_sqlite_core.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
// std
#include <cstdio>  // std::printf

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstdio>       // std::remove
#include <memory>       // std::unique_ptr
#include <string>       // std::string
#include <type_traits>  // std::is_same_v
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/db/cpp/sqlite/sqlite.hpp"  // under test
#include "../../../../../inc/djinterp/modules/db/cpp/sqlite/sqlite_table.hpp"
                                                         // under test
#include "../t_db_core.hpp"  // the shared checks


namespace
{

namespace db     = djinterp::db;
namespace sqlite = djinterp::db::sqlite;

using sqlite::DSqliteConnection;

// the operations that do not block, as a trait from C++17 (database_
// connection.hpp, section 2): SQLite's, done as they start
static_assert(db::has_async_operations<sqlite::DSqliteConnection>::value);
static_assert(!db::has_async_operations<int>::value);

// the concepts (C++20) - sqlite::concepts' own, every one of which the
// class satisfies, none of which int does; and a former name, which
// forwards to its concept for one release
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
using concepts_tested = sqlite::DSqliteConnection;

static_assert(sqlite::concepts::sqlite_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_connection<int>);
static_assert(db::concepts::async_connection<concepts_tested>);
static_assert(!db::concepts::async_connection<int>);
static_assert(sqlite::concepts::sqlite_openable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_openable_connection<int>);
static_assert(
    sqlite::concepts::sqlite_flag_openable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_flag_openable_connection<int>);
static_assert(sqlite::concepts::sqlite_closable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_closable_connection<int>);
static_assert(sqlite::concepts::sqlite_basic_file_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_basic_file_connection<int>);
static_assert(sqlite::concepts::sqlite_journal_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_journal_connection<int>);
static_assert(sqlite::concepts::sqlite_pragma_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_pragma_connection<int>);
static_assert(sqlite::concepts::sqlite_backup_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_backup_connection<int>);
static_assert(sqlite::concepts::sqlite_attach_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_attach_connection<int>);
static_assert(
    sqlite::concepts::sqlite_schema_query_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_schema_query_connection<int>);
static_assert(
    sqlite::concepts::sqlite_extension_loading_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_extension_loading_connection<int>);
static_assert(
    sqlite::concepts::sqlite_serialization_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_serialization_connection<int>);
static_assert(
    sqlite::concepts::sqlite_busy_timeout_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_busy_timeout_connection<int>);
static_assert(sqlite::concepts::sqlite_checkpoint_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_checkpoint_connection<int>);
static_assert(sqlite::concepts::sqlite_attachable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_attachable_connection<int>);
static_assert(sqlite::concepts::sqlite_detachable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_detachable_connection<int>);
static_assert(
    sqlite::concepts::sqlite_schema_table_query_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_schema_table_query_connection<int>);
static_assert(
    sqlite::concepts::sqlite_table_name_query_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_table_name_query_connection<int>);
static_assert(
    sqlite::concepts::sqlite_extension_loadable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_extension_loadable_connection<int>);
static_assert(
    sqlite::concepts::sqlite_extension_toggle_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_extension_toggle_connection<int>);
static_assert(
    sqlite::concepts::sqlite_serializable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_serializable_connection<int>);
static_assert(
    sqlite::concepts::sqlite_deserializable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_deserializable_connection<int>);
static_assert(
    sqlite::concepts::sqlite_transaction_modes_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_transaction_modes_connection<int>);
static_assert(
    sqlite::concepts::sqlite_deferred_transaction_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_deferred_transaction_connection<int>);
static_assert(
    sqlite::concepts::sqlite_immediate_transaction_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_immediate_transaction_connection<int>);
static_assert(
    sqlite::concepts::sqlite_exclusive_transaction_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_exclusive_transaction_connection<int>);
static_assert(sqlite::concepts::sqlite_journaling_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_journaling_connection<int>);
static_assert(sqlite::concepts::sqlite_pragmatic_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_pragmatic_connection<int>);
static_assert(
    sqlite::concepts::sqlite_backup_capable_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_backup_capable_connection<int>);
static_assert(sqlite::concepts::sqlite_attached_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_attached_connection<int>);
static_assert(sqlite::concepts::sqlite_full_connection<concepts_tested>);
static_assert(!sqlite::concepts::sqlite_full_connection<int>);
static_assert(sqlite::concepts::sqlite_connection<const concepts_tested&>);
static_assert(sqlite::concepts::non_sqlite_connection<int>);
static_assert(!sqlite::concepts::non_sqlite_connection<concepts_tested>);
static_assert(sqlite::Sqlite_connection<concepts_tested>);
static_assert(!sqlite::Sqlite_connection<int>);
#endif

// RESULT_ERROR, RESULT_READONLY, RESULT_CANTOPEN, RESULT_CONSTRAINT
//   constants: the SQLite result codes the checks compare with, by value,
// as sqlite3.h names them.
const int RESULT_ERROR      = 1;   // SQLITE_ERROR
const int RESULT_READONLY   = 8;   // SQLITE_READONLY
const int RESULT_CANTOPEN   = 14;  // SQLITE_CANTOPEN
const int RESULT_CONSTRAINT = 19;  // SQLITE_CONSTRAINT

/*
unique_violation
  SQLite's constraint failure, primary or extended.
*/
bool unique_violation(
    int _code
)
{
    return ( (_code & 0xFF) == RESULT_CONSTRAINT );
}

// g_dialect
//   SQLite's SQL and answers for the shared checks: an INTEGER PRIMARY KEY
// is the rowid, and every integer column 64 bits, as SQLite stores them; a
// point in time is stored as the UTC text bound.
const d_tests_db_core::dialect g_dialect =
{
    "SQLite",
    "CREATE TABLE core_t (id INTEGER PRIMARY KEY, name TEXT, flag BOOLEAN, "
    "small INT, real_value REAL, bytes BLOB, moment DATETIME)",
    "1",
    "0",
    "INSERT INTO core_t (name, flag, small, real_value, bytes, moment) "
    "VALUES (?, ?, ?, ?, ?, ?)",
    "SELECT name, small FROM core_t WHERE id = ?",
    "SELECT moment FROM core_t WHERE id = ?",
    "1971-01-01 00:00:00.25",
    db::DFieldType::big_integer,
    db::DFieldType::big_integer,
    RESULT_ERROR,
    &unique_violation,
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

/*
d_tests_sqlite_core_opening
  Opening and closing.
  Tests the following:
  - each constructor names the file to open; connect opens it, and the
    state, the vendor and the library's version follow
  - ping, a native handle, is_in_memory; disconnect, close and reconnect
  - the file connect(config) names is the configuration's and in memory or
    not as it says: ":memory:", and, with the uri flag, "file::memory:" and
    mode=memory among a URI's parameters, but not mode=memoryx
  - open names another file, which is made; open with flags opens read only
  - a file that cannot be opened: a connection failure with
    SQLITE_CANTOPEN, the connection in error, its message naming the path
  - a custom option SQLite has no setting for, D_DB_UNSUPPORTED; a URI's
    scheme passes
*/
void d_tests_sqlite_core_opening(
    const std::string& _directory
)
{
    std::printf("opening\n");

    const std::string path = _directory + "/t_sqlite_core.db";
    sqlite::DSqliteConnection memory(":memory:");

    (void)std::remove(path.c_str());
    D_TESTS_DB_CORE_CHECK(memory.get_state() ==
                          db::DConnectionState::disconnected);
    D_TESTS_DB_CORE_OK(memory.connect());
    D_TESTS_DB_CORE_CHECK( (memory.is_connected())  &&
                           (memory.ping())          &&
                           (memory.is_in_memory()) );
    D_TESTS_DB_CORE_CHECK( (memory.get_native_handle() != nullptr)  &&
                           (memory.get_database_type() ==
                            db::DDatabaseType::sqlite)              &&
                           (std::string(memory.get_vendor_name()) ==
                            "sqlite") );
    D_TESTS_DB_CORE_CHECK(!memory.get_server_version().empty());
    memory.close();
    D_TESTS_DB_CORE_CHECK( (!memory.is_connected())  &&
                           (!memory.ping())          &&
                           (memory.get_native_handle() == nullptr) );
    D_TESTS_DB_CORE_OK(memory.reconnect());
    D_TESTS_DB_CORE_CHECK(memory.is_connected());

    // the file connect(config) names, and whether it is in memory
    sqlite::DSqliteConnection renamed(path);
    db::DConnectionConfig in_memory;

    in_memory.m_database = ":memory:";
    D_TESTS_DB_CORE_OK(renamed.connect(in_memory));
    D_TESTS_DB_CORE_CHECK( (renamed.is_in_memory()) &&
                           (renamed.get_sqlite_config().m_file_path ==
                            ":memory:") );
    renamed.close();

    sqlite::DSqliteConnectConfig uri;

    uri.m_open_flags = sqlite::DSqliteOpenFlag::read_write |
                     sqlite::DSqliteOpenFlag::create     |
                     sqlite::DSqliteOpenFlag::uri;

    for (const char* name : { "file::memory:",
                              "file:shared?cache=shared&mode=memory",
                              "file:once?mode=memory" })
    {
        uri.m_file_path = name;
        renamed.set_sqlite_config(uri);
        D_TESTS_DB_CORE_CHECK(renamed.is_in_memory());
    }

    uri.m_file_path = "file:never?mode=memoryx";
    renamed.set_sqlite_config(uri);
    D_TESTS_DB_CORE_CHECK(!renamed.is_in_memory());

    // a file, made, written, and opened read only
    sqlite::DSqliteConnection file;

    D_TESTS_DB_CORE_OK(file.open(path));
    D_TESTS_DB_CORE_CHECK( (file.is_connected())   &&
                           (!file.is_in_memory())  &&
                           (file.get_database_name() == path) );
    D_TESTS_DB_CORE_OK(file.execute("CREATE TABLE kept (x INTEGER)"));
    D_TESTS_DB_CORE_OK(file.open(path, sqlite::DSqliteOpenFlag::read_only));
    D_TESTS_DB_CORE_CHECK(file.has_table("kept") == true);
    D_TESTS_DB_CORE_FAILS_ANY(file.execute("INSERT INTO kept VALUES (1)"),
                              query);
    file.close();

    db::DConnectionConfig generic;

    generic.m_database = path;

    sqlite::DSqliteConnection from_generic(generic);

    D_TESTS_DB_CORE_OK(from_generic.connect());
    D_TESTS_DB_CORE_CHECK(from_generic.has_table("kept") == true);

    sqlite::DSqliteConnectConfig configured(path);

    configured.m_journal_mode = sqlite::DSqliteJournalMode::mode_truncate;
    configured.m_pragmas["user_version"] = "7";

    sqlite::DSqliteConnection from_config(configured);

    D_TESTS_DB_CORE_OK(from_config.connect());
    D_TESTS_DB_CORE_CHECK( (from_config.get_journal_mode() == "truncate") &&
                           (from_config.get_pragma("user_version") == "7") );

    // what cannot open
    sqlite::DSqliteConnection nowhere(_directory + "/no/such/dir/x.db");

    const db::DResult<void> opened = nowhere.connect();

    D_TESTS_DB_CORE_FAILS(opened, connection, RESULT_CANTOPEN);
    D_TESTS_DB_CORE_CHECK( (!opened) &&
                           (opened.error().m_message.find("no/such/dir") !=
                            std::string::npos) );
    D_TESTS_DB_CORE_CHECK(nowhere.get_state() == db::DConnectionState::error);

    generic.m_database                 = ":memory:";
    generic.m_custom_options["scheme"] = "sqlite";

    sqlite::DSqliteConnection schemed(generic);

    D_TESTS_DB_CORE_OK(schemed.connect());
    D_TESTS_DB_CORE_CHECK(schemed.is_connected());
    generic.m_custom_options["mode"] = "ro";

    sqlite::DSqliteConnection optioned(generic);

    D_TESTS_DB_CORE_FAILS(optioned.connect(),
                          connection,
                          D_DB_UNSUPPORTED);
    from_generic.disconnect();
    from_config.disconnect();
    (void)std::remove(path.c_str());
    (void)std::remove((path + "-journal").c_str());

    return;
}

/*
d_tests_sqlite_core_settings
  The journal, PRAGMAs, foreign keys and the busy timeout.
  Tests the following:
  - an in-memory database's journal is memory, and keeps it; a file takes
    WAL, and checkpoints in each mode, TRUNCATE D_DB_UNSUPPORTED before
    3.8.8; a mode SQLite does not have, and a checkpoint mode outside 0 to
    3, D_DB_INVALID_ARGUMENT
  - a PRAGMA set and read; one that reports nothing, D_DB_NOT_FOUND
  - foreign keys enforced when on, and not when off
  - the busy timeout set; a PRAGMA's name holding a NUL refused
*/
void d_tests_sqlite_core_settings(
    const std::string& _directory
)
{
    std::printf("settings\n");

    const std::string     path = _directory + "/t_sqlite_core_wal.db";
    sqlite::DSqliteConnection memory(":memory:");

    D_TESTS_DB_CORE_OK(memory.connect());
    D_TESTS_DB_CORE_CHECK(memory.get_journal_mode() == "memory");
    D_TESTS_DB_CORE_FAILS(memory.set_journal_mode("WAL"),
                          query,
                          D_DB_UNSUPPORTED);
    D_TESTS_DB_CORE_FAILS(memory.set_journal_mode("sideways"),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_OK(memory.set_pragma("user_version", "42"));
    D_TESTS_DB_CORE_CHECK(memory.get_pragma("user_version") == "42");
    D_TESTS_DB_CORE_FAILS(memory.get_pragma("no_such_pragma"),
                          query,
                          D_DB_NOT_FOUND);
    D_TESTS_DB_CORE_FAILS(memory.set_pragma(std::string("a\0", 2), "1"),
                          query,
                          D_DB_INVALID_ARGUMENT);

    // foreign keys
    D_TESTS_DB_CORE_OK(
        memory.execute("CREATE TABLE parent (id INTEGER PRIMARY KEY)"));
    D_TESTS_DB_CORE_OK(
        memory.execute("CREATE TABLE child (p INTEGER REFERENCES parent "
                       "(id))"));
    D_TESTS_DB_CORE_CHECK(memory.get_pragma("foreign_keys") == "1");
    D_TESTS_DB_CORE_FAILS_ANY(memory.execute("INSERT INTO child VALUES (9)"),
                              query);
    D_TESTS_DB_CORE_OK(memory.set_foreign_keys(false));
    D_TESTS_DB_CORE_CHECK(memory.execute_update(
                              "INSERT INTO child VALUES (9)") == 1);
    D_TESTS_DB_CORE_OK(memory.set_busy_timeout(250));
    D_TESTS_DB_CORE_CHECK(memory.get_pragma("busy_timeout") == "250");

    // WAL, on a file
    sqlite::DSqliteConnection file(path);

    (void)std::remove(path.c_str());
    D_TESTS_DB_CORE_OK(file.connect());
    D_TESTS_DB_CORE_OK(file.enable_wal());
    D_TESTS_DB_CORE_CHECK(file.get_journal_mode() == "wal");
    D_TESTS_DB_CORE_OK(file.execute("CREATE TABLE w (x INTEGER)"));

    for (int mode = 0; mode < 3; ++mode)
    {
        D_TESTS_DB_CORE_OK(file.checkpoint(mode));
    }

    // TRUNCATE, from 3.8.8
    if (db::face::DSqlite::library_version_number() >= 3008008)
    {
        D_TESTS_DB_CORE_OK(file.checkpoint(3));
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(file.checkpoint(3),
                              query,
                              D_DB_UNSUPPORTED);
    }

    D_TESTS_DB_CORE_FAILS(file.checkpoint(4),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_OK(file.set_journal_mode("delete"));
    D_TESTS_DB_CORE_CHECK(file.get_journal_mode() == "delete");
    file.close();
    (void)std::remove(path.c_str());

    return;
}

/*
d_tests_sqlite_core_schema
  Attached databases, the schema, transaction modes and backups.
  Tests the following:
  - a file attached under a name, its tables reachable through it, then
    detached
  - has_table and list_tables, sorted; a name holding a NUL refused
  - each transaction mode begins a transaction
  - a backup to a file holds what the database held, and a backup from it
    puts that back
*/
void d_tests_sqlite_core_schema(
    const std::string& _directory
)
{
    std::printf("schema and backups\n");

    const std::string     other  = _directory + "/t_sqlite_core_other.db";
    const std::string     backup = _directory + "/t_sqlite_core_backup.db";
    sqlite::DSqliteConnection memory(":memory:");

    (void)std::remove(other.c_str());
    (void)std::remove(backup.c_str());
    D_TESTS_DB_CORE_OK(memory.connect());
    D_TESTS_DB_CORE_OK(memory.execute("CREATE TABLE zeta (x INTEGER)"));
    D_TESTS_DB_CORE_OK(memory.execute("CREATE TABLE alpha (x INTEGER)"));
    D_TESTS_DB_CORE_CHECK( (memory.has_table("zeta") == true) &&
                           (memory.has_table("nope") == false) );
    D_TESTS_DB_CORE_CHECK(memory.list_tables() ==
                          (std::vector<std::string>{ "alpha", "zeta" }));
    D_TESTS_DB_CORE_FAILS(memory.has_table(std::string("a\0", 2)),
                          query,
                          D_DB_INVALID_ARGUMENT);

    D_TESTS_DB_CORE_OK(memory.attach_database(other, "other"));
    D_TESTS_DB_CORE_OK(
        memory.execute("CREATE TABLE other.remote (x INTEGER)"));
    D_TESTS_DB_CORE_CHECK(memory.execute_update(
                              "INSERT INTO other.remote VALUES (1)") == 1);
    D_TESTS_DB_CORE_OK(memory.detach_database("other"));
    D_TESTS_DB_CORE_FAILS_ANY(memory.execute("SELECT * FROM other.remote"),
                              query);

    // the three modes
    D_TESTS_DB_CORE_OK(memory.begin_deferred());
    D_TESTS_DB_CORE_CHECK(memory.in_transaction());
    D_TESTS_DB_CORE_OK(memory.rollback());
    D_TESTS_DB_CORE_OK(memory.begin_immediate());
    D_TESTS_DB_CORE_CHECK(memory.in_transaction());
    D_TESTS_DB_CORE_OK(memory.rollback());
    D_TESTS_DB_CORE_OK(memory.begin_exclusive());
    D_TESTS_DB_CORE_CHECK(memory.in_transaction());
    D_TESTS_DB_CORE_OK(memory.commit());
    D_TESTS_DB_CORE_CHECK(memory.get_isolation_level() ==
                          db::DIsolationLevel::serializable);

    // backups, both ways
    D_TESTS_DB_CORE_OK(memory.execute("INSERT INTO alpha VALUES (5)"));
    D_TESTS_DB_CORE_OK(memory.backup_to(backup));
    D_TESTS_DB_CORE_OK(memory.execute("DELETE FROM alpha"));
    D_TESTS_DB_CORE_OK(memory.backup_from(backup));
    D_TESTS_DB_CORE_CHECK(d_tests_db_core::scalar(
                              memory,
                              "SELECT COUNT(*) FROM alpha") == 1);
    D_TESTS_DB_CORE_CHECK(memory.get_face().is_open());
    memory.close();
    (void)std::remove(other.c_str());
    (void)std::remove(backup.c_str());

    return;
}

/*
d_tests_sqlite_core_tables
  What DSqliteTable adds to DDatabaseTable.
  Tests the following:
  - a table in an attached database, by the name ATTACH gave it: created
    there and not in main, written, analyzed, reindexed; its database
    vacuumed, D_DB_UNSUPPORTED before 3.15.0
  - STRICT, from 3.37.0, refusing text in an INTEGER column; WITHOUT ROWID,
    from 3.8.2; each D_DB_UNSUPPORTED before
  - a table moved keeps its options
*/
void d_tests_sqlite_core_tables(void)
{
    std::printf("DSqliteTable\n");

    const int             library = db::face::DSqlite::library_version_number();
    sqlite::DSqliteConnection memory(":memory:");
    db::DTableSchema      schema;

    D_TESTS_DB_CORE_OK(memory.connect());
    D_TESTS_DB_CORE_OK(memory.attach_database(":memory:", "aux"));
    schema.m_table_name = "notes";
    schema.m_columns    = { db::DColumnInfo("id",
                                            db::DFieldType::big_integer,
                                            false,
                                            true),
                            db::DColumnInfo("body",
                                            db::DFieldType::string,
                                            false) };

    sqlite::DSqliteTable<> notes(memory, schema);

    notes.set_attach_alias("aux");
    D_TESTS_DB_CORE_CHECK( (notes.get_attach_alias() == "aux") &&
                           (notes.qualified_table_name() ==
                            "\"aux\".\"notes\"") );
    D_TESTS_DB_CORE_OK(notes.create_table());
    D_TESTS_DB_CORE_CHECK( (notes.exists() == true) &&
                           (memory.has_table("notes") == false) );
    D_TESTS_DB_CORE_OK(notes.insert_row(
        { db::DValue(), d_tests_db_core::text_value("hello") }));
    D_TESTS_DB_CORE_OK(notes.commit());
    D_TESTS_DB_CORE_CHECK( (notes.rows() == 1u) &&
                           (d_tests_db_core::scalar(
                                memory,
                                "SELECT COUNT(*) FROM aux.notes") == 1) );
    D_TESTS_DB_CORE_OK(notes.analyze_table());
    D_TESTS_DB_CORE_OK(notes.reindex_table());

    // the attached database vacuumed, from 3.15.0
    if (library >= 3015000)
    {
        D_TESTS_DB_CORE_OK(notes.vacuum_database());
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(notes.vacuum_database(),
                              query,
                              D_DB_UNSUPPORTED);
    }

    // STRICT, from 3.37.0
    db::DTableSchema strict_schema;

    strict_schema.m_table_name = "strict_t";
    strict_schema.m_columns    = { db::DColumnInfo("n",
                                                   db::DFieldType::integer) };

    sqlite::DSqliteTable<> strict(memory, strict_schema);

    strict.set_strict(true);
    D_TESTS_DB_CORE_CHECK(strict.is_strict());

    if (library >= 3037000)
    {
        D_TESTS_DB_CORE_OK(strict.create_table());
        D_TESTS_DB_CORE_OK(strict.insert_row(
            { d_tests_db_core::text_value("not a number") }));
        D_TESTS_DB_CORE_FAILS_ANY(strict.commit(), query);
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(strict.create_table(),
                              query,
                              D_DB_UNSUPPORTED);
    }

    // WITHOUT ROWID, from 3.8.2
    sqlite::DSqliteTable<> keyed(memory, schema);

    keyed.set_without_rowid(true);

    if (library >= 3008002)
    {
        D_TESTS_DB_CORE_OK(keyed.create_table());
        D_TESTS_DB_CORE_CHECK(d_tests_db_core::scalar(
                                  memory,
                                  "SELECT COUNT(*) FROM sqlite_master WHERE "
                                  "name = 'notes' AND sql LIKE "
                                  "'%WITHOUT ROWID%'") == 1);
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(keyed.create_table(),
                              query,
                              D_DB_UNSUPPORTED);
    }

    // moved, with its options
    sqlite::DSqliteTable<> moved(std::move(keyed));

    D_TESTS_DB_CORE_CHECK( (moved.is_without_rowid())  &&
                           (!moved.is_strict())        &&
                           (moved.get_connection() == &memory) );
    memory.close();

    return;
}

/*
d_tests_sqlite_core_support
  What the library loaded can do, asked of it at run time.
  Tests the following:
  - each supports_* answers by the library's release: CTEs (3.8.3), upsert
    (3.24.0), window functions (3.25.0), generated columns (3.31.0),
    RETURNING (3.35.0), STRICT tables (3.37.0); supports_modern_sql the
    first five together
  - JSON and FTS5 as the library's build says, read with PRAGMA
    compile_options; WAL, which no build here leaves out; encryption, which
    none here has; a library built thread-safe, as every build here is
  - the compile-time struct by its name, and by its former name
*/
void d_tests_sqlite_core_support(
    sqlite::DSqliteConnection& _db
)
{
    std::printf("support\n");

    const int library = db::face::DSqlite::library_version_number();

    D_TESTS_DB_CORE_CHECK( (sqlite::DSqliteConnection::supports_cte() ==
                            (library >= 3008003))     &&
                           (sqlite::DSqliteConnection::supports_upsert() ==
                            (library >= 3024000))     &&
                           (DSqliteConnection::supports_window_functions()
                            == (library >= 3025000))  &&
                           (DSqliteConnection::supports_generated_columns()
                            == (library >= 3031000))  &&
                           (sqlite::DSqliteConnection::supports_returning() ==
                            (library >= 3035000))     &&
                           (DSqliteConnection::supports_strict_tables() ==
                            (library >= 3037000))     &&
                           (sqlite::DSqliteConnection::supports_modern_sql() ==
                            (library >= 3035000)) );

    // the build's options, as the library lists them
    std::vector<std::string>                 options;
    db::DBufferedResultSet rows =
        D_TESTS_DB_CORE_MUST(_db.execute_query("PRAGMA compile_options"));

    while (rows.next())
    {
        const db::DResult<std::optional<std::string>> option =
            rows.get_string(0u);

        options.push_back( ( (option) &&
                             (option->has_value()) ) ? **option
                                                     : std::string() );
    }

    const auto built_with = [&options](const char* _option) -> bool
    {
        // an option, with or without its value ("THREADSAFE=1")
        for (const std::string& option : options)
        {
            if (option.compare(0u, std::string(_option).size(), _option) == 0)
            {
                return true;
            }
        }

        return false;
    };
    const bool json = (library >= 3038000) ? !built_with("OMIT_JSON")
                                           : built_with("ENABLE_JSON1");

    D_TESTS_DB_CORE_CHECK( (!options.empty())                            &&
                           (DSqliteConnection::supports_json() == json)  &&
                           (sqlite::DSqliteConnection::supports_fts5() ==
                            built_with("ENABLE_FTS5"))                   &&
                           (sqlite::DSqliteConnection::supports_wal())   &&
                           (!DSqliteConnection::supports_encryption())   &&
                           (sqlite::DSqliteConnection::is_thread_safe()) );

    // the compile-time struct, and its former name
    static_assert(std::is_same_v<
                      sqlite::DSqliteConnection::client_capabilities,
                      sqlite::sqlite_client_capabilities>,
                  "client_capabilities is the compile-time struct");
#if defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
    static_assert(std::is_same_v<sqlite::sqlite_type_support,
                                 sqlite::sqlite_client_capabilities>,
                  "sqlite_type_support is the struct's former name");
#if defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

    return;
}

/*
d_tests_sqlite_core_bytes
  Databases as bytes, and extensions.
  Tests the following:
  - supports_serialization by the library's release (3.36.0; none of the
    builds here has it before, by option)
  - serialize: the file's header first; no such database, D_DB_NOT_FOUND; a
    name holding a NUL, D_DB_INVALID_ARGUMENT
  - deserialize into a file connection's main: its rows there, is_in_memory
    until the next open, which finds the file as it was; read-only, which
    refuses writes (SQLITE_READONLY); "temp", SQLITE_ERROR
  - where the library cannot, D_DB_UNSUPPORTED; before connecting, a
    connection failure
  - supports_extension_loading, which every build here has; a library that
    is not there, SQLITE_ERROR with SQLite's words; with the test extension
    (DJINTERP_TEST_SQLITE_EXTENSION), its function by the default entry
    point and by a named one, an entry point it lacks refused, and SQL's
    load_extension off until enable_load_extension turns it on (from 3.13.0;
    before, the C API too)
*/
void d_tests_sqlite_core_bytes(
    const std::string& _directory
)
{
    std::printf("bytes and extensions\n");

    const int         library   = db::face::DSqlite::library_version_number();
    const std::string path      = _directory + "/t_sqlite_core_bytes.db";
    const std::string extension =
        d_tests_db_core::setting("DJINTERP_TEST_SQLITE_EXTENSION", "");

    sqlite::DSqliteConnection memory(":memory:");
    sqlite::DSqliteConnection file(path);

    D_TESTS_DB_CORE_CHECK(sqlite::DSqliteConnection::supports_serialization() ==
                          (library >= 3036000));
    D_TESTS_DB_CORE_FAILS_ANY(memory.serialize(), connection);
    D_TESTS_DB_CORE_OK(memory.connect());
    D_TESTS_DB_CORE_OK(
        memory.execute("CREATE TABLE b (id INTEGER PRIMARY KEY, v TEXT)"));
    D_TESTS_DB_CORE_OK(
        memory.execute("INSERT INTO b VALUES (1, 'one'), (2, 'two')"));
    (void)std::remove(path.c_str());
    D_TESTS_DB_CORE_OK(file.connect());
    D_TESTS_DB_CORE_OK(file.execute("CREATE TABLE f (x)"));

    // a library without it
    if (!sqlite::DSqliteConnection::supports_serialization())
    {
        D_TESTS_DB_CORE_FAILS(memory.serialize(),
                              query,
                              D_DB_UNSUPPORTED);
        D_TESTS_DB_CORE_FAILS(
            file.deserialize(std::vector<re_std::uint8_t>(1u, 0u)),
            query,
            D_DB_UNSUPPORTED);
    }
    else
    {
        const std::vector<re_std::uint8_t> bytes =
            D_TESTS_DB_CORE_MUST(memory.serialize());

        D_TESTS_DB_CORE_CHECK( (bytes.size() >= 512u) &&
                               (std::string(bytes.begin(),
                                            bytes.begin() + 15) ==
                                "SQLite format 3") );
        D_TESTS_DB_CORE_FAILS(memory.serialize("nope"),
                              query,
                              D_DB_NOT_FOUND);
        D_TESTS_DB_CORE_FAILS(memory.serialize(std::string("a\0", 2)),
                              query,
                              D_DB_INVALID_ARGUMENT);
        D_TESTS_DB_CORE_CHECK(!file.is_in_memory());
        D_TESTS_DB_CORE_OK(file.deserialize(bytes));
        D_TESTS_DB_CORE_CHECK( (file.is_in_memory()) &&
                               (d_tests_db_core::scalar(
                                    file,
                                    "SELECT id FROM b WHERE v = 'two'") ==
                                2) );
        D_TESTS_DB_CORE_OK(
            file.execute("INSERT INTO b VALUES (3, 'three')"));
        D_TESTS_DB_CORE_FAILS(file.deserialize(bytes, "temp"),
                              query,
                              RESULT_ERROR);
        file.disconnect();
        D_TESTS_DB_CORE_OK(file.connect());
        D_TESTS_DB_CORE_CHECK( (!file.is_in_memory())         &&
                               (file.has_table("f") == true)  &&
                               (file.has_table("b") == false) );
        D_TESTS_DB_CORE_OK(file.deserialize(bytes, "main", true));
        D_TESTS_DB_CORE_FAILS(file.execute("INSERT INTO b VALUES (4, 'x')"),
                              query,
                              RESULT_READONLY);
    }

    file.close();
    (void)std::remove(path.c_str());

    // extensions: a library that is not there
    D_TESTS_DB_CORE_CHECK(DSqliteConnection::supports_extension_loading());

    // before 3.13.0 the C API needs loading on
    if (library < 3013000)
    {
        D_TESTS_DB_CORE_FAILS(memory.load_extension("t_sqlite_nothing"),
                              query,
                              RESULT_ERROR);
        D_TESTS_DB_CORE_OK(memory.enable_load_extension(true));
    }

    const db::DResult<void> missing =
        memory.load_extension("t_sqlite_no/such_lib");

    D_TESTS_DB_CORE_FAILS(missing, query, RESULT_ERROR);
    D_TESTS_DB_CORE_CHECK( (!missing) &&
                           (missing.error().m_message.find(
                                "load_extension: ") != std::string::npos) );

    // the test extension, where it was built
    if (extension.empty())
    {
        std::printf("  (no extension built)\n");

        return;
    }

    D_TESTS_DB_CORE_OK(memory.load_extension(extension));
    D_TESTS_DB_CORE_CHECK(d_tests_db_core::scalar(memory,
                                                  "SELECT d_tests_answer()") ==
                          42);
    D_TESTS_DB_CORE_FAILS(memory.load_extension(extension, "d_tests_no_init"),
                          query,
                          RESULT_ERROR);
    D_TESTS_DB_CORE_OK(
        memory.load_extension(extension, "d_tests_sqlite_extension_init"));
    D_TESTS_DB_CORE_CHECK(d_tests_db_core::scalar(memory,
                                                  "SELECT d_tests_named()") ==
                          7);

    // SQL's own switch, from 3.13.0
    if (library >= 3013000)
    {
        sqlite::DSqliteConnection other(":memory:");
        const std::string     sql = "SELECT load_extension('" + extension +
                                    "')";

        D_TESTS_DB_CORE_OK(other.connect());
        D_TESTS_DB_CORE_FAILS_ANY(other.execute(sql), query);
        D_TESTS_DB_CORE_OK(other.enable_load_extension(true));
        D_TESTS_DB_CORE_OK(other.execute(sql));
        D_TESTS_DB_CORE_CHECK(d_tests_db_core::scalar(
                                  other,
                                  "SELECT d_tests_answer()") == 42);
        D_TESTS_DB_CORE_OK(other.enable_load_extension(false));
        D_TESTS_DB_CORE_FAILS_ANY(other.execute(sql), query);
    }

    return;
}

/*
d_tests_sqlite_core_stubs
  Over a layer built without SQLite.
  Tests the following:
  - connect fails, a connection failure with D_DB_UNSUPPORTED, and leaves
    the connection in error
  - every operation then refuses, not connected, and so does a table's
  - there is no library to support anything
*/
void d_tests_sqlite_core_stubs(void)
{
    std::printf("over the stubs\n");

    sqlite::DSqliteConnection memory(":memory:");

    D_TESTS_DB_CORE_FAILS(memory.connect(), connection, D_DB_UNSUPPORTED);
    D_TESTS_DB_CORE_CHECK( (memory.get_state() ==
                            db::DConnectionState::error) &&
                           (!memory.is_connected()) );
    D_TESTS_DB_CORE_FAILS_ANY(memory.execute("SELECT 1"), connection);
    D_TESTS_DB_CORE_FAILS_ANY(memory.prepare("SELECT 1"), connection);
    D_TESTS_DB_CORE_CHECK( (!sqlite::DSqliteConnection::supports_wal())  &&
                           (!sqlite::DSqliteConnection::supports_cte())  &&
                           (!DSqliteConnection::supports_modern_sql())   &&
                           (!sqlite::DSqliteConnection::is_thread_safe()) );

    // a table on it
    sqlite::DSqliteTable<> notes(memory, std::string("notes"));

    D_TESTS_DB_CORE_CHECK(!notes.is_connected());
    D_TESTS_DB_CORE_FAILS_ANY(notes.refresh(), connection);
    D_TESTS_DB_CORE_FAILS_ANY(notes.create_table(), connection);

    return;
}

}  // namespace

/*
main
  Over SQLite, the shared checks on an in-memory database and SQLite's own
with files in the directory argv[1] names, "." when it is not given; over
the stubs, what the stubs report.
*/
int main(
    int    _argc,
    char** _argv
)
{
    const bool        stubs     =
        (db::face::DSqlite::library_version_number() == 0);
    const std::string directory = (_argc > 1) ? _argv[1] : ".";

    // over SQLite, or over the stubs
    if (stubs)
    {
        d_tests_sqlite_core_stubs();

        return d_tests_db_core::summary("built without SQLite");
    }

    sqlite::DSqliteConnection memory(":memory:");

    D_TESTS_DB_CORE_MUST(memory.connect());
    d_tests_db_core::queries(memory, g_dialect);
    d_tests_db_core::statements(memory, g_dialect);
    d_tests_db_core::transactions(memory);
    d_tests_db_core::errors(memory, g_dialect);
    d_tests_db_core::streams(memory, g_dialect);
    d_tests_db_core::async_operations(
        memory,
        g_dialect,
        []() -> sqlite::DSqliteConnection
        {
            return sqlite::DSqliteConnection(":memory:");
        },
        []() -> sqlite::DSqliteConnection
        {
            return sqlite::DSqliteConnection("/d_tests_no_such_directory/x.db");
        },
        true);
    d_tests_db_core::lifetimes<sqlite::DSqliteConnection>(
        []() { return sqlite::DSqliteConnection(":memory:"); });
    d_tests_db_core::tables<db::DDatabaseTable<sqlite::DSqliteConnection>>(
        memory,
        g_dialect,
        d_tests_db_core::table_abilities
        {
            db::face::DSqlite::library_version_number() >= 3025000,
            db::face::DSqlite::library_version_number() >= 3035000,
            db::face::DSqlite::library_version_number() >= 3031000
        });
    d_tests_sqlite_core_support(memory);
    d_tests_sqlite_core_opening(directory);
    d_tests_sqlite_core_settings(directory);
    d_tests_sqlite_core_schema(directory);
    d_tests_sqlite_core_bytes(directory);
    d_tests_sqlite_core_tables();

    return d_tests_db_core::summary(std::string("SQLite ") +
                                    db::face::DSqlite::library_version());
}

#else

/*
main
  Below C++17 core/db is absent, and there is nothing to test.
*/
int main(void)
{
    std::printf("core/db is absent below C++17\n");

    return 0;
}


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
