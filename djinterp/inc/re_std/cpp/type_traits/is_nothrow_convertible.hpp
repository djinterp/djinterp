/*******************************************************************************
* djinterp [re_std]                                   is_nothrow_convertible.hpp
*
* is_nothrow_convertible trait:
*   true_type if From is implicitly convertible to To AND the conversion
* does not throw; false_type otherwise. Standardized in C++20, but provided
* here on C++11 and later (the implementation does not require any feature
* introduced after C++11).
*
*   IMPLEMENTATION TECHNIQUE:
*   The classic noexcept-of-conversion probe. We declare an internal helper
* function `void implicit_takes(To) noexcept;` and check
* `noexcept(implicit_takes(declval<From>()))`. Because the function itself
* is marked noexcept, the only operation in the call expression that could
* throw is the implicit conversion of the argument from From to To. Hence
* the noexcept-operator's result is the noexceptness of the conversion.
*
*   The trait short-circuits via the same two-step pattern used by
* is_nothrow_swappable_with: first check is_convertible<From, To>, and
* only when convertibility holds does it instantiate the noexcept probe.
* This avoids spurious hard errors when From cannot be converted to To
* at all (e.g. unrelated class types).
*
*   PORTABILITY:
*   Available on C++11 and later. C++98/03 omits the trait (no noexcept
* operator, no decltype, no rvalue-reference-based declval).
*
*   DEPENDENCIES:
*   is_convertible, integral_constant, false_type, re_std::declval.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_convertible, part of re_std's
* <type_traits>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/type_traits/is_nothrow_convertible.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_CONVERTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_CONVERTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./false_type.hpp"         // false_type
#include "./integral_constant.hpp"  // integral_constant
#include "./is_convertible.hpp"     // is_convertible
#include "./is_void.hpp"            // is_void
#include "../utility/declval.hpp"   // declval


namespace re_std
{

    namespace internal
    {

        /**
         * @brief Takes a To by value, noexcept: a call to it is as noexcept as
         *        the argument's implicit conversion to To.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands. is_nothrow_convertible asks
         *          noexcept(implicit_takes<To>(declval<From>())).
         */
        template<typename To>
        void
        implicit_takes(
            To
        ) RE_STD_NOEXCEPT;

        // is_nothrow_convertible_helper
        //   trait: primary; gated by the boolean parameter Convertible.
        //          When false, short-circuits to false_type without
        //          instantiating the noexcept probe.
        template<typename From,
                 typename To,
                 bool Convertible>
        struct is_nothrow_convertible_helper
            : false_type
        {};

        // is_nothrow_convertible_helper<From, To, true>
        //   trait: specialization; selected when the conversion is known
        //          well-formed. Wraps the noexcept probe in an
        //          integral_constant<bool, ...>.
        template<typename From,
                 typename To>
        struct is_nothrow_convertible_helper<From, To, true>
            : integral_constant<
                  bool,
                  noexcept( implicit_takes<To>(re_std::declval<From>() ) ) >
        {};

        // is_nothrow_convertible_both
        //   trait: true for void to void, with any const and volatile, where
        // nothing is converted.
        template<typename From,
                 typename To,
                 bool     IsFromVoid>
        struct is_nothrow_convertible_both
            : is_convertible<From, To>
        {};

        // is_nothrow_convertible_both<From, To, false>
        //   trait: the same for a From that is an object or a reference.
        template<typename From,
                 typename To>
        struct is_nothrow_convertible_both<From, To, false>
            : is_nothrow_convertible_helper<
                  From,
                  To,
                  is_convertible<From, To>::value >
        {};

    }  // internal

    // is_nothrow_convertible
    //   trait: true_type if From is implicitly convertible to To and the
    //          conversion is noexcept, false_type otherwise.
    template<typename From,
             typename To>
    struct is_nothrow_convertible
        : internal::is_nothrow_convertible_both<
              From,
              To,
              is_void<From>::value >
    {};

    // is_nothrow_convertible_v (C++14+)
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        template<typename From,
                 typename To>
        RE_STD_CONSTEXPR bool is_nothrow_convertible_v
            = is_nothrow_convertible<From, To>::value;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_CONVERTIBLE_HPP
