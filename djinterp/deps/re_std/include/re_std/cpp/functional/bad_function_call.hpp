/*******************************************************************************
* re_std [functional]                                      bad_function_call.hpp
*
* bad_function_call exception header:
* exception type thrown by `function::operator()` when the wrapper is
*   empty.
*   Adapts its inheritance hierarchy to whichever standard headers are
* available: when `<exception>` is reachable it derives from
* `std::exception` so it participates in `catch (std::exception&)`
* handlers; otherwise it is a standalone class. Mirrors the
* tiered-base-class pattern used by `bad_any_cast` and
* `bad_optional_access`.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_function_call, part of re_std's
* <functional>.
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
* path:      /include/re_std/cpp/functional/bad_function_call.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_BAD_FUNCTION_CALL_HPP
#define RE_STD_FUNCTIONAL_BAD_FUNCTION_CALL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#endif


namespace re_std
{

#if RE_STD_HAS_EXCEPTIONS

// bad_function_call
//   class: thrown by an empty `function`'s call operator. Inherits
// `std::exception` when available.
class bad_function_call : public std::exception
{
public:
    /**
     * @brief Makes the exception calling an empty function wrapper throws.
     */
    bad_function_call()
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        noexcept
#endif
    {}

    /**
     * @brief Destroys the exception.
     */
    virtual ~bad_function_call()
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        noexcept
#else
        throw()
#endif
    {}

    /**
     * @brief Describes the error.
     *
     * @return a static string: "bad_function_call".
     */
    virtual const char*
    what() const
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        noexcept
#else
        throw()
#endif
    {
        return "bad_function_call";
    }
};

#else // no <exception>

// bad_function_call
//   class: standalone fallback when `<exception>` is unavailable.
// Cannot be caught by a `std::exception&` handler.
class bad_function_call
{
public:
    /**
     * @brief Makes the exception calling an empty function wrapper throws,
     *        where exceptions are off and it has no std::exception base.
     */
    bad_function_call()
    {}

    /**
     * @brief Destroys the exception.
     */
    ~bad_function_call()
    {}

    /**
     * @brief Describes the error.
     *
     * @return a static string: "bad_function_call".
     */
    const char* what() const
    {
        return "bad_function_call";
    }
};

#endif // RE_STD_HAS_EXCEPTIONS

}  // re_std


#endif  // RE_STD_FUNCTIONAL_BAD_FUNCTION_CALL_HPP
