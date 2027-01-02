/*******************************************************************************
* djinterp [math]                                                   msvc_model.h
*
* What a test calls otherwise in the model of MSVC.
*   scripts/ci/check_math_tests.sh's msvc tier builds each math test by
* MinGW-w64 with long double as wide as double (-mlong-double-64), as MSVC has
* it, this header read before the test's first line. printf's family, sscanf,
* strtod and strtof are then msvc_model.c's, which are the Universal CRT's own:
* MinGW-w64's older library writes an infinity as 1.#INF, and rounds a number
* it writes or reads otherwise at times. The macros take the names wherever
* they stand, std:: before them too. For MinGW-w64 on x86-64 alone.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/modules/math/msvc/msvc_model.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_TESTS_MATH_MSVC_MODEL_H
#define DJINTERP_TESTS_MATH_MSVC_MODEL_H 1

// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // FILE, printf ... which the macros below take
#include <stdlib.h>  // strtod, strtof
#ifdef __cplusplus
    #include <cstdio>   // std::printf ...
    #include <cstdlib>  // std::strtod
#endif  // __cplusplus

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// d_tests_msvc_vsnprintf ... d_tests_msvc_printf
//   function: C99's vsnprintf, snprintf, sprintf, vfprintf, fprintf and printf
// as the Universal CRT writes them.
int d_tests_msvc_vsnprintf(char* _out, size_t _size, const char* _format,
                           va_list _values);
int d_tests_msvc_snprintf(char* _out, size_t _size, const char* _format, ...);
int d_tests_msvc_sprintf(char* _out, const char* _format, ...);
int d_tests_msvc_vfprintf(FILE* _out, const char* _format, va_list _values);
int d_tests_msvc_fprintf(FILE* _out, const char* _format, ...);
int d_tests_msvc_printf(const char* _format, ...);

// d_tests_msvc_sscanf, d_tests_msvc_strtod, d_tests_msvc_strtof
//   function: sscanf, strtod and strtof as the Universal CRT reads them.
int    d_tests_msvc_sscanf(const char* _text, const char* _format, ...);
double d_tests_msvc_strtod(const char* _text, char** _end);
float  d_tests_msvc_strtof(const char* _text, char** _end);

#ifdef __cplusplus
}

namespace std
{
    using ::d_tests_msvc_vsnprintf;
    using ::d_tests_msvc_snprintf;
    using ::d_tests_msvc_sprintf;
    using ::d_tests_msvc_vfprintf;
    using ::d_tests_msvc_fprintf;
    using ::d_tests_msvc_printf;
    using ::d_tests_msvc_sscanf;
    using ::d_tests_msvc_strtod;
    using ::d_tests_msvc_strtof;
}
#endif  // __cplusplus

#undef strtod
#undef strtof
#define vsnprintf  d_tests_msvc_vsnprintf
#define snprintf   d_tests_msvc_snprintf
#define sprintf    d_tests_msvc_sprintf
#define vfprintf   d_tests_msvc_vfprintf
#define fprintf    d_tests_msvc_fprintf
#define printf     d_tests_msvc_printf
#define sscanf     d_tests_msvc_sscanf
#define strtod     d_tests_msvc_strtod
#define strtof     d_tests_msvc_strtof


#endif  // DJINTERP_TESTS_MATH_MSVC_MODEL_H
