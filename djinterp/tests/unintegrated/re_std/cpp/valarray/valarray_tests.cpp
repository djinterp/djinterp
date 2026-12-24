/*******************************************************************************
* djinterp [re_std]                                           valarray_tests.cpp
*
* Tests of re_std's <valarray>.
*
*   Every operator, part and function is held to a loop written out, and what
* std leaves undefined and re_std does not, to what re_std's banners say: an
* array changed by its own element or its own part, an assignment that changes
* the length, and the sum of no elements. Where a class can count, the copies
* and the memory are counted.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/valarray/valarray_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <climits>  // INT_MIN
#include <cstddef>  // size_t
#include <cstdio>   // printf
// re_std
#include "../../../../../inc/re_std/cpp/valarray/valarray"  // tested here
#include "../../../../../inc/re_std/cpp/cmath/cmath"        // sin, pow
#include "../../../../../inc/re_std/cpp/complex/complex"    // complex


namespace
{
    // numbers
    //   type: the array most tests use.
    typedef re_std::valarray<int> numbers;

    // indices
    //   type: a list of indices.
    typedef re_std::valarray<std::size_t> indices;

    /**
     * @brief Makes an array of the numbers from one on.
     *
     * @param[in] _first  the first.
     * @param[in] _count  how many.
     * @return the array.
     */
    numbers counting(
        int         _first,
        std::size_t _count
    )
    {
        numbers result(_count);

        for (std::size_t i = 0u; i < _count; ++i)
        {
            result[i] = _first + static_cast<int>(i);
        }

        return result;
    }

    /**
     * @brief Compares an array with the numbers it should hold.
     *
     * @param[in] _values    the array.
     * @param[in] _expected  the numbers.
     * @return true if it holds them, and no more.
     */
    template<typename Type,
             std::size_t Size>
    bool holds(
        const re_std::valarray<Type>& _values,
        const int (&_expected)[Size]
    )
    {
        bool same = (_values.size() == Size);

        for (std::size_t i = 0u; ( same && (i < Size) ); ++i)
        {
            same = (_values[i] == static_cast<Type>(_expected[i]));
        }

        return same;
    }

    /**
     * @brief Tests the constructors.
     *
     * @return true if each gives what it should.
     */
    bool construction()
    {
        const int     from[4]   = { 7, 8, 9, 10 };
        const int     zeros[3]  = { 0, 0, 0 };
        const int     fives[2]  = { 5, 5 };
        const numbers none;
        const numbers copied(from, 4u);
        const numbers again(copied);
        bool          passed    = ( (none.size() == 0u) &&
                                    (none.begin() == none.end()) );

        passed = passed && holds(numbers(3u), zeros);
        passed = passed && holds(numbers(5, 2u), fives);
        passed = passed && holds(copied, from);
        passed = passed && holds(again, from);
        passed = passed && (again.begin() != copied.begin());
        passed = passed && (numbers(from, 0u).size() == 0u);
        passed = passed && ((copied.end() - copied.begin()) == 4);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        numbers    listed{ 7, 8, 9, 10 };
        const int* memory = listed.begin();
        numbers    moved(re_std::move(listed));

        passed = passed && holds(moved, from);
        passed = passed && (moved.begin() == memory);
        passed = passed && (listed.size() == 0u);
        listed = { 5, 5 };
        passed = passed && holds(listed, fives);
        passed = passed && (re_std::begin(listed) == listed.begin());
        passed = passed && (re_std::end(listed) == listed.end());
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
        re_std::valarray deduced(from, 4u);

        passed = passed && holds(deduced, from);
#endif

        return passed;
    }

    /**
     * @brief Tests that an assignment takes the length too, and what one of a
     *        value and of an array's own part does.
     *
     * @return true if each is right.
     */
    bool assignment()
    {
        const int three[3] = { 1, 2, 3 };
        const int ones[3]  = { 1, 1, 1 };
        const int odd[2]   = { 1, 3 };
        numbers   v        = counting(5, 6u);
        numbers   w;
        bool      passed   = true;

        v      = counting(1, 3u);
        passed = passed && holds(v, three);
        w      = v;
        passed = passed && holds(w, three);
        v      = v[re_std::slice(0u, 2u, 2u)];
        passed = passed && holds(v, odd);
        w      = w[0];
        passed = passed && holds(w, ones);
        w.swap(v);
        passed = passed && holds(w, odd) && holds(v, ones);
        re_std::swap(v, w);
        passed = passed && holds(v, odd) && holds(w, ones);
        w.resize(2u, 7);
        passed = passed && (w.size() == 2u) && (w[1] == 7);
        w.resize(2u);
        passed = passed && (w[0] == 0) && (w[1] == 0);

        return passed;
    }

    /**
     * @brief Tests the operators of numbers and of bits.
     *
     * @return true if each does to every element what it does to an int.
     */
    bool arithmetic()
    {
        const int a[5]   = { 12, -7, 5, 100, 9 };
        const int b[5]   = { 5, 3, -2, 7, 1 };
        const int c[3]   = { 1, 8, 255 };
        const int s[3]   = { 3, 0, 4 };
        numbers   v(a, 5u);
        numbers   w(b, 5u);
        numbers   p(c, 3u);
        numbers   q(s, 3u);
        bool      passed = true;

        for (std::size_t i = 0u; i < 5u; ++i)
        {
            passed = passed && ((v + w)[i] == (a[i] + b[i]));
            passed = passed && ((v - w)[i] == (a[i] - b[i]));
            passed = passed && ((v * w)[i] == (a[i] * b[i]));
            passed = passed && ((v / w)[i] == (a[i] / b[i]));
            passed = passed && ((v % w)[i] == (a[i] % b[i]));
            passed = passed && ((v ^ w)[i] == (a[i] ^ b[i]));
            passed = passed && ((v & w)[i] == (a[i] & b[i]));
            passed = passed && ((v | w)[i] == (a[i] | b[i]));
            passed = passed && ((v - 3)[i] == (a[i] - 3));
            passed = passed && ((3 - v)[i] == (3 - a[i]));
            passed = passed && ((100 / v)[i] == (100 / a[i]));
            passed = passed && ((-v)[i] == -a[i]) && ((+v)[i] == a[i]);
            passed = passed && ((~v)[i] == ~a[i]) && ((!v)[i] == !a[i]);
        }

        for (std::size_t i = 0u; i < 3u; ++i)
        {
            passed = passed && ((p << q)[i] == (c[i] << s[i]));
            passed = passed && ((p >> q)[i] == (c[i] >> s[i]));
            passed = passed && ((p << 2)[i] == (c[i] << 2));
            passed = passed && ((1 << q)[i] == (1 << s[i]));
        }

        numbers t(v);

        t      += w;
        t      -= 1;
        t      *= w;
        t      /= w;
        t      %= 50;
        passed = passed && (t[0] == 16) && (t[1] == -5) && (t[3] == 6);
        t      = p;
        t      <<= q;
        t      >>= 1;
        t      |= 1;
        t      ^= 3;
        t      &= 6;
        passed = passed && (t[0] == (((4 | 1) ^ 3) & 6));

        return passed;
    }

    /**
     * @brief Tests that a value need not be of the elements' type, as the
     *        operators are no templates.
     *
     * @return true if the ints are taken as doubles.
     */
    bool conversion()
    {
        const re_std::valarray<double> v(1.5, 2u);

        return ( ((v * 2)[1] == 3.0)   &&
                 ((1 - v)[0] == -0.5)  &&
                 ((v < 2)[0])          &&
                 (!(2 < v)[0])         &&
                 (re_std::pow(v, 2)[0] == 2.25) );
    }

    /**
     * @brief Tests the comparisons and the two of logic.
     *
     * @return true if each answers for every element.
     */
    bool comparison()
    {
        const int     a[4]   = { 1, 2, 3, 0 };
        const int     b[4]   = { 3, 2, 1, 0 };
        const numbers v(a, 4u);
        const numbers w(b, 4u);
        bool          passed = true;

        for (std::size_t i = 0u; i < 4u; ++i)
        {
            passed = passed && ((v == w)[i] == (a[i] == b[i]));
            passed = passed && ((v != w)[i] == (a[i] != b[i]));
            passed = passed && ((v < w)[i] == (a[i] < b[i]));
            passed = passed && ((v > w)[i] == (a[i] > b[i]));
            passed = passed && ((v <= w)[i] == (a[i] <= b[i]));
            passed = passed && ((v >= w)[i] == (a[i] >= b[i]));
            passed = passed && ((v && w)[i] == (a[i] && b[i]));
            passed = passed && ((v || w)[i] == (a[i] || b[i]));
            passed = passed && ((v < 2)[i] == (a[i] < 2));
            passed = passed && ((2 < v)[i] == (2 < a[i]));
            passed = passed && ((v || 0)[i] == (a[i] != 0));
        }

        return passed;
    }

    /**
     * @brief Tests slices, of a const array and in place.
     *
     * @return true if each names its elements.
     */
    bool slices()
    {
        const int           column[3] = { 1, 5, 9 };
        const int           after[12] = { 0, 10, 2, 3, 4, 50, 6, 7, 8, 90, 10,
                                          11 };
        const re_std::slice second(1u, 3u, 4u);
        const numbers       fixed     = counting(0, 12u);
        numbers             v(fixed);
        bool                passed    = holds(numbers(fixed[second]), column);

        passed = passed && holds(numbers(v[second]), column);
        v[second] *= numbers(10, 3u);
        passed = passed && holds(v, after);
        v[second] = 0;
        passed = passed && (v[5] == 0) && (v[4] == 4);
        v[second] = fixed[second];
        passed = passed && ((v == fixed).min());
        v[re_std::slice(0u, 4u, 1u)] = v[re_std::slice(8u, 4u, 1u)];
        passed = passed && (v[0] == 8) && (v[3] == 11);
        passed = passed && (fixed[re_std::slice()].size() == 0u);
        passed = passed && (second == re_std::slice(1u, 3u, 4u));
        passed = passed && (second != re_std::slice(1u, 3u, 5u));
        passed = passed && (second.start() == 1u) && (second.size() == 3u);

        return passed && (second.stride() == 4u);
    }

    /**
     * @brief Tests slices of several dimensions.
     *
     * @return true if each names its elements, in order.
     */
    bool general_slices()
    {
        const std::size_t    many[2]  = { 2u, 3u };
        const std::size_t    step[2]  = { 12u, 4u };
        const std::size_t    empty[2] = { 2u, 0u };
        const int            named[6] = { 1, 5, 9, 13, 17, 21 };
        const re_std::gslice part(1u, indices(many, 2u), indices(step, 2u));
        const re_std::gslice none(1u, indices(empty, 2u), indices(step, 2u));
        const numbers        fixed    = counting(0, 24u);
        numbers              v(fixed);
        bool                 passed   = holds(fixed[part], named);

        passed = passed && holds(numbers(v[part]), named);
        v[part] -= counting(0, 6u);
        passed = passed && (v[1] == 1) && (v[5] == 4) && (v[21] == 16);
        v[part] = fixed[part];
        passed = passed && ((v == fixed).min());
        v[part] = -1;
        passed = passed && (v[13] == -1) && (v[14] == 14);
        passed = passed && (fixed[none].size() == 0u);
        passed = passed && (fixed[re_std::gslice()].size() == 0u);
        passed = passed && (part.start() == 1u) && (part.size()[1] == 3u);

        return passed && (part.stride()[0] == 12u);
    }

    /**
     * @brief Tests masks and lists of indices.
     *
     * @return true if each names its elements, a list in its own order.
     */
    bool masks_and_lists()
    {
        const std::size_t which[3] = { 5u, 0u, 2u };
        const int         named[3] = { 5, 0, 2 };
        const int         large[2] = { 4, 5 };
        const numbers     fixed    = counting(0, 6u);
        const indices     list(which, 3u);
        numbers           v(fixed);
        bool              passed   = holds(fixed[list], named);

        passed = passed && holds(fixed[fixed > 3], large);
        passed = passed && holds(numbers(v[v > 3]), large);
        passed = passed && holds(numbers(v[list]), named);
        v[v > 3] = 0;
        passed = passed && (v.sum() == 6);
        v[list] = counting(7, 3u);
        passed = passed && (v[5] == 7) && (v[0] == 8) && (v[2] == 9);
        v[list] += numbers(1, 3u);
        passed = passed && (v.sum() == ((((8 + 9) + 10) + 1) + 3));
        v[list] = v[list];
        passed = passed && (v[5] == 8);
        v[fixed < 0] = 100;

        return passed && ((v.max)() == 10);
    }

    /**
     * @brief Tests what an array does when its own elements change it.
     *
     * @return true if each element is read before it changes.
     */
    bool own_elements()
    {
        const int doubled[4] = { 4, 6, 8, 10 };
        const int along[4]   = { 1, 1, 2, 3 };
        const int back[4]    = { 2, 3, 4, 4 };
        numbers   v          = counting(2, 4u);
        bool      passed     = true;

        v      *= v[0];
        passed = passed && holds(v, doubled);
        v      = counting(1, 4u);
        v[re_std::slice(1u, 3u, 1u)] = v[re_std::slice(0u, 3u, 1u)];
        passed = passed && holds(v, along);
        v      = counting(1, 4u);
        v[re_std::slice(0u, 3u, 1u)] = v[re_std::slice(1u, 3u, 1u)];
        passed = passed && holds(v, back);
        v      = counting(1, 4u);
        v[re_std::slice(3u, 1u, 1u)] += v;

        return passed && (v[3] == 5);
    }

    /**
     * @brief Tests the functions of a whole array.
     *
     * @return true if each is right, of no elements too.
     */
    bool whole()
    {
        const int     left[4]  = { 3, 4, 0, 0 };
        const int     right[4] = { 0, 1, 2, 3 };
        const int     round[4] = { 3, 4, 1, 2 };
        const int     turned[4] = { 4, 1, 2, 3 };
        const numbers v        = counting(1, 4u);
        const numbers none;
        bool          passed   = ( (v.sum() == 10)    &&
                                   ((v.min)() == 1)   &&
                                   ((v.max)() == 4)   &&
                                   (none.sum() == 0)  &&
                                   ((none.min)() == 0) );

        passed = passed && holds(v.shift(2), left);
        passed = passed && holds(v.shift(-1), right);
        passed = passed && ((v.shift(9) == 0).min());
        passed = passed && ((v.shift(INT_MIN) == 0).min());
        passed = passed && holds(v.cshift(2), round);
        passed = passed && holds(v.cshift(-1), turned);
        passed = passed && holds(v.cshift(-9), turned);
        passed = passed && ((v.cshift(INT_MIN) == v).min());
        passed = passed && (none.shift(3).size() == 0u);
        passed = passed && (none.cshift(3).size() == 0u);

        return passed;
    }

    /**
     * @brief Doubles a number.
     *
     * @param[in] _value  the number.
     * @return twice it.
     */
    int twice(
        int _value
    )
    {
        return 2 * _value;
    }

    /**
     * @brief Adds one to a number.
     *
     * @param[in] _value  the number.
     * @return the next.
     */
    int next_after(
        const int& _value
    )
    {
        return _value + 1;
    }

    /**
     * @brief Tests <cmath>'s functions of an array, and a program's own.
     *
     * @return true if each gives what the function of an element does.
     */
    bool functions()
    {
        const re_std::valarray<double> x(0.5, 3u);
        const re_std::valarray<double> y(-1.25, 3u);
        const numbers                  v      = counting(-1, 3u);
        bool                           passed = true;

        passed = passed && (re_std::sin(x)[2] == re_std::sin(0.5));
        passed = passed && (re_std::exp(x + y)[0] == re_std::exp(-0.75));
        passed = passed && (re_std::sqrt(x)[1] == re_std::sqrt(0.5));
        passed = passed && (re_std::log10(x)[1] == re_std::log10(0.5));
        passed = passed && (re_std::abs(y)[1] == 1.25);
        passed = passed && (re_std::abs(v)[0] == 1);
        passed = passed && (re_std::pow(x, y)[0] == re_std::pow(0.5, -1.25));
        passed = passed && (re_std::pow(2.0, y)[0] == re_std::pow(2.0, -1.25));
        passed = passed &&
                 (re_std::atan2(y, x)[0] == re_std::atan2(-1.25, 0.5));
        passed = passed && (v.apply(twice)[0] == -2);
        passed = passed && (v.apply(next_after)[0] == 0);

        return passed;
    }

    /**
     * @brief Tests an array of complex numbers and one of arrays.
     *
     * @return true if the operators and functions of the elements are found.
     */
    bool class_elements()
    {
        typedef re_std::complex<double> number;

        const re_std::valarray<number>  z(number(3.0, 4.0), 2u);
        const re_std::valarray<numbers> rows(counting(1, 3u), 2u);
        bool                            passed = true;

        passed = passed && ((z * z)[1] == number(-7.0, 24.0));
        passed = passed && (re_std::abs(z)[0] == number(5.0, 0.0));
        passed = passed && ((z + number(1.0, 0.0))[0] == number(4.0, 4.0));
        passed = passed && ((rows + rows)[1][2] == 6);
        passed = passed && ((rows * numbers(2, 3u))[0][1] == 4);

        return passed && (rows.sum()[2] == 6);
    }

    // g_alive
    //   variable: how many objects of counted there are.
    int g_alive = 0;

    // g_left
    //   variable: how many assignments of counted are to succeed; negative for
    // all.
    int g_left = -1;

    // counted
    //   class: a number that counts itself, and whose assignment may throw.
    class counted
    {
    public:
        /**
         * @brief Makes a number.
         *
         * @param[in] _value  the number.
         */
        counted(
            int _value = 0
        )
            : m_value(_value)
        {
            ++g_alive;
        }

        /**
         * @brief Copies a number.
         *
         * @param[in] _other  the other.
         */
        counted(
            const counted& _other
        )
            : m_value(_other.m_value)
        {
            ++g_alive;
        }

        /**
         * @brief Counts the number out.
         */
        ~counted()
        {
            --g_alive;
        }

        /**
         * @brief Copies a number, or throws once g_left is used up.
         *
         * @param[in] _other  the other.
         * @return *this.
         */
        counted&
        operator=(
            const counted& _other
        )
        {
#if RE_STD_HAS_EXCEPTIONS
            if (g_left == 0)
            {
                throw 1;
            }
#endif

            g_left  -= (g_left > 0) ? 1 : 0;
            m_value = _other.m_value;

            return *this;
        }

        /**
         * @brief Adds two numbers.
         *
         * @param[in] _left   one.
         * @param[in] _right  the other.
         * @return the sum.
         */
        friend counted
        operator+(
            const counted& _left,
            const counted& _right
        )
        {
            return counted(_left.m_value + _right.m_value);
        }

        // the number
        int m_value;
    };

    /**
     * @brief Tests that no element is lost, nor kept, when a copy throws.
     *
     * @return true if as many go as came.
     */
    bool nothing_lost()
    {
        bool passed = true;

        {
            const re_std::valarray<counted> v(counted(2), 5u);
            re_std::valarray<counted>       w(v + v);

            w      = w + v;
            passed = (w[4].m_value == 6);

#if RE_STD_HAS_EXCEPTIONS
            for (int left = 0; left < 5; ++left)
            {
                const int before = g_alive;
                bool      thrown = false;

                try
                {
                    g_left = left;

                    re_std::valarray<counted> sum(v + w);
                }
                catch (int)
                {
                    thrown = true;
                }

                g_left = -1;
                passed = passed && thrown && (g_alive == before);

                try
                {
                    g_left = left;

                    re_std::valarray<counted> copy(v);
                }
                catch (int)
                {
                    g_left = -1;
                }

                g_left = -1;
                passed = passed && (g_alive == before);
            }
#endif
        }

        return passed && (g_alive == 0);
    }

    /**
     * @brief Tests that a temporary's memory is used again.
     *
     * @return true if the result is where the temporary was, from C++11.
     */
    bool temporaries()
    {
        bool passed = true;

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        const re_std::valarray<double> x(2.0, 8u);
        re_std::valarray<double>       v(4.0, 8u);
        const double* const            memory = v.begin();
        re_std::valarray<double>       w(re_std::move(v) + x);

        passed = passed && (w.begin() == memory) && (w[7] == 6.0);
        v      = x - re_std::move(w);
        passed = passed && (v.begin() == memory) && (v[7] == -4.0);
        w      = 1.0 - (re_std::move(v) * 0.5);
        passed = passed && (w.begin() == memory) && (w[7] == 3.0);
        v      = re_std::abs(re_std::move(w));
        passed = passed && (v.begin() == memory) && (v[7] == 3.0);
        w      = v + x;
        passed = passed && (w.begin() != memory) && (v[7] == 3.0);
        v      = re_std::move(v) * v[0];
        passed = passed && (v[0] == 9.0) && (v[7] == 9.0);
#endif

        return passed;
    }

    /**
     * @brief Tests that a sum may be kept after its operands are gone.
     *
     * @return true if it still holds.
     */
    bool kept_results()
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        const auto sum = numbers(1, 4u) + numbers(2, 4u);

        return ( (sum.size() == 4u) && (sum[3] == 3) );
