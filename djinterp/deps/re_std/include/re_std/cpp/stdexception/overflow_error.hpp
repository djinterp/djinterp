/*******************************************************************************
* re_std [stdexception]                                       overflow_error.hpp
*
* overflow_error:
*   <stdexcept> class derived from runtime_error; reported on arithmetic overflow. Runtime-provided,
* so re_std re-exports std::overflow_error when <stdexcept> is available (type
* identity preserved) and degrades to a standalone class deriving from
* re_std::runtime_error otherwise, forwarding the const char* constructor and
* inheriting what() from the base.
*
* HOW TO USE
* ----------
*   Include this header for re_std::overflow_error, part of re_std's
* <stdexcept>.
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
* path:      /include/re_std/cpp/stdexception/overflow_error.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_STDEXCEPTION_OVERFLOW_ERROR_HPP
#define RE_STD_STDEXCEPTION_OVERFLOW_ERROR_HPP 1

// re_std
#include "../../config.hpp"   // RE_STD_* configuration
#include "runtime_error.hpp"  // runtime_error

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <stdexcept>  // overflow_error, runtime_error


namespace re_std
{
    // overflow_error
    //   class: using-declaration from std::overflow_error.
    using std::overflow_error;

}  // re_std
#else // freestanding fallback

namespace re_std
{
    // overflow_error
    //   class: standalone fallback deriving from re_std::runtime_error;
    // forwards the const char* constructor, inherits what().
    class overflow_error : public runtime_error
    {
    public:
        /**
         * @brief Makes a overflow_error reporting an arithmetic overflow, with
         *        message _what.
         *
         * @note    The freestanding form, used where exceptions are off and
         *          <stdexcept> is not included. The message is copied, cut to
         *          255 characters.
         *
         * @param[in] _what  the message, or null for an empty one.
         */
        explicit
        overflow_error(
            const char* _what
        ) RE_STD_NOEXCEPT
            : runtime_error(_what)
        {}

        /**
         * @brief Destroys the overflow_error.
         */
        virtual
        ~overflow_error() RE_STD_NOEXCEPT
        {}
    };

}  // re_std
#endif // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_STDEXCEPTION_OVERFLOW_ERROR_HPP
