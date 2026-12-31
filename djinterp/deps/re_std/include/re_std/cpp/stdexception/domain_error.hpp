/*******************************************************************************
* re_std [stdexception]                                         domain_error.hpp
*
* domain_error:
*   <stdexcept> class derived from logic_error; reported when an argument is outside the domain on which an operation is defined. Runtime-provided,
* so re_std re-exports std::domain_error when <stdexcept> is available (type
* identity preserved) and degrades to a standalone class deriving from
* re_std::logic_error otherwise, forwarding the const char* constructor and
* inheriting what() from the base.
*
* HOW TO USE
* ----------
*   Include this header for re_std::domain_error, part of re_std's <stdexcept>.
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
* path:      /include/re_std/cpp/stdexception/domain_error.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_STDEXCEPTION_DOMAIN_ERROR_HPP
#define RE_STD_STDEXCEPTION_DOMAIN_ERROR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "logic_error.hpp"   // logic_error

#if RE_STD_HAS_EXCEPTIONS

    // std
    #include <stdexcept>  // domain_error, logic_error


namespace re_std
{
    // domain_error
    //   class: using-declaration from std::domain_error.
    using std::domain_error;

}  // re_std
#else // freestanding fallback

namespace re_std
{
    // domain_error
    //   class: standalone fallback deriving from re_std::logic_error;
    // forwards the const char* constructor, inherits what().
    class domain_error : public logic_error
    {
    public:
        /**
         * @brief Makes a domain_error reporting an argument outside a
         *        function's domain, with message _what.
         *
         * @note    The freestanding form, used where exceptions are off and
         *          <stdexcept> is not included. The message is copied, cut to
         *          255 characters.
         *
         * @param[in] _what  the message, or null for an empty one.
         */
        explicit
        domain_error(
            const char* _what
        ) RE_STD_NOEXCEPT
            : logic_error(_what)
        {}

        /**
         * @brief Destroys the domain_error.
         */
        virtual
        ~domain_error() RE_STD_NOEXCEPT
        {}
    };

}  // re_std
#endif // RE_STD_HAS_EXCEPTIONS


#endif  // RE_STD_STDEXCEPTION_DOMAIN_ERROR_HPP
