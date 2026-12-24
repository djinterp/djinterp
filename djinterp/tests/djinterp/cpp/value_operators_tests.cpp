/*******************************************************************************
* djinterp [core]                                      value_operators_tests.cpp
*
*   The comparisons, orders and hashes of djinterp's value types, each held to
* a std type that holds the same: the buffers to std::string, the radix trees to
* std::map, the sorted table to rows kept in a vector, and a text buffer's order
* to C's d_text_buffer_compare too. In DTest's C face, built at C++17, where the
* relations are written out, and from C++20, where they are made from <=>.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/value_operators_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <cstddef>        // std::size_t
#include <functional>     // std::hash
#include <map>            // std::map
#include <random>         // std::mt19937
#include <set>            // std::set
#include <string>         // std::string
#include <string_view>    // std::string_view
#include <unordered_set>  // std::unordered_set
#include <utility>        // std::pair, std::swap
#include <vector>         // std::vector
// djinterp
#include "../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../inc/djinterp/c/container/buffer/text_buffer.h"
#include "../../../inc/djinterp/cpp/container/buffer/byte_buffer.hpp"
#include "../../../inc/djinterp/cpp/container/buffer/text_buffer.hpp"
#include "../../../inc/djinterp/cpp/container/table/sorted_table.hpp"
#include "../../../inc/djinterp/cpp/container/tree/radix/binary_radix_tree.hpp"
#include "../../../inc/djinterp/cpp/container/tree/radix/text_radix_tree.hpp"
#include "../../../inc/djinterp/cpp/meta/kv_pair.hpp"
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    using text_type  = container::DTextBuffer<>;
    using fixed_type = container::DTextBuffer<DFixedGrowthPolicy>;
    using bytes_type = DByteBuffer<>;

    // words
    //   function: short strings of few characters, so that many are equal and
    // many begin another; a null and a character past 127 are among them.
    std::vector<std::string>
    words(
        std::size_t _count
    )
    {
        static const char        letters[] = { 'a', 'b', '\0', '\xe9' };
        std::mt19937             random(7u);
        std::vector<std::string> out(_count);

        for (std::string& word : out)
        {
            for (std::size_t i = random() % 5u; i > 0u; --i)
            {
                word += letters[random() % 4u];
            }
        }

        return out;
    }

    // buffer_of
    //   function: a buffer holding a string's characters.
    template<typename Buffer>
    Buffer
    buffer_of(
        const std::string& _text
    )
    {
        // room for more than it holds, which must make no difference
        Buffer out(static_cast<typename Buffer::size_type>(64));

        for (const char c : _text)
        {
            out.push_back(static_cast<typename Buffer::value_type>(c));
        }

        return out;
    }

    // relations
    //   function: whether the six relations of two values are those of two
    // strings.
    template<typename A,
             typename B>
    bool
    relations(
        const A&           _a,
        const B&           _b,
        const std::string& _text_a,
        const std::string& _text_b
    )
    {
        return ( ((_a == _b) == (_text_a == _text_b))  &&
                 ((_a != _b) == (_text_a != _text_b))  &&
                 ((_a < _b) == (_text_a < _text_b))    &&
                 ((_a > _b) == (_text_a > _text_b))    &&
                 ((_a <= _b) == (_text_a <= _text_b))  &&
                 ((_a >= _b) == (_text_a >= _text_b)) );
    }

    // sign
    //   function: -1, 0 or 1, as a comparison's result is.
    int
    sign(
        int _value
    )
    {
        return (_value > 0) - (_value < 0);
    }
}

/*
tests_value_text
  Tests the following:
  - two text buffers, of one policy and of two, relate as their strings do
  - a buffer and a string are equal where the strings are, either way round
  - compare() has the sign of std::string's, and of C's d_text_buffer_compare
    where no null is within
  - equal buffers hash alike, and as their text does
*/
bool
tests_value_text()
{
    const std::vector<std::string> all = words(60u);
    std::size_t                    bad = 0u;

    for (const std::string& a : all)
    {
        const text_type        x   = buffer_of<text_type>(a);
        struct dj_text_buffer* c_x = D_NULLPTR;

        D_TEST_REQUIRE(d_container_ok(
            d_text_buffer_new_from_string(a.c_str(), &c_x)));

        for (const std::string& b : all)
        {
            const text_type        y     = buffer_of<text_type>(b);
            const fixed_type       z     = buffer_of<fixed_type>(b);
            const bool             clean =
                ( (a.find('\0') == std::string::npos) &&
                  (b.find('\0') == std::string::npos) );
            struct dj_text_buffer* c_y   = D_NULLPTR;

            D_TEST_REQUIRE(d_container_ok(
                d_text_buffer_new_from_string(b.c_str(), &c_y)));

            bad += relations(x, y, a, b) ? 0u : 1u;
            bad += relations(x, z, a, b) ? 0u : 1u;
            bad += ( ((x == b) == (a == b))  &&
                     ((b == x) == (a == b))  &&
                     ((x != b) == (a != b))  &&
                     ((b != x) == (a != b)) )
                   ? 0u
                   : 1u;
            bad += (sign(x.compare(b)) == sign(a.compare(b))) ? 0u : 1u;
            bad += ( (!clean) ||
                     (sign(x.compare(y.view())) ==
                      sign(d_text_buffer_compare(c_x, c_y))) )
                   ? 0u
                   : 1u;

            d_text_buffer_free(c_y);
        }

        bad += (std::hash<text_type>()(x) ==
                std::hash<std::string_view>()(a)) ? 0u : 1u;

        d_text_buffer_free(c_x);
    }

    D_TEST_REQUIRE(bad == 0u);
    D_TEST_REQUIRE(text_type("abc") == "abc");
    D_TEST_REQUIRE("abd" != text_type("abc"));

    return true;
}