#else
        return true;
#endif
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Uses arrays as a constant expression may.
     *
     * @return a number that comes of all of it.
     */
    constexpr int computed()
    {
        re_std::valarray<int>         v{ 1, 2, 3, 4, 5, 6 };
        re_std::valarray<int>         w(v * v + 1);
        re_std::valarray<std::size_t> sizes{ 2u, 2u };
        re_std::valarray<std::size_t> strides{ 3u, 1u };

        w[re_std::slice(0u, 3u, 2u)]          = 0;
        w[w > 20]                             = 20;
        v[re_std::gslice(0u, sizes, strides)] = 1;
        v[re_std::valarray<std::size_t>{ 5u }] = 9;

        return w.sum() + v.cshift(1)[1] + re_std::abs(-v).max();
    }

    static_assert(computed() == (((5 + 17) + 20) + (3 + 9)),
                  "arrays may be used in a constant expression");
    static_assert(re_std::sqrt(re_std::valarray<double>(4.0, 2u))[1] == 2.0,
                  "and so may their functions");

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Reports a test.
     *
     * @param[in] _name    its name.
     * @param[in] _passed  whether it passed.
     * @return 1 if it failed, 0 if not.
     */
    int report(
        const char* _name,
        bool        _passed
    )
    {
        std::printf("%-20s %s\n", _name, _passed ? "passed" : "FAILED");

        return _passed ? 0 : 1;
    }
}

int main()
{
    int failed = 0;

    failed += report("construction", construction());
    failed += report("assignment", assignment());
    failed += report("arithmetic", arithmetic());
    failed += report("conversion", conversion());
    failed += report("comparison", comparison());
    failed += report("slices", slices());
    failed += report("general_slices", general_slices());
    failed += report("masks_and_lists", masks_and_lists());
    failed += report("own_elements", own_elements());
    failed += report("whole", whole());
    failed += report("functions", functions());
    failed += report("class_elements", class_elements());
    failed += report("nothing_lost", nothing_lost());
    failed += report("temporaries", temporaries());
    failed += report("kept_results", kept_results());

    return failed;
}
