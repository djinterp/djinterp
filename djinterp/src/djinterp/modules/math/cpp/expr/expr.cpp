/*******************************************************************************
* djinterp [math]                                                       expr.cpp
*
* The run-time expression language compiled once, for the programs built with
* D_CFG_MATH_EXPR_COMPILED 1 (cfg_expr.h), whose units read its headers'
* declarations alone.
*   WHAT IT HOLDS (S769, S770). The headers' own definitions, which they give
* this file as the language's source: every function a program may call, and
* below, by name, each template's instances, in float, double and long double
* and, for what folds and compiles a term, in the math::complex of each. Both
* forms are of one text, so they answer alike.
*   ONE FILE. The language's function table names every function in every type,
* so that whatever reaches it needs nearly all of the rest: a unit that
* evaluates one text in double compiles nine tenths of what this one does, and
* two files here would each compile most of it.
*   BUILDING IT (S771). With the program's compiler and knobs,
* D_CFG_MATH_EXPR_COMPILED 1 among them, set with -D or in cfg_custom.h, at any
* level from C++11, the program's or another; by itself, no header of the
* language read before it, by a precompiled one or a unity build; and linked
* with the program, beside the parser's C units, which the language needs in
* either form (src/djinterp/modules/parse/c/expr/, diagnostic.c and storage.c).
* It takes minutes at -O2, once, and over 1 GB. For Windows, a build without
* optimization has more sections than an object file has by default:
* -Wa,-mbig-obj with MinGW, /bigobj with MSVC. With the knob 0, or below C++11,
* it is empty, so that a build which compiles every file here may.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/math/cpp/expr/expr.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// D_INTERNAL_MATH_EXPR_SOURCE
//   macro: this file is the language's own source, in which its headers define
// what they declare to a program's units (cfg_expr.h); it precedes every
// include.
#define D_INTERNAL_MATH_EXPR_SOURCE 1
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr.hpp"  // corresponding header

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <string>  // std::string
#include <vector>  // std::vector


NS_DJINTERP
NS_MATH

// D_INTERNAL_MATH_EXPR_IN_TYPE
//   macro: the instances of what a program calls in _type, any type a fold
// computes in: the fold, the compiler, and a program's runs at math::values
// and at bindings.
#define D_INTERNAL_MATH_EXPR_IN_TYPE(_type)                                    \
    template expr_result<_type>                                                \
    internal::expr_evaluate_as<_type>(                                         \
        const expr_term&,                                                      \
        const expr_bindings&,                                                  \
        const expr_context&                                                    \
    );                                                                         \
    template expr_result<expr_program<_type> >                                 \
    internal::expr_compile_as<_type>(                                          \
        const expr_term&,                                                      \
        const std::vector<std::string>&,                                       \
        expr_compiling                                                         \
    );                                                                         \
    template expr_program<_type>::answer_type                                  \
    expr_program<_type>::run(                                                  \
        const value*,                                                          \
        const expr_context&                                                    \
    ) const;                                                                   \
    template expr_result<expr_program<_type>::answer_type>                     \
    expr_program<_type>::run(                                                  \
        const expr_bindings&,                                                  \
        const expr_context&                                                    \
    ) const

// D_INTERNAL_MATH_EXPR_IN_FLOATING
//   macro: the instances of the rest in _type, float, double or long double:
// a program's run at the type's own numbers, the numeric calculus, the sums,
// series and limits, a Taylor polynomial's numbers, and the values of its
// complex numbers and quaternions.
#define D_INTERNAL_MATH_EXPR_IN_FLOATING(_type)                                \
    template expr_program<_type>::answer_type                                  \
    expr_program<_type>::answered(                                             \
        const expr_program<_type>::carrier*,                                   \
        const expr_context&                                                    \
    ) const;                                                                   \
    template expr_result<_type>                                                \
    internal::expr_integrate_as<_type>(                                        \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        _type,                                                                 \
        _type,                                                                 \
        const expr_bindings&,                                                  \
        const expr_quadrature_options&,                                        \
        expr_quadrature_report*                                                \
    );                                                                         \
    template expr_result<_type>                                                \
    internal::expr_derivative_as<_type>(                                       \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        _type,                                                                 \
        const expr_bindings&,                                                  \
        const expr_difference_options&                                         \
    );                                                                         \
    template expr_result<_type>                                                \
    internal::expr_sum_as<_type>(                                              \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        dj_math_imax,                                                          \
        dj_math_imax,                                                          \
        const expr_bindings&,                                                  \
        const expr_sum_options&                                                \
    );                                                                         \
    template expr_result<_type>                                                \
    internal::expr_product_as<_type>(                                          \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        dj_math_imax,                                                          \
        dj_math_imax,                                                          \
        const expr_bindings&,                                                  \
        const expr_sum_options&                                                \
    );                                                                         \
    template expr_result<_type>                                                \
    internal::expr_series_as<_type>(                                           \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        dj_math_imax,                                                          \
        const expr_bindings&,                                                  \
        const expr_series_options&,                                            \
        expr_series_report*                                                    \
    );                                                                         \
    template expr_result<_type>                                                \
    internal::expr_limit_as<_type>(                                            \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        _type,                                                                 \
        const expr_bindings&,                                                  \
        const expr_limit_options&,                                             \
        expr_limit_report*                                                     \
    );                                                                         \
    template expr_result<std::vector<_type> >                                  \
    internal::expr_taylor_coefficients_as<_type>(                              \
        const expr_term&,                                                      \
        const std::string&,                                                    \
        _type,                                                                 \
        unsigned,                                                              \
        const expr_bindings&,                                                  \
        const expr_taylor_options&                                             \
    );                                                                         \
    template value                                                             \
    internal::expr_complex_dense<_type>(                                       \
        const math::complex<_type>&,                                           \
        unsigned                                                               \
    );                                                                         \
    template value                                                             \
    expr_complex_of<_type>(                                                    \
        const math::complex<_type>&                                            \
    );                                                                         \
    template bool                                                              \
    expr_complex_to<_type>(                                                    \
        const value&,                                                          \
        math::complex<_type>&                                                  \
    );                                                                         \
    template value                                                             \
    expr_quaternion_of<_type>(                                                 \
        const math::quaternion<_type>&                                         \
    );                                                                         \
    template bool                                                              \
    expr_quaternion_to<_type>(                                                 \
        const value&,                                                          \
        math::quaternion<_type>&                                               \
    )

D_INTERNAL_MATH_EXPR_IN_TYPE(float);
D_INTERNAL_MATH_EXPR_IN_TYPE(double);
D_INTERNAL_MATH_EXPR_IN_TYPE(long double);
D_INTERNAL_MATH_EXPR_IN_TYPE(math::complex<float>);
D_INTERNAL_MATH_EXPR_IN_TYPE(math::complex<double>);
D_INTERNAL_MATH_EXPR_IN_TYPE(math::complex<long double>);

D_INTERNAL_MATH_EXPR_IN_FLOATING(float);
D_INTERNAL_MATH_EXPR_IN_FLOATING(double);
D_INTERNAL_MATH_EXPR_IN_FLOATING(long double);

NS_END  // math
NS_END  // djinterp

#elif ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_CFG_MATH_EXPR_COMPILED) )
    // the knob asks for the definitions, and a header read before this file's
    // first line, a precompiled one perhaps, has left them out
    #error "expr.cpp: a header of the language was read before it"


#endif  // C++11, where the language is defined
