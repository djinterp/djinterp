/*******************************************************************************
* djinterp [re_std]                             ranges_algorithm_tests_order.cpp
*
*   ranges' algorithms that make an order or need one: sorts, heaps, merges,
* partitions, searches, sets, the least and the greatest, permutations; against
* std's of the same name that takes two iterators. What is stable is, with
* memory and without; nothing takes more comparisons than std allows; and
* elements that can only be moved, and tuples of references, are sorted as
* others.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/algorithm/ranges_algorithm_tests_order.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#include "./ranges_algorithm_tests.hpp"  // corresponding header
// std
#include <cstddef>     // std::size_t
#include <functional>  // std::greater
#include <memory>      // std::unique_ptr
#include <new>         // std::nothrow_t
#include <utility>     // std::pair


// is_there_memory
//   variable: whether operator new gives any to those that can do without.
static bool is_there_memory = true;

/**
 * @brief Gives memory, or null.
 *
 * @param[in] _size  how much.
 * @return where it is.
 */
void*
operator new(
    std::size_t _size,
    const std::nothrow_t&
) noexcept
{
    return is_there_memory ? ::operator new(_size) : nullptr;
}

NS_DJINTERP
NS_TESTING

namespace
{
    // counting_less
    //   functor: an order that counts how often it is asked.
    struct counting_less
    {
        unsigned long* asked;

        bool
        operator()(
            int _a,
            int _b
        ) const
        {
            ++*asked;

            return _a < _b;
        }
    };

    // log_of
    //   function: the logarithm to the base 2, rounded up.
    unsigned long
    log_of(
        std::size_t _n
    )
    {
        unsigned long out = 0u;
        while ((std::size_t(1) << out) < _n)
        {
            ++out;
        }

        return out;
    }

    // sorts
    //   function: whether the ways to sort come to what std's do.
    bool
    sorts(
        const ints& _v,
        std::size_t _k
    )
    {
        const ints wanted = sorted(_v);
        const auto middle = static_cast<std::ptrdiff_t>(_k);
        ints       v(_v);
        verdict    out;

        out.holds(ranges::sort(v) == v.end());
        out.same(v, wanted);
        v = _v;
        ranges::sort(v.begin(), end_of(v), ranges::greater());
        out.same(v, ints(wanted.rbegin(), wanted.rend()));
        ranges::sort(v, ranges::greater(), negated());
        out.same(v, wanted);
        std::deque<int> d(_v.begin(), _v.end());
        ranges::sort(d);
        out.same(all_of_it(d), wanted);

        // a part of it alone
        v = _v;
        out.holds(ranges::partial_sort(v, v.begin() + middle) == v.end());
        out.same(ints(v.begin(), v.begin() + middle),
                 ints(wanted.begin(), wanted.begin() + middle));
        out.same(sorted(v), wanted);
        ints                 to(_k, -1);
        const std::list<int> l(_v.begin(), _v.end());
        const auto           done = ranges::partial_sort_copy(l, to);
        out.holds(done.in == l.end());
        out.holds(done.out == to.end());
        out.same(to, ints(wanted.begin(), wanted.begin() + middle));
        v = _v;
        ranges::nth_element(v, v.begin() + middle);
        if (_k < v.size())
        {
            out.same(v[_k], wanted[_k]);
            out.holds(std::all_of(v.begin(),
                                  v.begin() + middle,
                                  [&](int _i) { return _i <= v[_k]; }));
            out.holds(std::all_of(v.begin() + middle,
                                  v.end(),
                                  [&](int _i) { return _i >= v[_k]; }));
        }
        out.same(sorted(v), wanted);

        // a heap, put together at once, one by one, and taken apart
        v = _v;
        ranges::make_heap(v);
        out.holds(std::is_heap(v.begin(), v.end()));
        out.holds(ranges::is_heap(v));
        ints w;
        for (int x : _v)
        {
            w.push_back(x);
            ranges::push_heap(w);
            out.holds(ranges::is_heap_until(w) == w.end());
        }
        out.same(at(_v, ranges::is_heap_until(_v)),
                 at(_v, std::is_heap_until(_v.begin(), _v.end())));
        ranges::sort_heap(w);
        out.same(w, wanted);
        for (auto last = v.end(); last != v.begin(); --last)
        {
            ranges::pop_heap(v.begin(), last);
        }
        out.same(v, wanted);

        return out.right;
    }

