/*******************************************************************************
* djinterp [re_std]                                                set_tests.cpp
*
*   re_std's <set>: long runs of random operations beside std's set and
* multiset, with an order to which many that differ are the same; that no
* element ever moves, and how often two are compared; what becomes of the
* elements, which are counted, when one of them or the order throws; allocators
* that stay, that follow and that refuse; node handles; and what a later
* language adds.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/set/set_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <iterator>  // std::istream_iterator
#include <set>       // std::set, std::multiset, the models
#include <sstream>   // std::istringstream
#include <string>    // std::string
#include <utility>   // std::pair
#include <vector>    // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...
// re_std
#include "../../../../inc/re_std/cpp/set/set"  // the module

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <list>         // std::list
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_same, std::is_nothrow_...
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
    using re_std::multiset;
    using re_std::set;

    // roughly
    //   struct: an order to which many are the same: numbers by their tens, and
    // strings by their first letter. It takes a letter for a string.
    struct roughly
    {
        typedef void is_transparent;

        bool operator()(
            int _left,
            int _right
        ) const
        {
            return (_left / 10 < _right / 10);
        }

        bool operator()(
            const std::string& _left,
            const std::string& _right
        ) const
        {
            return (_left.substr(0, 1) < _right.substr(0, 1));
        }

        bool operator()(
            const std::string& _left,
            char               _right
        ) const
        {
            return ( (_left.empty()) ||
                     (_left[0] < _right) );
        }

        bool operator()(
            char               _left,
            const std::string& _right
        ) const
        {
            return ( (!_right.empty()) &&
                     (_left < _right[0]) );
        }
    };

    // lettered
    //   struct: the order of strings, no two of which are the same to it, but a
    // letter is the same as all that begin with it.
    struct lettered
        : roughly
    {
        using roughly::operator();

        bool operator()(
            const std::string& _left,
            const std::string& _right
        ) const
        {
            return (_left < _right);
        }
    };

    // counts
    //   struct: an order that counts how often it is asked.
    struct counts
    {
        int* times;

        explicit counts(
            int* _times
        )
            : times(_times)
        {}

        bool operator()(
            int _left,
            int _right
        ) const
        {
            ++*times;

            return (_left < _right);
        }
    };

    // same
    //   function: whether a container holds what the model does, both ways.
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
    //   function: the place in a container with a number.
    template<typename Container>
    typename Container::iterator there(
        Container& _elements,
        int        _number
    )
    {
        typename Container::iterator at = _elements.begin();

        for (int i = 0; i < _number; ++i)
        {
            ++at;
        }

        return at;
    }

    // number
    //   function: the number of a place in a container.
    template<typename Container,
             typename Iterator>
    int number(
        Container& _elements,
        Iterator   _place
    )
    {
        typename Container::iterator at    = _elements.begin();
        int                          count = 0;

        while (at != _place)
        {
            ++at;
            ++count;
        }

        return count;
    }

    // number
    //   function: the same of what insert gives where each key is there once:
    // the number of the place, or -1 less than that if it was there already.
    template<typename Container,
             typename Iterator>
    int number(
        Container&                          _elements,
        const re_std::pair<Iterator, bool>& _done
    )
    {
        const int at = number(_elements, _done.first);

        return _done.second ? at : (-1 - at);
    }

    template<typename Container,
             typename Iterator>
    int number(
        Container&                       _elements,
        const std::pair<Iterator, bool>& _done
    )
    {
        const int at = number(_elements, _done.first);

        return _done.second ? at : (-1 - at);
    }

    // follows_std
    //   function: whether a container goes on being what std's is through
    // thousands of operations of all kinds, and finds what std's does.
    template<typename Ours,
             typename Theirs>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef typename Ours::value_type Key;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;

        for (int step = 0; step < _steps; ++step)
        {
            const std::size_t size  = theirs.size();
            const int         at    = roll.below(size + 1);
            const int         end   = at + roll.below(size + 1 - at);
            const int         count = roll.below(step % 50 == 0 ? 300 : 9);
            const Key         key   = make_element<Key>(roll.below(1000));
            std::vector<Key>  more;

            for (int i = 0; i < count; ++i)
            {
                more.push_back(make_element<Key>(roll.below(1000)));
            }

            switch (roll.below(12))
            {
            case 0:
            case 1:
            case 2:
                D_TEST_REQUIRE(number(ours, ours.insert(key)) ==
                               number(theirs, theirs.insert(key)));
                break;
            case 3:
            case 4:
                // anywhere, and where it belongs
                D_TEST_REQUIRE(
                    number(ours, ours.insert(there(ours, at), key)) ==
                    number(theirs, theirs.insert(there(theirs, at), key)));
                D_TEST_REQUIRE(
                    number(ours, ours.insert(ours.lower_bound(key), key)) ==
                    number(theirs,
                           theirs.insert(theirs.lower_bound(key), key)));
                break;
            case 5:
                ours.insert(more.begin(), more.end());
                theirs.insert(more.begin(), more.end());
                break;
            case 6:
                D_TEST_REQUIRE(
                    number(ours,
                           ours.erase(there(ours, at), there(ours, end))) ==
                    at);
                theirs.erase(there(theirs, at), there(theirs, end));
                break;
            case 7:
            case 8:
                if (size != 0)
                {
                    D_TEST_REQUIRE(
                        number(ours, ours.erase(there(ours, at / 2))) ==
                        at / 2);
                    theirs.erase(there(theirs, at / 2));
                }
                break;
            case 9:
                D_TEST_REQUIRE(ours.erase(key) == theirs.erase(key));
                break;
            case 10:
                {
                    const Ours   copy(ours);
                    Ours         our_other(more.begin(), more.end());
                    const Theirs their_other(more.begin(), more.end());

                    // the order of two is that of std's
                    D_TEST_REQUIRE(copy == ours);
                    D_TEST_REQUIRE( (ours < our_other) ==
                                    (theirs < their_other) );
                    our_other = copy;
                    swap(ours, our_other);
                }
                break;
            default:
                if (count == 0)
                {
                    ours.clear();
                    theirs.clear();
                }
                break;
            }

            const Ours&   our_view   = ours;
            const Theirs& their_view = theirs;

            if ( (!same(ours, theirs))                           ||
                 (our_view.count(key) != their_view.count(key))  ||
                 (our_view.contains(key) != (their_view.count(key) != 0)) )
            {
                return false;
            }

            // of several find gives the first; std's may give any of them
            D_TEST_REQUIRE(our_view.find(key) ==
                           ((our_view.count(key) != 0)
                                ? our_view.lower_bound(key)
                                : our_view.end()));
            D_TEST_REQUIRE(number(our_view, our_view.lower_bound(key)) ==
                           number(their_view, their_view.lower_bound(key)));
            D_TEST_REQUIRE(number(ours, ours.equal_range(key).second) ==
                           number(theirs, theirs.upper_bound(key)));
        }

        return true;
    }

    /*
    tests_set_model
      Integers and strings, through random operations.
    */
    bool
    tests_set_model()
    {
        typedef std::string Text;

        D_TEST_REQUIRE( (follows_std<set<int>, std::set<int> >(1, 3000)) );
        D_TEST_REQUIRE( (follows_std<multiset<int>,
                                     std::multiset<int> >(2, 3000)) );
        D_TEST_REQUIRE( (follows_std<set<int, roughly>,
                                     std::set<int, roughly> >(3, 3000)) );
        D_TEST_REQUIRE( (follows_std<multiset<int, roughly>,
                                     std::multiset<int, roughly> >(4, 3000)) );
        D_TEST_REQUIRE( (follows_std<set<Text>, std::set<Text> >(5, 3000)) );
        D_TEST_REQUIRE( (follows_std<multiset<Text, roughly>,
                                     std::multiset<Text, roughly> >(6,
                                                                    3000)) );

        return true;
    }

    /*
    tests_set_places
      An element stays where it is, whatever happens around it, and so do the
    iterators; and what is in order is put in with a comparison or two each.
    */
    bool
    tests_set_places()
    {
        const int          numbers[] = { 5, 3, 1, 4, 3, 2 };
        set<int>           one(numbers, numbers + 6);
        set<int>           two;
        set<int>::iterator three = one.find(3);
        const int* const   where = &*three;

        for (int i = 10; i < 1000; ++i)
        {
            one.insert(i);
        }

        one.erase(1);
        one.erase(one.find(100), one.end());
        D_TEST_REQUIRE( (&*one.find(3) == where) && (*++three == 4) );
        two.swap(one);
        D_TEST_REQUIRE( (one.empty()) && (one.begin() == one.end()) );
        D_TEST_REQUIRE( (&*two.find(3) == where) && (*--three == 3) );
        D_TEST_REQUIRE( (*two.begin() == 2) && (*two.rbegin() == 99) );

        // a key of its own, which is gone before the last that has it
        multiset<int> many(numbers, numbers + 6);

        D_TEST_REQUIRE( (many.size() == 6) && (many.count(3) == 2) );
        D_TEST_REQUIRE(many.erase(*many.find(3)) == 2);
        D_TEST_REQUIRE( (many.size() == 4) && (many.find(3) == many.end()) );

        // what can be read once, and in order
        std::istringstream    text("1 2 3 3 4 5 6 7 8 9 9");
        int                   times = 0;
        const counts          order(&times);
        set<int, counts>      read(std::istream_iterator<int>(text),
                                   std::istream_iterator<int>(),
                                   order);
        multiset<int, counts> again(read.begin(), read.end(), order);

        D_TEST_REQUIRE( (read.size() == 9) && (again.size() == 9) );
        D_TEST_REQUIRE(times <= (2 * 11) + 9);

        // two sets are copied, and compared, without asking the order
        times = 0;

        const set<int, counts> copy(read);

        D_TEST_REQUIRE( (copy == read) && (times == 0) );
        D_TEST_REQUIRE(one.max_size() > 1000);

        return true;
    }

    /*
    tests_set_objects
      Every object that is made is destroyed, and none is copied or moved but
    for one that is new.
    */
    bool
    tests_set_objects()
    {
        const std::ptrdiff_t alive = counted::alive();

        {
            set<counted>      one;
            multiset<counted> many;

            for (int i = 0; i < 200; ++i)
            {
                one.insert(counted((i * 37) % 100));
                many.insert(counted((i * 37) % 100));
            }

            D_TEST_REQUIRE(counted::alive() == alive + 300);
            counted::copies() = 0;
            counted::moves()  = 0;

            for (int i = 0; i < 100; i += 2)
            {
                const counted key(i);

                D_TEST_REQUIRE(one.erase(key) == 1);
                D_TEST_REQUIRE(many.erase(key) == 2);
            }

            set<counted> two;

            two.swap(one);
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );
            D_TEST_REQUIRE(counted::alive() == alive + 150);
            one = two;
            one.insert(many.begin(), many.end());
            D_TEST_REQUIRE( (one == two) && (one.begin()->value == 1) );
            one.clear();
            D_TEST_REQUIRE( (one.empty()) && (one.begin() == one.end()) );
        }

        D_TEST_REQUIRE(counted::alive() == alive);

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        {
            set<counted> one;

            one.emplace(3, 3);
            one.insert(counted(4));
            counted::copies() = 0;
            counted::moves()  = 0;

            // one that is there already is neither made nor touched
            counted nine(9);

            D_TEST_REQUIRE(!one.insert(re_std::move(nine)).second);
            D_TEST_REQUIRE(!one.emplace(nine).second);
            D_TEST_REQUIRE(one.emplace_hint(one.begin(), nine)->value == 9);
            D_TEST_REQUIRE( (nine.value == 9) && (counted::moves() == 0) );

            const counted* const where = &*one.begin();
            set<counted>         two(re_std::move(one));

            D_TEST_REQUIRE( (&*two.begin() == where) && (one.empty()) );
            one = re_std::move(two);
            D_TEST_REQUIRE( (&*one.begin() == where) && (two.empty()) );
            D_TEST_REQUIRE( (one.size() == 2) && (counted::copies() == 0) );
            two.insert(7);
            D_TEST_REQUIRE( (two.size() == 1) && (counted::moves() == 1) );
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

                bool operator<(
                    const rock& _other
                ) const
                {
                    return (weight < _other.weight);
                }
            };

            multiset<rock> rocks;

            rocks.emplace(3);
            rocks.emplace(1);
            rocks.emplace_hint(rocks.end(), 3);
            rocks.erase(rocks.begin());
            D_TEST_REQUIRE( (rocks.size() == 2) &&
                            (rocks.begin()->weight == 3) );
        }
    #endif

        D_TEST_REQUIRE(counted::alive() == alive);

        return true;
    }

    /*
    tests_set_refusals
      A copy or a comparison that throws, wherever it does. The set is as it
    was, but for what a range has put in before.
    */
    bool
    tests_set_refusals()
    {
        const std::ptrdiff_t alive = counted::alive();

        for (int kind = 0; kind < 6; ++kind)
        {
            for (int patience = 0; patience < 60; ++patience)
            {
                multiset<counted> one;
                set<counted>      two;
                const counted     more[4]    = { 4, 17, 4, -3 };
                bool              has_thrown = false;

                for (int i = 0; i < 20; ++i)
                {
                    one.insert(counted((i * 7) % 10));
                    two.insert(counted(i + 20));
                }

                const multiset<counted> was(one);

                counted::patience() = patience;

                try
                {
                    switch (kind)
                    {
                    case 0:
                        one.insert(more[0]);
                        break;
                    case 1:
                        one.insert(one.begin(), more[0]);
                        break;
                    case 2:
                        one = multiset<counted>(two.begin(), two.end());
                        break;
                    case 3:
                        one.erase(more[0]);
                        break;
                    case 4:
                        one.insert(more, more + 4);
                        break;
                    default:
                        two.insert(one.begin(), one.end());
                        break;
                    }
                }
                catch (const refusal&)
                {
                    has_thrown = true;
                }

                counted::patience() = -1;

                if ( (has_thrown) &&
                     (kind != 4) )
                {
                    D_TEST_REQUIRE(one == was);
                }

                // whatever is in is in order, and nothing is left over
                const multiset<counted> ones(one.begin(), one.end());
                const set<counted>      twos(two.begin(), two.end());

                D_TEST_REQUIRE( (ones == one) && (twos == two) );
                D_TEST_REQUIRE(counted::alive() ==
                               static_cast<std::ptrdiff_t>(
                                   alive + 4 + 20 +
                                   (2 * (one.size() + two.size()))));
            }
        }

        D_TEST_REQUIRE(counted::alive() == alive);

        return true;
    }

    // returns_its_rooms
    //   function: whether every room goes back to the allocator that gave it,
    // be it one that follows its elements or one that stays.
    template<bool Follows>
    bool returns_its_rooms()
    {
        typedef numbered<std::string, Follows>                    Allocator;
        typedef set<std::string, re_std::less<std::string>, Allocator>
                                                                  Set;

        const std::string texts[] = { "a", "b", std::string(30, 'c'), "d" };

        {
            Set one(texts, texts + 2, Allocator(1));
            Set two(texts,
                    texts + 4,
                    re_std::less<std::string>(),
                    Allocator(2));

            one = two;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 2 : 1));

            Set three(re_std::move(two), Allocator(3));

            D_TEST_REQUIRE(three.get_allocator().number == 3);
            D_TEST_REQUIRE( (three.size() == 4) && (two.empty()) );
            one = re_std::move(three);
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 3 : 1));
        #endif
            one.insert("e");
            D_TEST_REQUIRE( (one.size() == 5) && (*one.rbegin() == "e") );

            Set four(one, one.get_allocator());

            four.erase("a");
            swap(one, four);
            D_TEST_REQUIRE( (one.size() == 4) && (four.count("a") == 1) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    /*
    tests_set_allocators
      Rooms go back to where they are from, and a set that is refused one is as
    it was.
    */
    bool
    tests_set_allocators()
    {
        typedef multiset<int, re_std::less<int>, numbered<int, false> > Numbers;

        D_TEST_REQUIRE(returns_its_rooms<false>());
        D_TEST_REQUIRE(returns_its_rooms<true>());

        {
            const int     more[] = { 4, 1, 3 };
            Numbers       one(more, more + 3);
            const Numbers was(one);
            const Numbers others(more, more + 2);

            for (int rooms = 0; rooms < 2; ++rooms)
            {
                bool is_refused = false;

                ledger::left() = rooms;

                try
                {
                    one = others;
                }
                catch (const refusal&)
                {
                    is_refused = true;
                }

                ledger::left() = -1;
                D_TEST_REQUIRE( (is_refused) && (one == was) );
            }

            one.insert(3);
            D_TEST_REQUIRE( (one.size() == 4) && (one.count(3) == 2) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        // the order and re_std's allocator take no room
        D_TEST_REQUIRE(sizeof(set<int>) == 5 * sizeof(void*));

        return true;
    }

    /*
    tests_set_finds
      What an order takes for a key is found without one.
    */
    bool
    tests_set_finds()
    {
        const char* const texts[] = { "ant", "bee", "asp", "cat", "ant" };
        set<std::string, lettered>       zoo(texts, texts + 5);
        const set<std::string, lettered> view(zoo);

        D_TEST_REQUIRE( (*zoo.find('a') == "ant") && (zoo.count('a') == 2) );
        D_TEST_REQUIRE( (view.contains('c')) && (!view.contains('d')) );
        D_TEST_REQUIRE( (view.find('d') == view.end()) &&
                        (*view.find('b') == "bee") );
        D_TEST_REQUIRE( (*zoo.lower_bound('b') == "bee") &&
                        (*view.upper_bound('a') == "bee") );
        D_TEST_REQUIRE(zoo.equal_range('a').first == zoo.begin());
        D_TEST_REQUIRE(*view.equal_range('a').second == "bee");
        D_TEST_REQUIRE( (*zoo.upper_bound('b') == "cat") &&
                        (*view.lower_bound('c') == "cat") );

        D_TEST_REQUIRE( (view.value_comp()("ant", 'b')) &&
                        (!view.key_comp()("asp", "ant")) );

        // the same of a multiset, where the first goes before the others
        multiset<std::string, roughly> many(texts, texts + 5);

        D_TEST_REQUIRE( (many.count('a') == 3) && (*many.find('a') == "ant") );
        D_TEST_REQUIRE(*--many.upper_bound('a') == "ant");
        D_TEST_REQUIRE(*++many.lower_bound('a') == "asp");

    #if RE_STD_LANG_IS_CPP23_OR_HIGHER
        D_TEST_REQUIRE(zoo.extract('b').value() == "bee");
        D_TEST_REQUIRE( (zoo.erase('a') == 2) && (zoo.size() == 1) );
    #endif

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
    tests_set_companions
      erase_if, swap, and the order of two.
    */
    bool
    tests_set_companions()
    {
        const int     numbers[] = { 1, 2, 3, 2, 5, 2, 7 };
        set<int>      one(numbers, numbers + 7);
        set<int>      two;
        multiset<int> many(numbers, numbers + 7);
        multiset<int> few;

        D_TEST_REQUIRE(re_std::erase_if(one, is_odd) == 4);
        D_TEST_REQUIRE( (one.size() == 1) && (*one.begin() == 2) );
        D_TEST_REQUIRE(re_std::erase_if(many, is_odd) == 4);
        D_TEST_REQUIRE( (many.size() == 3) && (*many.rbegin() == 2) );
        swap(one, two);
        swap(many, few);
        D_TEST_REQUIRE( (one.empty()) && (two.count(2) == 1) );
        D_TEST_REQUIRE( (many.empty()) && (few.count(2) == 3) );
        D_TEST_REQUIRE( (one < two) && (!(two <= one)) );
        D_TEST_REQUIRE( (two > one) && (two >= two) );
        D_TEST_REQUIRE( (one != two) && (!(one == two)) );
        D_TEST_REQUIRE( (many < few) && (few >= many) && (many != few) );

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // they come with the umbrella; where std's is found too, one is taken
        using std::begin;

        D_TEST_REQUIRE( (begin(two) == two.begin())        &&
                        (re_std::cend(two) == two.cend())  &&
                        (re_std::size(few) == 3) );
    #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    static_assert(std::is_same<set<int>::iterator,
                               set<int>::const_iterator>::value,
                  "nobody writes to a key");
    static_assert(std::is_same<set<int>::node_type,
                               multiset<int, roughly>::node_type>::value,
                  "an element goes from one to the other");
    static_assert(std::is_nothrow_move_constructible<
                      set<std::string> >::value,
                  "a set moves in a vector");
    static_assert(std::is_nothrow_move_assignable<
                      multiset<std::string> >::value,
                  "and is moved to");
    static_assert(std::is_trivially_copyable<set<int>::iterator>::value,
                  "an iterator is a pointer in all but name");
    static_assert(!std::is_copy_constructible<set<int>::node_type>::value,
                  "one element has one handle");
    static_assert(!re_std::uses_allocator<set<int>::node_type,
                                          re_std::allocator<int> >::value,
                  "which has an allocator, and is given none");

    /*
    tests_set_handles
      An element that leaves one set and comes to another, by a handle or with
    all others, and is neither copied nor moved.
    */
    bool
    tests_set_handles()
    {
        typedef set<counted>      Set;
        typedef multiset<counted> Many;

        const std::ptrdiff_t alive = counted::alive();

        {
            Set  one;
            Many many;

            for (int i = 0; i < 10; ++i)
            {
                one.emplace(i);
                many.emplace(i / 2);
            }

            const counted* const where = &*one.find(7);

            counted::copies() = 0;
            counted::moves()  = 0;

            // its key can be changed as long as it is in no set
            Set::node_type node = one.extract(one.find(7));

            D_TEST_REQUIRE( (static_cast<bool>(node)) && (!node.empty()) );
            node.value().value = 4;

            Set::insert_return_type done = one.insert(re_std::move(node));

            D_TEST_REQUIRE( (!done.inserted) && (node.empty()) );
            D_TEST_REQUIRE( (done.position->value == 4) &&
                            (&done.node.value() == where) );
            done.node.value().value = 70;
            done = one.insert(re_std::move(done.node));
            D_TEST_REQUIRE( (done.inserted) && (done.node.empty()) );
            D_TEST_REQUIRE( (&*one.rbegin() == where) && (one.size() == 10) );

            // to a multiset, near a place, and an empty one to nowhere
            Many::iterator at = many.insert(one.extract(counted(70)));

            D_TEST_REQUIRE( (&*at == where) && (many.size() == 11) );
            D_TEST_REQUIRE(one.extract(counted(70)).empty());
            D_TEST_REQUIRE(many.insert(Many::node_type()) == many.end());
            node = many.extract(at);
            swap(node, done.node);
            D_TEST_REQUIRE( (node.empty()) && (!done.node.empty()) );
            at = many.insert(many.end(), re_std::move(done.node));
            D_TEST_REQUIRE( (&*at == where) && (at == --many.end()) );

            // a handle that nobody takes destroys its element
            one.extract(one.begin());
            D_TEST_REQUIRE(counted::alive() == alive + 8 + 11);

            // 1 to 9 without 7, and 0 to 4 twice each, and 70
            one.merge(many);
            D_TEST_REQUIRE( (one.size() == 10) && (many.size() == 9) );
            D_TEST_REQUIRE( (&*one.rbegin() == where) &&
                            (many.count(0) == 1) );
            many.merge(re_std::move(one));
            D_TEST_REQUIRE( (one.empty()) && (many.size() == 19) );
            many.merge(many);
            D_TEST_REQUIRE( (many.count(4) == 3) && (many.count(8) == 1) );
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );

            // an order that throws leaves each element somewhere
            for (int patience = 0; patience < 20; ++patience)
            {
                counted::patience() = patience;

                try
                {
                    node = many.extract(many.begin());
                    many.insert(re_std::move(node));
                }
                catch (const refusal&)
                {
                    D_TEST_REQUIRE(!node.empty());
                }

                counted::patience() = -1;
                many.insert(re_std::move(node));
                D_TEST_REQUIRE(many.size() == 19);
            }
        }

        D_TEST_REQUIRE(counted::alive() == alive);

        {
            // its allocator goes with it
            typedef numbered<int, false>                     Allocator;
            typedef set<int, re_std::less<int>, Allocator>   Numbers;

            Numbers            one({ 1, 2, 3 }, Allocator(5));
            Numbers::node_type node(one.extract(2));

            D_TEST_REQUIRE(node.get_allocator().number == 5);
            one = Numbers(Allocator(6));
            D_TEST_REQUIRE(node.value() == 2);
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // is_deduced
        //   trait: whether a set can be deduced from these: not here.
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
            std::void_t<decltype(set(std::declval<Args>()...))>,
            Args...
        >
            : std::true_type
        {};
    #endif

    // person
    //   struct: something with sets of its own kind in it.
    struct person
    {
        std::string           name;
        set<person>           children;
        multiset<person>      friends;
        set<person>::iterator eldest;

        explicit person(
            const char* _name
        )
            : name(_name),
              children(),
              friends(),
              eldest()
        {}

        bool operator<(
            const person& _other
        ) const
        {
            return (name < _other.name);
        }
    };

    /*
    tests_set_ranges
      Lists in braces, and ranges, which may be ones that can be read once.
    */
    bool
    tests_set_ranges()
    {
        typedef set<int>      Set;
        typedef multiset<int> Many;

        const std::vector<int> sized  = { 3, 1, 3 };
        const std::list<int>   some   = { 5, 4 };
        Set                    one    = { 9, 8, 9 };
        Many                   many   = { 9, 8, 9 };
        person                 parent("p");

        one.insert_range(sized);
        many.insert_range(some);
        D_TEST_REQUIRE(one == (Set{ 1, 3, 8, 9 }));
        D_TEST_REQUIRE(many == (Many{ 4, 5, 8, 9, 9 }));
        one  = { 2, 1, 2 };
        many = { 2, 1, 2 };
        D_TEST_REQUIRE( (one.size() == 2) && (many.size() == 3) );
        one.insert({ 7, 6 });
        D_TEST_REQUIRE( (one.size() == 4) && (*one.rbegin() == 7) );
        D_TEST_REQUIRE(Set(re_std::from_range, sized) == (Set{ 1, 3 }));
        D_TEST_REQUIRE(Many(re_std::from_range, sized).size() == 3);

        parent.children.emplace("b");
        parent.children.emplace("a");
        parent.eldest = parent.children.find(person("b"));
        parent.friends.insert(*parent.eldest);
        D_TEST_REQUIRE(parent.children.begin()->name == "a");

        // what can only be moved
        set<std::unique_ptr<int> > owners;

        owners.insert(std::unique_ptr<int>(new int(4)));
        owners.emplace(new int(5));

        set<std::unique_ptr<int> > others(re_std::move(owners));

        D_TEST_REQUIRE( (owners.empty()) && (others.size() == 2) );

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        set      numbers{ 3, 1, 2 };
        set      copied(sized.begin(), sized.end());
        set      ranged(re_std::from_range, some);
        multiset rough({ 11, 12, 21 }, roughly());

        static_assert(std::is_same<decltype(numbers), Set>::value,
                      "from braces");
        static_assert(std::is_same<decltype(copied), Set>::value,
                      "from two iterators");
        static_assert(std::is_same<decltype(ranged), Set>::value,
                      "from a range");
        static_assert(std::is_same<decltype(rough),
                                   multiset<int, roughly> >::value,
                      "with an order");
        static_assert(is_deduced<void, int*, int*,
                                 re_std::allocator<int> >::value,
                      "with an allocator");
        static_assert(!is_deduced<void, int*, int*, roughly, counted>::value,
                      "and with nothing else");
        static_assert(!is_deduced<void, int, int>::value,
                      "nor of two numbers");
        D_TEST_REQUIRE( (rough.count(15) == 2) && (numbers != ranged) );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(std::bidirectional_iterator<set<int>::iterator>,
                  "both ways");
    static_assert(std::ranges::bidirectional_range<const multiset<int> >,
                  "a range of std's");
    static_assert(std::is_same<decltype(set<double>() <=> set<double>()),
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
    };

    // heavier
    //   struct: an order that is asked as the program compiles, and takes a
    // number for a pebble.
    struct heavier
    {
        typedef void is_transparent;

        constexpr bool operator()(
            const pebble& _left,
            const pebble& _right
        ) const
        {
            return (_left.weight > _right.weight);
        }

        constexpr bool operator()(
            const pebble& _left,
            int           _right
        ) const
        {
            return (_left.weight > _right);
        }

        constexpr bool operator()(
            int           _left,
            const pebble& _right
        ) const
        {
            return (_left > _right.weight);
        }
    };

    // in_a_constant
    //   function: what sets come to as the program compiles.
    template<template<typename> class Allocator>
    constexpr int in_a_constant()
    {
        typedef set<int, re_std::less<int>, Allocator<int> >        Numbers;
        typedef multiset<pebble, heavier, Allocator<pebble> >       Pebbles;

        Numbers numbers = { 3, 1, 2, 3 };
        Pebbles pebbles;
        Pebbles others;

        for (int i = 0; i < 40; ++i)
        {
            pebbles.emplace((i * 7) % 10);
        }

        numbers.insert(numbers.end(), 5);
        numbers.erase(2);
        numbers.insert(numbers.extract(numbers.begin()));
        pebbles.erase(pebbles.lower_bound(8), pebbles.upper_bound(3));
        others.insert(pebbles.extract(pebbles.begin()));
        others.merge(pebbles);
        others.erase(others.find(9));
        others = Pebbles(others);
        swap(pebbles, others);

        // 1 3 5, three of 9 and four each of 2, 1 and 0
        int sum = 0;

        for (int number : numbers)
        {
            sum = (sum * 10) + number;
        }

        return (sum * 100) + (static_cast<int>(pebbles.size()) * 4) +
               (pebbles.count(9) == 3 ? 1 : 0) +
               (others.empty() ? 2 : 0);
    }

    static_assert(in_a_constant<re_std::allocator>() == 13563,
                  "sets in a constant expression");
    #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
        static_assert(in_a_constant<layered>() == 13563,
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
        D_TEST_CASE(tests_set_model, "beside std's, at random"),
        D_TEST_CASE(tests_set_places, "places that do not change"),
        D_TEST_CASE(tests_set_objects, "objects, counted"),
        D_TEST_CASE(tests_set_refusals, "objects that throw"),
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_set_handles, "elements that change their set"),
    #endif
        D_TEST_CASE(tests_set_allocators, "allocators with a number")
    };
    static const struct dj_test_case_spec OTHERS[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_set_ranges, "braces, ranges and deduction"),
    #endif
        D_TEST_CASE(tests_set_finds, "what an order takes for a key"),
        D_TEST_CASE(tests_set_companions, "erase_if, swap, the order of two")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a set does with its elements",
          ELEMENTS,
          sizeof(ELEMENTS) / sizeof(ELEMENTS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL },
        { "others",
          "ranges, finding, companions",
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
        "set",
        "keys in order, once each or as often as one likes",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <set>",
                              modules,
                              1);
}