/*
tests_value_bytes
  Tests the following:
  - two byte buffers relate as strings of the same characters do, a byte past
    127 after one below it
  - equal buffers hash alike
*/
bool
tests_value_bytes()
{
    const std::vector<std::string> all = words(60u);
    std::size_t                    bad = 0u;

    for (const std::string& a : all)
    {
        for (const std::string& b : all)
        {
            const bytes_type x = buffer_of<bytes_type>(a);
            const bytes_type y = buffer_of<bytes_type>(b);

            bad += relations(x, y, a, b) ? 0u : 1u;
            bad += ( (a != b) ||
                     (std::hash<bytes_type>()(x) ==
                      std::hash<bytes_type>()(y)) )
                   ? 0u
                   : 1u;
        }
    }

    D_TEST_REQUIRE(bad == 0u);

    return true;
}

/*
tests_value_keys
  Tests the following:
  - buffers key an ordered and an unordered set, each text once
  - so do pairs of a key and a value, which differ where either does
*/
bool
tests_value_keys()
{
    const std::vector<std::string>  all = words(200u);
    const std::set<std::string>     wanted(all.begin(), all.end());
    std::set<text_type>             ordered;
    std::unordered_set<text_type>   hashed;
    std::unordered_set<bytes_type>  hashed_bytes;
    std::unordered_set<DKvPair<int, std::string>> pairs;

    for (const std::string& each : all)
    {
        ordered.insert(buffer_of<text_type>(each));
        hashed.insert(buffer_of<text_type>(each));
        hashed_bytes.insert(buffer_of<bytes_type>(each));
        pairs.insert(DKvPair<int, std::string>(1, each));
        pairs.insert(DKvPair<int, std::string>(2, each));
    }

    D_TEST_REQUIRE(ordered.size() == wanted.size());
    D_TEST_REQUIRE(hashed.size() == wanted.size());
    D_TEST_REQUIRE(hashed_bytes.size() == wanted.size());
    D_TEST_REQUIRE(pairs.size() == (2u * wanted.size()));

    auto expected = wanted.begin();

    for (const text_type& each : ordered)
    {
        D_TEST_REQUIRE(each == *expected);
        ++expected;
    }

    return true;
}

/*
tests_value_trees
  Tests the following:
  - two radix trees given the same entries in different orders are equal, and
    one with an entry more, or another value, is not
*/
bool
tests_value_trees()
{
    std::mt19937                               random(3u);
    std::vector<std::pair<unsigned int, int> > entries;

    for (int i = 0; i < 300; ++i)
    {
        entries.push_back(std::make_pair(
            static_cast<unsigned int>(random() % 1000000u), i));
    }

    // one value a key, since two orders would leave two different last ones
    std::map<unsigned int, int> model(entries.begin(), entries.end());

    DBinaryRadixTree<unsigned int, int> numbers;
    DBinaryRadixTree<unsigned int, int> numbers_back;
    DTextRadixTree<int>                 texts;
    DTextRadixTree<int>                 texts_back;

    D_TEST_REQUIRE(numbers == numbers_back);
    D_TEST_REQUIRE(texts == texts_back);

    for (auto it = model.begin(); it != model.end(); ++it)
    {
        numbers.insert(it->first, it->second);
        texts.insert(std::to_string(it->first), it->second);
    }
    for (auto it = model.rbegin(); it != model.rend(); ++it)
    {
        D_TEST_REQUIRE(numbers != numbers_back);
        D_TEST_REQUIRE(texts != texts_back);

        numbers_back.insert(it->first, it->second);
        texts_back.insert(std::to_string(it->first), it->second);
    }

    D_TEST_REQUIRE(numbers == numbers_back);
    D_TEST_REQUIRE(texts == texts_back);

    numbers_back.insert(model.begin()->first, -1);
    texts_back.insert(std::to_string(model.begin()->first), -1);

    D_TEST_REQUIRE(numbers != numbers_back);
    D_TEST_REQUIRE(texts != texts_back);

    return true;
}

/*
tests_value_tables
  Tests the following:
  - two sorted tables of the same rows are equal, whatever order the rows came
    in, and a cell's difference is one
*/
bool
tests_value_tables()
{
    using table_type = DSortedTable<int>;

    const auto first  = table_type::from_rows({ { 1, 10 },
                                                { 2, 20 },
                                                { 3, 30 } });
    const auto second = table_type::from_rows({ { 3, 30 },
                                                { 1, 10 },
                                                { 2, 20 } });
    const auto third  = table_type::from_rows({ { 1, 10 },
                                                { 2, 21 },
                                                { 3, 30 } });

    D_TEST_REQUIRE( (first.has_value()) && (second.has_value()) );
    D_TEST_REQUIRE(third.has_value());
    D_TEST_REQUIRE(*first == *second);
    D_TEST_REQUIRE(*first != *third);
    D_TEST_REQUIRE(*first != table_type());

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_value_text,
                    "text buffers against std::string and C's buffer"),
        D_TEST_CASE(tests_value_bytes,
                    "byte buffers against std::string"),
        D_TEST_CASE(tests_value_keys,
                    "buffers and pairs as keys of std's sets"),
        D_TEST_CASE(tests_value_trees,
                    "radix trees filled in two orders"),
        D_TEST_CASE(tests_value_tables,
                    "sorted tables of the same rows")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "operators",
          "each type's relations against a std type's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "values",
        "djinterp's value types compared, ordered and hashed",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "value types' operators",
                              modules,
                              1);
}