    // keeps
    //   function: whether what is equal stays in its order.
    template<typename Container>
    bool
    keeps(
        const records& _v,
        std::size_t    _k
    )
    {
        const auto middle = static_cast<std::ptrdiff_t>(_k);
        records    parts(_v);
        records    halves(_v);
        verdict    out;

        // two parts in order, one after the other
        std::stable_sort(parts.begin(), parts.begin() + middle);
        std::stable_sort(parts.begin() + middle, parts.end());
        Container c(parts.begin(), parts.end());
        out.holds(ranges::inplace_merge(c,
                                        place(c, middle),
                                        ranges::less(),
                                        &record::key) == c.end());
        out.same(all_of_it(c), sorted(_v));

        Container  d(_v.begin(), _v.end());
        const auto rest = ranges::stable_partition(d, is_odd(), &record::key);
        const auto cut  = std::stable_partition(halves.begin(),
                                                halves.end(),
                                                odd_key());
        out.same(all_of_it(d), halves);
        out.same(at(d, rest.begin()), at(halves, cut));

        return out.right;
    }

    // divides
    //   function: whether partitions and what is searched for by halves come to
    // what std's do.
    template<typename Container>
    bool
    divides(
        const ints& _v
    )
    {
        const auto odd = std::count_if(_v.begin(), _v.end(), is_odd());
        const ints s   = sorted(_v);
        Container  c(_v.begin(), _v.end());
        Container  d(s.begin(), s.end());
        ints       yes;
        ints       no;
        verdict    out;

        const auto rest = ranges::partition(c, is_odd());
        out.same(at(c, rest.begin()), odd);
        out.holds(ranges::is_partitioned(c, is_odd()));
        out.holds(ranges::partition_point(c, is_odd()) == rest.begin());
        out.same(sorted(all_of_it(c)), s);
        ranges::partition_copy(d,
                               std::back_inserter(yes),
                               std::back_inserter(no),
                               is_odd());
        out.same(static_cast<long>(yes.size()), odd);
        out.same(yes.size() + no.size(), _v.size());

        for (int x = -1; x < 10; ++x)
        {
            const auto low  = std::lower_bound(s.begin(), s.end(), x);
            const auto high = std::upper_bound(s.begin(), s.end(), x);
            const auto same = ranges::equal_range(d, x);
            out.same(at(d, ranges::lower_bound(d, x)), at(s, low));
            out.same(at(d, ranges::upper_bound(d.begin(), end_of(d), x)),
                     at(s, high));
            out.same(at(d, same.begin()), at(s, low));
            out.same(at(d, same.end()), at(s, high));
            out.same(ranges::binary_search(d, x), (low != high));
        }

        return out.right;
    }

    // joins
    //   function: whether what is made of two sorted ranges is what std makes.
    bool
    joins(
        const records& _v,
        const records& _w
    )
    {
        const std::list<record> a(_v.begin(), _v.end());
        const std::list<record> b(_w.begin(), _w.end());
        const auto              c   = _v.begin();
        const auto              d   = _v.end();
        const auto              e   = _w.begin();
        const auto              f   = _w.end();
        const auto              key = &record::key;
        const ranges::less      less{};
        records                 to;
        records                 wanted;
        verdict                 out;

        const auto next = [&out, &to, &wanted]()
        {
            out.same(to, wanted);
            to.clear();
            wanted.clear();
        };

        const auto all = ranges::merge(a, b, std::back_inserter(to), less,
                                       key, key);
        std::merge(c, d, e, f, std::back_inserter(wanted));
        out.holds(all.in1 == a.end());
        out.holds(all.in2 == b.end());
        next();
        ranges::set_union(a, b, std::back_inserter(to), less, key, key);
        std::set_union(c, d, e, f, std::back_inserter(wanted));
        next();
        const auto both = ranges::set_intersection(a,
                                                   b,
                                                   std::back_inserter(to),
                                                   less,
                                                   key,
                                                   key);
        std::set_intersection(c, d, e, f, std::back_inserter(wanted));
        out.holds(both.in1 == a.end());
        out.holds(both.in2 == b.end());
        next();
        ranges::set_difference(a, b, std::back_inserter(to), less, key, key);
        std::set_difference(c, d, e, f, std::back_inserter(wanted));
        next();
        ranges::set_symmetric_difference(a,
                                         b,
                                         std::back_inserter(to),
                                         less,
                                         key,
                                         key);
        std::set_symmetric_difference(c, d, e, f, std::back_inserter(wanted));
        next();
        out.same(ranges::includes(a, b, less, key, key),
                 std::includes(c, d, e, f));

        return out.right;
    }

