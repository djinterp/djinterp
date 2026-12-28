/*******************************************************************************
* djinterp [re_std]                                        throw_with_nested.hpp
*
* throw_with_nested:
*   Throws an object that, when the argument type allows, derives from both
* the argument's decayed type and nested_exception, which captures the
* exception in flight; otherwise throws the argument as it is. [[noreturn]].
* It allows it when it is a class that is not final and does not derive from
* nested_exception already.
*   nested_exception itself is std's own, as exception_ptr is, so that what
* one of the two libraries throws the other one's rethrow_if_nested finds.
* No C++98 path: it is built on nested_exception and current_exception.
*   Until 2026-12-26 this was std's function under re_std's name, as the
* traits it asks were not in re_std yet.
*
* HOW TO USE
* ----------
*   Include this header for re_std::throw_with_nested, part of re_std's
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
* path:      /inc/re_std/cpp/exception/throw_with_nested.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.06.04
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXCEPTION_THROW_WITH_NESTED_HPP
#define RE_STD_EXCEPTION_THROW_WITH_NESTED_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./nested_exception.hpp"  // nested_exception

#if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER) &&                                      \
      (RE_STD_HAS_EXCEPTIONS) )

// re_std
#include "../type_traits/decay.hpp"                  // decay
#include "../type_traits/integral_constant.hpp"      // integral_constant
#include "../type_traits/is_base_of.hpp"             // is_base_of
#include "../type_traits/is_class.hpp"               // is_class
#include "../type_traits/is_copy_constructible.hpp"  // is_copy_constructible
#include "../type_traits/is_final.hpp"               // is_final
#include "../utility/forward.hpp"                    // forward


namespace re_std
{

namespace internal
{

    // exception_with_nested
    //   class: an Exception, and beside it the exception in flight where it is
    // made.
    template<typename Exception>
    class exception_with_nested
        : public Exception,
          public nested_exception
    {
    public:
        /**
         * @brief Makes the Exception from _exception, and captures the
         *        exception in flight.
         *
         * @param[in] _exception  what the Exception is made from.
         */
        template<typename Type>
        explicit exception_with_nested(
            Type&& _exception
        )
            : Exception(re_std::forward<Type>(_exception)),
              nested_exception()
        {}
    };

    /**
     * @brief Throws _exception with the exception in flight beside it.
     *
     * @param[in] _exception  what is thrown.
     */
    template<typename Type>
    [[noreturn]]
    void
    throw_nested_if(
        Type&& _exception,
        integral_constant<bool, true>
    )
    {
        throw exception_with_nested<typename decay<Type>::type>(
            re_std::forward<Type>(_exception));
    }

    /**
     * @brief Throws _exception as it is: no class can be derived from it, or it
     *        has a nested_exception already.
     *
     * @param[in] _exception  what is thrown.
     */
    template<typename Type>
    [[noreturn]]
    void
    throw_nested_if(
        Type&& _exception,
        integral_constant<bool, false>
    )
    {
        throw re_std::forward<Type>(_exception);
    }

}  // internal

/**
 * @brief Throws _exception, and with it, where its type allows, the exception
 *        being handled, for rethrow_if_nested to find.
 *
 * @param[in] _exception  what is thrown.
 */
template<typename Type>
[[noreturn]]
void
throw_with_nested(
    Type&& _exception
)
{
    // exception_type
    //   type: what a handler catches.
    typedef typename decay<Type>::type exception_type;

    static_assert(is_copy_constructible<exception_type>::value,
        "re_std::throw_with_nested: what is thrown must be copyable");

    internal::throw_nested_if(
        re_std::forward<Type>(_exception),
        integral_constant<
            bool,
            ( (is_class<exception_type>::value)   &&
              (!is_final<exception_type>::value)  &&
              (!is_base_of<nested_exception, exception_type>::value) )>());
}

}  // re_std

#endif  // C++11+ and exceptions


#endif  // RE_STD_EXCEPTION_THROW_WITH_NESTED_HPP
