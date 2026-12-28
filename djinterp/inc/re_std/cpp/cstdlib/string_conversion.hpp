/*******************************************************************************
* djinterp [re_std]                                        string_conversion.hpp
*
* the string-to-number conversions (re-exports):
*   atof / atoi / atol / atoll and the strto* family, surfaced in re_std::
* so a codebase can keep one prefix.
*
*   THESE ARE RUNTIME FUNCTIONS, NOT LIBRARY CODE:
*   strtod's result depends on the C locale's decimal point, on the
* platform's floating-point parsing and on errno - state that lives in
* the C runtime. A reimplementation would be a second parser with
* different rounding on the last digit, which is exactly the class of
* silent divergence re_std exists to avoid. So they are re-exported:
* re_std::strtod IS std::strtod.
*
*   PREFER THE strto* FAMILY TO THE ato* FAMILY:
*   atoi and friends have no way to report failure - atoi("hello") is 0,
* indistinguishable from atoi("0"), and out-of-range input is undefined
* behaviour rather than a diagnosable error. strtol sets errno to ERANGE
* and hands back an end pointer. The ato* family is surfaced for
* completeness and for porting existing code, not as a recommendation.
* re_std::from_chars, in <charconv>, is better still, from C++98 on: it asks no
* locale, reads no further than the characters it is given, and says where it
* stopped.
*
*   C++11 FLOOR: atoll, strtof, strtold, strtoll and strtoull are C++11
* additions; the rest are C++98. The module floors at C++11 regardless,
* so all eleven are surfaced unconditionally.
*
* HOW TO USE
* ----------
*   Include this header for re_std::string_conversion, part of re_std's
* <cstdlib>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/cstdlib/string_conversion.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CSTDLIB_STRING_CONVERSION_HPP
#define RE_STD_CSTDLIB_STRING_CONVERSION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdlib>  // strtod, strtol, strtoul


namespace re_std
{

    // atof / atoi / atol / atoll
    //   function: parse a numeric prefix, with no error reporting. See the
    // header comment before reaching for these.
    using ::std::atof;
    using ::std::atoi;
    using ::std::atol;
    using ::std::atoll;

    // strtod / strtof / strtold
    //   function: parse a floating-point value, reporting the end position
    // and setting errno to ERANGE on overflow or underflow.
    using ::std::strtod;
    using ::std::strtof;
    using ::std::strtold;

    // strtol / strtoll / strtoul / strtoull
    //   function: parse an integer in the given base (0 auto-detects the
    // 0x / 0 prefixes), reporting the end position and range errors.
    using ::std::strtol;
    using ::std::strtoll;
    using ::std::strtoul;
    using ::std::strtoull;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CSTDLIB_STRING_CONVERSION_HPP