    // chooses
    //   function: whether the least and the greatest are those that std finds,
    // the first or the last of what is equal.
    template<typename Container>
    bool
    chooses(
        const records& _v
    )
    {
        const Container c(_v.begin(), _v.end());
        const auto      low   = std::min_element(_v.begin(), _v.end());
        const auto      high  = std::max_element(_v.begin(), _v.end());
        const auto      ends  = std::minmax_element(_v.begin(), _v.end());
        const auto      key   = &record::key;
        const auto      copy  = [](const record& _r) { return _r; };
        const auto      given = ranges::views::transform(c, copy);
        const ranges::less less{};
        verdict         out;

        out.same(*ranges::min_element(c, less, key), *low);
        out.same(*ranges::max_element(c, less, key), *high);
        out.same(*ranges::minmax_element(c, less, key).min, *ends.first);
        out.same(*ranges::minmax_element(c, less, key).max, *ends.second);
        out.same(ranges::min(c, less, key), *low);
        out.same(ranges::max(c, less, key), *high);
        out.same(ranges::minmax(c, less, key).min, *ends.first);
        out.same(ranges::minmax(c, less, key).max, *ends.second);

        // the same of elements that are made as they are asked for
        out.same(ranges::min(given, less, key), *low);
        out.same(ranges::max(given, less, key), *high);
        out.same(ranges::minmax(given, less, key).min, *ends.first);
        out.same(ranges::minmax(given, less, key).max, *ends.second);

        return out.right;
    }

