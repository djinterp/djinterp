/*******************************************************************************
* djinterp [re_std]                                    is_constant_evaluated.hpp
*
* is_constant_evaluated function header:
*   is_constant_evaluated() is true while the compiler evaluates the call as
* part of a constant expression, and false when the program runs. One function
* can then give a constant expression an algorithm the language can follow, and
* give run time the machine's instruction.
*
*   BACK-PORT: std has it from C++20. The compiler's builtin answers at every
* level from C++11, so re_std has it from there.
*
*   BELOW THE BUILTIN THE ANSWER IS false: at C++98, which has no constant
* evaluation of functions, and on a compiler older than GCC 9, Clang 9 or Visual
* Studio 2019 16.5. A caller then takes its run-time branch, which is right at
* run time and no constant expression, so nothing goes wrong silently.
*
*   NEVER THE CONDITION OF if constexpr, nor of a static assertion: those are
* constant expressions themselves, so the answer there is always true. Use a
* plain if or a conditional expression.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_constant_evaluated, part of re_std's
* <type_traits>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_IS_CONSTANT_EVALUATED, which this header finds and a build may
* define first.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/type_traits/is_constant_evaluated.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BUILTIN DETECTION
    -----------------
2.  IS_CONSTANT_EVALUATED
    ---------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_CONSTANT_EVALUATED_HPP
#define RE_STD_TYPE_TRAITS_IS_CONSTANT_EVALUATED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 1.  BUILTIN DETECTION
//==============================================================================

// RE_STD_HAS_IS_CONSTANT_EVALUATED
//   constant: 1 if the compiler has __builtin_is_constant_evaluated.
#ifndef RE_STD_HAS_IS_CONSTANT_EVALUATED
    #if !RE_STD_LANG_IS_CPP11_OR_HIGHER
        #define RE_STD_HAS_IS_CONSTANT_EVALUATED 0
    #elif defined(RE_STD_COMPILER_GCC)
        #define RE_STD_HAS_IS_CONSTANT_EVALUATED                               \
            RE_STD_COMPILER_VERSION_AT_LEAST(9, 1, 0)
    #elif defined(RE_STD_COMPILER_MSVC)
        #define RE_STD_HAS_IS_CONSTANT_EVALUATED                               \
            RE_STD_COMPILER_VERSION_AT_LEAST(19, 25, 0)
    #elif defined(__has_builtin)
        #if __has_builtin(__builtin_is_constant_evaluated)
            #define RE_STD_HAS_IS_CONSTANT_EVALUATED 1
        #else
            #define RE_STD_HAS_IS_CONSTANT_EVALUATED 0
        #endif
    #else
        #define RE_STD_HAS_IS_CONSTANT_EVALUATED 0
    #endif
#endif  // RE_STD_HAS_IS_CONSTANT_EVALUATED

namespace re_std
{


//==============================================================================
// 2.  IS_CONSTANT_EVALUATED
//==============================================================================

#if RE_STD_HAS_IS_CONSTANT_EVALUATED

/**
 * @brief Tells whether the call is being evaluated as part of a constant
 *        expression.
 *
 * @return true in a constant evaluation, false at run time.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_constant_evaluated() RE_STD_NOEXCEPT
{
    return __builtin_is_constant_evaluated();
}

#else

/**
 * @brief Tells whether the call is being evaluated as part of a constant
 *        expression, where the compiler cannot say.
 *
 * @return false, always: the answer that sends a caller to its run-time branch.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_constant_evaluated() RE_STD_NOEXCEPT
{
    return false;
}

#endif  // RE_STD_HAS_IS_CONSTANT_EVALUATED

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_CONSTANT_EVALUATED_HPP
