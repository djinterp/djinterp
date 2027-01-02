/*******************************************************************************
* djinterp [math]                                          quadrature_method.hpp
*
* How a definite integral is computed by rules that put their points where the
* function needs them: of any function of a real number, over a finite range or
* an infinite one, in a working type: float, double, long double or a pair of
* doubles (pair.hpp), wider than the answer's by default, so that what a
* rule's sums and the function itself lose is of digits the answer does not
* have. The four rules that do not adapt are quadrature_rule.hpp's, as is what
* these are made of.
*   THE RANGE is cut at 0 where it holds it, and each part at its middle, or
* where it has no end at the octave the function's weight begins in. A point
* is told by its distance from the end its part begins at, of which a pair
* keeps every digit however near that end is; and no rule reads the function
* at an end, nor at 0.
*   ITS SCALE is found first. The function is looked at at each octave towards
* an end, from the 20th below its part's length, or below 1, and out to
* infinity to the 24th above it; and past them at a few places, each 4096
* times as near or as far as the one before. Where it weighs more there, or
* swings, the octaves go on to there: so weight next to an end that a rule's
* points would pass over is not lost, and a function of any scale from some
* 1e-30 to 1e30 is integrated where it is.
*   GAUSS AND KRONROD'S rule, of 31 points about 15, gives each piece its
* integral, and its own two answers' difference that one's error: more than
* the error there is, by far where the function is smooth. The piece of the
* greatest is halved, and again, until their sum is below the answer's last
* place.
*   AN END the halves do not mend is given the double exponential rule, whose
* points crowd to it so fast that a power or a logarithm there is as any
* other function. What the function has nearer to the end than numbers go is
* estimated, and where it matters the integral is refused.
*   A PLACE WITHIN, a jump, a corner or a pole, is found to the last digit,
* by the greatest second difference of nine points, and made an end.
*   AN END WHERE IT SWINGS without end, as sin(x) / x does out to infinity
* and sin(1 / x) down to 0, is cut where the function changes sign, or at its
* turns, the tops and the bottoms of its swings, where it does not. The
* integrals between the cuts are the terms of a series, whose sum Levin's
* u-transformation (series_method.hpp) gives from some 15 of them on, of blocks
* of one term or more: an answer that another table, begun at another term,
* confirms. The function is then read at 2, 16 and 128 times as far, and looked
* at for what stands out of its swings; where what it adds up to there is not
* the rest the series takes, it is summed from further out.
*   WHAT IS REFUSED. An estimate past the tolerance: of an integral that has
* no value; of one whose weight lies past the numbers' range, as that of
* 1 / x^1.001 does; or of more points than the options allow. No numeric rule
* sees what lies between its points: a peak far narrower than the pieces the
* range is first cut in, and at no end of them, is passed over.
*   STEPS. S708's chunk, 108, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose integrals call it.
*
* OPTIONS
* -------
*   numeric_options.hpp's expr_quadrature_options.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/quadrature_method.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RULES THAT ADAPT
    --------------------
    1.  The solver
         1.  expr_quadrature_solver<Work>
*/

#ifndef DJINTERP_MATH_EXPR_QUADRATURE_METHOD_HPP
#define DJINTERP_MATH_EXPR_QUADRATURE_METHOD_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::fabs, std::log, std::ilogb, std::ldexp, ...
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "../math_common.hpp"         // NS_MATH
#include "./numeric_options.hpp"      // expr_quadrature_options
#include "./pair.hpp"                 // expr_work
#include "./quadrature_rule.hpp"      // expr_quadrature_pool, expr_block_table,
                                      // expr_kronrod_places
#include "./series_method.hpp"        // expr_estimate, expr_series_state
#include "./summation_options.hpp"    // expr_tolerance_of, expr_series_scale


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE RULES THAT ADAPT
//==============================================================================

