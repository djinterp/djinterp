/*******************************************************************************
* djinterp [re_std]                                               list_tests.cpp
*
*   re_std's <list>: long runs of random operations beside std's own list; that
* no element ever moves; what becomes of the elements, which are counted, and of
* the list when one of them throws, or the order it is sorted by; allocators
* that stay, that follow and that refuse; and what a later language adds.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/list/list_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <iterator>  // std::istream_iterator
#include <list>      // std::list, the model
#include <sstream>   // std::istringstream
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...
// re_std
#include "../../../../inc/re_std/cpp/list/list"  // the module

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
    #include <ranges>   // std::ranges::bidirectional_range
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::list;

    // same
    //   function: whether two lists hold the same, there and back.
    template<typename Ours,
             typename Theirs>
    bool same(
        const Ours&   _ours,
        const Theirs& _theirs
    )
    {
        typename Ours::const_iterator   ours   = _ours.begin();
        typename Theirs::const_iterator theirs = _theirs.begin();

        if ( (_ours.size() != _theirs.size()) ||
             (_ours.empty() != _theirs.empty()) )
        {
            return false;
        }

        for (; theirs != _theirs.end(); ++theirs, ++ours)
        {
            if ( (ours == _ours.end()) ||
                 (!(*ours == *theirs)) )
            {
                return false;
            }
        }

        if (ours != _ours.end())
        {
            return false;
        }

        while (theirs != _theirs.begin())
        {
            if (!(*--ours == *--theirs))
            {
                return false;
            }
        }

        return (ours == _ours.begin());
    }

    // there
    //   function: the place in a list with a number.
    template<typename List>
    typename List::iterator there(
        List& _list,
        int   _number
    )
    {
        typename List::iterator at = _list.begin();

        for (int i = 0; i < _number; ++i)
        {
            ++at;
        }

        return at;
    }

    // starts_after
    //   struct: an order: by the first letter, the last one first.
    struct starts_after
    {
        bool operator()(
            const std::string& _left,
            const std::string& _right
        ) const
        {
            return (_left.substr(0, 1) > _right.substr(0, 1));
        }

        bool operator()(
            int _left,
            int _right
        ) const
        {
            return (_left / 100 > _right / 100);
        }
    };

    // starts_alike
    //   struct: a test: whether two are the same to that order.
    struct starts_alike
    {
        template<typename Type>
        bool operator()(
            const Type& _left,
            const Type& _right
        ) const
        {
            const starts_after order = starts_after();

            return ( (!order(_left, _right)) &&
                     (!order(_right, _left)) );
        }
    };

    // follows_std
    //   function: whether a list goes on being what std's is, through thousands
    // of operations of all kinds.
    template<typename Type>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef list<Type>      Ours;
        typedef std::list<Type> Theirs;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;

        for (int step = 0; step < _steps; ++step)
        {
            const std::size_t size  = theirs.size();
            const int         at    = roll.below(size + 1);
            const int         end   = at + roll.below(size + 1 - at);
            const std::size_t count = roll.below(step % 50 == 0 ? 300 : 9);
            const Type        value = make_element<Type>(roll.below(1000));
            std::vector<Type> more;

            for (std::size_t i = 0; i < count; ++i)
            {
                more.push_back(make_element<Type>(roll.below(1000)));
            }

            Ours   our_other(more.begin(), more.end());
            Theirs their_other(more.begin(), more.end());

            typename Ours::iterator place = there(ours, at);

            switch (roll.below(20))
            {
            case 0:
            case 1:
                ours.push_back(value);
                theirs.push_back(value);
                break;
            case 2:
                ours.push_front(value);
                theirs.push_front(value);
                break;
            case 3:
                place = ours.insert(place, value);
                theirs.insert(there(theirs, at), value);
                D_TEST_REQUIRE(place == there(ours, at));
                break;
            case 4:
                if (size != 0)
                {
                    // one of its own
                    ours.insert(place, count, ours.back());
                    theirs.insert(there(theirs, at), count, theirs.back());
                }
                break;
            case 5:
                place = ours.insert(place, more.begin(), more.end());
                D_TEST_REQUIRE(place == there(ours, at));
                theirs.insert(there(theirs, at), more.begin(), more.end());
                break;
            case 6:
                place = ours.erase(place, there(ours, end));
                theirs.erase(there(theirs, at), there(theirs, end));
                D_TEST_REQUIRE(place == there(ours, at));
                break;
            case 7:
                if (size != 0)
                {
                    ours.erase(there(ours, at / 2));
                    theirs.erase(there(theirs, at / 2));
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

                    // the order of two is that of std's
                    D_TEST_REQUIRE(copy == ours);
                    D_TEST_REQUIRE( (ours < our_other) ==
                                    (theirs < their_other) );
                    our_other = copy;
                    swap(ours, our_other);
                }
                break;
            case 12:
                ours.reverse();
                theirs.reverse();
                break;
            case 13:
                ours.sort();
                theirs.sort();
                break;
            case 14:
                // of two that are the same to it, the first stays the first
                ours.sort(starts_after());
                theirs.sort(starts_after());
                our_other.sort(starts_after());
                their_other.sort(starts_after());
                ours.merge(our_other, starts_after());
                theirs.merge(their_other, starts_after());
                D_TEST_REQUIRE(our_other.empty());
                break;
            case 15:
                ours.splice(place, our_other);
                theirs.splice(there(theirs, at), their_other);
                D_TEST_REQUIRE(our_other.empty());
                break;
            case 16:
                {
                    const int half = static_cast<int>(count / 2);

                    ours.splice(place,
                                our_other,
                                there(our_other, half),
                                our_other.end());
                    theirs.splice(there(theirs, at),
                                  their_other,
                                  there(their_other, half),
                                  their_other.end());
                    D_TEST_REQUIRE(same(our_other, their_other));
                }
                break;
            case 17:
                if (size != 0)
                {
                    // within itself
                    ours.splice(ours.begin(), ours, there(ours, end / 2));
                    theirs.splice(theirs.begin(),
                                  theirs,
                                  there(theirs, end / 2));
                    ours.splice(ours.end(),
                                ours,
                                there(ours, at),
                                there(ours, end));
                    theirs.splice(theirs.end(),
                                  theirs,
                                  there(theirs, at),
                                  there(theirs, end));
                }
                break;
            case 18:
                if (size != 0)
                {
                    // and one of its own again
                    ours.remove(ours.front());
                    theirs.remove(Type(theirs.front()));
                    ours.unique(starts_alike());
                    theirs.unique(starts_alike());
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
    tests_list_model
      Integers and strings, through random operations.
    */
    bool
    tests_list_model()
    {
        D_TEST_REQUIRE(follows_std<int>(1, 6000));
        D_TEST_REQUIRE(follows_std<double>(2, 3000));
        D_TEST_REQUIRE(follows_std<std::string>(3, 6000));

        return true;
    }

    /*
    tests_list_places
      An element stays where it is, whatever happens around it and whichever
    list it is in, and so do the iterators.
    */
    bool
    tests_list_places()
    {
        const int           numbers[] = { 5, 3, 1, 4, 2 };
        list<int>           one(numbers, numbers + 5);
        list<int>           two(3, 9);
        list<int>::iterator three = there(one, 1);
        list<int>::iterator last  = one.end();
        const int* const    where = &*three;

        one.push_front(7);
        one.insert(three, 100, 8);
        one.erase(three++);
        D_TEST_REQUIRE( (*three == 1) && (*--three == 8) );

        three = one.insert(three, 3);

        const int* const now = &*three;

        D_TEST_REQUIRE(now != D_NULLPTR);
        static_cast<void>(where);
        one.sort();
        D_TEST_REQUIRE( (&*three == now) && (*++three == 4) );
        --three;
        one.reverse();
        one.unique();
        D_TEST_REQUIRE( (&*three == now) && (*--three == 4) );
        ++three;

        // to another list, and with it into a third
        two.splice(two.begin(), one, three);
        D_TEST_REQUIRE( (&two.front() == now) && (two.size() == 4) );

        list<int> other;

        other.swap(two);
        two.swap(one);
        D_TEST_REQUIRE( (&*other.begin() == now) && (three == other.begin()) );
        D_TEST_REQUIRE( (one.empty()) && (one.begin() == one.end()) );

        // an end stays with its list
        D_TEST_REQUIRE( (last == one.end()) && (last != two.end()) );

        // what can be read once, and the numbers 2 and 9 are no iterators
        std::istringstream text("4 5 6 7");

        other.insert(other.begin(),
                     std::istream_iterator<int>(text),
                     std::istream_iterator<int>());
        D_TEST_REQUIRE( (other.front() == 4) && (other.size() == 8) );
        D_TEST_REQUIRE( (*other.rbegin() == 9) && (*--other.rend() == 4) );
        D_TEST_REQUIRE(list<int>(2, 9).back() == 9);
        D_TEST_REQUIRE(other.max_size() > 1000);

        return true;
    }

    /*
    tests_list_objects
      Every object that is made is destroyed, and none is copied or moved but
    for one that is new.
    */
    bool
    tests_list_objects()
    {
        const std::ptrdiff_t before = counted::alive();

        {
            list<counted> one;
            list<counted> two;

            for (int i = 0; i < 100; ++i)
            {
                one.push_back(counted((i * 37) % 100));
                two.push_front(counted(i));
            }

            D_TEST_REQUIRE(counted::alive() == before + 200);
            counted::copies() = 0;
            counted::moves()  = 0;
            one.sort();
            two.reverse();
            one.merge(two);
            one.splice(one.begin(), one, --one.end());
            two.swap(one);
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );
            D_TEST_REQUIRE(two.front().value == 99);
            D_TEST_REQUIRE(two.unique() == 99);
            D_TEST_REQUIRE(two.remove(two.back()) == 2);
            D_TEST_REQUIRE(two.size() == 99);
            D_TEST_REQUIRE(counted::alive() == before + 99);

            // elements that are there get their values, and no others are made
            one.assign(60, counted(4));
            one = two;
            one.resize(30);
            D_TEST_REQUIRE(counted::alive() == before + 129);
            one.resize(35, one.front());
            D_TEST_REQUIRE(one.back() == one.front());
            one.clear();
            D_TEST_REQUIRE( (one.empty()) && (one.size() == 0) );
        }

        D_TEST_REQUIRE(counted::alive() == before);

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        {
            list<counted> one;

            counted::copies() = 0;
            D_TEST_REQUIRE(one.emplace_back(2, 3).value == 6);
            D_TEST_REQUIRE(one.emplace_front(3, 3).value == 9);
            D_TEST_REQUIRE(one.emplace(one.end(), 4, 3)->value == 12);
            one.insert(one.begin(), counted(1));

            const counted* const where = &one.front();
            list<counted>        two(re_std::move(one));

            D_TEST_REQUIRE( (&two.front() == where) && (one.empty()) );
            one = re_std::move(two);
            D_TEST_REQUIRE( (&one.front() == where) && (two.empty()) );
            two.splice(two.end(), re_std::move(one));
            D_TEST_REQUIRE( (two.size() == 4) && (counted::copies() == 0) );
        }

        {
            // what can be neither copied nor moved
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

            list<rock> rocks;

            rocks.emplace_back(3);
            rocks.emplace_front(1);
            rocks.emplace(--rocks.end(), 2);
            rocks.sort([](const rock& _left, const rock& _right)
                       { return (_left.weight > _right.weight); });
            rocks.remove_if([](const rock& _rock)
                            { return (_rock.weight == 2); });
            D_TEST_REQUIRE( (rocks.size() == 2)          &&
                            (rocks.front().weight == 3)  &&
                            (rocks.back().weight == 1) );
        }
    #endif

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

    /*
    tests_list_refusals
      A copy or an order that throws, wherever it does. After a copy the list is
    as it was; after an order all elements are still there.
    */
    bool
    tests_list_refusals()
    {
        const std::ptrdiff_t before = counted::alive();

        for (int kind = 0; kind < 6; ++kind)
        {
            for (int patience = 0; patience < 40; ++patience)
            {
                list<counted> one;
                list<counted> two;
                const counted more[4]    = { 6, 7, 8, 9 };
                bool          has_thrown = false;

                for (int i = 0; i < 9; ++i)
                {
                    one.push_back(counted((i * 5) % 9));
                    two.push_back(counted(i));
                }

                if (kind == 5)
                {
                    one.sort();
                }

                const list<counted> was(one);

                counted::patience() = patience;

                try
                {
                    switch (kind)
                    {
                    case 0:
                        one.push_front(more[0]);
                        break;
                    case 1:
                        one.insert(++one.begin(), more, more + 4);
                        break;
                    case 2:
                        one.resize(20, more[1]);
                        break;
                    case 3:
                        one.insert(one.end(), 5, one.front());
                        break;
                    case 4:
                        one.sort();
                        break;
                    default:
                        one.merge(two);
                        break;
                    }
                }
                catch (const refusal&)
                {
                    has_thrown = true;
                }

                counted::patience() = -1;

                int sum = 0;

                for (list<counted>::iterator at = one.begin();
                     at != one.end();
                     ++at)
                {
                    sum += at->value;
                }

                for (list<counted>::iterator at = two.begin();
                     at != two.end();
                     ++at)
                {
                    sum += at->value;
                }

                // 0 to 8, twice; and as many as the lists say
                if ( (has_thrown) ||
                     (kind >= 4) )
                {
                    D_TEST_REQUIRE(sum == 72);
                    D_TEST_REQUIRE(one.size() + two.size() == 18);
                    D_TEST_REQUIRE(counted::alive() ==
                                   before + 4 + 9 + 18);
                }

                if ( (has_thrown) &&
                     (kind < 4) )
                {
                    D_TEST_REQUIRE(one == was);
                }
            }
        }

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

    /*
    tests_list_allocators
      Room goes back to the allocator that gave it, whether that follows its
    elements or stays; and what is refused some is as it was.
    */
    template<bool Follows>
    bool returns_its_rooms()
    {
        typedef numbered<std::string, Follows> Allocator;
        typedef list<std::string, Allocator>   List;

        {
            List one(3, std::string(30, 'a'), Allocator(1));
            List two(5, std::string(30, 'b'), Allocator(2));

            one = two;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 2 : 1));

            List three(re_std::move(two), Allocator(3));

            D_TEST_REQUIRE(three.get_allocator().number == 3);
            D_TEST_REQUIRE( (three.size() == 5) && (three.back()[0] == 'b') );
            one = re_std::move(three);
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 3 : 1));
        #endif
            one.push_back("c");
            D_TEST_REQUIRE( (one.size() == 6) && (one.front()[29] == 'b') );

            List four(one, one.get_allocator());

            four.sort();
            four.splice(four.begin(), one);
            four.unique();
            D_TEST_REQUIRE(four.size() == 4);
            swap(one, four);
            D_TEST_REQUIRE( (one.back() == "c") && (four.empty()) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    bool
    tests_list_allocators()
    {
        typedef list<int, numbered<int, false> > Numbers;

        D_TEST_REQUIRE(returns_its_rooms<false>());
        D_TEST_REQUIRE(returns_its_rooms<true>());

        // it is refused the first room, or one after some
        D_TEST_REQUIRE(endures<Numbers>(0, 0));
        D_TEST_REQUIRE(endures<Numbers>(3, 100));

        // re_std's own takes no room in a list
        D_TEST_REQUIRE(sizeof(list<int>) ==
                       (2 * sizeof(void*)) + sizeof(std::size_t));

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
    tests_list_companions
      erase and erase_if, swap, and the order of two.
    */
    bool
    tests_list_companions()
    {
        const int numbers[] = { 1, 2, 3, 2, 5, 2, 7 };
        list<int> one(numbers, numbers + 7);
        list<int> two;

        D_TEST_REQUIRE(re_std::erase(one, 2L) == 3);
        D_TEST_REQUIRE( (one.size() == 4) && (*++one.begin() == 3) );
        one.push_back(4);
        D_TEST_REQUIRE(re_std::erase_if(one, is_odd) == 4);
        D_TEST_REQUIRE( (one.size() == 1) && (one.front() == 4) );
        swap(one, two);
        D_TEST_REQUIRE( (one.empty()) && (two.size() == 1) );
        D_TEST_REQUIRE( (one < two) && (!(two <= one)) );
        D_TEST_REQUIRE( (two > one) && (two >= two) );
        D_TEST_REQUIRE( (one != two) && (!(one == two)) );
        one.push_back(5);
        two.push_back(1);
        D_TEST_REQUIRE( (two < one) && (one != two) );

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // they come with the umbrella; where std's is found too, one is taken
        using std::begin;

        D_TEST_REQUIRE( (begin(two) == two.begin())              &&
                        (re_std::cend(two) == two.cend())        &&
                        (re_std::crbegin(two) == two.crbegin())  &&
                        (re_std::size(two) == two.size())        &&
                        (!re_std::empty(two)) );
    #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // is_deduced
        //   trait: whether a list can be deduced from these: not here.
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
            std::void_t<decltype(list(std::declval<Args>()...))>,
            Args...
        >
            : std::true_type
        {};
    #endif

    static_assert(std::is_nothrow_move_constructible<
                      list<std::string> >::value,
                  "a list moves in a vector");
    static_assert(std::is_nothrow_move_assignable<list<std::string> >::value,
                  "and is moved to");
    static_assert(!std::is_convertible<list<int>::const_iterator,
                                       list<int>::iterator>::value,
                  "nothing writes through what reads");
    static_assert(!std::is_convertible<list<int>::const_reverse_iterator,
                                       list<int>::reverse_iterator>::value,
                  "nor backwards");
    static_assert(std::is_trivially_copyable<list<int>::iterator>::value,
                  "an iterator is a pointer in all but name");

    // branch
    //   struct: something with a list of its own kind in it.
    struct branch
    {
        list<branch>           twigs;
        list<branch>::iterator longest;
    };

    /*
    tests_list_ranges
      Lists in braces, and ranges, which may be ones that can be read once.
    */
    bool
    tests_list_ranges()
    {
        const std::vector<int>       sized  = { 1, 2, 3 };
        const std::forward_list<int> counts = { 4, 5 };
        list<int>                    one    = { 9, 8 };
        branch                       tree;

        one.append_range(sized);
        one.prepend_range(counts);
        D_TEST_REQUIRE(*one.insert_range(--one.end(), counts) == 4);
        D_TEST_REQUIRE(one == (list<int>{ 4, 5, 9, 8, 1, 2, 4, 5, 3 }));
        one.assign_range(counts);
        D_TEST_REQUIRE(one == (list<int>{ 4, 5 }));
        one = { 1, 2, 3 };
        one.insert(++one.begin(), { 6, 7 });
        D_TEST_REQUIRE(one == (list<int>{ 1, 6, 7, 2, 3 }));
        one.append_range(one);
        D_TEST_REQUIRE( (one.size() == 10) && (one.back() == 3) );
        D_TEST_REQUIRE((list<long>(re_std::from_range, sized) ==
                        list<long>{ 1, 2, 3 }));

        tree.twigs.push_back(branch());
        tree.longest = tree.twigs.begin();
        tree.longest->twigs.resize(3);
        D_TEST_REQUIRE(tree.twigs.front().twigs.size() == 3);

        // what cannot be copied at all
        list<std::unique_ptr<int> > owned;

        owned.push_back(std::unique_ptr<int>(new int(4)));
        owned.push_front(nullptr);
        owned.resize(4);
        owned.remove(nullptr);
        D_TEST_REQUIRE( (owned.size() == 1) && (*owned.front() == 4) );

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // std's views, one of which can be read once
        std::istringstream text("4 5 6");
        const list         squares(re_std::from_range,
                                   std::views::iota(1, 5) |
                                       std::views::transform(
                                           [](int _x) { return _x * _x; }));

        one = { 7, 8 };
        one.insert_range(++one.begin(), std::views::istream<int>(text));
        D_TEST_REQUIRE(squares == (list<int>{ 1, 4, 9, 16 }));
        D_TEST_REQUIRE(one == (list<int>{ 7, 4, 5, 6, 8 }));

        // as many as are asked for, by an iterator that can only be moved
        std::istringstream more("1 2 3");
        auto               read = std::views::istream<int>(more);

        one.assign_range(std::views::counted(read.begin(), 2));
        D_TEST_REQUIRE(one == (list<int>{ 1, 2 }));
        one.assign_range(one | std::views::filter(is_odd));
        D_TEST_REQUIRE(one.size() == 1);
    #endif

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        list numbers{ 1, 2, 3 };
        list copied(sized.begin(), sized.end());
        list ranged(re_std::from_range, counts);
        list nested{ numbers, copied };

        static_assert(std::is_same<decltype(copied), list<int> >::value,
                      "from two iterators");
        static_assert(std::is_same<decltype(ranged), list<int> >::value,
                      "from a range");
        static_assert(std::is_same<decltype(nested),
                                   list<list<int> > >::value,
                      "of lists");
        static_assert(is_deduced<void, int*, int*,
                                 re_std::allocator<int> >::value,
                      "with an allocator");
        static_assert(!is_deduced<void, int*, int*, counted>::value,
                      "and with nothing else");
        static_assert(!is_deduced<void, std::size_t, int, counted>::value,
                      "nor of a count and a value");
        D_TEST_REQUIRE( (copied == numbers) && (nested.back() != ranged) );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(std::bidirectional_iterator<list<int>::iterator>,
                  "there and back");
    static_assert(!std::random_access_iterator<list<int>::iterator>,
                  "and no further");
    static_assert(std::ranges::bidirectional_range<const list<int> >,
                  "a range of std's");
    static_assert(std::is_same<decltype(list<double>() <=> list<double>()),
                               std::partial_ordering>::value,
                  "some numbers have no order");

    // pebble
    //   struct: what is made of a number alone, and can only be copied.
    struct pebble
    {
        int weight;

        constexpr explicit pebble(
            int _weight
        )
            : weight(_weight)
        {}

        constexpr pebble(
            const pebble& _other
        )
            : weight(_other.weight)
        {}

        pebble& operator=(const pebble&) = delete;

        friend constexpr auto operator<=>(
            const pebble&,
            const pebble&
        ) = default;
    };

    // in_a_constant
    //   function: what lists come to as the program compiles.
    template<template<typename> class Allocator>
    constexpr int in_a_constant()
    {
        list<int, Allocator<int> >       numbers = { 3, 1, 2 };
        list<pebble, Allocator<pebble> > pebbles;
        list<pebble, Allocator<pebble> > others(1, pebble(4));

        numbers.push_front(numbers.back());
        numbers.sort();
        numbers.erase(numbers.begin());
        numbers.resize(5, 7);
        numbers.unique();

        for (int i = 0; i < 6; ++i)
        {
            pebbles.emplace_back((i * 5) % 6);
        }

        pebbles.sort();
        pebbles.merge(others);
        pebbles.reverse();
        pebbles.remove(pebbles.front());
        pebbles.splice(pebbles.end(), pebbles, pebbles.begin());
        swap(pebbles, others);

        // 2 3 7, and 4 4 3 2 1 0 with the first of them last
        int sum = 0;

        for (int number : numbers)
        {
            sum = (sum * 10) + number;
        }

        for (const pebble& stone : others)
        {
            sum = (sum * 10) + stone.weight;
        }

        return sum + (pebbles.empty() ? 0 : 1);
    }

    static_assert(in_a_constant<re_std::allocator>() == 237432104,
                  "a list in a constant expression");
    #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
        static_assert(in_a_constant<layered>() == 237432104,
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
        D_TEST_CASE(tests_list_model, "beside std's, at random"),
        D_TEST_CASE(tests_list_places, "places that do not change"),
        D_TEST_CASE(tests_list_objects, "objects, counted"),
        D_TEST_CASE(tests_list_refusals, "objects that throw"),
        D_TEST_CASE(tests_list_allocators, "allocators with a number")
    };
    static const struct dj_test_case_spec OTHERS[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_list_ranges, "braces, ranges and deduction"),
    #endif
        D_TEST_CASE(tests_list_companions, "erase, swap, the order")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a list does with its elements",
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
        "list",
        "elements that stay where they are",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <list>",
                              modules,
                              1);
}
