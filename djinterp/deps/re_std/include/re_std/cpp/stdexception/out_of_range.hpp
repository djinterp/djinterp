/*******************************************************************************
* re_std [stdexception]                                         out_of_range.hpp
*
* out_of_range:
*   <stdexcept> class derived from logic_error; reported for an argument outside the valid range (e.g. at() bounds checks). Runtime-provided,
* so re_std re-exports std::out_of_range when <stdexcept> is available (type
* identity preserved) and degrades to a standalone class deriving from
* re_std::logic_error otherwise, forwarding the const char* constructor and
* inheriting what() from the base.
*
* HOW TO USE
* ----------
*   Include this header for re_std::out_of_range, part of re_std's <stdexcept>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/stdexception/out_of_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_STDEXCEPTION_OUT_OF_RANGE_HPP
#define RE_STD_STDEXCEPTION_OUT_OF_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "logic_error.hpp"   // logic_error

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <stdexcept>  // out_of_range, logic_error


namespace re_std
{
    // out_of_range
    //   class: using-declaration from std::out_of_range.
    using std::out_of_range;

}  // re_std
#else // freestanding fallback

namespace re_std
{
    // out_of_range
    //   class: standalone fallback deriving from re_std::logic_error;
    // forwards the const char* constructor, inherits what().
    class out_of_range : public logic_error
    {
    public:
        /**
         * @brief Makes a out_of_range reporting an index or position past the
         *        end, with message _what.
         *
         * @note    The freestanding form, used where exceptions are off and
         *          <stdexcept> is not included. The message is copied, cut to
         *          255 characters.
         *
         * @param[in] _what  the message, or null for an empty one.
         */
        explicit
        out_of_range(
            const char* _what
        ) RE_STD_NOEXCEPT
            : logic_error(_what)
        {}

        /**
         * @brief Destroys the out_of_range.
         */
        virtual
        ~out_of_range() RE_STD_NOEXCEPT
        {}
    };

}  // re_std
#endif // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_STDEXCEPTION_OUT_OF_RANGE_HPP
