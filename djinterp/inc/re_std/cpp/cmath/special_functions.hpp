/*******************************************************************************
* djinterp [re_std]                                        special_functions.hpp
*
* the mathematical special functions:
*   The twenty-one functions C++17 took from ISO 29124, each with an f and an l
* spelling for float and long double:
*
*     assoc_laguerre, laguerre        Laguerre polynomials
*     assoc_legendre, legendre        Legendre functions
*     sph_legendre                    spherical harmonics' magnitudes
*     hermite                         Hermite polynomials
*     beta                            the beta function
*     comp_ellint_1, _2, _3           complete elliptic integrals
*     ellint_1, _2, _3                incomplete elliptic integrals
*     cyl_bessel_i, _j, _k            Bessel functions
*     cyl_neumann                     Neumann functions
*     sph_bessel, sph_neumann         the spherical ones of both
*     expint                          the exponential integral
*     riemann_zeta                    the Riemann zeta function
*
*   THE LIBRARY'S OWN, RE-EXPORTED: std's where it has them, and below C++17, on
* GCC's library, the same functions under the name it gave them first, std::tr1.
* That takes them down to C++98.
*
*   ABSENT WHERE THE LIBRARY HAS NONE: with LLVM's libc++ at every level, and
* with Microsoft's below C++17. RE_STD_HAS_MATH_SPECIAL_FUNCTIONS says so, and
* the names are then not declared. re_std has no version of its own yet.
*
*   NOT INCLUDED BY cmath_internal.hpp OR ANY OTHER HEADER of the module but the
* umbrella, since on GCC's library it is the largest part of <cmath>.
*
* HOW TO USE
* ----------
*   Include this header for the special functions of re_std's <cmath>, and test
* RE_STD_HAS_MATH_SPECIAL_FUNCTIONS where the library may lack them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_MATH_SPECIAL_FUNCTIONS, which this header finds and a build may
* define to 0 first.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/cmath/special_functions.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHERE THE LIBRARY HAS THEM
    --------------------------
2.  THE SPECIAL FUNCTIONS
    ---------------------
*/

#ifndef RE_STD_CMATH_SPECIAL_FUNCTIONS_HPP
#define RE_STD_CMATH_SPECIAL_FUNCTIONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cmath>  // the special functions, from C++17


//==============================================================================
// 1.  WHERE THE LIBRARY HAS THEM
//==============================================================================

// RE_STD_INTERNAL_MATH_SPECIAL_IN_STD
//   macro (internal): 1 if std:: has the functions: from C++17, where the
// library's feature macro says so. Below it GCC's library keeps them in
// std::tr1, and in std:: as well only where a build asked for them before
// <cmath> came (__STDCPP_WANT_MATH_SPEC_FUNCS__); <tr1/cmath> defines
// __STDCPP_MATH_SPEC_FUNCS__ whether it did or not, so that macro does not
// say where they are, and std::tr1 is taken.
#if defined(__cpp_lib_math_special_functions)
    #define RE_STD_INTERNAL_MATH_SPECIAL_IN_STD 1
#else
    #define RE_STD_INTERNAL_MATH_SPECIAL_IN_STD 0
#endif

// RE_STD_HAS_MATH_SPECIAL_FUNCTIONS
//   constant: 1 if the library has the special functions, in std:: or, below
// C++17 on GCC's library, in std::tr1::.
#ifndef RE_STD_HAS_MATH_SPECIAL_FUNCTIONS
    #if ( (RE_STD_INTERNAL_MATH_SPECIAL_IN_STD) ||                             \
          ( defined(__GLIBCXX__) &&                                            \
            (!RE_STD_LANG_IS_CPP17_OR_HIGHER) ) )
        #define RE_STD_HAS_MATH_SPECIAL_FUNCTIONS 1
    #else
        #define RE_STD_HAS_MATH_SPECIAL_FUNCTIONS 0
    #endif
