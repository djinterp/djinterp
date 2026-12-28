/*******************************************************************************
* djinterp [re_std]                                                map_tests.cpp
*
*   re_std's <map>: long runs of random operations beside std's map and
* multimap, with an order to which many that differ are the same; what a key
* finds, and that nothing is made for a key that is there already; what becomes
* of the elements, which are counted, when one of them or the order throws;
* allocators that stay and that follow; node handles; and what a later language
* adds.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/map/map_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <map>        // std::map, std::multimap, the models
#include <stdexcept>  // std::out_of_range
#include <string>     // std::string
#include <utility>    // std::pair
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...
// re_std
#include "../../../../inc/re_std/cpp/map/map"  // the module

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
    using re_std::map;
    using re_std::multimap;
    using re_std::pair;

    // roughly
    //   struct: an order to which many are the same: numbers by their tens, and
    // strings by their first letter.
    struct roughly
    {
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
    };

    // lettered
    //   struct: the order of strings, no two of which are the same to it, but a
    // letter is the same as all that begin with it.
    struct lettered
    {
        typedef void is_transparent;

        bool operator()(
            const std::string& _left,
            const std::string& _right
        ) const
        {
            return (_left < _right);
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
            if ( (ours == _ours.end())              ||
                 (!(ours->first == theirs->first))  ||
                 (!(ours->second == theirs->second)) )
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
            --ours;
            --theirs;

            if (!(ours->second == theirs->second))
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
        typename Container::const_iterator       at    = _elements.begin();
        const typename Container::const_iterator place = _place;
        int                                      count = 0;

        while (at != place)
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
        typedef typename Ours::key_type     Key;
        typedef typename Ours::value_type   Element;
        typedef typename Theirs::value_type Model;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;

        for (int step = 0; step < _steps; ++step)
        {
            const std::size_t    size  = theirs.size();
            const int            at    = roll.below(size + 1);
            const int            end   = at + roll.below(size + 1 - at);
            const int            count = roll.below(step % 50 == 0 ? 300 : 9);
            const Key            key   = make_element<Key>(roll.below(1000));
            const Element        element(key, step);
            const Model          model(key, step);
            std::vector<Element> more;
            std::vector<Model>   models;

            for (int i = 0; i < count; ++i)
            {
                const Key other = make_element<Key>(roll.below(1000));

                more.push_back(Element(other, i));
                models.push_back(Model(other, i));
            }

            switch (roll.below(12))
            {
            case 0:
            case 1:
            case 2:
                D_TEST_REQUIRE(number(ours, ours.insert(element)) ==
                               number(theirs, theirs.insert(model)));
                break;
            case 3:
            case 4:
                // anywhere, and where it belongs
                D_TEST_REQUIRE(
                    number(ours, ours.insert(there(ours, at), element)) ==
                    number(theirs, theirs.insert(there(theirs, at), model)));
                D_TEST_REQUIRE(
                    number(ours,
                           ours.insert(ours.lower_bound(key), element)) ==
                    number(theirs,
                           theirs.insert(theirs.lower_bound(key), model)));
                break;
            case 5:
                ours.insert(more.begin(), more.end());
                theirs.insert(models.begin(), models.end());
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
                    const Theirs their_other(models.begin(), models.end());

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
                else if (size != 0)
                {
                    there(ours, at / 2)->second   = -step;
                    there(theirs, at / 2)->second = -step;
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
    tests_map_model
      Integers and strings for keys, through random operations.
    */
    bool
    tests_map_model()
    {
        typedef std::string Text;

        D_TEST_REQUIRE( (follows_std<map<int, int>,
                                     std::map<int, int> >(1, 3000)) );
        D_TEST_REQUIRE( (follows_std<multimap<int, int>,
                                     std::multimap<int, int> >(2, 3000)) );
        D_TEST_REQUIRE( (follows_std<map<int, long, roughly>,
                                     std::map<int, long, roughly> >(3,
                                                                    3000)) );
        D_TEST_REQUIRE( (follows_std<multimap<int, long, roughly>,
                                     std::multimap<int, long, roughly> >(
                                         4, 3000)) );
        D_TEST_REQUIRE( (follows_std<map<Text, int>,
                                     std::map<Text, int> >(5, 3000)) );
        D_TEST_REQUIRE( (follows_std<multimap<Text, int, roughly>,
                                     std::multimap<Text, int, roughly> >(
                                         6, 3000)) );

        return true;
    }

    /*
    tests_map_finds
      What a key finds, one that is not there, and what an order takes for a
    key.
    */
    bool
    tests_map_finds()
    {
        typedef map<std::string, int, lettered> Zoo;

        Zoo zoo;

        zoo["ant"] = 6;
        zoo["asp"] = 0;
        zoo["bee"] = 6;
        ++zoo["cat"];
        D_TEST_REQUIRE( (zoo.size() == 4) && (zoo["cat"] == 1) );
        D_TEST_REQUIRE( (zoo["dog"] == 0) && (zoo.size() == 5) );
        zoo.at("dog") = 4;

        const Zoo& view = zoo;

        D_TEST_REQUIRE( (view.at("dog") == 4) && (view.at("bee") == 6) );

        for (int i = 0; i < 2; ++i)
        {
            bool is_missed = false;

            try
            {
                (void)((i == 0) ? zoo.at("owl") : view.at(""));
            }
            catch (const std::out_of_range&)
            {
                is_missed = true;
            }

            D_TEST_REQUIRE(is_missed);
        }

        D_TEST_REQUIRE( (zoo.find('a')->first == "ant") &&
                        (zoo.count('a') == 2) );
        D_TEST_REQUIRE( (view.contains('c')) && (!view.contains('e')) );
        D_TEST_REQUIRE( (view.find('e') == view.end()) &&
                        (view.find('b')->second == 6) );
        D_TEST_REQUIRE( (zoo.lower_bound('b')->first == "bee") &&
                        (view.upper_bound('a')->first == "bee") );
        D_TEST_REQUIRE(zoo.equal_range('a').first == zoo.begin());
        D_TEST_REQUIRE(view.equal_range('a').second->first == "bee");

        // the order of the elements is that of the keys
        D_TEST_REQUIRE(view.value_comp()(*view.find('a'), *view.find('b')));
        D_TEST_REQUIRE(!view.value_comp()(*view.find('b'), *view.find('b')));
        D_TEST_REQUIRE( (view.key_comp()("ant", 'b')) &&
                        (!view.key_comp()("asp", "ant")) );
        D_TEST_REQUIRE(view.max_size() > 1000);

        // what is found is written to, and what reads is made of what writes
        Zoo::iterator       bee  = zoo.find("bee");
        Zoo::const_iterator same = bee;

        bee->second = 5;
        D_TEST_REQUIRE( (same->second == 5) && (same == bee) );
        D_TEST_REQUIRE( (zoo.erase(same)->first == "cat") &&
                        (zoo.erase(zoo.find("cat"))->first == "dog") );

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // or what is found as an optional that refers to it
        *zoo.lookup("ant") = 3;
        D_TEST_REQUIRE(view.at("ant") == 3);
        D_TEST_REQUIRE(view.lookup("ant").value_or(9) == 3);
        D_TEST_REQUIRE(view.lookup("owl").value_or(9) == 9);
        D_TEST_REQUIRE(&*view.lookup('d') == &view.at("dog"));
        D_TEST_REQUIRE(!zoo.lookup('e').has_value());
    #endif

    #if RE_STD_LANG_IS_CPP23_OR_HIGHER
        D_TEST_REQUIRE(zoo.extract('d').mapped() == 4);
        D_TEST_REQUIRE( (zoo.erase('a') == 2) && (zoo.empty()) );
    #endif

        return true;
    }

    /*
    tests_map_objects
      Every object that is made is destroyed, and none is copied or moved but
    for one that is new.
    */
    bool
    tests_map_objects()
    {
        const std::ptrdiff_t alive = counted::alive();

        {
            map<counted, counted>      one;
            multimap<counted, counted> many;

            for (int i = 0; i < 200; ++i)
            {
                const int                             key = (i * 37) % 100;
                const pair<const counted, counted> element(key, i);

                one.insert(element);
                many.insert(element);
            }

            D_TEST_REQUIRE(counted::alive() == alive + 600);
            D_TEST_REQUIRE( (one.begin()->second.value == 0) &&
                            (one.rbegin()->second.value == 27) );
            counted::copies() = 0;
            counted::moves()  = 0;

            const counted* const where = &one.find(counted(50))->second;

            for (int i = 0; i < 100; i += 4)
            {
                const counted key(i);

                D_TEST_REQUIRE(one.erase(key) == 1);
                D_TEST_REQUIRE(many.erase(key) == 2);
            }

            map<counted, counted> two;

            two.swap(one);
            D_TEST_REQUIRE(&two.find(counted(50))->second == where);
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );
            D_TEST_REQUIRE(counted::alive() == alive + 450);

            // a key that is there makes nothing, and one that is not makes two
            two[counted(50)] = counted(7);
            D_TEST_REQUIRE( (where->value == 7) && (two.size() == 75) );
            one = two;
            one.insert(many.begin(), many.end());
            D_TEST_REQUIRE( (one == two) && (one.size() == 75) );
            one.clear();
            D_TEST_REQUIRE( (one.empty()) && (one.begin() == one.end()) );
        }

        D_TEST_REQUIRE(counted::alive() == alive);

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        {
            map<counted, counted> one;

            one.try_emplace(counted(3), 4, 5);
            one[counted(5)].value = 50;
            counted::copies() = 0;
            counted::moves()  = 0;

            // what is there already is neither made nor touched, and neither
            // is what was to come
            counted key(3);
            counted other(9);

            D_TEST_REQUIRE(!one.try_emplace(re_std::move(key),
                                            re_std::move(other)).second);
            D_TEST_REQUIRE(one.try_emplace(one.end(),
                                           re_std::move(key),
                                           re_std::move(other)) ==
                           one.begin());
            D_TEST_REQUIRE(!one.emplace(re_std::move(key),
                                        re_std::move(other)).second);
            D_TEST_REQUIRE(one[re_std::move(key)].value == 20);
            D_TEST_REQUIRE( (key.value == 3) && (other.value == 9) );
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );

            // but it is assigned to
            D_TEST_REQUIRE(!one.insert_or_assign(re_std::move(key),
                                                 re_std::move(other)).second);
            D_TEST_REQUIRE( (key.value == 3) && (other.value == -1) );
            D_TEST_REQUIRE( (one.begin()->second.value == 9) &&
                            (counted::moves() == 1) );

            const map<counted, counted>::iterator at =
                one.insert_or_assign(one.begin(),
                                     counted(1),
                                     counted(2));

            D_TEST_REQUIRE( (at == one.begin()) && (one.size() == 3) );
            D_TEST_REQUIRE(counted::copies() == 0);

            const counted* const  where = &one.begin()->second;
            map<counted, counted> two(re_std::move(one));

            D_TEST_REQUIRE( (&two.begin()->second == where) &&
                            (one.empty()) );
            one = re_std::move(two);
            D_TEST_REQUIRE( (&one.begin()->second == where) &&
                            (two.empty()) );
        }

        {
            // what can be neither copied nor moved, and is made in its place
            struct rock
            {
                int weight;

                explicit rock(
                    int _left,
                    int _right = 1
                )
                    : weight(_left * _right)
                {}

                rock(const rock&)            = delete;
                rock& operator=(const rock&) = delete;
            };

            map<int, rock>      rocks;
            multimap<int, rock> others;

            rocks.try_emplace(1, 3);
            rocks.try_emplace(2, 3, 4);
            rocks.emplace(re_std::piecewise_construct,
                          re_std::forward_as_tuple(4),
                          re_std::forward_as_tuple(5, 6));
            others.emplace(re_std::piecewise_construct,
                           re_std::forward_as_tuple(4),
                           re_std::forward_as_tuple(7));
            others.merge(rocks);
            D_TEST_REQUIRE( (rocks.empty()) && (others.size() == 4) );
            D_TEST_REQUIRE( (others.begin()->second.weight == 3) &&
                            (others.rbegin()->second.weight == 30) );
        }
    #endif

        D_TEST_REQUIRE(counted::alive() == alive);

        return true;
    }

    /*
    tests_map_refusals
      A copy or a comparison that throws, wherever it does. The map is as it
    was, but for what a range has put in before.
    */
    bool
    tests_map_refusals()
    {
        typedef map<counted, counted>        Map;
        typedef multimap<counted, counted>   Many;
        typedef pair<const counted, counted> Element;

        const std::ptrdiff_t alive = counted::alive();

        for (int kind = 0; kind < 6; ++kind)
        {
            for (int patience = 0; patience < 60; ++patience)
            {
                Map           one;
                Many          two;
                const Element more(counted(77), counted(5));
                const counted key(33);
                bool          has_thrown = false;

                for (int i = 0; i < 20; ++i)
                {
                    one.insert(Element((i * 7) % 20, i));
                    two.insert(Element((i * 7) % 10, i));
                }

                const Map  was(one);
                const Many were(two);

                counted::patience() = patience;

                try
                {
                    switch (kind)
                    {
                    case 0:
                        one.insert(more);
                        break;
                    case 1:
                        two.insert(two.begin(), more);
                        break;
                    case 2:
                        one[key];
                        break;
                    case 3:
                        two = Many(one.begin(), one.end());
                        break;
                    case 4:
                        two.erase(key);
                        break;
                    default:
                        one.insert(two.begin(), two.end());
                        break;
                    }
                }
                catch (const refusal&)
                {
                    has_thrown = true;
                }

                counted::patience() = -1;

                // of the range all keys were there
                if ( (has_thrown) ||
                     (kind == 5) )
                {
                    D_TEST_REQUIRE( (one == was) && (two == were) );
                }

                D_TEST_REQUIRE(counted::alive() ==
                               static_cast<std::ptrdiff_t>(
                                   alive + 3 + 80 +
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
        typedef std::string                                 Text;
        typedef numbered<pair<const Text, Text>, Follows>   Allocator;
        typedef map<Text, Text, re_std::less<Text>, Allocator> Map;

        {
            Map one((re_std::less<Text>()), Allocator(1));
            Map two((Allocator(2)));

            one["a"] = "b";
            two["c"] = "d";
            two["e"] = Text(30, 'f');
            one = two;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 2 : 1));

            Map three(re_std::move(two), Allocator(3));

            D_TEST_REQUIRE(three.get_allocator().number == 3);
            D_TEST_REQUIRE( (three.size() == 2) && (two.empty()) );
            one = re_std::move(three);
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 3 : 1));
        #endif
            one["g"] = "h";
            D_TEST_REQUIRE( (one.size() == 3) && (one["e"].size() == 30) );

            Map four(one, one.get_allocator());

            four.erase("c");
            swap(one, four);
            D_TEST_REQUIRE( (one.size() == 2) && (four.count("c") == 1) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    /*
    tests_map_allocators
      Rooms go back to where they are from, and a map that is refused one is as
    it was.
    */
    bool
    tests_map_allocators()
    {
        typedef numbered<pair<const int, int>, false>       Allocator;
        typedef map<int, int, re_std::less<int>, Allocator> Numbers;

        D_TEST_REQUIRE(returns_its_rooms<false>());
        D_TEST_REQUIRE(returns_its_rooms<true>());

        {
            Numbers one;

            one[3] = 4;

            const Numbers was(one);
            bool          is_refused = false;

            ledger::left() = 0;

            try
            {
                // the first is there, and needs no room
                one[3] = 4;
                one[4] = 5;
            }
            catch (const refusal&)
            {
                is_refused = true;
            }

            ledger::left() = -1;
            D_TEST_REQUIRE( (is_refused) && (one == was) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        // the order and re_std's allocator take no room
        D_TEST_REQUIRE( (sizeof(map<int, int>) == 5 * sizeof(void*)) );

        return true;
    }

    // is_odd
    //   struct: a test for erase_if.
    struct is_odd
    {
        template<typename Element>
        bool operator()(
            const Element& _element
        ) const
        {
            return ((_element.second % 2) != 0);
        }
    };

    /*
    tests_map_companions
      erase_if, swap, and the order of two.
    */
    bool
    tests_map_companions()
    {
        typedef pair<const int, int> Element;

        const Element elements[] = { Element(1, 2), Element(2, 3),
                                     Element(3, 4), Element(2, 5) };

        map<int, int>      one(elements, elements + 4);
        map<int, int>      two;
        multimap<int, int> many(elements, elements + 4);
        multimap<int, int> few;

        D_TEST_REQUIRE(re_std::erase_if(one, is_odd()) == 1);
        D_TEST_REQUIRE( (one.size() == 2) && (one[3] == 4) );
        D_TEST_REQUIRE(re_std::erase_if(many, is_odd()) == 2);
        D_TEST_REQUIRE( (many.size() == 2) && (many.count(2) == 0) );
        swap(one, two);
        swap(many, few);
        D_TEST_REQUIRE( (one.empty()) && (two.count(1) == 1) );
        D_TEST_REQUIRE( (many.empty()) && (few.count(3) == 1) );
        D_TEST_REQUIRE( (one < two) && (!(two <= one)) );
        D_TEST_REQUIRE( (two > one) && (two >= two) );
        D_TEST_REQUIRE( (one != two) && (!(one == two)) );
        D_TEST_REQUIRE( (many < few) && (few >= many) && (many != few) );

        // what a key finds counts too
        one    = two;
        one[3] = 5;
        D_TEST_REQUIRE( (one != two) && (one > two) );

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        // they come with the umbrella; where std's is found too, one is taken
        using std::begin;

        D_TEST_REQUIRE( (begin(two) == two.begin())        &&
                        (re_std::cend(two) == two.cend())  &&
                        (re_std::size(few) == 2) );
    #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    static_assert(std::is_same<map<int, char>::node_type,
                               multimap<int, char, roughly>::node_type>::value,
                  "an element goes from one to the other");
    static_assert(!std::is_convertible<map<int, int>::const_iterator,
                                       map<int, int>::iterator>::value,
                  "nothing writes through what reads");
    static_assert(!std::is_assignable<
                      map<int, int>::reference,
                      map<int, int>::value_type>::value,
                  "nobody writes to a key");
    static_assert(std::is_nothrow_move_constructible<
                      map<std::string, int> >::value,
                  "a map moves in a vector");
    static_assert(std::is_nothrow_move_assignable<
                      multimap<std::string, int> >::value,
                  "and is moved to");
    static_assert(!re_std::uses_allocator<
                      map<int, int>::node_type,
                      map<int, int>::allocator_type>::value,
                  "a handle has an allocator, and is given none");

    /*
    tests_map_handles
      An element that leaves one map and comes to another, by a handle or with
    all others, and is neither copied nor moved.
    */
    bool
    tests_map_handles()
    {
        typedef map<counted, counted>      Map;
        typedef multimap<counted, counted> Many;

        const std::ptrdiff_t alive = counted::alive();

        {
            Map  one;
            Many many;

            for (int i = 0; i < 10; ++i)
            {
                one.try_emplace(counted(i), i);
                many.emplace(i / 2, i);
            }

            const counted* const where = &one.find(counted(7))->second;

            counted::copies() = 0;
            counted::moves()  = 0;

            // its key can be changed as long as it is in no map
            Map::node_type node = one.extract(one.find(counted(7)));

            D_TEST_REQUIRE( (node.key().value == 7) &&
                            (&node.mapped() == where) );
            node.key().value    = 4;
            node.mapped().value = 70;

            Map::insert_return_type done = one.insert(re_std::move(node));

            D_TEST_REQUIRE( (!done.inserted) && (node.empty()) );
            D_TEST_REQUIRE( (done.position->second.value == 4) &&
                            (&done.node.mapped() == where) );
            done.node.key().value = 17;
            done = one.insert(re_std::move(done.node));
            D_TEST_REQUIRE( (done.inserted) && (done.node.empty()) );
            D_TEST_REQUIRE( (&one.rbegin()->second == where) &&
                            (one.size() == 10) );

            // to a multimap, near a place, and an empty one to nowhere
            Many::iterator at = many.insert(many.end(),
                                            one.extract(counted(17)));

            D_TEST_REQUIRE( (&at->second == where) && (many.size() == 11) );
            D_TEST_REQUIRE(one.extract(counted(17)).empty());
            D_TEST_REQUIRE(many.insert(Many::node_type()) == many.end());

            // 0 to 9 without 7, and 0 to 4 twice each, and 17
            one.merge(many);
            D_TEST_REQUIRE( (one.size() == 10) && (many.size() == 10) );
            many.merge(re_std::move(one));
            D_TEST_REQUIRE( (one.empty()) && (many.size() == 20) );
            D_TEST_REQUIRE( (many.count(counted(4)) == 3) &&
                            (&many.rbegin()->second == where) );
            D_TEST_REQUIRE( (counted::copies() == 0) &&
                            (counted::moves() == 0) );
        }

        D_TEST_REQUIRE(counted::alive() == alive);

        return true;
    }

    // person
    //   struct: something with maps of its own kind in it.
    struct person
    {
        map<std::string, person>           children;
        multimap<int, person>              friends;
        map<std::string, person>::iterator eldest;
    };

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // is_deduced
        //   trait: whether a map can be deduced from these: not here.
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
            std::void_t<decltype(map(std::declval<Args>()...))>,
            Args...
        >
            : std::true_type
        {};
    #endif

    #if RE_STD_LANG_IS_CPP26_OR_HIGHER
        // label
        //   class: a key that is made of a number, and counts how often.
        class label
        {
        public:
            int number;

            explicit label(
                int _number
            )
                : number(_number)
            {
                ++made();
            }

            static int& made()
            {
                static int count = 0;

                return count;
            }
        };

        // by_label
        //   struct: the order of labels, which takes a number for one.
        struct by_label
        {
            typedef void is_transparent;

            static int of(
                const label& _label
            )
            {
                return _label.number;
            }

            static int of(
                int _number
            )
            {
                return _number;
            }

            template<typename Left,
                     typename Right>
            bool operator()(
                const Left&  _left,
                const Right& _right
            ) const
            {
                return (of(_left) < of(_right));
            }
        };
    #endif

    /*
    tests_map_ranges
      Lists in braces, and ranges, which may be ones that can be read once.
    */
    bool
    tests_map_ranges()
    {
        typedef map<int, char>      Map;
        typedef multimap<int, char> Many;
        typedef pair<int, char>     Pair;

        const std::vector<Pair> sized = { { 3, 'c' }, { 1, 'a' }, { 3, 'd' } };
        const std::list<Pair>   some  = { { 5, 'e' }, { 4, 'f' } };
        Map                     one   = { { 9, 'i' }, { 8, 'h' }, { 9, 'j' } };
        Many                    many  = { { 9, 'i' }, { 8, 'h' }, { 9, 'j' } };
        person                  parent;

        one.insert_range(sized);
        many.insert_range(some);
        D_TEST_REQUIRE(one == (Map{ { 1, 'a' }, { 3, 'c' },
                                    { 8, 'h' }, { 9, 'i' } }));
        D_TEST_REQUIRE( (many.size() == 5) && (many.count(9) == 2) );
        one  = { { 2, 'b' }, { 1, 'a' } };
        many = { { 2, 'b' }, { 2, 'c' } };
        D_TEST_REQUIRE( (one.size() == 2) && (many.size() == 2) );
        one.insert({ { 7, 'g' }, { 6, 'f' } });
        one.insert({ 5, 'e' });
        one.insert(Pair(4, 'd'));
        D_TEST_REQUIRE( (one.size() == 6) && (one.rbegin()->first == 7) );
        D_TEST_REQUIRE(Map(re_std::from_range, sized).size() == 2);
        D_TEST_REQUIRE(Many(re_std::from_range, sized).size() == 3);

        parent.children["a"].friends.emplace(3, person());
        parent.eldest = parent.children.find("a");
        D_TEST_REQUIRE(parent.eldest->second.friends.size() == 1);

        // what can only be moved, for a key and for what it finds
        map<std::unique_ptr<int>, std::unique_ptr<int> > owners;

        owners.emplace(new int(4), new int(5));
        owners[std::unique_ptr<int>()].reset(new int(6));
        D_TEST_REQUIRE( (owners.size() == 2) &&
                        (*owners[nullptr] == 6) );

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        map      letters{ pair(3, "c"), pair(1, "a") };
        map      copied(sized.begin(), sized.end());
        map      ranged(re_std::from_range, some);
        multimap rough({ Pair(11, 'a'), Pair(12, 'b') }, roughly());

        static_assert(std::is_same<decltype(letters),
                                   map<int, const char*> >::value,
                      "from braces");
        static_assert(std::is_same<decltype(copied), Map>::value,
                      "from two iterators");
        static_assert(std::is_same<decltype(ranged), Map>::value,
                      "from a range");
        static_assert(std::is_same<decltype(rough),
                                   multimap<int, char, roughly> >::value,
                      "with an order");
        static_assert(is_deduced<void, Pair*, Pair*, roughly>::value,
                      "with an order alone");
        static_assert(!is_deduced<void, Pair*, Pair*, roughly,
                                  counted>::value,
                      "and with nothing else");
        static_assert(!is_deduced<void, int*, int*>::value,
                      "nor of what are no pairs");

        // a tuple of two is as a pair is, one of references too
        const re_std::tuple<int, char>  tuples[] = { { 6, 'f' }, { 5, 'e' } };
        int                             number   = 4;
        map                             tupled(tuples, tuples + 2);

        static_assert(std::is_same<decltype(tupled), Map>::value,
                      "from tuples of two");
        tupled.insert(re_std::tuple<int&, char>(number, 'd'));
        D_TEST_REQUIRE( (tupled.size() == 3) && (tupled[4] == 'd') );
        D_TEST_REQUIRE( (rough.count(15) == 2) && (copied != ranged) );

        // an element is taken apart
        for (auto& [key, letter] : one)
        {
            letter = static_cast<char>('A' + key);
        }

        if (const auto [at, is_new] = one.try_emplace(7, 'z'); !is_new)
        {
            D_TEST_REQUIRE(at->second == 'H');
        }
    #endif

    #if RE_STD_LANG_IS_CPP26_OR_HIGHER
        // a key is made of what the order takes only where it is not there
        map<label, int, by_label> labels;
        const auto&               view = labels;

        labels[4] = 1;
        ++labels[4];
        D_TEST_REQUIRE( (view.at(4) == 2) && (label::made() == 1) );
        D_TEST_REQUIRE(!labels.try_emplace(4, 1).second);
        D_TEST_REQUIRE(!labels.insert_or_assign(4, 5).second);
        D_TEST_REQUIRE( (labels.at(4) == 5) && (label::made() == 1) );
        labels.try_emplace(labels.end(), 7, 6);
        labels.insert_or_assign(labels.begin(), 3, 6);
        D_TEST_REQUIRE( (labels.size() == 3) && (label::made() == 3) );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(std::bidirectional_iterator<map<int, int>::iterator>,
                  "both ways");
    static_assert(std::ranges::bidirectional_range<const multimap<int, int> >,
                  "a range of std's");
    static_assert(std::is_same<decltype(map<int, double>() <=>
                                        map<int, double>()),
                               std::partial_ordering>::value,
                  "some numbers have no order");
    // plain
    //   struct: something that has no order at all.
    struct plain
    {};

    static_assert(!std::three_way_comparable<map<int, plain> >,
                  "and other things have none, and nor has a map of them");

    // in_a_constant
    //   function: what maps come to as the program compiles.
    template<template<typename> class Allocator>
    constexpr int in_a_constant()
    {
        typedef map<int, int, re_std::less<int>,
                    Allocator<pair<const int, int> > >       Numbers;
        typedef multimap<int, Numbers, re_std::less<int>,
                         Allocator<pair<const int, Numbers> > > Nested;

        Numbers numbers = { { 3, 1 }, { 1, 2 }, { 3, 4 } };
        Nested  nested;

        for (int i = 0; i < 20; ++i)
        {
            numbers[(i * 7) % 10] += i;
        }

        numbers.erase(5);
        numbers.insert_or_assign(6, 100);
        numbers.try_emplace(6, 200);
        numbers.insert(numbers.extract(numbers.begin()));
        nested.emplace(1, numbers);
        nested.emplace(1, Numbers());
        nested.emplace(0, re_std::move(numbers));

        // 0 to 9 without 5, which find 10 18 22 29 14 100 12 18 24
        int sum = 0;

        for (const auto& element : nested.begin()->second)
        {
            sum = (sum * 2) + element.second;
        }

        return (sum * 10) + static_cast<int>(nested.count(1)) +
               (numbers.empty() ? 5 : 0) +
               ((nested.begin()->second.at(6) == 100) ? 1 : 0);
    }

    static_assert(in_a_constant<re_std::allocator>() == 83328,
                  "maps in a constant expression");
    #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
        static_assert(in_a_constant<layered>() == 83328,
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
        D_TEST_CASE(tests_map_model, "beside std's, at random"),
        D_TEST_CASE(tests_map_objects, "objects, counted"),
        D_TEST_CASE(tests_map_refusals, "objects that throw"),
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_map_handles, "elements that change their map"),
    #endif
        D_TEST_CASE(tests_map_allocators, "allocators with a number")
    };
    static const struct dj_test_case_spec OTHERS[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_map_ranges, "braces, ranges and deduction"),
    #endif
        D_TEST_CASE(tests_map_finds, "what a key finds"),
        D_TEST_CASE(tests_map_companions, "erase_if, swap, the order of two")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a map does with its elements",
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
        "map",
        "what is found by a key, once each or as often as one likes",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <map>",
                              modules,
                              1);
}
