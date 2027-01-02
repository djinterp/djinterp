/*******************************************************************************
* djinterp [db]                                      neo4j_table_tests_cache.cpp
*
* The table's cache: rows, columns and cells, with no server behind them; and
* what is refused before one is asked.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_table_tests_cache.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_table_tests.hpp"  // corresponding header
// std
#include <cstddef>    // std::size_t
#include <stdexcept>  // std::out_of_range
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "../../../../../../inc/djinterp/modules/test/cpp/test_throws.hpp"  // D_TEST_EXPECT_THROWS_AS
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DValue;
namespace neo4j = db::neo4j;


//==============================================================================
// THE CACHE
//==============================================================================

/*
tests_neo4j_table_cells
  rows added, and read
  Tests the following:
  - a table made new: empty, stale, not dirty
  - a column added once, its place returned again
  - rows by the columns' order, a short one filled with nulls; by the columns'
    names, a column added for one there is not; and an empty one
  - cells by place and by name, a row's copy, the rows in a loop, and the
    columns' names and places
*/
bool
tests_neo4j_table_cells()
{
    neo4j::DNeo4jTable<> table;

    D_TEST_EXPECT( (table.empty())       &&
                   (table.size() == 0u)  &&
                   (table.rows() == 0u)  &&
                   (table.cols() == 0u) );
    D_TEST_EXPECT( (table.is_stale())   &&
                   (!table.is_dirty())  &&
                   (!table.is_connected()) );
    D_TEST_EXPECT( (table.add_column("name") == 0u)  &&
                   (table.add_column("born") == 1u)  &&
                   (table.add_column("name") == 0u) );
    D_TEST_EXPECT( (table.cols() == 2u) &&
                   (!table.is_dirty()) );

    D_TEST_EXPECT(table.insert_row({ DValue(std::string("Ada")),
                                     DValue(1815) }) == 0u);
    D_TEST_EXPECT(table.insert_row_by_name({ { "born", 1912 },
                                             { "email", 7 } }) == 1u);
    D_TEST_EXPECT(table.insert_row({ DValue(std::string("Grace")) }) == 2u);
    D_TEST_EXPECT(table.insert_row() == 3u);
    D_TEST_EXPECT( (table.rows() == 4u)  &&
                   (table.cols() == 3u)  &&
                   (table.is_dirty()) );

    D_TEST_EXPECT( (is_held(table.cell(0u,
                                       0u),
                            std::string("Ada")))  &&
                   (is_held(table.cell(0u,
                                       1u),
                            1815))                &&
                   (is_none(table.cell(0u,
                                       2u))) );
    D_TEST_EXPECT( (is_none(table.cell(1u,
                                       0u))) &&
                   (is_held(table.cell_by_name(1u,
                                               "email"),
                            7)) );
    D_TEST_EXPECT( (is_held(table.cell(2u,
                                       0u),
                            std::string("Grace"))) &&
                   (is_none(table.cell(2u,
                                       1u))) );
    D_TEST_EXPECT( (table.get_row(3u).size() == 3u) &&
                   (is_none(table.get_row(3u)[2])) );
    D_TEST_EXPECT( (table.at(1u).m_cells.size() == 3u)  &&
                   (table[1u].m_id.empty())             &&
                   (table.id(1u).empty()) );

    std::size_t rows = 0u;

    for (const neo4j::DNeo4jRow& row : table)
    {
        rows += (row.m_cells.size() == 3u) ? 1u : 0u;
    }

    D_TEST_EXPECT(rows == 4u);
    D_TESTS_NEO4J_TEXT(table.column_name(2u),
                       "email");
    D_TEST_EXPECT( (table.column_index("born").value_or(9u) == 1u) &&
                   (!table.column_index("no").has_value()) );
    D_TEST_EXPECT(table.column_names() == std::vector<std::string>{ "name",
                                                                    "born",
                                                                    "email" });

    return true;
}

