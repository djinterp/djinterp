/*******************************************************************************
* djinterp [utility]                                    counter_tests_parity.cpp
*
* The counter suite's parity tests. The C++ counter is the C counter's
* counterpart, not a face over it (the owner's ruling of 2026-11-12), so the two
* are kept one behaviour by test: a DCounter<std::int64_t> and C's int64_t
* counter (c/util/counter/counter.h), given the same range and the same steps,
* must hold the same value after every step, sit at the same ends, and report
* the same cuts. A default C++ counter, whose range is the whole of int64_t,
* is compared with both C forms: the unbounded struct dj_counter_i64, held
* only by int64_t's limits, and a struct dj_counter_i64_bounded bounded by
* that whole range; every other range with the bounded one.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/counter/counter_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
// djinterp
#include "counter_tests.hpp"  // the suite's declarations
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_i64


NS_DJINTERP
NS_TESTING

namespace
{

// k_parity_values
//   value: the starts and amounts the parity tests try: both ends of the
// int64_t range and their neighbours, small steps either side of zero, and a
// step larger than any bounded range here.
const int64_t k_parity_values[] =
{
    k_lowest,
    k_lowest + 1,
    -1000,
    -7,
    -1,
    0,
    1,
    7,
    1000,
    k_highest - 1,
    k_highest
};

// k_parity_value_count
//   value: the number of entries in k_parity_values.
const std::size_t k_parity_value_count =
    (sizeof(k_parity_values) / sizeof(k_parity_values[0]));

// parity_range
//   struct: one range both counters are held in. `is_bounded` false is C's
// unbounded counter against a default-ranged C++ counter; `lower` and `upper`
// are then the whole of int64_t.
struct parity_range
{
    int64_t lower;
    int64_t upper;
    bool         is_bounded;
};

// k_parity_ranges
//   value: the ranges tried: none, the whole of int64_t, ranges about zero,
// a single value, a half range on either side, and two values at either end.
const parity_range k_parity_ranges[] =
{
    { k_lowest,      k_highest,    false },
    { k_lowest,      k_highest,    true  },
    { -1000,         1000,         true  },
    { -7,            7,            true  },
    { 0,             0,            true  },
    { 0,             k_highest,    true  },
    { k_lowest,      0,            true  },
    { k_highest - 1, k_highest,    true  },
    { k_lowest,      k_lowest + 1, true  }
};

// k_parity_range_count
//   value: the number of entries in k_parity_ranges.
const std::size_t k_parity_range_count =
    (sizeof(k_parity_ranges) / sizeof(k_parity_ranges[0]));

// parity_c
//   struct: the C counter of a pair: unbounded or bounded, as the range has
// it.
struct parity_c
{
    struct dj_counter_i64         loose;       // when not bounded
    struct dj_counter_i64_bounded held;        // when bounded
    bool                          is_bounded;  // which of the two
};

// parity_pair
//   struct: the two counters under comparison, built alike.
struct parity_pair
{
    DCtr     cpp;
    parity_c c;
};

// c_ref
//   function: the C counter, as any counter.
struct dj_counter_ref
c_ref(
    parity_c& _c
)
{
    return (_c.is_bounded) ? d_counter_i64_bounded_ref(&_c.held)
                           : d_counter_i64_ref(&_c.loose);
}

// c_value
//   function: the C counter's value.
std::int64_t
c_value(
    const parity_c& _c
)
{
    return (_c.is_bounded) ? d_counter_i64_bounded_value(&_c.held)
                           : d_counter_i64_value(&_c.loose);
}

// c_at_min / c_at_max
//   function: whether the C counter sits at its lower or upper end.
bool
c_at_min(
    const parity_c& _c
)
{
    return (_c.is_bounded) ? d_counter_i64_bounded_at_min(&_c.held)
                           : d_counter_i64_at_min(&_c.loose);
}

bool
c_at_max(
    const parity_c& _c
)
{
    return (_c.is_bounded) ? d_counter_i64_bounded_at_max(&_c.held)
                           : d_counter_i64_at_max(&_c.loose);
}

// c_step
//   function: C's increment (`_is_decrement` false) or decrement by a signed
// amount, as the C++ counter takes one: by its magnitude, the way its sign and
// the operation give.
bool
c_step(
    parity_c&    _c,
    bool         _is_decrement,
    std::int64_t _amount
)
{
    const bool          is_up     = ( (_amount >= 0) != _is_decrement );
    const std::uint64_t magnitude =
        (_amount >= 0) ? static_cast<std::uint64_t>(_amount)
                       : static_cast<std::uint64_t>(-(_amount + 1)) + 1u;

    return (is_up) ? d_counter_ref_add(c_ref(_c), magnitude)
                   : d_counter_ref_sub(c_ref(_c), magnitude);
}

// parity_make
//   function: sets both counters at `_initial` in `_range`. Returns false
// when the C counter refuses the start, which a start inside the range never
// is.
bool
parity_make(
    parity_pair&        _pair,
    const parity_range& _range,
    int64_t        _initial
)
{
    _pair.cpp = DCtr(_initial,
                     _range.lower,
                     _range.upper);

    _pair.c.is_bounded = _range.is_bounded;

    if (!_range.is_bounded)
    {
        d_counter_i64_init(&_pair.c.loose,
                           _initial);

        return true;
    }

    return d_counter_i64_bounded_init(&_pair.c.held,
                                      _initial,
                                      _range.lower,
                                      _range.upper);
}

// parity_step
//   function: one increment (`_is_decrement` false) or decrement of both
// counters by `_amount`. Returns true when both report the same cut.
bool
parity_step(
    parity_pair& _pair,
    bool         _is_decrement,
    int64_t _amount
)
{
    const bool cpp_exact = (_is_decrement)
                               ? _pair.cpp.decrement(_amount)
                               : _pair.cpp.increment(_amount);
    const bool c_exact   = c_step(_pair.c, _is_decrement, _amount);

    return (cpp_exact == c_exact);
}

// parity_same
//   function: whether the two counters hold the same value and sit at the
// same ends.
bool
parity_same(
    const parity_pair&  _pair,
    const parity_range& _range
)
{
    (void)_range;

    return ( (_pair.cpp.value() == c_value(_pair.c))    &&
             (_pair.cpp.at_min() == c_at_min(_pair.c))  &&
             (_pair.cpp.at_max() == c_at_max(_pair.c)) );
}

// parity_report
//   function: prints one disagreement, with what led to it.
void
parity_report(
    const char*         _what,
    const parity_range& _range,
    int64_t        _initial,
    const parity_pair&  _pair
)
{
    std::printf("    [parity] %s: range [%lld, %lld]%s, start %lld: "
                "C++ %lld, C %lld\n",
                _what,
                static_cast<long long>(_range.lower),
                static_cast<long long>(_range.upper),
                (_range.is_bounded) ? "" : " (C unbounded)",
                static_cast<long long>(_initial),
                static_cast<long long>(_pair.cpp.value()),
                static_cast<long long>(c_value(_pair.c)));

    return;
}

// parity_in_range
//   function: whether `_value` is a start `_range` accepts.
bool
parity_in_range(
    const parity_range& _range,
    int64_t        _value
)
{
    return ( (_range.lower <= _value) &&
             (_value <= _range.upper) );
}

// parity_step_by
//   function: step `_step` of the 2 x k_parity_value_count steps the tests
// try (the first half increments, the second decrements) on both counters.
void
parity_step_by(
    parity_pair& _pair,
    std::size_t  _step
)
{
    (void)parity_step(_pair,
                      (_step >= k_parity_value_count),
                      k_parity_values[_step % k_parity_value_count]);

    return;
}

// parity_merge_one
//   function: one merge case: a destination at `_start` in `_range`, moved by
// step `_dest_step`, takes the movement of a source started at value
// `_source_start` and moved by step `_source_step`. The atomic counter makes
// the same merge from the same state. Returns false, having reported it, when
// any of the three disagrees.
bool
parity_merge_one(
    const parity_range& _range,
    int64_t        _start,
    std::size_t         _dest_step,
    std::size_t         _source_start,
    std::size_t         _source_step
)
{
    const parity_range           whole = k_parity_ranges[0];
    parity_pair                  dest;
    parity_pair                  source;
    DAtomicCounter<int64_t> shared(_start,
                                        _range.lower,
                                        _range.upper);

    if ( (!parity_make(dest, _range, _start)) ||
         (!parity_make(source, whole, k_parity_values[_source_start])) )
    {
        return false;
    }

    parity_step_by(dest, _dest_step);
    parity_step_by(source, _source_step);

    // the atomic counter, stepped as dest was
    if (_dest_step >= k_parity_value_count)
    {
        (void)shared.decrement(
            k_parity_values[_dest_step % k_parity_value_count]);
    }
    else
    {
        (void)shared.increment(k_parity_values[_dest_step]);
    }

    const bool shared_exact = shared.merge(source.cpp);
    const bool cpp_exact    = dest.cpp.merge(source.cpp);
    const bool c_exact      = d_counter_ref_merge(c_ref(dest.c),
                                                  c_ref(source.c));

    if ( (cpp_exact != c_exact)               ||
         (shared_exact != c_exact)            ||
         (shared.value() != c_value(dest.c))  ||
         (!parity_same(dest, _range)) )
    {
        parity_report("merge", _range, _start, dest);

        return false;
    }

    return true;
}

// parity_merge_self
//   function: a counter at `_start` in `_range`, moved by step `_step`,
// merged into itself. Returns false, having reported it, when the two
// disagree.
bool
parity_merge_self(
    const parity_range& _range,
    int64_t        _start,
    std::size_t         _step
)
{
    parity_pair self;

    if (!parity_make(self, _range, _start))
    {
        return false;
    }

    parity_step_by(self, _step);

    const bool cpp_exact = self.cpp.merge(self.cpp);
    const bool c_exact   = d_counter_ref_merge(c_ref(self.c),
                                               c_ref(self.c));

    if ( (cpp_exact != c_exact) ||
         (!parity_same(self, _range)) )
    {
        parity_report("merge into itself", _range, _start, self);

        return false;
    }

    return true;
}

// parity_width
//   function: one integer width's parity: a DCounter<T> and C's counter of
// that type, each started at every value of `_starts` and stepped by every
// amount of `_amounts` either way, hold the same value, sit at the same ends,
// and report the same cut. `Ops` gives the C type's functions.
template<typename T, typename Ops>
bool
parity_width(
    const char* _name
)
{
    const T lo = std::numeric_limits<T>::lowest();
    const T hi = std::numeric_limits<T>::max();
    const T values[] =
    {
        lo,
        static_cast<T>(lo + 1),
        static_cast<T>(0),
        static_cast<T>(1),
        static_cast<T>(7),
        static_cast<T>(hi - 1),
        hi
    };
    const std::size_t count = sizeof(values) / sizeof(values[0]);
    std::size_t       s     = 0;

    for (s = 0; s < count; ++s)
    {
        std::size_t a = 0;

        for (a = 0; a < (2u * count); ++a)
        {
            const bool          is_down = (a >= count);
            const T             amount  = values[a % count];
            DCounter<T>          cpp(values[s], lo, hi);
            typename Ops::type  c;
            bool                cpp_exact;
            bool                c_exact;

            Ops::init(&c, values[s]);

            cpp_exact = (is_down) ? cpp.decrement(amount)
                                  : cpp.increment(amount);
            c_exact   = Ops::step(&c, is_down, amount);

            if ( (cpp_exact != c_exact)             ||
                 (cpp.value() != Ops::value(&c))    ||
                 (cpp.at_min() != Ops::at_min(&c))  ||
                 (cpp.at_max() != Ops::at_max(&c)) )
            {
                std::printf("    [parity] %s: start %lld, %s %lld: "
                            "C++ %lld (%d), C %lld (%d)\n",
                            _name,
                            static_cast<long long>(values[s]),
                            (is_down) ? "decrement" : "increment",
                            static_cast<long long>(amount),
                            static_cast<long long>(cpp.value()),
                            static_cast<int>(cpp_exact),
                            static_cast<long long>(Ops::value(&c)),
                            static_cast<int>(c_exact));

                return false;
            }
        }
    }

    return true;
}

// D_INTERNAL_PARITY_OPS
//   macro: the Ops of one C counter type, for parity_width: a signed amount
// moves it by its magnitude, the way its sign and the operation give.
#define D_INTERNAL_PARITY_OPS(SFX, T, U)                                      \
    struct parity_ops_##SFX                                                   \
    {                                                                         \
        using type = struct dj_counter_##SFX;                                 \
                                                                              \
        static void init(type* _c, T _v)                                      \
        {                                                                     \
            d_counter_##SFX##_init(_c, _v);                                   \
        }                                                                     \
                                                                              \
        static bool step(type* _c, bool _is_down, T _amount)                  \
        {                                                                     \
            const bool is_negative = (_amount < T(0));                        \
            const bool is_up       = (is_negative == _is_down);               \
            const U    magnitude   = (is_negative)                            \
                ? static_cast<U>(U(0) - static_cast<U>(_amount))              \
                : static_cast<U>(_amount);                                    \
                                                                              \
            return (is_up) ? d_counter_##SFX##_add(_c, magnitude)             \
                           : d_counter_##SFX##_sub(_c, magnitude);            \
        }                                                                     \
                                                                              \
        static T value(const type* _c)                                        \
        {                                                                     \
            return d_counter_##SFX##_value(_c);                               \
        }                                                                     \
                                                                              \
        static bool at_min(const type* _c)                                    \
        {                                                                     \
            return d_counter_##SFX##_at_min(_c);                              \
        }                                                                     \
                                                                              \
        static bool at_max(const type* _c)                                    \
        {                                                                     \
            return d_counter_##SFX##_at_max(_c);                              \
        }                                                                     \
    };

D_INTERNAL_PARITY_OPS(u8,  std::uint8_t,  std::uint8_t)
D_INTERNAL_PARITY_OPS(i8,  std::int8_t,   std::uint8_t)
D_INTERNAL_PARITY_OPS(u16, std::uint16_t, std::uint16_t)
D_INTERNAL_PARITY_OPS(i16, std::int16_t,  std::uint16_t)
D_INTERNAL_PARITY_OPS(u32, std::uint32_t, std::uint32_t)
D_INTERNAL_PARITY_OPS(i32, std::int32_t,  std::uint32_t)
D_INTERNAL_PARITY_OPS(u64, std::uint64_t, std::uint64_t)
D_INTERNAL_PARITY_OPS(i64, std::int64_t,  std::uint64_t)

}  // namespace

/*
tests_counter_parity_steps
  Two steps from every start, against the C counter.
  Tests the following:
  - for every range, every start inside it, and every pair of steps (each an
    increment or a decrement by any of the values), both counters report the
    same cut at each step
  - and hold the same value afterwards, at the same ends of the range
*/
bool tests_counter_parity_steps()
{
    std::size_t r = 0;

    for (r = 0; r < k_parity_range_count; ++r)
    {
        const parity_range& range = k_parity_ranges[r];
        std::size_t         s     = 0;

        for (s = 0; s < k_parity_value_count; ++s)
        {
            const int64_t start = k_parity_values[s];
            std::size_t        step  = 0;

            if (!parity_in_range(range, start))
            {
                continue;
            }

            // 2 operations x the values, twice over
            for (step = 0; step < (4u * k_parity_value_count *
                                   k_parity_value_count); ++step)
            {
                const std::size_t first  = (step / (2u * k_parity_value_count));
                const std::size_t second = (step % (2u * k_parity_value_count));
                parity_pair       pair;

                D_CTR_CHECK(parity_make(pair, range, start));

                if ( (!parity_step(pair,
                                   (first >= k_parity_value_count),
                                   k_parity_values[first %
                                                   k_parity_value_count]))  ||
                     (!parity_same(pair, range))                            ||
                     (!parity_step(pair,
                                   (second >= k_parity_value_count),
                                   k_parity_values[second %
                                                   k_parity_value_count]))  ||
                     (!parity_same(pair, range)) )
                {
                    parity_report("steps", range, start, pair);

                    return false;
                }
            }
        }
    }

    return true;
}

