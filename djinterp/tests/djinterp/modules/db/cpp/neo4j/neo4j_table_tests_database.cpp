/*******************************************************************************
* djinterp [db]                                   neo4j_table_tests_database.cpp
*
* The table and its database: what refresh and commit send, and what the cache
* holds then.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_table_tests_database.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_table_tests.hpp"  // corresponding header
// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                                 // re_std::int32_t


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DResult;
using db::DValue;
namespace neo4j = db::neo4j;


//==============================================================================
// SUPPORT
//==============================================================================

// D_TESTS_NEO4J_TWO
//   constant: what a server says of a query for two nodes.
#define D_TESTS_NEO4J_TWO                                                      \
    "SUCCESS {fields: ['i', 'p']}\n"                                           \
    "RECORD ['4:a:1', {name: 'Ada', born: 1815, day: D(-56270)}]\n"            \
    "RECORD ['4:a:2', {name: 'Alan', ok: true}]\n"                             \
    "SUCCESS {}\n"

// D_TESTS_NEO4J_OK
//   constant: what a server says of a BEGIN, a COMMIT or a ROLLBACK.
#define D_TESTS_NEO4J_OK "SUCCESS {}\n"

NS_INTERNAL

    /**
     * @brief Fills a table with the two nodes of D_TESTS_NEO4J_TWO.
     *
     * @param[in,out] _script  the server.
     * @param[in,out] _table   the table.
     * @return whether it was filled.
     */
    static
    bool
    read_two(
        DNeo4jScript&         _script,
        neo4j::DNeo4jTable<>& _table
    )
    {
        _script.say(D_TESTS_NEO4J_TWO);

        const DResult<void> read = _table.refresh();

        (void)_script.sent();

        return ( (read.has_value()) &&
                 (_table.rows() == 2u) );
    }

NS_END  // internal


//==============================================================================
// THE DATABASE
//==============================================================================

