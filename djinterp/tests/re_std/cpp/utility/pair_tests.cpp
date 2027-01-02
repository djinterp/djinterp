/*******************************************************************************
* djinterp [re_std]                                               pair_tests.cpp
*
*   re_std's pair, beyond what utility_tests.cpp asks of it: which constructors
* it has for which members, and which of them are explicit; what is moved, what
* is copied and what stays bound to what it was; assignment through references,
* to a const pair too; what stands for a pair, a tuple of two, an array of two
* or a complex number; that a trait tells the truth about it; and what C++20 and
* C++23 add.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/utility/pair_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <string>  // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/utility/utility.hpp"  // the module

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_constructible, std::is_convertible ...
    // re_std
    #include "../../../../inc/re_std/cpp/array/array_umbrella"  // array
    #include "../../../../inc/re_std/cpp/complex/complex"       // complex
    #include "../../../../inc/re_std/cpp/tuple/tuple"           // tuple
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::pair;

    // by_name
    //   struct: a number that is made only where it is asked for by name.
    struct by_name
    {
        int value;

        explicit by_name(
            int _value
        )
            : value(_value)
        {}
    };

    /*
    tests_pair_made
      A pair is made of nothing, of two values and of a pair of other types, is
    assigned one, and is compared with one.
    */
    bool
    tests_pair_made()
    {
        const pair<int, const char*>  letters(1, "one");
        pair<long, std::string>       text(letters);
        const pair<int, by_name>      number(2, by_name(3));
        const pair<by_name, by_name>  two(number);
        const pair<int, int*>         nothing;

        D_TEST_REQUIRE( (nothing.first == 0) && (!nothing.second) );
        D_TEST_REQUIRE( (text.first == 1) && (text.second == "one") );
        D_TEST_REQUIRE( (two.first.value == 2) && (two.second.value == 3) );

        text = pair<int, const char*>(2, "two");
        D_TEST_REQUIRE( (text.first == 2) && (text.second == "two") );

        // two pairs need not be of one type to be compared
        D_TEST_REQUIRE( (text != letters) && (!(text == letters)) );
        D_TEST_REQUIRE( (letters < text) && (letters <= text) );
        D_TEST_REQUIRE( (text > letters) && (text >= letters) );
        D_TEST_REQUIRE( (pair<int, char>(1, 'b') == pair<long, int>(1, 'b')) &&
                        (pair<int, char>(1, 'b') > pair<long, int>(1, 'a')) );

        pair<long, std::string> other(3, "three");

        swap(text, other);
        D_TEST_REQUIRE( (text.first == 3) && (other.second == "two") );
        text.swap(other);
        D_TEST_REQUIRE( (text.first == 2) && (other.second == "three") );

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    using re_std::array;
    using re_std::complex;
    using re_std::tuple;

    // is_made
    //   trait: whether a Type can be made of an Argument, and only so where it
    // is asked for by name.
    template<typename Type,
             typename Argument>
    struct is_made
    {
        // by_itself, by_name_only
        //   constant: whether it is made by a conversion, and whether it is
        // made, but not so.
        static const bool by_itself    =
            std::is_convertible<Argument, Type>::value;
        static const bool by_name_only =
            ( (std::is_constructible<Type, Argument>::value) &&
              (!std::is_convertible<Argument, Type>::value) );
        static const bool not_at_all   =
            !std::is_constructible<Type, Argument>::value;
    };

    // unnamed
    //   struct: something whose default constructor is explicit.
    struct unnamed
    {
        explicit unnamed()
        {
        }
    };

    // no_default
    //   struct: something that has no default constructor.
    struct no_default
    {
        no_default(int)
        {
        }
    };

    // is_from_braces
    //   trait: whether {} is enough where a Type is taken.
    template<typename Type>
    struct is_from_braces
    {
        template<typename Other>
        static void take(Other);

        template<typename Other>
        static std::true_type test(decltype(take<Other>({}))*);

        template<typename Other>
        static std::false_type test(...);

        static const bool value = decltype(test<Type>(nullptr))::value;
    };

    /*
    tests_pair_explicit
      A constructor is there where both members can be made, and is explicit
    where one of them would have to be asked for by name.
    */
    bool
    tests_pair_explicit()
    {
        typedef std::unique_ptr<int> Owner;

        // of another pair
        D_TEST_REQUIRE(
            (is_made<pair<long, std::string>,
                     pair<int, const char*> >::by_itself));
        D_TEST_REQUIRE(
            (is_made<pair<by_name, int>, pair<int, int> >::by_name_only));
        D_TEST_REQUIRE(
            (is_made<pair<int, Owner>, pair<int, int*> >::by_name_only));
        D_TEST_REQUIRE(
            (is_made<pair<int, int*>, pair<int, int> >::not_at_all));
        D_TEST_REQUIRE(
            (is_made<pair<int, Owner>, const pair<int, Owner>&>::not_at_all));
        D_TEST_REQUIRE(
            (is_made<pair<int, Owner>, pair<int, Owner> >::by_itself));

        // of what stands for one
        D_TEST_REQUIRE(
            (is_made<pair<long, long>, tuple<int, int> >::by_itself));
        D_TEST_REQUIRE(
            (is_made<pair<by_name, long>, tuple<int, int> >::by_name_only));
        D_TEST_REQUIRE(
            (is_made<pair<long, long>, tuple<int, int, int> >::not_at_all));
        D_TEST_REQUIRE((is_made<pair<long, long>, array<int, 2> >::by_itself));
        D_TEST_REQUIRE((is_made<pair<long, long>, array<int, 3> >::not_at_all));
        D_TEST_REQUIRE(
            (is_made<pair<double, double>, complex<float> >::by_itself));

        // of two values
        D_TEST_REQUIRE(
            (std::is_constructible<pair<by_name, int>, int, int>::value));
        D_TEST_REQUIRE(
            (!std::is_constructible<pair<int*, int>, int, int>::value));

        // of nothing
        D_TEST_REQUIRE((is_from_braces<pair<int, std::string> >::value));
        D_TEST_REQUIRE(
            (std::is_default_constructible<pair<int, unnamed> >::value));
        D_TEST_REQUIRE((!is_from_braces<pair<int, unnamed> >::value));
        D_TEST_REQUIRE(
            (!std::is_default_constructible<pair<int, no_default> >::value));
        D_TEST_REQUIRE(
            (!std::is_default_constructible<pair<int&, int> >::value));

        return true;
    }

    /*
    tests_pair_moved
      What can only be moved goes into a pair and out of one, and a member that
    is a reference stays bound to what it was.
    */
    bool
    tests_pair_moved()
    {
        typedef std::unique_ptr<int> Owner;

        pair<Owner, int>        first(Owner(new int(1)), 2);
        pair<Owner, long>       second(re_std::move(first));
        pair<Owner, long>       third;
        const pair<Owner, long> fourth(Owner(new int(4)), 5);

        D_TEST_REQUIRE( (!first.first) && (*second.first == 1) );
        third = re_std::move(second);
        D_TEST_REQUIRE( (!second.first) && (*third.first == 1) );
        third = pair<Owner, int>(Owner(new int(3)), 6);
        D_TEST_REQUIRE( (*third.first == 3) && (third.second == 6) );
        D_TEST_REQUIRE(*fourth.first == 4);

        // a pair of references is moved, and turned into another, as it is
        int              a = 1;
        int              b = 2;
        pair<int&, int&> both(a, b);
        pair<int&, int&> moved(re_std::move(both));
        pair<int&, long> other(re_std::move(moved));

        D_TEST_REQUIRE( (&moved.first == &a) && (&moved.second == &b) );
        D_TEST_REQUIRE( (&other.first == &a) && (other.second == 2) );

        // the text of a pair that is given away is moved
        std::string                    text(100, 'x');
        const char* const              room = text.data();
        pair<std::string, int>         source(re_std::move(text), 1);
        const pair<std::string, short> target(re_std::move(source));

        D_TEST_REQUIRE( (target.first.data() == room) &&
                        (target.second == 1) );

        return true;
    }

    /*
    tests_pair_assigned
      Assigning to a pair of references assigns to what they refer to, and can
    be done though the pair is const.
    */
    bool
    tests_pair_assigned()
    {
        int                    a = 1;
        int                    b = 2;
        int                    c = 3;
        int                    d = 4;
        pair<int&, int&>       here(a, b);
        const pair<int&, int&> there(c, d);

        here = there;
        D_TEST_REQUIRE( (a == 3) && (b == 4) );
        there = pair<int, int>(5, 6);
        D_TEST_REQUIRE( (c == 5) && (d == 6) );
        there = here;
        D_TEST_REQUIRE( (c == 3) && (d == 4) );
        D_TEST_REQUIRE( (&here.first == &a) && (&there.second == &d) );

        a = 7;
        swap(here, there);
        D_TEST_REQUIRE( (a == 3) && (c == 7) );
        there.swap(pair<int&, int&>(a, b));
        D_TEST_REQUIRE( (a == 7) && (c == 3) );

        // what stands for a pair
        array<short, 2> numbers = { { 8, 9 } };

        here = numbers;
        D_TEST_REQUIRE( (a == 8) && (b == 9) );
        there = re_std::make_tuple(10, 11L);
        D_TEST_REQUIRE( (c == 10) && (d == 11) );

        // what cannot be done is not there
        D_TEST_REQUIRE(
            (std::is_assignable<const pair<int&, int&>&,
                                pair<int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_assignable<const pair<int&, int>&,
                                 pair<int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_copy_assignable<pair<const int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_move_assignable<pair<const int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_copy_assignable<
                pair<std::unique_ptr<int>, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_assignable<pair<int*, int>&, pair<int, int> >::value));

        return true;
    }

    /*
    tests_pair_like
      A pair is made of a tuple of two, of an array of two and of a complex
    number, whose parts are copied, moved or passed on as they are given.
    */
    bool
    tests_pair_like()
    {
        typedef std::unique_ptr<int> Owner;

        const tuple<int, const char*>  letters(1, "one");
        const pair<long, std::string>  text(letters);
        tuple<Owner, int>              owned(Owner(new int(2)), 3);
        const pair<Owner, int>         owner(re_std::move(owned));

        D_TEST_REQUIRE( (text.first == 1) && (text.second == "one") );
        D_TEST_REQUIRE( (*owner.first == 2) && (owner.second == 3) );
        D_TEST_REQUIRE(!re_std::get<0>(owned));

        // a tuple of references makes a pair of them
        int                    a = 4;
        int                    b = 5;
        const pair<int&, int&> tied(re_std::tie(a, b));

        D_TEST_REQUIRE( (&tied.first == &a) && (&tied.second == &b) );

        // an array hands its elements over, unless they are const
        array<Owner, 2>             owners = { { Owner(new int(6)),
                                                 Owner(new int(7)) } };
        const pair<Owner, Owner>    both(re_std::move(owners));
        const array<const int, 2>   fixed = { { 8, 9 } };
        const pair<int, const int&> numbers(fixed);

        D_TEST_REQUIRE( (*both.first == 6) && (*both.second == 7) );
        D_TEST_REQUIRE( (!owners[0]) && (!owners[1]) );
        D_TEST_REQUIRE( (numbers.first == 8) &&
                        (&numbers.second == &fixed[1]) );

        const pair<double, double> parts(complex<float>(1.5f, -2.0f));

        D_TEST_REQUIRE( (parts.first == 1.5) && (parts.second == -2.0) );

        return true;
    }

    // twice
    //   struct: two numbers, made of two references and of nothing else.
    struct twice
    {
        int sum;

        twice(
            int& _first,
            int& _second
        )
            : sum(_first + _second)
        {
            _first = 0;
        }

        twice(const twice&)            = delete;
        twice& operator=(const twice&) = delete;
    };

    /*
    tests_pair_pieces
      Each member is made of the elements of a tuple, where it stands: what can
    be neither copied nor moved too, and of nothing where the tuple is empty.
    */
    bool
    tests_pair_pieces()
    {
        int                            a = 1;
        int                            b = 2;
        const pair<twice, std::string> made(
            re_std::piecewise_construct,
            re_std::forward_as_tuple(a, b),
            re_std::forward_as_tuple(3u, 'x'));
        const pair<std::string, twice> other(
            re_std::piecewise_construct,
            re_std::tuple<>(),
            re_std::tie(b, b));

        D_TEST_REQUIRE( (made.first.sum == 3) && (made.second == "xxx") );
        D_TEST_REQUIRE( (a == 0) && (b == 0) );
        D_TEST_REQUIRE( (other.first.empty()) && (other.second.sum == 4) );

        return true;
    }

    /*
    tests_pair_truth
      A pair is copied and moved trivially if its members are, and says that it
    does not throw only where they do not.
    */
    bool
    tests_pair_truth()
    {
        typedef pair<int, char>        Plain;
        typedef pair<std::string, int> Text;

        D_TEST_REQUIRE(std::is_trivially_copy_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_trivially_move_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_trivially_destructible<Plain>::value);
        D_TEST_REQUIRE(std::is_nothrow_default_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_nothrow_copy_assignable<Plain>::value);

        // moving a string does not throw, and making one does
        D_TEST_REQUIRE(std::is_nothrow_move_constructible<Text>::value);
        D_TEST_REQUIRE(!std::is_nothrow_copy_constructible<Text>::value);
        D_TEST_REQUIRE(
            (!std::is_nothrow_constructible<
                Text,
                pair<const char*, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_nothrow_assignable<
                Text&,
                pair<const char*, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_nothrow_constructible<Text, const char*, int>::value));

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // from C++20 it is assigned trivially too, but for references
            D_TEST_REQUIRE(std::is_trivially_copyable<Plain>::value);
            D_TEST_REQUIRE(
                (std::is_trivially_copyable<pair<Plain, double*> >::value));
            D_TEST_REQUIRE(!std::is_trivially_copyable<Text>::value);
            D_TEST_REQUIRE(
                (!std::is_trivially_copyable<pair<int&, int> >::value));
            D_TEST_REQUIRE(
                (std::is_copy_assignable<pair<int&, int> >::value));
        #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    /*
    tests_pair_deduced
      A pair is deduced from what it is made of, and taken apart by a structured
    binding.
    */
    bool
    tests_pair_deduced()
    {
        pair  made(1, "one");
        auto& [number, text] = made;

        D_TEST_REQUIRE(
            (std::is_same_v<decltype(made), pair<int, const char*> >));
        number = 2;
        D_TEST_REQUIRE( (made.first == 2) && (text[0] == 'o') );

        const pair same(made);

        D_TEST_REQUIRE((std::is_same_v<decltype(same),
                                       const pair<int, const char*> >));

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // unordered
    //   struct: something that cannot be compared.
    struct unordered
    {};

    /*
    pair_in_constant
      What a pair does in a constant expression.
    */
    constexpr
    bool
    pair_in_constant()
    {
        int                    a = 1;
        int                    b = 2;
        pair<int, int>         values(3, 4);
        const pair<int&, int&> tied(a, b);

        tied = values;
        values.swap(values);
        values = pair<short, short>(5, 6);
        swap(values, values);

        const array<int, 2> numbers = { { 7, 8 } };
        pair<long, long>    wide(numbers);

        wide = re_std::make_tuple(a, values.second);

        return ( (a == 3)                         &&
                 (wide == pair<int, char>(3, 6))  &&
                 (wide < values)                  &&
                 ((wide <=> values) < 0) );
    }

    /*
    tests_pair_constant
      All of it works in a constant expression, and a pair has no order where a
    member has none.
    */
    bool
    tests_pair_constant()
    {
        static_assert(pair_in_constant());

        D_TEST_REQUIRE(pair_in_constant());
        D_TEST_REQUIRE((std::three_way_comparable<pair<int, char> >));
        D_TEST_REQUIRE((!std::three_way_comparable<pair<int, unordered> >));
        D_TEST_REQUIRE((!std::totally_ordered<pair<int, unordered> >));

        #if RE_STD_LANG_IS_CPP26_OR_HIGHER
            D_TEST_REQUIRE((!std::equality_comparable<pair<int, unordered> >));
        #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    // noting
    //   struct: an object that knows how it was made.
    struct noting
    {
        char how = 'n';

        noting() = default;

        noting(const noting&)
            : how('c')
        {}

        noting(noting&)
            : how('l')
        {}

        noting(noting&&)
            : how('m')
        {}

        noting(const noting&&)
            : how('r')
        {}
    };

    /*
    tests_pair_passes_on
      From C++23 a pair passes on its members as they are, {} stands for a value
    that is moved, and no reference is bound to what is gone at once.
    */
    bool
    tests_pair_passes_on()
    {
        pair<noting, noting>       source;
        const pair<noting, noting> fixed;

        D_TEST_REQUIRE((pair<noting, noting>(source).first.how == 'l'));
        D_TEST_REQUIRE((pair<noting, noting>(fixed).first.how == 'c'));
        D_TEST_REQUIRE(
            (pair<noting, noting>(re_std::move(source)).second.how == 'm'));
        D_TEST_REQUIRE((pair<noting, int>({}, 1).first.how == 'm'));

        // references to what a pair has
        pair<int, long>         values(1, 2);
        const pair<int&, long&> parts(values);

        parts.first = 3;
        D_TEST_REQUIRE( (values.first == 3) &&
                        (&parts.second == &values.second) );

        #if RE_STD_HAS_REFERENCE_CONSTRUCTS_FROM_TEMPORARY
            typedef pair<const std::string&, int> View;

            D_TEST_REQUIRE((std::is_constructible_v<View, std::string&, int>));
            D_TEST_REQUIRE((!std::is_constructible_v<View, const char*, int>));
            D_TEST_REQUIRE(
                (!std::is_constructible_v<View, pair<const char*, int> >));
        #endif

        // what two pairs have in common
        D_TEST_REQUIRE((std::is_same_v<
            re_std::common_type_t<pair<int, char>, pair<char, long> >,
            pair<int, long> >));
        D_TEST_REQUIRE((std::is_same_v<
            re_std::common_reference_t<pair<const int, char>&,
                                       pair<int, char>&>,
            pair<const int&, char&> >));

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec EVERY[] =
    {
        D_TEST_CASE(tests_pair_made, "made, assigned, compared, swapped")
    };
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const struct dj_test_case_spec LATER[] =
        {
            D_TEST_CASE(tests_pair_explicit, "which constructors there are"),
            D_TEST_CASE(tests_pair_moved, "what is moved and what stays"),
            D_TEST_CASE(tests_pair_assigned, "references, and a const pair"),
            D_TEST_CASE(tests_pair_like, "what stands for a pair"),
            D_TEST_CASE(tests_pair_pieces, "members made in their place"),
            D_TEST_CASE(tests_pair_truth, "what a trait says of it")
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
            ,
            D_TEST_CASE(tests_pair_deduced, "deduced and taken apart")
    #endif
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            ,
            D_TEST_CASE(tests_pair_constant, "in a constant expression")
    #endif
    #if RE_STD_LANG_IS_CPP23_OR_HIGHER
            ,
            D_TEST_CASE(tests_pair_passes_on, "members passed on as they are")
    #endif
        };
    #endif
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "every",
          "what is there at every level",
          EVERY,
          sizeof(EVERY) / sizeof(EVERY[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        { "later",
          "what C++11 and later levels add",
          LATER,
          sizeof(LATER) / sizeof(LATER[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    #endif
    };
    static const struct dj_test_module_spec MODULE =
    {
        "pair",
        "two values as one",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's pair",
                              modules,
                              1);
}
