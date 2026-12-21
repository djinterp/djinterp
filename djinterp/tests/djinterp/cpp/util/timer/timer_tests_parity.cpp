/*******************************************************************************
* djinterp [utility]                                      timer_tests_parity.cpp
*
* The timer suite's parity tests. The C++ timer is the C timer's counterpart,
* not a face over it (the owner's ruling of 2026-11-12), so the two are kept one
* behaviour by test: a DTimer<Clock, nanoseconds> and C's nanosecond timer
* (c/util/timer/timer.h), given the same readings of a hand-driven clock - the
* C++ timer through its Clock, the C timer through its _at forms - and the
* same operations, must agree after every one on the elapsed time, whether
* they run, whether they have expired and the time remaining, and must report
* the same cuts.
*
* WHERE THEY DIFFER BY DESIGN
* ---------------------------
*   Two differences are not compared, and the test steps around them:
*   - the top of the range: the C timer holds time to 2^64 - 1 ns in a
*     uint64_t, and the C++ timer to its Duration's max(), 2^63 - 1 ns for
*     nanoseconds; a script ends when either timer passes 2^62 ns;
*   - a limit: the C++ timer refuses to start once it has expired, while C's
*     limit is not a bound; a start the C++ timer refuses is not made on the
*     C timer either. A C timer with no limit is a limited one at its width's
*     maximum, which no script reaches, and its time remaining is not
*     compared, since the C++ timer answers zero there.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/timer/timer_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
// djinterp
#include "timer_tests.hpp"  // the suite's declarations
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ns64
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // int64_t


NS_DJINTERP
NS_TESTING

namespace
{

// parity_clock
//   helper: a hand-driven nanosecond clock that both timers read: the C++
// timer through now(), the C timer as the reading its _at forms take.
struct parity_clock
{
    using duration   = std::chrono::nanoseconds;
    using rep        = duration::rep;
    using period     = duration::period;
    using time_point = std::chrono::time_point<parity_clock, duration>;

    // is_steady
    //   member: the tests only ever move the clock forward.
    static constexpr bool is_steady = true;

    // now
    //   returns the clock's reading.
    static
    time_point now() D_NOEXCEPT
    {
        return time_point(duration(s_ticks));
    }

    inline static re_std::int64_t s_ticks = 0;
};

// DParityTimer
//   type: the C++ timer under comparison.
using DParityTimer = DTimer<parity_clock, DNsec>;

// parity_now
//   function: the clock's reading, as the C timer's _at forms take it.
re_std::uint64_t
parity_now()
{
    return static_cast<re_std::uint64_t>(parity_clock::s_ticks);
}

// k_parity_ceiling
//   value: past this many nanoseconds the two timers' ranges part (see the
// banner), and a script ends.
const re_std::uint64_t k_parity_ceiling =
    (static_cast<re_std::uint64_t>(1) << 62);

// k_parity_amounts
//   value: the amounts increment and decrement are given: both ends of the
// int64_t range and their neighbours, and small steps either side of zero.
const re_std::int64_t k_parity_amounts[] =
{
    std::numeric_limits<re_std::int64_t>::lowest(),
    std::numeric_limits<re_std::int64_t>::lowest() + 1,
    -1000,
    -7,
    -1,
    0,
    1,
    7,
    1000,
    std::numeric_limits<re_std::int64_t>::max() - 1,
    std::numeric_limits<re_std::int64_t>::max()
};

// k_parity_limits
//   value: the limits the timers are made with; -1 is none.
const re_std::int64_t k_parity_limits[] =
{
    -1,
    0,
    1,
    1000,
    1000000,
    std::numeric_limits<re_std::int64_t>::max()
};

// k_parity_advances
//   value: how far the clock moves at a time.
const re_std::int64_t k_parity_advances[] =
{
    0,
    1,
    7,
    1000,
    999999,
    (static_cast<re_std::int64_t>(1) << 40)
};

// k_parity_scripts / k_parity_script_length
//   value: the scripts run per limit, and the operations in each.
const std::size_t k_parity_scripts       = 200u;
const std::size_t k_parity_script_length = 40u;

// parity_pair
//   struct: the two timers under comparison, built alike.
struct parity_pair
{
    DParityTimer                 cpp;
    struct dj_timer_ns64_limited c;
    bool                         has_limit;
};

// parity_make
//   function: makes both timers stopped at zero with `_limit` (-1 for none);
// the C timer with no limit is limited at its width's maximum.
void
parity_make(
    parity_pair&    _pair,
    re_std::int64_t _limit
)
{
    _pair.has_limit = (_limit >= 0);

    if (!_pair.has_limit)
    {
        _pair.cpp = DParityTimer();
        d_timer_ns64_limited_init(&_pair.c,
                                  UINT64_MAX);
    }
    else
    {
        _pair.cpp = DParityTimer(DNsec(_limit));
        d_timer_ns64_limited_init(&_pair.c,
                                  static_cast<re_std::uint64_t>(_limit));
    }

    return;
}

// c_elapsed
//   function: the C timer's time at the clock's reading.
re_std::uint64_t
c_elapsed(
    const parity_pair& _pair
)
{
    return d_timer_ns64_elapsed_at(&_pair.c.base,
                                   parity_now());
}

// c_move
//   function: C's increment (`_is_decrement` false) or decrement by a signed
// amount, as the C++ timer takes one: by its magnitude, the way its sign and
// the operation give.
bool
c_move(
    parity_pair&    _pair,
    bool            _is_decrement,
    re_std::int64_t _amount
)
{
    const bool             is_up     = ( (_amount >= 0) != _is_decrement );
    const re_std::uint64_t magnitude =
        (_amount >= 0)
            ? static_cast<re_std::uint64_t>(_amount)
            : static_cast<re_std::uint64_t>(-(_amount + 1)) + 1u;

    return (is_up) ? d_timer_ns64_add(&_pair.c.base, magnitude)
                   : d_timer_ns64_sub(&_pair.c.base, magnitude);
}

// parity_past_ceiling
//   function: whether either timer of a pair has passed k_parity_ceiling.
bool
parity_past_ceiling(
    const parity_pair& _pair
)
{
    return ( (c_elapsed(_pair) > k_parity_ceiling) ||
             (static_cast<re_std::uint64_t>(_pair.cpp.elapsed().count()) >
              k_parity_ceiling) );
}

// parity_same
//   function: whether the two timers agree on everything they report.
bool
parity_same(
    const parity_pair& _pair
)
{
    const re_std::uint64_t now = parity_now();

    return ( (static_cast<re_std::uint64_t>(_pair.cpp.elapsed().count()) ==
              c_elapsed(_pair))                                            &&
             (_pair.cpp.running() == d_timer_ns64_running(&_pair.c.base))  &&
             (_pair.cpp.expired() ==
              d_timer_ns64_limited_expired_at(&_pair.c, now))              &&
             ( (!_pair.has_limit) ||
               (static_cast<re_std::uint64_t>(
                    _pair.cpp.remaining().count()) ==
                d_timer_ns64_limited_remaining_at(&_pair.c, now)) ) );
}

// parity_next
//   function: the next number of a fixed xorshift sequence, so every run
// tries the same scripts.
re_std::uint64_t
parity_next(
    re_std::uint64_t& _state
)
{
    _state ^= (_state << 13);
    _state ^= (_state >> 7);
    _state ^= (_state << 17);

    return _state;
}

// parity_apply
//   function: applies operation `_op` with `_amount` to `_pair` (and, for
// compare and merge, `_other`). Returns true when both timers reported the
// same result.
bool
parity_apply(
    parity_pair& _pair,
    parity_pair& _other,
    unsigned     _op,
    re_std::int64_t _amount
)
{
    switch (_op)
    {
        case 0:
        {
            // the C++ timer refuses a start once expired (the banner's
            // second difference), and so the C timer is not started either
            const bool refused = _pair.cpp.expired();

            _pair.cpp.start();

            if (!refused)
            {
                (void)d_timer_ns64_start_at(&_pair.c.base,
                                            parity_now());
            }

            return true;
        }

        case 1:
            _pair.cpp.stop();
            (void)d_timer_ns64_stop_at(&_pair.c.base,
                                       parity_now());

            return true;

        case 2:
            return ( _pair.cpp.increment(DNsec(_amount)) ==
                     c_move(_pair, false, _amount) );

        case 3:
            return ( _pair.cpp.decrement(DNsec(_amount)) ==
                     c_move(_pair, true, _amount) );

        case 4:
            _pair.cpp.reset();
            d_timer_ns64_reset(&_pair.c.base);

            return true;

        case 5:
            return ( _pair.cpp.merge(_other.cpp) ==
                     d_timer_ns64_merge_at(&_pair.c.base,
                                           &_other.c.base,
                                           parity_now()) );

        case 6:
            return ( _pair.cpp.merge(_pair.cpp) ==
                     d_timer_ns64_merge_at(&_pair.c.base,
                                           &_pair.c.base,
                                           parity_now()) );

        default:
            return ( _pair.cpp.compare(_other.cpp) ==
                     d_timer_ns64_compare_at(&_pair.c.base,
                                             &_other.c.base,
                                             parity_now()) );
    }
}

}  // namespace

/*
tests_timer_parity_scripts
  Scripted operations, against the C timer.
  Tests the following:
  - for every limit, two pairs of timers are driven by fixed pseudo-random
    scripts of starts, stops, clock advances, increments and decrements by any
    amount, resets, merges (of the other timer and of itself) and compares
  - after every operation both timers of a pair report the same elapsed time,
    running state, expiry and remaining time, up to where the banner says
    their ranges part
  - increment, decrement and merge report the same cuts, and compare the same
    order
*/
bool tests_timer_parity_scripts()
{
    const std::size_t amount_count =
        (sizeof(k_parity_amounts) / sizeof(k_parity_amounts[0]));
    const std::size_t limit_count =
        (sizeof(k_parity_limits) / sizeof(k_parity_limits[0]));
    const std::size_t advance_count =
        (sizeof(k_parity_advances) / sizeof(k_parity_advances[0]));
    re_std::uint64_t     state = 0x9E3779B97F4A7C15ull;
    std::size_t       l     = 0;

    for (l = 0; l < limit_count; ++l)
    {
        std::size_t script = 0;

        for (script = 0; script < k_parity_scripts; ++script)
        {
            parity_pair pairs[2];
            std::size_t step = 0;

            parity_clock::s_ticks = 0;
            parity_make(pairs[0], k_parity_limits[l]);
            parity_make(pairs[1], k_parity_limits[script % limit_count]);

            for (step = 0; step < k_parity_script_length; ++step)
            {
                const re_std::uint64_t r      = parity_next(state);
                const unsigned      op     = static_cast<unsigned>(r % 9u);
                const std::size_t   which  = static_cast<std::size_t>(
                                                 (r >> 8) & 1u);
                const re_std::int64_t  amount =
                    k_parity_amounts[(r >> 16) % amount_count];
                parity_pair&        pair   = pairs[which];
                parity_pair&        other  = pairs[1u - which];

                bool agreed = true;

                // the ninth operation moves the clock
                if (op == 8u)
                {
                    parity_clock::s_ticks +=
                        k_parity_advances[(r >> 24) % advance_count];
                }
                else
                {
                    agreed = parity_apply(pair, other, op, amount);
                }

                // past the ceiling the two ranges part, and so may the cut
                // that took them there: the script ends
                if ( (parity_past_ceiling(pairs[0])) ||
                     (parity_past_ceiling(pairs[1])) )
                {
                    break;
                }

                if ( (!agreed)                 ||
                     (!parity_same(pairs[0]))  ||
                     (!parity_same(pairs[1])) )
                {
                    std::printf("    [parity] limit %lld, script %zu, step "
                                "%zu: operation %u, amount %lld: C++ %lld, "
                                "C %lld\n",
                                static_cast<long long>(k_parity_limits[l]),
                                script,
                                step,
                                op,
                                static_cast<long long>(amount),
                                static_cast<long long>(
                                    pair.cpp.elapsed().count()),
                                static_cast<long long>(c_elapsed(pair)));

                    return false;
                }
            }
        }
    }

    parity_clock::s_ticks = 0;

    return true;
}

NS_END  // testing
NS_END  // djinterp
