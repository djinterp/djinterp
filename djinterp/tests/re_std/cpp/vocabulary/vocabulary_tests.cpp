/*******************************************************************************
* djinterp [re_std]                                         vocabulary_tests.cpp
*
*   What re_std's optional, variant, expected, tuple and pair are held to one
* by one: what each can be made from and what it cannot, which alternative a
* value makes, that what cannot be copied is moved, and that an expected whose
* new member could not be made still has the old one. At every level each has
* code for, C++98 for expected among them.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/vocabulary/vocabulary_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/expected/expected_umbrella"
#include "../../../../inc/re_std/cpp/utility/pair.hpp"
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_copy_constructible
    // re_std
    #include "../../../../inc/re_std/cpp/optional/optional"
    #include "../../../../inc/re_std/cpp/tuple/tuple"
    #include "../../../../inc/re_std/cpp/variant/variant_umbrella"
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    // fragile
    //   fixture: a number whose copies throw when they are told to, and which
    // counts those alive.
    struct fragile
    {
        static int  alive;
        static bool breaks;

        int number;

        explicit fragile(
            int _number = 0
        )
            : number(_number)
        {
            ++alive;
        }

        fragile(
            const fragile& _other
        )
            : number(_other.number)
        {
            if ( (breaks) &&
                 (number == 13) )
            {
                throw number;
            }
            ++alive;
        }

        fragile& operator=(
            const fragile& _other
        )
        {
            number = _other.number;

            return *this;
        }

        ~fragile()
        {
            --alive;
        }
    };

    int  fragile::alive  = 0;
    bool fragile::breaks = false;

    // throws
    //   function: whether assigning throws.
    template<typename To,
             typename From>
    bool throws(
        To&         _to,
        const From& _from
    )
    {
        fragile::breaks = true;
        bool thrown = false;
        try
        {
            _to = _from;
        }
        catch (int)
        {
            thrown = true;
        }
        fragile::breaks = false;

        return thrown;
    }

    bool tests_expected_keeps()
    {
        {
            typedef re_std::expected<fragile, std::string> value_type;
            typedef re_std::expected<std::string, fragile> error_type;

            const value_type bad_value    = value_type(fragile(13));
            value_type       error        = value_type(
                re_std::unexpected<std::string>("the old error"));
            value_type       value        = value_type(fragile(1));
            const error_type bad_error    = error_type(
                re_std::unexpected<fragile>(fragile(13)));
            error_type       text         = error_type(
                std::string("the old text"));

            // the member that could not be made is not there, and the one it
            // was to replace is
            D_TEST_REQUIRE(throws(error, bad_value));
            D_TEST_REQUIRE(!error.has_value());
            D_TEST_REQUIRE(error.error() == "the old error");
            D_TEST_REQUIRE(throws(error, fragile(13)));
            D_TEST_REQUIRE(error.error() == "the old error");
            D_TEST_REQUIRE(throws(text, bad_error));
            D_TEST_REQUIRE(text.has_value());
            D_TEST_REQUIRE(*text == "the old text");

            // and from one to the other and back
            value = error;
            D_TEST_REQUIRE(value.error() == "the old error");
            value = fragile(2);
            D_TEST_REQUIRE(value.value().number == 2);
            value.swap(error);
            D_TEST_REQUIRE(error.value().number == 2);
            D_TEST_REQUIRE(value.error() == "the old error");
            value = *&value;
            D_TEST_REQUIRE(value.error() == "the old error");
        }
        D_TEST_REQUIRE(fragile::alive == 0);

        return true;
    }

    bool tests_pair_converts()
    {
        const re_std::pair<const char*, int> from("a", 1);
        re_std::pair<std::string, long>      to(from);
        D_TEST_REQUIRE(to.first == "a");
        D_TEST_REQUIRE(to.second == 1L);
        to = re_std::pair<const char*, int>("b", 2);
        D_TEST_REQUIRE(to.first == "b");

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // throws_from_int
    //   fixture: a type that moves without throwing, and that an int may fail to
    // make or to assign.
    struct throws_from_int
    {
        throws_from_int() noexcept {}
        throws_from_int(int) {}
        throws_from_int(throws_from_int&&) noexcept {}
        throws_from_int& operator=(int) { return *this; }
        throws_from_int& operator=(throws_from_int&&) noexcept { return *this; }
    };

    // tests_pair_of_references
    //   function: moving a pair whose member is a reference copies what it
    // refers to; and a conversion that may throw isn't said not to.
    bool tests_pair_of_references()
    {
        typedef re_std::pair<std::string&, int> borrowed;
        typedef re_std::pair<std::string, int>  owned;

        const std::string kept(40u, 'k');
        std::string       lent(kept);
        std::string       other(40u, 'o');
        borrowed          from(lent, 1);
        borrowed          onto(other, 2);

        const owned made(std::move(from));
        D_TEST_REQUIRE(made.first == kept);
        D_TEST_REQUIRE(lent == kept);

        owned given;
        given = std::move(from);
        D_TEST_REQUIRE(given.first == kept);
        D_TEST_REQUIRE(lent == kept);

        onto = std::move(from);
        D_TEST_REQUIRE(other == kept);
        D_TEST_REQUIRE(onto.second == 1);
        D_TEST_REQUIRE(lent == kept);

        // what a pair holds itself is moved, still
        owned source(kept, 3);
        const owned taken(std::move(source));
        D_TEST_REQUIRE(taken.first == kept);
        D_TEST_REQUIRE(source.first.empty());

        typedef re_std::pair<throws_from_int, int> careful;
        typedef re_std::pair<int, int>             plain;
        D_TEST_REQUIRE(
            (!std::is_nothrow_constructible<careful, plain&&>::value));
        D_TEST_REQUIRE((!std::is_nothrow_assignable<careful&, plain&&>::value));
        D_TEST_REQUIRE((std::is_nothrow_move_constructible<careful>::value));
        D_TEST_REQUIRE((std::is_nothrow_move_assignable<careful>::value));

        return true;
    }

    using only_moved = std::unique_ptr<int>;

    // named
    //   fixture: a type an int makes only by name.
    struct named
    {
        explicit named(int) {}
    };

    // moves
    //   function: whether a vector of what holds only_moved grows, and gives an
    // element up; which it can only when the holder says it cannot be copied.
    template<typename Holder>
    bool moves()
    {
        std::vector<Holder> held;
        for (int i = 0; i < 5; ++i)
        {
            held.push_back(Holder(only_moved(new int(i))));
        }
        held.erase(held.begin());
        Holder last(std::move(held.back()));
        held.front() = std::move(last);

        return ( (held.size() == 4u)                           &&
                 (!std::is_copy_constructible<Holder>::value)  &&
                 (!std::is_copy_assignable<Holder>::value)     &&
                 (std::is_nothrow_move_constructible<Holder>::value) );
    }

    // with
    //   function: a pair or a tuple of only_moved and a number.
    template<typename Both>
    struct with : Both
    {
        with(only_moved&& _pointer) : Both(std::move(_pointer), 7) {}
    };

    bool tests_holders_move()
    {
        D_TEST_REQUIRE((moves<re_std::optional<only_moved> >()));
        D_TEST_REQUIRE((moves<re_std::variant<only_moved, int> >()));
        D_TEST_REQUIRE((moves<re_std::expected<only_moved, int> >()));
        D_TEST_REQUIRE((moves<with<re_std::pair<only_moved, int> > >()));
        D_TEST_REQUIRE((moves<with<re_std::tuple<only_moved, int> > >()));

        D_TEST_REQUIRE((!std::is_constructible<re_std::pair<int, int>,
                                               std::string, int>::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<
                           re_std::variant<const int, char> >::value));

        return true;
    }

    // exchanged
    //   fixture: moved and exchanged, and never assigned.
    struct exchanged
    {
        std::string text;

        explicit exchanged(const char* _text) : text(_text) {}
        exchanged(exchanged&& _other) noexcept
            : text(std::move(_other.text))
        {}
        exchanged& operator=(const exchanged&) = delete;

        friend void swap(
            exchanged& _a,
            exchanged& _b
        ) noexcept
        {
            _a.text.swap(_b.text);
        }
    };

    // holds_nested
    //   function: a tuple whose last element is a tuple takes one as that
    // element, and not for the elements that follow the first.
    bool holds_nested()
    {
        typedef re_std::tuple<long> inner;
        typedef re_std::tuple<int, re_std::tuple<inner> > outer;

        const inner                one(7L);
        const re_std::tuple<inner> two(one);
        const outer                made(1, two);
        const outer                copied(made);

        return ( (re_std::get<0>(re_std::get<0>(two)) == 7L)            &&
                 (re_std::get<0>(re_std::get<0>(re_std::get<1>(copied))) ==
                  7L) );
    }

    bool tests_products_ask()
    {
        using re_std::pair;
        using re_std::tuple;

        // by name, and not by itself
        D_TEST_REQUIRE((std::is_constructible<tuple<int, named>,
                                              int, int>::value));
        D_TEST_REQUIRE((!std::is_convertible<tuple<int, int>,
                                             tuple<int, named> >::value));
        D_TEST_REQUIRE((!std::is_convertible<pair<int, int>,
                                             tuple<int, named> >::value));
        D_TEST_REQUIRE((!std::is_convertible<pair<int, int>,
                                             pair<int, named> >::value));
        D_TEST_REQUIRE((std::is_convertible<pair<int, int>,
                                            tuple<int, long> >::value));

        // every element is asked, not the first alone
        D_TEST_REQUIRE((!std::is_constructible<tuple<int, int>,
                                               int, std::string>::value));
        D_TEST_REQUIRE((!std::is_assignable<
                           tuple<int, int>&,
                           tuple<int, std::string> >::value));
        D_TEST_REQUIRE((!std::is_default_constructible<
                           tuple<int, named> >::value));
        D_TEST_REQUIRE((!std::is_default_constructible<
                           pair<int, named> >::value));

        // and what they do is done
        const tuple<int, named> taken(3, 4);
        D_TEST_REQUIRE(re_std::get<0>(taken) == 3);
        D_TEST_REQUIRE(holds_nested());

        tuple<int, std::string> left(1, "one");
        tuple<int, std::string> right(2, "two");
        left = right;
        D_TEST_REQUIRE(re_std::get<1>(left) == "two");
        left = pair<int, const char*>(3, "three");
        D_TEST_REQUIRE(re_std::get<1>(left) == "three");
        swap(left, right);
        D_TEST_REQUIRE(re_std::get<0>(left) == 2);
        D_TEST_REQUIRE(re_std::get<1>(right) == "three");
        D_TEST_REQUIRE(noexcept(swap(left, right)));

        return true;
    }

    bool tests_optionals_of_two_types()
    {
        const re_std::optional<int>  none;
        const re_std::optional<int>  two(2);
        const re_std::optional<long> nothing;
        const re_std::optional<long> three(3L);

        D_TEST_REQUIRE(none == nothing);
        D_TEST_REQUIRE(none != three);
        D_TEST_REQUIRE(two < three);
        D_TEST_REQUIRE(nothing < two);
        D_TEST_REQUIRE(three >= none);
        D_TEST_REQUIRE(two <= three);
        D_TEST_REQUIRE(three > two);

        return true;
    }

    bool tests_variant_storage()
    {
        using re_std::variant;

        // as trivial as what they hold
        D_TEST_REQUIRE((std::is_trivially_copyable<
                           variant<int, double> >::value));
        D_TEST_REQUIRE((std::is_trivially_destructible<
                           re_std::expected<int, double> >::value));
        D_TEST_REQUIRE((std::is_trivially_copy_constructible<
                           re_std::expected<int, double> >::value));
        D_TEST_REQUIRE((!std::is_trivially_destructible<
                           variant<int, std::string> >::value));

        variant<int, double>       number(4);
        const variant<int, double> half(0.5);
        number = half;
        D_TEST_REQUIRE((re_std::get<1>(number) == 0.5));
        number = 7;
        const variant<int, double> seven(number);
        D_TEST_REQUIRE((re_std::get<0>(seven) == 7));

        // one that is const is made, never assigned
        variant<const int, char> fixed('a');
        fixed.emplace<0>(9);
        D_TEST_REQUIRE((re_std::get<0>(fixed) == 9));

        // one that can only be exchanged, with another
        variant<exchanged, int> first(re_std::in_place_index_t<0>(), "text");
        variant<exchanged, int> second(5);
        swap(first, second);
        D_TEST_REQUIRE((re_std::get<1>(first) == 5));
        D_TEST_REQUIRE((re_std::get<0>(second).text == "text"));
        first.emplace<0>("more");
        swap(first, second);
        D_TEST_REQUIRE((re_std::get<0>(first).text == "text"));

        return true;
    }

    int doubled(int _x) { return 2 * _x; }

    re_std::optional<int> halved(
        int _x
    )
    {
        return ((_x % 2) == 0) ? re_std::optional<int>(_x / 2)
                               : re_std::optional<int>();
    }

    re_std::optional<int> nine() { return re_std::optional<int>(9); }

    bool tests_optional_rules()
    {
        using re_std::optional;

        // from another optional: its value, or nothing
        const optional<int> none;
        const optional<int> three(3);
        optional<long>      wide(three);
        D_TEST_REQUIRE(*wide == 3L);
        wide = none;
        D_TEST_REQUIRE(!wide.has_value());
        optional<bool> truth(none);
        D_TEST_REQUIRE(!truth.has_value());
        truth = optional<int>(0);
        D_TEST_REQUIRE( (truth.has_value()) && (!*truth) );
        optional<optional<int> > nested = none;
        D_TEST_REQUIRE( (nested.has_value()) && (!nested->has_value()) );

        // nothing, and not a zero
        optional<int> number(4);
        number = {};
        D_TEST_REQUIRE(!number.has_value());

        // by name where the value is made by name
        D_TEST_REQUIRE((!std::is_convertible<int, optional<named> >::value));
        D_TEST_REQUIRE((std::is_constructible<optional<named>, int>::value));

        optional<std::vector<int> > list(re_std::in_place, { 1, 2, 3 });
        D_TEST_REQUIRE(list->size() == 3u);
        list.emplace({ 4, 5 });
        D_TEST_REQUIRE(list->back() == 5);

        D_TEST_REQUIRE(*three.transform(doubled) == 6);
        D_TEST_REQUIRE(!three.and_then(halved).has_value());
        D_TEST_REQUIRE(*optional<int>(8).and_then(halved) == 4);
        D_TEST_REQUIRE(!none.transform(doubled).has_value());
        D_TEST_REQUIRE(*none.or_else(nine) == 9);
        D_TEST_REQUIRE(*three.or_else(nine) == 3);

        return true;
    }

    bool tests_variant_rules()
    {
        using re_std::variant;

        // the alternative std would choose
        D_TEST_REQUIRE((variant<bool, std::string>("abc").index() == 1u));
        D_TEST_REQUIRE((variant<float, long>(3).index() == 1u));
        D_TEST_REQUIRE((variant<char, double>(1.5f).index() == 1u));
        D_TEST_REQUIRE((!std::is_constructible<variant<int, int>,
                                               int>::value));
        D_TEST_REQUIRE((!std::is_constructible<variant<named>, int>::value));

        // its own value given back to it
        variant<std::string, int> text(std::string(40u, 'x'));
        text = re_std::get<std::string>(text);
        D_TEST_REQUIRE((re_std::get<0>(text) == std::string(40u, 'x')));

        {
            // a copy that throws: no alternative is there to be destroyed
            variant<int, fragile>       number(1);
            const variant<int, fragile> bad(fragile(13));
            D_TEST_REQUIRE(throws(number, bad));
            D_TEST_REQUIRE(number.valueless_by_exception());
            number = 5;
            D_TEST_REQUIRE((re_std::get<0>(number) == 5));
        }
        D_TEST_REQUIRE(fragile::alive == 0);

        return true;
    }

    bool tests_expected_rules()
    {
        using re_std::expected;

        const expected<int, const char*> from(3);
        expected<long, std::string>      to(from);
        D_TEST_REQUIRE(*to == 3L);
        const expected<int, const char*> failed(re_std::unexpect, "no");
        to = failed;
        D_TEST_REQUIRE(to.error() == "no");
        D_TEST_REQUIRE(to.error_or("none") == "no");
        D_TEST_REQUIRE(from.error_or("none") == std::string("none"));
        const expected<bool, const char*> truth(failed);
        D_TEST_REQUIRE(!truth.has_value());

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_expected_keeps,
                    "an expected keeps the member it could not replace"),
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_holders_move, "what cannot be copied is moved"),
        D_TEST_CASE(tests_optional_rules, "what an optional is made from"),
        D_TEST_CASE(tests_variant_rules, "which alternative a value makes"),
        D_TEST_CASE(tests_expected_rules, "what an expected is made from"),
        D_TEST_CASE(tests_pair_of_references,
                    "a pair of references, moved"),
        D_TEST_CASE(tests_products_ask,
                    "what a tuple and a pair are made from"),
        D_TEST_CASE(tests_optionals_of_two_types,
                    "optionals of two types, compared"),
        D_TEST_CASE(tests_variant_storage,
                    "what a variant holds, and how"),
#endif
        D_TEST_CASE(tests_pair_converts, "a pair of what converts")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "vocabulary",
          "the rules of each",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "vocabulary",
        "optional, variant, expected, tuple and pair",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's vocabulary types",
                              modules,
                              1);
}
