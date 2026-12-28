/*******************************************************************************
* djinterp [re_std]                                              tuple_tests.cpp
*
*   re_std's tuple: which constructors it has for which elements, and which of
* them are explicit; what a tuple of one takes for its element; elements that
* take an allocator; what is moved, what is copied and what stays bound to what
* it was; assignment through references, to a const tuple too; tuple_cat, apply
* and make_from_tuple; comparison with other types; how much room one takes;
* that a trait tells the truth about it; and what C++17, C++20 and C++23 add.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/tuple/tuple_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <functional>   // std::less
#include <limits>       // std::numeric_limits
#include <memory>       // std::unique_ptr
#include <string>       // std::string
#include <type_traits>  // std::is_constructible, std::is_convertible ...
#include <utility>      // std::declval
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/array/array_umbrella"  // array
#include "../../../../inc/re_std/cpp/complex/complex"       // complex
#include "../../../../inc/re_std/cpp/tuple/tuple"           // the module
#include "../../../../inc/re_std/cpp/utility/utility.hpp"   // pair, move


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::array;
    using re_std::complex;
    using re_std::get;
    using re_std::pair;
    using re_std::tuple;

    // owner
    //   type: something that can only be moved.
    typedef std::unique_ptr<int> owner;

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
    tests_tuple_made
      A tuple is made of nothing, of its values, of a tuple of other types and
    of a pair, and gives an element by its number and by its type.
    */
    bool
    tests_tuple_made()
    {
        const tuple<int, const char*, char> letters(1, "one", 'a');
        tuple<long, std::string, int>       text(letters);
        const pair<int, const char*>        two(2, "two");
        const tuple<long, std::string>      other(two);
        const tuple<int, int*>              nothing;
        const tuple<>                       empty;

        D_TEST_REQUIRE( (get<0>(nothing) == 0) && (!get<1>(nothing)) );
        D_TEST_REQUIRE( (get<0>(text) == 1)      &&
                        (get<1>(text) == "one")  &&
                        (get<2>(text) == 'a') );
        D_TEST_REQUIRE( (get<0>(other) == 2) && (get<1>(other) == "two") );
        D_TEST_REQUIRE(tuple<>(empty) == empty);

        // by type, where there is one of it
        D_TEST_REQUIRE( (get<char>(letters) == 'a') &&
                        (get<std::string>(text) == "one") );
        get<long>(text) = 4;
        D_TEST_REQUIRE(get<0>(text) == 4);

        // the size, and the types of the elements
        D_TEST_REQUIRE(
            (re_std::tuple_size<const tuple<int, char, long> >::value == 3));
        D_TEST_REQUIRE((std::is_same<
            re_std::tuple_element<1, const tuple<int, char> >::type,
            const char>::value));

        tuple<long, std::string, int> last(5, "five", 6);

        swap(text, last);
        D_TEST_REQUIRE( (get<1>(text) == "five") && (get<1>(last) == "one") );
        text.swap(last);
        D_TEST_REQUIRE( (get<0>(text) == 4) && (get<2>(last) == 6) );

        return true;
    }

    // is_made
    //   trait: whether a Type can be made of an Argument, and only so where it
    // is asked for by name.
    template<typename Type,
             typename Argument>
    struct is_made
    {
        // by_itself, by_name_only, not_at_all
        //   constant: whether it is made by a conversion, whether it is made,
        // but not so, and whether it cannot be.
        static const bool by_itself    =
            std::is_convertible<Argument, Type>::value;
        static const bool by_name_only =
            ( (std::is_constructible<Type, Argument>::value) &&
              (!std::is_convertible<Argument, Type>::value) );
        static const bool not_at_all   =
            !std::is_constructible<Type, Argument>::value;
    };

    // is_from_braces
    //   trait: whether braces around the Arguments are enough where a Type is
    // taken.
    template<typename    Type,
             typename... Arguments>
    struct is_from_braces
    {
        template<typename Other>
        static void take(Other);

        template<typename Other>
        static std::true_type
        test(decltype(take<Other>({ std::declval<Arguments>()... }))*);

        template<typename Other>
        static std::false_type test(...);

        static const bool value = decltype(test<Type>(nullptr))::value;
    };

    // unnamed
    //   struct: something whose default constructor is explicit.
    struct unnamed
    {
        explicit unnamed()
        {
        }
    };

    /*
    tests_tuple_explicit
      A constructor is there where every element can be made, and is explicit
    where one of them would have to be asked for by name.
    */
    bool
    tests_tuple_explicit()
    {
        // of values
        D_TEST_REQUIRE((is_from_braces<tuple<int, long>, int, int>::value));
        D_TEST_REQUIRE((!is_from_braces<tuple<int, by_name>, int, int>::value));
        D_TEST_REQUIRE(
            (std::is_constructible<tuple<int, by_name>, int, int>::value));
        D_TEST_REQUIRE(
            (!std::is_constructible<tuple<int, int*>, int, int>::value));
        D_TEST_REQUIRE((!std::is_constructible<tuple<int, int>, int>::value));

        // of nothing
        D_TEST_REQUIRE((is_from_braces<tuple<int, std::string> >::value));
        D_TEST_REQUIRE(
            (std::is_default_constructible<tuple<int, unnamed> >::value));
        D_TEST_REQUIRE((!is_from_braces<tuple<int, unnamed> >::value));
        D_TEST_REQUIRE(
            (!std::is_default_constructible<tuple<int, by_name> >::value));
        D_TEST_REQUIRE(
            (!std::is_default_constructible<tuple<int, int&> >::value));

        // of another tuple
        D_TEST_REQUIRE(
            (is_made<tuple<long, std::string>,
                     tuple<int, const char*> >::by_itself));
        D_TEST_REQUIRE(
            (is_made<tuple<int, by_name>, tuple<int, int> >::by_name_only));
        D_TEST_REQUIRE(
            (is_made<tuple<int, int*>, tuple<int, int> >::not_at_all));
        D_TEST_REQUIRE(
            (is_made<tuple<int, int>, tuple<int, int, int> >::not_at_all));
        D_TEST_REQUIRE(
            (is_made<tuple<int, owner>,
                     const tuple<int, owner>&>::not_at_all));
        D_TEST_REQUIRE(
            (is_made<tuple<int, owner>, tuple<int, owner> >::by_itself));

        // of a pair
        D_TEST_REQUIRE(
            (is_made<tuple<long, std::string>,
                     pair<int, const char*> >::by_itself));
        D_TEST_REQUIRE(
            (is_made<tuple<int, owner>, pair<int, int*> >::by_name_only));
        D_TEST_REQUIRE((is_made<tuple<int>, pair<int, int> >::not_at_all));

        return true;
    }

    // whatever
    //   struct: something that is made of anything, and knows of what.
    struct whatever
    {
        // from
        //   member: 'n' of nothing, 'c' or 'm' of another one, copied or
        // moved, 't' of a tuple, 'o' of something else.
        char from;

        whatever()
            : from('n')
        {}

        whatever(const whatever&)
            : from('c')
        {}

        whatever(whatever&&)
            : from('m')
        {}

        template<typename... Types>
        whatever(const tuple<Types...>&)
            : from('t')
        {}

        template<typename Type,
                 typename std::enable_if<
                     (std::is_arithmetic<Type>::value), int>::type = 0>
        whatever(Type)
            : from('o')
        {}
    };

    /*
    tests_tuple_one
      A tuple of one is made of its element, of a tuple of another one, and of a
    whole tuple where that is what its element can be made of.
    */
    bool
    tests_tuple_one()
    {
        const tuple<int>       number(1);
        const tuple<long>      wide(number);
        const tuple<whatever>  first(2);
        const tuple<whatever>  copy(first);
        const tuple<whatever>  whole(number);
        tuple<whatever>        given;
        const tuple<whatever>  moved(re_std::move(given));

        D_TEST_REQUIRE( (get<0>(wide) == 1) && (get<0>(first).from == 'o') );
        D_TEST_REQUIRE( (get<0>(copy).from == 'c') &&
                        (get<0>(moved).from == 'm') );
        D_TEST_REQUIRE(get<0>(whole).from == 't');

        // a tuple in a tuple
        const tuple<tuple<int> >   inner(number);
        const tuple<tuple<long> >  other(inner);

        D_TEST_REQUIRE( (get<0>(get<0>(inner)) == 1) &&
                        (get<0>(get<0>(other)) == 1) );

        // a value is enough where a tuple of one is taken, if it converts
        D_TEST_REQUIRE((is_made<tuple<long>, int>::by_itself));
        D_TEST_REQUIRE((is_made<tuple<by_name>, int>::by_name_only));
        D_TEST_REQUIRE((is_made<tuple<int*>, int>::not_at_all));

        return true;
    }

    // numbered
    //   struct: stands for an allocator, and has a number.
    struct numbered
    {
        int number;
    };

    // takes_first, takes_last
    //   struct: a value that takes an allocator before what it is made of, and
    // one that takes it after.
    struct takes_first
    {
        typedef numbered allocator_type;

        int value;
        int number;

        takes_first()
            : value(0),
              number(0)
        {}

        takes_first(
            int _value
        )
            : value(_value),
              number(0)
        {}

        takes_first(
            re_std::allocator_arg_t,
            const numbered& _allocator
        )
            : value(0),
              number(_allocator.number)
        {}

        takes_first(
            re_std::allocator_arg_t,
            const numbered& _allocator,
            int             _value
        )
            : value(_value),
              number(_allocator.number)
        {}

        takes_first(
            re_std::allocator_arg_t,
            const numbered&    _allocator,
            const takes_first& _other
        )
            : value(_other.value),
              number(_allocator.number)
        {}
    };

    struct takes_last
    {
        typedef numbered allocator_type;

        int value;
        int number;

        takes_last()
            : value(0),
              number(0)
        {}

        takes_last(
            int _value
        )
            : value(_value),
              number(0)
        {}

        explicit takes_last(
            const numbered& _allocator
        )
            : value(0),
              number(_allocator.number)
        {}

        takes_last(
            int             _value,
            const numbered& _allocator
        )
            : value(_value),
              number(_allocator.number)
        {}

        takes_last(
            const takes_last& _other,
            const numbered&   _allocator
        )
            : value(_other.value),
              number(_allocator.number)
        {}
    };

    /*
    tests_tuple_allocator
      Every constructor can be given an allocator, which goes to the elements
    that take one, wherever they take it, and to no other.
    */
    bool
    tests_tuple_allocator()
    {
        typedef tuple<takes_first, int, takes_last> Three;

        const numbered seven = { 7 };
        const Three    nothing(re_std::allocator_arg, seven);
        const Three    values(re_std::allocator_arg, seven, 1, 2, 3);
        const Three    copy(re_std::allocator_arg, seven, Three(4, 5, 6));
        const Three    other(re_std::allocator_arg,
                             seven,
                             tuple<short, char, int>(short(8), 'a', 9));

        D_TEST_REQUIRE( (get<0>(nothing).number == 7)  &&
                        (get<1>(nothing) == 0)         &&
                        (get<2>(nothing).number == 7) );
        D_TEST_REQUIRE( (get<0>(values).number == 7)  &&
                        (get<0>(values).value == 1)   &&
                        (get<1>(values) == 2)         &&
                        (get<2>(values).number == 7)  &&
                        (get<2>(values).value == 3) );
        D_TEST_REQUIRE( (get<0>(copy).number == 7)  &&
                        (get<0>(copy).value == 4)   &&
                        (get<2>(copy).number == 7)  &&
                        (get<2>(copy).value == 6) );
        D_TEST_REQUIRE( (get<0>(other).number == 7)  &&
                        (get<0>(other).value == 8)   &&
                        (get<1>(other) == 'a')       &&
                        (get<2>(other).value == 9) );

        // of a pair, and of a tuple that is given away
        const tuple<takes_last, owner> two(
            re_std::allocator_arg,
            seven,
            pair<int, owner>(1, owner(new int(2))));
        tuple<owner, takes_first>      source(owner(new int(3)), 4);
        const tuple<owner, takes_first> moved(re_std::allocator_arg,
                                              seven,
                                              re_std::move(source));

        D_TEST_REQUIRE( (get<0>(two).number == 7) && (*get<1>(two) == 2) );
        D_TEST_REQUIRE( (*get<0>(moved) == 3)        &&
                        (!get<0>(source))            &&
                        (get<1>(moved).number == 7)  &&
                        (get<1>(moved).value == 4) );

        return true;
    }

    /*
    tests_tuple_moved
      What can only be moved goes into a tuple and out of one, and an element
    that is a reference stays bound to what it was.
    */
    bool
    tests_tuple_moved()
    {
        tuple<owner, int, owner>  first(owner(new int(1)), 2, nullptr);
        tuple<owner, long, owner> second(re_std::move(first));
        tuple<owner, long, owner> third;

        D_TEST_REQUIRE( (!get<0>(first)) && (*get<0>(second) == 1) );
        third = re_std::move(second);
        D_TEST_REQUIRE( (!get<0>(second)) && (*get<0>(third) == 1) );

        const owner taken(get<0>(re_std::move(third)));

        D_TEST_REQUIRE( (*taken == 1) && (!get<0>(third)) );

        // a tuple of references is moved, and turned into another, as it is
        int               a = 1;
        int               b = 2;
        tuple<int&, int&> both(a, b);
        tuple<int&, int&> moved(re_std::move(both));
        tuple<int&, long> other(re_std::move(moved));

        D_TEST_REQUIRE( (&get<0>(moved) == &a) && (&get<1>(moved) == &b) );
        D_TEST_REQUIRE( (&get<0>(other) == &a) && (get<1>(other) == 2) );

        // the text of a tuple that is given away is moved
        std::string                     text(100, 'x');
        const char* const               room = text.data();
        tuple<std::string, int>         source(re_std::move(text), 1);
        const tuple<std::string, short> target(re_std::move(source));

        D_TEST_REQUIRE(get<0>(target).data() == room);

        // what is passed on keeps its kind
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::forward_as_tuple(a, 1, re_std::move(b))),
            tuple<int&, int&&, int&&> >::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(get<0>(re_std::declval<const tuple<int>&&>())),
            const int&&>::value));

        return true;
    }

    /*
    tests_tuple_assigned
      Assigning to a tuple of references assigns to what they refer to, and can
    be done though the tuple is const.
    */
    bool
    tests_tuple_assigned()
    {
        int                     a = 1;
        int                     b = 2;
        int                     c = 3;
        int                     d = 4;
        tuple<int&, int&>       here(a, b);
        const tuple<int&, int&> there(c, d);

        here = there;
        D_TEST_REQUIRE( (a == 3) && (b == 4) );
        there = tuple<int, long>(5, 6L);
        D_TEST_REQUIRE( (c == 5) && (d == 6) );
        there = pair<short, char>(short(7), 'a');
        D_TEST_REQUIRE( (c == 7) && (d == 'a') );
        there = here;
        D_TEST_REQUIRE( (c == 3) && (d == 4) && (&get<0>(here) == &a) );

        a = 8;
        swap(here, there);
        D_TEST_REQUIRE( (a == 3) && (c == 8) );

        // to what is tied, but for what is ignored
        std::string text;

        re_std::tie(a, re_std::ignore, text) =
            re_std::make_tuple(9, 10, "text");
        D_TEST_REQUIRE( (a == 9) && (text == "text") );
        re_std::tie(a, b) = pair<int, int>(11, 12);
        D_TEST_REQUIRE( (a == 11) && (b == 12) );

        // what cannot be done is not there
        D_TEST_REQUIRE(
            (!std::is_assignable<const tuple<int&, int>&,
                                 tuple<int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_copy_assignable<tuple<const int, int> >::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<tuple<owner, int> >::value));
        D_TEST_REQUIRE((std::is_move_assignable<tuple<owner, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_assignable<tuple<int, int>&,
                                 tuple<int, int, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_assignable<tuple<int*, int>&, tuple<int, int> >::value));

        return true;
    }

    /*
    tests_tuple_like
      A tuple is made of what stands for one, an array or a complex number, and
    is assigned it.
    */
    bool
    tests_tuple_like()
    {
        array<owner, 2>                 owners = { { owner(new int(1)),
                                                     owner(new int(2)) } };
        const tuple<owner, owner>       both(re_std::move(owners));
        const array<const int, 3>       fixed = { { 3, 4, 5 } };
        const tuple<int, long, char>    numbers(fixed);
        tuple<double, double>           parts(complex<float>(1.5f, -2.0f));

        D_TEST_REQUIRE( (*get<0>(both) == 1) && (*get<1>(both) == 2) );
        D_TEST_REQUIRE(!owners[0]);
        D_TEST_REQUIRE( (get<0>(numbers) == 3)  &&
                        (get<1>(numbers) == 4)  &&
                        (get<2>(numbers) == 5) );
        D_TEST_REQUIRE( (get<0>(parts) == 1.5) && (get<1>(parts) == -2.0) );

        const array<float, 2> other = { { 6.0f, 7.0f } };

        parts = other;
        D_TEST_REQUIRE( (get<0>(parts) == 6.0) && (get<1>(parts) == 7.0) );
        D_TEST_REQUIRE((is_made<tuple<int, int>, array<int, 3> >::not_at_all));

        return true;
    }

    // counted
    //   struct: something that knows how often it was copied and moved on its
    // way.
    struct counted
    {
        int copied;
        int moved;

        counted()
            : copied(0),
              moved(0)
        {}

        counted(
            const counted& _other
        )
            : copied(_other.copied + 1),
              moved(_other.moved)
        {}

        counted(
            counted&& _other
        )
            : copied(_other.copied),
              moved(_other.moved + 1)
        {}
    };

    /*
    tests_tuple_joined
      tuple_cat joins tuples, and what stands for one, of any number, and makes
    each element once, of the one it comes from.
    */
    bool
    tests_tuple_joined()
    {
        int                                    a = 1;
        const tuple<int, const char*>          first(2, "two");
        const array<short, 2>                  numbers = { { 3, 4 } };
        const tuple<int, const char*, int&,
                    char, long, short, short>  all =
            re_std::tuple_cat(first,
                              re_std::tie(a),
                              tuple<>(),
                              pair<char, long>('b', 5L),
                              numbers);

        D_TEST_REQUIRE( (get<0>(all) == 2)   && (&get<2>(all) == &a)  &&
                        (get<3>(all) == 'b') && (get<4>(all) == 5)    &&
                        (get<5>(all) == 3)   && (get<6>(all) == 4) );

        // const of the whole is not const of a part
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::tuple_cat(first, tuple<const int>(1))),
            tuple<int, const char*, const int> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(re_std::tuple_cat()),
                                     tuple<> >::value));

        // what is given away is moved, what is not is copied, and once each
        const tuple<counted>          kept;
        const tuple<counted, counted, owner> joined(
            re_std::tuple_cat(kept,
                              tuple<counted>(),
                              tuple<owner>(owner(new int(6)))));

        D_TEST_REQUIRE( (get<0>(joined).copied == 1)  &&
                        (get<1>(joined).copied == 0)  &&
                        (*get<2>(joined) == 6) );

        #if RE_STD_LANG_IS_CPP17_OR_HIGHER
            // and there is no other move, where a result is not moved
            D_TEST_REQUIRE( (get<0>(joined).moved == 0) &&
                            (get<1>(joined).moved == 1) );
        #endif

        return true;
    }

    // adder
    //   struct: a function object, and one that has a member function.
    struct adder
    {
        int sum;

        explicit adder(
            int _sum
        )
            : sum(_sum)
        {}

        adder(
            int          _sum,
            const owner& _owner
        )
            : sum(_sum + *_owner)
        {}

        int
        operator()(
            int  _first,
            long _second
        ) const RE_STD_NOEXCEPT
        {
            return (sum + _first + static_cast<int>(_second));
        }

        int
        with(
            int _other
        ) const
        {
            return (sum + _other);
        }
    };

    /*
    tests_tuple_applied
      apply calls a function with the elements for its arguments, and
    make_from_tuple makes an object of them.
    */
    bool
    tests_tuple_applied()
    {
        const adder          one(1);
        const pair<int, int> two(2, 3);

        D_TEST_REQUIRE(re_std::apply(one, tuple<int, long>(4, 5L)) == 10);
        D_TEST_REQUIRE(re_std::apply(one, two) == 6);
        D_TEST_REQUIRE(
            re_std::apply(&adder::with, re_std::make_tuple(one, 7)) == 8);

        // it throws nothing where the call does not
        D_TEST_REQUIRE(noexcept(re_std::apply(one, two)));
        D_TEST_REQUIRE(
            !noexcept(re_std::apply(&adder::with, tuple<adder, int>(one, 7))));

        const adder made = re_std::make_from_tuple<adder>(
            re_std::forward_as_tuple(8, owner(new int(9))));

        D_TEST_REQUIRE(made.sum == 17);
        D_TEST_REQUIRE(re_std::make_from_tuple<std::string>(
                           tuple<unsigned int, char>(3u, 'x')) == "xxx");

        return true;
    }

    /*
    tests_tuple_compared
      Two tuples need not be of one type to be compared; the first elements that
    differ say which is less, and those after them are not asked.
    */
    bool
    tests_tuple_compared()
    {
        const tuple<int, std::string, char> first(1, "one", 'a');
        const tuple<long, const char*, int> same(1L, "one", 'a');
        const tuple<int, const char*, int>  more(1, "two", 0);

        D_TEST_REQUIRE( (first == same) && (!(first != same)) );
        D_TEST_REQUIRE( (first != more) && (!(first == more)) );
        D_TEST_REQUIRE( (first < more)  && (first <= more) &&
                        (more > first)  && (more >= first) );
        D_TEST_REQUIRE( (!(more < first)) && (first <= same) &&
                        (first >= same)   && (!(first < same)) );

        // what is not a number is in no order with itself
        const double         nan = std::numeric_limits<double>::quiet_NaN();
        const tuple<double>  none(nan);

        D_TEST_REQUIRE( (!(none == none)) && (none != none) &&
                        (!(none < none)) );

        return true;
    }

    // empty, sealed
    //   struct: something that takes no room, and the same as a class from
    // which no other can be derived.
    struct empty
    {};

    struct sealed final
    {};

    /*
    tests_tuple_truth
      An element that is empty takes no room; a tuple is copied and moved
    trivially if its elements are, and says that it does not throw only where
    they do not.
    */
    bool
    tests_tuple_truth()
    {
        typedef tuple<int, char, double> Plain;
        typedef tuple<std::string, int>  Text;

        D_TEST_REQUIRE(sizeof(tuple<empty, int>) == sizeof(int));
        D_TEST_REQUIRE(sizeof(tuple<int, std::less<int> >) == sizeof(int));
        D_TEST_REQUIRE(sizeof(tuple<sealed, int>) == 2 * sizeof(int));

        const tuple<empty, sealed, empty, int> mixed(empty(), sealed(),
                                                     empty(), 1);

        D_TEST_REQUIRE( (get<3>(mixed) == 1) &&
                        (&get<0>(mixed) != &get<2>(mixed)) );

        D_TEST_REQUIRE(std::is_empty<tuple<> >::value);
        D_TEST_REQUIRE(std::is_trivially_copy_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_trivially_move_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_trivially_destructible<Plain>::value);
        D_TEST_REQUIRE(std::is_nothrow_default_constructible<Plain>::value);
        D_TEST_REQUIRE(std::is_nothrow_copy_assignable<Plain>::value);

        // moving a string does not throw, and making one does
        D_TEST_REQUIRE(std::is_nothrow_move_constructible<Text>::value);
        D_TEST_REQUIRE(!std::is_nothrow_copy_constructible<Text>::value);
        D_TEST_REQUIRE(
            (!std::is_nothrow_constructible<Text, const char*, int>::value));
        D_TEST_REQUIRE(
            (!std::is_nothrow_constructible<
                Text,
                tuple<const char*, int> >::value));
        D_TEST_REQUIRE(
            (!std::is_nothrow_assignable<
                Text&,
                tuple<const char*, int> >::value));

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // from C++20 it is assigned trivially too, but for references
            D_TEST_REQUIRE(std::is_trivially_copyable<Plain>::value);
            D_TEST_REQUIRE(!std::is_trivially_copyable<Text>::value);
            D_TEST_REQUIRE(
                (!std::is_trivially_copyable<tuple<int&, int> >::value));
            D_TEST_REQUIRE(
                (std::is_copy_assignable<tuple<int&, int> >::value));
        #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    /*
    tests_tuple_deduced
      A tuple is deduced from what it is made of, and taken apart by a
    structured binding.
    */
    bool
    tests_tuple_deduced()
    {
        tuple          made(1, "one", 2.5);
        auto&          [number, text, half] = made;
        const numbered seven                = { 7 };
        const tuple    same(made);
        const tuple    two(pair<int, char>(3, 'c'));
        const tuple    with(re_std::allocator_arg, seven, 4, 'd');

        D_TEST_REQUIRE((std::is_same_v<decltype(made),
                                       tuple<int, const char*, double> >));
        D_TEST_REQUIRE(
            (std::is_same_v<decltype(same),
                            const tuple<int, const char*, double> >));
        D_TEST_REQUIRE(
            (std::is_same_v<decltype(two), const tuple<int, char> >));
        D_TEST_REQUIRE(
            (std::is_same_v<decltype(with), const tuple<int, char> >));
        number = 5;
        D_TEST_REQUIRE( (get<0>(made) == 5) && (text[0] == 'o') &&
                        (half == 2.5) );

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // unordered
    //   struct: something that cannot be compared.
    struct unordered
    {};

    /*
    tuple_in_constant
      What a tuple does in a constant expression.
    */
    constexpr
    bool
    tuple_in_constant()
    {
        int                     a = 1;
        int                     b = 2;
        tuple<int, int>         values(3, 4);
        const tuple<int&, int&> tied(a, b);

        tied = values;
        values.swap(values);
        values = tuple<short, short>(5, 6);
        swap(values, values);

        const array<int, 2> numbers = { { 7, 8 } };
        tuple<long, long>   wide(numbers);

        wide = re_std::make_tuple(a, get<1>(values));

        const tuple<int, int, long, long> all = re_std::tuple_cat(values, wide);

        return ( (a == 3)                          &&
                 (wide == tuple<int, char>(3, 6))  &&
                 (wide < values)                   &&
                 ((wide <=> values) < 0)           &&
                 (get<3>(all) == 6) );
    }

    /*
    tests_tuple_constant
      All of it works in a constant expression; a tuple is compared with what
    stands for one, and has no order where an element has none.
    */
    bool
    tests_tuple_constant()
    {
        static_assert(tuple_in_constant());

        const tuple<int, int> values(1, 2);
        const array<long, 2>  numbers = { { 1, 3 } };

        D_TEST_REQUIRE(tuple_in_constant());
        D_TEST_REQUIRE( (values == pair<int, char>(1, 2))  &&
                        (pair<int, char>(1, 2) == values)  &&
                        (values != numbers)                &&
                        (values < numbers)                 &&
                        (numbers > values) );
        D_TEST_REQUIRE((std::three_way_comparable<tuple<int, char> >));
        D_TEST_REQUIRE((!std::three_way_comparable<tuple<int, unordered> >));
        D_TEST_REQUIRE((!std::totally_ordered<tuple<int, unordered> >));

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
    tests_tuple_passes_on
      From C++23 a tuple passes on its elements as they are, and no reference is
    bound to what is gone at once.
    */
    bool
    tests_tuple_passes_on()
    {
        typedef tuple<noting, long> Noting;

        tuple<noting, int>       source;
        const tuple<noting, int> fixed;

        D_TEST_REQUIRE(get<0>(Noting(source)).how == 'l');
        D_TEST_REQUIRE(get<0>(Noting(fixed)).how == 'c');
        D_TEST_REQUIRE(get<0>(Noting(re_std::move(source))).how == 'm');
        D_TEST_REQUIRE(get<0>(Noting(re_std::move(fixed))).how == 'r');

        // references to what a tuple has
        tuple<int, long>         values(1, 2);
        const tuple<int&, long&> parts(values);

        get<0>(parts) = 3;
        D_TEST_REQUIRE( (get<0>(values) == 3) &&
                        (&get<1>(parts) == &get<1>(values)) );

        #if RE_STD_HAS_REFERENCE_CONSTRUCTS_FROM_TEMPORARY
            typedef tuple<const std::string&, int> View;

            D_TEST_REQUIRE((std::is_constructible_v<View, std::string&, int>));
            D_TEST_REQUIRE((!std::is_constructible_v<View, const char*, int>));
            D_TEST_REQUIRE(
                (!std::is_constructible_v<View, tuple<const char*, int> >));
        #endif

        // what two tuples have in common
        D_TEST_REQUIRE((std::is_same_v<
            re_std::common_type_t<tuple<int, char>, tuple<char, long> >,
            tuple<int, long> >));
        D_TEST_REQUIRE((std::is_same_v<
            re_std::common_reference_t<tuple<const int, char>&,
                                       pair<int, char>&>,
            tuple<const int&, char&> >));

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

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_tuple_made, "made, and its elements"),
        D_TEST_CASE(tests_tuple_explicit, "which constructors there are"),
        D_TEST_CASE(tests_tuple_one, "a tuple of one"),
        D_TEST_CASE(tests_tuple_allocator, "elements with an allocator"),
        D_TEST_CASE(tests_tuple_moved, "what is moved and what stays"),
        D_TEST_CASE(tests_tuple_assigned, "references, and a const tuple"),
        D_TEST_CASE(tests_tuple_like, "what stands for a tuple"),
        D_TEST_CASE(tests_tuple_joined, "tuples joined"),
        D_TEST_CASE(tests_tuple_applied, "called with, and made of, one"),
        D_TEST_CASE(tests_tuple_compared, "compared"),
        D_TEST_CASE(tests_tuple_truth, "its room, and what a trait says")
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        ,
        D_TEST_CASE(tests_tuple_deduced, "deduced and taken apart")
    #endif
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        ,
        D_TEST_CASE(tests_tuple_constant, "in a constant expression")
    #endif
    #if RE_STD_LANG_IS_CPP23_OR_HIGHER
        ,
        D_TEST_CASE(tests_tuple_passes_on, "elements passed on as they are")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "tuple",
          "elements of any types as one",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "tuple",
        "elements of any types as one",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's tuple",
                              modules,
                              1);
}
