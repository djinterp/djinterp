/*******************************************************************************
* djinterp [parse]                                  combinator_tests_grammar.cpp
*
*   Grammars made of the combinators. Random sums of products with brackets are
* parsed to their values, by a grammar that refers to itself through a DParser;
* and a DParser is used through the functional traits given for it.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parser/combinator_tests_grammar.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <random>   // std::mt19937
#include <string>   // std::string, std::to_string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "combinator_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    namespace dp = ::djinterp::parse;

    using number_type = unsigned long long;
    using parser_type = dp::DParser<number_type, char>;
    using state_type  = dp::DParseState<char>;

    // DText
    //   fixture: an expression as text, and its value.
    struct DText
    {
        std::string text;
        number_type value;
    };

    // expression
    //   function: a random sum of products, nested at most `_depth` deep.
    DText
    expression(
        std::mt19937& _random,
        int           _depth
    )
    {
        DText             out{ "", 0u };
        const std::size_t terms = 1u + (_random() % 3u);

        for (std::size_t i = 0u; i < terms; ++i)
        {
            const std::size_t factors = 1u + (_random() % 3u);
            number_type       product = 1u;

            out.text += (i == 0u) ? "" : "+";

            for (std::size_t j = 0u; j < factors; ++j)
            {
                out.text += (j == 0u) ? "" : "*";

                if ( (_depth > 0) &&
                     ((_random() % 3u) == 0u) )
                {
                    const DText inner = expression(_random, _depth - 1);

                    out.text += "(" + inner.text + ")";
                    product  *= inner.value;
                }
                else
                {
                    const number_type number = _random() % 1000u;

                    out.text += std::to_string(number);
                    product  *= number;
                }
            }

            out.value += product;
        }

        return out;
    }

    // folded
    //   function: a list of numbers, separated, as one number.
    template<typename Fold>
    auto
    folded(
        const parser_type& _item,
        char               _between,
        number_type        _start,
        Fold               _fold
    )
    {
        return dp::map(dp::sep_by1(_item, dp::literal(_between)),
                       [_start, _fold](const std::vector<number_type>& _all)
                       {
                           number_type total = _start;

                           for (const number_type each : _all)
                           {
                               total = _fold(total, each);
                           }

                           return total;
                       });
    }
}

/*
tests_combinator_sums
  Tests the following:
  - five hundred random expressions parse whole, each to its value
  - one with a bracket left open does not
*/
bool
tests_combinator_sums()
{
    parser_type       sum;
    const parser_type number = dp::map(
        dp::many1(dp::digit()),
        [](const std::vector<char>& _digits)
        {
            number_type value = 0u;

            for (const char digit : _digits)
            {
                value = (value * 10u) + static_cast<number_type>(digit - '0');
            }

            return value;
        });

    // the grammar refers to itself: by reference, since it is not made yet
    const parser_type later([&sum](state_type& _state)
    {
        return sum.parse(_state);
    });
    const parser_type factor(dp::or_(dp::between(dp::literal('('),
                                                 later,
                                                 dp::literal(')')),
                                     number));
    const parser_type product(folded(factor,
                                     '*',
                                     1u,
                                     [](number_type _a, number_type _b)
                                     {
                                         return _a * _b;
                                     }));

    sum = parser_type(folded(product,
                             '+',
                             0u,
                             [](number_type _a, number_type _b)
                             {
                                 return _a + _b;
                             }));

    std::mt19937 random(5u);

    for (int i = 0; i < 500; ++i)
    {
        const DText wanted = expression(random, 4);
        state_type  state(wanted.text.data(), wanted.text.size());
        const auto  got = sum.parse(state);

        if ( (!got.ok())        ||
             (!state.at_end())  ||
             (got.value() != wanted.value) )
        {
            return false;
        }
    }

    const std::string open = "2*(3+4";
    state_type        state(open.data(), open.size());
    const auto        got  = sum.parse(state);

    // the product stops before the bracket, whose sum has no end
    return ( (got.ok())           &&
             (got.value() == 2u)  &&
             (state.m_offset == 1u) );
}

/*
tests_combinator_erased
  Tests the following:
  - a DParser with nothing in it fails, and says so
  - choice restores the place, and empty never succeeds
  - a DParser made of another's result
*/
bool
tests_combinator_erased()
{
    using char_parser = dp::DParser<char, char>;
    using choices     = alternative_traits<char_parser>;

    const char_parser nothing;
    const char_parser ab(dp::seq_l(dp::literal('a'), dp::literal('b')));
    const char_parser ac(dp::seq_l(dp::literal('a'), dp::literal('c')));
    const std::string text = "ac";
    state_type        first(text.data(), text.size());
    state_type        second(text.data(), text.size());
    state_type        third(text.data(), text.size());

    return ( (!nothing.ok())                               &&
             (!nothing.parse(first).ok())                  &&
             (ab.ok())                                     &&
             (choices::choice(ab, ac).parse(second).ok())  &&
             (second.m_offset == 2u)                       &&
             (!choices::empty().parse(third).ok())         &&
             (third.m_offset == 0u) );
}

NS_END  // testing
NS_END  // djinterp
