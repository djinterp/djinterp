/*******************************************************************************
* djinterp [re_std]                                          generator_tests.cpp
*
*   re_std's generator: what its coroutine yields, one after another and no
* sooner than it is asked for; generators inside of generators, and as deep as
* one likes; ranges whose elements are yielded each for itself; what a coroutine
* throws, and who gets it; where the coroutine's state is kept, by an allocator
* of the program's or by a memory resource; and what is left when a generator is
* moved, or let go before it is through.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/generator/generator_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <memory>     // std::allocator
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/generator/generator"  // tested here
#include "../../../../inc/re_std/cpp/memory_resource/memory_resource"  // pmr
#include "../../../../inc/re_std/cpp/ranges/ranges"        // the views


// GCC takes the operator new of a generator's coroutine for one that does not
// go with its operator delete, as it does std's
#if ( defined(__GNUC__) && !defined(__clang__) )
    #pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif

NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::generator;
    using re_std::ranges::elements_of;

    // joined
    //   function: the elements of a range, as one text.
    template<typename Range>
    std::string
    joined(
        Range&& _range
    )
    {
        std::string out;
        for (auto&& element : _range)
        {
            if constexpr (std::is_convertible_v<decltype(element), std::string>)
            {
                out += element;
            }
            else
            {
                out += std::to_string(element);
            }
            out += ' ';
        }

        return out;
    }

    // up_to
    //   function: the numbers from 0 on, that many.
    generator<int>
    up_to(
        int _count
    )
    {
        for (int i = 0; i < _count; ++i)
        {
            co_yield i;
        }
    }

    // endless
    //   function: the numbers from 0 on; _made counts those that were made.
    generator<int>
    endless(
        int& _made
    )
    {
        for (int i = 0; ; ++i)
        {
            ++_made;
            co_yield i;
        }
    }

    // words
    //   function: strings, one of a variable, one of a temporary and one of a
    // literal.
    generator<std::string>
    words(
        std::string& _left
    )
    {
        std::string one("one");
        co_yield one;
        _left = one;
        co_yield std::string("two");
        co_yield "three";
    }

    /*
    tests_generator_yields
      What is yielded, in order, and no sooner than it is asked for.
    */
    bool
    tests_generator_yields()
    {
        D_TEST_REQUIRE(joined(up_to(4)) == "0 1 2 3 ");
        D_TEST_REQUIRE(joined(up_to(0)).empty());

        int  made = 0;
        auto all  = endless(made);
        D_TEST_REQUIRE(made == 0);
        auto it = all.begin();
        D_TEST_REQUIRE(made == 1);
        D_TEST_REQUIRE(*it == 0);
        ++it;
        D_TEST_REQUIRE(*it == 1);
        D_TEST_REQUIRE(made == 2);
        D_TEST_REQUIRE(it != re_std::default_sentinel);

        // a range as any other that is read once
        made = 0;
        D_TEST_REQUIRE(joined(endless(made)
                                  | re_std::views::filter([](int _x)
                                    {
                                        return (_x % 2) == 1;
                                    })
                                  | re_std::views::transform([](int _x)
                                    {
                                        return _x * _x;
                                    })
                                  | re_std::views::take(3)) == "1 9 25 ");
        D_TEST_REQUIRE(joined(re_std::views::zip(up_to(9), up_to(2))
                                  | re_std::views::elements<1>) == "0 1 ");

        // a variable that is yielded is copied, so that it is left as it was
        std::string left;
        D_TEST_REQUIRE(joined(words(left)) == "one two three ");
        D_TEST_REQUIRE(left == "one");

        // what is yielded of a temporary can be moved from
        std::vector<std::string> kept;
        for (std::string&& word : words(left))
        {
            kept.push_back(re_std::move(word));
        }
        D_TEST_REQUIRE(kept.size() == 3u);
        D_TEST_REQUIRE(kept[0] == "one");
        D_TEST_REQUIRE(left == "one");

        return true;
    }

    // node
    //   fixture: a tree of numbers.
    struct node
    {
        int         number;
        const node* left;
        const node* right;
    };

    // in_order
    //   function: the numbers of a tree, those to the left first.
    generator<const int&>
    in_order(
        const node* _node
    )
    {
        if (_node != nullptr)
        {
            co_yield elements_of(in_order(_node->left));
            co_yield _node->number;
            co_yield elements_of(in_order(_node->right));
        }
    }

    // down_from
    //   function: a number, and those below it, each of a generator of its own.
    generator<int>
    down_from(
        int _number
    )
    {
        co_yield _number;
        if (_number != 0)
        {
            co_yield elements_of(down_from(_number - 1));
        }
    }

    // of_ranges
    //   function: the elements of ranges that are no generators, and of one
    // that is a variable.
    generator<int, int>
    of_ranges()
    {
        std::vector<int> v = { 4, 5 };
        co_yield elements_of(v);
        const int a[] = { 6, 7 };
        co_yield elements_of(a);
        co_yield elements_of(re_std::views::iota(8, 10));
        co_yield 0;
    }

    /*
    tests_generator_nested
      Generators that yield what others do.
    */
    bool
    tests_generator_nested()
    {
        const node one   = { 1, nullptr, nullptr };
        const node three = { 3, nullptr, nullptr };
        const node two   = { 2, &one, &three };
        const node five  = { 5, nullptr, nullptr };
        const node four  = { 4, &two, &five };
        D_TEST_REQUIRE(joined(in_order(&four)) == "1 2 3 4 5 ");
        D_TEST_REQUIRE(joined(in_order(nullptr)).empty());

        // what it gives is the number itself
        D_TEST_REQUIRE(&*in_order(&one).begin() == &one.number);

        D_TEST_REQUIRE(joined(of_ranges()) == "4 5 6 7 8 9 0 ");

        // one step takes no longer the deeper it is
        long sum = 0;
        for (int number : down_from(3000))
        {
            sum += number;
        }
        D_TEST_REQUIRE(sum == ((3000l * 3001l) / 2l));

        return true;
    }

