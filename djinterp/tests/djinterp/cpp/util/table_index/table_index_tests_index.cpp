/*******************************************************************************
* djinterp [utility]                                 table_index_tests_index.cpp
*
* The table_index suite: every test. The table is a vector of rows, and the
* answers are held to a scan of it.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/util/table_index/table_index_tests_index.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./table_index_tests.hpp"  // corresponding header

// std
#include <algorithm>    // std::sort
#include <cstddef>      // std::ptrdiff_t, std::size_t
#include <string>       // std::string, std::to_string
#include <tuple>        // std::get, std::tuple
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/util/table_index.hpp"  // table_index


NS_DJINTERP
NS_TESTING

// DRowTable
//   struct: the least a table_index asks of a table, over a vector of rows
// whose first column is a name and whose second is a number.
struct DRowTable
{
    using row_type = std::tuple<std::string, int>;

    std::vector<row_type> rows;

    /**
     * @brief Counts the rows.
     *
     * @return how many.
     */
    std::size_t size() const
    {
        return rows.size();
    }

    /**
     * @brief Gives what the offsets subscript.
     *
     * @return the rows.
     */
    std::vector<row_type>& container()
    {
        return rows;
    }

    /**
     * @brief Gives the start of a walk.
     *
     * @return the first row.
     */
    std::vector<row_type>::iterator begin()
    {
        return rows.begin();
    }

    /**
     * @brief Gives the end of a walk.
     *
     * @return one past the last row.
     */
    std::vector<row_type>::iterator end()
    {
        return rows.end();
    }
};

/**
 * @brief The rows that have a number, by reading every one.
 *
 * @param[in] _table   the table.
 * @param[in] _number  the number.
 * @return their offsets, the least first.
 */
static
std::vector<std::size_t>
rows_with(
    const DRowTable& _table,
    int              _number
)
{
    std::vector<std::size_t> found;

    for (std::size_t i = 0; i < _table.rows.size(); ++i)
    {
        if (std::get<1>(_table.rows[i]) == _number)
        {
            found.push_back(i);
        }
    }

    return found;
}

/**
 * @brief Whether a non-unique index over the numbers answers as the table does.
 *
 * @param[in] _index  the index.
 * @param[in] _table  the table.
 * @param[in] _past   one past the largest number asked for.
 * @return true if it does, for every number from -1.
 */
template<typename Index>
static
bool
agrees(
    const Index&     _index,
    const DRowTable& _table,
    int              _past
)
{
    for (int number = -1; number < _past; ++number)
    {
        const std::vector<std::size_t> rows  = rows_with(_table,
                                                         number);
        std::vector<std::size_t>       found = _index.find_all(number);

        std::sort(found.begin(),
                  found.end());

        if ( (found != rows) ||
             (_index.contains(number) == rows.empty()) )
        {
            return false;
        }

        // the first of them, where there is one
        if (_index.find_first(number) !=
                ((rows.empty()) ? static_cast<std::size_t>(-1)
                                : rows.front()))
        {
            return false;
        }
    }

    return ( (_index.size() == _table.size()) &&
             (_index.empty() == _table.rows.empty()) );
}

/*
tests_table_index_find
  Tests the following:
  - over 60 rows of 7 numbers, and over none, each non-unique form finds every
    row that has a number and none that has not, and the first of them
  - each unique form finds the one row that has a name
  - a value that no row has gives size_type(-1)
*/
bool
tests_table_index_find()
{
    const std::size_t none = static_cast<std::size_t>(-1);
    DRowTable         table;

    D_TEST_EXPECT(agrees(make_linear_index<1>(table),
                         table,
                         3));
    D_TEST_EXPECT(agrees(make_sorted_index<1>(table),
                         table,
                         3));
    D_TEST_EXPECT(agrees(make_hashed_index<1>(table),
                         table,
                         3));

    for (int i = 0; i < 60; ++i)
    {
        table.rows.emplace_back("row " + std::to_string(i),
                                (i * 5) % 7);
    }

    const auto linear = make_linear_index<1>(table);
    const auto sorted = make_sorted_index<1>(table);
    const auto hashed = make_hashed_index<1>(table);

    D_TEST_EXPECT(agrees(linear,
                         table,
                         9));
    D_TEST_EXPECT(agrees(sorted,
                         table,
                         9));
    D_TEST_EXPECT(agrees(hashed,
                         table,
                         9));

    for (int number = 0; number < 7; ++number)
    {
        const std::size_t first = rows_with(table,
                                            number).front();

        D_TEST_EXPECT( (linear.find_first(number) == first)  &&
                       (sorted.find_first(number) == first)  &&
                       (hashed.find_first(number) == first) );
    }

    D_TEST_EXPECT( (linear.find_first(7) == none)  &&
                   (sorted.find_first(7) == none)  &&
                   (hashed.find_first(7) == none) );

    const auto sorted_names = make_unique_sorted_index<0>(table);
    const auto hashed_names = make_unique_hashed_index<0>(table);

    for (std::size_t i = 0; i < table.rows.size(); ++i)
    {
        const std::string& name = std::get<0>(table.rows[i]);

        D_TEST_EXPECT( (sorted_names.find(name) == i) &&
                       (hashed_names.find(name) == i) );
    }

    D_TEST_EXPECT( (sorted_names.find("row 60") == none) &&
                   (hashed_names.find("row 60") == none) );
    D_TEST_EXPECT( (sorted_names.contains("row 59"))   &&
                   (hashed_names.contains("row 59"))   &&
                   (!sorted_names.contains("row 60"))  &&
                   (!hashed_names.contains("row 60")) );
    D_TEST_EXPECT( (sorted_names.size() == 60) &&
                   (hashed_names.size() == 60) );

    return true;
}

