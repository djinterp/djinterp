/*******************************************************************************
* djinterp [re_std]                                             ranges_tests.cpp
*
*   re_std's views over random vectors, lists and forward lists, each held to
* the same thing worked out by a plain loop: forward, back wherever the elements
* can be walked back, and by jumps wherever they can be jumped to. In DTest's C
* face, so that it runs at each level the views have code for.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./ranges_tests.hpp"
// re_std
#include "../../../../inc/re_std/cpp/array/array_umbrella"


NS_DJINTERP
NS_TESTING

namespace
{
    namespace views = re_std::views;

    using ints = std::vector<int>;
    using rows = std::vector<ints>;

    // the functions the views are given
    struct is_odd
    {
        bool operator()(
            int _x
        ) const
        {
            return (_x % 2) == 1;
        }
    };

    struct is_small
    {
        bool operator()(
            int _x
        ) const
        {
            return _x < 3;
        }
    };

    struct squared
    {
        int operator()(
            int _x
        ) const
        {
            return _x * _x;
        }
    };

    struct ascending
    {
        bool operator()(
            int _a,
            int _b
        ) const
        {
            return _a <= _b;
        }
    };

    struct mixed
    {
        int operator()(
            int _a,
            int _b
        ) const
        {
            return _a * 7 + _b;
        }
    };

    struct copied
    {
        ints operator()(
            const ints& _row
        ) const
        {
            return _row;
        }
    };

    // of
    //   function: a row's numbers, or a list of rows'.
    numbers of(
        const ints& _values
    )
    {
        return numbers(_values.begin(), _values.end());
    }

    numbers of(
        const rows& _rows
    )
    {
        numbers out;
        for (const ints& row : _rows)
        {
            put(out, row);
        }

        return out;
    }

    // the plain loops --------------------------------------------------------

    ints slice(
        const ints& _v,
        std::size_t _from,
        std::size_t _to
    )
    {
        const std::size_t to   = (_to < _v.size()) ? _to : _v.size();
        const std::size_t from = (_from < to) ? _from : to;

        return ints(_v.begin() + static_cast<std::ptrdiff_t>(from),
                    _v.begin() + static_cast<std::ptrdiff_t>(to));
    }

    ints reversed(
        const ints& _v
    )
    {
        return ints(_v.rbegin(), _v.rend());
    }

    template<typename Pred>
    ints kept(
        const ints& _v,
        Pred        _pred
    )
    {
        ints out;
        for (int x : _v)
        {
            if (_pred(x))
            {
                out.push_back(x);
            }
        }

        return out;
    }

    template<typename Pred>
    std::size_t leading(
        const ints& _v,
        Pred        _pred
    )
    {
        std::size_t n = 0u;
        while ( (n < _v.size()) &&
                (_pred(_v[n])) )
        {
            ++n;
        }

        return n;
    }

    ints strided(
        const ints& _v,
        int         _step
    )
    {
        ints out;
        for (std::size_t i = 0u; i < _v.size();
             i += static_cast<std::size_t>(_step))
        {
            out.push_back(_v[i]);
        }

        return out;
    }

    rows chunks(
        const ints& _v,
        int         _n
    )
    {
        rows out;
        for (std::size_t i = 0u; i < _v.size();
             i += static_cast<std::size_t>(_n))
        {
            out.push_back(slice(_v, i, i + static_cast<std::size_t>(_n)));
        }

        return out;
    }

    rows windows(
        const ints& _v,
        int         _n
    )
    {
        rows out;
        for (std::size_t i = 0u;
             i + static_cast<std::size_t>(_n) <= _v.size();
             ++i)
        {
            out.push_back(slice(_v, i, i + static_cast<std::size_t>(_n)));
        }

        return out;
    }

    rows runs(
        const ints& _v
    )
    {
        rows out;
        for (std::size_t i = 0u; i < _v.size(); ++i)
        {
            if ( (i == 0u) ||
                 (_v[i - 1u] > _v[i]) )
            {
                out.push_back(ints());
            }
            out.back().push_back(_v[i]);
        }

        return out;
    }

    rows pieces(
        const ints& _v,
        int         _delimiter
    )
    {
        rows out;
        if (_v.empty())
        {
            return out;
        }
        out.push_back(ints());
        for (int x : _v)
        {
            if (x == _delimiter)
            {
                out.push_back(ints());
            }
            else
            {
                out.back().push_back(x);
            }
        }

        return out;
    }

    ints joined(
        const rows& _rows,
        bool        _with,
        int         _separator
    )
    {
        ints out;
        for (std::size_t i = 0u; i < _rows.size(); ++i)
        {
            if ( (_with) &&
                 (i != 0u) )
            {
                out.push_back(_separator);
            }
            out.insert(out.end(), _rows[i].begin(), _rows[i].end());
        }

        return out;
    }

    // the views against them -------------------------------------------------

    // same
    //   function: whether a view gives the numbers wanted forward, and, where
    // it is not to be walked back, no more.
    template<typename View>
    bool same(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (forward_walk(_view) == _want) &&
                 (_view.empty() == _want.empty()) );
    }

    // both_ways
    //   function: the same, forward and back.
    template<typename View>
    bool both_ways(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (same(_view, _want)) &&
                 (backward_walk(_view) == _want) );
    }

    // every_way
    //   function: the same, forward, back and by jumps.
    template<typename View>
    bool every_way(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (both_ways(_view, _want)) &&
                 (jumps_agree(_view)) );
    }

    constexpr unsigned ROUNDS = 400u;

    // what any range has: one step forward
    template<typename Range>
    bool forward_views(
        const ints& _v,
        int         _n,
        int         _k
    )
    {
        Range             r(_v.begin(), _v.end());
        const std::size_t n = static_cast<std::size_t>(_n);

        return ( same(r | views::take(_n), of(slice(_v, 0u, n)))            &&
                 same(r | views::drop(_n), of(slice(_v, n, _v.size())))     &&
                 same(r | views::filter(is_odd()), of(kept(_v, is_odd())))  &&
                 same(r | views::take_while(is_small()),
                      of(slice(_v, 0u, leading(_v, is_small()))))           &&
                 same(r | views::drop_while(is_small()),
                      of(slice(_v, leading(_v, is_small()), _v.size())))    &&
                 same(r | views::stride(_k), of(strided(_v, _k)))           &&
                 same(r | views::chunk(_k), of(chunks(_v, _k)))             &&
                 same(r | views::slide(_k), of(windows(_v, _k)))            &&
                 same(r | views::chunk_by(ascending()), of(runs(_v)))       &&
                 same(r | views::split(0), of(pieces(_v, 0)))               &&
                 same(r | views::lazy_split(0), of(pieces(_v, 0)))          &&
                 same(r | views::as_const, of(_v)) );
    }

    // what a range that steps back has as well
    template<typename Range>
    bool backward_views(
        const ints& _v,
        int         _n,
        int         _k
    )
    {
        Range             r(_v.begin(), _v.end());
        const std::size_t n    = static_cast<std::size_t>(_n);
        const ints        odd  = kept(_v, is_odd());
        const ints        head = slice(_v, 0u, n);

        return ( both_ways(r | views::reverse, of(reversed(_v)))            &&
                 both_ways(r | views::drop(_n),
                           of(slice(_v, n, _v.size())))                     &&
                 both_ways(r | views::filter(is_odd()), of(odd))            &&
                 both_ways(r | views::stride(_k), of(strided(_v, _k)))      &&
                 both_ways(r | views::chunk(_k), of(chunks(_v, _k)))        &&
                 both_ways(r | views::slide(_k), of(windows(_v, _k)))       &&
                 both_ways(r | views::chunk_by(ascending()), of(runs(_v)))  &&
                 both_ways(r | views::split(0), of(pieces(_v, 0)))          &&
                 // over ends that are iterators, and one that is not
                 same(r | views::filter(is_odd()) | views::reverse,
                      of(reversed(odd)))                                    &&
                 same(r | views::take(_n) | views::reverse,
                      of(reversed(head)))                                   &&
                 same(r | views::stride(_k) | views::reverse,
                      of(reversed(strided(_v, _k)))) );
    }

    // what a range that jumps has as well
    bool jumping_views(
        ints& _v,
        int   _n,
        int   _k
    )
    {
        const std::size_t n = static_cast<std::size_t>(_n);
        ints              squares;
        for (int x : _v)
        {
            squares.push_back(squared()(x));
        }

        return ( every_way(_v | views::take(_n), of(slice(_v, 0u, n)))     &&
                 every_way(_v | views::transform(squared()), of(squares))  &&
                 every_way(_v | views::stride(_k), of(strided(_v, _k)))    &&
                 every_way(_v | views::chunk(_k), of(chunks(_v, _k)))      &&
                 every_way(_v | views::slide(_k), of(windows(_v, _k)))     &&
                 every_way(_v | views::as_const, of(_v))                   &&
                 every_way(views::iota(0, _n) | views::stride(_k),
                           of(strided(slice({ 0, 1, 2, 3, 4, 5, 6 }, 0u, n),
                                      _k)))                                &&
                 ((_v | views::take(_n)).size() == slice(_v, 0u, n).size()) );
    }

    bool tests_views_forward()
    {
        std::mt19937 random(2026u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            const ints v = random_values(random, 12u);
            const int  n = static_cast<int>(random() % 7u);
            const int  k = 1 + static_cast<int>(random() % 4u);

            right = ( (forward_views<std::vector<int> >(v, n, k))  &&
                      (forward_views<std::list<int> >(v, n, k))    &&
                      (forward_views<std::forward_list<int> >(v, n, k)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool tests_views_backward()
    {
        std::mt19937 random(2027u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            const ints v = random_values(random, 12u);
            const int  n = static_cast<int>(random() % 7u);
            const int  k = 1 + static_cast<int>(random() % 4u);

            right = ( (backward_views<std::vector<int> >(v, n, k)) &&
                      (backward_views<std::list<int> >(v, n, k)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool tests_views_jumps()
    {
        std::mt19937 random(2028u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            ints      v = random_values(random, 9u);
            const int n = static_cast<int>(random() % 7u);
            const int k = 1 + static_cast<int>(random() % 4u);

            right = jumping_views(v, n, k);
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool tests_views_join()
    {
        std::mt19937 random(2029u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            rows r(random() % 5u);
            // an empty row as often as another
            for (ints& row : r)
            {
                row = random_values(random, 2u);
            }

            right = ( both_ways(r | views::join, of(joined(r, false, 0)))  &&
                      both_ways(r | views::join_with(9),
                                of(joined(r, true, 9)))                    &&
                      same(r | views::transform(copied()) | views::join,
                           of(joined(r, false, 0)))                        &&
                      same(r | views::join_with(9) | views::reverse,
                           of(reversed(joined(r, true, 9)))) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool tests_views_tuples()
    {
        std::mt19937 random(2030u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            ints               v = random_values(random, 9u);
            const ints         w = random_values(random, 9u);
            std::list<int>     l(w.begin(), w.end());
            std::map<int, int> m;
            ints               keys;
            ints               values;
            ints               together;
            ints               neighbors;
            for (std::size_t i = 0u; i < v.size(); ++i)
            {
                m[static_cast<int>(i) * 3] = v[i];
                keys.push_back(static_cast<int>(i) * 3);
                values.push_back(v[i]);
                if (i < w.size())
                {
                    together.push_back(mixed()(v[i], w[i]));
                }
                if (i != 0u)
                {
                    neighbors.push_back(mixed()(v[i - 1u], v[i]));
                }
            }

            right = ( both_ways(m | views::keys, of(keys))      &&
                      both_ways(m | views::values, of(values))  &&
                      same(m | views::values | views::filter(is_odd()),
                           of(kept(values, is_odd())))          &&
                      same(views::zip_transform(mixed(), v, l),
                           of(together))                        &&
                      same(v | views::pairwise_transform(mixed()),
                           of(neighbors)) );

            // the tuples: each element with its index, and beside the other's
            std::ptrdiff_t at       = 0;
            auto           numbered = l | views::enumerate;
            auto           end      = numbered.end();
            for (auto it = numbered.begin(); it != end; ++it)
            {
                right = ( right                        &&
                          (re_std::get<0>(*it) == at)  &&
                          (re_std::get<1>(*it) ==
                           w[static_cast<std::size_t>(at)]) );
                ++at;
            }
            std::size_t both   = 0u;
            auto        zipped = views::zip(v, l);
            auto        last   = zipped.end();
            for (auto it = zipped.begin(); it != last; ++it)
            {
                right = ( right                             &&
                          (re_std::get<0>(*it) == v[both])  &&
                          (re_std::get<1>(*it) == w[both]) );
                re_std::get<0>(*it) = 7;
                ++both;
            }
            right = ( right                                          &&
                      (at == static_cast<std::ptrdiff_t>(w.size()))  &&
                      (both == ((v.size() < w.size()) ? v.size()
                                                      : w.size()))   &&
                      ( (both == 0u) ||
                        (v[0] == 7) ) );
        }
        D_TEST_REQUIRE(right);

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // taken apart by name, as the language does std's tuples and arrays
        const ints     v   = { 5, 6, 7 };
        std::ptrdiff_t sum = 0;
        for (const auto [index, value] : v | views::enumerate)
        {
            sum += index * value;
        }
        re_std::array<int, 2> two = {{ 1, 2 }};
        auto& [first, second] = two;
        second += first;
        D_TEST_REQUIRE(sum == 20);
        D_TEST_REQUIRE(two[1] == 3);
#endif

        return true;
    }

    bool tests_views_copies()
    {
        // a view that holds its elements, copied after its first begin(): the
        // position found then is of the first view's element, not the copy's
        auto one   = views::single(5) | views::filter(is_odd());
        bool right = (*one.begin() == 5);
        auto two   = one;
        right      = ( right &&
                       (&*two.begin() != &*one.begin()) );

        auto three = views::single(5) | views::drop(0);
        right      = ( right && (*three.begin() == 5) );
        auto four  = three;
        right      = ( right &&
                       (&*four.begin() != &*three.begin()) );

        // a view of a vector given away, and a const view
        const auto held = ints({ 1, 2, 3, 4 }) | views::filter(is_odd());
        right           = ( right &&
                            (forward_walk(held) == numbers({ 1, 3 })) );
        D_TEST_REQUIRE(right);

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

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_views_forward, "forward over any range"),
        D_TEST_CASE(tests_views_backward, "back over what steps back"),
        D_TEST_CASE(tests_views_jumps, "jumps over what jumps"),
        D_TEST_CASE(tests_views_join, "join and join_with"),
        D_TEST_CASE(tests_views_tuples, "views of tuples"),
        D_TEST_CASE(tests_views_copies, "copies of a view")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "views",
          "re_std's views against plain loops",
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
        "the views",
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
