/*******************************************************************************
* djinterp [re_std]                                        rethrow_if_nested.hpp
*
* rethrow_if_nested:
*   Rethrows the exception that a nested_exception captured, where the
* argument has one as an accessible, unambiguous base; otherwise it does
* nothing. The argument's dynamic type is asked, by dynamic_cast; without
* RTTI its static type alone.
* No C++98 path: it depends on the nested_exception facility.
*   Until 2026-12-26 this was std's function under re_std's name, as the
* traits it asks were not in re_std yet.
*
* HOW TO USE
* ----------
*   Include this header for re_std::rethrow_if_nested, part of re_std's
* <exception>.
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
* path:      /inc/re_std/cpp/exception/rethrow_if_nested.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.06.04
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXCEPTION_RETHROW_IF_NESTED_HPP
#define RE_STD_EXCEPTION_RETHROW_IF_NESTED_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./nested_exception.hpp"  // nested_exception

#if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER) &&                                      \
      (RE_STD_HAS_EXCEPTIONS) )

// re_std
#include "../memory/addressof.hpp"               // addressof
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_base_of.hpp"         // is_base_of
#include "../type_traits/is_convertible.hpp"     // is_convertible
#include "../type_traits/is_polymorphic.hpp"     // is_polymorphic


namespace re_std
{

namespace internal
{

    // may_have_nested
    //   trait: whether an Exception, or with RTTI a class derived from it, can
    // have a nested_exception that a pointer to it converts to.
    template<typename Exception>
    struct may_have_nested
        : integral_constant<bool,
              #if RE_STD_HAS_RTTI
                  ( (is_polymorphic<Exception>::value) &&
                    ( (!is_base_of<nested_exception, Exception>::value) ||
                      (is_convertible<const Exception*,
                                      const nested_exception*>::value) ) )
              #else
                  (is_convertible<const Exception*,
                                  const nested_exception*>::value)
              #endif
              >
    {};

    /**
     * @brief Rethrows what _exception's nested_exception captured, if it has
     *        one.
     *
     * @param[in] _exception  the exception asked.
     */
    template<typename Exception>
    void
    rethrow_nested_of(
        const Exception& _exception,
        integral_constant<bool, true>
    )
    {
        #if RE_STD_HAS_RTTI
            const nested_exception* nested =
                dynamic_cast<const nested_exception*>(
                    re_std::addressof(_exception));
        #else
            const nested_exception* nested = re_std::addressof(_exception);
        #endif

        if (nested)
        {
            nested->rethrow_nested();
        }

        return;
    }

    /**
     * @brief Does nothing: _exception cannot have a nested_exception.
     */
    template<typename Exception>
    void
    rethrow_nested_of(
        const Exception&,
        integral_constant<bool, false>
    )
    {
        return;
    }

}  // internal

/**
 * @brief Rethrows the exception that throw_with_nested put beside _exception;
 *        does nothing where there is none.
 *
 * @param[in] _exception  the exception asked, as a handler caught it.
 */
template<typename Exception>
void
rethrow_if_nested(
    const Exception& _exception
)
{
    internal::rethrow_nested_of(
        _exception,
        integral_constant<
            bool,
            internal::may_have_nested<Exception>::value>());

    return;
}

}  // re_std

#endif  // C++11+ and exceptions


#endif  // RE_STD_EXCEPTION_RETHROW_IF_NESTED_HPP
