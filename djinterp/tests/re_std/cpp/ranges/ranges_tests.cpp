/*******************************************************************************
* djinterp [re_std]                                             ranges_tests.cpp
*
*   re_std's views over random vectors, lists, forward lists and streams, each
* held to the same thing worked out by a plain loop: forward, back wherever the
* elements can be walked back, and by jumps wherever they can be jumped to; and
* what a view can be asked, what it asks of its function, and what is left when
* it is copied. In DTest's C face, so that it runs at each level the views have
* code for.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/ranges/ranges_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <sstream>  // std::istringstream
// djinterp
#include "./ranges_tests.hpp"  // the functions, the walks
// re_std
#include "../../../../inc/re_std/cpp/array/array_umbrella"  // re_std::array


NS_DJINTERP
NS_TESTING

namespace
{
    namespace ranges = re_std::ranges;
    namespace views  = re_std::views;

    using ints = std::vector<int>;
    using rows = std::vector<ints>;

    // of
    //   function: a row's numbers, or a list of rows'.
    numbers
    of(
        const ints& _values
    )
    {
        return numbers(_values.begin(), _values.end());
    }

    numbers
    of(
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

    // ones
    //   function: each number in a row of its own.
    rows
    ones(
        const ints& _v
    )
    {
        rows out;
        for (int x : _v)
        {
            out.push_back(ints(1u, x));
        }

        return out;
    }

    // the plain loops --------------------------------------------------------

    ints
    slice(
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

    ints
    reversed(
        const ints& _v
    )
    {
        return ints(_v.rbegin(), _v.rend());
    }

    template<typename Pred>
    ints
    kept(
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
    std::size_t
    leading(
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

    ints
    squares(
        const ints& _v
    )
    {
        ints out;
        for (int x : _v)
        {
            out.push_back(x * x);
        }

        return out;
    }

    // eightfold
    //   function: what mixed gives of each number and itself.
    ints
    eightfold(
        const ints& _v
    )
    {
        ints out;
        for (int x : _v)
        {
            out.push_back(x * 8);
        }

        return out;
    }

    ints
    strided(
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

    rows
    chunks(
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

    rows
    windows(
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

    ints
    windows_mixed(
        const ints& _v,
        int         _n
    )
    {
        ints out;
        for (const ints& row : windows(_v, _n))
        {
            out.push_back((_n == 2) ? mixed()(row[0], row[1])
                                    : mixed()(row[0], row[1], row[2]));
        }

        return out;
    }

    rows
    runs(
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

    // pieces
    //   function: what is between the places where a pattern is, the first
    // place first.
    rows
    pieces(
        const ints& _v,
        const ints& _pattern
    )
    {
        rows out;
        if (_v.empty())
        {
            return out;
        }
        out.push_back(ints());

        std::size_t i = 0u;
        while (i < _v.size())
        {
            if (slice(_v, i, i + _pattern.size()) == _pattern)
            {
                out.push_back(ints());
                i += _pattern.size();
            }
            else
            {
                out.back().push_back(_v[i]);
                ++i;
            }
        }

        return out;
    }

    ints
    joined(
        const rows& _rows,
        const ints& _between
    )
    {
        ints out;
        for (std::size_t i = 0u; i < _rows.size(); ++i)
        {
            if (i != 0u)
            {
                out.insert(out.end(), _between.begin(), _between.end());
            }
            out.insert(out.end(), _rows[i].begin(), _rows[i].end());
        }

        return out;
    }

    // beside
    //   function: each number beside the other's of the same place.
    rows
    beside(
        const ints& _v,
        const ints& _w
    )
    {
        rows out;
        for (std::size_t i = 0u; ( (i < _v.size()) && (i < _w.size()) ); ++i)
        {
            out.push_back({ _v[i], _w[i] });
        }

        return out;
    }

    // from
    //   function: as many numbers as are asked, upward from the first.
    ints
    from(
        int         _first,
        std::size_t _count
    )
    {
        ints out;
        for (std::size_t i = 0u; i < _count; ++i)
        {
            out.push_back(_first + static_cast<int>(i));
        }

        return out;
    }

    // products
    //   function: each number beside each of the other's.
    rows
    products(
        const ints& _v,
        const ints& _w
    )
    {
        rows out;
        for (int x : _v)
        {
            for (int y : _w)
            {
                out.push_back({ x, y });
            }
        }

        return out;
    }

    // the views against them -------------------------------------------------

    // says_empty
    //   function: whether a view says that it is empty, where it can be asked;
    // where it cannot, as one that is read once cannot, what is wanted.
    template<typename View>
    auto
    says_empty(
        View& _view,
        bool,
        int
    )
        -> decltype(static_cast<bool>(_view.empty()))
    {
        return static_cast<bool>(_view.empty());
    }

    template<typename View>
    bool
    says_empty(
        View&,
        bool _want,
        long
    )
    {
        return _want;
    }

    // same
    //   function: whether a view gives the numbers wanted forward.
    template<typename View>
    bool
    same(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (says_empty(_view, _want.empty(), 0) == _want.empty()) &&
                 (forward_walk(_view) == _want) );
    }

    // both_ways
    //   function: the same, forward and back.
    template<typename View>
    bool
    both_ways(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (same(_view, _want)) &&
                 (backward_walk(_view) == _want) );
    }

    // every_way
    //   function: the same, forward, back and by jumps, and how many.
    template<typename View>
    bool
    every_way(
        View&&         _view,
        const numbers& _want
    )
    {
        return ( (both_ways(_view, _want))  &&
                 (jumps_agree(_view))       &&
                 (static_cast<std::ptrdiff_t>(_view.size()) ==
                  (_view.end() - _view.begin())) );
    }

    constexpr unsigned ROUNDS = 300u;

    // what any range has: one step forward
    template<typename Range>
    bool
    forward_views(
        const ints& _v,
        int         _n,
        int         _k
    )
    {
        Range             r(_v.begin(), _v.end());
        const std::size_t n    = static_cast<std::size_t>(_n);
        const std::size_t low  = leading(_v, is_small());
        const int         all  = static_cast<int>(_v.size());
        const int         some = (_n < all) ? _n : all;

        return ( same(r | views::take(_n), of(slice(_v, 0u, n)))            &&
                 same(r | views::drop(_n), of(slice(_v, n, _v.size())))     &&
                 same(r | views::filter(is_odd()), of(kept(_v, is_odd())))  &&
                 same(r | views::take_while(is_small()),
                      of(slice(_v, 0u, low)))                               &&
                 same(r | views::drop_while(is_small()),
                      of(slice(_v, low, _v.size())))                        &&
                 same(r | views::transform(squared()), of(squares(_v)))     &&
                 same(r | views::stride(_k), of(strided(_v, _k)))           &&
                 same(r | views::chunk(_k), of(chunks(_v, _k)))             &&
                 same(r | views::slide(_k), of(windows(_v, _k)))            &&
                 same(r | views::chunk_by(ascending()), of(runs(_v)))       &&
                 same(r | views::split(0), of(pieces(_v, { 0 })))           &&
                 same(r | views::lazy_split(0), of(pieces(_v, { 0 })))      &&
                 same(r | views::common, of(_v))                            &&
                 same(r | views::as_const, of(_v))                          &&
                 same(r | views::as_rvalue, of(_v))                         &&
                 same(r | views::cache_latest, of(_v))                      &&
                 same(r | views::to_input, of(_v))                          &&
                 same(r | views::enumerate,
                      of(beside(from(0, _v.size()), _v)))                   &&
                 same(r | views::pairwise, of(windows(_v, 2)))              &&
                 same(r | views::pairwise_transform(mixed()),
                      of(windows_mixed(_v, 2)))                             &&
                 same(views::counted(r.begin(), some),
                      of(slice(_v, 0u, n))) );
    }

    // what a range that steps back has as well
    template<typename Range>
    bool
    backward_views(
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
                 both_ways(r | views::pairwise, of(windows(_v, 2)))         &&
                 both_ways(r | views::reverse | views::reverse, of(_v))     &&
                 // over ends that are iterators, and ones that are not
                 both_ways(r | views::filter(is_odd()) | views::reverse,
                           of(reversed(odd)))                               &&
                 both_ways(r | views::take(_n) | views::reverse,
                           of(reversed(head)))                              &&
                 same(r | views::take(_n) | views::common, of(head))        &&
                 both_ways(r | views::stride(_k) | views::reverse,
                           of(reversed(strided(_v, _k)))) );
    }

    // what a range that jumps has as well
    bool
    jumping_views(
        ints& _v,
        ints& _w,
        int   _n,
        int   _k
    )
    {
        const std::size_t n    = static_cast<std::size_t>(_n);
        const ints        head = slice(_v, 0u, n);
        const int         some = static_cast<int>(head.size());
        ints              both = _v;
        both.insert(both.end(), _w.begin(), _w.end());

        return ( every_way(_v | views::take(_n), of(head))               &&
                 every_way(_v | views::drop(_n),
                           of(slice(_v, n, _v.size())))                  &&
                 every_way(_v | views::reverse, of(reversed(_v)))        &&
                 every_way(_v | views::transform(squared()),
                           of(squares(_v)))                              &&
                 every_way(_v | views::stride(_k), of(strided(_v, _k)))  &&
                 every_way(_v | views::chunk(_k), of(chunks(_v, _k)))    &&
                 every_way(_v | views::slide(_k), of(windows(_v, _k)))   &&
                 every_way(_v | views::as_const, of(_v))                 &&
                 every_way(_v | views::as_rvalue, of(_v))                &&
                 every_way(_v | views::enumerate,
                           of(beside(from(0, _v.size()), _v)))           &&
                 every_way(_v | views::pairwise, of(windows(_v, 2)))     &&
                 every_way(_v | views::pairwise_transform(mixed()),
                           of(windows_mixed(_v, 2)))                     &&
                 every_way(views::counted(_v.begin(), some), of(head))   &&
                 every_way(views::zip(_v, _w), of(beside(_v, _w)))       &&
                 every_way(views::zip_transform(mixed(), _v, _v),
                           of(eightfold(_v)))                            &&
                 every_way(views::cartesian_product(_v, _w),
                           of(products(_v, _w)))                         &&
                 every_way(views::concat(_v, _w), of(both))              &&
                 every_way(views::iota(0, _n) | views::stride(_k),
                           of(strided(from(0, n), _k))) );
    }

    bool
    tests_views_forward()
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

    bool
    tests_views_backward()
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

    bool
    tests_views_jumps()
    {
        std::mt19937 random(2028u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            ints      v = random_values(random, 7u);
            ints      w = random_values(random, 4u);
            const int n = static_cast<int>(random() % 7u);
            const int k = 1 + static_cast<int>(random() % 4u);

            right = jumping_views(v, w, n, k);
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    // what is read once: a stream of the same numbers for each view
    bool
    tests_views_read_once()
    {
        std::mt19937 random(2029u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            const ints        v   = random_values(random, 9u);
            const int         n   = static_cast<int>(random() % 7u);
            const int         k   = 1 + static_cast<int>(random() % 4u);
            const std::size_t low = leading(v, is_small());

            std::string text;
            for (int x : v)
            {
                text += std::to_string(x) + " ";
            }
            std::istringstream in[16];
            for (std::istringstream& one : in)
            {
                one.str(text);
            }

            right = (
                same(views::istream<int>(in[0]), of(v))                     &&
                same(views::istream<int>(in[1]) | views::take(n),
                     of(slice(v, 0u, static_cast<std::size_t>(n))))         &&
                same(views::istream<int>(in[2]) | views::drop(n),
                     of(slice(v, static_cast<std::size_t>(n), v.size())))   &&
                same(views::istream<int>(in[3]) | views::filter(is_odd()),
                     of(kept(v, is_odd())))                                 &&
                same(views::istream<int>(in[4]) |
                         views::transform(squared()),
                     of(squares(v)))                                        &&
                same(views::istream<int>(in[5]) |
                         views::take_while(is_small()),
                     of(slice(v, 0u, low)))                                 &&
                same(views::istream<int>(in[6]) |
                         views::drop_while(is_small()),
                     of(slice(v, low, v.size())))                           &&
                same(views::istream<int>(in[7]) | views::stride(k),
                     of(strided(v, k)))                                     &&
                same(views::istream<int>(in[8]) | views::chunk(k),
                     of(chunks(v, k)))                                      &&
                same(views::istream<int>(in[9]) | views::lazy_split(0),
                     of(pieces(v, { 0 })))                                  &&
                same(views::istream<int>(in[10]) | views::enumerate,
                     of(beside(from(0, v.size()), v)))                      &&
                same(views::istream<int>(in[11]) | views::as_const, of(v))  &&
                same(views::istream<int>(in[12]) | views::as_rvalue,
                     of(v))                                                 &&
                same(views::istream<int>(in[13]) | views::cache_latest,
                     of(v))                                                 &&
                same(views::zip(views::istream<int>(in[14]), v),
                     of(beside(v, v)))                                      &&
                same(views::concat(v, views::istream<int>(in[15])),
                     of(joined({ v, v }, ints()))) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_views_joined()
    {
        std::mt19937 random(2030u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            rows r(random() % 5u);
            // an empty row as often as another
            for (ints& row : r)
            {
                row = random_values(random, 2u);
            }
            const ints between = random_values(random, 2u);
            const ints v       = random_values(random, 12u);
            const ints pattern = { static_cast<int>(random() % 3u),
                                   static_cast<int>(random() % 3u) };

            right = (
                both_ways(r | views::join, of(joined(r, ints())))         &&
                both_ways(r | views::join_with(9), of(joined(r, { 9 })))  &&
                both_ways(r | views::join_with(between),
                          of(joined(r, between)))                         &&
                both_ways(r | views::join_with(9) | views::reverse,
                          of(reversed(joined(r, { 9 }))))                 &&
                same(r | views::transform(copied()) | views::join,
                     of(joined(r, ints())))                               &&
                same(r | views::transform(copied()) | views::join_with(9),
                     of(joined(r, { 9 })))                                &&
                same(v | views::split(pattern), of(pieces(v, pattern)))   &&
                same(v | views::lazy_split(pattern),
                     of(pieces(v, pattern)))                              &&
                // what was split is joined again
                same(v | views::split(0) | views::join_with(0), of(v)) );
        }
        D_TEST_REQUIRE(right);

        return true;
    }

    bool
    tests_views_of_several()
    {
        std::mt19937 random(2031u);
        bool         right = true;
        for (unsigned round = 0u; ( (round < ROUNDS) && (right) ); ++round)
        {
            ints                   v = random_values(random, 5u);
            ints                   w = random_values(random, 5u);
            std::list<int>         l(w.begin(), w.end());
            std::forward_list<int> f(v.begin(), v.end());

            rows three;
            for (const ints& pair : products(w, v))
            {
                for (int x : w)
                {
                    three.push_back({ pair[0], pair[1], x });
                }
            }
            ints together;
            for (const ints& pair : beside(w, v))
            {
                together.push_back(mixed()(pair[0], pair[1]));
            }
            rows triple;
            for (const ints& pair : beside(v, w))
            {
                triple.push_back({ pair[0], pair[1], pair[0] });
            }

            right = (
                same(views::zip(v, l), of(beside(v, w)))                   &&
                same(views::zip(v, l, f), of(triple))                      &&
                same(views::zip(l), of(ones(w)))                           &&
                same(views::zip_transform(mixed(), l, f), of(together))    &&
                same(views::cartesian_product(f, l), of(products(v, w)))   &&
                both_ways(views::cartesian_product(l, v, w), of(three))    &&
                both_ways(views::concat(l, v), of(joined({ w, v }, {})))   &&
                same(views::concat(f, l, v), of(joined({ v, w, v }, {})))  &&
                same(views::concat(ints(), l), of(w))                      &&
                same(v | views::adjacent_transform<3>(mixed()),
                     of(windows_mixed(v, 3))) );
        }
        D_TEST_REQUIRE(right);

        // of no range: no element, and one that is empty
        D_TEST_REQUIRE(forward_walk(views::zip()).empty());
        D_TEST_REQUIRE(forward_walk(views::cartesian_product()) ==
                       numbers({ row_mark }));

        return true;
    }

    // the elements of tuples, and what is written through them
    bool
    tests_views_of_tuples()
    {
        std::map<int, int> squares_of;
        for (int i = 0; i < 5; ++i)
        {
            squares_of[i] = i * i;
        }

        D_TEST_REQUIRE(both_ways(squares_of | views::keys,
                                 of(ints({ 0, 1, 2, 3, 4 }))));
        D_TEST_REQUIRE(both_ways(squares_of | views::values,
                                 of(ints({ 0, 1, 4, 9, 16 }))));
        D_TEST_REQUIRE(same(squares_of | views::values |
                                views::filter(is_odd()),
                            of(ints({ 1, 9 }))));

        // through what zip gives the elements themselves are written to
        ints           v = { 1, 2, 3 };
        std::list<int> l = { 4, 5 };
        auto           zipped = views::zip(v, l);
        auto           last   = zipped.end();
        for (auto it = zipped.begin(); it != last; ++it)
        {
            re_std::get<0>(*it) += 10;
            re_std::get<1>(*it) = 0;
        }
        D_TEST_REQUIRE(v == ints({ 11, 12, 3 }));
        D_TEST_REQUIRE(l == std::list<int>({ 0, 0 }));

        for (auto&& value : squares_of | views::values)
        {
            value = 7;
        }
        D_TEST_REQUIRE(squares_of[3] == 7);

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // taken apart by name, as the language does std's tuples and arrays
        std::ptrdiff_t sum = 0;
        for (const auto [index, value] : v | views::enumerate)
        {
            sum += index * value;
        }
        D_TEST_REQUIRE(sum == 18);

        re_std::array<int, 2> two = {{ 1, 2 }};
        auto& [first, second] = two;
        second += first;
        D_TEST_REQUIRE(two[1] == 3);
    #endif

        return true;
    }

    // the views that are of no range
    bool
    tests_views_made()
    {
        bool right = true;
        for (int n = 0; n < 6; ++n)
        {
            const std::size_t count = static_cast<std::size_t>(n);

            right = (
                right                                                 &&
                every_way(views::iota(3, 3 + n), of(from(3, count)))  &&
                every_way(views::indices(n), of(from(0, count)))      &&
                every_way(views::repeat(7, n), of(ints(count, 7)))    &&
                every_way(views::repeat(7) | views::take(n),
                          of(ints(count, 7)))                         &&
                same(views::iota(3) | views::take(n), of(from(3, count))) );
        }
        D_TEST_REQUIRE(right);

        D_TEST_REQUIRE(every_way(views::single(5), of(ints({ 5 }))));
        D_TEST_REQUIRE(every_way(ranges::empty_view<int>(), numbers()));
    #if RE_STD_LANG_IS_CPP14_OR_HIGHER
        D_TEST_REQUIRE(every_way(views::empty<int>, numbers()));
        D_TEST_REQUIRE(both_ways(std::map<int, int>({ { 1, 2 }, { 3, 4 } }) |
                                     views::elements<1>,
                                 of(ints({ 2, 4 }))));
        D_TEST_REQUIRE(every_way(ints({ 1, 2, 3, 4 }) | views::adjacent<3>,
                                 of(windows({ 1, 2, 3, 4 }, 3))));
    #else
        D_TEST_REQUIRE(every_way(views::empty<int>(), numbers()));
        D_TEST_REQUIRE(both_ways(std::map<int, int>({ { 1, 2 }, { 3, 4 } }) |
                                     views::elements<1>(),
                                 of(ints({ 2, 4 }))));
        D_TEST_REQUIRE(every_way(ints({ 1, 2, 3, 4 }) | views::adjacent<3>(),
                                 of(windows({ 1, 2, 3, 4 }, 3))));
    #endif

        // letters count too, and iterators
        D_TEST_REQUIRE(same(views::iota('a', 'e'),
                            of(ints({ 'a', 'b', 'c', 'd' }))));
        const ints v = { 1, 2, 3 };
        int        n = 0;
        for (auto at : views::iota(v.begin(), v.end()))
        {
            n = n * 10 + *at;
        }
        D_TEST_REQUIRE(n == 123);

        return true;
    }

    bool
    tests_views_copies()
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

        // a view of a vector given away is moved, and no copy is made
        ints       given = { 1, 2, 3, 4 };
        const int* at    = given.data();
        auto       owner = views::all(re_std::move(given));
        right            = ( right && (owner.data() == at) );
        auto       moved = re_std::move(owner);
        right            = ( right                 &&
                             (moved.data() == at)  &&
                             (same(re_std::move(moved) |
                                       views::filter(is_odd()),
                                   of(ints({ 1, 3 })))) );
        right            = ( right &&
                             (!std::is_copy_constructible<
                                 decltype(owner)>::value) );
        D_TEST_REQUIRE(right);

        return true;
    }

    // counting
    //   functor: a square, and how often one was worked out.
    struct counting
    {
        int* count;

        int
        operator()(
            int _x
        ) const
        {
            ++*count;

            return _x * _x;
        }
    };

    // what is asked of a function, and how often
    bool
    tests_views_ask()
    {
        ints v     = { 1, 2, 3, 4 };
        int  count = 0;

        // read twice, by filter and by who walks: once for each with the
        // latest kept
        D_TEST_REQUIRE(same(v | views::transform(counting{ &count }) |
                                views::filter(is_odd()),
                            of(ints({ 1, 9 }))));
        D_TEST_REQUIRE(count > 4);
        count = 0;
        D_TEST_REQUIRE(forward_walk(
                           v | views::transform(counting{ &count }) |
                               views::cache_latest |
                               views::filter(is_odd())) ==
                       of(ints({ 1, 9 })));
        D_TEST_REQUIRE(count == 4);

        // nothing before the first element is read
        count      = 0;
        auto later = v | views::transform(counting{ &count });
        D_TEST_REQUIRE(count == 0);
        D_TEST_REQUIRE(later.size() == 4u);
        D_TEST_REQUIRE(later[3] == 16);
        D_TEST_REQUIRE(count == 1);

        // a pipe of adaptors alone, given a range later
        const auto odd_squares = views::filter(is_odd()) |
                                 views::transform(squared()) |
                                 views::reverse;
        D_TEST_REQUIRE(same(v | odd_squares, of(ints({ 9, 1 }))));
        D_TEST_REQUIRE(same(odd_squares(v), of(ints({ 9, 1 }))));

        return true;
    }

    // what a view can be asked: view_interface's
    bool
    tests_views_members()
    {
        ints v     = { 1, 2, 3, 4 };
        auto after = v | views::drop(1);

        D_TEST_REQUIRE(static_cast<bool>(after));
        D_TEST_REQUIRE(!after.empty());
        D_TEST_REQUIRE(after.size() == 3u);
        D_TEST_REQUIRE(after.front() == 2);
        D_TEST_REQUIRE(after.back() == 4);
        D_TEST_REQUIRE(after[1] == 3);
        D_TEST_REQUIRE(*after.cbegin() == 2);
        D_TEST_REQUIRE((after.cend() - after.cbegin()) == 3);
        after.front() = 20;
        D_TEST_REQUIRE(v[1] == 20);

        // begin and its kin, of ranges
        D_TEST_REQUIRE(*ranges::begin(v) == 1);
        D_TEST_REQUIRE((ranges::end(v) - ranges::begin(v)) == 4);
        D_TEST_REQUIRE(*ranges::rbegin(v) == 4);
        D_TEST_REQUIRE(ranges::size(v) == 4u);
        D_TEST_REQUIRE(ranges::ssize(v) == 4);
        D_TEST_REQUIRE(ranges::data(v) == v.data());
        D_TEST_REQUIRE(!ranges::empty(v));
        D_TEST_REQUIRE((std::is_same<decltype(*ranges::cbegin(v)),
                                     const int&>::value));
        int array[3] = { 1, 2, 3 };
        D_TEST_REQUIRE(ranges::size(array) == 3u);
        D_TEST_REQUIRE(*ranges::rbegin(array) == 3);
        D_TEST_REQUIRE((array | views::drop(1)).data() == (array + 1));
        D_TEST_REQUIRE((array | views::drop(1)).back() == 3);
        D_TEST_REQUIRE((array | views::take(2) | views::as_const).back() ==
                       2);

        // a subrange is taken apart, and is put together of its parts
        ranges::subrange<ints::iterator> part(v.begin() + 1, v.end());
        D_TEST_REQUIRE(part.size() == 3u);
        D_TEST_REQUIRE(re_std::get<0>(part) == (v.begin() + 1));
        D_TEST_REQUIRE(*part.next(2).begin() == 4);
        D_TEST_REQUIRE(part.prev().size() == 4u);
        part.advance(1);
        D_TEST_REQUIRE(*part.begin() == 3);

        return true;
    }

    // the kind of a view, by that of its range
    bool
    tests_views_kinds()
    {
        using list_ref    = std::list<int>&;
        using forward_ref = std::forward_list<int>&;
        using vector_ref  = ints&;

        // the element that each gives
        D_TEST_REQUIRE((std::is_same<
            re_std::range_reference_t<decltype(
                std::declval<vector_ref>() | views::as_rvalue)>,
            int&&>::value));
        D_TEST_REQUIRE((std::is_same<
            re_std::range_reference_t<decltype(
                std::declval<vector_ref>() | views::as_const)>,
            const int&>::value));
        D_TEST_REQUIRE((std::is_same<
            re_std::range_value_t<decltype(
                views::zip(std::declval<vector_ref>(),
                           std::declval<list_ref>()))>,
            re_std::tuple<int, int> >::value));

        // how it is gone through
        D_TEST_REQUIRE((re_std::random_access_range<decltype(
            std::declval<vector_ref>() |
                views::transform(squared()))>::value));
        D_TEST_REQUIRE((!re_std::random_access_range<decltype(
            std::declval<list_ref>() |
                views::transform(squared()))>::value));
        D_TEST_REQUIRE((re_std::bidirectional_range<decltype(
            std::declval<list_ref>() | views::chunk(2))>::value));
        D_TEST_REQUIRE((!re_std::bidirectional_range<decltype(
            std::declval<forward_ref>() | views::chunk(2))>::value));
        D_TEST_REQUIRE((!re_std::forward_range<decltype(
            std::declval<vector_ref>() | views::to_input)>::value));
        D_TEST_REQUIRE((re_std::contiguous_range<decltype(
            std::declval<int(&)[4]>() | views::drop(1) |
                views::take(1))>::value));

        // whether it can be const, whose iterators outlive it, and how many
        // elements it has
        D_TEST_REQUIRE((!re_std::range<const decltype(
            std::declval<vector_ref>() | views::filter(is_odd()))>::value));
        D_TEST_REQUIRE((re_std::borrowed_range<decltype(
            std::declval<vector_ref>() | views::drop(1))>::value));
        D_TEST_REQUIRE((!re_std::borrowed_range<decltype(
            std::declval<vector_ref>() |
                views::transform(squared()))>::value));
        D_TEST_REQUIRE((!re_std::sized_range<decltype(
            std::declval<forward_ref>() | views::drop(1))>::value));

        // what is no range is no view's, and no view is made of a list that is
        // given away but one that owns it
        D_TEST_REQUIRE((!re_std::range<int>::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(views::all(std::list<int>())),
            ranges::owning_view<std::list<int> > >::value));
        D_TEST_REQUIRE((std::is_same<
            decltype(views::all(std::declval<list_ref>())),
            ranges::ref_view<std::list<int> > >::value));

        // a function that has nothing in it takes no room, at any level
        D_TEST_REQUIRE(sizeof(std::declval<vector_ref>() |
                                  views::transform(squared())) ==
                       sizeof(ints*));
        D_TEST_REQUIRE(sizeof(views::iota(1)) == sizeof(int));
        D_TEST_REQUIRE(sizeof(views::repeat(1)) == sizeof(int));

        return true;
    }

    // at compile time
    bool
    tests_views_constant()
    {
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto sum = [](const auto&... _numbers)
        {
            const int values[] = { _numbers... };
            int       out      = 0;
            for (int x : values | views::filter(is_odd())
                                | views::transform(squared())
                                | views::reverse
                                | views::take(2))
            {
                out = out * 100 + x;
            }

            return out;
        };
        static_assert(sum(1, 2, 3, 4, 5) == 2509, "in a constant expression");

        constexpr auto lots = []()
        {
            int out = 0;
            for (auto [i, j] : views::cartesian_product(views::iota(0, 3),
                                                        views::iota(5, 7)))
            {
                out += i * j;
            }
            for (auto row : views::iota(0, 7) | views::chunk(3))
            {
                out = out * 10 + *row.begin();
            }

            return out;
        };
        static_assert(lots() == 33036, "of two, and of rows");
        D_TEST_REQUIRE(sum(7, 1) == 149);
    #endif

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

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_views_forward, "forward over any range"),
        D_TEST_CASE(tests_views_backward, "back over what steps back"),
        D_TEST_CASE(tests_views_jumps, "jumps over what jumps"),
        D_TEST_CASE(tests_views_read_once, "over what is read once"),
        D_TEST_CASE(tests_views_joined, "rows joined, and split again"),
        D_TEST_CASE(tests_views_of_several, "of several ranges"),
        D_TEST_CASE(tests_views_of_tuples, "of the parts of tuples"),
        D_TEST_CASE(tests_views_made, "of no range at all"),
        D_TEST_CASE(tests_views_copies, "copies of a view"),
        D_TEST_CASE(tests_views_ask, "what a function is asked"),
        D_TEST_CASE(tests_views_members, "what a view can be asked"),
        D_TEST_CASE(tests_views_kinds, "the kinds of views"),
        D_TEST_CASE(tests_views_constant, "in a constant expression")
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