    bool
    tests_order_sorts()
    {
        std::mt19937 random(21u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 400u) && (right) ); ++round)
        {
            const unsigned below = ((round % 3u) == 0u) ? 3u : 1000u;
            const ints     v     = some(random, (round < 300u) ? 40u : 700u,
                                        below);
            right = sorts(v, random() % (v.size() + 1u));
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_order_stable()
    {
        std::mt19937 random(22u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 300u) && (right) ); ++round)
        {
            const records     v = some_records(random, 90u, 5u);
            const std::size_t k = random() % (v.size() + 1u);

            // every other time without memory
            is_there_memory = ((round % 2u) == 0u);
            records w(v);
            ranges::stable_sort(w, ranges::less(), &record::key);
            right = ( (w == sorted(v))                     &&
                      (keeps<std::vector<record> >(v, k))  &&
                      (keeps<std::list<record> >(v, k)) );
        }
        is_there_memory = true;
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_order_divides()
    {
        std::mt19937 random(23u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 200u) && (right) ); ++round)
        {
            const ints v = some(random, 20u, 9u);
            right = ( (divides<std::vector<int> >(v))        &&
                      (divides<std::list<int> >(v))          &&
                      (divides<std::forward_list<int> >(v))  &&
                      (divides<std::deque<int> >(v)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_order_joins()
    {
        std::mt19937 random(24u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 500u) && (right) ); ++round)
        {
            const records v = sorted(some_records(random, 9u, 5u));
            records       w = sorted(some_records(random, 5u, 5u));
            for (record& r : w)
            {
                r.place += 100;
            }
            right = joins(v, w);
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_order_chooses()
    {
        std::mt19937 random(25u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 500u) && (right) ); ++round)
        {
            records v = some_records(random, 9u, 4u);
            v.push_back(record{ 2, -1 });
            right = ( (chooses<std::vector<record> >(v)) &&
                      (chooses<std::forward_list<record> >(v)) );
        }
        D_TEST_REQUIRE(right);

        // of two, by reference, and of a list
        const int a = 1;
        const int b = 1;
        D_TEST_REQUIRE(&ranges::min(a, b) == &a);
        D_TEST_REQUIRE(&ranges::max(a, b) == &a);
        D_TEST_REQUIRE(&ranges::minmax(a, b).max == &b);
        D_TEST_REQUIRE(ranges::max({ 3, 5, 4 }) == 5);
        D_TEST_REQUIRE(ranges::min({ 3, 5, 4 }, ranges::greater()) == 5);
        D_TEST_REQUIRE(ranges::minmax({ 3, 5, 4 }).min == 3);
        D_TEST_REQUIRE(ranges::clamp(7, 1, 5) == 5);
        D_TEST_REQUIRE(ranges::clamp(0, 1, 5) == 1);
        D_TEST_REQUIRE(&ranges::clamp(a, b, b) == &a);

        return true;
    }

    bool
    tests_order_permutes()
    {
        // from the first to the last and round again, and back
        ints           v = { 1, 1, 2, 3 };
        std::list<int> l(v.begin(), v.end());
        bool           right = true;
        for (int step = 0; step < 13; ++step)
        {
            const bool more = std::next_permutation(v.begin(), v.end());
            const auto done = ranges::next_permutation(l);
            right = ( (right)               &&
                      (done.found == more)  &&
                      (done.in == l.end())  &&
                      (all_of_it(l) == v) );
        }
        for (int step = 0; step < 13; ++step)
        {
            const bool more = std::prev_permutation(v.begin(), v.end());
            right = ( (right)                                      &&
                      (ranges::prev_permutation(l).found == more)  &&
                      (all_of_it(l) == v) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    // asked_for
    //   function: how often a sort compares two of so many elements in the
    // order of a kind.
    template<typename Sort>
    unsigned long
    asked_for(
        Sort _sort,
        int  _kind,
        int  _size
    )
    {
        unsigned long asked = 0u;
        ints          v;
        for (int i = 0; i < _size; ++i)
        {
            const int two[5] = { i, _size - i, 7, i % 2,
                                 (i < (_size / 2)) ? i : (_size - i) };
            v.push_back(two[_kind]);
        }
        const ints wanted = sorted(v);
        _sort(v, counting_less{ &asked });

        return (v == wanted) ? asked : ~0ul;
    }

    bool
    tests_order_effort()
    {
        const int           size = 6000;
        const unsigned long most = 6000u * log_of(6000u);
        bool                right = true;
        for (int kind = 0; kind < 5; ++kind)
        {
            right = ( (right)                                              &&
                      (asked_for(ranges::sort, kind, size) < (3u * most))  &&
                      (asked_for(ranges::stable_sort, kind, size) < most) );
        }
        D_TEST_REQUIRE(right);

        // a heap: 3 N to make, 2 log N to take one out, log N to put one in
        std::mt19937  random(26u);
        ints          v;
        unsigned long asked = 0u;
        for (int i = 0; i < 1000; ++i)
        {
            v.push_back(static_cast<int>(random() % 1000u));
        }
        ranges::make_heap(v, counting_less{ &asked });
        D_TEST_REQUIRE(asked <= 3000u);
        asked = 0u;
        ranges::pop_heap(v, counting_less{ &asked });
        D_TEST_REQUIRE(asked <= (2u * log_of(1000u)));
        asked = 0u;
        ranges::push_heap(v, counting_less{ &asked });
        D_TEST_REQUIRE(asked <= log_of(1000u));
        asked = 0u;
        ranges::minmax(v, counting_less{ &asked });
        D_TEST_REQUIRE(asked <= ((3u * 999u) / 2u));

        return true;
    }

    bool
    tests_order_moved()
    {
        // elements that are only moved
        std::vector<std::unique_ptr<int> > v;
        for (int i = 0; i < 200; ++i)
        {
            v.emplace_back(new int((i * 37) % 200));
        }
        const auto held = [](const std::unique_ptr<int>& _p) { return *_p; };
        ranges::sort(v, ranges::less(), held);
        D_TEST_REQUIRE(ranges::is_sorted(v, ranges::less(), held));
        ranges::stable_sort(v, ranges::greater(), held);
        D_TEST_REQUIRE( (*v[0] == 199) && (*v[199] == 0) );
        ranges::nth_element(v, v.begin() + 50, ranges::less(), held);
        D_TEST_REQUIRE(*v[50] == 50);

        // two rows by the first
        ints       a = { 3, 1, 2 };
        ints       b = { 4, 5, 6 };
        const auto z = ranges::views::zip(a, b);
        ranges::sort(z);
        D_TEST_REQUIRE(a == ints({ 1, 2, 3 }));
        D_TEST_REQUIRE(b == ints({ 5, 6, 4 }));
        ranges::stable_sort(z, ranges::greater());
        D_TEST_REQUIRE(b == ints({ 4, 6, 5 }));

        return true;
    }

    bool
    tests_order_constant()
    {
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto lots = []()
        {
            int a[40] = {};
            for (int i = 0; i < 40; ++i)
            {
                a[i] = (i * 17) % 40;
            }
            ranges::sort(a);
            bool right = ranges::is_sorted(a);
            ranges::stable_sort(a, ranges::greater());
            right = ( (right) && (a[0] == 39) && (a[39] == 0) );
            ranges::stable_partition(a, is_odd());
            right = ( (right) && (a[0] == 39) && (a[20] == 38) );
            ranges::make_heap(a);
            ranges::sort_heap(a);
            right = ( (right) && (ranges::binary_search(a, 17)) );
            ranges::next_permutation(a);

            return ( (right) && (a[38] == 39) );
        };
        static_assert(lots(), "each of them in a constant expression");
        D_TEST_REQUIRE(lots());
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
        D_TEST_CASE(tests_order_sorts, "sorted, in part, by a heap"),
        D_TEST_CASE(tests_order_stable, "stable, with memory and without"),
        D_TEST_CASE(tests_order_divides, "partitions and searches by halves"),
        D_TEST_CASE(tests_order_joins, "merges and sets"),
        D_TEST_CASE(tests_order_chooses, "the least and the greatest"),
        D_TEST_CASE(tests_order_permutes, "permutations"),
        D_TEST_CASE(tests_order_effort, "no more comparisons than allowed"),
        D_TEST_CASE(tests_order_moved, "only moved, and through references"),
        D_TEST_CASE(tests_order_constant, "in constant expressions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ranges_algorithm_order",
          "ranges' algorithms about an order",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges_algorithm_order",
        "ranges' algorithms about an order",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ranges_algorithm_order",
                              modules,
                              1);
}