/*
tests_table_index_types
  Tests the following:
  - the traits know the tags, with const and a reference about them or not, and
    nothing else
  - each factory makes the form its name says, over the column it is given
  - a table_index given no tags is sorted and not unique
*/
bool
tests_table_index_types()
{
    DRowTable table;

    D_TEST_EXPECT( (is_index_strategy_v<linear_index_strategy>)         &&
                   (is_index_strategy_v<const sorted_index_strategy&>)  &&
                   (is_index_strategy_v<hashed_index_strategy>)         &&
                   (!is_index_strategy_v<unique_index>) );
    D_TEST_EXPECT( (is_index_uniqueness_v<unique_index>)             &&
                   (is_index_uniqueness_v<const non_unique_index&>)  &&
                   (!is_index_uniqueness_v<int>) );

    D_TEST_EXPECT((std::is_same<decltype(make_linear_index<1>(table)),
                                table_index<DRowTable, 1,
                                            linear_index_strategy,
                                            non_unique_index>>::value));
    D_TEST_EXPECT((std::is_same<decltype(make_sorted_index<1>(table)),
                                table_index<DRowTable, 1>>::value));
    D_TEST_EXPECT((std::is_same<decltype(make_unique_sorted_index<0>(table)),
                                table_index<DRowTable, 0,
                                            sorted_index_strategy,
                                            unique_index>>::value));
    D_TEST_EXPECT((std::is_same<decltype(make_hashed_index<1>(table)),
                                table_index<DRowTable, 1,
                                            hashed_index_strategy,
                                            non_unique_index>>::value));
    D_TEST_EXPECT((std::is_same<decltype(make_unique_hashed_index<0>(table)),
                                table_index<DRowTable, 0,
                                            hashed_index_strategy,
                                            unique_index>>::value));
    D_TEST_EXPECT((std::is_same<table_index<DRowTable, 0>::column_type,
                                std::string>::value));

    return true;
}

