/*******************************************************************************
* re_std [stdexception]                                        runtime_error.hpp
*
* runtime_error:
*   base of the "errors detectable only as the program runs" branch of
* the <stdexcept> hierarchy (derives from exception). Runtime-provided,
* so re_std re-exports std::runtime_error when <stdexcept> is available
* (type identity preserved) and degrades to a standalone class deriving
* from re_std::exception otherwise, reusing the non-allocating message
* holder defined alongside logic_error.
*
* HOW TO USE
* ----------
*   Include this header for re_std::runtime_error, part of re_std's <stdexcept>.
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
* path:      /include/re_std/cpp/stdexception/runtime_error.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_STDEXCEPTION_RUNTIME_ERROR_HPP
#define RE_STD_STDEXCEPTION_RUNTIME_ERROR_HPP 1

// re_std
#include "../../config.hpp"            // RE_STD_* configuration
#include "../exception/exception.hpp"  // exception
#include "logic_error.hpp"  // internal::fixed_message, for the fallback

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <stdexcept>  // runtime_error


namespace re_std
{
    // runtime_error
    //   class: using-declaration from std::runtime_error.
    using std::runtime_error;

}  // re_std
#else // freestanding fallback

namespace re_std
{
    // runtime_error
    //   class: standalone fallback deriving from re_std::exception.
    // Exposes the const char* constructor only (no <string> dependency).
    class runtime_error : public exception
    {
    public:
        /**
         * @brief Makes a runtime_error, the base of errors found only as the
         *        program runs, with message _what.
         *
         * @note    The freestanding form, used where exceptions are off and
         *          <stdexcept> is not included. The message is copied, cut to
         *          255 characters.
         *
         * @param[in] _what  the message, or null for an empty one.
         */
        explicit
        runtime_error(
            const char* _what
        ) RE_STD_NOEXCEPT
            : m_msg(_what)
        {}

        /**
         * @brief Destroys the runtime_error.
         */
        virtual
        ~runtime_error() RE_STD_NOEXCEPT
        {}

        /**
         * @brief Returns the message.
         *
         * @return the message given at construction, as copied.
         */
        virtual
        const char* what() const RE_STD_NOEXCEPT
        {
            return m_msg.c_str();
        }

    private:
        internal::fixed_message m_msg;
    };

}  // re_std
#endif // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_STDEXCEPTION_RUNTIME_ERROR_HPP