#if RE_STD_HAS_EXCEPTIONS

    // throws_after
    //   function: some numbers, and then an exception.
    generator<int>
    throws_after(
        int _count
    )
    {
        for (int i = 0; i < _count; ++i)
        {
            co_yield i;
        }

        throw std::runtime_error("no more");
    }

    // catches
    //   function: the numbers of one that throws, and another in its place.
    generator<int>
    catches()
    {
        bool caught = false;
        try
        {
            co_yield elements_of(throws_after(2));
        }
        catch (const std::runtime_error&)
        {
            caught = true;
        }
        co_yield (caught ? 7 : 8);
    }

    // passes_on
    //   function: the numbers of one that throws, without a try.
    generator<int>
    passes_on()
    {
        co_yield 9;
        co_yield elements_of(throws_after(1));
    }

    /*
    tests_generator_throws
      What a coroutine throws reaches the one that asked for the next element.
    */
    bool
    tests_generator_throws()
    {
        const auto until = [](generator<int> _numbers, int& _seen)
        {
            try
            {
                for (int number : _numbers)
                {
                    _seen = _seen * 10 + number;
                }
            }
            catch (const std::runtime_error&)
            {
                return true;
            }

            return false;
        };

        int seen = 0;
        D_TEST_REQUIRE(until(throws_after(0), seen));
        D_TEST_REQUIRE(seen == 0);
        seen = 1;
        D_TEST_REQUIRE(until(throws_after(3), seen));
        D_TEST_REQUIRE(seen == 1012);
        seen = 1;
        D_TEST_REQUIRE(!until(catches(), seen));
        D_TEST_REQUIRE(seen == 1017);
        seen = 1;
        D_TEST_REQUIRE(until(passes_on(), seen));
        D_TEST_REQUIRE(seen == 190);

        return true;
    }