/*
tests_table_index_hooks
  Tests the following:
  - through 600 changes to a table, a row added at its end, one removed from
    anywhere and one given another number, each non-unique form that is told of
    the change answers as the table does
  - the first row that has a number is the same in all three, and the table's
  - the table grows, shrinks to nothing and grows again meanwhile
*/
bool
tests_table_index_hooks()
{
    DRowTable table;
    auto      linear = make_linear_index<1>(table);
    auto      sorted = make_sorted_index<1>(table);
    auto      hashed = make_hashed_index<1>(table);
    unsigned  state  = 12345u;

    // a step of a linear congruential generator, its low bits left out
    const auto next = [&state](std::size_t _past) -> std::size_t
    {
        state = (state * 1103515245u) + 12345u;

        return static_cast<std::size_t>((state >> 16) & 0x7FFFu) % _past;
    };

    for (std::size_t step = 0; step < 600; ++step)
    {
        // a phase that mostly grows, and one that mostly shrinks
        const bool        grows = ((step / 100) % 2) == 0;
        const std::size_t what  = next(8);

        if ( (table.rows.empty()) ||
             (what < ((grows) ? 4u : 1u)) )
        {
            table.rows.emplace_back("row",
                                    static_cast<int>(next(6)));
            linear.on_insert(table.size() - 1);
            sorted.on_insert(table.size() - 1);
            hashed.on_insert(table.size() - 1);
        }
        else if (what < ((grows) ? 5u : 6u))
        {
            const std::size_t at = next(table.size());

            table.rows.erase(table.rows.begin() +
                             static_cast<std::ptrdiff_t>(at));
            linear.on_erase(at);
            sorted.on_erase(at);
            hashed.on_erase(at);
        }
        else
        {
            const std::size_t at = next(table.size());

            std::get<1>(table.rows[at]) = static_cast<int>(next(6));
            linear.on_modify(at);
            sorted.on_modify(at);
            hashed.on_modify(at);
        }

        D_TEST_REQUIRE(agrees(linear,
                              table,
                              7));
        D_TEST_REQUIRE(agrees(sorted,
                              table,
                              7));
        D_TEST_REQUIRE(agrees(hashed,
                              table,
                              7));
    }

    // a change no hook describes, and then the whole again
    table.rows.assign(5,
                      std::make_tuple(std::string("same"), 2));
    linear.rebuild();
    sorted.rebuild();
    hashed.rebuild();

    D_TEST_EXPECT( (agrees(linear,
                           table,
                           7))  &&
                   (agrees(sorted,
                           table,
                           7))  &&
                   (agrees(hashed,
                           table,
                           7)) );

    return true;
}

/**
 * @brief Checks one unique form, over the names.
 *
 * @param[in] _index  the index.
 * @param[in] _table  the table it is over, which the check changes.
 * @return true if every check passed, else false.
 */
template<typename Index>
static
bool
refuses(
    Index&     _index,
    DRowTable& _table
)
{
    const std::size_t none = static_cast<std::size_t>(-1);

    _table.rows = { { "a", 0 }, { "b", 0 }, { "c", 0 } };

    D_TEST_REQUIRE(_index.rebuild() == 0);

    // a name that is there is refused, and a new one taken
    _table.rows.emplace_back("b",
                             0);

    D_TEST_EXPECT(!_index.on_insert(3));
    D_TEST_EXPECT( (_index.find("b") == 1) &&
                   (_index.size() == 3) );

    std::get<0>(_table.rows[3]) = "d";

    D_TEST_EXPECT(_index.on_insert(3));
    D_TEST_EXPECT(_index.find("d") == 3);

    // a row that goes, and those after it
    _table.rows.erase(_table.rows.begin());
    _index.on_erase(0);

    D_TEST_EXPECT( (_index.find("a") == none)  &&
                   (_index.find("b") == 0)     &&
                   (_index.find("d") == 2) );

    // another name, and then one that is taken
    std::get<0>(_table.rows[2]) = "e";

    D_TEST_EXPECT(_index.on_modify(2));
    D_TEST_EXPECT( (_index.find("d") == none) &&
                   (_index.find("e") == 2) );

    std::get<0>(_table.rows[2]) = "b";

    D_TEST_EXPECT(!_index.on_modify(2));
    D_TEST_EXPECT( (_index.find("b") == 0)  &&
                   (_index.size() == 2)     &&
                   (!_index.empty()) );

    D_TEST_EXPECT(_index.rebuild() == 1);

    // enough rows that no sort keeps their order by chance
    _table.rows.clear();

    for (int i = 0; i < 200; ++i)
    {
        _table.rows.emplace_back(std::to_string(i % 5),
                                 i);
    }

    D_TEST_EXPECT(_index.rebuild() == 195);

    for (std::size_t i = 0; i < 5; ++i)
    {
        D_TEST_EXPECT(_index.find(std::to_string(i)) == i);
    }

    return true;
}

/*
tests_table_index_unique
  Tests the following, of each unique form:
  - a row whose name the index has is refused, and the index is as it was
  - a row removed takes its name with it and lowers those after it
  - a row given a name that another has is refused, and is in the index no more
  - rebuild counts the rows left out, and keeps the first row of each name
    among many
*/
bool
tests_table_index_unique()
{
    DRowTable table;
    auto      sorted = make_unique_sorted_index<0>(table);
    auto      hashed = make_unique_hashed_index<0>(table);

    D_TEST_EXPECT( (sorted.empty()) &&
                   (hashed.empty()) );
    D_TEST_EXPECT(refuses(sorted,
                          table));
    D_TEST_EXPECT(refuses(hashed,
                          table));

    return true;
}

NS_END  // testing
NS_END  // djinterp
