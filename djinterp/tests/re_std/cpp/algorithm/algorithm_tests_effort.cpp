/*******************************************************************************
* djinterp [re_std]                                   algorithm_tests_effort.cpp
*
*   re_std's algorithms, block "effort": what mixes, by how often each order
* comes, with a generator that gives two numbers as with one that gives many;
* how often what sorts, divides and compares calls the function that it is
* given; and the sorts in constant expressions.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_effort.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
// std
#include <algorithm>  // std::next_permutation
#include <cstddef>    // std::ptrdiff_t
#include <iterator>   // std::istream_iterator
#include <sstream>    // std::istringstream
#include <vector>     // std::vector
// re_std
#include "../../../../inc/re_std/cpp/algorithm/algorithm"  // tested here
#include "../../../../inc/re_std/cpp/random/random"        // minstd_rand


NS_DJINTERP
NS_TESTING

namespace
{
    // DCoin
    //   class: a generator that gives two numbers, 3 and 4.
    class DCoin
    {
    public:
        typedef unsigned result_type;

        DCoin()
            : m_source(9u)
        {}

        static
        RE_STD_CONSTEXPR
        result_type
        min()
        {
            return 3u;
        }

        static
        RE_STD_CONSTEXPR
        result_type
        max()
        {
            return 4u;
        }

        result_type
        operator()()
        {
            return 3u +
                   static_cast<unsigned>((m_source() >> 9) & 1u);
        }

    private:
        re_std::minstd_rand m_source;
    };

    // m_mixes
    //   function: whether each order of three, and each two of four, of a range
    // that is gone through again or once, comes about as often as another.
    template<typename Generator>
    bool
    m_mixes(
        Generator _random
    )
    {
        const int rounds   = 12000;
        int       orders[6] = { 0, 0, 0, 0, 0, 0 };
        int       again[4]  = { 0, 0, 0, 0 };
        int       once[4]   = { 0, 0, 0, 0 };
        const int four[4]   = { 0, 1, 2, 3 };
        for (int round = 0; round < rounds; ++round)
        {
            int three[3] = { 0, 1, 2 };
            int order[3] = { 0, 1, 2 };
            int number   = 0;
            re_std::shuffle(three, three + 3, _random);
            while (!std::equal(order, order + 3, three))
            {
                std::next_permutation(order, order + 3);
                ++number;
            }
            ++orders[number];

            int two[2] = { 0, 0 };
            re_std::sample(four, four + 4, two, 2, _random);
            ++again[two[0]];
            ++again[two[1]];
            std::istringstream text("0 1 2 3");
            re_std::sample(std::istream_iterator<int>(text),
                           std::istream_iterator<int>(),
                           two,
                           2,
                           _random);
            ++once[two[0]];
            ++once[two[1]];
        }

        bool right = true;
        for (int i = 0; i < 6; ++i)
        {
            right = ( (right) && (orders[i] > 1800) && (orders[i] < 2200) );
        }
        for (int i = 0; i < 4; ++i)
        {
            right = ( (right)            &&
                      (again[i] > 5700)  &&
                      (again[i] < 6300)  &&
                      (once[i] > 5700)   &&
                      (once[i] < 6300) );
        }

        return right;
    }

    // DCounted
    //   struct: an order, an equality and a predicate that count their calls.
    struct DCounted
    {
        unsigned long* calls;

        bool
        operator()(
            int _a,
            int _b
        ) const
        {
            ++*calls;

            return _a < _b;
        }

        bool
        operator()(
            int _a
        ) const
        {
            ++*calls;

            return ( (_a % 2) != 0 );
        }
    };

    // m_kind
    //   function: so many numbers in the order of a kind.
    std::vector<int>
    m_kind(
        int _kind,
        int _size
    )
    {
        std::vector<int> out;
        for (int i = 0; i < _size; ++i)
        {
            const int of[5] = { i,
                                _size - i,
                                7,
                                i % 2,
                                (i < (_size / 2)) ? i : (_size - i) };
            out.push_back(of[_kind]);
        }

        return out;
    }

    // DAmount
    //   class: a count that does nothing but convert to a number.
    class DAmount
    {
    public:
        explicit
        DAmount(
            unsigned _number
        )
            : m_number(_number)
        {}

        operator unsigned() const
        {
            return m_number;
        }

    private:
        DAmount& operator--();
        void operator>(int) const;

        unsigned m_number;
    };

    // m_one
    //   function: 1, each time.
    int
    m_one()
    {
        return 1;
    }

    // m_add
    //   function: adds 2 to an element.
    void
    m_add(
        int& _value
    )
    {
        _value += 2;

        return;
    }

    // DForward
    //   class: an iterator over numbers that only goes forward.
    class DForward
    {
    public:
        typedef std::forward_iterator_tag iterator_category;
        typedef int                       value_type;
        typedef std::ptrdiff_t            difference_type;
        typedef int*                      pointer;
        typedef int&                      reference;

        explicit
        DForward(
            int* _place = 0
        )
            : m_place(_place)
        {}

        int&
        operator*() const
        {
            return *m_place;
        }

        DForward&
        operator++()
        {
            ++m_place;

            return *this;
        }

        DForward
        operator++(
            int
        )
        {
            const DForward before(*this);
            ++m_place;

            return before;
        }

        int*
        place() const
        {
            return m_place;
        }

        friend
        bool
        operator==(
            const DForward& _a,
            const DForward& _b
        )
        {
            return (_a.m_place == _b.m_place);
        }

        friend
        bool
        operator!=(
            const DForward& _a,
            const DForward& _b
        )
        {
            return (_a.m_place != _b.m_place);
        }

    private:
        int* m_place;
    };

    // DCopied
    //   struct: a number that says how often one was made of another.
    struct DCopied
    {
        static int copies;

        int value;

        explicit
        DCopied(
            int _value = 0
        )
            : value(_value)
        {}

        DCopied(
            const DCopied& _other
        )
            : value(_other.value)
        {
            ++copies;
        }

        DCopied&
        operator=(
            const DCopied& _other
        )
        {
            value = _other.value;

            return *this;
        }

        friend
        bool
        operator==(
            const DCopied& _a,
            const DCopied& _b
        )
        {
            return (_a.value == _b.value);
        }
    };

    int DCopied::copies = 0;

    // DSame
    //   struct: whether two numbers are the same; it counts its calls.
    struct DSame
    {
        unsigned long* calls;

        bool
        operator()(
            int _a,
            int _b
        ) const
        {
            ++*calls;

            return (_a == _b);
        }
    };
}  // namespace

bool
tests_algorithm_mixed()
{
    D_TEST_REQUIRE(m_mixes(re_std::minstd_rand(3u)));
    D_TEST_REQUIRE(m_mixes(DCoin()));

    // more than there are, and none
    DCoin     random;
    const int v[2] = { 1, 2 };
    int       to[3] = { 0, 0, 0 };
    D_TEST_REQUIRE(re_std::sample(v, v + 2, to, 3, random) == (to + 2));
    D_TEST_REQUIRE( (to[0] == 1) && (to[1] == 2) && (to[2] == 0) );
    D_TEST_REQUIRE(re_std::sample(v, v + 2, to, 0, random) == to);

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    // a generator that nobody else has
    re_std::shuffle(to, to + 3, re_std::minstd_rand(5u));
    D_TEST_REQUIRE((to[0] + to[1] + to[2]) == 3);
#endif

    return true;
}

bool
tests_algorithm_effort()
{
    // 2^13 elements at most: log N is 13
    const int size  = 6000;
    bool      right = true;
    for (int kind = 0; kind < 5; ++kind)
    {
        const std::vector<int> v      = m_kind(kind, size);
        std::vector<int>       wanted = v;
        std::sort(wanted.begin(), wanted.end());

        unsigned long    calls = 0u;
        const DCounted   count = { &calls };
        std::vector<int> w     = v;
        re_std::sort(w.begin(), w.end(), count);
        right = ( (right) && (w == wanted) && (calls < (3u * 13u * 6000u)) );
        w     = v;
        calls = 0u;
        re_std::nth_element(w.begin(), w.begin() + 2000, w.end(), count);
        right = ( (right)                      &&
                  (w[2000u] == wanted[2000u])  &&
                  (calls < (12u * 6000u)) );
        w     = v;
        calls = 0u;
        re_std::make_heap(w.begin(), w.end(), count);
        right = ( (right) && (calls <= (3u * 6000u)) );
        calls = 0u;
        re_std::pop_heap(w.begin(), w.end(), count);
        right = ( (right) && (calls <= (2u * 13u)) );
        w     = v;
        calls = 0u;
        re_std::stable_partition(w.begin(), w.end(), count);
        right = ( (right) && (calls == 6000u) );
    }
    D_TEST_REQUIRE(right);

    // two lengths that can be told at once are, and no element looked at
    const int      a[3]  = { 1, 1, 1 };
    const int      b[2]  = { 1, 1 };
    unsigned long  calls = 0u;
    const DCounted count = { &calls };
    D_TEST_REQUIRE(!re_std::equal(a, a + 3, b, b + 2, count));
    D_TEST_REQUIRE(!re_std::is_permutation(a, a + 3, b, b + 2, count));
    D_TEST_REQUIRE(calls == 0u);

    return true;
}

bool
tests_algorithm_counts()
{
    int a[5] = { 0, 0, 0, 0, 0 };
    int b[5] = { 0, 0, 0, 0, 0 };
    D_TEST_REQUIRE(re_std::fill_n(a, DAmount(3u), 7) == (a + 3));
    D_TEST_REQUIRE((a[2] == 7) && (a[3] == 0));
    D_TEST_REQUIRE(re_std::generate_n(a, 2.0, m_one) == (a + 2));
    D_TEST_REQUIRE((a[1] == 1) && (a[2] == 7));
    D_TEST_REQUIRE(re_std::for_each_n(a, DAmount(1u), m_add) == (a + 1));
    D_TEST_REQUIRE((a[0] == 3) && (a[1] == 1));
    D_TEST_REQUIRE(re_std::copy_n(a, DAmount(5u), b) == (b + 5));
    D_TEST_REQUIRE(std::equal(a, a + 5, b));
    D_TEST_REQUIRE(re_std::copy_n(a, -1, b) == b);

    // what comes after the last one that was asked for is still there
    std::istringstream text("1 2 3 4 5");
    int                next = 0;
    re_std::copy_n(std::istream_iterator<int>(text), 3, b);
    text >> next;
    D_TEST_REQUIRE((b[2] == 3) && (next == 4));

    // each element is asked once
    const int     v[9]  = { 1, 2, 1, 1, 2, 1, 1, 1, 2 };
    unsigned long calls = 0u;
    const DSame   same  = { &calls };
    D_TEST_REQUIRE(re_std::search_n(v, v + 9, DAmount(3u), 1) == (v + 5));
    D_TEST_REQUIRE(re_std::search_n(v, v + 9, 3, 1, same) == (v + 5));
    D_TEST_REQUIRE(calls == 8u);
    calls = 0u;
    D_TEST_REQUIRE(re_std::search_n(v, v + 9, 4, 1, same) == (v + 9));
    D_TEST_REQUIRE(calls == 9u);
    D_TEST_REQUIRE(re_std::search_n(v, v + 9, 0, 1, same) == v);

    return true;
}

bool
tests_algorithm_forward()
{
    // shift_right, by each distance, of each length
    bool right = true;
    for (int size = 1; size < 13; ++size)
    {
        for (int by = 0; by < (size + 3); ++by)
        {
            std::vector<int> v = m_kind(0, size);
            std::vector<int> w = v;
            const int        k = (by < size) ? by : size;
            int* const       p = &v[0];
            int* const       q = &w[0];

            right = ( (right)                                            &&
                      (re_std::shift_right(p, p + size, by) == (p + k))  &&
                      (re_std::shift_right(DForward(q),
                                           DForward(q + size),
                                           by).place() == (q + k)) );
            for (int i = k; i < size; ++i)
            {
                right = ( (right) && (v[i] == (i - k)) && (w[i] == (i - k)) );
            }
        }
    }
    D_TEST_REQUIRE(right);

    // partition, which asks each element once
    for (int kind = 0; kind < 5; ++kind)
    {
        std::vector<int> v = m_kind(kind, 11);
        std::vector<int> w = v;
        int* const       p = &v[0];
        int* const       q = &w[0];

        unsigned long  calls = 0u;
        const DCounted odd   = { &calls };
        const int      k     = static_cast<int>(
            re_std::partition(p, p + 11, odd) - p);
        right = ( (right) && (calls == 11u) );
        calls = 0u;
        right = ( (right)                                      &&
                  (re_std::partition(DForward(q),
                                     DForward(q + 11),
                                     odd).place() == (q + k))  &&
                  (calls == 11u) );
        for (int i = 0; i < 11; ++i)
        {
            right = ( (right)                         &&
                      (((v[i] % 2) != 0) == (i < k))  &&
                      (((w[i] % 2) != 0) == (i < k)) );
        }
        calls = 0u;
        right = ( (right)                                   &&
                  (re_std::is_partitioned(p, p + 11, odd))  &&
                  (calls == 11u) );
        std::sort(v.begin(), v.end());
        std::sort(w.begin(), w.end());
        right = ( (right) && (v == w) );
    }
    D_TEST_REQUIRE(right);

    return true;
}

bool
tests_algorithm_copies()
{
    // unique_copy looks at what is there, and copies nothing for itself
    DCopied v[5];
    DCopied to[5];
    for (int i = 0; i < 5; ++i)
    {
        v[i] = DCopied(i / 2);
    }
    DCopied::copies = 0;
    D_TEST_REQUIRE(re_std::unique_copy(v, v + 5, to) == (to + 3));
    D_TEST_REQUIRE((to[0].value == 0) && (to[2].value == 2));
    D_TEST_REQUIRE(DCopied::copies == 0);

    // it can do without both
    std::istringstream text("1 1 2 2 2 1");
    std::vector<int>   out;
    re_std::unique_copy(std::istream_iterator<int>(text),
                        std::istream_iterator<int>(),
                        std::back_inserter(out));
    D_TEST_REQUIRE(out.size() == 3u);
    D_TEST_REQUIRE((out[0] == 1) && (out[1] == 2) && (out[2] == 1));

    return true;
}

bool
tests_algorithm_constant()
{
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    constexpr auto lots = []()
    {
        int a[40] = {};
        for (int i = 0; i < 40; ++i)
        {
            a[i] = (i * 17) % 40;
        }
        re_std::sort(a, a + 40);
        bool right = ( (a[0] == 0) && (a[39] == 39) );

        re_std::minstd_rand random(3u);
        re_std::shuffle(a, a + 40, random);
        re_std::stable_sort(a, a + 40);
        right = ( (right) && (a[0] == 0) && (a[39] == 39) );
        re_std::stable_partition(a, a + 40, [](int _i) { return _i > 19; });
        right = ( (right) && (a[0] == 20) && (a[39] == 19) );
        re_std::inplace_merge(a, a + 20, a + 40);
        right = ( (right) && (a[0] == 0) && (a[39] == 39) );
        re_std::nth_element(a, a + 7, a + 40);
        re_std::partial_sort(a, a + 7, a + 40);

        return ( (right) && (a[6] == 6) && (a[7] == 7) );
    };
    static_assert(lots(), "each of them in a constant expression");
    D_TEST_REQUIRE(lots());
#endif

    return true;
}

NS_END  // testing
NS_END  // djinterp
