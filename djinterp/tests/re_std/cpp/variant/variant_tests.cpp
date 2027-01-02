/*******************************************************************************
* djinterp [re_std]                                            variant_tests.cpp
*
*   re_std's variant, as std's is and with what C++26 added: which alternative a
* value makes; visits of one variant, of several and of none, with what each of
* them gives to be moved from; what is left where something throws; and how many
* alternatives it can have.
*   What it does step by step is held to std's by the vocabulary suite.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/variant/variant_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <functional>   // std::hash
#include <memory>       // std::unique_ptr
#include <string>       // std::string
#include <type_traits>  // std::is_trivially_copyable, std::is_same
#include <utility>      // std::move
#include <vector>       // std::vector
#if __cplusplus >= 202002L
    #include <variant>  // std::variant, for comparison
#endif
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/optional/optional.hpp"     // optional
#include "../../../../inc/re_std/cpp/utility/make_integer_sequence.hpp"  // it
#include "../../../../inc/re_std/cpp/variant/variant_umbrella"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::variant;

    // breaks
    //   struct: a value whose making throws, of an int or of a copy.
    struct breaks
    {
        breaks()
        {}

        explicit
        breaks(
            int _number
        )
        {
            throw _number;
        }

        breaks(
            const breaks&
        )
        {
            throw 1;
        }

        breaks&
        operator=(
            const breaks&
        )
        {
            return *this;
        }
    };

    // fragile
    //   struct: a value whose making throws, and moving does not.
    struct fragile
    {
        fragile(
            int _number
        )
            : number(_number)
        {
            if (_number == 13)
            {
                throw _number;
            }
        }

        fragile(const fragile&)                = default;
        fragile(fragile&&) noexcept            = default;
        fragile& operator=(const fragile&)     = default;
        fragile& operator=(fragile&&) noexcept = default;

        int number;
    };

    // size_of
    //   struct: gives how large what it is called with is.
    struct size_of
    {
        template<typename Type>
        RE_STD_CONSTEXPR
        std::size_t
        operator()(
            const Type&
        ) const
        {
            return sizeof(Type);
        }
    };

    // sizes_of
    //   struct: gives how large what it is called with are, one digit each.
    struct sizes_of
    {
        std::size_t
        operator()() const
        {
            return 0u;
        }

        template<typename    First,
                 typename... Rest>
        std::size_t
        operator()(
            const First&,
            const Rest&... _rest
        ) const
        {
            return ((sizeof(First) * scale(sizeof...(Rest))) +
                    (*this)(_rest...));
        }

        static std::size_t
        scale(
            std::size_t _digits
        )
        {
            return ((_digits == 0u) ? 1u : (10u * scale(_digits - 1u)));
        }
    };

    // way_of
    //   struct: says how it is given a string: 1 as one, 2 as a const one, 3 to
    // be moved from; 0 for a number.
    struct way_of
    {
        int operator()(std::string&)       const { return 1; }
        int operator()(const std::string&) const { return 2; }
        int operator()(std::string&&)      const { return 3; }
        int operator()(int)                const { return 0; }
    };

    // refers
    //   struct: gives a reference to the number that it is called with.
    struct refers
    {
        int&
        operator()(
            int& _number
        ) const
        {
            return _number;
        }

        int&
        operator()(
            std::vector<int>& _numbers
        ) const
        {
            return _numbers.front();
        }
    };

    // derived
    //   struct: a class that a variant is in.
    struct derived
        : variant<int, std::string>
    {
        derived()
            : variant<int, std::string>(std::string("derived"))
        {}
    };

    // place_of
    //   type: the number of the alternative that a value makes.
    template<typename    Given,
             typename... Types>
    std::size_t
    place_of(
        Given&& _given
    )
    {
        return variant<Types...>(std::forward<Given>(_given)).index();
    }

    // numbered
    //   struct: one of many alternatives that differ in their number alone.
    template<std::size_t Number>
    struct numbered
    {
        static constexpr std::size_t value = Number;
    };

    // number_of
    //   struct: gives the number.
    struct number_of
    {
        template<std::size_t Number>
        std::size_t
        operator()(
            numbered<Number>
        ) const
        {
            return Number;
        }
    };

    // many
    //   type: a variant of as many alternatives as a sequence has numbers.
    template<typename Numbers>
    struct many;

    template<std::size_t... Numbers>
    struct many<re_std::index_sequence<Numbers...> >
    {
        typedef variant<numbered<Numbers>...> type;
    };

    /*
    tests_variant_matched
      A value makes the alternative that it converts to without losing any of
    it.
    */
    bool
    tests_variant_matched()
    {
        D_TEST_REQUIRE((place_of<const char*, bool, std::string>("text") ==
                        1u));
        D_TEST_REQUIRE((place_of<int, float, long>(3) == 1u));
        D_TEST_REQUIRE((place_of<int, char, re_std::optional<char>,
                                 long long>(3) == 2u));
        D_TEST_REQUIRE((place_of<bool, int, bool>(true) == 1u));
        D_TEST_REQUIRE((place_of<char, std::string, int>('a') == 1u));

        // none, and two that are as good
        D_TEST_REQUIRE((!std::is_constructible<variant<float>, int>::value));
        D_TEST_REQUIRE((!std::is_constructible<variant<int, int>,
                                               int>::value));
        D_TEST_REQUIRE((!std::is_constructible<variant<long, long long>,
                                               int>::value));
        D_TEST_REQUIRE((!std::is_assignable<variant<float>&, int>::value));

    #if __cplusplus >= 202002L
        // as std's
        D_TEST_REQUIRE((!std::is_constructible<std::variant<float>,
                                               int>::value));
        D_TEST_REQUIRE((std::variant<float, long>(3).index() == 1u));
        D_TEST_REQUIRE((std::variant<bool, std::string>("text").index() ==
                        1u));
    #endif

        return true;
    }

    /*
    tests_variant_as_its_types
      Copying, moving, assigning and ending are trivial where they are so for
    every alternative, and not there where one has none of them.
    */
    bool
    tests_variant_as_its_types()
    {
        typedef std::unique_ptr<int> owner;

        D_TEST_REQUIRE((std::is_trivially_copyable<
                            variant<int, char> >::value));
        D_TEST_REQUIRE((!std::is_trivially_destructible<
                            variant<int, std::string> >::value));
        D_TEST_REQUIRE((!std::is_copy_constructible<
                            variant<int, owner> >::value));
        D_TEST_REQUIRE((std::is_nothrow_move_constructible<
                            variant<int, owner> >::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<
                            variant<int, const long> >::value));
        D_TEST_REQUIRE((sizeof(variant<char, char, bool>) == 2u));
        D_TEST_REQUIRE((!std::is_default_constructible<
                            variant<fragile, int> >::value));

        variant<int, owner> first(owner(new int(3)));
        variant<int, owner> second;
        second = std::move(first);
        D_TEST_REQUIRE(second.index() == 1u);
        D_TEST_REQUIRE(*re_std::get<1>(second) == 3);
        D_TEST_REQUIRE(re_std::get<owner>(first) == nullptr);

        return true;
    }

    /*
    tests_variant_visits
      A visitor is called with what every variant holds, as that is given: to be
    moved from where the variant is.
    */
    bool
    tests_variant_visits()
    {
        variant<char, int>        small(5);
        variant<short, long long> large(2LL);
        const variant<bool>       only(true);

        D_TEST_REQUIRE(re_std::visit(size_of(), small) == sizeof(int));
        D_TEST_REQUIRE(re_std::visit(sizes_of()) == 0u);
        D_TEST_REQUIRE(re_std::visit(sizes_of(), small, large) == 48u);
        D_TEST_REQUIRE(re_std::visit(sizes_of(), only, large, small) == 184u);

        typedef variant<int, std::string> text_or_not;
        text_or_not       text(std::string("text"));
        const text_or_not fixed(text);
        D_TEST_REQUIRE(re_std::visit(way_of(), text) == 1);
        D_TEST_REQUIRE(re_std::visit(way_of(), fixed) == 2);
        D_TEST_REQUIRE(re_std::visit(way_of(), std::move(text)) == 3);
        D_TEST_REQUIRE(re_std::visit(way_of(), text_or_not(1)) == 0);

        // by the member, of a class that derives from one, for another result
        D_TEST_REQUIRE(fixed.visit(way_of()) == 2);
        D_TEST_REQUIRE(text_or_not("none").visit(way_of()) == 3);
        D_TEST_REQUIRE(re_std::visit(way_of(), derived()) == 3);
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::visit<long>(way_of(), fixed)), long>::value));
        D_TEST_REQUIRE(re_std::visit<long>(way_of(), fixed) == 2L);
        re_std::visit<void>(way_of(), fixed);

        variant<int, std::vector<int> > numbers(std::vector<int>(2u, 7));
        re_std::visit(refers(), numbers) = 8;
        D_TEST_REQUIRE(re_std::get<1>(numbers).front() == 8);

        return true;
    }

    /*
    tests_variant_throws
      What a variant holds after something threw: what it held, where the new
    value could be made first, and otherwise nothing, which every look at one
    says.
    */
    bool
    tests_variant_throws()
    {
        variant<std::string, fragile> value(std::string("kept"));
        bool                          thrown = false;

        try
        {
            value = 13;
        }
        catch (int)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(re_std::get<0>(value) == "kept");
        value = 14;
        D_TEST_REQUIRE(re_std::get<fragile>(value).number == 14);

        typedef variant<int, breaks> broken;
        broken empty(7);
        thrown = false;
        try
        {
            empty.emplace<1>(3);
        }
        catch (int)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(empty.valueless_by_exception());
        D_TEST_REQUIRE(empty.index() == re_std::variant_npos);
        D_TEST_REQUIRE(re_std::get_if<0>(&empty) == nullptr);
        D_TEST_REQUIRE(!re_std::holds_alternative<int>(empty));

        thrown = false;
        try
        {
            re_std::visit(size_of(), empty);
        }
        catch (const re_std::bad_variant_access&)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);

        // copied and swapped as it is, and given a value again
        broken copied(empty);
        broken other(8);
        D_TEST_REQUIRE(copied.valueless_by_exception());
        other.swap(copied);
        D_TEST_REQUIRE(other.valueless_by_exception());
        D_TEST_REQUIRE(re_std::get<int>(copied) == 8);
        other = 9;
        D_TEST_REQUIRE(re_std::get<int>(other) == 9);

        return true;
    }

    /*
    tests_variant_reached
      get by number and by type, for each way that a variant is given, and what
    is not there.
    */
    bool
    tests_variant_reached()
    {
        variant<int, std::string, long> value(std::string("text"));

        re_std::get<1>(value) += "s";
        D_TEST_REQUIRE(re_std::get<std::string>(value) == "texts");
        D_TEST_REQUIRE(*re_std::get_if<std::string>(&value) == "texts");
        D_TEST_REQUIRE(re_std::get_if<long>(&value) == nullptr);

        const std::string taken(re_std::get<1>(std::move(value)));
        D_TEST_REQUIRE(taken == "texts");

        bool thrown = false;
        try
        {
            (void)re_std::get<long>(value);
        }
        catch (const re_std::bad_variant_access&)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);

        value.emplace<std::string>({ 'a', 'b' });
        D_TEST_REQUIRE(re_std::get<1>(value) == "ab");
        D_TEST_REQUIRE(value.emplace<2>(5) == 5L);

        const variant<int, std::vector<int> > made(
            re_std::in_place_type_t<std::vector<int> >(), { 1, 2, 3 });
        D_TEST_REQUIRE(re_std::get<1>(made).size() == 3u);

        return true;
    }

    /*
    tests_variant_compared
      By the alternative first, and by the value then; a hash that tells both.
    */
    bool
    tests_variant_compared()
    {
        typedef variant<int, long> either;

        const either one(1);
        const either long_one(1L);
        const either two(2);

        D_TEST_REQUIRE(one != long_one);
        D_TEST_REQUIRE(two < long_one);
        D_TEST_REQUIRE(one <= two);
        D_TEST_REQUIRE(long_one > two);
        D_TEST_REQUIRE(two >= one);

        re_std::hash<either> hashes;
        D_TEST_REQUIRE(hashes(one) == hashes(either(1)));
        D_TEST_REQUIRE(hashes(one) != hashes(long_one));
        D_TEST_REQUIRE((!std::is_default_constructible<
                            re_std::hash<variant<int, fragile> > >::value));

        const variant<re_std::monostate, int> nothing;
        D_TEST_REQUIRE(re_std::get<0>(nothing) == re_std::monostate());
        D_TEST_REQUIRE((re_std::hash<variant<re_std::monostate, int> >()(
                            nothing) ==
                        re_std::hash<variant<re_std::monostate, int> >()(
                            variant<re_std::monostate, int>())));

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        D_TEST_REQUIRE((one <=> two) < 0);
        D_TEST_REQUIRE((long_one <=> two) > 0);
        D_TEST_REQUIRE((std::is_same<
            decltype(variant<int, double>() <=> variant<int, double>()),
            re_std::partial_ordering>::value));
    #endif

        return true;
    }

    /*
    tests_variant_many
      More alternatives than one byte can number.
    */
    bool
    tests_variant_many()
    {
        typedef many<re_std::make_index_sequence<300> >::type lots;

        lots value;
        D_TEST_REQUIRE(value.index() == 0u);
        value = numbered<299>();
        D_TEST_REQUIRE(value.index() == 299u);
        D_TEST_REQUIRE(re_std::visit(number_of(), value) == 299u);
        value.emplace<255>();
        D_TEST_REQUIRE(re_std::visit(number_of(), value) == 255u);
        value = numbered<254>();
        D_TEST_REQUIRE(value.visit(number_of()) == 254u);
        D_TEST_REQUIRE(sizeof(lots) == (2u * sizeof(short)));

        return true;
    }

    /*
    tests_variant_constant
      What is there in a constant expression, by the level.
    */
    bool
    tests_variant_constant()
    {
        constexpr variant<int, char> letter('a');
        static_assert(letter.index() == 1u, "the second");
        static_assert(re_std::get<1>(letter) == 'a', "is an a");
        static_assert(re_std::get_if<0>(&letter) == nullptr, "not the first");
        static_assert(re_std::holds_alternative<char>(letter), "by its type");
        constexpr variant<int, char> copied(letter);
        static_assert(re_std::get<char>(copied) == 'a', "copied");

    #if RE_STD_LANG_IS_CPP14_OR_HIGHER
        static_assert(re_std::visit(size_of(), letter) == 1u, "visited");
        static_assert(copied == letter, "compared");
    #endif

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // of another one, by the template's name alone
        constexpr variant deduced(letter);
        static_assert(std::is_same<decltype(deduced),
                                   const variant<int, char> >::value,
                      "of the same types");
        static_assert(deduced == letter, "and of the same value");
    #endif

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto changes = []()
        {
            variant<int, unsigned long> value(1);
            value = 5ul;
            value.emplace<0>(6);
            variant<int, unsigned long> other(7ul);
            value.swap(other);

            return ( (re_std::get<1>(value) == 7ul) &&
                     (re_std::get<0>(other) == 6) );
        };
        static_assert(changes(), "changed there");
    #endif

        D_TEST_REQUIRE(copied.index() == 1u);

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_variant_matched,
                    "the alternative that a value makes"),
        D_TEST_CASE(tests_variant_as_its_types,
                    "trivial, movable and copyable as its types are"),
        D_TEST_CASE(tests_variant_visits,
                    "visits of one, of several and of none"),
        D_TEST_CASE(tests_variant_throws,
                    "what is left where something throws"),
        D_TEST_CASE(tests_variant_reached, "get, get_if and emplace"),
        D_TEST_CASE(tests_variant_compared, "comparisons, hash and monostate"),
        D_TEST_CASE(tests_variant_many, "three hundred alternatives"),
        D_TEST_CASE(tests_variant_constant, "in a constant expression")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "variant",
          "a value of one of several types",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "variant",
        "a value of one of several types",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's variant",
                              modules,
                              1);
}
