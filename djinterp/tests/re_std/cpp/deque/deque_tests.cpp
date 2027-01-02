/*******************************************************************************
* djinterp [re_std]                                              deque_tests.cpp
*
*   re_std's <deque>: long runs of random operations beside std's own deque;
* that elements stay where they are while others come and go at the ends; what
* becomes of the elements, which are counted, and of the deque when one of them
* throws; allocators that stay, that follow and that refuse; and what a later
* language adds.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/deque/deque_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <algorithm>  // std::reverse, std::sort
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <deque>      // std::deque, the model
#include <iterator>   // std::istream_iterator
#include <list>       // std::list
#include <sstream>    // std::istringstream
#include <stdexcept>  // std::length_error, std::out_of_range
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...
// re_std
#include "../../../../inc/re_std/cpp/deque/deque"  // the module

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <forward_list>  // std::forward_list
    #include <memory>        // std::unique_ptr
    #include <type_traits>   // std::is_same, std::is_nothrow_...
    #include <utility>       // std::declval
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // std::partial_ordering
    #include <ranges>   // std::ranges::random_access_range
    // re_std
    #include "../../../../inc/re_std/cpp/string/string"  // in constexpr
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::deque;

    // same
    //   function: whether two deques hold the same, however they are asked.
    template<typename Ours,
             typename Theirs>
    bool same(
        const Ours&   _ours,
        const Theirs& _theirs
    )
    {
        if ( (_ours.size() != _theirs.size())    ||
             (_ours.empty() != _theirs.empty())  ||
             (static_cast<std::size_t>(_ours.end() - _ours.begin()) !=
                  _theirs.size()) )
        {
            return false;
        }

        typename Ours::const_iterator at = _ours.begin();

        for (std::size_t i = 0; i < _theirs.size(); ++i, ++at)
        {
            const std::ptrdiff_t place = static_cast<std::ptrdiff_t>(i);

            if ( (!(_ours[i] == _theirs[i]))    ||
                 (!(*at == _theirs[i]))         ||
                 (at != _ours.begin() + place)  ||
                 (at - _ours.end() + _ours.end() != at) )
            {
                return false;
            }
        }

        for (std::size_t i = _theirs.size(); i != 0; --i)
        {
            if (!(*--at == _theirs[i - 1]))
            {
                return false;
            }
        }

        return (at == _ours.begin());
    }

    // follows_std
    //   function: whether a deque goes on being what std's is, through
    // thousands of operations of all kinds.
    template<typename Type>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef deque<Type>      Ours;
        typedef std::deque<Type> Theirs;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;

        for (int step = 0; step < _steps; ++step)
        {
            const std::size_t size  = theirs.size();
            const int         at    = roll.below(size + 1);
            const int         end   = at + roll.below(size + 1 - at);
            const std::size_t count = roll.below(step % 50 == 0 ? 600 : 9);
            const Type        value = make_element<Type>(roll.below(1000));
            Theirs            more;

            for (std::size_t i = 0; i < count; ++i)
            {
                more.push_back(make_element<Type>(roll.below(1000)));
            }

            switch (roll.below(18))
            {
            case 0:
                ours.push_back(value);
                theirs.push_back(value);
                break;
            case 1:
                ours.push_front(value);
                theirs.push_front(value);
                break;
            case 2:
                if (size != 0)
                {
                    // one of its own
                    ours.push_back(ours[at / 2]);
                    theirs.push_back(Type(theirs[at / 2]));
                    ours.push_front(ours.back());
                    theirs.push_front(Type(theirs.back()));
                }
                break;
            case 3:
                ours.insert(ours.begin() + at, value);
                theirs.insert(theirs.begin() + at, value);
                break;
            case 4:
                // given none, libstdc++'s moves elements onto themselves, and
                // a string is empty after that
                if ( (size != 0) &&
                     (count != 0) )
                {
                    ours.insert(ours.begin() + at, count, ours[at / 2]);
                    theirs.insert(theirs.begin() + at,
                                  count,
                                  Type(theirs[at / 2]));
                }
                break;
            case 5:
                ours.insert(ours.begin() + at, more.begin(), more.end());

                if (count != 0)
                {
                    theirs.insert(theirs.begin() + at,
                                  more.begin(),
                                  more.end());
                }
                break;
            case 6:
                ours.erase(ours.begin() + at, ours.begin() + end);
                theirs.erase(theirs.begin() + at, theirs.begin() + end);
                break;
            case 7:
                if (size != 0)
                {
                    ours.erase(ours.begin() + (at / 2));
                    theirs.erase(theirs.begin() + (at / 2));
                    ours.shrink_to_fit();
                }
                break;
            case 8:
                ours.resize(count * 7, value);
                theirs.resize(count * 7, value);
                break;
            case 9:
                ours.assign(more.begin(), more.end());
                theirs.assign(more.begin(), more.end());
                break;
            case 10:
                if (size > 1)
                {
                    ours.pop_back();
                    theirs.pop_back();
                    ours.pop_front();
                    theirs.pop_front();
                }
                break;
            case 11:
                {
                    const Ours copy(ours);
                    Ours       other(more.begin(), more.end());

                    if (!(copy == ours))
                    {
                        return false;
                    }

                    // the order of two is that of std's
                    if ((ours < other) != (theirs < more))
                    {
                        return false;
                    }

                    other = copy;
                    swap(ours, other);
                }
                break;
            case 12:
                std::reverse(ours.begin(), ours.end());
                std::reverse(theirs.begin(), theirs.end());
                break;
            case 13:
                std::sort(ours.begin() + at, ours.begin() + end);
                std::sort(theirs.begin() + at, theirs.begin() + end);
                break;
            case 14:
            case 15:
                // a queue, one way
                for (std::size_t i = 0; i < count * 20; ++i)
                {
                    ours.push_back(value);
                    theirs.push_back(value);
                    ours.pop_front();
                    theirs.pop_front();
                }
                break;
            case 16:
                // and the other
                for (std::size_t i = 0; i < count * 20; ++i)
                {
                    ours.push_front(value);
                    theirs.push_front(value);
                    ours.pop_back();
                    theirs.pop_back();
                }
                break;
            default:
                ours.assign(count, value);
                theirs.assign(count, value);
                break;
            }

            if (!same(ours, theirs))
            {
                return false;
            }
        }

        return true;
    }

    /*
    tests_deque_model
      Integers, strings and bools, through random operations.
    */
    bool
    tests_deque_model()
    {
        D_TEST_REQUIRE(follows_std<int>(1, 3000));
        D_TEST_REQUIRE(follows_std<double>(2, 3000));
        D_TEST_REQUIRE(follows_std<std::string>(3, 3000));
        D_TEST_REQUIRE(follows_std<bool>(4, 3000));

        return true;
    }

    /*
    tests_deque_places
      Places: elements that stay where they are, what is asked for past the end,
    and what comes of too much.
    */
    bool
    tests_deque_places()
    {
        const int  numbers[] = { 1, 2, 3 };
        deque<int> list(numbers, numbers + 3);
        int        thrown = 0;

        D_TEST_REQUIRE( (list.front() == 1) && (list.back() == 3) );
        D_TEST_REQUIRE( (list.at(2) == 3) && (list[1] == 2) );
        D_TEST_REQUIRE( (*list.rbegin() == 3) && (*(list.rend() - 1) == 1) );

        // whatever comes and goes at the ends
        const int* const two = &list[1];

        for (int i = 0; i < 3000; ++i)
        {
            list.push_back(i);
            list.push_front(-i);
        }

        D_TEST_REQUIRE( (two == &list[3001]) && (*two == 2) );
        D_TEST_REQUIRE(list.begin()[3002] == 3);
        D_TEST_REQUIRE(list.end()[-1] == 2999);

        while (list.size() > 2)
        {
            list.pop_front();

            if (&list.back() != two)
            {
                list.pop_back();
            }
        }

        D_TEST_REQUIRE( (&list.back() == two) || (&list.front() == two) );

        // iterators, which are ordered by their places
        list.assign(1000, 5);

        const deque<int>::iterator       first = list.begin() + 130;
        const deque<int>::const_iterator last  = list.end() - 70;

        D_TEST_REQUIRE( (first < last) && (last > first) );
        D_TEST_REQUIRE( (first <= first) && (!(first >= last)) );
        D_TEST_REQUIRE( (last - first == 800) && (first - last == -800) );
        D_TEST_REQUIRE( (first + 800 == last) && (800 + first == last) );
        D_TEST_REQUIRE(deque<int>().begin() == deque<int>().end());

        try
        {
            list.at(1000);
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            list.resize(list.max_size() + 1);
        }
        catch (const std::length_error&)
        {
            ++thrown;
        }

        D_TEST_REQUIRE( (thrown == 2) && (list.size() == 1000) );

        // what can be read once, and the numbers 2 and 9 are no iterators
        std::istringstream text("4 5 6 7");

        list.assign(3, 8);
        list.insert(list.begin() + 1,
                    std::istream_iterator<int>(text),
                    std::istream_iterator<int>());
        D_TEST_REQUIRE( (list.size() == 7)  &&
                        (list[0] == 8)      &&
                        (list[1] == 4)      &&
                        (list[4] == 7)      &&
                        (list[5] == 8) );
        D_TEST_REQUIRE(deque<int>(2, 9)[1] == 9);

        return true;
    }

    /*
    tests_deque_objects
      Every object that is made is destroyed, and none is copied or moved that
    can stay where it is.
    */
    bool
    tests_deque_objects()
    {
        const std::ptrdiff_t before = counted::alive();

        {
            deque<counted> list;

            for (int i = 0; i < 100; ++i)
            {
                list.push_back(counted(i));
                list.push_front(counted(-i));
            }

            D_TEST_REQUIRE(counted::alive() == before + 200);
            list.insert(list.begin() + 50, list[70]);
            list.insert(list.begin() + 10, 5, list[70]);
            D_TEST_REQUIRE( (list[55].value == -29) && (list.size() == 206) );
            list.erase(list.begin() + 3, list.begin() + 40);
            list.resize(400);
            list.resize(20);
            D_TEST_REQUIRE(counted::alive() == before + 20);

            deque<counted> other(list);

            other.pop_back();
            list = other;
            D_TEST_REQUIRE(counted::alive() == before + 38);
            list.assign(7, list[2]);
            D_TEST_REQUIRE(list == deque<counted>(7, other[2]));
            list.clear();
            D_TEST_REQUIRE( (list.empty()) && (list.begin() == list.end()) );

            // the elements that are fewer move
            counted::copies() = 0;
            counted::moves()  = 0;
            other.erase(other.begin() + 1);
            other.erase(other.end() - 2);
            D_TEST_REQUIRE(counted::copies() + counted::moves() == 2);
        }

        D_TEST_REQUIRE(counted::alive() == before);

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        {
            deque<counted> list;

            counted::copies() = 0;

            for (int i = 0; i < 100; ++i)
            {
                D_TEST_REQUIRE(list.emplace_back(i, 2).value == i * 2);
                D_TEST_REQUIRE(list.emplace_front(i, 3).value == i * 3);
            }

            list.emplace(list.begin() + 4, 5, 6);
            list.insert(list.begin(), counted(9));
            list.erase(list.begin() + 1);

            const counted* const where = &list[4];
            deque<counted>       other(re_std::move(list));

            list = re_std::move(other);
            D_TEST_REQUIRE( (list.size() == 201) && (&list[4] == where) );
            D_TEST_REQUIRE( (list[4].value == 30) && (other.empty()) );
            D_TEST_REQUIRE(counted::copies() == 0);
        }

        {
            // what cannot be copied at all, and what cannot be moved either
            struct rock
            {
                int weight;

                explicit rock(
                    int _weight
                )
                    : weight(_weight)
                {}

                rock(const rock&)            = delete;
                rock& operator=(const rock&) = delete;
            };

            deque<std::unique_ptr<int> > list;
            deque<rock>                  rocks;

            for (int i = 0; i < 20; ++i)
            {
                list.insert(list.begin(), std::unique_ptr<int>(new int(i)));
                rocks.emplace_back(i);
                rocks.emplace_front(-i);
            }

            list.erase(list.begin() + 1, list.begin() + 3);
            list.resize(30);
            rocks.pop_front();
            D_TEST_REQUIRE( (*list[0] == 19)  &&
                            (*list[1] == 16)  &&
                            (*list[17] == 0)  &&
                            (!list[18]) );
            D_TEST_REQUIRE( (rocks.size() == 39)  &&
                            (rocks[0].weight == -18) );
        }
    #endif

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

    /*
    tests_deque_refusals
      A copy that throws, wherever it does: the deque is as it was, and nothing
    is left.
    */
    bool
    tests_deque_refusals()
    {
        const std::ptrdiff_t before = counted::alive();

        for (int kind = 0; kind < 7; ++kind)
        {
            for (int patience = 0; patience < 60; ++patience)
            {
                deque<counted> list(41, counted(3));
                const counted  more[4]    = { 6, 7, 8, 9 };
                bool           has_thrown = false;

                list[40] = counted(4);
                list[1]  = counted(5);

                const deque<counted> was(list);

                counted::patience() = patience;

                try
                {
                    switch (kind)
                    {
                    case 0:
                        list.push_front(more[0]);
                        break;
                    case 1:
                        list.insert(list.end(), 50, list[1]);
                        break;
                    case 2:
                        list.insert(list.begin(), 50, list[1]);
                        break;
                    case 3:
                        list.resize(90, more[1]);
                        break;
                    case 4:
                        list.insert(list.end(),
                                    once<counted>(more),
                                    once<counted>(more + 4));
                        break;
                #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                    // its moves do not throw
                    case 5:
                        list.insert(list.begin() + 3, more, more + 4);
                        break;
                    default:
                        list.insert(list.begin() + 30, 50, more[2]);
                        break;
                #else
                    default:
                        list.push_back(more[0]);
                        break;
                #endif
                    }
                }
                catch (const refusal&)
                {
                    has_thrown = true;
                }

                counted::patience() = -1;

                if (has_thrown)
                {
                    D_TEST_REQUIRE(list == was);
                    D_TEST_REQUIRE(counted::alive() == before + 4 + 41 + 41);
                }
                else
                {
                    D_TEST_REQUIRE(list.size() > 41);
                }
            }
        }

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

    /*
    tests_deque_allocators
      Room goes back to the allocator that gave it, whether that follows its
    elements or stays.
    */
    template<bool Follows>
    bool returns_its_rooms()
    {
        typedef numbered<std::string, Follows> Allocator;
        typedef deque<std::string, Allocator>  List;

        {
            List one(3, std::string(30, 'a'), Allocator(1));
            List two(50, std::string(30, 'b'), Allocator(2));

            one = two;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 2 : 1));

            List three(re_std::move(two), Allocator(3));

            D_TEST_REQUIRE(three.get_allocator().number == 3);
            D_TEST_REQUIRE( (three.size() == 50) && (three[4][0] == 'b') );
            one = re_std::move(three);
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 3 : 1));
        #endif
            one.push_back("c");
            one.push_front("a");
            D_TEST_REQUIRE( (one.size() == 52) && (one[4][29] == 'b') );
            one.erase(one.begin() + 5, one.end() - 5);
            D_TEST_REQUIRE( (one.size() == 10) && (one.back() == "c") );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        // one that is empty has asked for nothing, and a queue asks for no
        // more once it has gone round
        {
            const Allocator allocator(4);
            List            queue(allocator);

            D_TEST_REQUIRE(ledger::rooms() == 0);

            for (int i = 0; i < 100; ++i)
            {
                queue.push_back("d");
            }

            const int rooms = ledger::rooms();

            for (int i = 0; i < 1000; ++i)
            {
                queue.push_back("e");
                queue.pop_front();
            }

            D_TEST_REQUIRE(ledger::rooms() <= rooms + 1);
            queue.clear();
            queue.shrink_to_fit();
            D_TEST_REQUIRE(ledger::rooms() == 0);
        }

        return true;
    }

    bool
    tests_deque_allocators()
    {
        D_TEST_REQUIRE(returns_its_rooms<false>());
        D_TEST_REQUIRE(returns_its_rooms<true>());

        return true;
    }

    /*
    tests_deque_famine
      A deque that is refused its map or a block is as it was, however often it
    asks.
    */
    bool
    tests_deque_famine()
    {
        typedef deque<int, numbered<int, false> > Numbers;

        for (int rooms = 0; rooms < 3; ++rooms)
        {
            D_TEST_REQUIRE(endures<Numbers>(0, rooms));
            D_TEST_REQUIRE(endures<Numbers>(1, rooms));
            D_TEST_REQUIRE(endures<Numbers>(128, rooms));
            D_TEST_REQUIRE(endures<Numbers>(1000, rooms));
        }

        // an empty one asks for a map first, and then for a block
        for (int rooms = 0; rooms < 2; ++rooms)
        {
            Numbers list;

            ledger::left() = rooms;

            for (int i = 0; i < 20; ++i)
            {
                bool is_refused = false;

                try
                {
                    if (i % 4 == 3)
                    {
                        list.push_back(i);
                    }
                    else
                    {
                        list.push_front(i);
                    }
                }
                catch (const refusal&)
                {
                    is_refused = true;
                }

                list.clear();
                D_TEST_REQUIRE( (is_refused) && (list.begin() == list.end()) );
            }

            ledger::left() = -1;
            list.push_front(5);
            list.push_back(6);
            D_TEST_REQUIRE( (list.size() == 2)   &&
                            (list.front() == 5)  &&
                            (list.back() == 6) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    // is_odd
    //   function: a test for erase_if.
    bool is_odd(
        int _number
    )
    {
        return ((_number % 2) != 0);
    }

    /*
    tests_deque_companions
      erase and erase_if, swap, and the order of two.
    */
    bool
    tests_deque_companions()
    {
        const int  numbers[] = { 1, 2, 3, 2, 5, 2, 7 };
        deque<int> list(numbers, numbers + 7);
        deque<int> other;

        D_TEST_REQUIRE(re_std::erase(list, 2) == 3);
        D_TEST_REQUIRE( (list.size() == 4) && (list[1] == 3) );
        list.push_back(4);
        D_TEST_REQUIRE(re_std::erase_if(list, is_odd) == 4);
        D_TEST_REQUIRE( (list.size() == 1) && (list[0] == 4) );
        swap(list, other);
        D_TEST_REQUIRE( (list.empty()) && (other.size() == 1) );
        D_TEST_REQUIRE( (list < other) && (!(other <= list)) );
        D_TEST_REQUIRE( (other > list) && (other >= other) );
        D_TEST_REQUIRE( (list != other) && (!(list == other)) );

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // they come with the umbrella; where std's is found too, one is taken
        using std::begin;

        D_TEST_REQUIRE( (begin(other) == other.begin())              &&
                        (re_std::cend(other) == other.cend())        &&
                        (re_std::crbegin(other) == other.crbegin())  &&
                        (re_std::size(other) == other.size())        &&
                        (!re_std::empty(other)) );
    #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // is_deduced
        //   trait: whether a deque can be deduced from these: not here.
        template<typename Void,
                 typename... Args>
        struct is_deduced
            : std::false_type
        {};

        // is_deduced<std::void_t<...>, Args...>
        //   trait: it can.
        template<typename... Args>
        struct is_deduced
        <
            std::void_t<decltype(deque(std::declval<Args>()...))>,
            Args...
        >
            : std::true_type
        {};
    #endif

    static_assert(std::is_nothrow_move_constructible<
                      deque<std::string> >::value,
                  "a deque moves in a vector");
    static_assert(std::is_nothrow_default_constructible<deque<int> >::value,
                  "and is made of nothing");
    static_assert(!std::is_convertible<deque<int>::const_iterator,
                                       deque<int>::iterator>::value,
                  "nothing writes through what reads");
    static_assert(!std::is_convertible<deque<int>::const_reverse_iterator,
                                       deque<int>::reverse_iterator>::value,
                  "nor backwards");

    // branch
    //   struct: something with a deque of its own kind in it.
    struct branch
    {
        deque<branch> twigs;
    };

    /*
    tests_deque_ranges
      Lists in braces, and ranges of three kinds: with a size, that can be
    counted, and that can be read once.
    */
    bool
    tests_deque_ranges()
    {
        const std::list<int>         sized  = { 1, 2, 3 };
        const std::forward_list<int> counts = { 4, 5 };
        deque<int>                   list   = { 9, 8 };
        branch                       tree;

        list.append_range(sized);
        list.prepend_range(counts);
        D_TEST_REQUIRE(*list.insert_range(list.begin() + 3, counts) == 4);
        D_TEST_REQUIRE(list == (deque<int>{ 4, 5, 9, 4, 5, 8, 1, 2, 3 }));
        list.assign_range(counts);
        D_TEST_REQUIRE(list == (deque<int>{ 4, 5 }));
        list = { 1, 2, 3 };
        list.insert(list.begin() + 1, { 6, 7 });
        D_TEST_REQUIRE(list == (deque<int>{ 1, 6, 7, 2, 3 }));
        D_TEST_REQUIRE((deque<long>(re_std::from_range, sized) ==
                        deque<long>{ 1, 2, 3 }));

        tree.twigs.push_back(branch());
        tree.twigs.push_back(tree);
        D_TEST_REQUIRE(tree.twigs[1].twigs.size() == 1);

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // std's views, one of which can be read once
        std::istringstream text("4 5 6");
        const deque        squares(re_std::from_range,
                                   std::views::iota(1, 5) |
                                       std::views::transform(
                                           [](int _x) { return _x * _x; }));

        list = { 7, 8 };
        list.insert_range(list.begin() + 1, std::views::istream<int>(text));
        D_TEST_REQUIRE(squares == (deque<int>{ 1, 4, 9, 16 }));
        D_TEST_REQUIRE(list == (deque<int>{ 7, 4, 5, 6, 8 }));

        // as many as are asked for, by an iterator that can only be moved
        std::istringstream more("1 2 3");
        auto               read = std::views::istream<int>(more);

        list.prepend_range(std::views::counted(read.begin(), 2));
        D_TEST_REQUIRE(list == (deque<int>{ 1, 2, 7, 4, 5, 6, 8 }));
    #endif

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        deque numbers{ 1, 2, 3 };
        deque copied(sized.begin(), sized.end());
        deque ranged(re_std::from_range, counts);
        deque nested{ numbers, copied };

        static_assert(std::is_same<decltype(copied), deque<int> >::value,
                      "from two iterators");
        static_assert(std::is_same<decltype(ranged), deque<int> >::value,
                      "from a range");
        static_assert(std::is_same<decltype(nested),
                                   deque<deque<int> > >::value,
                      "of deques");
        static_assert(is_deduced<void, int*, int*,
                                 re_std::allocator<int> >::value,
                      "with an allocator");
        static_assert(!is_deduced<void, int*, int*, counted>::value,
                      "and with nothing else");
        static_assert(!is_deduced<void, std::size_t, int, counted>::value,
                      "nor of a count and a value");
        D_TEST_REQUIRE( (copied == numbers) && (nested[1] != ranged) );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(std::random_access_iterator<deque<int>::iterator>,
                  "any distance in a step");
    static_assert(!std::contiguous_iterator<deque<int>::iterator>,
                  "but not side by side");
    static_assert(std::ranges::random_access_range<const deque<int> >,
                  "a range of std's");
    static_assert(std::is_same<decltype(deque<double>() <=> deque<double>()),
                               std::partial_ordering>::value,
                  "some numbers have no order");

    // in_a_constant
    //   function: what deques come to as the program compiles.
    template<template<typename> class Allocator>
    constexpr std::size_t in_a_constant()
    {
        typedef re_std::basic_string<char,
                                     re_std::char_traits<char>,
                                     Allocator<char> > word;

        deque<int, Allocator<int> >   numbers = { 1, 2, 3 };
        deque<word, Allocator<word> > words;

        for (int i = 0; i < 150; ++i)
        {
            numbers.push_front(i);
        }

        numbers.insert(numbers.begin() + 1, 4, numbers[2]);
        numbers.erase(numbers.begin() + 2, numbers.end() - 5);
        numbers.shrink_to_fit();

        for (std::size_t i = 0; i < 9; ++i)
        {
            words.emplace_back(i * 5, 'x');
            words.emplace_front(i, 'y');
        }

        words.insert(words.begin() + 5, words.back());
        words.erase(words.begin() + 1, words.begin() + 3);

        // 149 147 1 0 1 2 3, and words of 8 5 4 40 letters and more
        return (numbers.size() * 1000) + (words.size() * 10) +
               words[3].size() + static_cast<std::size_t>(numbers[1] - 147);
    }

    static_assert(in_a_constant<re_std::allocator>() == 7000 + 170 + 40,
                  "a deque in a constant expression");
    #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
        static_assert(in_a_constant<layered>() == 7000 + 170 + 40,
                      "with any allocator from C++26 on");
    #endif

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
        D_TEST_CASE(tests_deque_model, "beside std's, at random"),
        D_TEST_CASE(tests_deque_places, "places that do not change"),
        D_TEST_CASE(tests_deque_objects, "objects, counted"),
        D_TEST_CASE(tests_deque_refusals, "objects that throw"),
        D_TEST_CASE(tests_deque_allocators, "allocators with a number"),
        D_TEST_CASE(tests_deque_famine, "allocators that refuse")
    };
    static const struct dj_test_case_spec OTHERS[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_deque_ranges, "braces, ranges and deduction"),
    #endif
        D_TEST_CASE(tests_deque_companions, "erase, swap, the order")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a deque does with its elements",
          ELEMENTS,
          sizeof(ELEMENTS) / sizeof(ELEMENTS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL },
        { "others",
          "ranges, companions",
          OTHERS,
          sizeof(OTHERS) / sizeof(OTHERS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "deque",
        "arrays that grow at both ends",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <deque>",
                              modules,
                              1);
}
