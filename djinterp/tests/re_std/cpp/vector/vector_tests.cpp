/*******************************************************************************
* djinterp [re_std]                                             vector_tests.cpp
*
*   re_std's <vector>: long runs of random operations beside std's own vector;
* what becomes of the elements, which are counted, and of the vector when one of
* them throws; allocators that stay and that follow; vector<bool> and its words;
* and what a later language adds.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/vector/vector_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <algorithm>  // std::reverse, std::sort
#include <cstddef>    // std::size_t
#include <cstdlib>    // std::free, std::malloc
#include <iterator>   // std::istream_iterator
#include <list>       // std::list
#include <sstream>    // std::istringstream
#include <stdexcept>  // std::length_error, std::out_of_range
#include <string>     // std::string
#include <vector>     // std::vector, the model
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/vector/vector"  // the module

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
    #include <ranges>   // std::ranges::contiguous_range
    // re_std
    #include "../../../../inc/re_std/cpp/string/string"  // in constexpr
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::vector;

    // refusal
    //   struct: what is thrown here, and by nothing else.
    struct refusal
    {
    };

    // counted
    //   class: an object of which it is known how many there are, how often one
    // was copied or moved, and when the next copy throws.
    class counted
    {
    public:
        static int alive;
        static int copies;
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static int moves;
    #endif
        static int patience;  // copies till one throws; less than 0 for never

        int value;

        // a constructor for each way that one is made
        counted()
            : value(0)
        {
            ++alive;
        }

        counted(
            int _value
        )
            : value(_value)
        {
            ++alive;
        }

        counted(
            int _left,
            int _right
        )
            : value(_left * _right)
        {
            ++alive;
        }

        counted(
            const counted& _other
        )
            : value(_other.value)
        {
            lose_patience();
            ++copies;
            ++alive;
        }

        counted& operator=(
            const counted& _other
        )
        {
            lose_patience();
            ++copies;
            value = _other.value;

            return *this;
        }

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        counted(
            counted&& _other
        ) noexcept
            : value(_other.value)
        {
            ++moves;
            ++alive;
            _other.value = -1;
        }

        counted& operator=(
            counted&& _other
        ) noexcept
        {
            ++moves;
            value        = _other.value;
            _other.value = -1;

            return *this;
        }
    #endif

        ~counted()
        {
            --alive;
        }

        friend bool operator==(
            const counted& _left,
            const counted& _right
        )
        {
            return (_left.value == _right.value);
        }

    private:
        static void lose_patience()
        {
            if (patience == 0)
            {
                patience = -1;

                throw refusal();
            }

            if (patience > 0)
            {
                --patience;
            }
        }
    };

    int counted::alive    = 0;
    int counted::copies   = 0;
    int counted::patience = -1;
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    int counted::moves    = 0;
#endif

    // numbered
    //   class: an allocator with a number. It takes back only what one of its
    // number has given, and Follows says whether it goes with the elements.
    template<typename Type,
             bool     Follows>
    class numbered
    {
    public:
        typedef Type              value_type;
        typedef Type*             pointer;
        typedef const Type*       const_pointer;
        typedef Type&             reference;
        typedef const Type&       const_reference;
        typedef std::size_t       size_type;
        typedef std::ptrdiff_t    difference_type;

        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_copy_assignment;
        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_move_assignment;
        typedef re_std::integral_constant<bool, Follows>
            propagate_on_container_swap;
        typedef re_std::false_type is_always_equal;

        template<typename Other>
        struct rebind
        {
            typedef numbered<Other, Follows> other;
        };

        int number;

        explicit numbered(
            int _number = 0
        )
            : number(_number)
        {}

        template<typename Other>
        numbered(
            const numbered<Other, Follows>& _other
        )
            : number(_other.number)
        {}

        Type* allocate(
            std::size_t _count
        )
        {
            // the number stands before the elements
            double* const room = static_cast<double*>(
                std::malloc(16 + (_count * sizeof(Type))));

            room[0] = number;
            ++the_rooms();

            return static_cast<Type*>(static_cast<void*>(room + 2));
        }

        void deallocate(
            Type* _at,
            std::size_t
        )
        {
            double* const room =
                static_cast<double*>(static_cast<void*>(_at)) - 2;

            if (room[0] != number)
            {
                the_faults() += 1;
            }

            --the_rooms();
            std::free(room);
        }

        void construct(
            Type*       _at,
            const Type& _value
        )
        {
            ::new (static_cast<void*>(_at)) Type(_value);
        }

        void destroy(
            Type* _at
        )
        {
            _at->~Type();
        }

        std::size_t max_size() const
        {
            return static_cast<std::size_t>(-1) / sizeof(Type) / 2;
        }

        // the_rooms, the_faults
        //   function: how many rooms are out, and how many were given back to
        // another allocator.
        static int& the_rooms()
        {
            static int rooms = 0;

            return rooms;
        }

        static int& the_faults()
        {
            static int faults = 0;

            return faults;
        }

        friend bool operator==(
            const numbered& _left,
            const numbered& _right
        )
        {
            return (_left.number == _right.number);
        }

        friend bool operator!=(
            const numbered& _left,
            const numbered& _right
        )
        {
            return (_left.number != _right.number);
        }
    };

    // dice
    //   class: the same numbers at every run.
    class dice
    {
        unsigned long m_state;

    public:
        explicit dice(
            unsigned long _seed
        )
            : m_state(_seed)
        {}

        // below
        //   function: the next number, below a limit.
        int below(
            std::size_t _limit
        )
        {
            m_state = ((m_state * 1103515245UL) + 12345UL) & 0x7FFFFFFFUL;

            return static_cast<int>((m_state >> 8) % _limit);
        }
    };

    // same
    //   function: whether two vectors hold the same, however they are asked.
    template<typename Ours,
             typename Theirs>
    bool same(
        const Ours&   _ours,
        const Theirs& _theirs
    )
    {
        if ( (_ours.size() != _theirs.size())    ||
             (_ours.empty() != _theirs.empty())  ||
             (_ours.capacity() < _ours.size())   ||
             (static_cast<std::size_t>(_ours.end() - _ours.begin()) !=
                  _theirs.size()) )
        {
            return false;
        }

        typename Ours::const_iterator at = _ours.begin();

        for (std::size_t i = 0; i < _theirs.size(); ++i, ++at)
        {
            if ( (!(_ours[i] == _theirs[i])) ||
                 (!(*at == _theirs[i])) )
            {
                return false;
            }
        }

        return true;
    }

    // make
    //   function: an element of a number.
    template<typename Type>
    Type make(
        int _number
    )
    {
        return static_cast<Type>(_number);
    }

    template<>
    std::string make<std::string>(
        int _number
    )
    {
        // some are short, and some are not
        return std::string(static_cast<std::size_t>(_number % 40),
                           static_cast<char>('a' + (_number % 26)));
    }

    template<>
    bool make<bool>(
        int _number
    )
    {
        return ((_number % 3) == 0);
    }

    // follows_std
    //   function: whether a vector goes on being what std's is, through
    // thousands of operations of all kinds.
    template<typename Type>
    bool follows_std(
        unsigned long _seed,
        int           _steps
    )
    {
        typedef vector<Type>      Ours;
        typedef std::vector<Type> Theirs;

        dice   roll(_seed);
        Ours   ours;
        Theirs theirs;

        for (int step = 0; step < _steps; ++step)
        {
            const std::size_t size  = theirs.size();
            const int         at    = roll.below(size + 1);
            const int         end   = at + roll.below(size + 1 - at);
            const std::size_t count = roll.below(step % 50 == 0 ? 300 : 9);
            const Type        value = make<Type>(roll.below(1000));
            std::vector<Type> more;

            for (std::size_t i = 0; i < count; ++i)
            {
                more.push_back(make<Type>(roll.below(1000)));
            }

            switch (roll.below(14))
            {
            case 0:
            case 1:
                ours.push_back(value);
                theirs.push_back(value);
                break;
            case 2:
                if (size != 0)
                {
                    // one of its own, whether or not the room moves
                    const std::size_t from = roll.below(size);

                    ours.push_back(ours[from]);
                    theirs.push_back(Type(theirs[from]));
                }
                break;
            case 3:
                ours.insert(ours.begin() + at, value);
                theirs.insert(theirs.begin() + at, value);
                break;
            case 4:
                if (size != 0)
                {
                    const std::size_t from = roll.below(size);

                    ours.insert(ours.begin() + at, count, ours[from]);
                    theirs.insert(theirs.begin() + at,
                                  count,
                                  Type(theirs[from]));
                }
                break;
            case 5:
                ours.insert(ours.begin() + at, more.begin(), more.end());
                theirs.insert(theirs.begin() + at, more.begin(), more.end());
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
                    ours.reserve(count * 4);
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
                if (size != 0)
                {
                    ours.pop_back();
                    theirs.pop_back();
                    ours.shrink_to_fit();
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
    tests_vector_model
      Integers, strings, objects and bits, through random operations.
    */
    bool
    tests_vector_model()
    {
        D_TEST_REQUIRE(follows_std<int>(1, 4000));
        D_TEST_REQUIRE(follows_std<double>(2, 4000));
        D_TEST_REQUIRE(follows_std<std::string>(3, 4000));
        D_TEST_REQUIRE(follows_std<bool>(4, 8000));

        return true;
    }

    /*
    tests_vector_places
      Places: what is asked for past the end, and what comes of too much.
    */
    bool
    tests_vector_places()
    {
        const int   numbers[] = { 1, 2, 3 };
        vector<int> list(numbers, numbers + 3);
        int         thrown = 0;

        D_TEST_REQUIRE( (list.front() == 1) && (list.back() == 3) );
        D_TEST_REQUIRE( (list.at(2) == 3) && (list.data()[1] == 2) );
        D_TEST_REQUIRE( (*list.rbegin() == 3) && (*(list.rend() - 1) == 1) );
        D_TEST_REQUIRE(list.end() - list.begin() == 3);

        try
        {
            list.at(3);
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            list.reserve(list.max_size() + 1);
        }
        catch (const std::length_error&)
        {
            ++thrown;
        }

        try
        {
            list.resize(static_cast<std::size_t>(-1));
        }
        catch (const std::length_error&)
        {
            ++thrown;
        }

        try
        {
            vector<bool>(5).at(5);
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        D_TEST_REQUIRE(thrown == 4);
        D_TEST_REQUIRE(list.size() == 3);

        // room that is asked for is there, and iterators stay good
        list.reserve(100);

        const int* const where = list.data();

        list.resize(100, 7);
        D_TEST_REQUIRE( (list.data() == where) && (list[99] == 7) );
        list.clear();
        D_TEST_REQUIRE( (list.empty()) && (list.capacity() == 100) );
        list.shrink_to_fit();
        D_TEST_REQUIRE(list.capacity() == 0);

        // what can be read once
        std::istringstream text("4 5 6 7");

        list.push_back(8);
        list.insert(list.begin(),
                    std::istream_iterator<int>(text),
                    std::istream_iterator<int>());
        D_TEST_REQUIRE( (list.size() == 5)  &&
                        (list[0] == 4)      &&
                        (list[3] == 7)      &&
                        (list[4] == 8) );

        // and the numbers 2 and 9 are no iterators
        D_TEST_REQUIRE(vector<int>(2, 9)[1] == 9);

        return true;
    }

    /*
    tests_vector_objects
      Every object that is made is destroyed, and none is copied that can be
    moved.
    */
    bool
    tests_vector_objects()
    {
        const int before = counted::alive;

        {
            vector<counted> list;

            for (int i = 0; i < 100; ++i)
            {
                list.push_back(counted(i));
            }

            D_TEST_REQUIRE(counted::alive == before + 100);
            list.insert(list.begin() + 50, list[70]);
            list.insert(list.begin() + 10, 5, list[70]);
            D_TEST_REQUIRE( (list[55].value == 70) && (list.size() == 106) );
            list.erase(list.begin() + 3, list.begin() + 40);
            list.resize(200);
            list.resize(20);
            D_TEST_REQUIRE(counted::alive == before + 20);

            vector<counted> other(list);

            other.pop_back();
            list = other;
            D_TEST_REQUIRE(counted::alive == before + 38);
            list.assign(7, list[2]);
            D_TEST_REQUIRE(list == vector<counted>(7, other[2]));
        }

        D_TEST_REQUIRE(counted::alive == before);

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        {
            vector<counted> list;

            counted::copies = 0;

            for (int i = 0; i < 100; ++i)
            {
                list.emplace_back(i, 2);
            }

            list.emplace(list.begin() + 4, 5, 6);
            list.insert(list.begin(), counted(9));
            list.erase(list.begin() + 1);

            vector<counted> other(re_std::move(list));

            list = re_std::move(other);
            D_TEST_REQUIRE( (list.size() == 101) && (list[4].value == 30) );
            D_TEST_REQUIRE( (other.empty()) && (counted::copies == 0) );
        }

        {
            // what cannot be copied at all
            vector<std::unique_ptr<int> > list;

            for (int i = 0; i < 20; ++i)
            {
                list.insert(list.begin(), std::unique_ptr<int>(new int(i)));
            }

            list.erase(list.begin() + 1, list.begin() + 3);
            list.resize(30);
            D_TEST_REQUIRE( (*list[0] == 19)  &&
                            (*list[1] == 16)  &&
                            (*list[17] == 0)  &&
                            (!list[18]) );
        }
    #endif

        D_TEST_REQUIRE(counted::alive == before);

        return true;
    }

    /*
    tests_vector_refusals
      A copy that throws, wherever it does: the vector is as it was, and nothing
    is left.
    */
    bool
    tests_vector_refusals()
    {
        const int before = counted::alive;

        for (int kind = 0; kind < 6; ++kind)
        {
            for (int patience = 0; patience < 12; ++patience)
            {
                vector<counted> list(5, counted(3));
                const counted   more[4]    = { 6, 7, 8, 9 };
                const int       index      = 2;
                bool            has_thrown = false;

                list[4] = counted(4);

                const vector<counted> was(list);

                // with room for all, and without
                if (kind >= 3)
                {
                    list.reserve(50);
                }

                counted::patience = patience;

                try
                {
                    if (kind % 3 == 0)
                    {
                        list.push_back(more[0]);
                    }
                    else if (kind % 3 == 1)
                    {
                        list.insert(list.end(), more, more + 4);
                    }
                    else
                    {
                        list.insert(list.begin() + index, more, more + 4);
                    }
                }
                catch (const refusal&)
                {
                    has_thrown = true;
                }

                counted::patience = -1;

                if (has_thrown)
                {
                    D_TEST_REQUIRE(list == was);
                }
                else
                {
                    D_TEST_REQUIRE(list.size() == ((kind % 3 == 0) ? 6 : 9));
                    D_TEST_REQUIRE(list[0].value == 3);
                }
            }
        }

        D_TEST_REQUIRE(counted::alive == before);

        return true;
    }

    /*
    tests_vector_allocators
      Room goes back to the allocator that gave it, whether that follows its
    elements or stays.
    */
    template<bool Follows>
    bool returns_its_rooms()
    {
        typedef numbered<std::string, Follows>   Allocator;
        typedef vector<std::string, Allocator>   List;
        typedef numbered<bool, Follows>          BitAllocator;
        typedef vector<bool, BitAllocator>       Bits;

        {
            List one(3, std::string(30, 'a'), Allocator(1));
            List two(5, std::string(30, 'b'), Allocator(2));

            one = two;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 2 : 1));

            List three(re_std::move(two), Allocator(3));

            D_TEST_REQUIRE(three.get_allocator().number == 3);
            D_TEST_REQUIRE( (three.size() == 5) && (three[4][0] == 'b') );
            one = re_std::move(three);
            D_TEST_REQUIRE(one.get_allocator().number == (Follows ? 3 : 1));
        #endif
            one.push_back("c");
            D_TEST_REQUIRE( (one.size() == 6) && (one[4][29] == 'b') );

            const Bits ones(200, true, BitAllocator(4));
            Bits       bits(3, false, BitAllocator(5));

            bits = ones;
            bits.insert(bits.begin() + 70, 100, false);
            D_TEST_REQUIRE( (bits.size() == 300)  &&
                            (bits[69])            &&
                            (!bits[70])           &&
                            (bits[170]) );
        }

        // the rooms of bits are for words
        D_TEST_REQUIRE( (Allocator::the_rooms() == 0) &&
                        (Allocator::the_faults() == 0) );
        D_TEST_REQUIRE((numbered<std::size_t, Follows>::the_rooms() == 0));
        D_TEST_REQUIRE((numbered<std::size_t, Follows>::the_faults() == 0));

        return true;
    }

    bool
    tests_vector_allocators()
    {
        D_TEST_REQUIRE(returns_its_rooms<false>());
        D_TEST_REQUIRE(returns_its_rooms<true>());

        return true;
    }

    /*
    tests_vector_bits
      vector<bool>: references that write, bits across the ends of words, and
    the hash.
    */
    bool
    tests_vector_bits()
    {
        vector<bool>            bits(130);
        vector<bool>::reference bit = bits[64];

        bit = true;
        D_TEST_REQUIRE( (bits[64]) && (!bits[63]) && (!bits[65]) );
        bit.flip();
        D_TEST_REQUIRE(!bits[64]);
        bits[3] = bits[129] = true;
        vector<bool>::swap(bits[3], bits[4]);
        D_TEST_REQUIRE( (!bits[3]) && (bits[4]) && (bits.back()) );

        bits.flip();
        D_TEST_REQUIRE( (bits[3]) && (!bits[4]) && (!bits.back()) );

        // every width across every place in a word
        for (std::size_t width = 1; width < 140; width += 23)
        {
            for (std::size_t at = 0; at < 130; at += 7)
            {
                vector<bool> list(130);

                list.insert(list.begin() + static_cast<int>(at),
                            width,
                            true);

                std::size_t ones = 0;

                for (std::size_t i = 0; i < list.size(); ++i)
                {
                    D_TEST_REQUIRE(list[i] ==
                                   ( (i >= at) && (i < at + width) ));
                    ones += list[i] ? 1 : 0;
                }

                D_TEST_REQUIRE(ones == width);
                list.erase(list.begin() + static_cast<int>(at),
                           list.begin() + static_cast<int>(at + width));
                D_TEST_REQUIRE(list == vector<bool>(130));
            }
        }

        // the hash is of the bits, and not of what is behind them
        vector<bool> other(bits);

        other.resize(500, true);
        other.resize(130);

        const re_std::hash<vector<bool> > hash =
            re_std::hash<vector<bool> >();

        D_TEST_REQUIRE( (other == bits) && (hash(other) == hash(bits)) );
        other[100].flip();
        D_TEST_REQUIRE( (other != bits) && (hash(other) != hash(bits)) );
        std::sort(other.begin(), other.end());
        D_TEST_REQUIRE( (!other.front()) && (other.back()) );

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
    tests_vector_companions
      erase and erase_if, swap, and the order of two.
    */
    bool
    tests_vector_companions()
    {
        const int   numbers[] = { 1, 2, 3, 2, 5, 2, 7 };
        vector<int> list(numbers, numbers + 7);
        vector<int> other;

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

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // is_deduced
        //   trait: whether a vector can be deduced from these: not here.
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
            std::void_t<decltype(vector(std::declval<Args>()...))>,
            Args...
        >
            : std::true_type
        {};
    #endif

    static_assert(std::is_nothrow_move_constructible<
                      vector<std::string> >::value,
                  "a vector moves in a vector");
    static_assert(!std::is_convertible<vector<int>::const_iterator,
                                       vector<int>::iterator>::value,
                  "nothing writes through what reads");
    static_assert(!std::is_convertible<vector<int>::const_reverse_iterator,
                                       vector<int>::reverse_iterator>::value,
                  "nor backwards");

    // branch
    //   struct: something with a vector of its own kind in it.
    struct branch
    {
        vector<branch> twigs;
    };

    /*
    tests_vector_ranges
      Lists, and ranges of three kinds: with a size, that can be counted, and
    that can be read once.
    */
    bool
    tests_vector_ranges()
    {
        const std::list<int>         sized   = { 1, 2, 3 };
        const std::forward_list<int> counts  = { 4, 5 };
        vector<int>                  list    = { 9, 8 };
        branch                       tree;

        list.append_range(sized);
        list.insert_range(list.begin() + 1, counts);
        D_TEST_REQUIRE(list == (vector<int>{ 9, 4, 5, 8, 1, 2, 3 }));
        list.assign_range(counts);
        D_TEST_REQUIRE(list == (vector<int>{ 4, 5 }));
        list = { 1, 2, 3 };
        list.insert(list.begin() + 1, { 6, 7 });
        D_TEST_REQUIRE(list == (vector<int>{ 1, 6, 7, 2, 3 }));
        D_TEST_REQUIRE((vector<long>(re_std::from_range, sized) ==
                        vector<long>{ 1, 2, 3 }));
        D_TEST_REQUIRE((vector<bool>(re_std::from_range, sized) ==
                        vector<bool>{ true, true, true }));

        tree.twigs.push_back(branch());
        tree.twigs.push_back(tree);
        D_TEST_REQUIRE(tree.twigs[1].twigs.size() == 1);

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // std's views, one of which can be read once
        std::istringstream text("4 5 6");
        const vector       squares(re_std::from_range,
                                   std::views::iota(1, 5) |
                                       std::views::transform(
                                           [](int _x) { return _x * _x; }));

        list = { 7, 8 };
        list.insert_range(list.begin() + 1, std::views::istream<int>(text));
        D_TEST_REQUIRE(squares == (vector<int>{ 1, 4, 9, 16 }));
        D_TEST_REQUIRE(list == (vector<int>{ 7, 4, 5, 6, 8 }));

        // as many as are asked for, by an iterator that can only be moved
        std::istringstream more("1 2 3");
        auto               read = std::views::istream<int>(more);

        list.append_range(std::views::counted(read.begin(), 2));
        D_TEST_REQUIRE(list == (vector<int>{ 7, 4, 5, 6, 8, 1, 2 }));
    #endif

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        vector numbers{ 1, 2, 3 };
        vector copied(sized.begin(), sized.end());
        vector ranged(re_std::from_range, counts);
        vector nested{ numbers, copied };

        static_assert(std::is_same<decltype(copied), vector<int> >::value,
                      "from two iterators");
        static_assert(std::is_same<decltype(ranged), vector<int> >::value,
                      "from a range");
        static_assert(std::is_same<decltype(nested),
                                   vector<vector<int> > >::value,
                      "of vectors");
        static_assert(is_deduced<void, int*, int*,
                                 re_std::allocator<int> >::value,
                      "with an allocator");
        static_assert(!is_deduced<void, int*, int*, counted>::value,
                      "and with nothing else");
        static_assert(!is_deduced<void, std::size_t, int, counted>::value,
                      "nor of a count and a value");
        D_TEST_REQUIRE( (copied == numbers) && (nested[1] == ranged) ==
                            false );
    #endif

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    static_assert(std::contiguous_iterator<vector<int>::iterator>,
                  "side by side");
    static_assert(std::ranges::contiguous_range<const vector<int> >,
                  "a range of std's");
    static_assert(std::random_access_iterator<vector<bool>::iterator>,
                  "bits have no addresses");
    static_assert(std::is_same<decltype(vector<double>() <=>
                                        vector<double>()),
                               std::partial_ordering>::value,
                  "some numbers have no order");

    // layered
    //   class: an allocator that has its room from re_std's.
    template<typename Type>
    struct layered
    {
        typedef Type value_type;

        constexpr layered() noexcept
        {}

        template<typename Other>
        constexpr layered(
            const layered<Other>&
        ) noexcept
        {}

        constexpr Type* allocate(
            std::size_t _count
        )
        {
            return re_std::allocator<Type>().allocate(_count);
        }

        constexpr void deallocate(
            Type*       _at,
            std::size_t _count
        ) noexcept
        {
            re_std::allocator<Type>().deallocate(_at, _count);
        }

        friend constexpr bool operator==(
            const layered&,
            const layered&
        ) noexcept
        {
            return true;
        }
    };

    // in_a_constant
    //   function: what vectors of three kinds come to as the program compiles.
    template<template<typename> class Allocator>
    constexpr std::size_t in_a_constant()
    {
        typedef re_std::basic_string<char,
                                     re_std::char_traits<char>,
                                     Allocator<char> > word;

        vector<int, Allocator<int> >   numbers = { 1, 2, 3 };
        vector<bool, Allocator<bool> > bits(70, true);
        vector<word, Allocator<word> > words;

        numbers.insert(numbers.begin() + 1, 4, numbers[2]);
        numbers.erase(numbers.begin());
        numbers.resize(20, 5);
        numbers.shrink_to_fit();
        bits.insert(bits.begin() + 65, false);
        bits.erase(bits.begin(), bits.begin() + 60);

        for (std::size_t i = 0; i < 9; ++i)
        {
            words.emplace_back(i * 5, 'x');
        }

        words.insert(words.begin(), words.back());
        words.erase(words.begin() + 1, words.begin() + 3);

        return (numbers.size() * 1000) + (bits.size() * 100) +
               words[0].size() + words[1].size() + (bits[5] ? 1 : 0);
    }

    static_assert(in_a_constant<re_std::allocator>() == 20000 + 1100 + 40 + 10,
                  "a vector in a constant expression");
    #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
        static_assert(in_a_constant<layered>() == 20000 + 1100 + 40 + 10,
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
        D_TEST_CASE(tests_vector_model, "beside std's, at random"),
        D_TEST_CASE(tests_vector_places, "places and room"),
        D_TEST_CASE(tests_vector_objects, "objects, counted"),
        D_TEST_CASE(tests_vector_refusals, "objects that throw"),
        D_TEST_CASE(tests_vector_allocators, "allocators with a number")
    };
    static const struct dj_test_case_spec OTHERS[] =
    {
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_vector_ranges, "lists, ranges and deduction"),
    #endif
        D_TEST_CASE(tests_vector_bits, "vector<bool>"),
        D_TEST_CASE(tests_vector_companions, "erase, swap, the order")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "elements",
          "what a vector does with its elements",
          ELEMENTS,
          sizeof(ELEMENTS) / sizeof(ELEMENTS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "others",
          "bits, ranges, companions",
          OTHERS,
          sizeof(OTHERS) / sizeof(OTHERS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "vector",
        "arrays that grow",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <vector>",
                              modules,
                              1);
}
