/*******************************************************************************
* djinterp [re_std]                                              queue_tests.cpp
*
*   re_std's <queue>: long runs of random operations beside std's own queue and
* priority queue, on re_std's containers and on std's; the ways to make them;
* what becomes of their elements, which are counted; orders of all kinds, how
* often one is copied and how often it is asked; allocators; and what a later
* language adds, the formatters among it.
*   <deque> and <vector> are not included here: what the two need of them, the
* comparisons and the swaps among it, has to come with <queue>.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/queue/queue_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>     // std::size_t, std::ptrdiff_t
#include <deque>       // std::deque
#include <functional>  // std::greater, std::less
#include <list>        // std::list
#include <queue>       // std::queue and std::priority_queue, the models
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../containers/container_objects.hpp"  // counted, numbered, dice ...

#include "../../../../inc/re_std/config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_constructible, std::is_same
    #include <utility>      // std::declval
    // re_std
    #include "../../../../inc/re_std/cpp/format/format"  // before the module
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // std::strong_ordering
#endif

// re_std
#include "../../../../inc/re_std/cpp/list/list"    // list
#include "../../../../inc/re_std/cpp/queue/queue"  // the module


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::priority_queue;
    using re_std::queue;

    // opened
    //   class: an adaptor whose container can be seen: std has the name c for
    // it, for classes like this one.
    template<typename Adaptor>
    class opened
        : public Adaptor
    {
    public:
        const typename Adaptor::container_type& inside() const
        {
            return this->c;
        }
    };

    // front_of
    //   function: what goes next: the front of a queue, or the top.
    template<typename Type,
             typename Container>
    const Type& front_of(
        const queue<Type, Container>& _queue
    )
    {
        return _queue.front();
    }

    template<typename Type,
             typename Container>
    const Type& front_of(
        const std::queue<Type, Container>& _queue
    )
    {
        return _queue.front();
    }

    template<typename Type,
             typename Container,
             typename Compare>
    const Type& front_of(
        const priority_queue<Type, Container, Compare>& _queue
    )
    {
        return _queue.top();
    }

    template<typename Type,
             typename Container,
             typename Compare>
    const Type& front_of(
        const std::priority_queue<Type, Container, Compare>& _queue
    )
    {
        return _queue.top();
    }

    // same
    //   function: whether two of them give the same, one after another.
    template<typename Ours,
             typename Theirs>
    bool same(
        Ours   _ours,
        Theirs _theirs
    )
    {
        while (!_theirs.empty())
        {
            if ( (_ours.empty())                                 ||
                 (static_cast<std::size_t>(_ours.size()) !=
                      static_cast<std::size_t>(_theirs.size()))  ||
                 (!(front_of(_ours) == front_of(_theirs))) )
            {
                return false;
            }

            _ours.pop();
            _theirs.pop();
        }

        return ( (_ours.empty()) && (_ours.size() == 0) );
    }

    // follows_std
    //   function: whether a queue on a Container goes on being what std's is,
    // through random operations.
    template<typename Container>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef typename Container::value_type Type;
        typedef queue<Type, Container>         Ours;
        typedef std::queue<Type>               Theirs;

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
                    ours.push(ours.front());
                    theirs.push(Type(theirs.front()));
                    ours.front()   = value;
                    theirs.front() = value;
                    ours.back()    = ours.front();
                    theirs.back()  = value;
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

            const Ours& read = ours;

            if ( (!same(ours, theirs))                         ||
                 ( (!theirs.empty()) &&
                   (!(read.back() == theirs.back())) )         ||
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

    // orders_as_std
    //   function: whether a priority queue on a Container and with a Compare
    // goes on giving what std's gives, through random operations.
    template<typename Container,
             typename Compare>
    bool orders_as_std(
        unsigned long  _seed,
        int            _steps,
        const Compare& _order
    )
    {
        typedef typename Container::value_type                        Type;
        typedef priority_queue<Type, Container, Compare>              Ours;
        typedef std::priority_queue<Type, std::vector<Type>, Compare> Theirs;

        dice   roll(_seed);
        Ours   ours(_order);
        Theirs theirs(_order);
        Ours   other(_order);
        Theirs their_other(_order);

        for (int step = 0; step < _steps; ++step)
        {
            const Type value = make_element<Type>(roll.below(100));

            switch (roll.below(8))
            {
            case 0:
            case 1:
            case 2:
            case 3:
                ours.push(value);
                theirs.push(value);
                break;
            case 4:
                if (!theirs.empty())
                {
                    ours.pop();
                    theirs.pop();
                }
                break;
            case 5:
                if (!theirs.empty())
                {
                    // one of its own
                    ours.push(ours.top());
                    theirs.push(Type(theirs.top()));
                }
                break;
            case 6:
                other       = ours;
                their_other = theirs;
                break;
            default:
                swap(ours, other);
                std::swap(theirs, their_other);
                break;
            }

            if (!same(ours, theirs))
            {
                return false;
            }
        }

        return true;
    }

    // is_later
    //   function: an order that is a function.
    bool is_later(
        int _left,
        int _right
    )
    {
        return (_right < _left);
    }

    // watched
    //   class: an order that says how often it was copied and asked.
    class watched
    {
    public:
        watched()
        {}

        watched(
            const watched&
        )
        {
            ++copies();
        }

        watched&
        operator=(
            const watched&
        )
        {
            ++copies();

            return *this;
        }

        bool
        operator()(
            int _left,
            int _right
        ) const
        {
            ++questions();

            return (_left < _right);
        }

        // copies, questions
        //   function: how many there were.
        static
        long&
        copies()
        {
            static long count = 0;

            return count;
        }

        static
        long&
        questions()
        {
            static long count = 0;

            return count;
        }
    };

    /*
    tests_queue_model
      Random operations on a queue, on re_std's containers and on std's.
    */
    bool
    tests_queue_model()
    {
        D_TEST_REQUIRE(follows_std<re_std::deque<int> >(1, 1000));
        D_TEST_REQUIRE(follows_std<re_std::list<int> >(2, 1000));
        D_TEST_REQUIRE(follows_std<re_std::deque<std::string> >(3, 1000));
        D_TEST_REQUIRE(follows_std<std::deque<int> >(4, 1000));
        D_TEST_REQUIRE(follows_std<std::list<std::string> >(5, 1000));

        return true;
    }

    /*
    tests_queue_makings
      A queue of nothing, a container, two iterators and a queue; and that it
    goes round with the room it has.
    */
    bool
    tests_queue_makings()
    {
        typedef re_std::deque<int, numbered<int, false> > Rooms;

        const int                            numbers[] = { 1, 2, 3 };
        const re_std::list<int>              three(numbers, numbers + 3);
        const queue<int>                     none;
        const queue<int>                     some(numbers, numbers + 3);
        const queue<int, re_std::list<int> > made(three);
        opened<queue<int> >                  seen;

        D_TEST_REQUIRE( (none.empty()) && (none.size() == 0) );
        D_TEST_REQUIRE( (some.front() == 1) && (some.back() == 3) );
        D_TEST_REQUIRE( (made.front() == 1) && (made.size() == 3) );
        seen.push(7);
        seen.push(8);
        D_TEST_REQUIRE( (seen.inside().front() == 7) &&
                        (seen.inside().back() == 8) );

        {
            queue<int, Rooms> round;

            for (int i = 0; i < 500; ++i)
            {
                round.push(i);
            }

            for (int i = 0; i < 2000; ++i)
            {
                round.push(i);
                round.pop();
            }

            // from here on it is refused any
            ledger::left() = 0;

            for (int i = 0; i < 20000; ++i)
            {
                round.push(i);
                round.pop();
            }

            ledger::left() = -1;
            D_TEST_REQUIRE( (round.size() == 500)     &&
                            (round.front() == 19500)  &&
                            (round.back() == 19999) );
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    /*
    tests_priority_queue_model
      Random operations on a priority queue, with several containers and orders.
    */
    bool
    tests_priority_queue_model()
    {
        const std::less<int>            by_size   = std::less<int>();
        const std::greater<int>         reversed  = std::greater<int>();
        const std::greater<std::string> by_letter =
            std::greater<std::string>();

        D_TEST_REQUIRE(orders_as_std<re_std::vector<int> >(1, 1000, by_size));
        D_TEST_REQUIRE(orders_as_std<re_std::deque<int> >(2, 1000, reversed));
        D_TEST_REQUIRE(orders_as_std<re_std::vector<int> >(3,
                                                           1000,
                                                           &is_later));
        D_TEST_REQUIRE(orders_as_std<re_std::vector<std::string> >(4,
                                                                   1000,
                                                                   by_letter));
        D_TEST_REQUIRE(orders_as_std<std::vector<int> >(5, 1000, reversed));
        D_TEST_REQUIRE(orders_as_std<std::deque<std::string> >(6,
                                                               1000,
                                                               by_letter));

        return true;
    }

    // gives
    //   function: whether a priority queue gives five numbers, one after
    // another, and then no more.
    template<typename Queue>
    bool gives(
        Queue _queue,
        int   _first,
        int   _second,
        int   _third,
        int   _fourth,
        int   _fifth
    )
    {
        const int numbers[] = { _first, _second, _third, _fourth, _fifth };

        for (int i = 0; i < 5; ++i)
        {
            if ( (_queue.size() != static_cast<std::size_t>(5 - i)) ||
                 (_queue.top() != numbers[i]) )
            {
                return false;
            }

            _queue.pop();
        }

        return _queue.empty();
    }

    /*
    tests_priority_queue_makings
      A priority queue of an order, a container and two iterators, and of all
    three; and that its order is neither copied nor asked in vain.
    */
    bool
    tests_priority_queue_makings()
    {
        typedef re_std::vector<int>  Numbers;
        typedef re_std::greater<int> Least;

        const int                                numbers[] = { 4, 1, 5, 2, 3 };
        const Numbers                            five(numbers, numbers + 5);
        const Numbers                            two(numbers, numbers + 2);
        priority_queue<int, Numbers, Least>      least;
        const priority_queue<int>                of_two(numbers, numbers + 5);
        const priority_queue<int, Numbers, Least> of_three(numbers,
                                                           numbers + 5,
                                                           Least());
        const priority_queue<int>                of_five(re_std::less<int>(),
                                                         five);
        const priority_queue<int>                of_both(numbers + 2,
                                                         numbers + 5,
                                                         re_std::less<int>(),
                                                         two);

        for (int i = 0; i < 5; ++i)
        {
            least.push(numbers[i]);
        }

        D_TEST_REQUIRE(gives(least, 1, 2, 3, 4, 5));
        D_TEST_REQUIRE(gives(of_two, 5, 4, 3, 2, 1));
        D_TEST_REQUIRE(gives(of_three, 1, 2, 3, 4, 5));
        D_TEST_REQUIRE(gives(of_five, 5, 4, 3, 2, 1));
        D_TEST_REQUIRE(gives(of_both, 5, 4, 3, 2, 1));

        // its elements stand as a heap, and bits do too
        opened<priority_queue<int> > seen;
        priority_queue<bool>         bits;

        seen.push(1);
        seen.push(9);
        seen.push(5);
        bits.push(false);
        bits.push(true);
        bits.push(false);
        D_TEST_REQUIRE( (seen.inside().front() == 9) &&
                        (seen.inside().size() == 3) );
        D_TEST_REQUIRE( (bits.top()) && (bits.size() == 3) );
        bits.pop();
        D_TEST_REQUIRE( (!bits.top()) && (bits.size() == 2) );

        // an order that is somewhere stays there
        priority_queue<int, Numbers, watched> counting;

        watched::copies() = 0;

        for (int i = 0; i < 1000; ++i)
        {
            counting.push((i * 7919) % 1000);
        }

        for (int i = 999; i >= 500; --i)
        {
            D_TEST_REQUIRE(counting.top() == i);
            counting.pop();
        }

        D_TEST_REQUIRE(watched::copies() == 0);

        return true;
    }

    /*
    tests_queue_objects
      Every element that is made is destroyed; if the order throws, none is
    lost; and none moves when two change places.
    */
    bool
    tests_queue_objects()
    {
        const std::ptrdiff_t before = counted::alive();

        {
            queue<counted>          line;
            priority_queue<counted> heap;

            for (int i = 0; i < 100; ++i)
            {
                line.push(counted(i));
                heap.push(counted((i * 37) % 100));
            }

            for (int i = 0; i < 40; ++i)
            {
                line.pop();
                heap.pop();
            }

            D_TEST_REQUIRE(counted::alive() == before + 120);
            D_TEST_REQUIRE( (line.front().value == 40) &&
                            (line.back().value == 99) );
            D_TEST_REQUIRE(heap.top().value == 59);

            // the copy, or one of the comparisons; below C++11, where nothing
            // is moved, a copy for each step up in the heap, too
            const int     most = 20;
            const counted more(1000);
            int           thrown = 0;

            for (int patience = 0; patience < most; ++patience)
            {
                const std::size_t size = heap.size();

                counted::patience() = patience;

                try
                {
                    heap.push(more);
                }
                catch (const refusal&)
                {
                    ++thrown;
                }

                counted::patience() = -1;
                D_TEST_REQUIRE( (heap.size() == size) ||
                                (heap.size() == size + 1) );
            }

            D_TEST_REQUIRE( (thrown > 3) && (thrown < most) );
            D_TEST_REQUIRE(counted::alive() ==
                               before + 61 +
                               static_cast<std::ptrdiff_t>(heap.size()));

            // two change places without a copy, so that no element moves
            queue<counted>          other_line;
            priority_queue<counted> other_heap;
            const counted* const    front = &line.front();
            const counted* const    top   = &heap.top();

            swap(line, other_line);
            swap(heap, other_heap);
            D_TEST_REQUIRE( (&other_line.front() == front) &&
                            (&other_heap.top() == top) );
            D_TEST_REQUIRE( (line.empty()) && (heap.empty()) );
            other_line.swap(line);
            other_heap.swap(heap);
            D_TEST_REQUIRE( (&line.front() == front) &&
                            (&heap.top() == top) );
        }

        D_TEST_REQUIRE(counted::alive() == before);

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // Numbered, Room, Least
    //   types: an allocator that stays where it is, a container of it, and an
    // order.
    typedef numbered<int, false>          Numbered;
    typedef re_std::vector<int, Numbered> Room;
    typedef re_std::greater<int>          Least;

    static_assert(re_std::uses_allocator<queue<int>,
                                         re_std::allocator<int> >::value,
                  "a queue takes its container's allocator");
    static_assert(re_std::uses_allocator<priority_queue<int, Room, Least>,
                                         Numbered>::value,
                  "a priority queue does");
    static_assert(!re_std::uses_allocator<priority_queue<int>,
                                          Numbered>::value,
                  "but not another");
    static_assert(!std::is_constructible<queue<int>, int*, int*, int>::value,
                  "nothing is made of a number");
    static_assert(!std::is_constructible<priority_queue<int>, int, int>::value,
                  "nor of two that are no iterators");
    static_assert(!std::is_convertible<re_std::less<int>,
                                       priority_queue<int> >::value,
                  "an order does not turn into a priority queue by itself");
    static_assert(std::is_nothrow_move_constructible<queue<int> >::value,
                  "what its deque does without throwing");
    static_assert(std::is_same<decltype(std::declval<queue<int>&>().emplace(1)),
                               int&>::value,
                  "emplace gives the element of a queue");
    static_assert(std::is_same<decltype(std::declval<priority_queue<int>&>()
                                            .emplace(1)),
                               void>::value,
                  "but not that of a priority queue, which may not change");

    // least_owned
    //   struct: an order of what pointers point to.
    struct least_owned
    {
        bool operator()(
            const std::unique_ptr<int>& _left,
            const std::unique_ptr<int>& _right
        ) const
        {
            return (*_right < *_left);
        }
    };

    /*
    tests_queue_later
      Moves, ranges, allocators, and what an element is made of.
    */
    bool
    tests_queue_later()
    {
        typedef std::unique_ptr<int> Pointer;

        const int      numbers[] = { 4, 1, 5, 2, 3 };
        queue<Pointer> owners;
        priority_queue<Pointer, re_std::vector<Pointer>, least_owned> sorted;

        // elements that only move
        owners.push(Pointer(new int(1)));
        owners.emplace(new int(2));
        sorted.push(Pointer(new int(3)));
        sorted.emplace(new int(2));

        queue<Pointer> others(re_std::move(owners));

        D_TEST_REQUIRE( (*others.front() == 1) && (owners.empty()) );
        owners = re_std::move(others);
        D_TEST_REQUIRE( (*owners.back() == 2) && (*sorted.top() == 2) );

        // ranges
        queue<int>                                line(re_std::from_range,
                                                       numbers);
        queue<int, std::deque<int> >              theirs(re_std::from_range,
                                                         numbers);
        priority_queue<int>                       heap(re_std::from_range,
                                                       numbers);
        priority_queue<int, fixed<int, 9>, Least> few;

        line.push_range(numbers);
        theirs.push_range(re_std::vector<int>(2, 7));
        few.push_range(numbers);
        D_TEST_REQUIRE( (line.size() == 10) && (line.front() == 4) );
        D_TEST_REQUIRE( (theirs.size() == 7) && (theirs.back() == 7) );
        D_TEST_REQUIRE(gives(heap, 5, 4, 3, 2, 1));
        D_TEST_REQUIRE(gives(few, 1, 2, 3, 4, 5));
        line.emplace(8) = 9;
        D_TEST_REQUIRE(line.back() == 9);
        D_TEST_REQUIRE(gives(
            re_std::ranges::to<priority_queue<int> >(numbers), 5, 4, 3, 2, 1));

        // a few find their places one by one, many all at once
        priority_queue<int, re_std::vector<int>, watched> great;

        great.push_range(re_std::vector<int>(1000, 7));
        watched::questions() = 0;
        great.push_range(numbers);
        D_TEST_REQUIRE( (watched::questions() < 60)  &&
                        (great.size() == 1005)       &&
                        (great.top() == 7) );
        watched::questions() = 0;
        great.push_range(re_std::vector<int>(1000, 8));
        D_TEST_REQUIRE( (watched::questions() < 5000) &&
                        (great.top() == 8) );

        return true;
    }

    /*
    tests_queue_allocators
      Each way to make one, with an allocator for the container.
    */
    bool
    tests_queue_allocators()
    {
        const int numbers[] = { 4, 1, 5, 2, 3 };

        {
            typedef re_std::deque<int, Numbered>     Rooms;
            typedef queue<int, Rooms>                Line;
            typedef priority_queue<int, Room, Least> Heap;

            const Least    order;
            const Numbered one(1);
            const Numbered two(2);
            const Rooms    rooms(numbers, numbers + 5, one);
            const Room     room(numbers, numbers + 5, one);
            const Room     none(one);

            const Line copied(rooms, two);
            Line       taken(Rooms(rooms), one);
            const Line again(copied, one);
            const Line moved(re_std::move(taken), two);
            const Line read(numbers, numbers + 5, two);
            const Line ranged(re_std::from_range, numbers, two);
            Line       empty(one);

            empty.push(6);
            D_TEST_REQUIRE( (empty.front() == 6) && (empty.back() == 6) );
            D_TEST_REQUIRE( (again == copied) && (again == moved) );
            D_TEST_REQUIRE( (again == read) && (again == ranged) );
            D_TEST_REQUIRE( (again.front() == 4) && (again.back() == 3) );

            Heap first(one);
            Heap second(order, one);
            Heap lent(order, Room(room), two);

            first.push(2);
            second.push(3);
            D_TEST_REQUIRE( (first.top() == 2) && (second.top() == 3) );
            D_TEST_REQUIRE(gives(Heap(order, room, two), 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(lent, one), 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(re_std::move(lent), one),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(numbers, numbers + 5, one),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(numbers, numbers + 5, order, one),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(numbers, numbers + 5, order, none, two),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(numbers,
                                      numbers + 5,
                                      order,
                                      Room(one),
                                      two),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(re_std::from_range, numbers, one),
                                 1, 2, 3, 4, 5));
            D_TEST_REQUIRE(gives(Heap(re_std::from_range, numbers, order, one),
                                 1, 2, 3, 4, 5));
        }

        D_TEST_REQUIRE( (ledger::rooms() == 0) && (ledger::faults() == 0) );

        return true;
    }

    /*
    tests_queue_format
      The formatters: a queue from the front to the back, and a priority queue
    as its heap stands.
    */
    bool
    tests_queue_format()
    {
        const int                 numbers[] = { 1, 2, 30 };
        const queue<int>          line(numbers, numbers + 3);
        const priority_queue<int> heap(numbers, numbers + 3);
        queue<std::string>        words;

        words.push("a\t");
        D_TEST_REQUIRE(re_std::format("{}", line) == "[1, 2, 30]");
        D_TEST_REQUIRE(re_std::format("{:n:#x}", line) == "0x1, 0x2, 0x1e");
        D_TEST_REQUIRE(re_std::format(L"{:>12}", line) == L"  [1, 2, 30]");
        D_TEST_REQUIRE(re_std::format("{}", heap) == "[30, 2, 1]");
        D_TEST_REQUIRE(re_std::format("{}", words) == "[\"a\\t\"]");

        return true;
    }

    static_assert(!std::is_default_constructible<
                      re_std::formatter<queue<counted>, char> >::value,
                  "what cannot be written has no formatter");
    static_assert(!std::is_default_constructible<
                      re_std::formatter<priority_queue<counted>,
                                        char> >::value,
                  "nor has a priority queue of it");

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    // in_a_constant
    //   function: what a queue and a priority queue come to as the program
    // compiles.
    template<typename Line,
             typename Heap>
    constexpr int in_a_constant()
    {
        Line line;
        Line other;
        Heap heap;
        Heap spare;

        for (int i = 0; i < 6; ++i)
        {
            line.push(i);
            heap.push((i * 5) % 6);
        }

        line.pop();
        line.front() += 6;
        line.swap(other);
        heap.pop();
        heap.swap(spare);
        spare.pop();

        // 7 2 3 4 5 are in the one, and 3 2 1 0 in the other
        return (other.front() * 1000) + (other.back() * 100) +
               (spare.top() * 10) + static_cast<int>(spare.size());
    }

    static_assert(in_a_constant<
                      queue<int, fixed<int, 9> >,
                      priority_queue<int, fixed<int, 9> > >() == 7534,
                  "on containers that ask for no room");

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // the allocators and containers that are deduced below
    typedef re_std::allocator<int>       plain;
    typedef re_std::deque<int, Numbered> numbered_deque;

    // two iterators, a range and an order, as declarations hold them
    typedef const int*        place;
    typedef re_std::less<int> greatest;

    // what a queue is deduced from
    static_assert(std::is_same<decltype(queue(re_std::list<int>())),
                               queue<int, re_std::list<int> > >::value,
                  "a container");
    static_assert(std::is_same<decltype(queue(re_std::list<int>(), plain())),
                               queue<int, re_std::list<int> > >::value,
                  "a container and its allocator");
    static_assert(std::is_same<decltype(queue(place(), place())),
                               queue<int> >::value,
                  "two iterators");
    static_assert(std::is_same<decltype(queue(place(), place(), Numbered(1))),
                               queue<int, numbered_deque> >::value,
                  "two iterators and an allocator");
    static_assert(std::is_same<decltype(queue(re_std::from_range,
                                              Room(Numbered(1)))),
                               queue<int> >::value,
                  "a range");

    // and a priority queue
    static_assert(std::is_same<decltype(priority_queue(Least(),
                                                       numbered_deque())),
                               priority_queue<int, numbered_deque, Least>
                              >::value,
                  "an order and a container");
    static_assert(std::is_same<decltype(priority_queue(Least(),
                                                       numbered_deque(),
                                                       Numbered(1))),
                               priority_queue<int, numbered_deque, Least>
                              >::value,
                  "and its allocator");
    static_assert(std::is_same<decltype(priority_queue(place(), place())),
                               priority_queue<int> >::value,
                  "two iterators");
    static_assert(std::is_same<decltype(priority_queue(place(),
                                                       place(),
                                                       Least())),
                               priority_queue<int, re_std::vector<int>, Least>
                              >::value,
                  "and an order");
    static_assert(std::is_same<decltype(priority_queue(place(),
                                                       place(),
                                                       Least(),
                                                       numbered_deque())),
                               priority_queue<int, numbered_deque, Least>
                              >::value,
                  "and a container");
    static_assert(std::is_same<decltype(priority_queue(place(),
                                                       place(),
                                                       Numbered(1))),
                               priority_queue<int, Room> >::value,
                  "two iterators and an allocator");
    static_assert(std::is_same<decltype(priority_queue(place(),
                                                       place(),
                                                       Least(),
                                                       Numbered(1))),
                               priority_queue<int, Room, Least> >::value,
                  "with an order");
    static_assert(std::is_same<decltype(priority_queue(place(),
                                                       place(),
                                                       Least(),
                                                       numbered_deque(),
                                                       Numbered(1))),
                               priority_queue<int, numbered_deque, Least>
                              >::value,
                  "and a container");
    static_assert(std::is_same<decltype(priority_queue(re_std::from_range,
                                                       re_std::list<int>())),
                               priority_queue<int> >::value,
                  "a range");
    static_assert(std::is_same<decltype(priority_queue(re_std::from_range,
                                                       re_std::list<int>(),
                                                       Least())),
                               priority_queue<int, re_std::vector<int>, Least>
                              >::value,
                  "and an order");
    static_assert(std::is_same<decltype(priority_queue(re_std::from_range,
                                                       re_std::list<int>(),
                                                       Numbered(1))),
                               priority_queue<int, Room, greatest> >::value,
                  "a range and an allocator");
    static_assert(std::is_same<decltype(priority_queue(re_std::from_range,
                                                       re_std::list<int>(),
                                                       Least(),
                                                       Numbered(1))),
                               priority_queue<int, Room, Least> >::value,
                  "with an order");

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(in_a_constant<queue<int>, priority_queue<int> >() == 7534,
                  "on a deque and a vector");
    static_assert(in_a_constant<
                      queue<int, re_std::list<int> >,
                      priority_queue<int, re_std::deque<int> > >() == 7534,
                  "on a list and a deque");
    static_assert(std::is_same<decltype(queue<int>() <=> queue<int>()),
                               std::strong_ordering>::value,
                  "the container's order");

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

    static const struct dj_test_case_spec QUEUES[] =
    {
        D_TEST_CASE(tests_queue_model, "beside std's, at random"),
        D_TEST_CASE(tests_queue_makings, "the ways to make one")
    };
    static const struct dj_test_case_spec PRIORITIES[] =
    {
        D_TEST_CASE(tests_priority_queue_model, "beside std's, at random"),
        D_TEST_CASE(tests_priority_queue_makings, "the ways to make one")
    };
    static const struct dj_test_case_spec BOTH[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_queue_later, "moves and ranges"),
        D_TEST_CASE(tests_queue_allocators, "allocators with a number"),
        D_TEST_CASE(tests_queue_format, "the formatters"),
    #endif
        D_TEST_CASE(tests_queue_objects, "objects, counted")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "queue",
          "first in, first out",
          QUEUES,
          sizeof(QUEUES) / sizeof(QUEUES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "priority_queue",
          "the greatest first",
          PRIORITIES,
          sizeof(PRIORITIES) / sizeof(PRIORITIES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "both",
          "objects, and what a later language adds",
          BOTH,
          sizeof(BOTH) / sizeof(BOTH[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "queue",
        "queues, and queues by priority",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <queue>",
                              modules,
                              1);
}