#endif  // RE_STD_HAS_EXCEPTIONS

    // counted_resource
    //   fixture: a memory resource that counts what is out.
    class counted_resource
        : public re_std::pmr::memory_resource
    {
    public:
        long blocks = 0;
        long bytes  = 0;

    private:
        void*
        do_allocate(
            std::size_t _bytes,
            std::size_t
        ) override
        {
            ++blocks;
            bytes += static_cast<long>(_bytes);

            return ::operator new(_bytes);
        }

        void
        do_deallocate(
            void*       _at,
            std::size_t _bytes,
            std::size_t
        ) override
        {
            --blocks;
            bytes -= static_cast<long>(_bytes);
            ::operator delete(_at);

            return;
        }

        bool
        do_is_equal(
            const re_std::pmr::memory_resource& _other
        ) const noexcept override
        {
            return (this == &_other);
        }
    };

    // kept_there
    //   function: numbers, of a coroutine whose state is kept where it is told.
    re_std::pmr::generator<int>
    kept_there(
        re_std::allocator_arg_t,
        re_std::pmr::polymorphic_allocator<>,
        int _count
    )
    {
        for (int i = 0; i < _count; ++i)
        {
            co_yield i;
        }
    }

    // kept_anywhere
    //   function: the same of a generator that does not say of which kind the
    // allocator is.
    template<typename Allocator>
    generator<int>
    kept_anywhere(
        re_std::allocator_arg_t,
        Allocator,
        int _count
    )
    {
        for (int i = 0; i < _count; ++i)
        {
            co_yield i;
        }
    }

    // holder
    //   fixture: an object whose member is a coroutine.
    struct holder
    {
        int number;

        generator<int>
        twice(
            re_std::allocator_arg_t,
            re_std::pmr::polymorphic_allocator<>
        ) const
        {
            co_yield number;
            co_yield number;
        }
    };

    /*
    tests_generator_allocates
      Where the state of a coroutine is kept, and that it is given back.
    */
    bool
    tests_generator_allocates()
    {
        // called through pointers that a compiler cannot see through: where it
        // sees the whole life of a coroutine it may keep the state itself
        auto* volatile there = &kept_there;
        auto* volatile where = &kept_anywhere<
            re_std::pmr::polymorphic_allocator<int> >;

        counted_resource room;
        {
            auto numbers = there(re_std::allocator_arg, &room, 3);
            D_TEST_REQUIRE(room.blocks == 1);
            D_TEST_REQUIRE(room.bytes > 0);
            D_TEST_REQUIRE(joined(numbers) == "0 1 2 ");
        }
        D_TEST_REQUIRE(room.blocks == 0);
        D_TEST_REQUIRE(room.bytes == 0);
        {
            auto numbers = where(re_std::allocator_arg, &room, 2);
            D_TEST_REQUIRE(room.blocks == 1);
            D_TEST_REQUIRE(joined(numbers) == "0 1 ");
        }
        D_TEST_REQUIRE(room.blocks == 0);
        D_TEST_REQUIRE(room.bytes == 0);

        // a member function's, and one whose allocator has nothing to remember
        const holder nine = { 9 };
        D_TEST_REQUIRE(joined(nine.twice(re_std::allocator_arg, &room)) ==
                       "9 9 ");
        D_TEST_REQUIRE(room.blocks == 0);
        D_TEST_REQUIRE(joined(kept_anywhere(re_std::allocator_arg,
                                            std::allocator<char>(),
                                            3)) == "0 1 2 ");

        return true;
    }

    // leaves
    //   fixture: counts those that are alive.
    struct leaves
    {
        int& alive;

        explicit
        leaves(
            int& _alive
        )
            : alive(_alive)
        {
            ++alive;
        }

        leaves(
            const leaves&
        ) = delete;

        leaves& operator=(
            const leaves&
        ) = delete;

        ~leaves()
        {
            --alive;
        }
    };

    // with_locals
    //   function: numbers, of a coroutine that has a local that is alive.
    generator<int>
    with_locals(
        int& _alive,
        int  _count
    )
    {
        const leaves local(_alive);
        for (int i = 0; i < _count; ++i)
        {
            const leaves inner(_alive);
            co_yield _alive;
        }
    }

    /*
    tests_generator_lets_go
      A generator that is moved, or let go before it is through.
    */
    bool
    tests_generator_lets_go()
    {
        int alive = 0;
        {
            // never asked, so its body never began
            const auto unused = with_locals(alive, 3);
            D_TEST_REQUIRE(alive == 0);
        }
        {
            auto some = with_locals(alive, 3);
            auto it   = some.begin();
            D_TEST_REQUIRE(*it == 2);
            ++it;
            D_TEST_REQUIRE(alive == 2);
        }
        D_TEST_REQUIRE(alive == 0);

        auto first  = with_locals(alive, 5);
        auto second = with_locals(alive, 5);
        (void)*first.begin();
        (void)*second.begin();
        D_TEST_REQUIRE(alive == 4);
        first = re_std::move(second);
        D_TEST_REQUIRE(alive == 2);
        auto third = re_std::move(first);
        D_TEST_REQUIRE(alive == 2);
        third = with_locals(alive, 0);
        D_TEST_REQUIRE(alive == 0);

        return true;
    }

    /*
    tests_generator_types
      What it is, and what its elements are.
    */
    bool
    tests_generator_types()
    {
        using re_std::is_same;
        namespace ranges = re_std::ranges;

        // by its first parameter, and by the second where that says what the
        // elements are
        static_assert(is_same<ranges::range_reference_t<generator<int> >,
                              int&&>::value, "a temporary");
        static_assert(is_same<ranges::range_reference_t<generator<int&> >,
                              int&>::value, "a variable");
        static_assert(is_same<ranges::range_value_t<generator<int&> >,
                              int>::value, "without the reference");
        static_assert(is_same<ranges::range_reference_t<generator<int, long> >,
                              int>::value, "as it says");
        static_assert(is_same<ranges::range_value_t<generator<int, long> >,
                              long>::value, "and the other");
        static_assert(is_same<generator<int>::yielded, int&&>::value,
                      "what is yielded");
        static_assert(is_same<generator<int, int>::yielded,
                              const int&>::value, "or taken as a const one");

        static_assert(re_std::input_range<generator<int> >::value,
                      "a range");
        static_assert(!re_std::forward_range<generator<int> >::value,
                      "read once");
        static_assert(re_std::view<generator<int> >::value, "a view");
        static_assert(!re_std::is_copy_constructible<generator<int> >::value,
                      "not copied");

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_generator_yields, "what is yielded, and when"),
        D_TEST_CASE(tests_generator_nested, "generators in generators")
    #if RE_STD_HAS_EXCEPTIONS
        ,
        D_TEST_CASE(tests_generator_throws, "what is thrown")
    #endif
        ,
        D_TEST_CASE(tests_generator_allocates, "where the state is kept"),
        D_TEST_CASE(tests_generator_lets_go, "moved, and let go"),
        D_TEST_CASE(tests_generator_types, "the types")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "generator",
          "coroutines that are ranges",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "generator",
        "coroutines that are ranges",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's generator",
                              modules,
                              1);
}
