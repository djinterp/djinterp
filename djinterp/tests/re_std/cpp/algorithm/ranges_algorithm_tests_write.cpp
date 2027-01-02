/*******************************************************************************
* djinterp [re_std]                             ranges_algorithm_tests_write.cpp
*
*   ranges' algorithms that write: against std's of the same name that takes two
* iterators, where there is one, over containers of four kinds; with elements
* that can only be moved; through a range of tuples of references; and the
* mixing ones by how often each order comes.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/algorithm/ranges_algorithm_tests_write.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#include "./ranges_algorithm_tests.hpp"  // corresponding header
// std
#include <map>      // std::map
#include <memory>   // std::unique_ptr
#include <sstream>  // std::istringstream
#include <utility>  // std::move


NS_DJINTERP
NS_TESTING

namespace
{
    // writes
    //   function: whether what is written to another place is what std's write.
    template<typename Container>
    bool
    writes(
        const ints& _v,
        const ints& _w,
        int         _x
    )
    {
        const Container c(_v.begin(), _v.end());
        const Container d(_w.begin(), _w.end());
        const auto      last = end_of(c);
        const auto      a    = _v.begin();
        const auto      b    = _v.end();
        const long      size = static_cast<long>(_v.size());
        verdict         out;
        ints            to;
        ints            wanted;

        // what was written, and what std writes, are looked at and let go
        const auto next = [&out, &to, &wanted]()
        {
            out.same(to, wanted);
            to.clear();
            wanted.clear();
        };

        out.holds(ranges::copy(c, std::back_inserter(to)).in == c.end());
        wanted = _v;
        next();
        ranges::copy(c.begin(), last, std::back_inserter(to));
        wanted = _v;
        next();
        ranges::copy_n(c.begin(), size / 2, std::back_inserter(to));
        wanted.assign(a, a + (size / 2));
        next();
        ranges::copy_if(c, std::back_inserter(to), is_odd());
        std::copy_if(a, b, std::back_inserter(wanted), is_odd());
        next();
        ranges::move(c.begin(), last, std::back_inserter(to));
        wanted = _v;
        next();
        ranges::transform(c, std::back_inserter(to), squared(), negated());
        std::transform(a, b, std::back_inserter(wanted), squared());
        next();
        ranges::transform(c, d, std::back_inserter(to), summed());
        std::transform(a,
                       a + std::min(size, static_cast<long>(_w.size())),
                       _w.begin(),
                       std::back_inserter(wanted),
                       summed());
        next();
        ranges::replace_copy(c, std::back_inserter(to), _x, 9);
        std::replace_copy(a, b, std::back_inserter(wanted), _x, 9);
        next();
        ranges::replace_copy_if(c, std::back_inserter(to), is_odd(), 9);
        std::replace_copy_if(a, b, std::back_inserter(wanted), is_odd(), 9);
        next();
        ranges::remove_copy(c, std::back_inserter(to), _x);
        std::remove_copy(a, b, std::back_inserter(wanted), _x);
        next();
        ranges::remove_copy_if(c.begin(), last, std::back_inserter(to),
                               is_odd());
        std::remove_copy_if(a, b, std::back_inserter(wanted), is_odd());
        next();
        ranges::unique_copy(c, std::back_inserter(to));
        std::unique_copy(a, b, std::back_inserter(wanted));
        next();
        ranges::rotate_copy(c, place(c, size / 3), std::back_inserter(to));
        std::rotate_copy(a, a + (size / 3), b, std::back_inserter(wanted));
        next();

        return out.right;
    }

    // rewrites
    //   function: whether what is done in the place comes out as std's does.
    template<typename Container>
    bool
    rewrites(
        const ints& _v,
        int         _x
    )
    {
        const long size = static_cast<long>(_v.size());
        verdict    out;
        ints       wanted(_v);

        {
            Container c(_v.begin(), _v.end());
            out.holds(ranges::replace(c, _x, 9) == c.end());
            std::replace(wanted.begin(), wanted.end(), _x, 9);
            out.same(all_of_it(c), wanted);
            ranges::replace_if(c.begin(), end_of(c), is_odd(), 4);
            std::replace_if(wanted.begin(), wanted.end(), is_odd(), 4);
            out.same(all_of_it(c), wanted);
            ranges::fill_n(c.begin(), size / 2, 3);
            std::fill_n(wanted.begin(), size / 2, 3);
            out.same(all_of_it(c), wanted);
            ranges::fill(c, 5);
            out.same(all_of_it(c), ints(_v.size(), 5));
            int next = 0;
            ranges::generate(c, [&next]() { return next++; });
            next = 0;
            std::generate(wanted.begin(),
                          wanted.end(),
                          [&next]() { return next++; });
            out.same(all_of_it(c), wanted);
            ranges::generate_n(c.begin(), size / 2, []() { return 7; });
            std::fill_n(wanted.begin(), size / 2, 7);
            out.same(all_of_it(c), wanted);
        }

        // what is taken out, and how much is left over
        {
            Container c(_v.begin(), _v.end());
            const auto gone = ranges::remove(c, _x);
            wanted = _v;
            wanted.erase(std::remove(wanted.begin(), wanted.end(), _x),
                         wanted.end());
            out.same(what(c.begin(), gone.begin()), wanted);
            out.holds(gone.end() == c.end());
        }
        {
            Container c(_v.begin(), _v.end());
            const auto gone = ranges::remove_if(c.begin(), end_of(c), is_odd());
            wanted = _v;
            wanted.erase(std::remove_if(wanted.begin(), wanted.end(), is_odd()),
                         wanted.end());
            out.same(what(c.begin(), gone.begin()), wanted);
        }
        {
            Container c(_v.begin(), _v.end());
            const auto gone = ranges::unique(c);
            wanted = _v;
            wanted.erase(std::unique(wanted.begin(), wanted.end()),
                         wanted.end());
            out.same(what(c.begin(), gone.begin()), wanted);
        }

        // each place that it can be turned about, and moved by
        for (long n = 0; n <= size; ++n)
        {
            Container  c(_v.begin(), _v.end());
            const auto back = ranges::rotate(c, place(c, n));
            wanted = _v;
            std::rotate(wanted.begin(), wanted.begin() + n, wanted.end());
            out.same(all_of_it(c), wanted);
            out.same(at(c, back.begin()), ( (n == 0) ? size : (size - n) ));

            Container  d(_v.begin(), _v.end());
            const auto left = ranges::shift_left(d, n);
            out.same(what(left.begin(), left.end()),
                     ints(_v.begin() + n, _v.end()));
            Container  e(_v.begin(), _v.end());
            const auto right = ranges::shift_right(e, n);
            out.same(what(right.begin(), right.end()),
                     ints(_v.begin(), _v.end() - n));
            out.holds(right.end() == e.end());
        }

        return out.right;
    }

    // turns
    //   function: the same of those that go backwards.
    template<typename Container>
    bool
    turns(
        const ints& _v
    )
    {
        const ints round(_v.rbegin(), _v.rend());
        Container  c(_v.begin(), _v.end());
        ints       to;
        verdict    out;

        ranges::reverse_copy(c, std::back_inserter(to));
        out.same(to, round);
        out.holds(ranges::reverse(c) == c.end());
        out.same(all_of_it(c), round);
        to.assign(_v.size() + 2u, -1);
        const auto done = ranges::copy_backward(c, to.end());
        out.holds(done.in == c.end());
        out.holds(done.out == (to.begin() + 2));
        out.same(ints(to.begin() + 2, to.end()), round);
        to.assign(_v.size(), -1);
        ranges::move_backward(c.begin(), end_of(c), to.end());
        out.same(to, round);

        return out.right;
    }

    bool
    tests_write_elsewhere()
    {
        std::mt19937 random(11u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 200u) && (right) ); ++round)
        {
            const ints v = some(random, 9u, 5u);
            const ints w = some(random, 9u, 5u);
            const int  x = static_cast<int>(random() % 5u);
            right = ( (writes<std::vector<int> >(v, w, x))        &&
                      (writes<std::list<int> >(v, w, x))          &&
                      (writes<std::forward_list<int> >(v, w, x))  &&
                      (writes<std::deque<int> >(v, w, x)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_write_in_place()
    {
        std::mt19937 random(12u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < 200u) && (right) ); ++round)
        {
            const ints v = some(random, 11u, 4u);
            const int  x = static_cast<int>(random() % 4u);
            right = ( (rewrites<std::vector<int> >(v, x))        &&
                      (rewrites<std::list<int> >(v, x))          &&
                      (rewrites<std::forward_list<int> >(v, x))  &&
                      (rewrites<std::deque<int> >(v, x))         &&
                      (turns<std::vector<int> >(v))              &&
                      (turns<std::list<int> >(v))                &&
                      (turns<std::deque<int> >(v)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    // only_moved
    //   type: an element that cannot be copied.
    typedef std::unique_ptr<int> only_moved;

    // held
    //   functor: what one has, or -1.
    struct held
    {
        int
        operator()(
            const only_moved& _p
        ) const
        {
            return _p ? *_p : -1;
        }
    };

    // moved_ones
    //   function: a vector of such as have 0, 1, 2 and so on.
    std::vector<only_moved>
    moved_ones(
        int _count
    )
    {
        std::vector<only_moved> out;
        for (int i = 0; i < _count; ++i)
        {
            out.push_back(only_moved(new int(i)));
        }

        return out;
    }

    // values
    //   function: what a vector of them has.
    ints
    values(
        const std::vector<only_moved>& _v
    )
    {
        ints out;
        for (const only_moved& p : _v)
        {
            out.push_back(held()(p));
        }

        return out;
    }

    bool
    tests_write_moved()
    {
        std::vector<only_moved> v = moved_ones(5);
        std::vector<only_moved> w(5);
        D_TEST_REQUIRE(ranges::move(v, w.begin()).out == w.end());
        D_TEST_REQUIRE(values(v) == ints({ -1, -1, -1, -1, -1 }));
        D_TEST_REQUIRE(values(w) == ints({ 0, 1, 2, 3, 4 }));
        ranges::reverse(w);
        ranges::rotate(w, w.begin() + 1);
        D_TEST_REQUIRE(values(w) == ints({ 3, 2, 1, 0, 4 }));
        w.erase(ranges::remove(w, 1, held()).begin(), w.end());
        D_TEST_REQUIRE(values(w) == ints({ 3, 2, 0, 4 }));
        D_TEST_REQUIRE(ranges::shift_right(w, 1).begin() == (w.begin() + 1));
        D_TEST_REQUIRE(values(w) == ints({ -1, 3, 2, 0 }));
        v = moved_ones(4);
        ranges::swap_ranges(v, w);
        D_TEST_REQUIRE(values(w) == ints({ 0, 1, 2, 3 }));
        D_TEST_REQUIRE(values(v) == ints({ -1, 3, 2, 0 }));

        return true;
    }

    bool
    tests_write_zipped()
    {
        // two rows as one, whose elements are tuples of references
        ints        a = { 1, 2, 3, 4 };
        ints        b = { 5, 6, 7, 8 };
        const auto  z = ranges::views::zip(a, b);
        ranges::reverse(z);
        D_TEST_REQUIRE(a == ints({ 4, 3, 2, 1 }));
        D_TEST_REQUIRE(b == ints({ 8, 7, 6, 5 }));
        ranges::rotate(z, z.begin() + 1);
        D_TEST_REQUIRE(a == ints({ 3, 2, 1, 4 }));
        D_TEST_REQUIRE(b == ints({ 7, 6, 5, 8 }));
        const auto odd = [](const re_std::tuple<int&, int&>& _t)
                         { return is_odd()(re_std::get<0>(_t)); };
        D_TEST_REQUIRE(ranges::remove_if(z, odd).size() == 2u);
        D_TEST_REQUIRE( (a[0] == 2) && (b[0] == 6) );
        D_TEST_REQUIRE( (a[1] == 4) && (b[1] == 8) );

        // a member's old value, and a whole new element
        records r = { { 1, 0 }, { 2, 1 }, { 1, 2 } };
        ranges::replace(r, 1, record{ 7, 7 }, &record::key);
        D_TEST_REQUIRE( (r[0].place == 7) && (r[2].key == 7) );
        D_TEST_REQUIRE(r[1].place == 1);

        // one that is read once, written where it can be read again or not
        std::istringstream text("1 1 2 2 2 3");
        ints               to(6);
        auto               read = ranges::istream_view<int>(text);
        const auto         done = ranges::unique_copy(read, to.begin());
        D_TEST_REQUIRE(done.out == (to.begin() + 3));
        D_TEST_REQUIRE(to == ints({ 1, 2, 3, 0, 0, 0 }));

        return true;
    }

    // coin
    //   class: a generator that gives two numbers, 3 and 4.
    class coin
    {
    public:
        typedef unsigned result_type;

        explicit
        coin(
            unsigned _seed
        )
            : m_source(_seed)
        {}

        static constexpr
        result_type
        min()
        {
            return 3u;
        }

        static constexpr
        result_type
        max()
        {
            return 4u;
        }

        result_type
        operator()()
        {
            return 3u + ((m_source() >> 7) & 1u);
        }

    private:
        std::mt19937 m_source;
    };

    // is_fair
    //   function: whether each of so many outcomes came as often as another.
    bool
    is_fair(
        const std::map<ints, int>& _seen,
        std::size_t                _outcomes,
        int                        _rounds
    )
    {
        const int mean  = _rounds / static_cast<int>(_outcomes);
        bool      right = (_seen.size() == _outcomes);
        for (const std::pair<const ints, int>& one : _seen)
        {
            right = ( (right)                        &&
                      (one.second > (mean * 3) / 4)  &&
                      (one.second < (mean * 5) / 4) );
        }

        return right;
    }

    // mixes
    //   function: whether each order of four, and each two of five, comes as
    // often as another, of a range that is read again or once.
    template<typename Generator>
    bool
    mixes(
        Generator _random
    )
    {
        const int           rounds = 24000;
        std::map<ints, int> orders;
        std::map<ints, int> pairs;
        std::map<ints, int> once;
        const ints          five   = { 0, 1, 2, 3, 4 };
        for (int round = 0; round < rounds; ++round)
        {
            ints v = { 0, 1, 2, 3 };
            ranges::shuffle(v, _random);
            ++orders[v];
            ints two;
            ranges::sample(five, std::back_inserter(two), 2, _random);
            ++pairs[two];
            std::istringstream text("0 1 2 3 4");
            two.assign(2u, 0);
            ranges::sample(ranges::istream_view<int>(text),
                           two.begin(),
                           2,
                           _random);
            std::sort(two.begin(), two.end());
            ++once[two];
        }

        return ( (is_fair(orders, 24u, rounds))  &&
                 (is_fair(pairs, 10u, rounds))   &&
                 (is_fair(once, 10u, rounds)) );
    }

    bool
    tests_write_mixed()
    {
        D_TEST_REQUIRE(mixes(std::mt19937(5u)));
        D_TEST_REQUIRE(mixes(coin(6u)));

        // more than there are, and none
        const ints v = { 1, 2 };
        ints       to;
        ranges::sample(v, std::back_inserter(to), 9, coin(7u));
        D_TEST_REQUIRE(to == v);
        ranges::sample(v, std::back_inserter(to), 0, coin(7u));
        D_TEST_REQUIRE(to == v);

        return true;
    }

    bool
    tests_write_constant()
    {
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        constexpr auto lots = []()
        {
            int a[] = { 1, 2, 3, 4, 5, 6 };
            int b[] = { 0, 0, 0, 0, 0, 0 };
            ranges::reverse(a);
            ranges::copy(a, b);
            ranges::transform(b, b, squared());
            ranges::rotate(b, b + 2);
            ranges::shift_left(a, 3);
            ranges::replace(a, 3, 8);

            return (b[0] == 16) && (b[5] == 25) && (a[0] == 8) && (a[2] == 1);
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
        D_TEST_CASE(tests_write_elsewhere, "to another place"),
        D_TEST_CASE(tests_write_in_place, "in the place"),
        D_TEST_CASE(tests_write_moved, "elements that are only moved"),
        D_TEST_CASE(tests_write_zipped, "through references, and by a member"),
        D_TEST_CASE(tests_write_mixed, "each order as often as another"),
        D_TEST_CASE(tests_write_constant, "in constant expressions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ranges_algorithm_write",
          "ranges' algorithms that write",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges_algorithm_write",
        "ranges' algorithms that write",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ranges_algorithm_write",
                              modules,
                              1);
}
