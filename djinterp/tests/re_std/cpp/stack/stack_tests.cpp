/*******************************************************************************
* djinterp [re_std]                                              stack_tests.cpp
*
*   re_std's <stack>: long runs of random operations beside std's own stack, on
* re_std's containers and on std's; the ways to make one; what becomes of its
* elements, which are counted, and of the stack when one of them throws;
* allocators; and what a later language adds, the formatter among it.
*   <deque> is not included here: what a stack needs of it, its comparisons and
* its swap among it, has to come with <stack>.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/stack/stack_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <deque>    // std::deque
#include <list>     // std::list
#include <stack>    // std::stack, the model
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...
// re_std
#include "../../../../inc/re_std/cpp/list/list"      // list
#include "../../../../inc/re_std/cpp/stack/stack"    // the module
#include "../../../../inc/re_std/cpp/vector/vector"  // vector

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_constructible, std::is_same
    #include <utility>      // std::declval
    // re_std
    #include "../../../../inc/re_std/cpp/format/format"  // after the module
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // std::partial_ordering, std::strong_ordering
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::stack;

    // opened
    //   class: a stack whose container can be seen: std has the name c for it,
    // for classes like this one.
    template<typename Stack>
    class opened
        : public Stack
    {
    public:
        const typename Stack::container_type& inside() const
        {
            return this->c;
        }
    };

    // same
    //   function: whether two stacks hold the same, down to the bottom.
    template<typename Ours,
             typename Theirs>
    bool same(
        Ours   _ours,
        Theirs _theirs
    )
    {
        while (!_theirs.empty())
        {
            const Ours& ours = _ours;

            if ( (_ours.empty())                                 ||
                 (static_cast<std::size_t>(_ours.size()) !=
                      static_cast<std::size_t>(_theirs.size()))  ||
                 (!(_ours.top() == _theirs.top()))               ||
                 (!(ours.top() == _theirs.top())) )
            {
                return false;
            }

            _ours.pop();
            _theirs.pop();
        }

        return ( (_ours.empty()) && (_ours.size() == 0) );
    }

    // follows_std
    //   function: whether a stack on a Container goes on being what std's is,
    // through random operations.
    template<typename Container>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef typename Container::value_type Type;
        typedef stack<Type, Container>         Ours;
        typedef std::stack<Type>               Theirs;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;
        Ours   other;
        Theirs their_other;

        for (int step = 0; step < _steps; ++step)
        {
            const Type value = make_element<Type>(roll.below(1000));

            switch (roll.below(8))
            {
            case 0:
            case 1:
            case 2:
                ours.push(value);
                theirs.push(value);
                break;
            case 3:
                if (!theirs.empty())
                {
                    ours.pop();
                    theirs.pop();
                }
                break;
            case 4:
                if (!theirs.empty())
                {
                    // one of its own
                    ours.push(ours.top());
                    theirs.push(Type(theirs.top()));
                    ours.top()   = value;
                    theirs.top() = value;
                }
                break;
            case 5:
                other       = ours;
                their_other = theirs;
                break;
            case 6:
                swap(ours, other);
                std::swap(theirs, their_other);
                break;
            default:
                ours.swap(other);
                std::swap(theirs, their_other);
                break;
            }

            if ( (!same(ours, theirs))                         ||
                 ((ours == other) != (theirs == their_other))  ||
                 ((ours != other) != (theirs != their_other))  ||
                 ((ours < other) != (theirs < their_other))    ||
                 ((ours > other) != (theirs > their_other))    ||
                 ((ours <= other) != (theirs <= their_other))  ||
                 ((ours >= other) != (theirs >= their_other)) )
            {
                return false;
            }
        }

        return true;
    }

    /*
    tests_stack_model
      Random operations, on re_std's containers and on std's.
    */
    bool
    tests_stack_model()
    {
        D_TEST_REQUIRE(follows_std<re_std::deque<int> >(1, 1000));
        D_TEST_REQUIRE(follows_std<re_std::vector<int> >(2, 1000));
        D_TEST_REQUIRE(follows_std<re_std::list<int> >(3, 1000));
        D_TEST_REQUIRE(follows_std<re_std::deque<std::string> >(4, 1000));
        D_TEST_REQUIRE(follows_std<std::deque<int> >(5, 1000));
        D_TEST_REQUIRE(follows_std<std::vector<std::string> >(6, 1000));
        D_TEST_REQUIRE(follows_std<std::list<int> >(7, 1000));

        return true;
    }

    /*
    tests_stack_makings
      Of nothing, a container, two iterators and a stack; and the container
    that is in it.
    */
    bool
    tests_stack_makings()
    {
        const int                              numbers[] = { 1, 2, 3 };
        const re_std::vector<int>              three(numbers, numbers + 3);
        const stack<int>                       none;
        const stack<int>                       some(numbers, numbers + 3);
        const stack<int, re_std::vector<int> > made(three);
        opened<stack<int, re_std::vector<int> > > seen;

        D_TEST_REQUIRE( (none.empty()) && (none.size() == 0) );
        D_TEST_REQUIRE( (some.top() == 3) && (some.size() == 3) );
        D_TEST_REQUIRE( (made.top() == 3) && (made.size() == 3) );

        // the last is on top
        seen.push(7);
        seen.push(8);
        D_TEST_REQUIRE( (seen.inside().front() == 7) &&
                        (seen.inside().back() == seen.top()) );

        // bits have no address, and are a stack all the same
        stack<bool, re_std::vector<bool> > bits;

        bits.push(true);
        bits.push(false);
        bits.top() = true;
        D_TEST_REQUIRE( (bits.top()) && (bits.size() == 2) );

        return true;
    }

    /*
    tests_stack_objects
      Every element that is made is destroyed, a stack whose new element throws
    is as it was, and none moves when two change places.
    */
    bool
    tests_stack_objects()
    {
        const std::ptrdiff_t before = counted::alive();

        {
            stack<counted> list;

            for (int i = 0; i < 100; ++i)
            {
                list.push(counted(i));
            }

            const stack<counted> copy(list);

            for (int i = 0; i < 40; ++i)
            {
                list.pop();
            }

            D_TEST_REQUIRE(counted::alive() == before + 160);
            D_TEST_REQUIRE( (list.top().value == 59) &&
                            (copy.top().value == 99) );

            const counted more(5);
            bool          is_thrown = false;

            counted::patience() = 0;

            try
            {
                list.push(more);
            }
            catch (const refusal&)
            {
                is_thrown = true;
            }

            counted::patience() = -1;
            D_TEST_REQUIRE(is_thrown);
            D_TEST_REQUIRE( (list.size() == 60) && (list.top().value == 59) );

            // two change places without a copy, so that no element moves
            stack<counted>       other;
            const counted* const top = &list.top();

            other.push(counted(7));
            swap(list, other);
            D_TEST_REQUIRE( (&other.top() == top) && (list.size() == 1) );
            other.swap(list);
            D_TEST_REQUIRE( (&list.top() == top) && (other.size() == 1) );
        }

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // Numbered, Rooms
    //   types: an allocator that stays where it is, and a container of it.
    typedef numbered<int, false>         Numbered;
    typedef re_std::deque<int, Numbered> Rooms;

    // a stack takes an allocator where its container does
    static_assert(re_std::uses_allocator<stack<int>,
                                         re_std::allocator<int> >::value,
                  "a deque's own");
    static_assert(!re_std::uses_allocator<stack<int>, Numbered>::value,
                  "not another");
    static_assert(!std::is_constructible<stack<int>, Numbered>::value,
                  "so nothing is made of it");
    static_assert(!std::is_constructible<stack<int>, int*, int*, int>::value,
                  "nor of a number");
    static_assert(!std::is_constructible<stack<int>, int, int>::value,
                  "nor of two that are no iterators");
    static_assert(!std::is_convertible<re_std::deque<int>, stack<int> >::value,
                  "a container does not turn into a stack by itself");
    static_assert(std::is_nothrow_move_constructible<stack<int> >::value,
                  "what its deque does without throwing");
    static_assert(std::is_same<decltype(std::declval<stack<int>&>().emplace(1)),
                               int&>::value,
                  "emplace gives the element");

    /*
    tests_stack_later
      Moves, ranges, allocators, and what an element is made of.
    */
    bool
    tests_stack_later()
    {
        typedef std::unique_ptr<int> Pointer;

        const int       numbers[] = { 1, 2, 3 };
        stack<Pointer> owners;
        const Pointer* place;

        // elements that only move
        owners.push(Pointer(new int(1)));
        owners.emplace(new int(2));
        place = &owners.top();

        stack<Pointer> others(re_std::move(owners));

        D_TEST_REQUIRE( (&others.top() == place) && (owners.empty()) );
        owners = re_std::move(others);
        D_TEST_REQUIRE( (*owners.top() == 2) && (others.empty()) );

        // a range, whichever way the container takes one
        stack<int>                      list(re_std::from_range, numbers);
        stack<long, std::vector<long> > longs(re_std::from_range, numbers);
        stack<int, fixed<int, 9> >      few;

        list.push_range(numbers);
        longs.push_range(re_std::vector<int>(2, 7));
        few.push_range(numbers);
        D_TEST_REQUIRE( (list.size() == 6) && (list.top() == 3) );
        D_TEST_REQUIRE( (longs.size() == 5) && (longs.top() == 7) );
        D_TEST_REQUIRE( (few.size() == 3) && (few.top() == 3) );
        list.emplace(8) = 9;
        D_TEST_REQUIRE(list.top() == 9);
        D_TEST_REQUIRE(re_std::ranges::to<stack<int> >(numbers).size() == 3);

        {
            // each with an allocator, which is its container's
            const Numbered             one(1);
            const Numbered             two(2);
            const Rooms                room(numbers, numbers + 3, one);
            opened<stack<int, Rooms> > empty;
            stack<int, Rooms>          first(one);
            stack<int, Rooms>          copied(room, two);
            stack<int, Rooms>          taken(Rooms(room), one);
            const stack<int, Rooms>    again(copied, one);
            const stack<int, Rooms>    moved(re_std::move(taken), two);
            const stack<int, Rooms>    read(numbers, numbers + 3, two);
            const stack<int, Rooms>    ranged(re_std::from_range, numbers, two);

            first.push(3);
            D_TEST_REQUIRE( (first.top() == 3) && (first.size() == 1) );
            D_TEST_REQUIRE( (again == copied) && (again == moved) );
            D_TEST_REQUIRE( (again == read) && (again == ranged) );
            D_TEST_REQUIRE( (again.top() == 3) && (empty.empty()) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // what a stack is deduced from
        const re_std::vector<int>    three(numbers, numbers + 3);
        const re_std::allocator<int> plain;
        const stack                  of_vector(three);
        const stack                  of_both(three, plain);
        const stack                  of_two(numbers, numbers + 3);
        const stack                  of_three(numbers,
                                              numbers + 3,
                                              Numbered(1));
        const stack                  of_range(re_std::from_range, numbers);

        static_assert(std::is_same<decltype(of_vector),
                                   const stack<int, re_std::vector<int> > >
                          ::value,
                      "its container");
        static_assert(std::is_same<decltype(of_both),
                                   decltype(of_vector)>::value,
                      "and its allocator");
        static_assert(std::is_same<decltype(of_two),
                                   const stack<int> >::value,
                      "two iterators");
        static_assert(std::is_same<decltype(of_three),
                                   const stack<int, Rooms> >::value,
                      "and their allocator");
        static_assert(std::is_same<decltype(of_range),
                                   decltype(of_two)>::value,
                      "a range");
        D_TEST_REQUIRE( (of_vector.top() == 3) && (of_both.top() == 3) );
        D_TEST_REQUIRE( (of_two.top() == 3) && (of_three.top() == 3) );
        D_TEST_REQUIRE(of_range.top() == 3);
    #endif

        return true;
    }

    /*
    tests_stack_format
      The formatter: the elements from the bottom to the top.
    */
    bool
    tests_stack_format()
    {
        const int                            numbers[] = { 1, 2, 30 };
        const stack<int>                   list(numbers, numbers + 3);
        stack<std::string>                 words;
        stack<char, std::string>           text(std::string("ab"));
        stack<bool, re_std::vector<bool> > bits;
        stack<stack<int> >                 stacks;

        words.push("a\t");
        bits.push(true);
        stacks.push(list);
        stacks.push(stack<int>());

        D_TEST_REQUIRE(re_std::format("{}", list) == "[1, 2, 30]");
        D_TEST_REQUIRE(re_std::format("{:n:#x}", list) == "0x1, 0x2, 0x1e");
        D_TEST_REQUIRE(re_std::format("{:*^14}", list) == "**[1, 2, 30]**");
        D_TEST_REQUIRE(re_std::format(L"{}", list) == L"[1, 2, 30]");
        D_TEST_REQUIRE(re_std::format("{}", words) == "[\"a\\t\"]");
        D_TEST_REQUIRE(re_std::format("{}", bits) == "[true]");
        D_TEST_REQUIRE(re_std::format("{}", stacks) == "[[1, 2, 30], []]");

        // always one after another, though a string alone is one word
        D_TEST_REQUIRE(re_std::format("{}", text) == "['a', 'b']");
        D_TEST_REQUIRE(re_std::format("{:s}", text) == "ab");

        return true;
    }

    // what cannot be written has no formatter
    static_assert(std::is_default_constructible<
                      re_std::formatter<stack<int>, char> >::value,
                  "numbers can");
    static_assert(!std::is_default_constructible<
                      re_std::formatter<stack<counted>, char> >::value,
                  "these cannot");

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    // in_a_constant
    //   function: what a stack comes to as the program compiles.
    template<typename Stack>
    constexpr int in_a_constant()
    {
        Stack list;
        Stack other;

        for (int i = 0; i < 5; ++i)
        {
            list.push(i);
        }

        list.pop();
        list.top() = 7;
        other.push(1);
        list.swap(other);

        // 1 is in the one, and 0 1 2 7 in the other
        return (list.top() * 100) + (other.top() * 10) +
               static_cast<int>(other.size());
    }

    static_assert(in_a_constant<stack<int, fixed<int, 9> > >() == 174,
                  "on a container that asks for no room");

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(in_a_constant<stack<int> >() == 174,
                  "on a deque");
    static_assert(in_a_constant<stack<int, re_std::vector<int> > >() == 174,
                  "on a vector");
    static_assert(in_a_constant<stack<int, re_std::list<int> > >() == 174,
                  "on a list");
    static_assert(std::is_same<decltype(stack<int>() <=> stack<int>()),
                               std::strong_ordering>::value,
                  "the container's order");
    static_assert(std::is_same<decltype(stack<double>() <=> stack<double>()),
                               std::partial_ordering>::value,
                  "whatever it is");

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ELEMENTS[] =
    {
        D_TEST_CASE(tests_stack_model, "beside std's, at random"),
        D_TEST_CASE(tests_stack_makings, "the ways to make one"),
        D_TEST_CASE(tests_stack_objects, "objects, counted")
    };
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const struct dj_test_case_spec LATER[] =
        {
            D_TEST_CASE(tests_stack_later, "moves, ranges and allocators"),
            D_TEST_CASE(tests_stack_format, "the formatter")
        };
    #endif
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a stack does with its elements",
          ELEMENTS,
          sizeof(ELEMENTS) / sizeof(ELEMENTS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        { "later",
          "what a later language adds",
          LATER,
          sizeof(LATER) / sizeof(LATER[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    #endif
    };
    static const struct dj_test_module_spec MODULE =
    {
        "stack",
        "last in, first out",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <stack>",
                              modules,
                              1);
}
