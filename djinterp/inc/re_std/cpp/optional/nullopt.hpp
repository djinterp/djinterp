/*******************************************************************************
* djinterp [re_std]                                                  nullopt.hpp
*
* nullopt_t / nullopt:
*   The disengaged-optional tag. `nullopt` is the value used to denote
* "no value present" when constructing or assigning to an optional<T>:
*     re_std::optional<int> opt = re_std::nullopt;
*     opt = re_std::nullopt;
*     if (opt == re_std::nullopt) { ... }
*
*   nullopt_t is intentionally non-default-constructible from {} alone -
* its constructor takes a private tag struct so that brace-initialization
* of an optional<T> from an empty brace-init-list does not accidentally
* construct a nullopt_t. This matches the standard's design.
*
*   STANDARD STATUS:
*   Introduced in C++17 alongside std::optional. re_std provides it on
* C++11+, since re_std's optional port targets C++11+ (lower tiers omit
* the entire optional module).
*
*   PORTABILITY:
*   Available on C++11 and later. The `inline constexpr` form for the
* `nullopt` instance uses the C++17 inline-variable feature when
* available; on C++11/14, `constexpr` at namespace scope provides
* internal linkage automatically, giving each translation unit its own
* copy of nullopt - functionally indistinguishable since nullopt_t is
* stateless.
*
* HOW TO USE
* ----------
*   Include this header for re_std::nullopt, re_std::nullopt_t and
* re_std::nullopt_t::construct_tag, part of re_std's <optional>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/optional/nullopt.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_NULLOPT_HPP
#define RE_STD_OPTIONAL_NULLOPT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif


namespace re_std
{

    // nullopt_t
    //   struct: tag type denoting the disengaged state of an optional.
    //           Has an explicit constructor taking an internal tag
    //           struct, so that the only ways to obtain a nullopt_t
    //           value are (a) the global `nullopt`, or (b) explicit
    //           construction `nullopt_t{nullopt_t::construct_tag{}}`.
    //           This prevents `optional<T> o = {}` from accidentally
    //           selecting an overload taking nullopt_t.
    struct nullopt_t
    {
        // construct_tag
        //   struct: empty internal tag, used to gate nullopt_t's
        //           explicit constructor.
        struct construct_tag
        {
            /**
             * @brief Makes the private tag only nullopt's own definition can
             *        use.
             */
            explicit RE_STD_CONSTEXPR
            construct_tag() RE_STD_NOEXCEPT
            {}
        };

        /**
         * @brief Makes nullopt_t; the tag keeps it from being made from {}, as
         *        std requires.
         */
        explicit RE_STD_CONSTEXPR
        nullopt_t(
            construct_tag
        ) RE_STD_NOEXCEPT
        {}

        /**
         * @brief Says that one nullopt is another.
         *
         * @return true.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator==(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return true;
        }

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        /**
         * @brief Orders two nullopts.
         *
         * @return equal.
         */
        friend constexpr
        std::strong_ordering
        operator<=>(
            nullopt_t,
            nullopt_t
        ) noexcept
        {
            return std::strong_ordering::equal;
        }
    #else
        /**
         * @brief Says that no nullopt differs from another.
         *
         * @return false.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator!=(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Compares a nullopt with another by <.
         *
         * @return false.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator<(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Compares a nullopt with another by >.
         *
         * @return false.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator>(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Compares a nullopt with another by <=.
         *
         * @return true.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator<=(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return true;
        }

        /**
         * @brief Compares a nullopt with another by >=.
         *
         * @return true.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator>=(
            nullopt_t,
            nullopt_t
        ) RE_STD_NOEXCEPT
        {
            return true;
        }
    #endif
    };

    // nullopt
    //   constant: the disengaged-optional value. Inline on C++17+ for
    //             single-instance semantics; pre-C++17, namespace-scope
    //             constexpr gives internal linkage and per-TU instances,
    //             which is harmless because nullopt_t carries no state.
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        inline
    #endif
    RE_STD_CONSTEXPR nullopt_t nullopt{nullopt_t::construct_tag{}};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_NULLOPT_HPP
