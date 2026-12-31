/*******************************************************************************
* re_std [chrono]                                                   duration.hpp
*
* the duration class template:
*   A count of ticks together with the compile-time length of one tick:
*
*       duration<long long, milli>   ticks are 1/1000 second
*       duration<double, ratio<60> > ticks are 60 seconds, counted in double
*
*   The period is a re_std::ratio and lives entirely in the type system,
* so no duration carries a scale factor at run time. A duration is exactly
* as large as its representation - the abstraction is free.
*
*   THE IMPLICIT CONVERSION RULE IS THE HEART OF THE TYPE:
*   A duration converts implicitly to another only when the conversion is
* EXACT. seconds to milliseconds multiplies by 1000 and is implicit;
* milliseconds to seconds divides and would truncate, so it is refused
* and duration_cast must be written by hand. The test is
* ratio_divide<Period2, period>::den == 1 - the conversion factor being
* a whole number is precisely the condition for losing nothing.
*
*   Floating-point representations opt out of the rule via
* treat_as_floating_point, because every conversion they make is already
* approximate.
*
*   The value of this is that it is a COMPILE-TIME property. A truncation
* cannot happen implicitly in an argument list, in a return statement, or
* anywhere else the reader is not looking.
*
*   CONSTEXPR REACHES FURTHER THAN std's:
*   std made duration's mutating members constexpr in C++17 (P0505R0).
* re_std makes them constexpr from C++14, the first tier whose relaxed
* rules permit mutation in a constant expression - a three-year lead.
* The const observers are constexpr from C++11, matching std.
*
*   The mutators use RE_STD_CONSTEXPR_CPP14 rather than RE_STD_CONSTEXPR for a
* second reason beyond the tier: on C++11, constexpr on a member function
* implies const, which would make every one of these a const member
* returning a reference to a modified object - ill-formed at best and a
* silent duplicate-signature collision at worst.
*
*   C++11 FLOOR: no back-port win here, since std::chrono is itself
* C++11. What re_std adds at this tier is the constexpr reach above and
* one implementation with one behaviour across compilers.
*
* HOW TO USE
* ----------
*   Include this header for re_std::duration, re_std::rep and re_std::period,
* part of re_std's <chrono>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/chrono/duration.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CHRONO_DURATION_HPP
#define RE_STD_CHRONO_DURATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration_fwd.hpp"                 // is_duration
#include "./duration_cast_impl.hpp"           // duration_cast_helper
#include "./duration_values.hpp"              // duration_values
#include "./treat_as_floating_point.hpp"      // treat_as_floating_point
#include "../ratio/ratio.hpp"                 // ratio
#include "../ratio/ratio_divide.hpp"          // ratio_divide
#include "../type_traits/common_type.hpp"     // common_type
#include "../type_traits/enable_if.hpp"       // enable_if
#include "../type_traits/is_convertible.hpp"  // is_convertible
#include "../cstdint/cstdint.hpp"             // intmax_t


namespace re_std
{

namespace chrono
{

    // duration
    //   class: a tick count of type Rep, where one tick is Period
    // seconds. Period is a re_std::ratio and is compile-time only.
    template<typename Rep,
             typename Period>
    class duration
    {
    public:
        // rep
        //   typedef: the arithmetic type holding the tick count.
        typedef Rep rep;

        // period
        //   typedef: seconds per tick, reduced. ratio normalises at
        // definition, so duration<int, ratio<2,4> >::period is ratio<1,2>
        // and the two spellings name the same specialisation.
        typedef typename Period::type period;

    private:
        rep m_rep;

        // A duration whose rep is itself a duration would nest without
        // limit, and a negative or zero period would invert or collapse
        // the arithmetic. Both are rejected at definition rather than
        // producing a confusing failure deep inside a conversion.
        static_assert(!internal::is_duration<Rep>::value,
            "re_std::chrono::duration: representation may not be a duration");

        static_assert(period::num > 0,
            "re_std::chrono::duration: period must be positive");

    public:

    // -----------------------------------------------------------------------
    // construction
    // -----------------------------------------------------------------------

        /**
         * @brief Makes a duration with its tick count uninitialized, exactly as
         *        std does: duration<int> d; holds garbage, and duration<int>
         *        d{}; holds zero.
         *
         * @note    Defaulted, not zeroed, so duration stays trivially
         *          default-constructible and can live in an uninitialized
         *          buffer.
         */
        duration() = default;

        /**
         * @brief Copies a duration; defaulted.
         *
         * @note    Declared so the converting constructor, a template, is never
         *          the copy constructor.
         */
        duration(
            const duration&
        ) = default;

        /**
         * @brief Makes a duration of _r ticks.
         *
         * @note    Explicit: a bare number is not a duration, and an implicit
         *          conversion would let a raw 5 pass as a timeout with no
         *          units.
         * @note    Only for a Rep2 that converts to Rep, and never a
         *          floating-point count into an integral duration:
         *          duration<int>(2.5) would become 2, so it is refused.
         *
         * @param[in] _r  the tick count.
         */
        template<typename Rep2,
                 typename = typename enable_if<
                     is_convertible<const Rep2&, rep>::value  &&
                     ( treat_as_floating_point<rep>::value ||
                       !treat_as_floating_point<Rep2>::value ) >::type>
        RE_STD_CONSTEXPR explicit
        duration(
            const Rep2& _r
        )
            : m_rep(static_cast<rep>(_r))
        {}

        /**
         * @brief Converts a duration of another period or representation.
         *
         * @note    Only where the conversion is exact, or Rep is floating
         *          point: that rule is the type's reason to exist, as the
         *          header says. Use duration_cast to truncate.
         *
         * @param[in] _d  the duration.
         */
        template<typename Rep2,
                 typename Period2,
                 typename = typename enable_if<
                     treat_as_floating_point<rep>::value      ||
                     ( ratio_divide<Period2, period>::den == 1 &&
                       !treat_as_floating_point<Rep2>::value ) >::type>
        RE_STD_CONSTEXPR
        duration(
            const duration<Rep2, Period2>& _d
        )
            : m_rep(internal::duration_cast_helper<
                        duration,
                        typename ratio_divide<Period2, period>::type,
                        typename common_type<rep, Rep2, intmax_t>::type,
                        ratio_divide<Period2, period>::num == 1,
                        ratio_divide<Period2, period>::den == 1
                    >::cast(_d).count())
        {}

        /**
         * @brief Copy-assigns a duration; defaulted.
         *
         * @return *this.
         */
        duration& operator=(
            const duration&
        ) = default;

        /**
         * @brief Destroys the duration; defaulted.
         */
        ~duration() = default;

    // -----------------------------------------------------------------------
    // observer
    // -----------------------------------------------------------------------

        /**
         * @brief Returns the raw tick count, unscaled.
         *
         * @note    The period is not in the number, so the count means nothing
         *          without the type.
         *
         * @return the count.
         */
        RE_STD_CONSTEXPR
        rep count() const
        {
            return m_rep;
        }

    // -----------------------------------------------------------------------
    // arithmetic
    // -----------------------------------------------------------------------

        /**
         * @brief Returns the duration unchanged (unary +).
         *
         * @return *this, by value.
         */
        RE_STD_CONSTEXPR
        duration operator+() const
        {
            return *this;
        }

        /**
         * @brief Returns the duration negated (unary -).
         *
         * @return a duration of -count().
         */
        RE_STD_CONSTEXPR
        duration operator-() const
        {
            return duration(-m_rep);
        }

        /**
         * @brief Adds one tick.
         *
         * @note    One tick is one period, not one second: ++ on a
         *          duration<int, milli> moves a millisecond.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator++()
        {
            ++m_rep;

            return *this;
        }

        /**
         * @brief Adds one tick (postfix).
         *
         * @return the duration before.
         */
        RE_STD_CONSTEXPR_CPP14
        duration operator++(
            int
        )
        {
            return duration(m_rep++);
        }

        /**
         * @brief Subtracts one tick.
         *
         * @note    One tick is one period, not one second: ++ on a
         *          duration<int, milli> moves a millisecond.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator--()
        {
            --m_rep;

            return *this;
        }

        /**
         * @brief Subtracts one tick (postfix).
         *
         * @return the duration before.
         */
        RE_STD_CONSTEXPR_CPP14
        duration operator--(
            int
        )
        {
            return duration(m_rep--);
        }

        /**
         * @brief Adds _d, a duration of the same type.
         *
         * @note    Same type only: mixed periods go through the free operators,
         *          which find a common type there is no way to assign back
         *          here.
         *
         * @param[in] _d  the duration.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator+=(
            const duration& _d
        )
        {
            m_rep += _d.count();

            return *this;
        }

        /**
         * @brief Subtracts _d, a duration of the same type.
         *
         * @note    Same type only: mixed periods go through the free operators,
         *          which find a common type there is no way to assign back
         *          here.
         *
         * @param[in] _d  the duration.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator-=(
            const duration& _d
        )
        {
            m_rep -= _d.count();

            return *this;
        }

        /**
         * @brief Multiplies the tick count by _r.
         *
         * @param[in] _r  the scalar.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator*=(
            const rep& _r
        )
        {
            m_rep *= _r;

            return *this;
        }

        /**
         * @brief Divides the tick count by _r.
         *
         * @param[in] _r  the scalar.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator/=(
            const rep& _r
        )
        {
            m_rep /= _r;

            return *this;
        }

        /**
         * @brief Takes the tick count's remainder by _r.
         *
         * @param[in] _r  the scalar.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator%=(
            const rep& _r
        )
        {
            m_rep %= _r;

            return *this;
        }

        /**
         * @brief Takes the tick count's remainder by _d's, a duration of the
         *        same type.
         *
         * @param[in] _d  the duration.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        duration& operator%=(
            const duration& _d
        )
        {
            m_rep %= _d.count();

            return *this;
        }

    // -----------------------------------------------------------------------
    // special values
    // -----------------------------------------------------------------------

        /**
         * @brief Returns a duration of no length.
         *
         * @return duration(duration_values<rep>::zero()).
         */
        static RE_STD_CONSTEXPR
        duration zero() RE_STD_NOEXCEPT
        {
            return duration(duration_values<rep>::zero());
        }

        /**
         * @brief Returns the most negative duration, not the shortest positive
         *        one; duration_values.hpp says why.
         *
         * @return duration(duration_values<rep>::min()).
         */
        static RE_STD_CONSTEXPR
        duration (min)() RE_STD_NOEXCEPT
        {
            return duration((duration_values<rep>::min)());
        }

        /**
         * @brief Returns the longest duration.
         *
         * @return duration(duration_values<rep>::max()).
         */
        static RE_STD_CONSTEXPR
        duration (max)() RE_STD_NOEXCEPT
        {
            return duration((duration_values<rep>::max)());
        }
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_DURATION_HPP