/*
tests_neo4j_table_changes
  the cache changed
  Tests the following:
  - a cell given a value by its column's place and by its name
  - a row removed, and a column, by its place and by its name: those after it
    move up
  - every row removed, which is a change only where there was one
*/
bool
tests_neo4j_table_changes()
{
    neo4j::DNeo4jTable<> table;

    table.clear();
    D_TEST_EXPECT(!table.is_dirty());
    (void)table.insert_row_by_name({ { "a", 1 }, { "b", 2 }, { "c", 3 } });
    (void)table.insert_row_by_name({ { "a", 4 }, { "b", 5 }, { "c", 6 } });
    table.update_cell(0u,
                      1u,
                      DValue(std::string("two")));
    table.update_cell(1u,
                      "c",
                      DValue());
    D_TEST_EXPECT( (is_held(table.cell(0u,
                                       1u),
                            std::string("two"))) &&
                   (is_none(table.cell(1u,
                                       2u))) );
    table.remove_column(0u);
    D_TEST_EXPECT( (table.cols() == 2u)           &&
                   (is_held(table.cell(0u,
                                       0u),
                            std::string("two")))  &&
                   (is_held(table.cell(0u,
                                       1u),
                            3)) );
    table.remove_column("c");
    D_TEST_EXPECT( (table.cols() == 1u)                 &&
                   (table.at(1u).m_cells.size() == 1u)  &&
                   (is_held(table.cell(1u,
                                       0u),
                            5)) );
    table.remove_row(0u);
    D_TEST_EXPECT( (table.rows() == 1u) &&
                   (is_held(table.cell(0u,
                                       0u),
                            5)) );
    table.clear();
    D_TEST_EXPECT( (table.empty())       &&
                   (table.cols() == 1u)  &&
                   (table.is_dirty()) );

    return true;
}