/*
tests_counter_parity_merge
  Merging another counter's movement, against the C counter.
  Tests the following:
  - a destination in every range, moved by one step, takes a source's
    movement (the source started anywhere, then moved by one step) with the
    same cut and to the same value as the C counter does, and so does an
    DAtomicCounter in the same state
  - a counter merged into itself agrees too
*/
bool tests_counter_parity_merge()
{
    const std::size_t steps = (2u * k_parity_value_count);
    std::size_t       r     = 0;

    for (r = 0; r < k_parity_range_count; ++r)
    {
        const parity_range& range = k_parity_ranges[r];
        std::size_t         s     = 0;

        for (s = 0; s < k_parity_value_count; ++s)
        {
            const int64_t start = k_parity_values[s];
            std::size_t        d     = 0;

            if (!parity_in_range(range, start))
            {
                continue;
            }

            for (d = 0; d < steps; ++d)
            {
                std::size_t o = 0;

                for (o = 0; o < (k_parity_value_count * steps); ++o)
                {
                    D_CTR_CHECK(parity_merge_one(range,
                                                 start,
                                                 d,
                                                 (o / steps),
                                                 (o % steps)));
                }

                D_CTR_CHECK(parity_merge_self(range, start, d));
            }
        }
    }

    return true;
}

/*
tests_counter_parity_compare_reset
  Ordering and reset, against the C counter.
  Tests the following:
  - any two values order the same way in both
  - a reset after a step returns both to the start
*/
bool tests_counter_parity_compare_reset()
{
    std::size_t a = 0;

    for (a = 0; a < k_parity_value_count; ++a)
    {
        std::size_t b = 0;

        for (b = 0; b < k_parity_value_count; ++b)
        {
            const parity_range whole = k_parity_ranges[1];
            parity_pair        left;
            parity_pair        right;

            D_CTR_CHECK(parity_make(left, whole, k_parity_values[a]));
            D_CTR_CHECK(parity_make(right, whole, k_parity_values[b]));

            D_CTR_CHECK(left.cpp.compare(right.cpp) ==
                        d_counter_i64_bounded_compare(&left.c.held,
                                                      &right.c.held));

            // a step, then a reset
            (void)parity_step(left, false, k_parity_values[b]);

            left.cpp.reset();
            d_counter_ref_reset(c_ref(left.c));

            D_CTR_CHECK(left.cpp.value() == k_parity_values[a]);
            D_CTR_CHECK(c_value(left.c) == k_parity_values[a]);
        }
    }

    return true;
}