#endif  // RE_STD_HAS_MATH_SPECIAL_FUNCTIONS

#if ( (RE_STD_HAS_MATH_SPECIAL_FUNCTIONS) &&                                   \
      (!RE_STD_INTERNAL_MATH_SPECIAL_IN_STD) )
    #include <tr1/cmath>  // the special functions, below C++17
#endif

namespace re_std
{


//==============================================================================
// 2.  THE SPECIAL FUNCTIONS
//==============================================================================

#if RE_STD_HAS_MATH_SPECIAL_FUNCTIONS

namespace internal
{

    // math_special
    //   namespace: the one the library keeps the functions in.
#if RE_STD_INTERNAL_MATH_SPECIAL_IN_STD
    namespace math_special = ::std;
#else
    namespace math_special = ::std::tr1;
#endif  // RE_STD_INTERNAL_MATH_SPECIAL_IN_STD

}  // internal

    // the twenty-one, each for any arithmetic type, float and long double
    using internal::math_special::assoc_laguerre;
    using internal::math_special::assoc_laguerref;
    using internal::math_special::assoc_laguerrel;

    using internal::math_special::assoc_legendre;
    using internal::math_special::assoc_legendref;
    using internal::math_special::assoc_legendrel;

    using internal::math_special::beta;
    using internal::math_special::betaf;
    using internal::math_special::betal;

    using internal::math_special::comp_ellint_1;
    using internal::math_special::comp_ellint_1f;
    using internal::math_special::comp_ellint_1l;

    using internal::math_special::comp_ellint_2;
    using internal::math_special::comp_ellint_2f;
    using internal::math_special::comp_ellint_2l;

    using internal::math_special::comp_ellint_3;
    using internal::math_special::comp_ellint_3f;
    using internal::math_special::comp_ellint_3l;

    using internal::math_special::cyl_bessel_i;
    using internal::math_special::cyl_bessel_if;
    using internal::math_special::cyl_bessel_il;

    using internal::math_special::cyl_bessel_j;
    using internal::math_special::cyl_bessel_jf;
    using internal::math_special::cyl_bessel_jl;

    using internal::math_special::cyl_bessel_k;
    using internal::math_special::cyl_bessel_kf;
    using internal::math_special::cyl_bessel_kl;

    using internal::math_special::cyl_neumann;
    using internal::math_special::cyl_neumannf;
    using internal::math_special::cyl_neumannl;

    using internal::math_special::ellint_1;
    using internal::math_special::ellint_1f;
    using internal::math_special::ellint_1l;

    using internal::math_special::ellint_2;
    using internal::math_special::ellint_2f;
    using internal::math_special::ellint_2l;

    using internal::math_special::ellint_3;
    using internal::math_special::ellint_3f;
    using internal::math_special::ellint_3l;

    using internal::math_special::expint;
    using internal::math_special::expintf;
    using internal::math_special::expintl;

    using internal::math_special::hermite;
    using internal::math_special::hermitef;
    using internal::math_special::hermitel;

    using internal::math_special::laguerre;
    using internal::math_special::laguerref;
    using internal::math_special::laguerrel;

    using internal::math_special::legendre;
    using internal::math_special::legendref;
    using internal::math_special::legendrel;

    using internal::math_special::riemann_zeta;
    using internal::math_special::riemann_zetaf;
    using internal::math_special::riemann_zetal;

    using internal::math_special::sph_bessel;
    using internal::math_special::sph_besself;
    using internal::math_special::sph_bessell;

    using internal::math_special::sph_legendre;
    using internal::math_special::sph_legendref;
    using internal::math_special::sph_legendrel;

    using internal::math_special::sph_neumann;
    using internal::math_special::sph_neumannf;
    using internal::math_special::sph_neumannl;

#endif  // RE_STD_HAS_MATH_SPECIAL_FUNCTIONS

}  // re_std


#endif  // RE_STD_CMATH_SPECIAL_FUNCTIONS_HPP