/*
tests_neo4j_table_refreshed
  the nodes read
  Tests the following:
  - every node of the label; and those a predicate, with a parameter, an order
    and a page select, each clause ended by a line, for a comment may end it
  - each node's id; its properties as cells of their own types, a date as text;
    null where it has none; a column for each property, by name
  - read again: the columns there keep their places, the new come after, and
    what the query leaves out is no row removed: a commit deletes none of it
  - a failure: the cache as it was, and stale; stale too once the order, the
    page's length or its start is another
*/
bool
tests_neo4j_table_refreshed()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Per`son");

    D_TEST_EXPECT(table.is_stale());
    script.say(D_TESTS_NEO4J_TWO);
    D_TEST_EXPECT(table.refresh().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'MATCH (n:`Per``son`) RETURN elementId(n), "
                       "properties(n)' {} {}\nPULL {n: 1000}\n");
    D_TEST_EXPECT( (!table.is_stale())  &&
                   (!table.is_dirty())  &&
                   (table.is_connected()) );
    D_TEST_EXPECT(
        table.column_names() == std::vector<std::string>{ "born", "day", "name",
                                                          "ok" });
    D_TEST_EXPECT( (table.rows() == 2u)       &&
                   (table.id(0u) == "4:a:1")  &&
                   (table.id(1u) == "4:a:2") );
    D_TEST_EXPECT( (is_held(table.cell(0u,
                                       0u),
                            static_cast<re_std::int64_t>(1815)))  &&
                   (is_held(table.cell(0u,
                                       1u),
                            std::string("1815-12-10")))           &&
                   (is_held(table.cell(0u,
                                       2u),
                            std::string("Ada")))                  &&
                   (is_none(table.cell(0u,
                                       3u))) );
    D_TEST_EXPECT( (is_none(table.cell(1u,
                                       0u))) &&
                   (is_held(table.cell(1u,
                                       3u),
                            true)) );

    // a query
    table.set_where("n.born > $year // since",
                    { { "year", 1800 } });
    D_TEST_EXPECT(table.is_stale());
    table.set_order("n.name");
    table.set_limit(2u);
    table.set_offset(1u);
    script.say("SUCCESS {fields: ['i', 'p']}\n"
               "RECORD ['4:a:3', {age: 7, name: 'Bea'}]\nSUCCESS {}\n");
    D_TEST_EXPECT(table.refresh().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'MATCH (n:`Per``son`) WHERE n.born > $year // "
                       "since\n"
                       "RETURN elementId(n), properties(n) ORDER BY n.name\n"
                       " SKIP 1 LIMIT 2' {year: 1800} {}\nPULL {n: 1000}\n");
    D_TEST_EXPECT(
        table.column_names() == std::vector<std::string>{ "born", "day", "name",
                                                          "ok", "age" });
    D_TEST_EXPECT( (table.rows() == 1u)                        &&
                   (is_held(table.cell(0u,
                                       4u),
                            static_cast<re_std::int64_t>(7)))  &&
                   (is_none(table.cell(0u,
                                       0u))) );
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (script.sent().empty()) );

    // refused
    table.update_cell(0u,
                      "age",
                      DValue(8));
    table.set_where("n.");
    script.say(D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(failed_as(table.refresh(),
                            DFailureKind::query,
                            D_NEO4J_ERROR_SECURITY_FORBIDDEN));
    D_TEST_EXPECT( (table.rows() == 1u)  &&
                   (is_held(table.cell(0u,
                                       4u),
                            8))          &&
                   (table.is_dirty())    &&
                   (table.is_stale()) );

    // of no node, a table with no rows
    table.set_where("");
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (table.refresh().has_value())  &&
                   (table.empty())                &&
                   (!table.is_dirty()) );

    // stale once any part of the query is another
    for (int part = 0; part < 3; ++part)
    {
        script.say(D_TESTS_NEO4J_DONE);
        D_TEST_EXPECT( (table.refresh().has_value()) &&
                       (!table.is_stale()) );

        if (part == 0)
        {
            table.set_order("n.age");
        }
        else if (part == 1)
        {
            table.set_limit(3u);
        }
        else
        {
            table.set_offset(4u);
        }

        D_TEST_EXPECT(table.is_stale());
    }

    return true;
}

/*
tests_neo4j_table_written
  a commit
  Tests the following:
  - one transaction: a node deleted, one changed, one created, in that order
  - a node is found by its id and all it was read with; what is set is what
    changed, null for a cell made null and for a column taken out; a new node
    has no null
  - the cache is then what the database holds, with the new node's id: a second
    commit has nothing to send, and a third finds the node by it, as one does of
    a table it was moved to, which reads by the same query
*/
bool
tests_neo4j_table_written()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    table.remove_row(1u);
    table.update_cell(0u,
                      "name",
                      DValue(std::string("Ada L.")));
    table.update_cell(0u,
                      "born",
                      DValue());
    table.remove_column("day");
    (void)table.insert_row_by_name(
        { { "name", std::string("Bea") }, { "born", DValue() }, { "age", 7 } });
    script.say(D_TESTS_NEO4J_OK
               D_TESTS_NEO4J_ONE("'4:a:2'")
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:1', {name: 'Ada L.'}, 0]\n"
               "SUCCESS {}\n"
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:9', {name: 'Bea', age: 7}, 1]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);

    const DResult<void> written = table.commit();

    D_TEST_EXPECT(written.has_value());
    D_TESTS_NEO4J_TEXT(
        script.sent(),
        "BEGIN {}\n"
        "RUN 'UNWIND $rows AS row MATCH (n:`Person`) WHERE elementId(n) = "
        "row.id SET n += {} WITH n, row WHERE size(keys(n)) = row.size AND "
        "all(k IN keys(row.was) WHERE n[k] = row.was[k]) DELETE n RETURN "
        "row.id' {rows: [{id: '4:a:2', size: 2, was: {name: 'Alan', ok: "
        "true}}]} {}\n"
        "PULL {n: 1000}\n"
        "RUN 'UNWIND $rows AS row MATCH (n:`Person`) WHERE elementId(n) = "
        "row.id SET n += {} WITH n, row WHERE size(keys(n)) = row.size AND "
        "all(k IN keys(row.was) WHERE n[k] = row.was[k]) SET n += row.set "
        "RETURN elementId(n), properties(n), row.i' {rows: [{id: '4:a:1', "
        "size: 3, was: {name: 'Ada', born: 1815, day: D(-56270)}, i: 0, set: "
        "{born: null, name: 'Ada L.', day: null}}]} {}\n"
        "PULL {n: 1000}\n"
        "RUN 'UNWIND $rows AS row CREATE (n:`Person`) SET n = row.set RETURN "
        "elementId(n), properties(n), row.i' {rows: [{i: 1, set: {name: 'Bea', "
        "age: 7}}]} {}\nPULL {n: 1000}\nCOMMIT\n");
    D_TEST_EXPECT( (!table.is_dirty()) &&
                   (table.rows() == 2u) );
    D_TEST_EXPECT( (table.id(0u) == "4:a:1") &&
                   (table.id(1u) == "4:a:9") );
    D_TEST_EXPECT( (is_none(table.cell_by_name(0u,
                                               "born"))) &&
                   (is_held(table.cell_by_name(1u,
                                               "age"),
                            static_cast<re_std::int64_t>(7))) );
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (script.sent().empty()) );

    // what was written is what is found next
    table.update_cell(1u,
                      "age",
                      DValue(8));
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:9', {name: 'Bea', age: 8}, 1]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(table.commit().has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "{id: '4:a:9', size: 2, was: {name: 'Bea', age: 7}, i: "
                       "1, set: {age: 8}}"));

    // and by a table it is moved to
    table.set_where("n.born > $y",
                    { { "y", 1 } });

    neo4j::DNeo4jTable<> moved(std::move(table));

    moved.update_cell(1u,
                      "age",
                      DValue(9));
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:9', {name: 'Bea', age: 9}, 1]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(moved.commit().has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "{id: '4:a:9', size: 2, was: {name: 'Bea', age: 8}, i: "
                       "1, set: {age: 9}}"));

    // a property whose column is gone, a node's first one
    moved.remove_column("name");
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:1', {}, 0]\n"
               "RECORD ['4:a:9', {age: 9}, 1]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(moved.commit().has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "was: {name: 'Bea', age: 9}, i: 1, set: {name: null}}"));
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (moved.refresh().has_value()) &&
                   (says(script.sent(),
                         "{y: 1}")) );

    return true;
}

/*
tests_neo4j_table_unchanged
  nothing to write
  Tests the following:
  - a table as it was read; a cell set to what it was, an int32 for the INTEGER
    it is, a date to its own text; a column with nothing in it; a row added and
    taken away: nothing is sent, and the table is no longer dirty
*/
bool
tests_neo4j_table_unchanged()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    D_TEST_EXPECT(table.commit().has_value());
    table.update_cell(0u,
                      "born",
                      DValue(static_cast<re_std::int32_t>(1815)));
    table.update_cell(0u,
                      "day",
                      DValue(std::string("1815-12-10")));
    table.update_cell(1u,
                      "born",
                      DValue());
    (void)table.add_column("nothing");
    (void)table.insert_row();
    table.remove_row(2u);
    D_TEST_EXPECT(table.is_dirty());
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (!table.is_dirty()) );
    D_TEST_EXPECT(script.sent().empty());

    return true;
}

/*
tests_neo4j_table_dirty
  what makes the table dirty
  Tests the following:
  - each kind of change by itself, on a table as it was read; a refresh takes it
    back
  - a column added is no change: nothing is written for it
*/
bool
tests_neo4j_table_dirty()
{
    using table_type = neo4j::DNeo4jTable<>;

    const std::function<void(table_type&)> changes[] =
    {
        [](table_type& _in)
        {
            _in.update_cell(0u,
                            0u,
                            DValue(1));
        },
        [](table_type& _in)
        {
            (void)_in.insert_row();
        },
        [](table_type& _in)
        {
            _in.remove_row(1u);
        },
        [](table_type& _in)
        {
            _in.remove_column(0u);
        },
        [](table_type& _in)
        {
            _in.clear();
        }
    };

    DNeo4jScript script;
    table_type   table(script.connection(),
                       "Person");

    for (const auto& change : changes)
    {
        D_TEST_REQUIRE(internal::read_two(script,
                                          table));
        D_TEST_EXPECT(!table.is_dirty());
        change(table);
        D_TEST_EXPECT(table.is_dirty());
    }

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    (void)table.add_column("new");
    D_TEST_EXPECT( (!table.is_dirty())           &&
                   (table.commit().has_value())  &&
                   (script.sent().empty()) );

    return true;
}

/*
tests_neo4j_table_conflict
  another session's change
  Tests the following:
  - a node changed that is not found as it was read, and one deleted: a query
    failure, D_DB_NOT_FOUND, that says how many; the transaction rolled back
  - the cache is as it was before the commit, and still dirty
*/
bool
tests_neo4j_table_conflict()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    table.update_cell(0u,
                      "born",
                      DValue(1816));
    table.update_cell(1u,
                      "born",
                      DValue(1912));
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:2', {name: 'Alan', born: 1912, ok: true}, 1]\n"
               "SUCCESS {}\n"
               D_TESTS_NEO4J_OK);

    const DResult<void> changed = table.commit();

    D_TEST_EXPECT(failed_as(changed,
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT( (!changed) &&
                   (says(changed.error().m_message,
                         "1 node(s)")) );
    D_TEST_EXPECT(says(script.sent(),
                       "ROLLBACK"));
    D_TEST_EXPECT( (table.is_dirty())  &&
                   (is_held(table.cell(0u,
                                       0u),
                            1816))     &&
                   (!script.connection().in_transaction()) );

    table.clear();
    script.say(D_TESTS_NEO4J_OK D_TESTS_NEO4J_DONE D_TESTS_NEO4J_OK);

    const DResult<void> deleted = table.commit();

    D_TEST_EXPECT(failed_as(deleted,
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT( (!deleted) &&
                   (says(deleted.error().m_message,
                         "2 node(s)")) );
    D_TEST_EXPECT(says(script.sent(),
                       "ROLLBACK"));

    return true;
}

/*
tests_neo4j_table_refused
  a write the server refuses
  Tests the following:
  - a statement refused, in the server's words; a transaction that cannot begin,
    and one that cannot end: nothing is taken as written
*/
bool
tests_neo4j_table_refused()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    table.update_cell(0u,
                      "born",
                      DValue(1816));
    script.say(D_TESTS_NEO4J_OK D_TESTS_NEO4J_REFUSED);

    const DResult<void> refused = table.commit();

    D_TEST_EXPECT(failed_as(refused,
                            DFailureKind::query,
                            D_NEO4J_ERROR_SECURITY_FORBIDDEN));
    D_TEST_EXPECT( (!refused) &&
                   (says(refused.error().m_message,
                         "Neo4j commit: not for you")) );
    D_TEST_EXPECT( (!script.connection().in_transaction()) &&
                   (table.is_dirty()) );
    (void)script.sent();

    // not begun
    script.say("FAILURE {neo4j_code: 'Neo.ClientError.Security.Forbidden', "
               "message: 'not for you'}\nSUCCESS {}\n");

    const DResult<void> unbegun = table.commit();

    D_TEST_EXPECT( (!unbegun) &&
                   (unbegun.error().m_kind == DFailureKind::transaction) );
    D_TEST_EXPECT( (!says(script.sent(),
                          "RUN")) &&
                   (table.is_dirty()) );

    // not ended
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:1', {name: 'Ada', born: 1816, day: D(-56270)}, "
               "0]\n"
               "SUCCESS {}\n"
               "FAILURE {neo4j_code: "
               "'Neo.TransientError.Transaction.DeadlockDetected', message: "
               "'again'}\nSUCCESS {}\n");

    const DResult<void> unended = table.commit();

    D_TEST_EXPECT( (!unended)                                             &&
                   (unended.error().m_kind == DFailureKind::transaction)  &&
                   (says(unended.error().m_message,
                         "again")) );
    D_TEST_EXPECT( (table.is_dirty()) &&
                   (!script.connection().in_transaction()) );

    return true;
}

/*
tests_neo4j_table_answers
  an answer that is not what was asked for
  Tests the following:
  - to refresh: a record of one column, an id that is no text and one that is
    empty, properties that are no map
  - to commit: a row past the cache's, one below 0, one that is no number
  - each is D_DB_MISMATCH, and the cache as it was
*/
bool
tests_neo4j_table_answers()
{
    const char* const answers[] =
        { "SUCCESS {fields: ['i']}\nRECORD ['4:a:1']\n",
          "SUCCESS {fields: ['i', 'p']}\nRECORD [1, {}]\n",
          "SUCCESS {fields: ['i', 'p']}\nRECORD ['', {}]\n",
          "SUCCESS {fields: ['i', 'p']}\nRECORD ['4:a:1', [1, 2]]\n" };
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    table.update_cell(1u,
                      "born",
                      DValue(1912));

    for (const std::string answer : answers)
    {
        script.say(answer + "SUCCESS {}\n");
        D_TEST_EXPECT(failed_as(table.refresh(),
                                DFailureKind::query,
                                D_DB_MISMATCH));
        D_TEST_EXPECT( (table.rows() == 2u)  &&
                       (table.is_dirty())    &&
                       (table.id(0u) == "4:a:1") );
    }

    for (const char* const row : { "2", "-1", "'1'" })
    {
        script.say(std::string(D_TESTS_NEO4J_OK
                               "SUCCESS {fields: ['i', 'p', 'r']}\n"
                               "RECORD ['4:a:2', {name: 'Alan', born: 1912}, "
                               "") + row +
                   "]\nSUCCESS {}\n"
                   D_TESTS_NEO4J_OK);
        D_TEST_EXPECT(failed_as(table.commit(),
                                DFailureKind::query,
                                D_DB_MISMATCH));
        D_TEST_EXPECT( (table.rows() == 2u)  &&
                       (table.is_dirty())    &&
                       (!script.connection().in_transaction()) );
    }

    return true;
}

/*
tests_neo4j_table_in_transaction
  a commit in the program's transaction
  Tests the following:
  - nothing begun and nothing ended: the program does both
  - a write refused: the program's transaction has failed
*/
bool
tests_neo4j_table_in_transaction()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    script.say(D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(script.connection().begin_transaction().has_value());
    (void)script.sent();
    table.update_cell(0u,
                      "born",
                      DValue(1816));
    script.say("SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:1', {name: 'Ada', born: 1816, day: D(-56270)}, "
               "0]\nSUCCESS {}\n");
    D_TEST_EXPECT(table.commit().has_value());

    const std::string sent = script.sent();

    D_TEST_EXPECT( (!says(sent,
                          "BEGIN"))   &&
                   (!says(sent,
                          "COMMIT"))  &&
                   (script.connection().in_transaction()) );
    table.update_cell(0u,
                      "born",
                      DValue(1817));
    script.say(D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(failed_as(table.commit(),
                            DFailureKind::query,
                            D_NEO4J_ERROR_SECURITY_FORBIDDEN));
    D_TEST_EXPECT( (script.connection().in_failed_transaction()) &&
                   (table.is_dirty()) );

    return true;
}

/*
tests_neo4j_table_nan
  a NaN read
  Tests the following:
  - a NaN and a list with one are left out of what a node is found by, a list
    with none is not, and the count of its properties holds it to them all
  - one unchanged is not written
*/
bool
tests_neo4j_table_nan()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    // {a: NaN, b: [1.0, NaN], c: 1, d: [2], e: [NaN]}, as Bolt has it
    script.say("SUCCESS {fields: ['i', 'p']}\n");
    ::d_tests_neo4j_say_bytes(
        &script.server(),
        "00 3D B1 71 92 85 34 3A 61 3A 31 A5 81 61 C1 7F F8 00 00 00 00 00 00 "
        "81 62 92 C1 3F F0 00 00 00 00 00 00 C1 7F F8 00 00 00 00 00 00 81 63 "
        "01 81 64 91 02 81 65 91 C1 7F F8 00 00 00 00 00 00 00 00");
    script.say("SUCCESS {}\n");
    D_TEST_REQUIRE( (table.refresh().has_value()) &&
                    (table.rows() == 1u) );
    (void)script.sent();
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (script.sent().empty()) );
    table.update_cell(0u,
                      "c",
                      DValue(2));
    script.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:a:1', {c: 2}, 0]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(table.commit().has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "{id: '4:a:1', size: 5, was: {c: 1, d: [2]}, i: 0, set: "
                       "{c: 2}}"));

    return true;
}

/*
tests_neo4j_table_batches
  more rows than one statement takes
  Tests the following:
  - 1001 new nodes: two statements in one transaction, and an id for each
*/
bool
tests_neo4j_table_batches()
{
    const std::size_t    rows = 1001u;
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");
    std::string          answers(D_TESTS_NEO4J_OK
                                 "SUCCESS {fields: ['i', 'p', 'r']}\n");

    for (std::size_t i = 0u; i < rows; ++i)
    {
        const std::string n = std::to_string(i);

        (void)table.insert_row_by_name({ { "n",
                                           static_cast<re_std::int64_t>(i) } });
        answers += "RECORD ['4:a:" + n + "', {n: " + n + "}, " + n + "]\n";
        answers += (i == 999u) ? "SUCCESS {}\n"
                                 "SUCCESS {fields: ['i', 'p', 'r']}\n"
                               : "";
    }

    D_TEST_EXPECT(script.connection().set_fetch_size(0).has_value());
    script.say(answers + "SUCCESS {}\n" D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(table.commit().has_value());

    const std::string sent = script.sent();
    std::size_t       runs = 0u;

    for (std::size_t at = sent.find("RUN '");
         at != std::string::npos;
         at = sent.find("RUN '",
                        at + 1u))
    {
        ++runs;
    }

    D_TEST_EXPECT( (runs == 2u) &&
                   (says(sent,
                         "{rows: [{i: 1000, set: {n: 1000}}]}")) );
    D_TEST_EXPECT( (table.id(0u) == "4:a:0")        &&
                   (table.id(1000u) == "4:a:1000")  &&
                   (!table.is_dirty()) );

    return true;
}

/*
tests_neo4j_table_label
  the label itself
  Tests the following:
  - whether a node has it; how many the predicate selects; a column for each
    property the label's nodes have
  - renamed: the table is the new label's
  - every node deleted, refused where one has relationships, unless they go too;
    a commit then has nothing to write
  - dropped: its constraints, its indexes, then its nodes; refused inside a
    transaction, with nothing sent
*/
bool
tests_neo4j_table_label()
{
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               "Person");

    script.say(D_TESTS_NEO4J_ONE("1") D_TESTS_NEO4J_ONE("42"));
    D_TEST_EXPECT(table.exists().value_or(false));
    (void)script.sent();
    table.set_where("n.a > $a",
                    { { "a", 1 } });
    table.set_limit(1u);
    D_TEST_EXPECT(table.row_count_remote().value_or(-1) == 42);
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'MATCH (n:`Person`) WHERE n.a > $a\n"
                       "RETURN count(n)' {a: 1} {}\nPULL {n: 1000}\n");
    script.say("SUCCESS {fields: ['k']}\n"
               "RECORD ['b']\nRECORD ['a']\nSUCCESS {}\n");
    (void)table.add_column("a");
    D_TEST_EXPECT(table.fetch_schema().has_value());
    D_TEST_EXPECT(table.column_names() == std::vector<std::string>{ "a", "b" });
    (void)script.sent();

    script.say(D_TESTS_NEO4J_REFUSED D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(!table.rename_table("New`one"));
    D_TESTS_NEO4J_TEXT(table.table_name(),
                       "Person");
    (void)script.sent();
    D_TEST_EXPECT(table.rename_table("New`one").has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'MATCH (n:`Person`) SET n:`New``one` REMOVE "
                       "n:`Person`' {} {}\nPULL {n: 1000}\n");
    D_TESTS_NEO4J_TEXT(table.table_name(),
                       "New`one");
    table.set_table_name("Person");

    // emptied
    D_TEST_REQUIRE(internal::read_two(script,
                                      table));
    table.remove_row(0u);
    script.say(D_TESTS_NEO4J_REFUSED D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (!table.truncate_table())  &&
                   (table.rows() == 1u)       &&
                   (table.is_dirty()) );
    (void)script.sent();
    D_TEST_EXPECT( (table.truncate_table().has_value())  &&
                   (table.empty())                       &&
                   (!table.is_dirty()) );
    D_TEST_EXPECT(says(script.sent(),
                       "RUN 'MATCH (n:`Person`) DELETE n' {}"));
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (script.sent().empty()) );
    script.say(D_TESTS_NEO4J_REFUSED D_TESTS_NEO4J_ONE("0"));
    table.set_detach(true);
    D_TEST_EXPECT( (table.is_detaching()) &&
                   (failed_as(table.truncate_table(),
                              DFailureKind::query,
                              D_NEO4J_ERROR_SECURITY_FORBIDDEN)) );
    (void)script.sent();
    D_TEST_EXPECT(table.truncate_table().has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "DETACH DELETE n"));

    // dropped
    script.say("SUCCESS {fields: ['name']}\n"
               "RECORD ['c1']\nRECORD ['c2']\nSUCCESS {}\n"
               D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_DONE
               "SUCCESS {fields: ['name']}\nRECORD ['i1']\nSUCCESS {}\n"
               D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_ONE("0"));
    D_TEST_EXPECT(table.drop_table().has_value());

    const std::string sent = script.sent();

    D_TEST_EXPECT( (says(sent,
                         "DROP CONSTRAINT `c1`"))  &&
                   (says(sent,
                         "DROP CONSTRAINT `c2`"))  &&
                   (says(sent,
                         "DROP INDEX `i1`")) );
    D_TEST_EXPECT(sent.find("DETACH DELETE") > sent.find("DROP INDEX"));

    // stopped by each step that fails
    script.say(D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(!table.drop_table());
    script.say(D_TESTS_NEO4J_ONE("'c'") D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(!table.drop_table());
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(!table.drop_table());
    script.say(D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_ONE("'i'")
               D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(!table.drop_table());
    (void)script.sent();

    script.say(D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(script.connection().begin_transaction().has_value());
    (void)script.sent();
    D_TEST_EXPECT(failed_as(table.drop_table(),
                            DFailureKind::transaction,
                            D_DB_UNSUPPORTED));
    D_TEST_EXPECT(script.sent().empty());

    return true;
}

/*
tests_neo4j_table_rebound
  another connection, another label
  Tests the following:
  - the rows read from one are new to the other: a commit creates each
  - bound to the same place again, they are new there too
*/
bool
tests_neo4j_table_rebound()
{
    DNeo4jScript         first;
    DNeo4jScript         second;
    neo4j::DNeo4jTable<> table(first.connection(),
                               "Person");

    D_TEST_REQUIRE(internal::read_two(first,
                                      table));
    table.set_connection(&second.connection());
    D_TEST_EXPECT( (table.id(0u).empty())  &&
                   (table.is_dirty())      &&
                   (table.is_stale())      &&
                   (table.get_connection() == &second.connection()) );
    second.say(D_TESTS_NEO4J_OK
               "SUCCESS {fields: ['i', 'p', 'r']}\n"
               "RECORD ['4:b:1', {name: 'Ada', born: 1815, day: '1815-12-10'}, "
               "0]\nRECORD ['4:b:2', {name: 'Alan', ok: true}, 1]\nSUCCESS {}\n"
               D_TESTS_NEO4J_OK);
    D_TEST_EXPECT(table.commit().has_value());
    D_TESTS_NEO4J_TEXT(second.sent(),
                       "BEGIN {}\n"
                       "RUN 'UNWIND $rows AS row CREATE (n:`Person`) SET n = "
                       "row.set RETURN elementId(n), properties(n), row.i' "
                       "{rows: [{i: 0, set: {born: 1815, day: '1815-12-10', "
                       "name: 'Ada'}}, {i: 1, set: {name: 'Alan', ok: true}}]} "
                       "{}\nPULL {n: 1000}\nCOMMIT\n");
    D_TEST_EXPECT( (table.id(1u) == "4:b:2") &&
                   (first.sent().empty()) );
    table.set_table_name("People");
    D_TEST_EXPECT( (table.id(1u).empty()) &&
                   (table.is_dirty()) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