/*
tests_neo4j_table_ends
  past the end
  Tests the following:
  - each member that takes a row, a column's place or a column's name breaks a
    precondition for one there is not: std::out_of_range, which names it
  - a row of more cells than there are columns does too
*/
bool
tests_neo4j_table_ends()
{
    neo4j::DNeo4jTable<> table;

    (void)table.insert_row_by_name({ { "a", 1 } });
    D_TEST_EXPECT_THROWS_AS((void)table.at(1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table[1u],
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table.id(1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table.get_row(1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table.cell(1u,
                                             0u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table.cell(0u,
                                             1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS((void)table.cell_by_name(1u,
                                                     "a"),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_WITH((void)table.cell_by_name(0u,
                                                       "b"),
                              "DNeo4jTable::cell_by_name: no column 'b'");
    D_TEST_EXPECT_THROWS_AS((void)table.column_name(1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS(table.remove_column(1u),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS(table.remove_column("b"),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS(table.update_cell(1u,
                                              0u,
                                              DValue()),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS(table.update_cell(0u,
                                              1u,
                                              DValue()),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_AS(table.update_cell(0u,
                                              "b",
                                              DValue()),
                            std::out_of_range);
    D_TEST_EXPECT_THROWS_WITH(table.remove_row(1u),
                              "DNeo4jTable::remove_row: no row 1");
    D_TEST_EXPECT_THROWS_AS((void)table.insert_row({ DValue(1), DValue(2) }),
                            std::out_of_range);
    D_TEST_EXPECT( (table.rows() == 1u)  &&
                   (table.cols() == 1u)  &&
                   (is_held(table.cell(0u,
                                       0u),
                            1)) );

    return true;
}

/*
tests_neo4j_table_moved
  a table moved
  Tests the following:
  - made from another, and assigned: rows, columns, query and settings go along,
    and the one moved from is as one made new
  - assigned to itself, it keeps all it holds; swapped, two trade
*/
bool
tests_neo4j_table_moved()
{
    neo4j::DNeo4jConnection db;
    neo4j::DNeo4jTable<>    first(db,
                                  "Person");

    (void)first.insert_row_by_name({ { "a", 1 } });
    first.set_where("n.a = $a",
                    { { "a", 1 } });
    first.set_order("n.a");
    first.set_limit(5u);
    first.set_offset(6u);
    first.set_detach(true);

    neo4j::DNeo4jTable<> second(std::move(first));

    D_TEST_EXPECT( (first.empty())               &&
                   (first.cols() == 0u)          &&
                   (!first.get_connection())     &&
                   (first.table_name().empty())  &&
                   (!first.is_dirty()) );
    D_TEST_EXPECT( (second.rows() == 1u)             &&
                   (second.get_connection() == &db)  &&
                   (second.is_dirty()) );
    D_TEST_EXPECT( (first.get_where().empty())  &&
                   (first.get_order().empty())  &&
                   (second.get_order() == "n.a") );
    first = std::move(second);

    neo4j::DNeo4jTable<>& self = first;

    first = std::move(self);
    D_TESTS_NEO4J_TEXT(first.table_name(),
                       "Person");
    D_TESTS_NEO4J_TEXT(first.get_where(),
                       "n.a = $a");
    D_TESTS_NEO4J_TEXT(first.get_order(),
                       "n.a");
    D_TEST_EXPECT( (first.get_limit().value_or(0u) == 5u)   &&
                   (first.get_offset().value_or(0u) == 6u)  &&
                   (first.is_detaching()) );
    D_TEST_EXPECT( (second.empty())                   &&
                   (!second.get_limit().has_value())  &&
                   (!second.is_detaching()) );
    first.swap(second);
    D_TEST_EXPECT( (second.rows() == 1u) &&
                   (first.empty()) );

    return true;
}

NS_INTERNAL

    /**
     * @brief Whether every member of a table that reaches the database fails
     *        alike, and none changes the cache.
     *
     * @param[in,out] _table  the table, which holds a row.
     * @param[in]     _kind   the failure's kind.
     * @param[in]     _code   its code.
     * @return whether each did.
     */
    static
    bool
    all_fail(
        neo4j::DNeo4jTable<>& _table,
        DFailureKind          _kind,
        int                   _code
    )
    {
        return ( (failed_as(_table.refresh(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.commit(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.fetch_schema(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.exists(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.row_count_remote(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.rename_table("x"),
                            _kind,
                            _code))  &&
                 (failed_as(_table.truncate_table(),
                            _kind,
                            _code))  &&
                 (failed_as(_table.drop_table(),
                            _kind,
                            _code))  &&
                 (_table.rows() == 1u) );
    }

NS_END  // internal

/*
tests_neo4j_table_unbound
  no connection
  Tests the following:
  - bound to none, and to one that is closed: each member that needs one returns
    a connection failure, and the cache is as it was
*/
bool
tests_neo4j_table_unbound()
{
    neo4j::DNeo4jTable<>    table;
    neo4j::DNeo4jConnection closed;

    (void)table.insert_row_by_name({ { "a", 1 } });
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::connection,
                                     0));
    table.set_connection(&closed);
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::connection,
                                     0));

    return true;
}

/*
tests_neo4j_table_texts_refused
  a NUL in a text
  Tests the following:
  - in the label, the predicate, the order or a column's name: each member that
    would send one refuses it, D_DB_INVALID_ARGUMENT, and nothing is sent
  - in the name a label is to be renamed to
*/
bool
tests_neo4j_table_texts_refused()
{
    const std::string    cut("a\0b",
                             3u);
    DNeo4jScript         script;
    neo4j::DNeo4jTable<> table(script.connection(),
                               cut);

    (void)table.insert_row_by_name({ { "a", 1 } });
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::query,
                                     D_DB_INVALID_ARGUMENT));
    table.set_table_name("Person");
    table.set_where(cut);
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::query,
                                     D_DB_INVALID_ARGUMENT));
    table.set_where("");
    table.set_order(cut);
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::query,
                                     D_DB_INVALID_ARGUMENT));
    table.set_order("");
    D_TEST_EXPECT(failed_as(table.rename_table(cut),
                            DFailureKind::query,
                            D_DB_INVALID_ARGUMENT));
    (void)table.add_column(cut);
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::query,
                                     D_DB_INVALID_ARGUMENT));
    table.remove_column(0u);
    D_TEST_EXPECT(internal::all_fail(table,
                                     DFailureKind::query,
                                     D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT(script.sent().empty());

    return true;
}

NS_END  // testing
NS_END  // djinterp
