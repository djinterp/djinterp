/*******************************************************************************
* djinterp [re_std]                                          result_converts.hpp
*
* What a call gives, returned:
*   INVOKE<R> has a call's result become the R of the function that makes the
* call: is_invocable_r, is_nothrow_invocable_r and invoke_r ask here whether
* that goes, and whether it can throw. The result is what the call gives, not a
* reference to it, so that from C++17 on a type that nobody can move is
* returned too. From C++23 on a reference that would be bound to a temporary,
* and so dangle, does not go, as the standard has it since then (P2255R2);
* below, and with a compiler that cannot say so, it does.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <type_traits> instead, or
* is_invocable_r.hpp or is_nothrow_invocable_r.hpp.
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
* path:      /inc/re_std/cpp/type_traits/result_converts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_RESULT_CONVERTS_HPP
#define RE_STD_TYPE_TRAITS_RESULT_CONVERTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./enable_if.hpp"                          // enable_if
#include "./integral_constant.hpp"                  // integral_constant
#include "./is_convertible.hpp"                     // is_never_returned
#include "./is_nothrow_convertible.hpp"             // implicit_takes
#include "./is_void.hpp"                            // is_void
#include "./reference_converts_from_temporary.hpp"  // for C++23


namespace re_std
{

namespace internal
{

    /**
     * @brief Gives a Result, as a call does.
     *
     * @note    Declared, never defined: it appears only in unevaluated
     *          operands.
     *
     * @return a Result, by type only.
     */
    template<typename Result>
    Result
    gives_result() RE_STD_NOEXCEPT;

    // result_dangles
    //   trait: whether a To, a reference, would be bound to a temporary made of
    // a Result; asked from C++23 on, false below.
    #if ( RE_STD_LANG_IS_CPP23_OR_HIGHER &&                                    \
          RE_STD_HAS_REFERENCE_CONVERTS_FROM_TEMPORARY )
        template<typename Result,
                 typename To>
        struct result_dangles
            : integral_constant<bool,
                  __reference_converts_from_temporary(To, Result)>
        {};
    #else
        template<typename Result,
                 typename To>
        struct result_dangles
            : integral_constant<bool, false>
        {};
    #endif

    // result_converts
    //   trait: whether a Result becomes the To that a function returns, and,
    // as `nothrow`, whether without throwing: no, here.
    template<typename Result,
             typename To,
             typename = void>
    struct result_converts
        : integral_constant<bool, false>
    {
        static constexpr bool nothrow = false;
    };

    // result_converts<Result, To, void>
    //   trait: the same where the conversion is well-formed.
    template<typename Result,
             typename To>
    struct result_converts<
        Result, To,
        typename enable_if<
            ( (!is_void<Result>::value)  &&
              (!is_void<To>::value)      &&
              (!is_never_returned<To>::value) ),
            decltype(internal::implicit_takes<To>(
                gives_result<Result>()))>::type>
        : integral_constant<bool, !result_dangles<Result, To>::value>
    {
        static constexpr bool nothrow =
            ( (!result_dangles<Result, To>::value) &&
              (noexcept(internal::implicit_takes<To>(
                  gives_result<Result>()))) );
    };

    // result_converts<Result, To, void>
    //   trait: anything a call gives is dropped where a function returns void.
    template<typename Result,
             typename To>
    struct result_converts<
        Result, To,
        typename enable_if<is_void<To>::value>::type>
        : integral_constant<bool, true>
    {
        static constexpr bool nothrow = true;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_RESULT_CONVERTS_HPP
