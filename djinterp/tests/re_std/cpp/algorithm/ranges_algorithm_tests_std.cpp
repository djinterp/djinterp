/*******************************************************************************
* djinterp [re_std]                               ranges_algorithm_tests_std.cpp
*
*   Each algorithm of ranges asked the same as std's, over ranges of every kind
* and between their iterators, with functions, values and places to write that
* suit and that do not: what std takes re_std takes, what std refuses it
* refuses, and what either gives is of the same type, or of the one that has its
* place in re_std. Nothing is run; the compiler has the answers. mismatch is not
* asked: libstdc++ 13's gives iterators into a range that is gone, where std
* says dangling.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/algorithm/ranges_algorithm_tests_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#include "./ranges_algorithm_tests.hpp"  // corresponding header
// std
#include <algorithm>    // what each is compared with
#include <array>        // std::array
#include <concepts>     // std::invocable
#include <cstddef>      // std::size_t
#include <deque>        // std::deque
#include <istream>      // std::istream, for istream_view
#include <iterator>     // std::back_insert_iterator
#include <memory>       // std::unique_ptr
#include <numeric>      // std::ranges::iota
#include <optional>     // std::optional
#include <random>       // std::mt19937
#include <ranges>       // std::ranges::istream_view
#include <set>          // std::set
#include <span>         // std::span
#include <string>       // std::string
#include <type_traits>  // std::is_same
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"    // ranges::destroy
#include "../../../../inc/re_std/cpp/numeric/numeric.hpp"  // ranges::iota


NS_DJINTERP
NS_TESTING

namespace
{
    // is_alike
    //   trait: whether what std's algorithm gives has its like in what re_std's
    // does: the same type, or one of re_std's of the same name.
    template<typename StdType,
             typename OwnType>
    struct is_alike
        : std::is_same<StdType, OwnType>
    {};

    template<>
    struct is_alike<std::ranges::dangling, ranges::dangling>
        : std::true_type
    {};

    template<typename              A1,
             typename              A2,
             std::ranges::subrange_kind Kind,
             typename              B1,
             typename              B2,
             ranges::subrange_kind Own>
    struct is_alike<std::ranges::subrange<A1, A2, Kind>,
                    ranges::subrange<B1, B2, Own> >
        : std::bool_constant<
              ( (std::is_same_v<A1, B1>)  &&
                (std::is_same_v<A2, B2>)  &&
                (static_cast<int>(Kind) == static_cast<int>(Own)) )>
    {};

    template<typename A1,
             typename B1>
    struct is_alike<std::optional<A1>, re_std::optional<B1> >
        : is_alike<A1, B1>
    {};

    template<typename A1,
             typename A2,
             typename B1,
             typename B2>
    struct is_alike<std::ranges::in_fun_result<A1, A2>,
                    ranges::in_fun_result<B1, B2> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value) &&
              (is_alike<A2, B2>::value) )>
    {};

    template<typename A1,
             typename A2,
             typename B1,
             typename B2>
    struct is_alike<std::ranges::in_in_result<A1, A2>,
                    ranges::in_in_result<B1, B2> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value) &&
              (is_alike<A2, B2>::value) )>
    {};

    template<typename A1,
             typename A2,
             typename B1,
             typename B2>
    struct is_alike<std::ranges::in_out_result<A1, A2>,
                    ranges::in_out_result<B1, B2> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value) &&
              (is_alike<A2, B2>::value) )>
    {};

    template<typename A1,
             typename A2,
             typename A3,
             typename B1,
             typename B2,
             typename B3>
    struct is_alike<std::ranges::in_in_out_result<A1, A2, A3>,
                    ranges::in_in_out_result<B1, B2, B3> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value)  &&
              (is_alike<A2, B2>::value)    &&
              (is_alike<A3, B3>::value) )>
    {};

    template<typename A1,
             typename A2,
             typename A3,
             typename B1,
             typename B2,
             typename B3>
    struct is_alike<std::ranges::in_out_out_result<A1, A2, A3>,
                    ranges::in_out_out_result<B1, B2, B3> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value)  &&
              (is_alike<A2, B2>::value)    &&
              (is_alike<A3, B3>::value) )>
    {};

    template<typename A1,
             typename B1>
    struct is_alike<std::ranges::min_max_result<A1>,
                    ranges::min_max_result<B1> >
        : is_alike<A1, B1>
    {};

    template<typename A1,
             typename B1>
    struct is_alike<std::ranges::in_found_result<A1>,
                    ranges::in_found_result<B1> >
        : is_alike<A1, B1>
    {};

#if defined(__cpp_lib_ranges_fold)
    template<typename A1,
             typename A2,
             typename B1,
             typename B2>
    struct is_alike<std::ranges::in_value_result<A1, A2>,
                    ranges::in_value_result<B1, B2> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value) &&
              (is_alike<A2, B2>::value) )>
    {};

    template<typename A1,
             typename A2,
             typename B1,
             typename B2>
    struct is_alike<std::ranges::out_value_result<A1, A2>,
                    ranges::out_value_result<B1, B2> >
        : std::bool_constant<
              ( (is_alike<A1, B1>::value) &&
              (is_alike<A2, B2>::value) )>
    {};
#endif

    // alike
    //   function: whether both can be called with arguments of some types, and
    // give what is alike, or neither can.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args>
    constexpr
    bool
    alike()
    {
        constexpr bool can = std::invocable<const StdFunction&, Args...>;
        if constexpr (can != std::invocable<const OwnFunction&, Args...>)
        {
            return false;
        }
        else if constexpr (can)
        {
            return is_alike<
                std::invoke_result_t<const StdFunction&, Args...>,
                std::invoke_result_t<const OwnFunction&, Args...> >::value;
        }
        else
        {
            return true;
        }
    }

    // opaque
    //   struct: an element that nothing can be asked of.
    struct opaque
    {};

    // types
    //   struct: a list of types.
    template<typename... Types>
    struct types
    {};

    // every_range, some_ranges
    //   types: what an algorithm of one range is tried with, and one of two.
    typedef types<std::vector<int>&,
                  const std::vector<int>&,
                  std::vector<int>,
                  std::list<int>&,
                  std::forward_list<int>&,
                  std::deque<int>&,
                  std::span<int>,
                  std::span<const int>,
                  int (&)[3],
                  std::ranges::istream_view<int>&,
                  std::vector<std::unique_ptr<int> >&,
                  std::vector<opaque>&,
                  std::vector<std::string>&,
                  std::set<int>&,
                  std::string_view,
                  int> every_range;
    typedef types<std::vector<int>&,
                  const std::list<int>&,
                  std::forward_list<int>,
                  std::span<const int>,
                  std::ranges::istream_view<int>&,
                  std::vector<std::unique_ptr<int> >&,
                  std::vector<opaque>&,
                  std::vector<std::string>&,
                  int> some_ranges;

    // between
    //   function: the same of the iterators of a range.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename    Range,
             typename... Args>
    constexpr
    bool
    between()
    {
        if constexpr (std::ranges::range<Range>)
        {
            return alike<StdFunction,
                         OwnFunction,
                         std::ranges::iterator_t<Range>,
                         std::ranges::sentinel_t<Range>,
                         Args...>();
        }
        else
        {
            return true;
        }
    }

    // misplaced
    //   function: whether two are alike where a range, or a number, is given
    // for an iterator: neither takes it, and to ask is no error.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args>
    constexpr
    bool
    misplaced()
    {
        typedef std::vector<int>& numbers;

        constexpr bool of_ranges =
            alike<StdFunction, OwnFunction, numbers, numbers, Args...>();
        constexpr bool of_a_range =
            alike<StdFunction, OwnFunction, numbers, int*, Args...>();
        constexpr bool of_numbers =
            alike<StdFunction, OwnFunction, int, int, Args...>();
        constexpr bool of_opaque =
            alike<StdFunction, OwnFunction, opaque, opaque, Args...>();

        return ( (of_ranges)   &&
                 (of_a_range)  &&
                 (of_numbers)  &&
                 (of_opaque) );
    }

    // over_each
    //   function: whether two algorithms are alike for each range of a list,
    // and between its iterators, with the same other arguments.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args,
             typename... Ranges>
    constexpr
    bool
    over_each(
        types<Ranges...>
    )
    {
        constexpr bool of_ranges =
            ((alike<StdFunction, OwnFunction, Ranges, Args...>()) && ...);
        constexpr bool of_iterators =
            ((between<StdFunction, OwnFunction, Ranges, Args...>()) && ...);

        return ( (of_ranges)     &&
                 (of_iterators)  &&
                 (misplaced<StdFunction, OwnFunction, Args...>()) );
    }

    // of_one
    //   function: the same for every range.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args>
    constexpr
    bool
    of_one()
    {
        return over_each<StdFunction, OwnFunction, Args...>(every_range());
    }

    // of_one_and
    //   function: whether two are alike for a first range and each of a list.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename    First,
             typename... Args,
             typename... Ranges>
    constexpr
    bool
    of_one_and(
        types<Ranges...>
    )
    {
        return ( (alike<StdFunction, OwnFunction, First, Ranges, Args...>()) &&
                 ... );
    }

    // of_each_two, of_two
    //   functions: whether two algorithms are alike for each two ranges.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args,
             typename... Ranges>
    constexpr
    bool
    of_each_two(
        types<Ranges...>
    )
    {
        return ( (of_one_and<StdFunction, OwnFunction, Ranges, Args...>(
                      some_ranges())) &&
                 ... );
    }

    // both_misplaced
    //   function: whether two are alike where ranges are given for the
    // iterators of the first, of the second, and of both.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args>
    constexpr
    bool
    both_misplaced()
    {
        typedef std::vector<int>& numbers;

        constexpr bool of_first = alike<StdFunction,
                                        OwnFunction,
                                        numbers,
                                        numbers,
                                        int*,
                                        int*,
                                        Args...>();
        constexpr bool of_second = alike<StdFunction,
                                         OwnFunction,
                                         int*,
                                         int*,
                                         numbers,
                                         numbers,
                                         Args...>();
        constexpr bool of_both = alike<StdFunction,
                                       OwnFunction,
                                       numbers,
                                       numbers,
                                       opaque,
                                       opaque,
                                       Args...>();

        return ( (of_first)   &&
                 (of_second)  &&
                 (of_both) );
    }

    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args>
    constexpr
    bool
    of_two()
    {
        constexpr bool of_ranges =
            of_each_two<StdFunction, OwnFunction, Args...>(some_ranges());

        return ( (of_ranges) &&
                 (both_misplaced<StdFunction, OwnFunction, Args...>()) );
    }

    // told
    //   functor: a function of anything that says nothing.
    struct told
    {
        void
        operator()(
            ...
        ) const;
    };

    // appended, letters
    //   types: places to write numbers, or strings, one after another.
    typedef std::back_insert_iterator<std::vector<int> >         appended;
    typedef std::back_insert_iterator<std::vector<std::string> > letters;

#if defined(__cpp_lib_ranges_fold)
    bool
    tests_std_new()
    {
        static_assert(of_one<decltype(std::ranges::contains),
                             decltype(ranges::contains),
                             int>(),
                      "contains");
        static_assert(of_one<decltype(std::ranges::contains),
                             decltype(ranges::contains),
                             std::string>(),
                      "contains");
        static_assert(of_one<decltype(std::ranges::contains),
                             decltype(ranges::contains),
                             int,
                             negated>(),
                      "contains");
        static_assert(of_one<decltype(std::ranges::find_last),
                             decltype(ranges::find_last),
                             int>(),
                      "find_last");
        static_assert(of_one<decltype(std::ranges::find_last),
                             decltype(ranges::find_last),
                             std::string>(),
                      "find_last");
        static_assert(of_one<decltype(std::ranges::find_last),
                             decltype(ranges::find_last),
                             int,
                             negated>(),
                      "find_last");
        static_assert(of_one<decltype(std::ranges::find_last_if),
                             decltype(ranges::find_last_if),
                             is_odd>(),
                      "find_last_if");
        static_assert(of_one<decltype(std::ranges::find_last_if),
                             decltype(ranges::find_last_if),
                             told>(),
                      "find_last_if");
        static_assert(of_one<decltype(std::ranges::find_last_if),
                             decltype(ranges::find_last_if),
                             is_odd,
                             negated>(),
                      "find_last_if");
        static_assert(of_one<decltype(std::ranges::find_last_if_not),
                             decltype(ranges::find_last_if_not),
                             is_odd>(),
                      "find_last_if_not");
        static_assert(of_one<decltype(std::ranges::find_last_if_not),
                             decltype(ranges::find_last_if_not),
                             told>(),
                      "find_last_if_not");
        static_assert(of_one<decltype(std::ranges::find_last_if_not),
                             decltype(ranges::find_last_if_not),
                             is_odd,
                             negated>(),
                      "find_last_if_not");
        static_assert(of_two<decltype(std::ranges::contains_subrange),
                             decltype(ranges::contains_subrange)>(),
                      "contains_subrange");
        static_assert(of_two<decltype(std::ranges::contains_subrange),
                             decltype(ranges::contains_subrange),
                             std::equal_to<>>(),
                      "contains_subrange");
        static_assert(of_one<decltype(std::ranges::fold_left),
                             decltype(ranges::fold_left),
                             int,
                             summed>(),
                      "fold_left");
        static_assert(of_one<decltype(std::ranges::fold_left),
                             decltype(ranges::fold_left),
                             long,
                             summed>(),
                      "fold_left");
        static_assert(of_one<decltype(std::ranges::fold_left),
                             decltype(ranges::fold_left),
                             std::string,
                             summed>(),
                      "fold_left");
        static_assert(of_one<decltype(std::ranges::fold_left),
                             decltype(ranges::fold_left),
                             int,
                             told>(),
                      "fold_left");
        static_assert(of_one<decltype(std::ranges::fold_left_with_iter),
                             decltype(ranges::fold_left_with_iter),
                             int,
                             summed>(),
                      "fold_left_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_left_with_iter),
                             decltype(ranges::fold_left_with_iter),
                             long,
                             summed>(),
                      "fold_left_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_left_with_iter),
                             decltype(ranges::fold_left_with_iter),
                             std::string,
                             summed>(),
                      "fold_left_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_left_with_iter),
                             decltype(ranges::fold_left_with_iter),
                             int,
                             told>(),
                      "fold_left_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_right),
                             decltype(ranges::fold_right),
                             int,
                             summed>(),
                      "fold_right");
        static_assert(of_one<decltype(std::ranges::fold_right),
                             decltype(ranges::fold_right),
                             std::string,
                             summed>(),
                      "fold_right");
        static_assert(of_one<decltype(std::ranges::fold_left_first),
                             decltype(ranges::fold_left_first),
                             summed>(),
                      "fold_left_first");
        static_assert(of_one<decltype(std::ranges::fold_left_first),
                             decltype(ranges::fold_left_first),
                             told>(),
                      "fold_left_first");
        static_assert(of_one<decltype(std::ranges::fold_left_first_with_iter),
                             decltype(ranges::fold_left_first_with_iter),
                             summed>(),
                      "fold_left_first_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_left_first_with_iter),
                             decltype(ranges::fold_left_first_with_iter),
                             told>(),
                      "fold_left_first_with_iter");
        static_assert(of_one<decltype(std::ranges::fold_right_last),
                             decltype(ranges::fold_right_last),
                             summed>(),
                      "fold_right_last");
        static_assert(of_one<decltype(std::ranges::fold_right_last),
                             decltype(ranges::fold_right_last),
                             told>(),
                      "fold_right_last");
        static_assert(of_one<decltype(std::ranges::iota),
                             decltype(ranges::iota),
                             int>(),
                      "iota");
        static_assert(of_one<decltype(std::ranges::iota),
                             decltype(ranges::iota),
                             std::string>(),
                      "iota");
        D_TEST_REQUIRE(true);

        return true;
    }
#endif

    bool
    tests_std_look()
    {
        static_assert(of_one<decltype(std::ranges::all_of),
                             decltype(ranges::all_of),
                             is_odd>(),
                      "all_of");
        static_assert(of_one<decltype(std::ranges::all_of),
                             decltype(ranges::all_of),
                             told>(),
                      "all_of");
        static_assert(of_one<decltype(std::ranges::all_of),
                             decltype(ranges::all_of),
                             is_odd,
                             negated>(),
                      "all_of");
        static_assert(of_one<decltype(std::ranges::any_of),
                             decltype(ranges::any_of),
                             is_odd>(),
                      "any_of");
        static_assert(of_one<decltype(std::ranges::any_of),
                             decltype(ranges::any_of),
                             told>(),
                      "any_of");
        static_assert(of_one<decltype(std::ranges::any_of),
                             decltype(ranges::any_of),
                             is_odd,
                             negated>(),
                      "any_of");
        static_assert(of_one<decltype(std::ranges::none_of),
                             decltype(ranges::none_of),
                             is_odd>(),
                      "none_of");
        static_assert(of_one<decltype(std::ranges::none_of),
                             decltype(ranges::none_of),
                             told>(),
                      "none_of");
        static_assert(of_one<decltype(std::ranges::none_of),
                             decltype(ranges::none_of),
                             is_odd,
                             negated>(),
                      "none_of");
        static_assert(of_one<decltype(std::ranges::find_if),
                             decltype(ranges::find_if),
                             is_odd>(),
                      "find_if");
        static_assert(of_one<decltype(std::ranges::find_if),
                             decltype(ranges::find_if),
                             told>(),
                      "find_if");
        static_assert(of_one<decltype(std::ranges::find_if),
                             decltype(ranges::find_if),
                             is_odd,
                             negated>(),
                      "find_if");
        static_assert(of_one<decltype(std::ranges::find_if_not),
                             decltype(ranges::find_if_not),
                             is_odd>(),
                      "find_if_not");
        static_assert(of_one<decltype(std::ranges::find_if_not),
                             decltype(ranges::find_if_not),
                             told>(),
                      "find_if_not");
        static_assert(of_one<decltype(std::ranges::find_if_not),
                             decltype(ranges::find_if_not),
                             is_odd,
                             negated>(),
                      "find_if_not");
        static_assert(of_one<decltype(std::ranges::count_if),
                             decltype(ranges::count_if),
                             is_odd>(),
                      "count_if");
        static_assert(of_one<decltype(std::ranges::count_if),
                             decltype(ranges::count_if),
                             told>(),
                      "count_if");
        static_assert(of_one<decltype(std::ranges::count_if),
                             decltype(ranges::count_if),
                             is_odd,
                             negated>(),
                      "count_if");
        static_assert(of_one<decltype(std::ranges::is_partitioned),
                             decltype(ranges::is_partitioned),
                             is_odd>(),
                      "is_partitioned");
        static_assert(of_one<decltype(std::ranges::is_partitioned),
                             decltype(ranges::is_partitioned),
                             told>(),
                      "is_partitioned");
        static_assert(of_one<decltype(std::ranges::is_partitioned),
                             decltype(ranges::is_partitioned),
                             is_odd,
                             negated>(),
                      "is_partitioned");
        static_assert(of_one<decltype(std::ranges::partition_point),
                             decltype(ranges::partition_point),
                             is_odd>(),
                      "partition_point");
        static_assert(of_one<decltype(std::ranges::partition_point),
                             decltype(ranges::partition_point),
                             told>(),
                      "partition_point");
        static_assert(of_one<decltype(std::ranges::partition_point),
                             decltype(ranges::partition_point),
                             is_odd,
                             negated>(),
                      "partition_point");
        static_assert(of_one<decltype(std::ranges::find),
                             decltype(ranges::find),
                             int>(),
                      "find");
        static_assert(of_one<decltype(std::ranges::find),
                             decltype(ranges::find),
                             std::string>(),
                      "find");
        static_assert(of_one<decltype(std::ranges::find),
                             decltype(ranges::find),
                             int,
                             negated>(),
                      "find");
        static_assert(of_one<decltype(std::ranges::find),
                             decltype(ranges::find),
                             opaque>(),
                      "find");
        static_assert(of_one<decltype(std::ranges::count),
                             decltype(ranges::count),
                             int>(),
                      "count");
        static_assert(of_one<decltype(std::ranges::count),
                             decltype(ranges::count),
                             std::string>(),
                      "count");
        static_assert(of_one<decltype(std::ranges::count),
                             decltype(ranges::count),
                             int,
                             negated>(),
                      "count");
        static_assert(of_one<decltype(std::ranges::count),
                             decltype(ranges::count),
                             opaque>(),
                      "count");
        static_assert(of_one<decltype(std::ranges::for_each),
                             decltype(ranges::for_each),
                             told>(),
                      "for_each");
        static_assert(of_one<decltype(std::ranges::for_each),
                             decltype(ranges::for_each),
                             summed>(),
                      "for_each");
        static_assert(of_one<decltype(std::ranges::for_each),
                             decltype(ranges::for_each),
                             told,
                             negated>(),
                      "for_each");
        static_assert(of_one<decltype(std::ranges::adjacent_find),
                             decltype(ranges::adjacent_find)>(),
                      "adjacent_find");
        static_assert(of_one<decltype(std::ranges::adjacent_find),
                             decltype(ranges::adjacent_find),
                             std::greater<>>(),
                      "adjacent_find");
        static_assert(of_one<decltype(std::ranges::adjacent_find),
                             decltype(ranges::adjacent_find),
                             std::greater<>,
                             negated>(),
                      "adjacent_find");
        static_assert(of_one<decltype(std::ranges::adjacent_find),
                             decltype(ranges::adjacent_find),
                             told>(),
                      "adjacent_find");
        static_assert(of_one<decltype(std::ranges::is_sorted),
                             decltype(ranges::is_sorted)>(),
                      "is_sorted");
        static_assert(of_one<decltype(std::ranges::is_sorted),
                             decltype(ranges::is_sorted),
                             std::greater<>>(),
                      "is_sorted");
        static_assert(of_one<decltype(std::ranges::is_sorted),
                             decltype(ranges::is_sorted),
                             std::greater<>,
                             negated>(),
                      "is_sorted");
        static_assert(of_one<decltype(std::ranges::is_sorted),
                             decltype(ranges::is_sorted),
                             told>(),
                      "is_sorted");
        static_assert(of_one<decltype(std::ranges::is_sorted_until),
                             decltype(ranges::is_sorted_until)>(),
                      "is_sorted_until");
        static_assert(of_one<decltype(std::ranges::is_sorted_until),
                             decltype(ranges::is_sorted_until),
                             std::greater<>>(),
                      "is_sorted_until");
        static_assert(of_one<decltype(std::ranges::is_sorted_until),
                             decltype(ranges::is_sorted_until),
                             std::greater<>,
                             negated>(),
                      "is_sorted_until");
        static_assert(of_one<decltype(std::ranges::is_sorted_until),
                             decltype(ranges::is_sorted_until),
                             told>(),
                      "is_sorted_until");
        static_assert(of_one<decltype(std::ranges::is_heap),
                             decltype(ranges::is_heap)>(),
                      "is_heap");
        static_assert(of_one<decltype(std::ranges::is_heap),
                             decltype(ranges::is_heap),
                             std::greater<>>(),
                      "is_heap");
        static_assert(of_one<decltype(std::ranges::is_heap),
                             decltype(ranges::is_heap),
                             std::greater<>,
                             negated>(),
                      "is_heap");
        static_assert(of_one<decltype(std::ranges::is_heap),
                             decltype(ranges::is_heap),
                             told>(),
                      "is_heap");
        static_assert(of_one<decltype(std::ranges::is_heap_until),
                             decltype(ranges::is_heap_until)>(),
                      "is_heap_until");
        static_assert(of_one<decltype(std::ranges::is_heap_until),
                             decltype(ranges::is_heap_until),
                             std::greater<>>(),
                      "is_heap_until");
        static_assert(of_one<decltype(std::ranges::is_heap_until),
                             decltype(ranges::is_heap_until),
                             std::greater<>,
                             negated>(),
                      "is_heap_until");
        static_assert(of_one<decltype(std::ranges::is_heap_until),
                             decltype(ranges::is_heap_until),
                             told>(),
                      "is_heap_until");
        static_assert(of_one<decltype(std::ranges::min_element),
                             decltype(ranges::min_element)>(),
                      "min_element");
        static_assert(of_one<decltype(std::ranges::min_element),
                             decltype(ranges::min_element),
                             std::greater<>>(),
                      "min_element");
        static_assert(of_one<decltype(std::ranges::min_element),
                             decltype(ranges::min_element),
                             std::greater<>,
                             negated>(),
                      "min_element");
        static_assert(of_one<decltype(std::ranges::min_element),
                             decltype(ranges::min_element),
                             told>(),
                      "min_element");
        static_assert(of_one<decltype(std::ranges::max_element),
                             decltype(ranges::max_element)>(),
                      "max_element");
        static_assert(of_one<decltype(std::ranges::max_element),
                             decltype(ranges::max_element),
                             std::greater<>>(),
                      "max_element");
        static_assert(of_one<decltype(std::ranges::max_element),
                             decltype(ranges::max_element),
                             std::greater<>,
                             negated>(),
                      "max_element");
        static_assert(of_one<decltype(std::ranges::max_element),
                             decltype(ranges::max_element),
                             told>(),
                      "max_element");
        static_assert(of_one<decltype(std::ranges::minmax_element),
                             decltype(ranges::minmax_element)>(),
                      "minmax_element");
        static_assert(of_one<decltype(std::ranges::minmax_element),
                             decltype(ranges::minmax_element),
                             std::greater<>>(),
                      "minmax_element");
        static_assert(of_one<decltype(std::ranges::minmax_element),
                             decltype(ranges::minmax_element),
                             std::greater<>,
                             negated>(),
                      "minmax_element");
        static_assert(of_one<decltype(std::ranges::minmax_element),
                             decltype(ranges::minmax_element),
                             told>(),
                      "minmax_element");
        static_assert(of_one<decltype(std::ranges::min),
                             decltype(ranges::min)>(),
                      "min");
        static_assert(of_one<decltype(std::ranges::min),
                             decltype(ranges::min),
                             std::greater<>>(),
                      "min");
        static_assert(of_one<decltype(std::ranges::min),
                             decltype(ranges::min),
                             std::greater<>,
                             negated>(),
                      "min");
        static_assert(of_one<decltype(std::ranges::min),
                             decltype(ranges::min),
                             told>(),
                      "min");
        static_assert(of_one<decltype(std::ranges::max),
                             decltype(ranges::max)>(),
                      "max");
        static_assert(of_one<decltype(std::ranges::max),
                             decltype(ranges::max),
                             std::greater<>>(),
                      "max");
        static_assert(of_one<decltype(std::ranges::max),
                             decltype(ranges::max),
                             std::greater<>,
                             negated>(),
                      "max");
        static_assert(of_one<decltype(std::ranges::max),
                             decltype(ranges::max),
                             told>(),
                      "max");
        static_assert(of_one<decltype(std::ranges::minmax),
                             decltype(ranges::minmax)>(),
                      "minmax");
        static_assert(of_one<decltype(std::ranges::minmax),
                             decltype(ranges::minmax),
                             std::greater<>>(),
                      "minmax");
        static_assert(of_one<decltype(std::ranges::minmax),
                             decltype(ranges::minmax),
                             std::greater<>,
                             negated>(),
                      "minmax");
        static_assert(of_one<decltype(std::ranges::minmax),
                             decltype(ranges::minmax),
                             told>(),
                      "minmax");
        static_assert(of_one<decltype(std::ranges::search_n),
                             decltype(ranges::search_n),
                             int,
                             int>(),
                      "search_n");
        static_assert(of_one<decltype(std::ranges::search_n),
                             decltype(ranges::search_n),
                             int,
                             std::string>(),
                      "search_n");
        static_assert(of_one<decltype(std::ranges::lower_bound),
                             decltype(ranges::lower_bound),
                             int>(),
                      "lower_bound");
        static_assert(of_one<decltype(std::ranges::lower_bound),
                             decltype(ranges::lower_bound),
                             std::string>(),
                      "lower_bound");
        static_assert(of_one<decltype(std::ranges::lower_bound),
                             decltype(ranges::lower_bound),
                             int,
                             std::greater<>,
                             negated>(),
                      "lower_bound");
        static_assert(of_one<decltype(std::ranges::upper_bound),
                             decltype(ranges::upper_bound),
                             int>(),
                      "upper_bound");
        static_assert(of_one<decltype(std::ranges::upper_bound),
                             decltype(ranges::upper_bound),
                             std::string>(),
                      "upper_bound");
        static_assert(of_one<decltype(std::ranges::upper_bound),
                             decltype(ranges::upper_bound),
                             int,
                             std::greater<>,
                             negated>(),
                      "upper_bound");
        static_assert(of_one<decltype(std::ranges::equal_range),
                             decltype(ranges::equal_range),
                             int>(),
                      "equal_range");
        static_assert(of_one<decltype(std::ranges::equal_range),
                             decltype(ranges::equal_range),
                             std::string>(),
                      "equal_range");
        static_assert(of_one<decltype(std::ranges::equal_range),
                             decltype(ranges::equal_range),
                             int,
                             std::greater<>,
                             negated>(),
                      "equal_range");
        static_assert(of_one<decltype(std::ranges::binary_search),
                             decltype(ranges::binary_search),
                             int>(),
                      "binary_search");
        static_assert(of_one<decltype(std::ranges::binary_search),
                             decltype(ranges::binary_search),
                             std::string>(),
                      "binary_search");
        static_assert(of_one<decltype(std::ranges::binary_search),
                             decltype(ranges::binary_search),
                             int,
                             std::greater<>,
                             negated>(),
                      "binary_search");
        static_assert(of_two<decltype(std::ranges::equal),
                             decltype(ranges::equal)>(),
                      "equal");
        static_assert(of_two<decltype(std::ranges::equal),
                             decltype(ranges::equal),
                             std::equal_to<>>(),
                      "equal");
        static_assert(of_two<decltype(std::ranges::equal),
                             decltype(ranges::equal),
                             std::less<>,
                             negated,
                             negated>(),
                      "equal");
        static_assert(of_two<decltype(std::ranges::search),
                             decltype(ranges::search)>(),
                      "search");
        static_assert(of_two<decltype(std::ranges::search),
                             decltype(ranges::search),
                             std::equal_to<>>(),
                      "search");
        static_assert(of_two<decltype(std::ranges::search),
                             decltype(ranges::search),
                             std::less<>,
                             negated,
                             negated>(),
                      "search");
        static_assert(of_two<decltype(std::ranges::find_end),
                             decltype(ranges::find_end)>(),
                      "find_end");
        static_assert(of_two<decltype(std::ranges::find_end),
                             decltype(ranges::find_end),
                             std::equal_to<>>(),
                      "find_end");
        static_assert(of_two<decltype(std::ranges::find_end),
                             decltype(ranges::find_end),
                             std::less<>,
                             negated,
                             negated>(),
                      "find_end");
        static_assert(of_two<decltype(std::ranges::find_first_of),
                             decltype(ranges::find_first_of)>(),
                      "find_first_of");
        static_assert(of_two<decltype(std::ranges::find_first_of),
                             decltype(ranges::find_first_of),
                             std::equal_to<>>(),
                      "find_first_of");
        static_assert(of_two<decltype(std::ranges::find_first_of),
                             decltype(ranges::find_first_of),
                             std::less<>,
                             negated,
                             negated>(),
                      "find_first_of");
        static_assert(of_two<decltype(std::ranges::lexicographical_compare),
                             decltype(ranges::lexicographical_compare)>(),
                      "lexicographical_compare");
        static_assert(of_two<decltype(std::ranges::lexicographical_compare),
                             decltype(ranges::lexicographical_compare),
                             std::equal_to<>>(),
                      "lexicographical_compare");
        static_assert(of_two<decltype(std::ranges::lexicographical_compare),
                             decltype(ranges::lexicographical_compare),
                             std::less<>,
                             negated,
                             negated>(),
                      "lexicographical_compare");
        static_assert(of_two<decltype(std::ranges::is_permutation),
                             decltype(ranges::is_permutation)>(),
                      "is_permutation");
        static_assert(of_two<decltype(std::ranges::is_permutation),
                             decltype(ranges::is_permutation),
                             std::equal_to<>>(),
                      "is_permutation");
        static_assert(of_two<decltype(std::ranges::is_permutation),
                             decltype(ranges::is_permutation),
                             std::less<>,
                             negated,
                             negated>(),
                      "is_permutation");
        static_assert(of_two<decltype(std::ranges::includes),
                             decltype(ranges::includes)>(),
                      "includes");
        static_assert(of_two<decltype(std::ranges::includes),
                             decltype(ranges::includes),
                             std::equal_to<>>(),
                      "includes");
        static_assert(of_two<decltype(std::ranges::includes),
                             decltype(ranges::includes),
                             std::less<>,
                             negated,
                             negated>(),
                      "includes");
        D_TEST_REQUIRE(true);

        return true;
    }

    bool
    tests_std_write()
    {
        static_assert(of_one<decltype(std::ranges::copy),
                             decltype(ranges::copy),
                             int*>(),
                      "copy");
        static_assert(of_one<decltype(std::ranges::copy),
                             decltype(ranges::copy),
                             appended>(),
                      "copy");
        static_assert(of_one<decltype(std::ranges::copy),
                             decltype(ranges::copy),
                             const int*>(),
                      "copy");
        static_assert(of_one<decltype(std::ranges::copy),
                             decltype(ranges::copy),
                             opaque>(),
                      "copy");
        static_assert(of_one<decltype(std::ranges::copy),
                             decltype(ranges::copy),
                             letters>(),
                      "copy");
        static_assert(of_one<decltype(std::ranges::move),
                             decltype(ranges::move),
                             int*>(),
                      "move");
        static_assert(of_one<decltype(std::ranges::move),
                             decltype(ranges::move),
                             appended>(),
                      "move");
        static_assert(of_one<decltype(std::ranges::move),
                             decltype(ranges::move),
                             const int*>(),
                      "move");
        static_assert(of_one<decltype(std::ranges::move),
                             decltype(ranges::move),
                             opaque>(),
                      "move");
        static_assert(of_one<decltype(std::ranges::move),
                             decltype(ranges::move),
                             letters>(),
                      "move");
        static_assert(of_one<decltype(std::ranges::copy_backward),
                             decltype(ranges::copy_backward),
                             int*>(),
                      "copy_backward");
        static_assert(of_one<decltype(std::ranges::copy_backward),
                             decltype(ranges::copy_backward),
                             appended>(),
                      "copy_backward");
        static_assert(of_one<decltype(std::ranges::copy_backward),
                             decltype(ranges::copy_backward),
                             const int*>(),
                      "copy_backward");
        static_assert(of_one<decltype(std::ranges::copy_backward),
                             decltype(ranges::copy_backward),
                             opaque>(),
                      "copy_backward");
        static_assert(of_one<decltype(std::ranges::copy_backward),
                             decltype(ranges::copy_backward),
                             letters>(),
                      "copy_backward");
        static_assert(of_one<decltype(std::ranges::move_backward),
                             decltype(ranges::move_backward),
                             int*>(),
                      "move_backward");
        static_assert(of_one<decltype(std::ranges::move_backward),
                             decltype(ranges::move_backward),
                             appended>(),
                      "move_backward");
        static_assert(of_one<decltype(std::ranges::move_backward),
                             decltype(ranges::move_backward),
                             const int*>(),
                      "move_backward");
        static_assert(of_one<decltype(std::ranges::move_backward),
                             decltype(ranges::move_backward),
                             opaque>(),
                      "move_backward");
        static_assert(of_one<decltype(std::ranges::move_backward),
                             decltype(ranges::move_backward),
                             letters>(),
                      "move_backward");
        static_assert(of_one<decltype(std::ranges::reverse_copy),
                             decltype(ranges::reverse_copy),
                             int*>(),
                      "reverse_copy");
        static_assert(of_one<decltype(std::ranges::reverse_copy),
                             decltype(ranges::reverse_copy),
                             appended>(),
                      "reverse_copy");
        static_assert(of_one<decltype(std::ranges::reverse_copy),
                             decltype(ranges::reverse_copy),
                             const int*>(),
                      "reverse_copy");
        static_assert(of_one<decltype(std::ranges::reverse_copy),
                             decltype(ranges::reverse_copy),
                             opaque>(),
                      "reverse_copy");
        static_assert(of_one<decltype(std::ranges::reverse_copy),
                             decltype(ranges::reverse_copy),
                             letters>(),
                      "reverse_copy");
        static_assert(of_one<decltype(std::ranges::unique_copy),
                             decltype(ranges::unique_copy),
                             int*>(),
                      "unique_copy");
        static_assert(of_one<decltype(std::ranges::unique_copy),
                             decltype(ranges::unique_copy),
                             appended>(),
                      "unique_copy");
        static_assert(of_one<decltype(std::ranges::unique_copy),
                             decltype(ranges::unique_copy),
                             const int*>(),
                      "unique_copy");
        static_assert(of_one<decltype(std::ranges::unique_copy),
                             decltype(ranges::unique_copy),
                             opaque>(),
                      "unique_copy");
        static_assert(of_one<decltype(std::ranges::unique_copy),
                             decltype(ranges::unique_copy),
                             letters>(),
                      "unique_copy");
        static_assert(of_one<decltype(std::ranges::copy_if),
                             decltype(ranges::copy_if),
                             int*,
                             is_odd>(),
                      "copy_if");
        static_assert(of_one<decltype(std::ranges::copy_if),
                             decltype(ranges::copy_if),
                             appended,
                             told>(),
                      "copy_if");
        static_assert(of_one<decltype(std::ranges::copy_if),
                             decltype(ranges::copy_if),
                             letters,
                             is_odd>(),
                      "copy_if");
        static_assert(of_one<decltype(std::ranges::remove_copy_if),
                             decltype(ranges::remove_copy_if),
                             int*,
                             is_odd>(),
                      "remove_copy_if");
        static_assert(of_one<decltype(std::ranges::remove_copy_if),
                             decltype(ranges::remove_copy_if),
                             appended,
                             told>(),
                      "remove_copy_if");
        static_assert(of_one<decltype(std::ranges::remove_copy_if),
                             decltype(ranges::remove_copy_if),
                             letters,
                             is_odd>(),
                      "remove_copy_if");
        static_assert(of_one<decltype(std::ranges::transform),
                             decltype(ranges::transform),
                             int*,
                             negated>(),
                      "transform");
        static_assert(of_one<decltype(std::ranges::transform),
                             decltype(ranges::transform),
                             appended,
                             told>(),
                      "transform");
        static_assert(of_one<decltype(std::ranges::transform),
                             decltype(ranges::transform),
                             letters,
                             negated>(),
                      "transform");
        static_assert(of_two<decltype(std::ranges::transform),
                             decltype(ranges::transform),
                             int*,
                             summed>(),
                      "transform");
        static_assert(of_two<decltype(std::ranges::transform),
                             decltype(ranges::transform),
                             letters,
                             summed>(),
                      "transform");
        static_assert(of_two<decltype(std::ranges::swap_ranges),
                             decltype(ranges::swap_ranges)>(),
                      "swap_ranges");
        static_assert(of_one<decltype(std::ranges::replace),
                             decltype(ranges::replace),
                             int,
                             int>(),
                      "replace");
        static_assert(of_one<decltype(std::ranges::replace),
                             decltype(ranges::replace),
                             std::string,
                             std::string>(),
                      "replace");
        static_assert(of_one<decltype(std::ranges::replace_copy),
                             decltype(ranges::replace_copy),
                             int,
                             int>(),
                      "replace_copy");
        static_assert(of_one<decltype(std::ranges::replace_copy),
                             decltype(ranges::replace_copy),
                             std::string,
                             std::string>(),
                      "replace_copy");
        static_assert(of_one<decltype(std::ranges::replace_copy),
                             decltype(ranges::replace_copy),
                             int*,
                             int,
                             int>(),
                      "replace_copy");
        static_assert(of_one<decltype(std::ranges::replace_copy),
                             decltype(ranges::replace_copy),
                             letters,
                             int,
                             int>(),
                      "replace_copy");
        static_assert(of_one<decltype(std::ranges::replace_if),
                             decltype(ranges::replace_if),
                             is_odd,
                             int>(),
                      "replace_if");
        static_assert(of_one<decltype(std::ranges::replace_if),
                             decltype(ranges::replace_if),
                             is_odd,
                             std::string>(),
                      "replace_if");
        static_assert(of_one<decltype(std::ranges::replace_copy_if),
                             decltype(ranges::replace_copy_if),
                             int*,
                             is_odd,
                             int>(),
                      "replace_copy_if");
        static_assert(of_one<decltype(std::ranges::fill),
                             decltype(ranges::fill),
                             int>(),
                      "fill");
        static_assert(of_one<decltype(std::ranges::fill),
                             decltype(ranges::fill),
                             std::string>(),
                      "fill");
        static_assert(of_one<decltype(std::ranges::fill),
                             decltype(ranges::fill),
                             opaque>(),
                      "fill");
        static_assert(of_one<decltype(std::ranges::remove),
                             decltype(ranges::remove),
                             int>(),
                      "remove");
        static_assert(of_one<decltype(std::ranges::remove),
                             decltype(ranges::remove),
                             std::string>(),
                      "remove");
        static_assert(of_one<decltype(std::ranges::remove),
                             decltype(ranges::remove),
                             opaque>(),
                      "remove");
        static_assert(of_one<decltype(std::ranges::generate),
                             decltype(ranges::generate),
                             std::mt19937&>(),
                      "generate");
        static_assert(of_one<decltype(std::ranges::generate),
                             decltype(ranges::generate),
                             told>(),
                      "generate");
        static_assert(of_one<decltype(std::ranges::remove_copy),
                             decltype(ranges::remove_copy),
                             int*,
                             int>(),
                      "remove_copy");
        static_assert(of_one<decltype(std::ranges::remove_copy),
                             decltype(ranges::remove_copy),
                             appended,
                             std::string>(),
                      "remove_copy");
        static_assert(of_one<decltype(std::ranges::remove_if),
                             decltype(ranges::remove_if),
                             is_odd>(),
                      "remove_if");
        static_assert(of_one<decltype(std::ranges::remove_if),
                             decltype(ranges::remove_if),
                             told>(),
                      "remove_if");
        static_assert(of_one<decltype(std::ranges::remove_if),
                             decltype(ranges::remove_if),
                             is_odd,
                             negated>(),
                      "remove_if");
        static_assert(of_one<decltype(std::ranges::partition),
                             decltype(ranges::partition),
                             is_odd>(),
                      "partition");
        static_assert(of_one<decltype(std::ranges::partition),
                             decltype(ranges::partition),
                             told>(),
                      "partition");
        static_assert(of_one<decltype(std::ranges::partition),
                             decltype(ranges::partition),
                             is_odd,
                             negated>(),
                      "partition");
        static_assert(of_one<decltype(std::ranges::stable_partition),
                             decltype(ranges::stable_partition),
                             is_odd>(),
                      "stable_partition");
        static_assert(of_one<decltype(std::ranges::stable_partition),
                             decltype(ranges::stable_partition),
                             told>(),
                      "stable_partition");
        static_assert(of_one<decltype(std::ranges::stable_partition),
                             decltype(ranges::stable_partition),
                             is_odd,
                             negated>(),
                      "stable_partition");
        static_assert(of_one<decltype(std::ranges::unique),
                             decltype(ranges::unique)>(),
                      "unique");
        static_assert(of_one<decltype(std::ranges::unique),
                             decltype(ranges::unique),
                             std::equal_to<>>(),
                      "unique");
        static_assert(of_one<decltype(std::ranges::unique),
                             decltype(ranges::unique),
                             told>(),
                      "unique");
        static_assert(of_one<decltype(std::ranges::reverse),
                             decltype(ranges::reverse)>(),
                      "reverse");
        static_assert(of_one<decltype(std::ranges::shuffle),
                             decltype(ranges::shuffle),
                             std::mt19937&>(),
                      "shuffle");
        static_assert(of_one<decltype(std::ranges::shuffle),
                             decltype(ranges::shuffle),
                             std::mt19937>(),
                      "shuffle");
        static_assert(of_one<decltype(std::ranges::shuffle),
                             decltype(ranges::shuffle),
                             told>(),
                      "shuffle");
        static_assert(of_one<decltype(std::ranges::sample),
                             decltype(ranges::sample),
                             int*,
                             int,
                             std::mt19937&>(),
                      "sample");
        static_assert(of_one<decltype(std::ranges::sample),
                             decltype(ranges::sample),
                             appended,
                             int,
                             std::mt19937&>(),
                      "sample");
        static_assert(of_one<decltype(std::ranges::partition_copy),
                             decltype(ranges::partition_copy),
                             int*,
                             int*,
                             is_odd>(),
                      "partition_copy");
        static_assert(of_one<decltype(std::ranges::partition_copy),
                             decltype(ranges::partition_copy),
                             appended,
                             letters,
                             is_odd>(),
                      "partition_copy");
        D_TEST_REQUIRE(true);

        return true;
    }

    bool
    tests_std_order()
    {
        static_assert(of_one<decltype(std::ranges::sort),
                             decltype(ranges::sort)>(),
                      "sort");
        static_assert(of_one<decltype(std::ranges::sort),
                             decltype(ranges::sort),
                             std::greater<>>(),
                      "sort");
        static_assert(of_one<decltype(std::ranges::sort),
                             decltype(ranges::sort),
                             std::greater<>,
                             negated>(),
                      "sort");
        static_assert(of_one<decltype(std::ranges::sort),
                             decltype(ranges::sort),
                             told>(),
                      "sort");
        static_assert(of_one<decltype(std::ranges::stable_sort),
                             decltype(ranges::stable_sort)>(),
                      "stable_sort");
        static_assert(of_one<decltype(std::ranges::stable_sort),
                             decltype(ranges::stable_sort),
                             std::greater<>>(),
                      "stable_sort");
        static_assert(of_one<decltype(std::ranges::stable_sort),
                             decltype(ranges::stable_sort),
                             std::greater<>,
                             negated>(),
                      "stable_sort");
        static_assert(of_one<decltype(std::ranges::stable_sort),
                             decltype(ranges::stable_sort),
                             told>(),
                      "stable_sort");
        static_assert(of_one<decltype(std::ranges::make_heap),
                             decltype(ranges::make_heap)>(),
                      "make_heap");
        static_assert(of_one<decltype(std::ranges::make_heap),
                             decltype(ranges::make_heap),
                             std::greater<>>(),
                      "make_heap");
        static_assert(of_one<decltype(std::ranges::make_heap),
                             decltype(ranges::make_heap),
                             std::greater<>,
                             negated>(),
                      "make_heap");
        static_assert(of_one<decltype(std::ranges::make_heap),
                             decltype(ranges::make_heap),
                             told>(),
                      "make_heap");
        static_assert(of_one<decltype(std::ranges::push_heap),
                             decltype(ranges::push_heap)>(),
                      "push_heap");
        static_assert(of_one<decltype(std::ranges::push_heap),
                             decltype(ranges::push_heap),
                             std::greater<>>(),
                      "push_heap");
        static_assert(of_one<decltype(std::ranges::push_heap),
                             decltype(ranges::push_heap),
                             std::greater<>,
                             negated>(),
                      "push_heap");
        static_assert(of_one<decltype(std::ranges::push_heap),
                             decltype(ranges::push_heap),
                             told>(),
                      "push_heap");
        static_assert(of_one<decltype(std::ranges::pop_heap),
                             decltype(ranges::pop_heap)>(),
                      "pop_heap");
        static_assert(of_one<decltype(std::ranges::pop_heap),
                             decltype(ranges::pop_heap),
                             std::greater<>>(),
                      "pop_heap");
        static_assert(of_one<decltype(std::ranges::pop_heap),
                             decltype(ranges::pop_heap),
                             std::greater<>,
                             negated>(),
                      "pop_heap");
        static_assert(of_one<decltype(std::ranges::pop_heap),
                             decltype(ranges::pop_heap),
                             told>(),
                      "pop_heap");
        static_assert(of_one<decltype(std::ranges::sort_heap),
                             decltype(ranges::sort_heap)>(),
                      "sort_heap");
        static_assert(of_one<decltype(std::ranges::sort_heap),
                             decltype(ranges::sort_heap),
                             std::greater<>>(),
                      "sort_heap");
        static_assert(of_one<decltype(std::ranges::sort_heap),
                             decltype(ranges::sort_heap),
                             std::greater<>,
                             negated>(),
                      "sort_heap");
        static_assert(of_one<decltype(std::ranges::sort_heap),
                             decltype(ranges::sort_heap),
                             told>(),
                      "sort_heap");
        static_assert(of_one<decltype(std::ranges::next_permutation),
                             decltype(ranges::next_permutation)>(),
                      "next_permutation");
        static_assert(of_one<decltype(std::ranges::next_permutation),
                             decltype(ranges::next_permutation),
                             std::greater<>>(),
                      "next_permutation");
        static_assert(of_one<decltype(std::ranges::next_permutation),
                             decltype(ranges::next_permutation),
                             std::greater<>,
                             negated>(),
                      "next_permutation");
        static_assert(of_one<decltype(std::ranges::next_permutation),
                             decltype(ranges::next_permutation),
                             told>(),
                      "next_permutation");
        static_assert(of_one<decltype(std::ranges::prev_permutation),
                             decltype(ranges::prev_permutation)>(),
                      "prev_permutation");
        static_assert(of_one<decltype(std::ranges::prev_permutation),
                             decltype(ranges::prev_permutation),
                             std::greater<>>(),
                      "prev_permutation");
        static_assert(of_one<decltype(std::ranges::prev_permutation),
                             decltype(ranges::prev_permutation),
                             std::greater<>,
                             negated>(),
                      "prev_permutation");
        static_assert(of_one<decltype(std::ranges::prev_permutation),
                             decltype(ranges::prev_permutation),
                             told>(),
                      "prev_permutation");
        static_assert(of_two<decltype(std::ranges::partial_sort_copy),
                             decltype(ranges::partial_sort_copy)>(),
                      "partial_sort_copy");
        static_assert(of_two<decltype(std::ranges::partial_sort_copy),
                             decltype(ranges::partial_sort_copy),
                             std::greater<>,
                             negated,
                             negated>(),
                      "partial_sort_copy");
        static_assert(of_two<decltype(std::ranges::merge),
                             decltype(ranges::merge),
                             int*>(),
                      "merge");
        static_assert(of_two<decltype(std::ranges::merge),
                             decltype(ranges::merge),
                             appended,
                             std::greater<>,
                             negated,
                             negated>(),
                      "merge");
        static_assert(of_two<decltype(std::ranges::merge),
                             decltype(ranges::merge),
                             letters>(),
                      "merge");
        static_assert(of_two<decltype(std::ranges::set_union),
                             decltype(ranges::set_union),
                             int*>(),
                      "set_union");
        static_assert(of_two<decltype(std::ranges::set_union),
                             decltype(ranges::set_union),
                             appended,
                             std::greater<>,
                             negated,
                             negated>(),
                      "set_union");
        static_assert(of_two<decltype(std::ranges::set_union),
                             decltype(ranges::set_union),
                             letters>(),
                      "set_union");
        static_assert(of_two<decltype(std::ranges::set_intersection),
                             decltype(ranges::set_intersection),
                             int*>(),
                      "set_intersection");
        static_assert(of_two<decltype(std::ranges::set_intersection),
                             decltype(ranges::set_intersection),
                             appended,
                             std::greater<>,
                             negated,
                             negated>(),
                      "set_intersection");
        static_assert(of_two<decltype(std::ranges::set_intersection),
                             decltype(ranges::set_intersection),
                             letters>(),
                      "set_intersection");
        static_assert(of_two<decltype(std::ranges::set_difference),
                             decltype(ranges::set_difference),
                             int*>(),
                      "set_difference");
        static_assert(of_two<decltype(std::ranges::set_difference),
                             decltype(ranges::set_difference),
                             appended,
                             std::greater<>,
                             negated,
                             negated>(),
                      "set_difference");
        static_assert(of_two<decltype(std::ranges::set_difference),
                             decltype(ranges::set_difference),
                             letters>(),
                      "set_difference");
        static_assert(of_two<decltype(std::ranges::set_symmetric_difference),
                             decltype(ranges::set_symmetric_difference),
                             int*>(),
                      "set_symmetric_difference");
        static_assert(of_two<decltype(std::ranges::set_symmetric_difference),
                             decltype(ranges::set_symmetric_difference),
                             appended,
                             std::greater<>,
                             negated,
                             negated>(),
                      "set_symmetric_difference");
        static_assert(of_two<decltype(std::ranges::set_symmetric_difference),
                             decltype(ranges::set_symmetric_difference),
                             letters>(),
                      "set_symmetric_difference");
        D_TEST_REQUIRE(true);

        return true;
    }

    // in_the_middle
    //   function: whether two that take a place in the range are alike.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args,
             typename... Ranges>
    constexpr
    bool
    in_the_middle(
        types<Ranges...>
    )
    {
        return ( (alike<StdFunction,
                        OwnFunction,
                        Ranges,
                        std::ranges::iterator_t<Ranges>,
                        Args...>()) &&
                 ... );
    }

    // after_some
    //   function: whether two that take an iterator and a count are.
    template<typename    StdFunction,
             typename    OwnFunction,
             typename... Args,
             typename... Ranges>
    constexpr
    bool
    after_some(
        types<Ranges...>
    )
    {
        return ( (alike<StdFunction,
                        OwnFunction,
                        std::ranges::iterator_t<Ranges>,
                        int,
                        Args...>()) &&
                 ... );
    }

    // all_ranges
    //   type: those of every_range that are ranges.
    typedef types<std::vector<int>&,
                  const std::vector<int>&,
                  std::vector<int>,
                  std::list<int>&,
                  std::forward_list<int>&,
                  std::span<const int>,
                  std::ranges::istream_view<int>&,
                  std::vector<std::unique_ptr<int> >&,
                  std::vector<opaque>&,
                  std::vector<std::string>&> all_ranges;

    bool
    tests_std_places()
    {
        static_assert(in_the_middle<decltype(std::ranges::rotate),
                             decltype(ranges::rotate)>(
                          all_ranges()),
                      "rotate");
        static_assert(in_the_middle<decltype(std::ranges::nth_element),
                             decltype(ranges::nth_element)>(
                          all_ranges()),
                      "nth_element");
        static_assert(in_the_middle<decltype(std::ranges::nth_element),
                             decltype(ranges::nth_element),
                             std::greater<>,
                             negated>(
                          all_ranges()),
                      "nth_element");
        static_assert(in_the_middle<decltype(std::ranges::nth_element),
                             decltype(ranges::nth_element),
                             told>(
                          all_ranges()),
                      "nth_element");
        static_assert(in_the_middle<decltype(std::ranges::partial_sort),
                             decltype(ranges::partial_sort)>(
                          all_ranges()),
                      "partial_sort");
        static_assert(in_the_middle<decltype(std::ranges::partial_sort),
                             decltype(ranges::partial_sort),
                             std::greater<>,
                             negated>(
                          all_ranges()),
                      "partial_sort");
        static_assert(in_the_middle<decltype(std::ranges::partial_sort),
                             decltype(ranges::partial_sort),
                             told>(
                          all_ranges()),
                      "partial_sort");
        static_assert(in_the_middle<decltype(std::ranges::inplace_merge),
                             decltype(ranges::inplace_merge)>(
                          all_ranges()),
                      "inplace_merge");
        static_assert(in_the_middle<decltype(std::ranges::inplace_merge),
                             decltype(ranges::inplace_merge),
                             std::greater<>,
                             negated>(
                          all_ranges()),
                      "inplace_merge");
        static_assert(in_the_middle<decltype(std::ranges::inplace_merge),
                             decltype(ranges::inplace_merge),
                             told>(
                          all_ranges()),
                      "inplace_merge");
        static_assert(in_the_middle<decltype(std::ranges::rotate_copy),
                             decltype(ranges::rotate_copy),
                             int*>(
                          all_ranges()),
                      "rotate_copy");
        static_assert(in_the_middle<decltype(std::ranges::rotate_copy),
                             decltype(ranges::rotate_copy),
                             letters>(
                          all_ranges()),
                      "rotate_copy");
        static_assert(after_some<decltype(std::ranges::for_each_n),
                             decltype(ranges::for_each_n),
                             told>(
                          all_ranges()),
                      "for_each_n");
        static_assert(after_some<decltype(std::ranges::for_each_n),
                             decltype(ranges::for_each_n),
                             summed>(
                          all_ranges()),
                      "for_each_n");
        static_assert(after_some<decltype(std::ranges::copy_n),
                             decltype(ranges::copy_n),
                             int*>(
                          all_ranges()),
                      "copy_n");
        static_assert(after_some<decltype(std::ranges::copy_n),
                             decltype(ranges::copy_n),
                             letters>(
                          all_ranges()),
                      "copy_n");
        static_assert(after_some<decltype(std::ranges::fill_n),
                             decltype(ranges::fill_n),
                             int>(
                          all_ranges()),
                      "fill_n");
        static_assert(after_some<decltype(std::ranges::fill_n),
                             decltype(ranges::fill_n),
                             std::string>(
                          all_ranges()),
                      "fill_n");
        static_assert(after_some<decltype(std::ranges::generate_n),
                             decltype(ranges::generate_n),
                             std::mt19937&>(
                          all_ranges()),
                      "generate_n");
        static_assert(after_some<decltype(std::ranges::generate_n),
                             decltype(ranges::generate_n),
                             told>(
                          all_ranges()),
                      "generate_n");
        static_assert(after_some<decltype(
            std::ranges::uninitialized_default_construct_n),
                             decltype(
                                 ranges::uninitialized_default_construct_n)>(
                          all_ranges()),
                      "uninitialized_default_construct_n");
        static_assert(after_some<decltype(
            std::ranges::uninitialized_value_construct_n),
                             decltype(ranges::uninitialized_value_construct_n)>(
                          all_ranges()),
                      "uninitialized_value_construct_n");
        static_assert(after_some<decltype(std::ranges::destroy_n),
                             decltype(ranges::destroy_n)>(
                          all_ranges()),
                      "destroy_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_fill_n),
                             decltype(ranges::uninitialized_fill_n),
                             int>(
                          all_ranges()),
                      "uninitialized_fill_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_fill_n),
                             decltype(ranges::uninitialized_fill_n),
                             std::string>(
                          all_ranges()),
                      "uninitialized_fill_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_copy_n),
                             decltype(ranges::uninitialized_copy_n),
                             int*,
                             int*>(
                          all_ranges()),
                      "uninitialized_copy_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_copy_n),
                             decltype(ranges::uninitialized_copy_n),
                             std::string*,
                             std::string*>(
                          all_ranges()),
                      "uninitialized_copy_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_move_n),
                             decltype(ranges::uninitialized_move_n),
                             int*,
                             int*>(
                          all_ranges()),
                      "uninitialized_move_n");
        static_assert(after_some<decltype(std::ranges::uninitialized_move_n),
                             decltype(ranges::uninitialized_move_n),
                             std::string*,
                             std::string*>(
                          all_ranges()),
                      "uninitialized_move_n");
        D_TEST_REQUIRE(true);

        return true;
    }

    bool
    tests_std_memory()
    {
        static_assert(of_one<decltype(
            std::ranges::uninitialized_default_construct),
                             decltype(
                                 ranges::uninitialized_default_construct)>(),
                      "uninitialized_default_construct");
        static_assert(of_one<decltype(
            std::ranges::uninitialized_value_construct),
                             decltype(ranges::uninitialized_value_construct)>(),
                      "uninitialized_value_construct");
        static_assert(of_one<decltype(std::ranges::destroy),
                             decltype(ranges::destroy)>(),
                      "destroy");
        static_assert(of_one<decltype(std::ranges::uninitialized_fill),
                             decltype(ranges::uninitialized_fill),
                             int>(),
                      "uninitialized_fill");
        static_assert(of_one<decltype(std::ranges::uninitialized_fill),
                             decltype(ranges::uninitialized_fill),
                             std::string>(),
                      "uninitialized_fill");
        static_assert(of_two<decltype(std::ranges::uninitialized_copy),
                             decltype(ranges::uninitialized_copy)>(),
                      "uninitialized_copy");
        static_assert(of_two<decltype(std::ranges::uninitialized_move),
                             decltype(ranges::uninitialized_move)>(),
                      "uninitialized_move");
        D_TEST_REQUIRE(true);

        return true;
    }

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
        D_TEST_CASE(tests_std_look, "those that change nothing"),
        D_TEST_CASE(tests_std_write, "those that write"),
        D_TEST_CASE(tests_std_order, "those about an order"),
        D_TEST_CASE(tests_std_places, "with a place, or a count"),
        D_TEST_CASE(tests_std_memory, "those of raw memory")
    #if defined(__cpp_lib_ranges_fold)
        ,
        D_TEST_CASE(tests_std_new, "those of C++23")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ranges_algorithm_std",
          "ranges' algorithms asked the same as std's",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges_algorithm_std",
        "ranges' algorithms asked the same as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ranges_algorithm_std",
                              modules,
                              1);
}
