/*******************************************************************************
* djinterp [re_std]                                    memory_resource_tests.cpp
*
*   re_std's <memory_resource>: what a resource is asked for and gives back; the
* resource that asks operator new, at every alignment, the one that has none
* and the default one; the buffer that only gives; the pools, under a random
* script, and with several threads; polymorphic_allocator, and that what a
* container's elements need comes from the container's resource, in every
* container; and uses-allocator construction. And that re_std's own allocator
* and make_shared align what asks for more than operator new gives by itself.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/memory_resource/memory_resource_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memset
#include <new>      // std::bad_alloc
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/deque/deque"                // deque
#include "../../../../inc/re_std/cpp/forward_list/forward_list"  // forward_list
#include "../../../../inc/re_std/cpp/list/list"                  // list
#include "../../../../inc/re_std/cpp/map/map"                    // map
#include "../../../../inc/re_std/cpp/memory_resource/memory_resource"  // the module
#include "../../../../inc/re_std/cpp/set/set"                    // set
#include "../../../../inc/re_std/cpp/string/string"              // string
#include "../../../../inc/re_std/cpp/vector/vector"              // vector

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <thread>       // std::thread
    #include <type_traits>  // std::is_same, std::is_copy_constructible
    // re_std
    #include "../../../../inc/re_std/cpp/memory/memory.hpp"    // make_shared
    #include "../../../../inc/re_std/cpp/tuple/tuple"          // tuple
    #include "../../../../inc/re_std/cpp/utility/utility.hpp"  // pair
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    namespace pmr = re_std::pmr;

    // LONG
    //   constant: a text that a string does not keep in itself.
    const char* const LONG = "a text that is longer than what a string holds";

    /**
     * @brief Tests how a place is aligned.
     *
     * @param[in] _place      the place.
     * @param[in] _alignment  the alignment.
     * @return whether it is so.
     */
    bool
    is_aligned(
        const void* _place,
        std::size_t _alignment
    )
    {
        return (reinterpret_cast<std::size_t>(_place) % _alignment == 0);
    }

    // noting
    //   class: a resource that notes what it is asked for, asks operator new
    // for that, and can be told that it has no more.
    class noting
        : public pmr::memory_resource
    {
    public:
        noting()
            : asked(0),
              out(0),
              last_size(0),
              last_alignment(0),
              is_empty(false)
        {}

        // asked, out
        //   member: how often it was asked, and how much of what it gave has
        // not come back.
        int         asked;
        std::size_t out;

        // last_size, last_alignment
        //   member: what it was asked for last.
        std::size_t last_size;
        std::size_t last_alignment;

        // is_empty
        //   member: whether it has no more.
        bool is_empty;

    private:
        virtual
        void*
        do_allocate(
            std::size_t _bytes,
            std::size_t _alignment
        )
        {
            if (is_empty)
            {
                throw std::bad_alloc();
            }

            void* const memory =
                pmr::new_delete_resource()->allocate(_bytes,
                                                     _alignment);

            ++asked;
            out            += _bytes;
            last_size       = _bytes;
            last_alignment  = _alignment;

            return memory;
        }

        virtual
        void
        do_deallocate(
            void*       _memory,
            std::size_t _bytes,
            std::size_t _alignment
        )
        {
            out -= _bytes;
            pmr::new_delete_resource()->deallocate(_memory,
                                                   _bytes,
                                                   _alignment);

            return;
        }

        virtual
        bool
        do_is_equal(
            const pmr::memory_resource& _other
        ) const RE_STD_NOEXCEPT
        {
            return (this == &_other);
        }
    };

    /*
    tests_resource_asked
      A resource is asked for the bytes and the alignment that are given, and is
    equal to itself.
    */
    bool
    tests_resource_asked()
    {
        noting                here;
        noting                there;
        pmr::memory_resource& resource = here;
        void* const           first    = resource.allocate(10, 2);

        D_TEST_REQUIRE( (here.last_size == 10) && (here.last_alignment == 2) );

        void* const second = resource.allocate(20);

        D_TEST_REQUIRE( (here.last_size == 20) &&
                        (here.last_alignment ==
                             re_std::internal::max_alignment::value) );
        resource.deallocate(first, 10, 2);
        D_TEST_REQUIRE(here.out == 20);
        resource.deallocate(second, 20);
        D_TEST_REQUIRE( (here.out == 0) && (here.asked == 2) );

        D_TEST_REQUIRE( (resource == here) && (!(resource != here)) );
        D_TEST_REQUIRE( (resource != there) && (!resource.is_equal(there)) );

        return true;
    }

    /*
    tests_resource_global
      The resource that asks operator new gives memory at any alignment, the
    one that has none throws, and the default one is what it is set to.
    */
    bool
    tests_resource_global()
    {
        pmr::memory_resource* const plain = pmr::new_delete_resource();
        pmr::memory_resource* const none  = pmr::null_memory_resource();
        noting                      own;

        for (std::size_t alignment = 1; alignment <= 4096; alignment *= 2)
        {
            void* const one = plain->allocate(1,
                                              alignment);
            void* const two = plain->allocate(3 * alignment + 1,
                                              alignment);

            D_TEST_REQUIRE( (is_aligned(one, alignment)) &&
                            (is_aligned(two, alignment)) );
            std::memset(two, 1, 3 * alignment + 1);
            plain->deallocate(one, 1, alignment);
            plain->deallocate(two, 3 * alignment + 1, alignment);
        }

        bool is_thrown = false;

        try
        {
            void* const memory = none->allocate(1);

            (void)memory;
        }
        catch (const std::bad_alloc&)
        {
            is_thrown = true;
        }

        D_TEST_REQUIRE(is_thrown);
        D_TEST_REQUIRE( (plain == pmr::new_delete_resource())  &&
                        (none == pmr::null_memory_resource())  &&
                        (*plain != *none) );

        D_TEST_REQUIRE(pmr::get_default_resource() == plain);
        D_TEST_REQUIRE(pmr::set_default_resource(&own) == plain);
        D_TEST_REQUIRE(pmr::get_default_resource() == &own);
        {
            const pmr::string text(LONG);

            D_TEST_REQUIRE( (text == LONG) && (own.out > text.size()) );
        }
        D_TEST_REQUIRE(own.out == 0);
        D_TEST_REQUIRE(pmr::set_default_resource(0) == &own);
        D_TEST_REQUIRE(pmr::get_default_resource() == plain);

        return true;
    }

    /*
    tests_resource_buffer
      A buffer gives one piece after the other, then asks for more and more, and
    begins anew where it is released.
    */
    bool
    tests_resource_buffer()
    {
        noting                         behind;
        char                           room[256];
        pmr::monotonic_buffer_resource buffer(room, sizeof(room), &behind);

        // from the program's own buffer, as long as that lasts
        void* const first  = buffer.allocate(100, 1);
        void* const second = buffer.allocate(8, 8);

        D_TEST_REQUIRE(first == room);
        D_TEST_REQUIRE( (is_aligned(second, 8))                     &&
                        (static_cast<char*>(second) >= room + 100)  &&
                        (static_cast<char*>(second) < room + 108) );
        D_TEST_REQUIRE(behind.asked == 0);
        buffer.deallocate(first, 100, 1);

        // and then from others, each larger
        D_TEST_REQUIRE(buffer.allocate(200, 1) != 0);
        D_TEST_REQUIRE( (behind.asked == 1) && (behind.last_size >= 512) );

        const std::size_t before = behind.last_size;

        while (behind.asked == 1)
        {
            D_TEST_REQUIRE(buffer.allocate(50, 1) != 0);
        }

        D_TEST_REQUIRE(behind.last_size > before);
        D_TEST_REQUIRE(is_aligned(buffer.allocate(5000, 512), 512));
        D_TEST_REQUIRE(behind.asked == 3);
        D_TEST_REQUIRE(buffer.allocate(1, 1) != 0);

        // where there is no more, what there was is still there
        behind.is_empty = true;

        bool is_thrown = false;

        try
        {
            void* const memory = buffer.allocate(1000000);

            (void)memory;
        }
        catch (const std::bad_alloc&)
        {
            is_thrown = true;
        }

        D_TEST_REQUIRE(is_thrown);
        D_TEST_REQUIRE(buffer.allocate(1, 1) != 0);
        behind.is_empty = false;

        buffer.release();
        D_TEST_REQUIRE(behind.out == 0);
        D_TEST_REQUIRE(buffer.allocate(1, 1) == room);
        D_TEST_REQUIRE(buffer.upstream_resource() == &behind);

        // one that is asked for a size, and two pieces of nothing
        {
            noting                         other;
            pmr::monotonic_buffer_resource sized(1000, &other);

            D_TEST_REQUIRE(other.asked == 0);
            D_TEST_REQUIRE(sized.allocate(0, 1) != sized.allocate(0, 1));
            D_TEST_REQUIRE(sized.allocate(998, 1) != 0);
            D_TEST_REQUIRE( (other.asked == 1) && (other.last_size >= 1000) );
        }

        return true;
    }

    // held
    //   struct: a piece of memory, and what is written all over it.
    struct held
    {
        unsigned char* memory;
        std::size_t    size;
        std::size_t    alignment;
        unsigned char  mark;
    };

    /**
     * @brief Takes pieces of random sizes from a resource and gives them back
     *        in a random order, each written over as long as it is held.
     *
     * @param[in,out] _resource  the resource.
     * @param[in]     _seed      what the numbers begin with.
     * @param[in]     _steps     how many steps.
     * @return whether every piece was aligned, and as it was left.
     */
    bool
    is_kept(
        pmr::memory_resource& _resource,
        unsigned long         _seed,
        int                   _steps
    )
    {
        const std::size_t HELD         = 200;
        held              pieces[HELD] = { };
        unsigned long     number       = _seed;
        bool              is_right     = true;

        for (int step = 0; step < _steps; ++step)
        {
            number = (number * 1103515245ul + 12345ul) & 0x7ffffffful;

            const unsigned long drawn = number >> 8;
            held&               piece = pieces[drawn % HELD];

            if (piece.memory != 0)
            {
                for (std::size_t i = 0; i < piece.size; ++i)
                {
                    is_right =
                        ( (is_right) && (piece.memory[i] == piece.mark) );
                }

                _resource.deallocate(piece.memory,
                                     piece.size,
                                     piece.alignment);
                piece.memory = 0;
                continue;
            }

            piece.size      = (drawn % 31 == 0) ? (drawn % 9000)
                                                : (drawn % 200);
            piece.alignment = static_cast<std::size_t>(1) << (drawn % 9);
            piece.mark      = static_cast<unsigned char>(drawn % 251);
            piece.memory    = static_cast<unsigned char*>(
                _resource.allocate(piece.size,
                                   piece.alignment));
            is_right        =
                ( (is_right) && (is_aligned(piece.memory, piece.alignment)) );
            std::memset(piece.memory,
                        piece.mark,
                        piece.size);
        }

        return is_right;
    }

    /*
    tests_resource_pools
      A pool gives what it was given back, asks for nothing before it is asked,
    and gives all of it back, whatever is still held.
    */
    bool
    tests_resource_pools()
    {
        noting behind;
        {
            pmr::unsynchronized_pool_resource pools(&behind);

            D_TEST_REQUIRE(behind.asked == 0);
            D_TEST_REQUIRE(is_kept(pools, 1, 20000));
            D_TEST_REQUIRE(behind.out > 0);
            pools.release();
            D_TEST_REQUIRE(behind.out == 0);
            D_TEST_REQUIRE(is_kept(pools, 2, 2000));

            // what was given back is given again
            void* const       piece = pools.allocate(24, 8);
            const int         asked = behind.asked;

            pools.deallocate(piece, 24, 8);
            D_TEST_REQUIRE(pools.allocate(30, 2) == piece);
            D_TEST_REQUIRE(behind.asked == asked);
        }
        D_TEST_REQUIRE(behind.out == 0);

        // the options, and what is too large for the pools
        pmr::pool_options options;

        options.max_blocks_per_chunk        = 1;
        options.largest_required_pool_block = 100;
        {
            pmr::synchronized_pool_resource pools(options, &behind);

            D_TEST_REQUIRE(pools.options().max_blocks_per_chunk == 1);
            D_TEST_REQUIRE(pools.options().largest_required_pool_block == 128);
            D_TEST_REQUIRE(pools.upstream_resource() == &behind);

            void* const       large = pools.allocate(129);
            const std::size_t out   = behind.out;

            pools.deallocate(large, 129);
            D_TEST_REQUIRE(behind.out < out);
            D_TEST_REQUIRE(is_kept(pools, 3, 5000));
        }
        D_TEST_REQUIRE(behind.out == 0);

        const pmr::unsynchronized_pool_resource settled;

        D_TEST_REQUIRE( (settled.options().max_blocks_per_chunk > 0) &&
                        (settled.options().largest_required_pool_block > 0) );

        return true;
    }

    // strings
    //   type: strings that ask a resource, as every level can say it.
    typedef re_std::vector<pmr::string,
                           pmr::polymorphic_allocator<pmr::string> > strings;

    // refusing
    //   struct: an object whose constructor throws.
    struct refusing
    {
        explicit refusing(int)
        {
            throw 1;
        }
    };

    /*
    tests_resource_allocator
      An allocator gives what its resource has, says how it is to be aligned,
    refuses what no count can be, and makes objects.
    */
    bool
    tests_resource_allocator()
    {
        noting                              here;
        pmr::polymorphic_allocator<double>  numbers(&here);
        pmr::polymorphic_allocator<char>    letters(numbers);
        double* const                       three = numbers.allocate(3);

        D_TEST_REQUIRE( (here.last_size == 3 * sizeof(double)) &&
                        (here.last_alignment ==
                             re_std::alignment_of<double>::value) );
        numbers.deallocate(three, 3);
        D_TEST_REQUIRE( (letters.resource() == &here) && (here.out == 0) );
        D_TEST_REQUIRE( (letters == numbers) && (!(letters != numbers)) );
        D_TEST_REQUIRE( (numbers == &here) &&
                        (numbers != pmr::new_delete_resource()) );
        D_TEST_REQUIRE(
            numbers.select_on_container_copy_construction().resource() ==
            pmr::get_default_resource());

        bool is_refused = false;

        try
        {
            numbers.deallocate(
                numbers.allocate(static_cast<std::size_t>(-1) / 2), 1);
        }
        catch (const re_std::bad_array_new_length&)
        {
            is_refused = true;
        }

        D_TEST_REQUIRE( (is_refused) && (here.asked == 1) );

        // bytes and objects
        pmr::polymorphic_allocator<> any(&here);
        void* const                  bytes = any.allocate_bytes(7, 1);

        D_TEST_REQUIRE( (here.last_size == 7) && (here.last_alignment == 1) );
        any.deallocate_bytes(bytes, 7, 1);

        pmr::string* const text = any.new_object<pmr::string>(LONG);

        D_TEST_REQUIRE( (*text == LONG) &&
                        (text->get_allocator().resource() == &here) );
        any.delete_object(text);
        D_TEST_REQUIRE(here.out == 0);

        bool is_thrown = false;

        try
        {
            any.delete_object(any.new_object<refusing>(1));
        }
        catch (int)
        {
            is_thrown = true;
        }

        D_TEST_REQUIRE( (is_thrown) && (here.out == 0) );

        return true;
    }

    /*
    tests_resource_containers
      What the elements of a container need comes from its resource; a copy asks
    the default one, and what is assigned to keeps its own.
    */
    bool
    tests_resource_containers()
    {
        noting here;
        noting there;
        {
            pmr::polymorphic_allocator<pmr::string> asks_here(&here);
            pmr::polymorphic_allocator<pmr::string> asks_there(&there);
            strings                                 texts(asks_here);
            strings                                 others(asks_there);

            texts.push_back(LONG);
            texts.push_back(pmr::string(LONG));
            D_TEST_REQUIRE( (texts[0].get_allocator().resource() == &here) &&
                            (texts[1].get_allocator().resource() == &here) );

            const strings copy(texts);

            D_TEST_REQUIRE( (copy.get_allocator().resource() ==
                                 pmr::get_default_resource()) &&
                            (copy[0].get_allocator().resource() ==
                                 pmr::get_default_resource()) );
            others = texts;
            D_TEST_REQUIRE( (others.size() == 2) && (others[1] == LONG) );
            D_TEST_REQUIRE( (others.get_allocator().resource() == &there) &&
                            (others[1].get_allocator().resource() == &there) );

            const strings again(texts, asks_there);

            D_TEST_REQUIRE(again[1].get_allocator().resource() == &there);
        }
        D_TEST_REQUIRE( (here.out == 0) && (there.out == 0) );

        // a container of nodes in a buffer
        char                           room[4096];
        pmr::monotonic_buffer_resource buffer(room,
                                              sizeof(room),
                                              pmr::null_memory_resource());
        typedef re_std::pair<const int, long> entry;

        re_std::map<int,
                    long,
                    re_std::less<int>,
                    pmr::polymorphic_allocator<entry> >
            squares((pmr::polymorphic_allocator<entry>(&buffer)));

        for (int i = 0; i < 20; ++i)
        {
            squares[i] = i * i;
        }

        D_TEST_REQUIRE( (squares.size() == 20) && (squares[19] == 361) );

        return true;
    }

    // wide
    //   struct: something that is to begin where a cache line does.
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        struct alignas(64) wide
        {
            char bytes[64];
        };
    #elif defined(__GNUC__)
        struct wide
        {
            char bytes[64];
        } __attribute__((aligned(64)));
    #else
        struct wide
        {
            char bytes[64];
        };
    #endif

    /*
    tests_resource_aligned
      re_std's allocator gives an object that asks for more than operator new
    does by itself a place that is aligned, and so do make_shared and
    allocate_shared.
    */
    bool
    tests_resource_aligned()
    {
        const std::size_t alignment = re_std::alignment_of<wide>::value;

        for (std::size_t count = 1; count < 9; ++count)
        {
            const re_std::vector<wide> plain(count);

            D_TEST_REQUIRE(is_aligned(plain.data(), alignment));

            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                const auto one  = re_std::make_shared<wide>();
                const auto many = re_std::make_shared<wide[]>(count);
                const auto some =
                    re_std::allocate_shared<wide[]>(re_std::allocator<char>(),
                                                    count);

                D_TEST_REQUIRE( (is_aligned(one.get(), alignment))   &&
                                (is_aligned(many.get(), alignment))  &&
                                (is_aligned(some.get(), alignment)) );
            #endif
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // from a buffer that begins at an odd place
            alignas(64) char               room[1024];
            pmr::monotonic_buffer_resource buffer(room + 1,
                                                  sizeof(room) - 1);
            const auto                     numbers =
                re_std::allocate_shared<double[]>(
                    pmr::polymorphic_allocator<>(&buffer),
                    3);

            D_TEST_REQUIRE(is_aligned(numbers.get(), alignof(double)));

            // and no array is made that is larger than there can be
            bool is_refused = false;

            try
            {
                re_std::make_shared<wide[]>(static_cast<std::size_t>(-1) / 32);
            }
            catch (const re_std::bad_array_new_length&)
            {
                is_refused = true;
            }

            D_TEST_REQUIRE(is_refused);
        #endif

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tests whether something asks a resource.
     *
     * @param[in] _it        what has an allocator.
     * @param[in] _resource  the resource.
     * @return whether.
     */
    template<typename Type>
    bool
    asks(
        const Type&                 _it,
        const pmr::memory_resource& _resource
    )
    {
        return (_it.get_allocator().resource() == &_resource);
    }

    /*
    tests_resource_nested
      The names of the containers, and that the resource goes on into whatever
    is in them: into a pair in a map, and a tuple in a vector.
    */
    bool
    tests_resource_nested()
    {
        typedef pmr::map<pmr::string,
                         re_std::pair<pmr::string, pmr::vector<int> > > Table;
        typedef re_std::tuple<int, pmr::string, pmr::list<int> >        Row;

        noting here;
        {
            pmr::vector<Table> tables(&here);

            tables.emplace_back();
            tables[0].emplace(LONG,
                              re_std::make_pair(LONG,
                                                pmr::vector<int>{ 1, 2 }));

            const auto& entry = *tables[0].begin();

            D_TEST_REQUIRE( (asks(tables[0], here))           &&
                            (asks(entry.first, here))         &&
                            (asks(entry.second.first, here))  &&
                            (asks(entry.second.second, here)) );
            D_TEST_REQUIRE( (entry.first == LONG) &&
                            (entry.second.second.size() == 2) );

            pmr::vector<Row> rows(&here);

            rows.emplace_back(1, LONG, pmr::list<int>{ 3 });
            rows.emplace_back();
            D_TEST_REQUIRE( (asks(re_std::get<1>(rows[0]), here))  &&
                            (asks(re_std::get<2>(rows[0]), here))  &&
                            (asks(re_std::get<1>(rows[1]), here)) );
            D_TEST_REQUIRE(re_std::get<2>(rows[0]).front() == 3);

            pmr::deque<pmr::u16string>   first(1, u"deque", &here);
            pmr::list<pmr::string>       second({ "a", "list" }, &here);
            pmr::forward_list<pmr::u32string> third(&here);
            pmr::set<pmr::string>        fourth({ "b", "set" }, &here);
            pmr::multiset<pmr::wstring>  fifth(&here);
            pmr::multimap<pmr::string, pmr::basic_string<char> > sixth(&here);

            third.push_front(U"forward");
            fifth.insert(L"multiset");
            sixth.emplace("many", "maps");
            D_TEST_REQUIRE( (asks(first.front(), here))    &&
                            (asks(second.back(), here))    &&
                            (asks(third.front(), here))    &&
                            (asks(*fourth.begin(), here))  &&
                            (asks(*fifth.begin(), here))   &&
                            (asks(sixth.begin()->second, here)) );

            // what moves into a container of another resource is copied there
            noting                   there;
            pmr::vector<pmr::string> source({ LONG }, &there);
            pmr::vector<pmr::string> target(&here);

            target = re_std::move(source);
            D_TEST_REQUIRE( (asks(target[0], here)) && (target[0] == LONG) );
        }
        D_TEST_REQUIRE(here.out == 0);

        D_TEST_REQUIRE((!std::is_copy_constructible<
            pmr::unsynchronized_pool_resource>::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<
            pmr::polymorphic_allocator<int> >::value));

        return true;
    }

    // before, after
    //   struct: a number that takes an allocator before its value, and one that
    // takes it after.
    struct before
    {
        typedef pmr::polymorphic_allocator<> allocator_type;

        int                   value;
        pmr::memory_resource* resource;

        explicit before(
            int _value = 0
        )
            : value(_value),
              resource(nullptr)
        {}

        before(
            re_std::allocator_arg_t,
            const allocator_type& _allocator,
            int                   _value = 0
        )
            : value(_value),
              resource(_allocator.resource())
        {}
    };

    struct after
    {
        typedef pmr::polymorphic_allocator<> allocator_type;

        int                   value;
        pmr::memory_resource* resource;

        explicit after(
            int _value
        )
            : value(_value),
              resource(nullptr)
        {}

        after(
            int                   _value,
            const allocator_type& _allocator
        )
            : value(_value),
              resource(_allocator.resource())
        {}

        // twenty
        //   struct: something that turns into a pair of the two.
        struct twenty
        {
            operator re_std::pair<before, after>() const
            {
                return re_std::pair<before, after>(before(20), after(21));
            }
        };

        after(
            const after&          _other,
            const allocator_type& _allocator
        )
            : value(_other.value),
              resource(_allocator.resource())
        {}
    };

    /*
    tests_resource_construction
      What an object is made of where it is to have an allocator, for one that
    takes none, one that takes it first or last, and a pair of them.
    */
    bool
    tests_resource_construction()
    {
        typedef pmr::polymorphic_allocator<> Asks;
        typedef re_std::pair<before, after>  Both;

        noting     here;
        const Asks allocator(&here);
        int        number = 1;

        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::uses_allocator_construction_args<int>(allocator,
                                                                   number)),
            re_std::tuple<int&> >::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::uses_allocator_construction_args<before>(allocator,
                                                                      2)),
            re_std::tuple<re_std::allocator_arg_t,
                          const Asks&,
                          int&&> >::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::uses_allocator_construction_args<after>(allocator,
                                                                     2)),
            re_std::tuple<int&&, const Asks&> >::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(re_std::uses_allocator_construction_args<Both>(allocator,
                                                                    3,
                                                                    number)),
            re_std::tuple<
                re_std::piecewise_construct_t,
                re_std::tuple<re_std::allocator_arg_t, const Asks&, int&&>,
                re_std::tuple<int&, const Asks&> > >::value));

        // of two values, of a pair, of two tuples, and of what stands for one
        const Both first(
            re_std::make_obj_using_allocator<Both>(allocator, 4, 5));
        const Both second(
            re_std::make_obj_using_allocator<Both>(
                allocator,
                re_std::pair<int, int>(6, 7)));
        const Both third(
            re_std::make_obj_using_allocator<Both>(
                allocator,
                re_std::piecewise_construct,
                re_std::tuple<>(),
                re_std::forward_as_tuple(8)));
        const Both fourth(
            re_std::make_obj_using_allocator<Both>(
                allocator,
                re_std::make_tuple(9, 10)));

        D_TEST_REQUIRE( (first.first.value == 4)         &&
                        (first.first.resource == &here)  &&
                        (first.second.value == 5)        &&
                        (first.second.resource == &here) );
        D_TEST_REQUIRE( (second.first.value == 6)   &&
                        (second.second.value == 7)  &&
                        (second.second.resource == &here) );
        D_TEST_REQUIRE( (third.first.value == 0)         &&
                        (third.first.resource == &here)  &&
                        (third.second.value == 8) );
        D_TEST_REQUIRE( (fourth.first.value == 9)    &&
                        (fourth.second.value == 10)  &&
                        (fourth.second.resource == &here) );

        // in room that is there
        alignas(after) char room[sizeof(after)];
        after* const        made =
            re_std::uninitialized_construct_using_allocator(
                reinterpret_cast<after*>(room),
                allocator,
                11);

        D_TEST_REQUIRE( (made->value == 11) && (made->resource == &here) );

        return true;
    }

    /*
    tests_resource_threads
      Several threads ask one resource at once, and each keeps what it was
    given.
    */
    bool
    tests_resource_threads()
    {
        noting behind;
        bool   is_right[4] = { false, false, false, false };
        {
            pmr::synchronized_pool_resource pools(&behind);
            std::thread                     threads[4];

            for (int i = 0; i < 4; ++i)
            {
                const unsigned long seed = static_cast<unsigned long>(i + 10);

                threads[i] = std::thread(
                    [&pools, &is_right, i, seed]()
                    {
                        is_right[i] = is_kept(pools,
                                              seed,
                                              10000);

                        return;
                    });
            }

            for (std::thread& thread : threads)
            {
                thread.join();
            }
        }
        D_TEST_REQUIRE( (is_right[0]) && (is_right[1]) &&
                        (is_right[2]) && (is_right[3]) );
        D_TEST_REQUIRE(behind.out == 0);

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

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_resource_asked, "what a resource is asked for"),
        D_TEST_CASE(tests_resource_global, "operator new, none, the default"),
        D_TEST_CASE(tests_resource_buffer, "a buffer that only gives"),
        D_TEST_CASE(tests_resource_pools, "pools of blocks"),
        D_TEST_CASE(tests_resource_allocator, "an allocator that asks one"),
        D_TEST_CASE(tests_resource_containers, "a container's elements"),
        D_TEST_CASE(tests_resource_aligned, "objects aligned to 64")
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        D_TEST_CASE(tests_resource_nested, "containers in containers"),
        D_TEST_CASE(tests_resource_construction, "made with an allocator"),
        D_TEST_CASE(tests_resource_threads, "pools for several threads")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "memory_resource",
          "where memory comes from",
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
        "memory_resource",
        "where memory comes from",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's memory_resource",
                              modules,
                              1);
}
