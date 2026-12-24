/*******************************************************************************
* djinterp [re_std]                                          chrono_literals.hpp
*
* the chrono user-defined literals:
*   `1s`, `250ms`, `2h` and the rest, in re_std::literals::chrono_literals.
*
*   THE TWO OVERLOADS PER SUFFIX ARE NOT REDUNDANT:
*   Each suffix has an integer form and a long-double form. `1s` is
* seconds - an integral duration - while `1.5s` is
* duration<double, ratio<1> >, a different type. Without the second
* overload `1.5s` would not compile at all; with it, fractional literals
* work and carry their fractional part into an appropriate
* representation.
*   `1.5d` UNDER GCC:
*   GCC reads a floating literal ending in d as a double of its own (a GNU
* extension), so under GCC no `1.5d` reaches a literal operator, and GCC
* warns of any that names d, with no option to quiet it. The long-double d
* is declared for every other compiler; under GCC `1.5d` stays the double GCC
* makes of it. `2d` is days everywhere.
*
*   THE INTEGER FORMS RETURN THE PREDEFINED TYPEDEFS EXACTLY:
*   `1s` is seconds, not duration<int>. This matters: it means a literal
* interoperates with the rest of the library without a conversion, and it
* means `auto timeout = 30s;` gives a variable with the same type a
* function signature would use.
*
*   WHY THE NESTED NAMESPACE IS WORTH RESPECTING:
*   The suffixes are short, common tokens - s, h, min, d, y - and the
* standard confines them to a nested inline namespace so a program opts
* in deliberately:
*
*       using namespace re_std::literals::chrono_literals;
*       using namespace re_std::literals;          // also works
*       using namespace re_std::chrono;            // also works
*
*   All three reach the suffixes, matching std's arrangement, because
* chrono_literals is inline within literals and literals is reopened
* inside chrono. Do not add a using-directive for any of these at
* namespace scope in a header: `s` is a name other libraries also want.
*
*   `d` AND `y` ARE THE DURATION FORMS, NOT THE CALENDAR ONES:
*   In C++20 these two suffixes are overloaded - in a calendar context
* `15d` is a chrono::day and `2020y` is a chrono::year. re_std has no
* calendar yet, so here they are unambiguously days and years, the
* duration typedefs. When the calendar lands these literals must be
* revisited; that is recorded in the roadmap rather than worked around.
*
*   C++11 FLOOR: user-defined literals are a C++11 feature. std added the
* chrono suffixes in C++14 and d / y in C++20, so this is a three-year
* back-port for the first six and a nine-year one for the last two.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <chrono> at once: it
* includes each header of its folder, chrono/.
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
* path:      /inc/re_std/cpp/chrono/chrono_literals.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CHRONO_LITERALS_HPP
#define RE_STD_CHRONO_LITERALS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"               // duration, rep
#include "./duration_typedefs.hpp"      // hours, minutes, seconds, milliseconds
#include "../ratio/ratio.hpp"           // ratio
#include "../ratio/ratio_typedefs.hpp"  // milli, micro, nano


// RE_STD_CHRONO_OPERATOR_MIN
//   macro: the literal operator's name. In one token with its quotes, min is not
// taken by the function-like macro <windows.h> defines unless NOMINMAX is; but
// C++11 asks for a space there, so at that level a program needs NOMINMAX.
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    #define RE_STD_CHRONO_OPERATOR_MIN  operator""min
#else
    #define RE_STD_CHRONO_OPERATOR_MIN  operator"" min
#endif

namespace re_std
{

// inline, as [time.syn] declares it, and as string_view_literals.hpp
// declares the same namespace: a namespace first opened non-inline cannot be
// reopened inline, so the two headers could not meet in one translation unit
inline namespace literals
{
inline namespace chrono_literals
{

// h, min, s, ms, us, ns, d and y lack the leading underscore reserved for
// user code; they are the standard-mandated spellings. Suppress the
// reserved-suffix diagnostic around these definitions only, as
// string_view_literals.hpp does for sv.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wuser-defined-literals"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wliteral-suffix"
#endif

    /**
     * @brief Makes a duration of hours from an integer literal: hours(_v).
     *
     * @note    2h is hours(2); 1.5h is a floating-point duration of ninety
     *          minutes.
     *
     * @param[in] _v  the literal's value.
     * @return chrono::hours(_v).
     */
    RE_STD_CONSTEXPR
    chrono::hours
    operator"" h(
        unsigned long long _v
    )
    {
        return chrono::hours(static_cast<chrono::hours::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of hours from a floating literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, ratio<3600>> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, ratio<3600> >
    operator"" h(
        long double _v
    )
    {
        return chrono::duration<long double, ratio<3600> >(_v);
    }

    /**
     * @brief Makes a duration of minutes from an integer literal: minutes(_v).
     *
     * @note    Spelled min, not m, which would collide with a program's own
     *          metres suffix.
     *
     * @param[in] _v  the literal's value.
     * @return chrono::minutes(_v).
     */
    RE_STD_CONSTEXPR
    chrono::minutes
    RE_STD_CHRONO_OPERATOR_MIN(
        unsigned long long _v
    )
    {
        return chrono::minutes(static_cast<chrono::minutes::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of minutes from a floating
     *        literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, ratio<60>> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, ratio<60> >
    RE_STD_CHRONO_OPERATOR_MIN(
        long double _v
    )
    {
        return chrono::duration<long double, ratio<60> >(_v);
    }

    /**
     * @brief Makes a duration of seconds from an integer literal: seconds(_v).
     *
     * @note    std's string literal uses s too; the two live in different
     *          nested namespaces, and the operand's type tells them apart.
     *
     * @param[in] _v  the literal's value.
     * @return chrono::seconds(_v).
     */
    RE_STD_CONSTEXPR
    chrono::seconds
    operator"" s(
        unsigned long long _v
    )
    {
        return chrono::seconds(static_cast<chrono::seconds::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of seconds from a floating
     *        literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, ratio<1>> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double>
    operator"" s(
        long double _v
    )
    {
        return chrono::duration<long double>(_v);
    }

    /**
     * @brief Makes a duration of milliseconds from an integer literal:
     *        milliseconds(_v).
     *
     * @param[in] _v  the literal's value.
     * @return chrono::milliseconds(_v).
     */
    RE_STD_CONSTEXPR
    chrono::milliseconds
    operator"" ms(
        unsigned long long _v
    )
    {
        return chrono::milliseconds(static_cast<chrono::milliseconds::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of milliseconds from a floating
     *        literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, milli> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, milli>
    operator"" ms(
        long double _v
    )
    {
        return chrono::duration<long double, milli>(_v);
    }

    /**
     * @brief Makes a duration of microseconds from an integer literal:
     *        microseconds(_v).
     *
     * @param[in] _v  the literal's value.
     * @return chrono::microseconds(_v).
     */
    RE_STD_CONSTEXPR
    chrono::microseconds
    operator"" us(
        unsigned long long _v
    )
    {
        return chrono::microseconds(static_cast<chrono::microseconds::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of microseconds from a floating
     *        literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, micro> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, micro>
    operator"" us(
        long double _v
    )
    {
        return chrono::duration<long double, micro>(_v);
    }

    /**
     * @brief Makes a duration of nanoseconds from an integer literal:
     *        nanoseconds(_v).
     *
     * @param[in] _v  the literal's value.
     * @return chrono::nanoseconds(_v).
     */
    RE_STD_CONSTEXPR
    chrono::nanoseconds
    operator"" ns(
        unsigned long long _v
    )
    {
        return chrono::nanoseconds(static_cast<chrono::nanoseconds::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of nanoseconds from a floating
     *        literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, nano> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, nano>
    operator"" ns(
        long double _v
    )
    {
        return chrono::duration<long double, nano>(_v);
    }

    /**
     * @brief Makes a duration of days from an integer literal: days(_v).
     *
     * @note    The duration, not C++20's calendar day, which re_std does not
     *          have yet; the header says what changes when it does.
     *
     * @param[in] _v  the literal's value.
     * @return chrono::days(_v).
     */
    RE_STD_CONSTEXPR
    chrono::days
    operator"" d(
        unsigned long long _v
    )
    {
        return chrono::days(static_cast<chrono::days::rep>(_v));
    }

#if !defined(RE_STD_COMPILER_GCC)
    /**
     * @brief Makes a floating-point duration of days from a floating literal.
     *
     * @note    Not declared under GCC, which reads 1.5d as its own double
     *          literal (the header comment says more).
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, ratio<86400>> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, ratio<86400> >
    operator"" d(
        long double _v
    )
    {
        return chrono::duration<long double, ratio<86400> >(_v);
    }
#endif  // !RE_STD_COMPILER_GCC

    /**
     * @brief Makes a duration of years from an integer literal: years(_v).
     *
     * @note    The average Gregorian year as a duration, not a calendar year;
     *          the header's caveat for d holds.
     *
     * @param[in] _v  the literal's value.
     * @return chrono::years(_v).
     */
    RE_STD_CONSTEXPR
    chrono::years
    operator"" y(
        unsigned long long _v
    )
    {
        return chrono::years(static_cast<chrono::years::rep>(_v));
    }

    /**
     * @brief Makes a floating-point duration of years from a floating literal.
     *
     * @param[in] _v  the literal's value.
     * @return a duration<long double, ratio<31556952>> of _v.
     */
    RE_STD_CONSTEXPR
    chrono::duration<long double, ratio<31556952> >
    operator"" y(
        long double _v
    )
    {
        return chrono::duration<long double, ratio<31556952> >(_v);
    }

#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

}  // namespace chrono_literals
}  // namespace literals

namespace chrono
{
    // reopened so that `using namespace re_std::chrono;` also brings the
    // suffixes in, exactly as [time.syn] arranges for std::chrono.
    using namespace literals::chrono_literals;
}

}  // re_std

#undef RE_STD_CHRONO_OPERATOR_MIN

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LITERALS_HPP
