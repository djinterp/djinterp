/*******************************************************************************
* djinterp [re_std]                              ranges_algorithm_tests_look.cpp
*
*   ranges' algorithms that change nothing, each against std's of the same name
* that takes two iterators: over containers of four kinds, from the iterator to
* the end, to an end of another type, and by a projection. Those that std has
* for ranges alone, as contains and the folds, are against what a loop finds.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/algorithm/ranges_algorithm_tests_look.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#include "./ranges_algorithm_tests.hpp"  // corresponding header
// std
#include <functional>  // std::greater
#include <sstream>     // std::istringstream
#include <string>      // std::string
#include <utility>     // std::move


NS_DJINTERP
NS_TESTING

namespace
{
    // finds
    //   function: whether the searches for one element find what std's do.
    template<typename Container>
    bool
    finds(
        const ints& _v,
        int         _x
    )
    {
        const Container c(_v.begin(), _v.end());
        const auto      last = end_of(c);
        verdict         out;

        out.same(at(c, ranges::find(c, _x)),
                 at(_v, std::find(_v.begin(), _v.end(), _x)));
        out.same(at(c, ranges::find(c.begin(), last, _x)),
                 at(_v, std::find(_v.begin(), _v.end(), _x)));
        out.same(at(c, ranges::find(c, -_x, negated())),
                 at(_v, std::find(_v.begin(), _v.end(), _x)));
        out.same(at(c, ranges::find_if(c, is_odd())),
                 at(_v, std::find_if(_v.begin(), _v.end(), is_odd())));
        out.same(at(c, ranges::find_if_not(c.begin(), last, is_odd())),
                 at(_v, std::find_if_not(_v.begin(), _v.end(), is_odd())));
        out.same(at(c, ranges::adjacent_find(c)),
                 at(_v, std::adjacent_find(_v.begin(), _v.end())));
        out.same(at(c, ranges::adjacent_find(c.begin(),
                                             last,
                                             ranges::less(),
                                             negated())),
                 at(_v, std::adjacent_find(_v.begin(),
                                           _v.end(),
                                           std::greater<int>())));

        // the last one, and none at the end
        long       from  = static_cast<long>(_v.size());
        const long total = from;
        while ( (from > 0) &&
                (_v[static_cast<std::size_t>(from - 1)] != _x) )
        {
            --from;
        }
        from = (from == 0) ? total : (from - 1);
        out.same(at(c, ranges::find_last(c, _x).begin()), from);
        out.same(at(c, ranges::find_last(c.begin(), last, _x).begin()), from);
        out.same(at(c, ranges::find_last(c, _x).end()), total);
        out.same(at(c, ranges::find_last(c, -_x, negated()).begin()), from);
        out.same(ranges::contains(c, _x), (from != total));

        return out.right;
    }

    // counts
    //   function: whether what is said of all elements is right.
    template<typename Container>
    bool
    counts(
        const ints& _v,
        int         _x
    )
    {
        const Container c(_v.begin(), _v.end());
        const auto      last = end_of(c);
        const auto      odd  = std::count_if(_v.begin(), _v.end(), is_odd());
        const auto      size = static_cast<long>(_v.size());
        verdict         out;

        out.same(ranges::count(c, _x), std::count(_v.begin(), _v.end(), _x));
        out.same(ranges::count(c.begin(), last, -_x, negated()),
                 std::count(_v.begin(), _v.end(), _x));
        out.same(ranges::count_if(c, is_odd()), odd);
        out.same(ranges::all_of(c, is_odd()), (odd == size));
        out.same(ranges::any_of(c.begin(), last, is_odd()), (odd != 0));
        out.same(ranges::none_of(c, is_odd()), (odd == 0));
        out.same(ranges::is_sorted(c), std::is_sorted(_v.begin(), _v.end()));
        out.same(at(c, ranges::is_sorted_until(c.begin(),
                                               last,
                                               ranges::less(),
                                               negated())),
                 at(_v, std::is_sorted_until(_v.begin(),
                                             _v.end(),
                                             std::greater<int>())));
        out.same(ranges::is_partitioned(c, is_odd()),
                 std::is_partitioned(_v.begin(), _v.end(), is_odd()));

        // the elements come one after another, and the function with them
        long seen = 0;
        const auto by_two = [&seen](int _i) { seen = (seen * 3) + _i; };
        const auto done   = ranges::for_each(c, by_two, squared());
        long       wanted = 0;
        for (int x : _v)
        {
            wanted = (wanted * 3) + (x * x);
        }
        out.same(seen, wanted);
        out.holds(done.in == c.end());
        seen = 0;
        out.same(at(c, ranges::for_each_n(c.begin(), size / 2, by_two).in),
                 size / 2);

        return out.right;
    }

    // compares
    //   function: whether two ranges are compared, and one found in the other,
    // as std's do.
    template<typename Container>
    bool
    compares(
        const ints& _v,
        const ints& _w,
        int         _n
    )
    {
        const Container c(_v.begin(), _v.end());
        const Container d(_w.begin(), _w.end());
        const auto      last  = end_of(c);
        const auto      other = end_of(d);
        const auto      a     = _v.begin();
        const auto      b     = _v.end();
        const auto      e     = _w.begin();
        const auto      f     = _w.end();
        const long      sizes = static_cast<long>(_v.size());
        const long      few   = static_cast<long>(_w.size());
        const bool      equal = (_v == _w);
        const bool      mixed = ( (sizes == few) &&
                                  (std::is_permutation(a, b, e)) );
        const long      place = at(_v, std::search(a, b, e, f));
        verdict         out;

        out.same(ranges::equal(c, d), equal);
        out.same(ranges::equal(c.begin(), last, d.begin(), other), equal);
        out.same(ranges::is_permutation(c, d), mixed);
        out.same(ranges::lexicographical_compare(c, d),
                 std::lexicographical_compare(a, b, e, f));
        out.same(at(c, ranges::search(c, d).begin()), place);
        out.same(at(c, ranges::search(c.begin(), last, d.begin(), other).end()),
                 (place == sizes) ? place : (place + few));
        out.same(ranges::contains_subrange(c, d),
                 ( (few == 0) || (place != sizes) ));
        out.same(at(c, ranges::find_end(c, d).begin()),
                 at(_v, std::find_end(a, b, e, f)));
        out.same(at(c, ranges::find_first_of(c, d)),
                 at(_v, std::find_first_of(a, b, e, f)));
        out.same(at(c, ranges::search_n(c, _n, 1).begin()),
                 at(_v, std::search_n(a, b, _n, 1)));

        // how far the two are alike
        long alike = 0;
        while ( (alike < sizes)  &&
                (alike < few)    &&
                (_v[static_cast<std::size_t>(alike)] ==
                     _w[static_cast<std::size_t>(alike)]) )
        {
            ++alike;
        }
        const auto apart = ranges::mismatch(c, d);
        out.same(at(c, apart.in1), alike);
        out.same(at(d, apart.in2), alike);
        out.same(ranges::starts_with(c, d), (alike == few));
        out.same(ranges::ends_with(c, d),
                 ( (few <= sizes) &&
                   (std::equal(e, f, a + ((few <= sizes) ? (sizes - few)
                                                         : 0))) ));

        return out.right;
    }

    // folds
    //   function: whether a row of calls is made in the order that it says.
    template<typename Container>
    bool
    folds(
        const ints& _v
    )
    {
        const Container c(_v.begin(), _v.end());
        const auto      left  = [](long _x, int _i) { return (_x * 3) - _i; };
        const auto      right = [](int _i, long _x) { return (_x * 3) - _i; };
        long            to    = 5;
        long            back  = 5;
        verdict         out;

        for (int x : _v)
        {
            to = left(to, x);
        }
        for (std::size_t i = _v.size(); i > 0u; --i)
        {
            back = right(_v[i - 1u], back);
        }
        out.same(ranges::fold_left(c, 5L, left), to);
        out.same(ranges::fold_left(c.begin(), end_of(c), 5L, left), to);
        out.same(ranges::fold_right(c, 5L, right), back);
        out.same(ranges::fold_left_with_iter(c, 5L, left).value, to);
        out.holds(ranges::fold_left_with_iter(c, 5L, left).in == c.end());

        const auto first = ranges::fold_left_first(c, summed());
        const auto last  = ranges::fold_right_last(c, summed());
        const auto both  = ranges::fold_left_first_with_iter(c, summed());
        long       sum   = 0;
        for (int x : _v)
        {
            sum += x;
        }
        out.same(first.has_value(), !_v.empty());
        out.same(last.has_value(), !_v.empty());
        out.holds(both.in == c.end());
        if (!_v.empty())
        {
            out.same(static_cast<long>(*first), sum);
            out.same(static_cast<long>(*last), sum);
            out.same(static_cast<long>(*both.value), sum);
        }

        return out.right;
    }

    // over
    //   function: a check over the values of many rounds.
    template<typename Check>
    bool
    over(
        unsigned _seed,
        Check    _check
    )
    {
        std::mt19937 random(_seed);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 300u) && (right) ); ++round)
        {
            const ints v = some(random, 12u, 1u + (random() % 5u));
            ints       w = some(random, 4u, 1u + (random() % 5u));
            if ( (!v.empty()) &&
                 ((random() % 3u) == 0u) )
            {
                // a part of the first, now and then
                const std::size_t from = random() % v.size();
                w.assign(v.begin() + static_cast<std::ptrdiff_t>(from),
                         v.end());
            }
            right = _check(v, w, static_cast<int>(random() % 5u));
        }

        return right;
    }

    // for_finds, for_counts, for_compares, for_folds
    //   functors: a check over each kind of container, or, for the folds, over
    // those that go backwards.
    struct for_finds
    {
        bool
        operator()(
            const ints& _v,
            const ints&,
            int         _n
        ) const
        {
            return ( (finds<std::vector<int> >(_v, _n))        &&
                     (finds<std::list<int> >(_v, _n))          &&
                     (finds<std::forward_list<int> >(_v, _n))  &&
                     (finds<std::deque<int> >(_v, _n)) );
        }
    };

    struct for_counts
    {
        bool
        operator()(
            const ints& _v,
            const ints&,
            int         _n
        ) const
        {
            return ( (counts<std::vector<int> >(_v, _n))        &&
                     (counts<std::list<int> >(_v, _n))          &&
                     (counts<std::forward_list<int> >(_v, _n))  &&
                     (counts<std::deque<int> >(_v, _n)) );
        }
    };

    struct for_compares
    {
        bool
        operator()(
            const ints& _v,
            const ints& _w,
            int         _n
        ) const
        {
            return ( (compares<std::vector<int> >(_v, _w, _n))        &&
                     (compares<std::list<int> >(_v, _w, _n))          &&
                     (compares<std::forward_list<int> >(_v, _w, _n))  &&
                     (compares<std::deque<int> >(_v, _w, _n)) );
        }
    };

    struct for_folds
    {
        bool
        operator()(
            const ints& _v,
            const ints&,
            int
        ) const
        {
            return ( (folds<std::vector<int> >(_v))  &&
                     (folds<std::list<int> >(_v))    &&
                     (folds<std::deque<int> >(_v)) );
        }
    };

    bool
    tests_look_finds()
    {
        D_TEST_REQUIRE(over(1u, for_finds()));

        return true;
    }

    bool
    tests_look_counts()
    {
        D_TEST_REQUIRE(over(2u, for_counts()));

        return true;
    }

    bool
    tests_look_compares()
    {
        D_TEST_REQUIRE(over(3u, for_compares()));

        return true;
    }

    bool
    tests_look_folds()
    {
        D_TEST_REQUIRE(over(4u, for_folds()));

        // what the first call gives is the type of the result
        const ints                     v = { 1, 2, 3 };
        const std::vector<std::string> s = { "a", "b", "c" };
        const auto half = [](double _x, int _i) { return _x + (_i / 2.0); };
        const auto in   = [](std::string _a, const std::string& _b)
                          { return "(" + _a + _b + ")"; };
        D_TEST_REQUIRE(ranges::fold_left(v, 0, half) == 3.0);
        D_TEST_REQUIRE(ranges::fold_left(s, std::string("x"), in) ==
                       "(((xa)b)c)");
        D_TEST_REQUIRE(*ranges::fold_left_first(s, in) == "((ab)c)");
        D_TEST_REQUIRE(*ranges::fold_right_last(s, in) == "(a(bc))");

        return true;
    }

    bool
    tests_look_once()
    {
        // what can be read once alone, and a range that is let go
        std::istringstream text("4 8 15 16 23 42");
        auto               read = ranges::istream_view<int>(text);
        auto               odd  = ranges::find_if(read, is_odd());
        D_TEST_REQUIRE(*odd == 15);
        D_TEST_REQUIRE(ranges::count_if(std::move(odd), read.end(), is_odd()) ==
                       2);

        typedef decltype(ranges::find(ints(), 1)) lost;
        D_TEST_REQUIRE((std::is_same<lost, ranges::dangling>::value));

        // members, asked for by name
        const records r = { { 3, 0 }, { 4, 1 }, { 5, 2 } };
        D_TEST_REQUIRE(ranges::find(r, 4, &record::key)->place == 1);
        D_TEST_REQUIRE(ranges::equal(r,
                                     ints({ 3, 4, 5 }),
                                     ranges::equal_to(),
                                     &record::key));
        D_TEST_REQUIRE(ranges::is_sorted(r, ranges::less(), &record::key));

        return true;
    }

    bool
    tests_look_constant()
    {
    #if RE_STD_LANG_IS_CPP14_OR_HIGHER
        constexpr int a[] = { 1, 2, 3, 2, 1 };
        constexpr int b[] = { 3, 2 };
        static_assert(ranges::find(a, 3) == a + 2, "find");
        static_assert(ranges::count(a, 2) == 2, "count");
        static_assert(ranges::search(a, b).begin() == a + 2, "search");
        static_assert(ranges::is_permutation(a, a), "is_permutation");
        static_assert(!ranges::is_sorted(a), "is_sorted");
        static_assert(ranges::fold_left(a, 0, summed()) == 9, "fold_left");
        static_assert(ranges::ends_with(a, a), "ends_with");
        static_assert(ranges::find_last(a, 2).begin() == a + 3, "find_last");
        D_TEST_REQUIRE(ranges::contains(a, 3));
    #endif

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
        D_TEST_CASE(tests_look_finds, "one element found"),
        D_TEST_CASE(tests_look_counts, "all elements counted"),
        D_TEST_CASE(tests_look_compares, "two ranges compared"),
        D_TEST_CASE(tests_look_folds, "folds from either side"),
        D_TEST_CASE(tests_look_once, "read once, let go, by a member"),
        D_TEST_CASE(tests_look_constant, "in constant expressions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ranges_algorithm_look",
          "ranges' algorithms that change nothing",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges_algorithm_look",
        "ranges' algorithms that change nothing",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ranges_algorithm_look",
                              modules,
                              1);
}
