/*******************************************************************************
* djinterp [math]                                                   msvc_model.c
*
* The C library a math test finds in the model of MSVC.
*   scripts/ci/check_math_tests.sh's msvc tier links every test with this. With
* MSVC long double is double, so that each of the C library's long double
* functions is double's; MinGW-w64's own take the x87's 80 bits, which a test
* built with -mlong-double-64 neither passes nor expects. Here each is its
* double's, which the tier links from the Universal CRT, ucrtbase.dll, as the
* float ones: the library MSVC's programs run on. printf's family, sscanf,
* strtod and strtof are that library's too (msvc_model.h).
*   Built by MinGW-w64's gcc for x86-64, with -fno-builtin, so that no function
* is turned into a call of itself.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/msvc/msvc_model.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// tests
#include "./msvc_model.h"
// std
#include <complex.h>  // cacos ... ctanh
#include <math.h>     // acos ... tgamma
#include <string.h>   // strlen


//==============================================================================
// 1.  THE LONG DOUBLE FUNCTIONS
//==============================================================================

// D_TESTS_MSVC_ONE, D_TESTS_MSVC_TWO
//   macro: a long double function of one or of two arguments, double's.
#define D_TESTS_MSVC_ONE(name)                                                 \
long double                                                                    \
name##l(long double _x)                                                        \
{                                                                              \
    return name((double)_x);                                                   \
}
#define D_TESTS_MSVC_TWO(name)                                                 \
long double                                                                    \
name##l(long double _x, long double _y)                                        \
{                                                                              \
    return name((double)_x, (double)_y);                                       \
}

D_TESTS_MSVC_ONE(acos)
D_TESTS_MSVC_ONE(acosh)
D_TESTS_MSVC_ONE(asin)
D_TESTS_MSVC_ONE(asinh)
D_TESTS_MSVC_ONE(atan)
D_TESTS_MSVC_ONE(atanh)
D_TESTS_MSVC_ONE(cbrt)
D_TESTS_MSVC_ONE(ceil)
D_TESTS_MSVC_ONE(cos)
D_TESTS_MSVC_ONE(cosh)
D_TESTS_MSVC_ONE(erf)
D_TESTS_MSVC_ONE(erfc)
D_TESTS_MSVC_ONE(exp)
D_TESTS_MSVC_ONE(exp2)
D_TESTS_MSVC_ONE(expm1)
D_TESTS_MSVC_ONE(fabs)
D_TESTS_MSVC_ONE(floor)
D_TESTS_MSVC_ONE(lgamma)
D_TESTS_MSVC_ONE(log)
D_TESTS_MSVC_ONE(log10)
D_TESTS_MSVC_ONE(log1p)
D_TESTS_MSVC_ONE(log2)
D_TESTS_MSVC_ONE(logb)
D_TESTS_MSVC_ONE(nearbyint)
D_TESTS_MSVC_ONE(rint)
D_TESTS_MSVC_ONE(round)
D_TESTS_MSVC_ONE(sin)
D_TESTS_MSVC_ONE(sinh)
D_TESTS_MSVC_ONE(sqrt)
D_TESTS_MSVC_ONE(tan)
D_TESTS_MSVC_ONE(tanh)
D_TESTS_MSVC_ONE(tgamma)
D_TESTS_MSVC_ONE(trunc)
D_TESTS_MSVC_TWO(atan2)
D_TESTS_MSVC_TWO(copysign)
D_TESTS_MSVC_TWO(fdim)
D_TESTS_MSVC_TWO(fmax)
D_TESTS_MSVC_TWO(fmin)
D_TESTS_MSVC_TWO(fmod)
D_TESTS_MSVC_TWO(hypot)
D_TESTS_MSVC_TWO(nextafter)
D_TESTS_MSVC_TWO(pow)
D_TESTS_MSVC_TWO(remainder)

long double
fmal(
    long double _x,
    long double _y,
    long double _z
)
{
    return fma((double)_x, (double)_y, (double)_z);
}

long double
frexpl(
    long double _x,
    int*        _exponent
)
{
    return frexp((double)_x, _exponent);
}

long double
ldexpl(
    long double _x,
    int         _exponent
)
{
    return ldexp((double)_x, _exponent);
}

long double
scalbnl(
    long double _x,
    int         _exponent
)
{
    return scalbn((double)_x, _exponent);
}

long double
scalblnl(
    long double _x,
    long        _exponent
)
{
    return scalbln((double)_x, _exponent);
}

int
ilogbl(
    long double _x
)
{
    return ilogb((double)_x);
}

long
lrintl(
    long double _x
)
{
    return lrint((double)_x);
}

long long
llrintl(
    long double _x
)
{
    return llrint((double)_x);
}

long
lroundl(
    long double _x
)
{
    return lround((double)_x);
}

long long
llroundl(
    long double _x
)
{
    return llround((double)_x);
}

long double
modfl(
    long double  _x,
    long double* _whole
)
{
    double       whole    = 0.0;
    const double fraction = modf((double)_x, &whole);

    *_whole = whole;

    return fraction;
}

long double
remquol(
    long double _x,
    long double _y,
    int*        _quotient
)
{
    return remquo((double)_x, (double)_y, _quotient);
}

long double
nanl(
    const char* _tag
)
{
    return nan(_tag);
}

double
nexttoward(
    double      _x,
    long double _y
)
{
    return nextafter(_x, (double)_y);
}

long double
nexttowardl(
    long double _x,
    long double _y
)
{
    return nextafter((double)_x, (double)_y);
}

long double
strtold(
    const char* _text,
    char**      _end
)
{
    return d_tests_msvc_strtod(_text, _end);
}

// __mingw_strtold
//   function: what MinGW-w64's stdlib.h makes of strtold.
long double
__mingw_strtold(
    const char* _text,
    char**      _end
)
{
    return d_tests_msvc_strtod(_text, _end);
}

// __fpclassifyl, __isnanl, __signbitl
//   function: what MinGW-w64's math.h makes of fpclassify, isnan and signbit
// of a long double.
int
__fpclassifyl(
    long double _x
)
{
    return __fpclassify((double)_x);
}

int
__isnanl(
    long double _x
)
{
    return __isnan((double)_x);
}

int
__signbitl(
    long double _x
)
{
    return __signbit((double)_x);
}

// sincos, sincosf, sincosl
//   function: what gcc makes of a sine and a cosine of one argument. MSVC's
// library has none, so that there the two are called: MinGW-w64's own would
// give other last bits in one place of a test than in another.
void
sincos(
    double  _x,
    double* _sine,
    double* _cosine
)
{
    *_sine   = sin(_x);
    *_cosine = cos(_x);

    return;
}

void
sincosf(
    float  _x,
    float* _sine,
    float* _cosine
)
{
    *_sine   = sinf(_x);
    *_cosine = cosf(_x);

    return;
}

void
sincosl(
    long double  _x,
    long double* _sine,
    long double* _cosine
)
{
    *_sine   = sin((double)_x);
    *_cosine = cos((double)_x);

    return;
}


//==============================================================================
// 2.  THE COMPLEX LONG DOUBLE FUNCTIONS
//==============================================================================
// <complex.h>'s, which libstdc++'s std::complex<long double> calls.

// D_TESTS_MSVC_COMPLEX, D_TESTS_MSVC_COMPLEX_TO_REAL
//   macro: a complex long double function, double's, and one whose value is
// real.
#define D_TESTS_MSVC_COMPLEX(name)                                             \
long double _Complex                                                           \
name##l(long double _Complex _z)                                               \
{                                                                              \
    return name((double _Complex)_z);                                          \
}
#define D_TESTS_MSVC_COMPLEX_TO_REAL(name)                                     \
long double                                                                    \
name##l(long double _Complex _z)                                               \
{                                                                              \
    return name((double _Complex)_z);                                          \
}

D_TESTS_MSVC_COMPLEX(cacos)
D_TESTS_MSVC_COMPLEX(cacosh)
D_TESTS_MSVC_COMPLEX(casin)
D_TESTS_MSVC_COMPLEX(casinh)
D_TESTS_MSVC_COMPLEX(catan)
D_TESTS_MSVC_COMPLEX(catanh)
D_TESTS_MSVC_COMPLEX(ccos)
D_TESTS_MSVC_COMPLEX(ccosh)
D_TESTS_MSVC_COMPLEX(cexp)
D_TESTS_MSVC_COMPLEX(clog)
D_TESTS_MSVC_COMPLEX(conj)
D_TESTS_MSVC_COMPLEX(cproj)
D_TESTS_MSVC_COMPLEX(csin)
D_TESTS_MSVC_COMPLEX(csinh)
D_TESTS_MSVC_COMPLEX(csqrt)
D_TESTS_MSVC_COMPLEX(ctan)
D_TESTS_MSVC_COMPLEX(ctanh)
D_TESTS_MSVC_COMPLEX_TO_REAL(cabs)
D_TESTS_MSVC_COMPLEX_TO_REAL(carg)
D_TESTS_MSVC_COMPLEX_TO_REAL(cimag)
D_TESTS_MSVC_COMPLEX_TO_REAL(creal)

long double _Complex
cpowl(
    long double _Complex _z,
    long double _Complex _w
)
{
    return cpow((double _Complex)_z, (double _Complex)_w);
}


//==============================================================================
// 3.  NUMBERS WRITTEN AND READ
//==============================================================================

// D_TESTS_MSVC_STANDARD
//   constant: the option of the two functions below by which vsnprintf returns
// what the standard says.
#define D_TESTS_MSVC_STANDARD  2u

// __stdio_common_vsprintf, __stdio_common_vsscanf
//   function: the Universal CRT's own, behind printf's family and scanf's.
int __cdecl __stdio_common_vsprintf(unsigned __int64 _options, char* _out,
                                    size_t _size, const char* _format,
                                    void* _locale, va_list _values);
int __cdecl __stdio_common_vsscanf(unsigned __int64 _options, const char* _text,
                                   size_t _size, const char* _format,
                                   void* _locale, va_list _values);

// LoadLibraryA, GetProcAddress
//   function: Windows's, by which strtod and strtof are found in the Universal
// CRT itself, MinGW-w64's own standing in front of them.
__declspec(dllimport) void* __stdcall LoadLibraryA(const char* _name);
__declspec(dllimport) void* __stdcall GetProcAddress(void*       _library,
                                                     const char* _name);

int
d_tests_msvc_vsnprintf(
    char*       _out,
    size_t      _size,
    const char* _format,
    va_list     _values
)
{
    return __stdio_common_vsprintf(D_TESTS_MSVC_STANDARD, _out, _size, _format,
                                   NULL, _values);
}

int
d_tests_msvc_snprintf(
    char*       _out,
    size_t      _size,
    const char* _format,
    ...
)
{
    va_list values;
    int     length = 0;

    va_start(values, _format);
    length = d_tests_msvc_vsnprintf(_out, _size, _format, values);
    va_end(values);

    return length;
}

int
d_tests_msvc_sprintf(
    char*       _out,
    const char* _format,
    ...
)
{
    va_list values;
    int     length = 0;

    va_start(values, _format);
    length = d_tests_msvc_vsnprintf(_out, ((size_t)-1) / 2u, _format, values);
    va_end(values);

    return length;
}

// a line is written whole, by fwrite: the FILE is the older library's
int
d_tests_msvc_vfprintf(
    FILE*       _out,
    const char* _format,
    va_list     _values
)
{
    static char text[1 << 16];
    const int   length = d_tests_msvc_vsnprintf(text, sizeof(text), _format,
                                                _values);

    fwrite(text, 1u, strlen(text), _out);

    return length;
}

int
d_tests_msvc_fprintf(
    FILE*       _out,
    const char* _format,
    ...
)
{
    va_list values;
    int     length = 0;

    va_start(values, _format);
    length = d_tests_msvc_vfprintf(_out, _format, values);
    va_end(values);

    return length;
}

int
d_tests_msvc_printf(
    const char* _format,
    ...
)
{
    va_list values;
    int     length = 0;

    va_start(values, _format);
    length = d_tests_msvc_vfprintf(stdout, _format, values);
    va_end(values);

    return length;
}

int
d_tests_msvc_sscanf(
    const char* _text,
    const char* _format,
    ...
)
{
    va_list values;
    int     count = 0;

    va_start(values, _format);
    count = __stdio_common_vsscanf(D_TESTS_MSVC_STANDARD, _text, (size_t)-1,
                                   _format, NULL, values);
    va_end(values);

    return count;
}

double
d_tests_msvc_strtod(
    const char* _text,
    char**      _end
)
{
    static double (__cdecl *convert)(const char*, char**) = NULL;

    // found once
    if (convert == NULL)
    {
        convert = (double (__cdecl *)(const char*, char**))
                      GetProcAddress(LoadLibraryA("ucrtbase.dll"), "strtod");
    }

    return convert(_text, _end);
}

float
d_tests_msvc_strtof(
    const char* _text,
    char**      _end
)
{
    static float (__cdecl *convert)(const char*, char**) = NULL;

    // found once
    if (convert == NULL)
    {
        convert = (float (__cdecl *)(const char*, char**))
                      GetProcAddress(LoadLibraryA("ucrtbase.dll"), "strtof");
    }

    return convert(_text, _end);
}
