/*******************************************************************************
* djinterp [math]                                               msvc_streams.cpp
*
* A stream's long double in the model of MSVC.
*   scripts/ci/check_math_tests.sh's msvc tier links every face test with this:
* libstdc++'s operator<< of a long double takes the x87's 80 bits, and a test
* built with long double as wide as double (-mlong-double-64) passes a double.
* The function goes by the name the C++ ABI gives that operator, so that the
* linker takes it in the library's place. For MinGW-w64's g++ on x86-64 alone.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/msvc/msvc_streams.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
#include <ostream>  // std::ostream


// _ZNSolsEe
//   function: std::ostream::operator<<(long double), the value written as a
// double.
extern "C" std::ostream*
_ZNSolsEe(
    std::ostream* _out,
    long double   _x
)
{
    return &(*_out << static_cast<double>(_x));
}
