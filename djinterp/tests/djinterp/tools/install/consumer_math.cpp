/*******************************************************************************
* djinterp [tools]                                             consumer_math.cpp
*
*   A C++ program against an installed djinterp whose build made math's
* library (DJINTERP_MATH_LIBRARY): the expression language, which its headers
* declare and the library defines.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/tools/install/consumer_math.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
#include <iostream>  // std::cerr
#include <string>    // std::string
// djinterp
#include <djinterp/modules/math/cpp/expr/expr.hpp>  // math::parse, math::expr


int
main()
{
    namespace m = djinterp::math;

    int failed = 0;

    // the headers' declarations alone, as the library asks
    if (!D_CFG_MATH_EXPR_COMPILED)
    {
        ++failed;
        std::cerr << "consumer_math: the language is in the headers\n";
    }

    // a value, exactly, and in double
    if (m::parse("1/3 + 1/6").simplify().str() != "(1/2)")
    {
        ++failed;
        std::cerr << "consumer_math: the sum\n";
    }

    const m::expr_result<double> square =
        m::parse("x ^ 2").eval<double>(m::at("x", 1.5));

    if ( (!square.is_ok()) ||
         (square.value() != 2.25) )
    {
        ++failed;
        std::cerr << "consumer_math: the square\n";
    }

    // a derivative, and what it is the derivative of
    if (m::parse("sin(x)").diff("x").str() != "cos(x)")
    {
        ++failed;
        std::cerr << "consumer_math: the derivative\n";
    }

    if (m::parse("cos(x)").antiderivative("x").str() != "sin(x)")
    {
        ++failed;
        std::cerr << "consumer_math: the antiderivative\n";
    }

    return (failed == 0) ? 0 : 1;
}