/*
tests_counter_parity_widths
  Every integer width, against C's counter of the same type.
  Tests the following:
  - DCounter<T> for each of the eight integer types C's counters count in,
    started at each end, next to each end, and at a few values between,
    and stepped either way by any of those amounts, holds the value C's
    counter holds, sits at the same ends, and reports the same cut
  - a signed type's lowest() as an amount moves either counter by its
    magnitude without overflow
*/
bool tests_counter_parity_widths()
{
    D_CTR_CHECK((parity_width<std::uint8_t,  parity_ops_u8>("u8")));
    D_CTR_CHECK((parity_width<std::int8_t,   parity_ops_i8>("i8")));
    D_CTR_CHECK((parity_width<std::uint16_t, parity_ops_u16>("u16")));
    D_CTR_CHECK((parity_width<std::int16_t,  parity_ops_i16>("i16")));
    D_CTR_CHECK((parity_width<std::uint32_t, parity_ops_u32>("u32")));
    D_CTR_CHECK((parity_width<std::int32_t,  parity_ops_i32>("i32")));
    D_CTR_CHECK((parity_width<std::uint64_t, parity_ops_u64>("u64")));
    D_CTR_CHECK((parity_width<std::int64_t,  parity_ops_i64>("i64")));

    return true;
}

NS_END  // testing
NS_END  // djinterp