// 1.1    The solver
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_quadrature_solver<Work>
    //   class: a definite integral computed once, as the banner says: of _f,
    // by the rule, from the pieces, with the most points and to the tolerance
    // of _options, a rule of the four left to expr_rule_in; _unit the answer's
    // type's epsilon, the relative error asked for; and _noise its values'
    // relative error, 0 for the working type's.
    template<typename Work>
    class expr_quadrature_solver
    {
    public:
        typedef expr_work<Work>             work;
        typedef expr_quadrature_work<Work>  more;
        typedef expr_quadrature_leg<Work>   leg;
        typedef typename leg::sight         sight;
        typedef expr_quadrature_piece<Work> piece;
        typedef expr_quadrature_pool<Work>  pool;

        // the answer, its error, and the integral of the function's magnitude;
        // and the points read and the pieces measured, each time one is
        Work        value;
        long double error;
        long double size;
        std::size_t points;
        std::size_t pieces;

        expr_quadrature_solver(
            const expr_integrand<Work>&    _f,
            const expr_quadrature_options& _options,
            long double                    _unit,
            long double                    _noise = 0.0L
        )
            : value(Work(0.0)),
              error(0.0L),
              size(0.0L),
              points(0),
              pieces(0),
              m_f(_f),
              m_rule(_options.rule),
              m_first( (_options.pieces < 1) ? 1 : _options.pieces ),
              m_most( (_options.points < 1) ? 1 : _options.points ),
              m_any(_options.tolerance < 0.0L),
              m_tolerance(expr_tolerance_of(
                  ( (_options.tolerance > 0.0L) ? _options.tolerance : 0.0L ),
                  _options.epsilons,
                  _unit)),
              m_relative_to(_options.relative_to),
              m_goal( ( (_options.tolerance > _unit) ? _options.tolerance
                                                     : _unit ) / 16.0L ),
              m_noise( (_noise > 0.0L) ? _noise : work::noise() ),
              m_half_pi(more::of(1.5707963267948966, 6.123233995736766e-17)),
              m_root_2(more::of(1.4142135623730951, -9.667293313452913e-17)),
              m_legs(),
              m_laid(),
              m_whole(),
              m_none(Work(0.0)),
              m_refused(false),
              m_nowhere(false),
              m_inside(false)
        {}

        // solve
        //   the integral from _from to _to, each a number or an infinity: value
        // its answer, the negative of the one from _to to _from where they are
        // in that order. not_finite where a bound is no number, or the function
        // none at each point of a piece, value then what it is there.
        expr_series_state
        solve(
            const Work& _from,
            const Work& _to
        )
        {
            const bool reversed = more::below(_to, _from);
            const Work low      = ( (reversed) ? _to   : _from );
            const Work high     = ( (reversed) ? _from : _to );

            // no range, or a bound that is no number
            if (!more::below(low, high))
            {
                value = ( (low == high) ? Work(0.0) : low + high );

                return ( (low == high) ? expr_series_state::found
                                       : expr_series_state::not_finite );
            }

            lay_out(low, high);

            // each piece by the rule, then the worst of them again
            for (std::size_t i = 0; ( (i < m_laid.size())  &&
                                      (!m_nowhere)         &&
                                      (!m_refused) ); ++i)
            {
                measure(m_laid[i]);

                if (m_rule == expr_quadrature::double_exponential)
                {
                    static_cast<void>(crowd(m_laid[i], m_whole, 0.0L));
                    m_laid[i].done = true;
                }

                m_whole.put(m_laid[i]);
            }

            refine(m_whole, true);
            m_whole.add_up();

            value = ( (reversed) ? -m_whole.value : m_whole.value );
            size  = m_whole.size;
            error = ( (m_whole.broken > 0)
                          ? std::numeric_limits<long double>::infinity()
                          : m_whole.error );

            // the function's own answer there
            if (m_nowhere)
            {
                value = ( (reversed) ? -m_none : m_none );

                return expr_series_state::not_finite;
            }

            return ( (accepted()) ? expr_series_state::found
                                  : expr_series_state::unsettled );
        }

    private:
        // a swing's place, in the distance outward: of a leg's end out to
        // infinity the distance, of one at a number 1 over it; whether the cuts
        // are where the function changes sign, or at its turns, the tops and
        // the bottoms of its swings; a quarter of its period; and the last
        // cut's surroundings, a point past it, what changes sign there, and the
        // step to the next
        struct swing
        {
            std::size_t leg;
            bool        endless;
            bool        signs;
            Work        quarter;
            Work        place;
            Work        there;
            Work        step;
        };

        // a stretch from a cut to the next: where it ends, how long it is, and
        // how high the function is on it on the mean; its integral, and that of
        // its magnitude; what tells it from the others of a period, its
        // integral, or at turns the function's height where it ends; and how
        // many of them it is, taken together
        struct stretch
        {
            long double place;
            long double length;
            long double mean;
            long double value;
            long double weight;
            long double mark;
            std::size_t count;
        };

        // an end's swings summed: the piece as that makes it, the stretches
        // read, what the answer has past the last of them, how many of them a
        // block of the answer's table has, and whether it reached the goal
        struct summation
        {
            piece                made;
            std::vector<stretch> seen;
            long double          rest;
            int                  block;
            bool                 near_goal;
        };

        // what the function further out says of its series: that it is so; that
        // it is not, or not yet, and is to be summed from further out; that the
        // function is another there, whose swings are to be looked at again;
        // that it is to be cut at its turns, as its changes of sign shift; or
        // that its integral has no end
        enum class verdict
        {
            holds,
            further,
            another,
            shifts,
            diverges
        };

        // accepted
        //   whether the answer is one: every piece measured, and the error's
        // estimate within the tolerance, or any asked for.
        bool
        accepted() const
        {
            const long double scale =
                ( (m_relative_to == expr_series_scale::terms)
                      ? size
                      : work::size(value) );

            return ( (!m_refused)           &&
                     (m_whole.broken == 0)  &&
                     (work::finite(value))  &&
                     ( (m_any) ||
                       (error <= (m_tolerance * scale) +
                                     (2.0L * m_whole.floor)) ) );
        }

        // allowed
        //   the greatest error the answer may have, of an integral of magnitude
        // _size: past it, it is refused.
        long double
        allowed(
            long double _size
        ) const
        {
            return ( (m_any) ? (std::numeric_limits<long double>::max)()
                             : m_tolerance * _size );
        }

        // goal_of
        //   the error the pieces of _all are refined to: of the whole integral
        // a sixteenth of the answer's last place, or of the tolerance given;
        // of a part of one, and where the answer all but cancels, what the
        // function's own rounding makes of it.
        long double
        goal_of(
            const pool& _all,
            bool        _whole
        ) const
        {
            const long double least = (4.0L * m_noise * _all.size) +
                                      (2.0L * _all.floor);
            const long double goal  =
                ( (_whole) ? m_goal * work::size(_all.value) : 0.0L );

            return ( (goal > least) ? goal : least );
        }

        // read, at, at_place
        //   the function: at a number; at a distance of a leg's; and in a
        // piece's own coordinate, a distance, or 1 over it where the piece is
        // endless, what the change of variable makes of it.
        Work
        read(
            const Work& _x
        )
        {
            ++points;

            return m_f(_x);
        }

        Work
        at(
            std::size_t _leg,
            const Work& _distance
        )
        {
            const Work end = m_legs[_leg].end;

            return read( (m_legs[_leg].up) ? end + _distance
                                           : end - _distance );
        }

        Work
        at_place(
            const piece& _p,
            const Work&  _place
        )
        {
            if (!_p.endless)
            {
                return at(_p.leg, _place);
            }

            const Work distance = Work(1.0) / _place;

            return (at(_p.leg, distance) * distance) * distance;
        }

        // lay_out
        //   the range from _low to _high in legs, and they in their first
        // pieces: cut at 0 where it holds it, a leg from each end of a part
        // to its middle, and one out to each infinity.
        void
        lay_out(
            const Work& _low,
            const Work& _high
        )
        {
            const Work        zero  = Work(0.0);
            const bool        below = work::finite(_low);
            const bool        above = work::finite(_high);
            const std::size_t part  = (m_first + 1) / 2;

            // on either side of 0
            if ( (_low < zero) && (zero < _high) )
            {
                lay_side(_low, zero, below, true, part);
                lay_side(zero, _high, true, above, part);

                return;
            }

            lay_side(_low, _high, below, above, m_first);

            return;
        }

        // lay_side
        //   the part from _low to _high, each finite where it says so, one at
        // least: in _count pieces, half of them from each end; or a leg out to
        // infinity.
        void
        lay_side(
            const Work& _low,
            const Work& _high,
            bool        _below,
            bool        _above,
            std::size_t _count
        )
        {
            if ( (_below) && (_above) )
            {
                const Work half = work::scaled(_high - _low, -1);

                lay_leg(_low, true, half, (_count + 1) / 2);
                lay_leg(_high, false, half, (_count + 1) / 2);
            }
            else
            {
                lay_endless( (_below) ? _low : _high, _below );
            }

            return;
        }

        // lay_leg
        //   a leg of _width, in _count equal pieces, or in one where its end's
        // rule is the only one.
        void
        lay_leg(
            const Work& _end,
            bool        _up,
            const Work& _width,
            std::size_t _count
        )
        {
            const std::size_t made  = add_leg(_end, _up, _width);
            const std::size_t count =
                ( (m_rule == expr_quadrature::double_exponential) ? 1
                                                                  : _count );
            const Work        whole = Work(static_cast<double>(count));
            Work              low   = Work(0.0);

            for (std::size_t i = 1; i <= count; ++i)
            {
                const Work high =
                    ( (i == count) ? _width
                                   : (_width * Work(static_cast<double>(i))) /
                                         whole );

                m_laid.push_back(piece(made, low, high, (i == 1)));
                low = high;
            }

            return;
        }

        // add_leg
        //   a leg of _width from _end, up or down, looked at at each octave
        // from the 20th below its width, or below 1 where that is less, and at
        // a few nearer; its place among the legs.
        std::size_t
        add_leg(
            const Work& _end,
            bool        _up,
            const Work& _width
        )
        {
            const std::size_t made  = m_legs.size();
            const int         past  = std::ilogb(work::size(_width));
            const int         first = -20 - ( (past > 0) ? past : 0 );

            m_legs.push_back(leg(_end, _up, _width, first));
            look_past(made, first, -1);
            look_over(made, first, -1);

            while (weighs_nearer(m_legs[made]))
            {
                look_over(made, m_legs[made].first - 12, -1);
            }

            return made;
        }

        // look_past
        //   the function seen on the leg _leg at eight places nearer than its
        // 2^_first'th unit, each a 4096th of the one before it, and where _last
        // is above 0 as many further than its 2^_last'th.
        void
        look_past(
            std::size_t _leg,
            int         _first,
            int         _last
        )
        {
            for (int j = 1; j <= 8; ++j)
            {
                m_legs[_leg].past.push_back(look(_leg, _first - (12 * j)));
            }

            for (int j = 1; ( (j <= 8) && (_last > 0) ); ++j)
            {
                m_legs[_leg].past.push_back(look(_leg, _last + (12 * j)));
            }

            return;
        }

        // look_over
        //   the function seen at each octave of the leg _leg from its
        // 2^_first'th unit to its 2^_last'th, those not seen before.
        void
        look_over(
            std::size_t _leg,
            int         _first,
            int         _last
        )
        {
            std::vector<sight> nearer;

            for (int j = _first; j < m_legs[_leg].first; ++j)
            {
                nearer.push_back(look(_leg, j));
            }

            leg& one = m_legs[_leg];

            one.first = ( (_first < one.first) ? _first : one.first );
            one.seen.insert(one.seen.begin(), nearer.begin(), nearer.end());

            for (int j = one.last + 1; j <= _last; ++j)
            {
                one.seen.push_back(look(_leg, j));
                one.last = j;
            }

            return;
        }

        // look
        //   the function seen on the leg _leg, at 2^_octave units, or at
        // _distance; of a weight below 0 where it is no finite number there, or
        // that is no place but the end itself, and below -1 where it is an
        // infinity, or has no value there.
        sight
        look(
            std::size_t _leg,
            int         _octave
        )
        {
            return look(_leg, work::scaled(m_legs[_leg].unit, _octave));
        }

        sight
        look(
            std::size_t _leg,
            const Work& _distance
        )
        {
            const Work end   = m_legs[_leg].end;
            sight      found = { _distance, -1.0L, 0 };

            if ( (!more::below(end, end + _distance)) ||
                 (!more::below(end - _distance, end)) )
            {
                return found;
            }

            const Work there = at(_leg, _distance);

            if (work::finite(there))
            {
                found.weight = work::size(there) * work::size(_distance);
                found.sign   = ( (work::size(there) == 0.0L)
                                     ? 0
                                     : ( (there > Work(0.0)) ? 1 : -1 ) );
            }
            else if ( (work::size(there) > 1.0L) ||
                      (m_f.has_none()) )
            {
                found.weight = -2.0L;
            }

            return found;
        }

        // greatest
        //   the place in _seen of the greatest weight, the first of them.
        static std::size_t
        greatest(
            const std::vector<sight>& _seen
        )
        {
            std::size_t best = 0;

            for (std::size_t i = 1; i < _seen.size(); ++i)
            {
                best = ( (_seen[i].weight > _seen[best].weight) ? i : best );
            }

            return best;
        }

        // first_change
        //   the place in _seen that is of another sign than those before it,
        // the first; or how many there are, where none is.
        static std::size_t
        first_change(
            const std::vector<sight>& _seen
        )
        {
            int sign = 0;

            for (std::size_t i = 0; i < _seen.size(); ++i)
            {
                if ( (sign != 0) && (_seen[i].sign == -sign) )
                {
                    return i;
                }

                sign = ( (_seen[i].sign != 0) ? _seen[i].sign : sign );
            }

            return _seen.size();
        }

        // weighs_nearer
        //   whether _of's function weighs more nearer to its end than at any of
        // its octaves, by what was seen past them.
        static bool
        weighs_nearer(
            const leg& _of
        )
        {
            const long double most = _of.seen[greatest(_of.seen)].weight;

            for (std::size_t i = 0; i < 8; ++i)
            {
                if ( (_of.past[i].distance < _of.seen[0].distance)  &&
                     (_of.past[i].weight > most)                    &&
                     (_of.past[i].weight > 0.0L) )
                {
                    return true;
                }
            }

            return false;
        }

        // begins_nearer
        //   whether _of's octaves are to begin nearer to its end: it weighs
        // more there, or swings in the first six of them.
        static bool
        begins_nearer(
            const leg& _of
        )
        {
            return ( (_of.past[7].distance < _of.seen[0].distance) &&
                     ( (weighs_nearer(_of)) ||
                       (first_change(_of.seen) < 6) ) );
        }

        // goes_further
        //   whether _of's octaves, of a leg without end, are to go on: it
        // swings from less than twenty of their last on, or does not yet, and
        // is as high at the last as at the one before it; or weighs nothing at
        // any of them, and something further out.
        static bool
        goes_further(
            const leg& _of
        )
        {
            const std::size_t count  = _of.seen.size();
            const std::size_t change = first_change(_of.seen);
            const long double most   = _of.seen[greatest(_of.seen)].weight;
            bool              beyond = false;

            if (!(_of.seen[count - 1].distance < _of.past[15].distance))
            {
                return false;
            }

            for (std::size_t i = 8; i < 16; ++i)
            {
                beyond = ( (beyond) ||
                           ( (_of.seen[count - 1].distance <
                                  _of.past[i].distance) &&
                             (_of.past[i].weight > 0.0L) ) );
            }

            return ( (most > 0.0L)
                         ? ( (change < count)
                                 ? (change + 20 > count)
                                 : ( (_of.seen[count - 1].weight == most) &&
                                     (_of.seen[count - 2].weight >=
                                          0.45L * most) ) )
                         : beyond );
        }

        // lay_endless
        //   a leg from _end out to infinity, looked at each octave from the
        // 2^-20th to the 2^24th, and on to either side as far as its weight and
        // its swings ask for, and cut about the one its weight begins in: a
        // piece up to a quarter of it, two octaves and the one it begins, and
        // an endless piece from there; or where the function is no number
        // further out and its weight was gone before, the octaves up to there.
        void
        lay_endless(
            const Work& _end,
            bool        _up
        )
        {
            const std::size_t made = m_legs.size();

            m_legs.push_back(leg(_end, _up, Work(1.0), -20));
            look_past(made, -20, 24);
            look_over(made, -20, 24);

            // to where its weight begins, or its swings, and far past it
            while (begins_nearer(m_legs[made]))
            {
                look_over(made, m_legs[made].first - 12, m_legs[made].last);
            }

            while (goes_further(m_legs[made]))
            {
                look_over(made, m_legs[made].first, m_legs[made].last + 12);
            }

            // the end's rule alone: below 1 and above it
            if (m_rule == expr_quadrature::double_exponential)
            {
                m_laid.push_back(piece(made, Work(0.0), Work(1.0), true));
                lay_last(made, Work(1.0));

                return;
            }

            const int   first  = m_legs[made].first;
            const int   begins = first + octave_of(m_legs[made].seen);
            const int   gone   = first + vanished(m_legs[made].seen);
            std::size_t cuts   = m_first / 8;
            Work        low    = work::scaled(Work(1.0), begins - 2);

            cuts = ( (cuts < 1) ? 1 : cuts );
            m_laid.push_back(piece(made, Work(0.0), low, true));

            for (int j = begins - 2; ( (j <= begins) ||
                                       (j < gone) ); ++j)
            {
                const Work start = work::scaled(Work(1.0), j);

                // the octave from the 2^j'th, each piece as long
                for (std::size_t i = 1; i <= cuts; ++i)
                {
                    const Work high = start +
                        (start * Work(static_cast<double>(i))) /
                            Work(static_cast<double>(cuts));

                    m_laid.push_back(piece(made, low, high, false));
                    low = high;
                }
            }

            if (gone < first)
            {
                lay_last(made, low);
            }

            return;
        }

        // lay_last
        //   an endless piece of the leg _leg, from _low.
        void
        lay_last(
            std::size_t _leg,
            const Work& _low
        )
        {
            m_laid.push_back(piece(_leg, _low, _low, true));
            m_laid.back().endless = true;

            return;
        }

        // changes
        //   how many of _seen are of another sign than the one before them.
        static int
        changes(
            const std::vector<sight>& _seen
        )
        {
            int found = 0;
            int sign  = 0;

            for (std::size_t i = 0; i < _seen.size(); ++i)
            {
                found += ( ( (sign != 0) && (_seen[i].sign == -sign) ) ? 1
                                                                       : 0 );
                sign   = ( (_seen[i].sign != 0) ? _seen[i].sign : sign );
            }

            return found;
        }

        // octave_of
        //   the octave of _seen its weight begins in: the first of half the
        // greatest; or where it swings, and may have none, that of its first
        // change of sign; the 20th for no weight.
        static int
        octave_of(
            const std::vector<sight>& _seen
        )
        {
            const long double most = _seen[greatest(_seen)].weight;

            if (changes(_seen) >= 5)
            {
                return static_cast<int>(first_change(_seen));
            }

            for (std::size_t i = 0; ( (most > 0.0L) &&
                                      (i < _seen.size()) ); ++i)
            {
                if (_seen[i].weight >= 0.5L * most)
                {
                    return static_cast<int>(i);
                }
            }

            return 20;
        }

        // vanished
        //   the last octave of _seen at which the function is a finite number,
        // where numbers go no further out, as of x^5 exp(-x), an infinity times
        // 0, and what it weighs there is nothing of the answer; else -1, as
        // where it has no value further out, or is an infinity.
        int
        vanished(
            const std::vector<sight>& _seen
        ) const
        {
            long double most  = 0.0L;
            int         last  = -1;
            bool        soars = false;

            for (std::size_t i = 0; i < _seen.size(); ++i)
            {
                most  = ( (_seen[i].weight > most) ? _seen[i].weight : most );
                last  = ( (_seen[i].weight >= 0.0L) ? static_cast<int>(i)
                                                    : last );
                soars = ( (_seen[i].weight < -1.0L) ||
                          ( (soars) && (_seen[i].weight < 0.0L) ) );
            }

            return ( ( (last >= 0)                                  &&
                       (most > 0.0L)                                &&
                       (!soars)                                     &&
                       (last + 1 < static_cast<int>(_seen.size()))  &&
                       (_seen[static_cast<std::size_t>(last)].weight <=
                            std::ldexp(m_goal * most, -10)) )
                         ? last
                         : -1 );
        }

        // measure
        //   GAUSS AND KRONROD: the integral of _p by the 31 points, and the
        // difference of the 15's as its error, no less than what rounding makes
        // of the function's values, and of the points, by how the values vary;
        // an infinite error where it is no finite number at one of them, and
        // nowhere to integrate it where it is none at all.
        void
        measure(
            piece& _p
        )
        {
            const Work  low    = ( (_p.endless) ? Work(0.0) : _p.low );
            const Work  high   = ( (_p.endless) ? Work(1.0) / _p.low
                                                : _p.high );
            const Work  width  = high - low;
            Work        fine   = Work(0.0);
            Work        coarse = Work(0.0);
            Work        none   = Work(0.0);
            Work        seen[31];
            long double weight = 0.0L;
            long double varies = 0.0L;
            int         broken = 0;

            ++pieces;

            // the points of each half, from its end to the middle
            for (int i = 0; i < 31; ++i)
            {
                const double* const row  =
                    expr_kronrod_row( (i < 16) ? i : i - 16 );
                const Work          step = width * more::of(row[0], row[1]);
                const Work          y    =
                    at_place(_p, ( (i < 16) ? low + step : high - step ));

                seen[i] = y;

                if (!work::finite(y))
                {
                    none = none + y;
                    ++broken;

                    continue;
                }

                fine    = fine + (more::of(row[2], row[3]) * y);
                coarse  = coarse + (more::of(row[4], row[5]) * y);
                weight += static_cast<long double>(row[2]) * work::size(y);
            }

            for (int i = 0; ( (i < 31) && (broken == 0) ); ++i)
            {
                varies += static_cast<long double>(
                              expr_kronrod_row( (i < 16) ? i : i - 16 )[2]) *
                          work::size(seen[i] - fine);
            }

            if (broken == 31)
            {
                m_nowhere = true;
                m_none    = none;
            }

            _p.value = fine * width;
            _p.size  = weight * work::size(width);
            _p.error = ( (broken > 0)
                             ? std::numeric_limits<long double>::infinity()
                             : work::size((fine - coarse) * width) );

            // no less than rounding's, or than what was seen there and is not
            // in it
            _p.floor  = more::least() *
                        ( (_p.endless) ? 4096.0L * work::size(_p.low)
                                       : work::size(width) );
            _p.least  = (m_noise * _p.size)                      +
                        (blur(_p) * varies * work::size(width))  +
                        _p.floor;
            _p.missed = Work(0.0);

            if (broken == 0)
            {
                long double missed = passed_over(_p, seen, low, width);

                // seen past the octaves: how far it goes, by those up to it
                if ( (missed > 0.0L) &&
                     (reached(_p.leg, _p.missed)) )
                {
                    missed = passed_over(_p, seen, low, width);
                }

                _p.error = ( (_p.error > missed) ? _p.error : missed );
            }

            _p.error = ( (_p.error > _p.least) ? _p.error : _p.least );

            return;
        }

        // blur
        //   how far a point of _p is rounded, of the piece's extent: its
        // distance's own rounding, and that of the number the leg's end makes
        // of it; a quarter of that, as the points' are some either way.
        long double
        blur(
            const piece& _p
        ) const
        {
            const long double reach  =
                work::size( (_p.endless) ? _p.low : _p.high );
            const long double extent =
                ( (_p.endless) ? reach : work::size(_p.high - _p.low) );

            return ((work::rounding() / 2.0L) +
                    more::lost(m_legs[_p.leg].end, reach)) *
                   (reach / extent) / 4.0L;
        }

        // passed_over
        //   the most that something seen in _p may weigh and its points, of the
        // values _seen, tell nothing of: where the function is not on their
        // polynomial, the difference over most of an octave there; _p.missed
        // the distance. 0 for no more than 64 times the rule's own error, or
        // than rounding makes of the polynomial, some 2^10 of the last places.
        // _low is where the piece's own coordinate begins, _width its extent.
        long double
        passed_over(
            piece&      _p,
            const Work* _seen,
            const Work& _low,
            const Work& _width
        ) const
        {
            const expr_kronrod_places& at     = expr_kronrod_places::get();
            const std::vector<sight>&  seen   = m_legs[_p.leg].seen;
            const std::vector<sight>&  past   = m_legs[_p.leg].past;
            const long double          low    =
                work::template to<long double>(_low);
            const long double          width  =
                work::template to<long double>(_width);
            long double                values[31];
            long double                top    = 0.0L;
            long double                most   = 0.0L;

            // past its octaves a swing's weight says nothing
            const std::size_t          count  =
                seen.size() + ( (changes(seen) >= 5) ? 0 : past.size() );

            for (std::size_t i = 0; i < count; ++i)
            {
                const sight& one = ( (i < seen.size())
                                         ? seen[i]
                                         : past[i - seen.size()] );

                if ( (one.weight < 0.0L)         ||
                     (!(one.distance > _p.low))  ||
                     ( (!_p.endless) && (!(one.distance < _p.high)) ) )
                {
                    continue;
                }

                // the points' values, the first time one is asked for
                for (int j = 0; ( (j < 31) && (top == 0.0L) ); ++j)
                {
                    values[j] = work::template to<long double>(_seen[j]);
                }

                for (int j = 0; j < 31; ++j)
                {
                    top = ( (std::fabs(values[j]) > top) ? std::fabs(values[j])
                                                         : top );
                }

                const long double distance =
                    work::template to<long double>(one.distance);
                const long double place    = ( (_p.endless) ? 1.0L / distance
                                                            : distance );
                // the function there, and in the piece's own coordinate
                const long double height   = static_cast<long double>(
                                                 one.sign) *
                    ( (_p.endless) ? one.weight * distance
                                   : one.weight / distance );
                const long double apart    = std::fabs(
                    height - on_polynomial(at, values,
                                           (place - low) / width));
                const long double weight   = 0.7L * apart * place;

                if ( (weight > most)              &&
                     (weight > 64.0L * _p.error)  &&
                     (apart > 1024.0L * top *
                                  std::numeric_limits<long double>::epsilon()) )
                {
                    most      = weight;
                    _p.missed = one.distance;
                }
            }

            return most;
        }

        // reached
        //   whether _distance on the leg _leg is past its octaves, which then
        // are seen up to it, and three more.
        bool
        reached(
            std::size_t _leg,
            const Work& _distance
        )
        {
            const leg& one    = m_legs[_leg];
            const int  octave = std::ilogb(work::size(_distance) /
                                           work::size(one.unit));

            if ( (octave >= one.first) && (octave <= one.last) )
            {
                return false;
            }

            look_over(_leg,
                      ( (octave < one.first) ? octave - 3 : one.first ),
                      ( (octave > one.last)  ? octave + 3 : one.last ));

            return true;
        }

        // on_polynomial
        //   the polynomial through the 31 points' _values, at _place of the
        // interval.
        static long double
        on_polynomial(
            const expr_kronrod_places& _at,
            const long double*         _values,
            long double                _place
        )
        {
            long double above = 0.0L;
            long double below = 0.0L;

            for (int i = 0; i < 31; ++i)
            {
                const long double apart = _place - _at.place[i];

                if (apart == 0.0L)
                {
                    return _values[i];
                }

                above += (_at.weight[i] / apart) * _values[i];
                below += _at.weight[i] / apart;
            }

            return above / below;
        }

        // settled
        //   whether the pieces of _all have no error to mend.
        bool
        settled(
            const pool& _all,
            bool        _whole
        ) const
        {
            return ( (_all.broken == 0) &&
                     (_all.error <= goal_of(_all, _whole)) );
        }

        // refine
        //   the piece of _all's greatest error mended, or halved, and again,
        // until its integral is settled, or nothing more is to be gained.
        void
        refine(
            pool& _all,
            bool  _whole
        )
        {
            while ( (!m_refused)  &&
                    (!m_nowhere)  &&
                    (!_all.pieces.empty()) )
            {
                // by the sums as kept, then added anew
                if (settled(_all, _whole))
                {
                    _all.add_up();

                    if (settled(_all, _whole))
                    {
                        return;
                    }
                }

                piece worst = _all.take();

                if ( (worst.done)        ||
                     (points >= m_most)  ||
                     (worst.error <= 1.01L * worst.least) )
                {
                    _all.put(worst);

                    return;
                }

                if (!mend(worst, _all, _whole))
                {
                    halve(worst, _all);
                }
            }

            return;
        }

        // mend
        //   _worst, out of _all, by what its place asks for, and into _all
        // again: an end that swings by its series, if that has a sum; an end
        // three halves deep, and each four from there, by its own rule, and
        // where that fails by the series of a swing too slight to be seen from
        // octaves; and a place four halves have not mended by finding what is
        // there. False where none of these is its case, or none has bettered
        // it.
        bool
        mend(
            piece& _worst,
            pool&  _all,
            bool   _whole
        )
        {
            const bool any     = (m_rule == expr_quadrature::automatic);
            const bool swinger = ( (m_rule == expr_quadrature::oscillating) &&
                                   (_worst.endless) );

            // an end, looked at once for its swings
            if ( ( (any) || (swinger) )  &&
                 (_worst.end)            &&
                 (!_worst.looked)        &&
                 (!m_inside) )
            {
                _worst.looked = true;

                if ( ( (swings(_worst)) || (swinger) ) &&
                     (sum_swings(_worst, _all, 40)) )
                {
                    _all.put(_worst);

                    return true;
                }
            }

            if (!any)
            {
                return false;
            }

            // an end that halves have not mended
            if ( (_worst.end)         &&
                 (_worst.measured())  &&
                 (_worst.depth >= _worst.next) )
            {
                const bool first = (_worst.next <= 3);

                _worst.next = _worst.depth + 4;

                if ( (crowd(_worst, _all, goal_of(_all, _whole) / 8.0L))  ||
                     (m_refused)                                          ||
                     ( (first)      &&
                       (!m_inside)  &&
                       (sum_swings(_worst, _all, 12)) ) )
                {
                    _all.put(_worst);

                    return true;
                }
            }

            Work below = Work(0.0);
            Work above = Work(0.0);

            // a place within
            if ( (!_worst.end)       &&
                 (_worst.stuck >= 4) )
            {
                if (place_within(_worst, below, above))
                {
                    part(_worst, below, above, _all);

                    return true;
                }

                _worst.stuck = -64;
            }

            return false;
        }

        // halve
        //   _p in two, into _all: at its middle, or twice as far out as it
        // begins; or in three where what was seen in it its points passed over:
        // at eight times that distance, or an eighth of it, if that is nearer
        // the end, and as much again, for what is left of it past the first.
        void
        halve(
            const piece& _p,
            pool&        _all
        )
        {
            Work cuts[2] = { ( (_p.endless)
                                   ? _p.low + _p.low
                                   : work::scaled(_p.low + _p.high, -1) ),
                             Work(0.0) };
            int  count   = 1;

            if (work::size(_p.missed) > 0.0L)
            {
                const int  way   = ( (_p.endless) ? -3 : 3 );
                const Work place = work::scaled(_p.missed, way);
                const Work past  = work::scaled(place, way);

                if ( (_p.endless) ? (place > cuts[0]) : (place < cuts[0]) )
                {
                    count   = ( ( (_p.endless) ? (past > _p.low)
                                               : (past < _p.high) ) ? 2 : 1 );
                    cuts[0] = ( ( (_p.endless) && (count == 2) ) ? past
                                                                 : place );
                    cuts[1] = ( (_p.endless) ? place : past );
                }
            }

            // no number between its bounds
            if ( (!work::finite(cuts[0]))         ||
                 (!more::below(_p.low, cuts[0]))  ||
                 ( (!_p.endless) && (!more::below(cuts[0], _p.high)) ) )
            {
                piece same = _p;

                same.done = true;
                _all.put(same);

                return;
            }

            for (int i = 0; i <= count; ++i)
            {
                const bool first = (i == 0);
                const bool last  = (i == count);
                piece      part  = _p;

                part.low     = ( (first) ? _p.low  : cuts[i - 1] );
                part.high    = ( (last)  ? _p.high : cuts[i] );
                part.endless = ( (_p.endless) && (last) );
                part.end     = ( (_p.end) &&
                                 ( (_p.endless) ? last : first ) );
                halved(_p, part);
                _all.put(part);
            }

            return;
        }

        // halved
        //   _half measured, one of those _p is halved in; whether it mended
        // much, by its error against a sixty-fourth of _p's.
        void
        halved(
            const piece& _p,
            piece&       _half
        )
        {
            measure(_half);
            ++_half.depth;

            _half.stuck = ( ( (!_half.measured()) ||
                              (_half.error > _p.error / 64.0L) )
                                ? _p.stuck + 1
                                : 0 );

            return;
        }

        // crowd
        //   THE DOUBLE EXPONENTIAL rule of _p, a piece at an end, whose error
        // it is to bring to _goal: true where its answer betters _p's, which it
        // then is. Its points are at w / (1 + e^(pi sinh |t|)) from the end, w
        // the piece's width, or from its other bound where t is above 0, t a
        // multiple of a step that halves, from 1/2, until the error is there,
        // or rounding is all of it, which more points make less. The integral
        // is refused where what lies nearer to the end than a number is, or the
        // function is one, or what rounding makes of the points there, is past
        // the error allowed with _others.
        bool
        crowd(
            piece&      _p,
            const pool& _others,
            long double _goal
        )
        {
            const Work        width    = ( (_p.endless) ? Work(1.0) / _p.low
                                                        : _p.high );
            const long double least    = std::ldexp(
                1.0L, work::digits + 10 - work::exponent);
            double            first    = -std::asinh(static_cast<double>(
                std::log(work::size(width) / least)) / 3.141592653589793);
            double            last     = 8.0;
            long double       lost     = 0.0L;
            long double       weight   = 0.0L;
            const long double beyond   = past_reach(_p, width, first);
            Work              sum      = Work(0.0);
            Work              before   = Work(0.0);
            Work              step     = Work(0.5);
            long double       changes[3] = { 0.0L, 0.0L, 0.0L };
            long double       loss     = 0.0L;
            piece             best     = _p;

            // what the end hides, by itself too much
            if (beyond > allowed(_others.size + _p.size))
            {
                m_refused = true;
                _p.error  = ( (beyond > _p.error) ? beyond : _p.error );

                return false;
            }

            for (int level = 0; level < 8; ++level)
            {
                // a point the function is no finite number at
                if (!crowd_level(_p, width, step, level, first, last, sum,
                                 weight, lost))
                {
                    return false;
                }

                const Work        now   = sum * step;
                const long double h     = work::size(step);
                long double       floor = 0.0L;

                // rounding's own errors, some either way: twice their root mean
                // square, and as many times it as there are
                loss       = 2.0L * std::sqrt(lost) * h;
                floor      = (m_noise * weight * h) + loss + beyond;
                changes[2] = changes[1];
                changes[1] = changes[0];
                changes[0] = work::size(now - before);
                before     = now;
                step       = work::scaled(step, -1);

                if (level < 2)
                {
                    continue;
                }

                // the digits it gains with each level, or none yet
                const bool        gains =
                    ( (level > 2)                        &&
                      (changes[0] < changes[1] / 10.0L)  &&
                      (changes[1] < changes[2] / 10.0L) );
                const long double most  =
                    ( (changes[0] > changes[1]) ? changes[0] : changes[1] );
                const long double error_now =
                    ( (gains) ? changes[0] * (changes[0] / changes[1])
                              : 4.0L * most );
                const long double total =
                    ( (error_now > floor) ? error_now : floor );

                if (total < best.error)
                {
                    best.value = now;
                    best.error = total;
                    best.least = floor;
                    best.size  = weight * h;
                }

                if ( (total <= _goal) ||
                     ( (changes[0] <= floor) &&
                       ( (loss <= _goal) || (level > 5) ) ) )
                {
                    break;
                }
            }

            // no digits left there
            if (loss > allowed(_others.size + best.size))
            {
                m_refused = true;
            }

            // no better, or of another integral, whose weight it passed over
            if ( (!(best.error < _p.error)) ||
                 (best.size < _p.size / 2.0L) )
            {
                return false;
            }

            best.size = ( (best.size > _p.size) ? best.size : _p.size );
            _p        = best;

            return true;
        }

        // past_reach
        //   the integral of what lies nearer to _p's end than the rule's term
        // at _first, the t of the least distance a number has, moved up to
        // where the function is a finite number: the term there over how fast
        // it falls, an infinity where it does not, or has no value there.
        long double
        past_reach(
            const piece& _p,
            const Work&  _width,
            double&      _first
        )
        {
            long double lost = 0.0L;
            Work        term = crowded(_p, _width, _first, lost);

            // no number there: halfway to one, and again
            if (!work::finite(term))
            {
                double bad  = _first;
                double good = 0.0;

                if (m_f.has_none())
                {
                    return std::numeric_limits<long double>::infinity();
                }

                term = Work(0.0);

                for (int i = 0; i < 24; ++i)
                {
                    const double middle = (good + bad) / 2.0;
                    const Work   there  = crowded(_p, _width, middle, lost);

                    if (work::finite(there))
                    {
                        good = middle;
                        term = there;
                    }
                    else
                    {
                        bad = middle;
                    }
                }

                _first = good;
            }

            const long double here = work::size(term);
            const long double next = work::size(
                crowded(_p, _width, _first + 0.0625, lost));

            if (here == 0.0L)
            {
                return 0.0L;
            }

            return ( (next > here)
                         ? here * 0.0625L / std::log(next / here)
                         : std::numeric_limits<long double>::infinity() );
        }

        // crowd_level
        //   the terms of a level, those not of the one before, added to _sum,
        // and their magnitudes to _weight: at the first from t = 0 either way
        // until two in a row are nothing of it, which is where the others end;
        // false where one is no finite number.
        bool
        crowd_level(
            const piece& _p,
            const Work&  _width,
            const Work&  _step,
            int          _level,
            double&      _first,
            double&      _last,
            Work&        _sum,
            long double& _weight,
            long double& _lost
        )
        {
            const double step = static_cast<double>(work::size(_step));

            for (int side = -1; side <= 1; side += 2)
            {
                int nothing = 0;

                for (int k = ( ( (_level > 0) || (side > 0) ) ? 1 : 0 );
                     nothing < 2;
                     k += ( (_level > 0) ? 2 : 1 ))
                {
                    const double t = static_cast<double>(side * k) * step;

                    if ( (t < _first) || (t > _last) )
                    {
                        break;
                    }

                    const Work term = crowded(_p, _width, t, _lost);

                    if (!work::finite(term))
                    {
                        return false;
                    }

                    _sum     = _sum + term;
                    _weight += work::size(term);

                    // at the first level: whether the terms are done
                    if (_level == 0)
                    {
                        nothing = ( (work::size(term) <=
                                         _weight * work::rounding() / 1024.0L)
                                        ? nothing + 1
                                        : 0 );

                        if (nothing == 2)
                        {
                            _first = ( (side < 0) ? t : _first );
                            _last  = ( (side < 0) ? _last : t );
                        }
                    }
                }
            }

            return true;
        }

        // crowded
        //   the rule's term at _t: the function at its point times the point's
        // derivative; and what rounding may make of it, for the distance lost
        // in the point's number, squared and added to _lost.
        Work
        crowded(
            const piece& _p,
            const Work&  _width,
            double       _t,
            long double& _lost
        )
        {
            const Work grown  = more::exp(Work(std::fabs(_t)));
            const Work shrunk = Work(1.0) / grown;
            const Work ratio  = more::exp(m_half_pi * (shrunk - grown));
            const Work rest   = Work(1.0) / (Work(1.0) + ratio);
            const Work part   = _width * (ratio * rest);
            const Work place  = ( (_t > 0.0) ? _width - part : part );
            const Work term   = at_place(_p, place) *
                                (((m_half_pi * (grown + shrunk)) * rest) *
                                 part);

            if (!_p.endless)
            {
                const long double one = work::size(term) *
                                        more::lost(m_legs[_p.leg].end,
                                                   work::size(place));

                _lost += one * one;
            }

            return term;
        }

        // place_within
        //   a place in _p the function is not smooth at, however near it is
        // looked at, by nine points of a stretch, halved about the greatest of
        // their second differences until the numbers there are next to one
        // another: written to _below and _above, the two the greatest change
        // lies between, or both the point where it is no finite number. False
        // where the stretch comes to look like a line, or like a number.
        bool
        place_within(
            const piece& _p,
            Work&        _below,
            Work&        _above
        )
        {
            const Work end  = m_legs[_p.leg].end;
            const bool up   = m_legs[_p.leg].up;
            Work       low  = ( (up) ? end + _p.low  : end - _p.high );
            Work       high = ( (up) ? end + _p.high : end - _p.low );
            Work       seen[9];
            int        step = 1;

            for (int level = 0; level < work::digits + 40; ++level)
            {
                // the points not seen yet: at first each, then each other one
                for (int i = step - 1; i < 9; i += step)
                {
                    const Work place = ninth(low, high, i);

                    seen[i] = read(place);

                    if (!work::finite(seen[i]))
                    {
                        _below = place;
                        _above = place;

                        return true;
                    }
                }

                const int         third  = roughest(seen);
                const Work        width  = high - low;
                const long double reach  =
                    ( (work::size(low) > work::size(high)) ? work::size(low)
                                                           : work::size(high) );
                const int         change = steepest(seen);

                if (third < 0)
                {
                    return false;
                }

                _below = ninth(low, high, change);
                _above = ninth(low, high, change + 1);

                // half of it, from the start, the quarter or the middle
                const Work half  = work::scaled(width, -1);
                const Work start = low +
                    work::scaled(width * Work(static_cast<double>(third)), -2);

                high = ( (third == 2) ? high : start + half );
                low  = start;

                if ( (work::size(high - low) <=
                          2.0L * work::rounding() * reach) ||
                     (!(high - low < width)) )
                {
                    return true;
                }

                for (int i = 0; i < 5; ++i)
                {
                    seen[i] = seen[i + (2 * third)];
                }

                for (int i = 4; i > 0; --i)
                {
                    seen[2 * i] = seen[i];
                }

                step = 2;
            }

            return true;
        }

        // ninth
        //   the _i'th of nine points from _low to _high.
        static Work
        ninth(
            const Work& _low,
            const Work& _high,
            int         _i
        )
        {
            return ( (_i == 8)
                         ? _high
                         : _low + work::scaled((_high - _low) *
                                               Work(static_cast<double>(_i)),
                                               -3) );
        }

        // roughest
        //   which half of the nine values _seen has the greatest second
        // difference: from the first, 0, the third, 1, or the fifth, 2, the
        // middle one where it is as great; or -1 where they lie on a line but
        // for a fiftieth of their range, or their range is nothing of them.
        int
        roughest(
            const Work* _seen
        ) const
        {
            long double rough[3] = { 0.0L, 0.0L, 0.0L };
            Work        least    = _seen[0];
            Work        most     = _seen[0];

            for (int i = 1; i < 9; ++i)
            {
                least = ( (_seen[i] < least) ? _seen[i] : least );
                most  = ( (_seen[i] > most) ? _seen[i] : most );
            }

            for (int i = 1; i < 8; ++i)
            {
                const long double bend = work::size(
                    (_seen[i - 1] - _seen[i]) + (_seen[i + 1] - _seen[i]));

                // the halves the three points are in
                for (int j = 0; j < 3; ++j)
                {
                    if ( (i > 2 * j) && (i < (2 * j) + 4) )
                    {
                        rough[j] = ( (bend > rough[j]) ? bend : rough[j] );
                    }
                }
            }

            const long double range = work::size(most - least);
            const long double whole =
                ( (work::size(least) > work::size(most)) ? work::size(least)
                                                         : work::size(most) );
            const long double top   =
                ( (rough[0] > rough[2]) ? rough[0] : rough[2] );

            if ( ( (top <= 0.02L * range) && (rough[1] <= 0.02L * range) ) ||
                 (range <= std::ldexp(m_goal * whole, -6)) )
            {
                return -1;
            }

            return ( (rough[1] >= 0.999L * top)
                         ? 1
                         : ( (rough[0] >= rough[2]) ? 0 : 2 ) );
        }

        // steepest
        //   the first of the two of the nine values _seen, next to one another,
        // that differ most.
        static int
        steepest(
            const Work* _seen
        )
        {
            long double most  = -1.0L;
            int         found = 0;

            for (int i = 0; i < 8; ++i)
            {
                const long double change = work::size(_seen[i + 1] - _seen[i]);

                found = ( (change > most) ? i : found );
                most  = ( (change > most) ? change : most );
            }

            return found;
        }

        // part
        //   _p, cut at a place within it, from _below to _above, into _all: a
        // leg from each of them to _p's own bound, whose end's rule is the
        // first it is given; and what lies between them, of the two values
        // there, all of it its error.
        void
        part(
            const piece& _p,
            const Work&  _below,
            const Work&  _above,
            pool&        _all
        )
        {
            const Work end  = m_legs[_p.leg].end;
            const bool up   = m_legs[_p.leg].up;
            const Work low  = ( (up) ? end + _p.low  : end - _p.high );
            const Work high = ( (up) ? end + _p.high : end - _p.low );

            if (more::below(low, _below))
            {
                part_at(_below, false, _below - low, _p.depth, _all);
            }

            if (more::below(_above, high))
            {
                part_at(_above, true, high - _above, _p.depth, _all);
            }

            // the numbers next to one another
            if (more::below(_below, _above))
            {
                const Work        width = _above - _below;
                const Work        first = read(_below);
                const Work        last  = read(_above);
                const long double least = work::size(first);
                const long double most  = work::size(last);
                piece             gap(_p.leg, _p.low, _p.low, false);

                gap.done  = true;
                gap.value = work::scaled((first + last) * width, -1);
                gap.size  = ( (least > most) ? least : most ) *
                            work::size(width);
                gap.error = gap.size;
                _all.put(gap);
            }

            return;
        }

        void
        part_at(
            const Work& _end,
            bool        _up,
            const Work& _width,
            int         _depth,
            pool&       _all
        )
        {
            piece made(add_leg(_end, _up, _width), Work(0.0), _width, true);

            measure(made);
            made.depth = _depth;
            made.next  = _depth;
            _all.put(made);

            return;
        }

        // swings
        //   whether the function swings at _p's end, from what was seen there,
        // looked at once more, between the octaves, as far as it weighs
        // anything: by five changes of sign; or where its weight falls towards
        // the end by six turns of how fast it does, each by half as much again;
        // one of them at least in the quarter next to the end. One that stops
        // there of a sudden does not.
        bool
        swings(
            const piece& _p
        )
        {
            std::vector<sight> seen;
            long double        all        = 0.0L;
            long double        most[2]    = { 0.0L, 0.0L };
            long double        logs[2]    = { 0.0L, 0.0L };
            int                changes[2] = { 0, 0 };
            int                turns[2]   = { 0, 0 };
            int                sign       = 0;
            int                turn       = 0;
            std::size_t        count      = 0;

            look_between(_p, seen);

            const std::size_t looked = seen.size();

            for (std::size_t i = 0; i < looked; ++i)
            {
                all = ( (seen[i].weight > all) ? seen[i].weight : all );
            }

            // those that weigh anything, in their order
            for (std::size_t i = 0; i < looked; ++i)
            {
                if ( (seen[i].sign != 0) &&
                     (seen[i].weight > std::ldexp(m_goal * all, -16)) )
                {
                    seen[count] = seen[i];
                    ++count;
                }
            }

            for (std::size_t i = 0; i < count; ++i)
            {
                const int         half   = ( (2 * i < count) ? 0 : 1 );
                const int         last   = ( (4 * i < 3 * count) ? 0 : 1 );
                const long double height = std::log(seen[i].weight);
                const long double bend   = height - (2.0L * logs[1]) + logs[0];
                const int         now    =
                    ( (i < 2) ? 0
                              : ( (bend > 0.7L)
                                      ? 1
                                      : ( (bend < -0.7L) ? -1 : 0 ) ) );

                changes[last] += ( (seen[i].sign == -sign) ? 1 : 0 );
                turns[last]   += ( ( (now != 0) && (now == -turn) ) ? 1 : 0 );
                most[half]     = ( (seen[i].weight > most[half])
                                       ? seen[i].weight
                                       : most[half] );
                sign           = seen[i].sign;
                turn           = ( (now != 0) ? now : turn );
                logs[0]        = logs[1];
                logs[1]        = height;
            }

            // nothing past them, and not by falling
            if ( (count == 0) ||
                 ( (count + 4 < looked) &&
                   (seen[count - 1].weight > std::ldexp(all, -16)) ) )
            {
                return false;
            }

            return ( ( (changes[0] + changes[1] >= 5) &&
                       (changes[1] >= 1) )  ||
                     ( (turns[0] + turns[1] >= 6)  &&
                       (turns[1] >= 1)             &&
                       (most[1] < 0.5L * most[0]) ) );
        }

        // look_between
        //   what is seen in _p's stretch of its leg, and between each two of
        // its octaves too, into _seen: outward, towards the end that _p is at.
        void
        look_between(
            const piece&        _p,
            std::vector<sight>& _seen
        )
        {
            const std::vector<sight> octaves = m_legs[_p.leg].seen;
            const std::size_t        count   = octaves.size();

            for (std::size_t i = 0; i < count; ++i)
            {
                const sight& one = octaves[ (_p.endless) ? i : count - 1 - i ];

                if ( (_p.endless) ? (one.distance < _p.low)
                                  : (one.distance > _p.high) )
                {
                    continue;
                }

                _seen.push_back(one);
                _seen.push_back(look(_p.leg,
                                     ( (_p.endless)
                                           ? one.distance * m_root_2
                                           : one.distance / m_root_2 )));
            }

            return;
        }

        // swung
        //   the function at _place outward, _s says of which end.
        Work
        swung(
            const swing& _s,
            const Work&  _place
        )
        {
            return at(_s.leg, ( (_s.endless) ? _place : Work(1.0) / _place ));
        }

        // turned
        //   what changes sign at a cut: the function, or at one of its turns
        // what it gains in the half period about _place.
        Work
        turned(
            const swing& _s,
            const Work&  _place
        )
        {
            return ( (_s.signs) ? swung(_s, _place)
                                : swung(_s, _place + _s.quarter) -
                                      swung(_s, _place - _s.quarter) );
        }

        // first_swing
        //   the first octave outward from _from, of _octaves, that has three
        // changes of sign, or else three low places, as many at a number of
        // points as at another, some 16 to 4883 and no multiples, or a fast
        // swing would look the same slow one at both: _s made of them, at its
        // start, signs where it has the first; false where none has, or it
        // swings too fast to tell.
        bool
        first_swing(
            const piece& _p,
            const Work&  _from,
            int          _octaves,
            swing&       _s
        )
        {
            Work from = _from;

            _s.leg     = _p.leg;
            _s.endless = _p.endless;

            for (int octave = 0; ( (octave < _octaves) &&
                                   (points < m_most) ); ++octave)
            {
                int  counts[2] = { -1, -1 };
                bool told      = false;

                for (int n = 16; ( (n <= 4883) && (!told) );
                     n = (2 * n) + (n / 4) + 1)
                {
                    int now[2] = { 0, 0 };

                    count_swings(_s, from, n, now);
                    told      = ( (now[0] == counts[0])  &&
                                  (now[1] == counts[1])  &&
                                  (6 * now[0] <= n)      &&
                                  (6 * now[1] <= n) );
                    counts[0] = now[0];
                    counts[1] = now[1];
                }

                if (!told)
                {
                    return false;
                }

                // three of either, half a period from one to the next, or from
                // a low place to a high one; or an octave further
                if ( (counts[0] >= 3) || (counts[1] >= 3) )
                {
                    _s.signs   = (counts[0] >= 3);
                    _s.step    = from / Work(static_cast<double>(
                        (_s.signs) ? counts[0] : 2 * counts[1]));
                    _s.quarter = work::scaled(_s.step, -1);
                    _s.place   = from;

                    return true;
                }

                from = from + from;
            }

            return false;
        }

        // count_swings
        //   the changes of sign of the function, _counts[0], and its low
        // places, _counts[1], at _n equal steps from _from to twice it.
        void
        count_swings(
            const swing& _s,
            const Work&  _from,
            int          _n,
            int*         _counts
        )
        {
            Work last = Work(0.0);
            Work past = Work(0.0);
            int  sign = 0;

            for (int i = 0; i <= _n; ++i)
            {
                const Work now  = swung(_s, _from +
                    ((_from * Work(static_cast<double>(i))) /
                     Work(static_cast<double>(_n))));
                const int  side =
                    ( (work::size(now) == 0.0L)
                          ? 0
                          : ( (now > Work(0.0)) ? 1 : -1 ) );

                _counts[0] += ( ( (side != 0) && (side == -sign) ) ? 1 : 0 );
                sign        = ( (side != 0) ? side : sign );

                // lower than both beside it, and by more than rounding
                if ( (i >= 2)         &&
                     (last < past)    &&
                     (!(now < last))  &&
                     (work::size(past - last) >
                          std::ldexp(work::size(last), -30)) )
                {
                    ++_counts[1];
                }

                past = last;
                last = now;
            }

            return;
        }

        // next_cut
        //   the next place outward where what turned() gives changes sign, by
        // steps of a quarter of the last stretch, then by the secant between
        // two of either sign, or their middle: _cut it, and _s past it; false
        // where there is none in 64 steps, or the function is no finite number.
        bool
        next_cut(
            swing& _s,
            Work&  _cut
        )
        {
            const Work quarter = work::scaled(_s.step, -2);

            for (int i = 0; i < 64; ++i)
            {
                const Work place = _s.place + quarter;
                const Work there = turned(_s, place);

                if (!work::finite(there))
                {
                    return false;
                }

                if ( ( (_s.there > Work(0.0)) && (there < Work(0.0)) ) ||
                     ( (_s.there < Work(0.0)) && (there > Work(0.0)) ) )
                {
                    _cut     = cut_between(_s, place, there);
                    _s.place = _cut + work::scaled(quarter, -1);
                    _s.there = turned(_s, _s.place);

                    return true;
                }

                _s.place = place;
                _s.there = there;
            }

            return false;
        }

        // cut_between
        //   the change of sign between _s's place and _high, where it is
        // _above, to the working type's last places.
        Work
        cut_between(
            const swing& _s,
            const Work&  _high,
            const Work&  _above
        )
        {
            Work              low   = _s.place;
            Work              high  = _high;
            Work              below = _s.there;
            Work              above = _above;
            const bool        rises = (above > Work(0.0));
            const long double least =
                64.0L * work::noise() *
                ( (work::size(below) > work::size(above)) ? work::size(below)
                                                          : work::size(above) );
            int               side  = 0;

            for (int i = 0; i < 128; ++i)
            {
                if (work::size(high - low) <=
                        8.0L * work::rounding() * work::size(high))
                {
                    break;
                }

                Work place = high - ((above * (high - low)) / (above - below));

                if ( (!more::below(low, place)) ||
                     (!more::below(place, high)) )
                {
                    place = work::scaled(low + high, -1);
                }

                const Work there = turned(_s, place);

                if (work::size(there) <= least)
                {
                    return place;
                }

                // the end of its own sign, the other's value halved where that
                // end has stood still twice
                if ((there > Work(0.0)) == rises)
                {
                    high  = place;
                    above = there;
                    below = ( (side == 1) ? work::scaled(below, -1) : below );
                    side  = 1;
                }
                else
                {
                    low   = place;
                    below = there;
                    above = ( (side == -1) ? work::scaled(above, -1) : above );
                    side  = -1;
                }
            }

            return work::scaled(low + high, -1);
        }

        // sum_swings
        //   _p, an end that swings, by its series from its first swings on: cut
        // where the function changes sign, if it does, and where that does not
        // reach the goal at its turns, the better of the two taken; and again
        // from further out where the function there is not what the series
        // takes it for, or the goal is not reached. False where it does not
        // swing there, or not on, or its integral does not converge, or no
        // series' answer is within the error allowed with _others.
        bool
        sum_swings(
            piece&      _p,
            const pool& _others,
            int         _octaves
        )
        {
            summation kept  = none_of(_p);
            Work      from  = ( (_p.endless) ? _p.low : Work(1.0) / _p.high );
            verdict   said  = verdict::another;
            bool      signs = false;
            bool      turns = false;
            swing     s;

            for (int i = 0; ( (i < 8) && (points < m_most) ); ++i)
            {
                summation best  = none_of(_p);
                Work      place = Work(0.0);

                // as it was seen to swing, but where it is another there
                if (said == verdict::another)
                {
                    if (!first_swing(_p, from, _octaves, s))
                    {
                        break;
                    }

                    signs = s.signs;
                    turns = !signs;
                }

                bool taken = !turns;

                for (int way = ( (turns) ? 1 : 0 );
                     ( (way < 2) && (!best.near_goal) );
                     ++way)
                {
                    summation made = none_of(_p);

                    s.signs = (way == 0);

                    if ( (sum_from(made, _others, s)) &&
                         ( (best.seen.empty()) ||
                           (made.made.error < best.made.error) ) )
                    {
                        best  = made;
                        taken = s.signs;
                    }
                }

                s.signs = taken;

                if (best.seen.empty())
                {
                    break;
                }

                const long double enough =
                    allowed(_others.size + best.made.size) / 4.0L;

                said = judged(s, best, _others, signs, place);

                if (said == verdict::diverges)
                {
                    return false;
                }

                if (said == verdict::shifts)
                {
                    turns = true;

                    continue;
                }

                if ( (said == verdict::holds) &&
                     ( (kept.seen.empty()) ||
                       (best.made.error < kept.made.error) ) )
                {
                    kept = best;
                }

                if ( (said == verdict::holds) &&
                     ( (best.near_goal) || (best.made.error <= enough) ) )
                {
                    break;
                }

                const stretch last   = last_block(best);
                const Work    longer = work::of_long(longer_at(best, place));

                s.quarter = s.quarter * longer;
                s.step    = work::of_long(
                    last.length / static_cast<long double>(last.count)) *
                            longer;
                s.place   = place;
                from      = place;
            }

            if ( (kept.seen.empty()) ||
                 (!(kept.made.error <=
                        allowed(_others.size + kept.made.size))) )
            {
                return false;
            }

            kept.made.done = true;
            _p             = kept.made;

            return true;
        }

        // whole_block
        //   how many stretches make a block of _of's answer, or two: an even
        // number, for swings to either side.
        static std::size_t
        whole_block(
            const summation& _of
        )
        {
            return static_cast<std::size_t>(
                (_of.block % 2 == 0) ? _of.block : 2 * _of.block);
        }

        // last_block
        //   the last of _of's blocks, as one stretch.
        static stretch
        last_block(
            const summation& _of
        )
        {
            const std::size_t block = whole_block(_of);

            return together(_of.seen, _of.seen.size() - block, block);
        }

        // middle_block
        //   the one about half way to it, as many whole blocks nearer.
        static stretch
        middle_block(
            const summation& _of
        )
        {
            const std::size_t block = whole_block(_of);
            const std::size_t first = _of.seen.size() - block;

            return together(_of.seen,
                            first - (block * (first / (2 * block))),
                            block);
        }

        // longer_at
        //   how many times as long as the last of _of's stretches one is at
        // _place, as they grew from the middle ones to it.
        static long double
        longer_at(
            const summation& _of,
            const Work&      _place
        )
        {
            const stretch last   = last_block(_of);
            const stretch middle = middle_block(_of);

            return std::pow(work::size(_place) / last.place,
                            -fall(middle.place, middle.length,
                                  last.place, last.length));
        }

        // none_of
        //   _p's swings, none of them summed.
        static summation
        none_of(
            const piece& _p
        )
        {
            const summation none = {
                _p, std::vector<stretch>(), 0.0L, 0, false };

            return none;
        }

        // sum_from
        //   _to's piece as the integral up to the first cut from _s's place on
        // and the series of those between the cuts from there: Levin's of the
        // partial sums, of blocks of 1, 2, 3, 4 and 6 terms, for swings of such
        // a period, each from eight terms on; and where the first is far out of
        // blocks as many times as long as make six of them the way there, as
        // steps that are short by it lose the sum's digits. Until one is within
        // the goal, with _others, after ten terms at least; or none has come
        // nearer to it in 56 of them, or there are 200, each that many times.
        // False where there are not ten, or no answer.
        bool
        sum_from(
            summation&   _to,
            const pool&  _others,
            const swing& _s
        )
        {
            const int                            blocks[8] = {
                1, 2, 3, 4, 6, 2, 4, 6 };
            const int                            starts[8] = {
                0, 4, 8, 16, 32, 48, 64, 96 };
            piece&                               p         = _to.made;
            swing                                s         = _s;
            Work                                 cut       = Work(0.0);
            pool                                 head;
            pool                                 terms;
            std::vector<expr_block_table<Work> > tables;
            expr_estimate<Work>                  best;
            int                                  better    = 0;

            s.there = turned(s, s.place);

            if (!next_cut(s, cut))
            {
                return false;
            }

            // how many terms lie nearer than the first, a place of its own
            const double past  = static_cast<double>(
                work::size(cut) / work::size(s.step));
            const int    times = ( (past < 12.0)
                                       ? 1
                                       : static_cast<int>(
                                             ( (past < 6144.0) ? past
                                                               : 6144.0 ) /
                                             6.0) );

            between_cuts(s,
                         ( (p.endless) ? p.low : Work(1.0) / p.high ),
                         cut,
                         true,
                         head);

            // those of the last three as many times as long
            for (int i = 0; i < 64; ++i)
            {
                const int block = i % 8;

                if ( (block < 5) || (times > 1) )
                {
                    tables.push_back(expr_block_table<Work>(
                        blocks[block],
                        starts[i / 8],
                        ( (block < 5) ? 1 : times ),
                        past));
                }
            }

            for (int n = 1; ( (n <= 200 * times)            &&
                              (n <= better + (56 * times))  &&
                              (!_to.near_goal)              &&
                              (points < m_most) ); ++n)
            {
                Work term = Work(0.0);

                if (!next_term(s, cut, true, term, terms, _to.seen))
                {
                    break;
                }

                for (std::size_t i = 0; i < tables.size(); ++i)
                {
                    if ( (n <= 200) || (tables[i].size > tables[i].block) )
                    {
                        tables[i].push(n, term, terms.value);
                    }
                }

                const expr_estimate<Work> now = agreed(tables, _to.block);

                better = ( (now.error < best.error / 4.0L) ? n : better );
                best   = now;

                const long double sum  = work::size(
                    _others.value + head.value + best.value);
                const long double all  = _others.size + head.size + terms.size;
                const long double goal =
                    ( (m_goal * sum > 4.0L * m_noise * all)
                          ? m_goal * sum
                          : 4.0L * m_noise * all );

                _to.near_goal = ( (n >= 10) &&
                                  (best.error <= goal / 4.0L) );
            }

            if ( (_to.seen.size() < 10) || (!best.found()) )
            {
                return false;
            }

            _to.rest = work::template to<long double>(best.value - terms.value);
            p.value  = head.value + best.value;
            p.error  = best.error + head.error + terms.error +
                       (m_noise * (head.size + terms.size));
            p.size   = head.size + terms.size;

            return true;
        }

        // agreed
        //   the answer of least error of _tables', the terms of its blocks in
        // _block: an error no less than twice what it is off from the nearest
        // of those that begin at another term, of blocks as long or a multiple
        // of them. What one takes for the limit where the terms are not yet, or
        // no longer, what it takes them for, another does not.
        static expr_estimate<Work>
        agreed(
            const std::vector<expr_block_table<Work> >& _tables,
            int&                                        _block
        )
        {
            expr_estimate<Work> answer;

            for (std::size_t i = 0; i < _tables.size(); ++i)
            {
                const expr_block_table<Work>& one     = _tables[i];
                long double                   nearest =
                    std::numeric_limits<long double>::infinity();

                if (!(one.best.error < answer.error))
                {
                    continue;
                }

                for (std::size_t j = 0; j < _tables.size(); ++j)
                {
                    const expr_block_table<Work>& other = _tables[j];

                    if ( (other.start != one.start)  &&
                         (other.best.found())        &&
                         (other.size % one.size == 0) )
                    {
                        const long double off = 2.0L * work::size(
                            other.best.value - one.best.value);

                        nearest = ( (off < nearest) ? off : nearest );
                    }
                }

                nearest = ( (one.best.error > nearest) ? one.best.error
                                                       : nearest );

                if (nearest < answer.error)
                {
                    answer       = one.best;
                    answer.error = nearest;
                    _block       = one.block;
                }
            }

            return answer;
        }

        // judged
        //   whether the function further out is what _of's series takes it for,
        // by enough to be part of an answer's error, with _others; whether its
        // integral has an end at all, _signs where it changes sign; or from
        // which _place on to sum it. Blocks of stretches, a period or more of
        // them each, in step with the last one read, are read at 2, 16 and 128
        // times the last cut.
        verdict
        judged(
            const swing&     _s,
            const summation& _of,
            const pool&      _others,
            bool             _signs,
            Work&            _place
        )
        {
            const stretch                      before = middle_block(_of);
            const stretch                      now    = last_block(_of);
            const Work                         length = work::of_long(
                now.length / static_cast<long double>(now.count));
            const long double                  least  =
                allowed(_others.size + _of.made.size) / 16.0L;
            std::vector<std::vector<stretch> > read;

            if (stands_out(_s, _of, _place))
            {
                _place = _place + _place;

                return verdict::another;
            }

            for (int times = 2; times <= 128; times *= 8)
            {
                const Work           place = work::of_long(
                    now.place * static_cast<long double>(times));
                std::vector<stretch> made;
                bool                 told  = true;

                if (read_block(_s, place, length,
                               work::of_long(longer_at(_of, place)),
                               (2 * now.count) - 1, made, told))
                {
                    read.push_back(made);

                    continue;
                }

                // too fast there to be read; or it swings no longer
                if ( (told) &&
                     (weight_at(_s, place) > least) )
                {
                    _place = place + place;

                    return verdict::another;
                }

                break;
            }

            if (!has_end(_s, before, now, read, _signs))
            {
                return verdict::diverges;
            }

            if ( (_s.signs)       &&
                 (_of.block > 1)  &&
                 (cuts_shift(_of, read, least)) )
            {
                return verdict::shifts;
            }

            // from there on where the goal is not reached
            _place = work::of_long(now.place);

            return ( (_of.block == 1)
                         ? stays_even(read, least, _place)
                         : adds_up(_of, before, now, read, least, _place) );
        }

        // cuts_shift
        //   whether the sums up to the function's changes of sign, of the
        // blocks _read, have not the integral for their limit: where its height
        // on the mean falls less than its swings', the changes shift along the
        // swings, and the sums by the square of the one over the other, which
        // is more than _least and does not fall.
        bool
        cuts_shift(
            const summation&                          _of,
            const std::vector<std::vector<stretch> >& _read,
            long double                               _least
        ) const
        {
            const std::size_t block     = whole_block(_of);
            long double       places[2] = { 0.0L, 0.0L };
            long double       off[2]    = { 0.0L, 0.0L };

            if (_read.size() < 2)
            {
                return false;
            }

            for (std::size_t i = 0; i < 2; ++i)
            {
                const std::vector<stretch>& read  = _read[_read.size() - 2 + i];
                const stretch               there = together(
                    read, in_step(_of.seen, read, block), block);

                places[i] = there.place;
                off[i]    = ( (there.weight > 0.0L)
                                  ? there.value * (there.value / there.weight)
                                  : 0.0L );
            }

            return ( (off[1] > _least) &&
                     (fall(places[0], off[0], places[1], off[1]) < 0.5L) );
        }

        // weight_at
        //   what the function weighs at _place outward, over an octave there.
        long double
        weight_at(
            const swing& _s,
            const Work&  _place
        )
        {
            return work::size(swung(_s, _place)) *
                   ( (_s.endless) ? work::size(_place)
                                  : 1.0L / work::size(_place) );
        }

        // has_end
        //   whether the stretches' integrals get small as those of an integral
        // that converges do: of a function that changes sign, _signs, each
        // stretch's, from 16 times the last cut to 128 times, or as far as it
        // was seen; of one that does not, as a power of the place past the
        // first. By _before and _now alone where nothing further was _read.
        bool
        has_end(
            const swing&                              _s,
            const stretch&                            _before,
            const stretch&                            _now,
            const std::vector<std::vector<stretch> >& _read,
            bool                                      _signs
        ) const
        {
            const std::size_t count  = _read.size();
            const stretch     last   =
                ( (count > 0) ? together(_read[count - 1], 0,
                                         _read[count - 1].size())
                              : _now );
            const stretch     nearer =
                ( (count > 1) ? together(_read[count - 2], 0,
                                         _read[count - 2].size())
                              : ( (count > 0) ? _now : _before ) );

            if (last.weight == 0.0L)
            {
                return true;
            }

            if (!_signs)
            {
                return (fall(nearer.place, nearer.weight / nearer.length,
                             last.place, last.weight / last.length) > 1.01L);
            }

            const long double each[2] = {
                nearer.weight / static_cast<long double>(nearer.count),
                last.weight / static_cast<long double>(last.count) };

            return ( (each[1] < 0.96L * each[0]) ||
                     (dies_away(_s, _now.mean)) );
        }

        // dies_away
        //   whether the function's height at the five furthest places it was
        // seen at, out to infinity, is less than half of _height.
        bool
        dies_away(
            const swing& _s,
            long double  _height
        ) const
        {
            const std::vector<sight>& past = m_legs[_s.leg].past;

            if ( (!_s.endless) || (past.size() < 16) )
            {
                return false;
            }

            for (std::size_t i = past.size() - 5; i < past.size(); ++i)
            {
                if (!(past[i].weight / work::size(past[i].distance) <
                          _height / 2.0L))
                {
                    return false;
                }
            }

            return true;
        }

        // stays_even
        //   of terms that alternate, whose limit is as near as they are small,
        // whether they do so further out: whether the function has no height
        // there on the mean, which a term and half of those beside it add up
        // to, that would weigh more than _least and is more than four times
        // what the swings' own height makes of it as it changes: by as much
        // again as from the one term to the other, or by a power of the place.
        // _place past where it has.
        verdict
        stays_even(
            const std::vector<std::vector<stretch> >& _read,
            long double                               _least,
            Work&                                     _place
        ) const
        {
            for (std::size_t i = 0; i < _read.size(); ++i)
            {
                const stretch*    at    = &_read[i][0];
                const long double each  = std::fabs(at[1].value);
                const long double level = std::fabs(
                    (at[0].value / 2.0L) + at[1].value + (at[2].value / 2.0L));
                const long double falls = std::fabs(at[0].value - at[2].value);
                const long double part  = at[1].length / at[1].place;

                if ( (level / part > _least)                &&
                     (level * each > 4.0L * falls * falls)  &&
                     (level > 4.0L * each * part * part) )
                {
                    _place = work::of_long(2.0L * at[2].place);

                    return verdict::further;
                }
            }

            return verdict::holds;
        }

        // adds_up
        //   of terms whose blocks add up to a height on the mean, whether the
        // rest of the answer past the last cut is what the blocks _read further
        // out add up to. The terms may pass through 0, and the sum up to there
        // be taken for the limit: so it is not where one of the blocks is of
        // another sign than _now, or more than twice what they fall to by then
        // and a quarter of a power; or where the rest is not within three times
        // what powers of the place between them, and past the last, make of
        // them; each by more than _least. _place then the place to sum it from:
        // past that block; or the first from which they fall by about one
        // power, twice as far as the last cut at least.
        verdict
        adds_up(
            const summation&                          _of,
            const stretch&                            _before,
            const stretch&                            _now,
            const std::vector<std::vector<stretch> >& _read,
            long double                               _least,
            Work&                                     _place
        ) const
        {
            const std::size_t block     = _now.count;
            const long double start     = _now.place - _now.length;
            const long double falls     =
                fall(_before.place - _before.length, _before.value,
                     start, _now.value);
            long double       at        = start;
            long double       height    = _now.value / _now.length;
            long double       rest      = -_now.value / 2.0L;
            long double       powers[4] = { falls, falls, falls, falls };
            std::size_t       steady    = 0;

            for (std::size_t i = 0; i < _read.size(); ++i)
            {
                const stretch     there = together(
                    _read[i], in_step(_of.seen, _read[i], block), block);
                const long double from  = there.place - there.length;
                const long double high  = there.value / there.length;

                if ( (0.7L * std::fabs(high) * from > _least) &&
                     ( (there.value * _now.value < 0.0L) ||
                       (std::fabs(there.value) >
                            2.0L * std::fabs(_now.value) *
                                std::pow(from / start, 0.25L - falls)) ) )
                {
                    _place = work::of_long(2.0L * there.place);

                    return verdict::further;
                }

                rest      += under(at, height, from, high);
                powers[i]  = fall(at, height, from, high);
                at         = from;
                height     = high;
            }

            const std::size_t last = ( (_read.empty()) ? 0 : _read.size() - 1 );

            // and past the last of them
            rest += ( (powers[last] > 1.01L)
                          ? at * height / (powers[last] - 1.0L)
                          : std::numeric_limits<long double>::infinity() );

            if ( (std::fabs(_of.rest - rest) <= _least) ||
                 ( (_of.rest * rest > 0.0L)                         &&
                   (std::fabs(_of.rest) <= 3.0L * std::fabs(rest))  &&
                   (std::fabs(rest) <= 3.0L * std::fabs(_of.rest)) ) )
            {
                return verdict::holds;
            }

            for (std::size_t i = 0; i < last; ++i)
            {
                steady = ( (std::fabs(powers[i] - powers[last]) > 0.25L)
                               ? i + 1
                               : steady );
            }

            _place = ( (steady > 1) ? work::of_long(_read[steady - 1][0].place)
                                    : work::of_long(2.0L * _now.place) );

            return verdict::further;
        }

        // stands_out
        //   whether the function is anywhere past the last cut four times as
        // high as its swings would be on the mean, as they changed from the
        // middle block of _of to the last, and a quarter of a power: at eight
        // places an octave, for eight octaves; _place the furthest out.
        bool
        stands_out(
            const swing&     _s,
            const summation& _of,
            Work&            _place
        )
        {
            const stretch     last   = last_block(_of);
            const stretch     middle = middle_block(_of);
            const long double power  = fall(middle.place, middle.mean,
                                            last.place, last.mean);
            bool              found  = false;

            for (int i = 1; i <= 64; ++i)
            {
                const long double out   = std::pow(
                    2.0L, static_cast<long double>(i) / 8.0L);
                const Work        place = work::of_long(last.place * out);
                const Work        there = swung(_s, place);

                if ( (work::finite(there)) &&
                     (work::size(there) >
                          4.0L * last.mean * std::pow(out, 0.25L - power)) )
                {
                    _place = place;
                    found  = true;
                }
            }

            return found;
        }

        // fall
        //   the power of a place that a height falls by, from _before at _from
        // to _now at _to, whatever their signs; 0 where either is none.
        static long double
        fall(
            long double _from,
            long double _before,
            long double _to,
            long double _now
        )
        {
            return ( ( (_before != 0.0L)  &&
                       (_now != 0.0L)     &&
                       (_from != _to) )
                         ? std::log(std::fabs(_before / _now)) /
                               std::log(_to / _from)
                         : 0.0L );
        }

        // under
        //   the integral from _from to _to of what is _before at the one and
        // _now at the other, and between them falls by one power of the place;
        // or where they are not of one sign, changes evenly over its octaves.
        static long double
        under(
            long double _from,
            long double _before,
            long double _to,
            long double _now
        )
        {
            const long double octaves = std::log(_to / _from);
            const long double power   = 1.0L - fall(_from, _before, _to, _now);

            if (_before * _now <= 0.0L)
            {
                return ((_from * _before) + (_to * _now)) * octaves / 2.0L;
            }

            return ( (std::fabs(power * octaves) < 1.0e-6L)
                         ? _from * _before * octaves
                         : _from * _before *
                               std::expm1(power * octaves) / power );
        }

        // together
        //   _count of _seen's stretches from the _first on, as one.
        static stretch
        together(
            const std::vector<stretch>& _seen,
            std::size_t                 _first,
            std::size_t                 _count
        )
        {
            stretch made = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, _count };

            for (std::size_t i = _first; i < _first + _count; ++i)
            {
                made.place   = _seen[i].place;
                made.length += _seen[i].length;
                made.mean   += _seen[i].mean / static_cast<long double>(_count);
                made.value  += _seen[i].value;
                made.weight += _seen[i].weight;
            }

            return made;
        }

        // in_step
        //   how many of _read's stretches come before a block that is at the
        // same place of its period as _seen's last, of _block of them: where
        // the marks are most alike.
        static std::size_t
        in_step(
            const std::vector<stretch>& _seen,
            const std::vector<stretch>& _read,
            std::size_t                 _block
        )
        {
            const std::size_t first = _seen.size() - _block;
            long double       mean  = 0.0L;
            long double       most  = 0.0L;
            std::size_t       best  = 0;

            for (std::size_t i = 0; i < _block; ++i)
            {
                mean += _seen[first + i].mark /
                        static_cast<long double>(_block);
            }

            for (std::size_t from = 0; from < _block; ++from)
            {
                long double alike = 0.0L;

                for (std::size_t i = 0; i < _block; ++i)
                {
                    alike += (_seen[first + i].mark - mean) *
                             _read[from + i].mark;
                }

                if ( (from == 0) || (alike > most) )
                {
                    most = alike;
                    best = from;
                }
            }

            return best;
        }

        // read_block
        //   _count stretches from _place on, each about _longer times _length
        // long, cut as _s says, into _read; false where it does not swing
        // there, or, _told false, swings faster than that: a cut nearer is
        // found by smaller steps.
        bool
        read_block(
            const swing&          _s,
            const Work&           _place,
            const Work&           _length,
            const Work&           _longer,
            std::size_t           _count,
            std::vector<stretch>& _read,
            bool&                 _told
        )
        {
            const Work length = _length * _longer;
            swing      s      = _s;
            Work       cut    = Work(0.0);
            pool       made;

            s.place   = _place;
            s.step    = length;
            s.quarter = _s.quarter * _longer;
            s.there   = turned(s, _place);

            if (!next_cut(s, cut))
            {
                return false;
            }

            swing closer = s;
            swing as_far = s;
            Work  nearer = Work(0.0);
            Work  next   = Work(0.0);

            closer.step = work::scaled(length, -3);

            if ( (!next_cut(as_far, next)) ||
                 (!next_cut(closer, nearer)) )
            {
                return false;
            }

            _told = (work::size(next - nearer) <=
                         work::size(length) / 64.0L);

            for (std::size_t i = 0; ( (i < _count) && (_told) ); ++i)
            {
                Work term = Work(0.0);

                if (!next_term(s, cut, false, term, made, _read))
                {
                    return false;
                }
            }

            return _told;
        }

        // next_term
        //   the integral from _cut to the next one, which _cut then is: its
        // value in _term, by _refined pieces or one, added to _terms' sums, and
        // its stretch after those in _seen; false where there is no such cut,
        // or no such integral.
        bool
        next_term(
            swing&                _s,
            Work&                 _cut,
            bool                  _refined,
            Work&                 _term,
            pool&                 _terms,
            std::vector<stretch>& _seen
        )
        {
            Work next = Work(0.0);
            pool made;

            if (!next_cut(_s, next))
            {
                return false;
            }

            between_cuts(_s, _cut, next, _refined, made);

            if (made.broken > 0)
            {
                return false;
            }

            const long double from = work::size(_cut);
            const long double to   = work::size(next);
            const long double part = ( (_s.endless) ? to - from
                                                    : (1.0L / from) -
                                                          (1.0L / to) );
            const long double sum  = work::template to<long double>(
                made.value);
            const stretch     now  = {
                to, to - from, made.size / part, sum, made.size,
                ( (_s.signs)
                      ? sum
                      : work::template to<long double>(swung(_s, next)) ),
                1 };

            _seen.push_back(now);
            _s.step       = next - _cut;
            _cut          = next;
            _term         = made.value;
            _terms.value  = _terms.value + made.value;
            _terms.error += made.error;
            _terms.size  += made.size;

            return true;
        }

        // between_cuts
        //   the integral from _from to _to outward, by pieces of its own until
        // it is settled, _refined, or by one, into _made.
        void
        between_cuts(
            const swing& _s,
            const Work&  _from,
            const Work&  _to,
            bool         _refined,
            pool&        _made
        )
        {
            piece      whole(_s.leg,
                             ( (_s.endless) ? _from : Work(1.0) / _to ),
                             ( (_s.endless) ? _to   : Work(1.0) / _from ),
                             false);
            const bool inside = m_inside;

            m_inside = true;
            measure(whole);
            _made.put(whole);

            if (_refined)
            {
                refine(_made, false);
            }

            _made.add_up();
            m_inside = inside;

            return;
        }

        const expr_integrand<Work> m_f;
        expr_quadrature            m_rule;
        std::size_t                m_first;
        std::size_t                m_most;
        bool                       m_any;
        long double                m_tolerance;
        expr_series_scale          m_relative_to;
        long double                m_goal;
        long double                m_noise;
        Work                       m_half_pi;
        Work                       m_root_2;
        std::vector<leg>           m_legs;
        std::vector<piece>         m_laid;
        pool                       m_whole;
        Work                       m_none;
        bool                       m_refused;
        bool                       m_nowhere;
        bool                       m_inside;
    };

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_QUADRATURE_METHOD_HPP
