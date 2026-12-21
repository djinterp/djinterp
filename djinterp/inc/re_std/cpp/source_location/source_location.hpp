/*******************************************************************************
* djinterp [re_std]                                          source_location.hpp
*
* class source_location:
*   A value type capturing a point in the source — file, function, line,
* column — mirroring std::source_location (C++20). re_std back-ports it to
* C++11 using the compiler builtins __builtin_FILE / __builtin_FUNCTION /
* __builtin_LINE / __builtin_COLUMN, which long predate C++20, so the
* RE_STD-AHEAD window is wide (re_std surfaces source_location ~9 years early).
*
*   current() is the factory: it relies on the builtins being supplied as
* default arguments, which the compiler evaluates at the *call site* — so
* `source_location::current()` reports the caller's location. std makes
* current() consteval in C++20; re_std makes it constexpr instead (a single
* return, valid C++11 constexpr), which is strictly more permissive
* (usable at compile time AND runtime) — a deliberate, documented
* divergence in service of the back-port.
*
*   __builtin_COLUMN is newer (GCC 9+, Clang 9+); where it is unavailable
* re_std reports column 0 (detected via RE_STD_HAS_BUILTIN_COLUMN). All
* other fields are exact on every supported compiler. re_std::source_location
* is re_std's OWN type (NOT a std re-export): no language construct emits a
* source_location, so identity with std::source_location buys nothing, and
* owning the type keeps behaviour identical across every tier.
*
* HOW TO USE
* ----------
*   Include this header for re_std::source_location, part of re_std's
* <source_location>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/source_location/source_location.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SOURCE_LOCATION_HPP
#define RE_STD_SOURCE_LOCATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../cstdint/cstdint.hpp"  // uint_least32_t


// __builtin_COLUMN detection. The real core exposes this via its intrinsic
// table; this mirrors the same decision.
#if defined(__has_builtin)
#  if __has_builtin(__builtin_COLUMN)
#    define RE_STD_HAS_BUILTIN_COLUMN 1
#  else
#    define RE_STD_HAS_BUILTIN_COLUMN 0
#  endif
#elif defined(__GNUC__) && (__GNUC__ >= 9)
#  define RE_STD_HAS_BUILTIN_COLUMN 1
#else
#  define RE_STD_HAS_BUILTIN_COLUMN 0
#endif

#if RE_STD_HAS_BUILTIN_COLUMN
#  define RE_STD_SL_COLUMN_DEFAULT __builtin_COLUMN()
#else
#  define RE_STD_SL_COLUMN_DEFAULT 0u
#endif

namespace re_std
{

    // source_location
    //   class: an aggregate-ish value type describing a source position.
    class source_location
    {
    public:

        /**
         * @brief Constructs an empty location: line 0, column 0 and empty
         *        strings, as std's default-constructed source_location is.
         */
        constexpr
        source_location() noexcept
            : m_file(""),
              m_function(""),
              m_line(0),
              m_column(0)
        {}

        /**
         * @brief Returns a source_location for the call site.
         *
         * @note    The builtins are default arguments, so they bind to the
         *          caller's position (the canonical std technique). constexpr
         *          rather than consteval, for portability to C++11. Pass no
         *          argument.
         *
         * @param[in] _file      the caller's file name, from the builtin.
         * @param[in] _function  the caller's function name, from the builtin.
         * @param[in] _line      the caller's line, from the builtin.
         * @param[in] _column    the caller's column where the compiler gives
         *                       one, else 0.
         * @return the location of the call.
         */
        static constexpr
        source_location current(
            const char*    _file = __builtin_FILE(),
            const char*    _function = __builtin_FUNCTION(),
            uint_least32_t _line = __builtin_LINE(),
            uint_least32_t _column = RE_STD_SL_COLUMN_DEFAULT
        ) noexcept
        {
            return source_location(_file,
                                   _function,
                                   _line,
                                   _column);
        }

        /**
         * @brief Returns the line number of the location.
         *
         * @return the line, from 1; 0 for an empty location.
         */
        constexpr
        uint_least32_t line() const noexcept
        {
            return m_line;
        }

        /**
         * @brief Returns the column number of the location.
         *
         * @return the column, from 1; 0 when unknown or for an empty location.
         */
        constexpr
        uint_least32_t column() const noexcept
        {
            return m_column;
        }

        /**
         * @brief Returns the name of the file of the location.
         *
         * @return a null-terminated string with static storage duration.
         */
        constexpr
        const char* file_name() const noexcept
        {
            return m_file;
        }

        /**
         * @brief Returns the name of the function of the location.
         *
         * @return a null-terminated string with static storage duration; empty
         *         outside a function.
         */
        constexpr
        const char* function_name() const noexcept
        {
            return m_function;
        }

    private:

        /**
         * @brief Constructs a location from its four fields; used by current().
         *
         * @note    Single-expression bodies keep everything valid as C++11
         *          constexpr.
         *
         * @param[in] _file      the file name.
         * @param[in] _function  the function name.
         * @param[in] _line      the line.
         * @param[in] _column    the column.
         */
        constexpr
        source_location(
            const char*    _file,
            const char*    _function,
            uint_least32_t _line,
            uint_least32_t _column
        ) noexcept
            : m_file(_file),
              m_function(_function),
              m_line(_line),
              m_column(_column)
        {}

        const char*    m_file;
        const char*    m_function;
        uint_least32_t m_line;
        uint_least32_t m_column;
    };

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SOURCE_LOCATION_HPP
