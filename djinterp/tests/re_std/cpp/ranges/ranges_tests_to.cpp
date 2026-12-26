/*******************************************************************************
* djinterp [re_std]                                          ranges_tests_to.cpp
*
*   re_std::ranges::to: which of a container's constructors it takes, and in
* what order; containers of re_std's and of std's from ranges of either; what is
* deduced from the name of a container alone; ranges of ranges; pipes, and the
* arguments that a closure keeps. And, where the compiler has it, std's own
* ranges::to beside it.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests_to.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
#include <cstddef>       // std::size_t
#include <deque>         // std::deque
#include <forward_list>  // std::forward_list
#include <functional>    // std::greater
#include <list>          // std::list
#include <map>           // std::map
#include <memory>        // std::allocator, std::unique_ptr
#include <set>           // std::set
#include <sstream>       // std::istringstream
#include <string>        // std::string
#include <type_traits>   // std::is_same
#include <utility>       // std::declval, std::move, std::pair
#include <vector>        // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/ranges/ranges"  // tested here
#include "../../../../inc/re_std/cpp/string/string"  // a container of re_std's
#include "../../../../inc/re_std/cpp/vector/vector"  // another

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <ranges>       // std::views
    #include <string_view>  // std::string_view
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    namespace ranges = re_std::ranges;

    // made
    //   enum: how a container came to its elements.
    enum made
    {
        by_nothing,
        by_range,
        by_tag,
        by_ends,
        by_emplace_back,
        by_push_back,
        by_emplace_hint,
        by_insert
    };

    // record
    //   struct: what every container here keeps: how it was made, of how many,
    // with what argument, and whether room was asked for.
    struct record
    {
        made        how;
        std::size_t count;
        int         extra;
        std::size_t room;

        record()
            : how(by_nothing),
              count(0),
              extra(0),
              room(0)
        {}
    };

    // from_all
    //   struct: takes a range, behind the tag or without it, and two ends.
    struct from_all : record
    {
        from_all()
        {}

        template<typename Range>
        explicit from_all(
            const Range& _range,
            int          _extra = 0
        )
        {
            how   = by_range;
            count = _range.size();
            extra = _extra;
        }

        template<typename Range>
        from_all(
            re_std::from_range_t,
            const Range&,
            int = 0
        )
        {
            how = by_tag;
        }
    };

    // from_tag
    //   struct: takes a range behind the tag, and two ends.
    struct from_tag : record
    {
        template<typename Range>
        from_tag(
            re_std::from_range_t,
            const Range& _range,
            int          _extra = 0
        )
        {
            how   = by_tag;
            count = _range.size();
            extra = _extra;
        }

        template<typename Iterator>
        from_tag(
            Iterator,
            Iterator,
            int = 0
        )
        {
            how = by_ends;
        }
    };

    // from_ends
    //   struct: takes two ends, or one element after another.
    struct from_ends : record
    {
        from_ends()
        {}

        template<typename Iterator>
        from_ends(
            Iterator _first,
            Iterator _last,
            int      _extra = 0
        )
        {
            how   = by_ends;
            extra = _extra;
            for (; _first != _last; ++_first)
            {
                ++count;
            }
        }

        void push_back(
            int
        )
        {
            how = by_push_back;
        }
    };

    // taking
    //   struct: takes one element after another, by what it is asked to have.
    template<made Way>
    struct taking;

    // taking<by_emplace_back>
    //   struct: has emplace_back, push_back and room.
    template<>
    struct taking<by_emplace_back> : record
    {
        taking()
        {}

        explicit taking(
            int _extra
        )
        {
            extra = _extra;
        }

        template<typename Element>
        int emplace_back(
            Element&&
        )
        {
            how = by_emplace_back;

            return static_cast<int>(++count);
        }

        void push_back(
            int
        )
        {
            how = by_push_back;
        }

        void reserve(
            std::size_t _room
        )
        {
            room = _room;
        }

        // what makes it a range that can be asked for room
        const int* begin() const
        {
            return RE_STD_NULLPTR;
        }

        const int* end() const
        {
            return RE_STD_NULLPTR;
        }

        std::size_t size() const
        {
            return count;
        }

        std::size_t capacity() const
        {
            return room;
        }

        std::size_t max_size() const
        {
            return 1000;
        }
    };

    // taking<by_push_back>
    //   struct: has push_back, emplace_hint and insert, and a reserve that no
    // capacity() goes with.
    template<>
    struct taking<by_push_back> : record
    {
        void push_back(
            int
        )
        {
            how = by_push_back;
            ++count;
        }

        int emplace_hint(
            int,
            int
        )
        {
            how = by_emplace_hint;

            return 0;
        }

        void reserve(
            std::size_t _room
        )
        {
            room = _room;
        }

        int end()
        {
            return 0;
        }
    };

    // taking<by_emplace_hint>
    //   struct: has emplace_hint and insert, and an emplace like a set's.
    template<>
    struct taking<by_emplace_hint> : record
    {
        int emplace_hint(
            int,
            int
        )
        {
            how = by_emplace_hint;

            return static_cast<int>(++count);
        }

        template<typename... Args>
        void emplace(
            Args&&...
        )
        {
            how = by_nothing;
        }

        int insert(
            int,
            int
        )
        {
            how = by_insert;

            return 0;
        }

        int end()
        {
            return 0;
        }
    };

    // taking<by_insert>
    //   struct: has insert alone.
    template<>
    struct taking<by_insert> : record
    {
        int insert(
            int,
            int
        )
        {
            how = by_insert;

            return static_cast<int>(++count);
        }

        int end()
        {
            return 0;
        }
    };

    // doubled
    //   struct: gives twice what it is given.
    struct doubled
    {
        RE_STD_CONSTEXPR
        int operator()(
            int _value
        ) const
        {
            return (2 * _value);
        }
    };

    // the types that a name alone stands for
    typedef std::list<int>&                          a_list;
    typedef std::vector<std::pair<const int, char> > some_pairs;
    static_assert(std::is_same<
                      decltype(ranges::to<re_std::vector>(
                          std::declval<a_list>())),
                      re_std::vector<int> >::value,
                  "a vector of the elements");
    static_assert(std::is_same<
                      decltype(ranges::to<std::set>(std::declval<a_list>())),
                      std::set<int> >::value,
                  "a set of them");
    static_assert(std::is_same<
                      decltype(std::declval<a_list>() |
                               ranges::to<std::deque>()),
                      std::deque<int> >::value,
                  "at the end of a pipe");
    static_assert(std::is_same<
                      decltype(ranges::to<std::map>(
                          std::declval<some_pairs>())),
                      std::map<int, char> >::value,
                  "a map of pairs");
    static_assert(std::is_same<
                      decltype(ranges::to<re_std::basic_string>(
                          std::declval<std::vector<char>&>())),
                      re_std::string>::value,
                  "a string of characters");

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        static_assert(std::is_same<
                          decltype(ranges::to<std::set>(
                              std::declval<a_list>(),
                              std::greater<int>())),
                          std::set<int, std::greater<int> > >::value,
                      "with an order");
    #endif

    #if RE_STD_LANG_IS_CPP14_OR_HIGHER
        // held
        //   struct: a container that a constant expression can make.
        struct held
        {
            int         values[8];
            std::size_t count;

            constexpr held()
                : values(),
                  count(0)
            {}

            constexpr void push_back(
                int _value
            )
            {
                values[count] = _value;
                ++count;
            }
        };

        // digits
        //   constant: a range of numbers.
        constexpr int digits[4] = { 3, 1, 4, 1 };

        static_assert(ranges::to<held>(digits).count == 4,
                      "as the program compiles");
        static_assert(ranges::to<held>()(digits).values[2] == 4,
                      "by a closure too");
    #endif

    bool tests_to_ways()
    {
        const std::vector<int> three(3, 7);

        // the first way that the container has, with and without an argument
        const from_all  one   = ranges::to<from_all>(three);
        const from_all  one_5 = ranges::to<from_all>(three, 5);
        const from_tag  two   = ranges::to<from_tag>(three);
        const from_tag  two_5 = ranges::to<from_tag>(three, 5);
        const from_ends ends  = ranges::to<from_ends>(three);
        const from_ends ends5 = ranges::to<from_ends>(three, 5);
        D_TEST_REQUIRE((one.how == by_range) && (one.count == 3));
        D_TEST_REQUIRE((one_5.how == by_range) && (one_5.extra == 5));
        D_TEST_REQUIRE((two.how == by_tag) && (two.count == 3));
        D_TEST_REQUIRE((two_5.how == by_tag) && (two_5.extra == 5));
        D_TEST_REQUIRE((ends.how == by_ends) && (ends.count == 3));
        D_TEST_REQUIRE((ends5.how == by_ends) && (ends5.extra == 5));

        // one element after another, and room for them where it can be had
        const taking<by_emplace_back> built =
            ranges::to<taking<by_emplace_back> >(three);
        const taking<by_emplace_back> built_5 =
            ranges::to<taking<by_emplace_back> >(three, 5);
        const taking<by_push_back> pushed =
            ranges::to<taking<by_push_back> >(three);
        const taking<by_emplace_hint> hinted =
            ranges::to<taking<by_emplace_hint> >(three);
        const taking<by_insert> inserted =
            ranges::to<taking<by_insert> >(three);
        D_TEST_REQUIRE((built.how == by_emplace_back) && (built.count == 3));
        D_TEST_REQUIRE((built.room == 3) && (built_5.room == 3));
        D_TEST_REQUIRE((built_5.count == 3) && (built_5.extra == 5));
        D_TEST_REQUIRE((pushed.how == by_push_back) && (pushed.count == 3));
        D_TEST_REQUIRE(pushed.room == 0);
        D_TEST_REQUIRE((hinted.how == by_emplace_hint) && (hinted.count == 3));
        D_TEST_REQUIRE((inserted.how == by_insert) && (inserted.count == 3));

        // no room for a range that does not know how many it has
        const std::forward_list<int>  chain(5, 1);
        const taking<by_emplace_back> unknown =
            ranges::to<taking<by_emplace_back> >(chain);
        D_TEST_REQUIRE((unknown.count == 5) && (unknown.room == 0));

        return true;
    }

    bool tests_to_containers()
    {
        const int              numbers[5] = { 5, 3, 9, 1, 3 };
        const std::vector<int> model(numbers, numbers + 5);
        const std::list<int>   list(numbers, numbers + 5);
        bool                   right = true;

        // re_std's and std's, of an array, a list and a view
        right = right && (ranges::to<re_std::vector<int> >(numbers) ==
                          re_std::vector<int>(numbers, numbers + 5));
        right = right && (ranges::to<std::vector<int> >(list) == model);
        right = right && (ranges::to<std::deque<int> >(list) ==
                          std::deque<int>(numbers, numbers + 5));
        right = right && (ranges::to<std::forward_list<int> >(list) ==
                          std::forward_list<int>(numbers, numbers + 5));
        right = right && (ranges::to<std::set<int> >(numbers) ==
                          std::set<int>(numbers, numbers + 5));
        right = right && (ranges::to<re_std::vector<long> >(
                              re_std::views::reverse(list)).front() == 3L);
        right = right && (ranges::to<re_std::string>(
                              std::string("letters")) == "letters");
        D_TEST_REQUIRE(right);

        // a container of the same type is copied, or moved
        std::vector<int> source(model);
        const int* const elements = source.data();
        D_TEST_REQUIRE(ranges::to<std::vector<int> >(source) == model);
        D_TEST_REQUIRE(source == model);

        const std::vector<int> moved =
            ranges::to<std::vector<int> >(std::move(source));
        D_TEST_REQUIRE((moved.data() == elements) && (moved == model));

        // pairs, the first of which come to be const
        std::vector<std::pair<int, char> > pairs;
        pairs.push_back(std::make_pair(2, 'b'));
        pairs.push_back(std::make_pair(1, 'a'));
        const std::map<int, char> map =
            ranges::to<std::map<int, char> >(pairs);
        D_TEST_REQUIRE((map.size() == 2) && (map.begin()->second == 'a'));

        // what goes to the constructor besides
        D_TEST_REQUIRE((ranges::to<re_std::vector<int> >(
                            list,
                            re_std::allocator<int>()).size() == 5));
        D_TEST_REQUIRE((*ranges::to<std::set<int, std::greater<int> > >(
                            list,
                            std::greater<int>()).begin() == 9));

        return true;
    }

    bool tests_to_parts()
    {
        std::vector<std::string> words;
        words.push_back("one");
        words.push_back("");
        words.push_back("three");

        // each word becomes one of the other kind first
        const re_std::vector<re_std::string> ours =
            ranges::to<re_std::vector<re_std::string> >(words);
        const std::list<std::vector<char> > theirs =
            ranges::to<std::list<std::vector<char> > >(ours);
        D_TEST_REQUIRE((ours.size() == 3) && (ours[2] == "three"));
        D_TEST_REQUIRE((theirs.size() == 3) && (theirs.front()[1] == 'n'));

        // and a set of them, which has no place of its own for one
        const std::set<re_std::vector<char> > sorted =
            ranges::to<std::set<re_std::vector<char> > >(words);
        D_TEST_REQUIRE((sorted.size() == 3) && (sorted.begin()->empty()));

        // three deep, from the parts of a view
        const int  numbers[6] = { 1, 2, 3, 4, 5, 6 };
        const auto rows       = ranges::to<re_std::vector<std::list<long> > >(
            re_std::views::chunk(numbers, 4));
        const auto cube       =
            ranges::to<std::vector<re_std::vector<std::deque<int> > > >(
                std::vector<std::list<std::vector<int> > >(
                    2,
                    std::list<std::vector<int> >(
                        3,
                        std::vector<int>(4, 9))));
        D_TEST_REQUIRE((rows.size() == 2) && (rows[0].size() == 4));
        D_TEST_REQUIRE((rows[1].size() == 2) && (rows[1].back() == 6L));
        D_TEST_REQUIRE((cube.size() == 2) && (cube[1].size() == 3));
        D_TEST_REQUIRE((cube[1][2].size() == 4) && (cube[1][2][3] == 9));

        return true;
    }

    bool tests_to_pipes()
    {
        const std::list<int> list(3, 4);

        // at the end of a pipe, by a type and by a name
        const auto numbers = list | re_std::views::transform(doubled()) |
                             ranges::to<re_std::vector<int> >();
        const auto named   = list | ranges::to<std::vector>();
        D_TEST_REQUIRE((numbers.size() == 3) && (numbers[2] == 8));
        D_TEST_REQUIRE(named == std::vector<int>(3, 4));

        // two closures make one, which may be used again
        const auto both = re_std::views::transform(doubled()) |
                          ranges::to<std::vector<int> >();
        D_TEST_REQUIRE(both(list) == std::vector<int>(3, 8));
        D_TEST_REQUIRE((list | both) == std::vector<int>(3, 8));

        // the arguments are kept: copied where the closure stays, moved
        // where it goes
        const auto       falling =
            ranges::to<std::set<int, std::greater<int> > >(std::greater<int>());
        std::vector<int> two(1, 1);
        two.push_back(2);
        D_TEST_REQUIRE(*(two | falling).begin() == 2);
        D_TEST_REQUIRE(*falling(two).begin() == 2);

        #if RE_STD_LANG_IS_CPP17_OR_HIGHER
            const auto order = two | ranges::to<std::set>(std::greater<int>());
            D_TEST_REQUIRE(*order.begin() == 2);
        #endif

        return true;
    }

    // keeper
    //   struct: made with something that can only be moved.
    struct keeper
    {
        std::unique_ptr<int> kept;
        std::vector<int>     values;

        explicit keeper(
            std::unique_ptr<int> _kept
        )
            : kept(std::move(_kept))
        {}

        void push_back(
            int _value
        )
        {
            values.push_back(_value);
        }
    };

    bool tests_to_moves()
    {
        const std::vector<int> two(2, 6);

        // what can only be moved goes in, and through a closure that goes
        const keeper called =
            ranges::to<keeper>(two, std::unique_ptr<int>(new int(5)));
        const keeper piped  =
            two | ranges::to<keeper>(std::unique_ptr<int>(new int(5)));
        D_TEST_REQUIRE((*called.kept == 5) && (called.values == two));
        D_TEST_REQUIRE((*piped.kept == 5) && (piped.values == two));

        // elements that can only be moved, out of a view that moves them
        std::vector<std::unique_ptr<int> > owners;
        owners.push_back(std::unique_ptr<int>(new int(1)));
        owners.push_back(std::unique_ptr<int>(new int(2)));
        const auto taken = owners | re_std::views::as_rvalue |
                           ranges::to<std::list<std::unique_ptr<int> > >();
        D_TEST_REQUIRE((taken.size() == 2) && (*taken.back() == 2));
        D_TEST_REQUIRE((!owners[0]) && (!owners[1]));

        return true;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    bool tests_to_views()
    {
        // std's views, whose iterators may name no category
        const auto squares = std::views::iota(1, 5) |
                             std::views::transform([](int _x)
                                                   {
                                                       return _x * _x;
                                                   }) |
                             ranges::to<re_std::vector>();
        D_TEST_REQUIRE(squares == (re_std::vector<int>{ 1, 4, 9, 16 }));

        // one that can be read once, into containers of either
        std::istringstream first("4 5 6 5");
        std::istringstream second("4 5 6 5");
        std::istringstream third("4 5 6 5");
        const auto         ours   = std::views::istream<int>(first) |
                                    ranges::to<re_std::vector>();
        const auto         theirs = std::views::istream<int>(second) |
                                    ranges::to<std::vector>();
        const auto         set    = std::views::istream<int>(third) |
                                    ranges::to<std::set<int> >();
        D_TEST_REQUIRE(ours == (re_std::vector<int>{ 4, 5, 6, 5 }));
        D_TEST_REQUIRE(theirs == (std::vector<int>{ 4, 5, 6, 5 }));
        D_TEST_REQUIRE(set == (std::set<int>{ 4, 5, 6 }));

        // a line into its words
        const std::string line  = "a line of words";
        const auto        words = line | std::views::split(' ') |
                                  ranges::to<re_std::vector<re_std::string> >();
        const auto        again = line | std::views::lazy_split(' ') |
                                  ranges::to<std::list<std::string> >();
        D_TEST_REQUIRE((words.size() == 4) && (words[3] == "words"));
        D_TEST_REQUIRE((again.size() == 4) && (again.back() == "words"));

        return true;
    }

    #if defined(__cpp_lib_ranges_to_container)

        // alike
        //   function: whether re_std's makes of a range what std's does, by
        // type and by contents.
        template<typename Container,
                 typename Range,
                 typename... Args>
        bool alike(
            Range&&        _range,
            const Args&... _args
        )
        {
            static_assert(std::is_same_v<
                decltype(ranges::to<Container>(_range, _args...)),
                decltype(std::ranges::to<Container>(_range, _args...))>);

            return ( (ranges::to<Container>(_range, _args...) ==
                          std::ranges::to<Container>(_range, _args...)) &&
                     ((_range | ranges::to<Container>(_args...)) ==
                          (_range | std::ranges::to<Container>(_args...))) );
        }

        // named_alike
        //   function: the same for the name of a container.
        template<template<typename...> typename Container,
                 typename Range,
                 typename... Args>
        bool named_alike(
            Range&&        _range,
            const Args&... _args
        )
        {
            static_assert(std::is_same_v<
                decltype(ranges::to<Container>(_range, _args...)),
                decltype(std::ranges::to<Container>(_range, _args...))>);

            return (ranges::to<Container>(_range, _args...) ==
                    std::ranges::to<Container>(_range, _args...));
        }

        // every_alike
        //   function: the containers that a range of numbers can go into.
        template<typename Range>
        bool every_alike(
            Range&& _range
        )
        {
            const std::greater<> falling;

            return ( (alike<std::vector<int> >(_range))                 &&
                     (alike<std::vector<int> >(_range,
                                               std::allocator<int>()))  &&
                     (alike<std::list<long> >(_range))                  &&
                     (alike<std::deque<int> >(_range))                  &&
                     (alike<std::set<int> >(_range))                    &&
                     (alike<std::set<int, std::greater<> > >(_range,
                                                             falling))  &&
                     (named_alike<std::vector>(_range))                 &&
                     (named_alike<std::list>(_range))                   &&
                     (named_alike<std::set>(_range))                    &&
                     (named_alike<std::set>(_range, falling)) );
        }

    #endif  // defined(__cpp_lib_ranges_to_container)

    bool tests_to_as_std()
    {
        #if defined(__cpp_lib_ranges_to_container)
            const std::vector<int>                 vector = { 3, 1, 4, 1, 5 };
            const std::list<int>                   list   = { 9, 2, 6 };
            const std::vector<std::pair<int, int> > pairs = { { 1, 2 },
                                                              { 3, 4 } };
            const std::vector<std::string>         words  = { "ab", "c" };
            D_TEST_REQUIRE(every_alike(vector));
            D_TEST_REQUIRE(every_alike(list));
            D_TEST_REQUIRE(every_alike(std::views::iota(1, 9)));
            D_TEST_REQUIRE(every_alike(vector | std::views::reverse));
            D_TEST_REQUIRE((alike<std::map<int, int> >(pairs)));
            D_TEST_REQUIRE((named_alike<std::map>(pairs)));
            D_TEST_REQUIRE((alike<std::vector<std::list<char> > >(words)));
            D_TEST_REQUIRE((alike<std::list<std::vector<char> > >(words)));
        #endif

        return true;
    }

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

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_to_ways, "the first way that a container has"),
        D_TEST_CASE(tests_to_containers, "containers of re_std's and std's"),
        D_TEST_CASE(tests_to_parts, "ranges of ranges"),
        D_TEST_CASE(tests_to_pipes, "pipes and closures"),
        D_TEST_CASE(tests_to_moves, "what can only be moved")
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        ,
        D_TEST_CASE(tests_to_views, "std's views"),
        D_TEST_CASE(tests_to_as_std, "as std's own")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "to",
          "ranges made into containers",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges",
        "ranges::to",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::ranges",
                              modules,
                              1);
}
