/*******************************************************************************
* djinterp [re_std]                                            complex_tests.cpp
*
* Tests of re_std's <complex>.
*
*   A function here has two halves, one algorithm over two sets of real
* functions: the C library's at run time, and <cmath>'s kernels in a constant
* expression. The tests hold both to values from mpmath, and hold one to the
* other where a part is 0, infinite, a NaN or at an end of the range. The rest
* is the class, the arithmetic with C's Annex G, the streams, and the tuple
* protocol.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/complex/complex_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // size_t
#include <cstdio>   // printf
#include <iomanip>  // setw
#include <sstream>  // basic_ostringstream, basic_istringstream


// what windows.h defines, for the headers to meet: a program may include it
// first
#define near
#define far
#define small char

// re_std
#include "../../../../../inc/re_std/cpp/complex/complex"  // tested
#include "../../../../../inc/re_std/cpp/cmath/cmath"  // fabs, signbit
#include "../../../../../inc/re_std/cpp/limits/limits"  // limits
#include "../../../../../inc/re_std/cpp/type_traits/is_same.hpp"  // is_same

#undef near
#undef far
#undef small

// RE_STD_TEST_CONSTANT
//   constant: 1 where the functions are constant expressions: from C++14, on a
// compiler that tells constant evaluation from run time.
#if ( (RE_STD_LANG_IS_CPP14_OR_HIGHER) &&                                      \
      (RE_STD_HAS_IS_CONSTANT_EVALUATED) )
    #define RE_STD_TEST_CONSTANT 1
#else
    #define RE_STD_TEST_CONSTANT 0
#endif

namespace
{
    // functions
    //   constant: how many functions of one number run_time and constant_half
    // tell apart.
    const int functions = 16;

    // run_time
    //   function: one of the functions, as a program calls it.
    template<typename Float>
    re_std::complex<Float>
    run_time(
        int                           _which,
        const re_std::complex<Float>& _z
    )
    {
        switch (_which)
        {
            case 0: return re_std::exp(_z);
            case 1: return re_std::log(_z);
            case 2: return re_std::log10(_z);
            case 3: return re_std::sqrt(_z);
            case 4: return re_std::sin(_z);
            case 5: return re_std::cos(_z);
            case 6: return re_std::tan(_z);
            case 7: return re_std::asin(_z);
            case 8: return re_std::acos(_z);
            case 9: return re_std::atan(_z);
            case 10: return re_std::sinh(_z);
            case 11: return re_std::cosh(_z);
            case 12: return re_std::tanh(_z);
            case 13: return re_std::asinh(_z);
            case 14: return re_std::acosh(_z);
            case 15: return re_std::atanh(_z);
            default: return _z;
        }
    }

    // constant_half
    //   function: the same function as a constant expression computes it.
    re_std::internal::complex_kernel::long_parts
    constant_half(
        int                                                 _which,
        const re_std::internal::complex_kernel::long_parts& _z
    )
    {
        namespace kernel = re_std::internal::complex_kernel;
        typedef re_std::internal::constant_real real;

        switch (_which)
        {
            case 0: return kernel::exp<real>(_z);
            case 1: return kernel::log<real>(_z);
            case 2: return kernel::log10(_z);
            case 3: return kernel::sqrt<real>(_z);
            case 4: return kernel::sin<real>(_z);
            case 5: return kernel::cos<real>(_z);
            case 6: return kernel::tan<real>(_z);
            case 7: return kernel::asin<real>(_z);
            case 8: return kernel::acos<real>(_z);
            case 9: return kernel::atan<real>(_z);
            case 10: return kernel::sinh<real>(_z);
            case 11: return kernel::cosh<real>(_z);
            case 12: return kernel::tanh<real>(_z);
            case 13: return kernel::asinh<real>(_z);
            case 14: return kernel::acosh<real>(_z);
            case 15: return kernel::atanh<real>(_z);
            default: return _z;
        }
    }

    // is_nan
    //   function: whether a value is a NaN.
    template<typename Float>
    bool
    is_nan(
        Float _value
    )
    {
        return (_value != _value);
    }

    // same_value
    //   function: whether two values are equal and of one sign, or both NaNs.
    template<typename Float>
    bool
    same_value(
        Float _first,
        Float _second
    )
    {
        return ( ( (is_nan(_first)) &&
                   (is_nan(_second)) )  ||
                 ( (_first == _second) &&
                   (re_std::signbit(_first) == re_std::signbit(_second)) ) );
    }

    // is
    //   function: whether a number has these two parts, their zeros' signs
    // among them.
    template<typename Float>
    bool
    is(
        const re_std::complex<Float>& _z,
        double                        _real,
        double                        _imag
    )
    {
        return ( (same_value(_z.real(), static_cast<Float>(_real))) &&
                 (same_value(_z.imag(), static_cast<Float>(_imag))) );
    }

    // near_number
    //   function: whether a number is within some units in the last place of
    // another's larger part.
    template<typename Float>
    bool
    near_number(
        const re_std::complex<Float>&       _z,
        const re_std::complex<long double>& _expected,
        long double                         _units
    )
    {
        const long double x    = re_std::fabs(_expected.real());
        const long double y    = re_std::fabs(_expected.imag());
        const long double room =
            _units * ((x > y) ? x : y) *
            static_cast<long double>(re_std::numeric_limits<Float>::epsilon());

        return ( (re_std::fabs(_z.real() - _expected.real()) <= room) &&
                 (re_std::fabs(_z.imag() - _expected.imag()) <= room) );
    }

    // library_units
    //   function: the units in the last place the C library's functions leave:
    // a few; and where long double is a quad, those of a double, since musl
    // computes its quad functions in double.
    template<typename Float>
    long double
    library_units()
    {
        return ( (re_std::numeric_limits<Float>::digits > 64)
            ? static_cast<long double>(
                  re_std::numeric_limits<double>::epsilon()) /
                  re_std::numeric_limits<long double>::epsilon()
            : 1.0L ) * 12.0L;
    }

    // two_bytes
    //   struct: what converts gives for a type that does not.
    struct two_bytes
    {
        char m_byte[2];
    };

    // converts
    //   function: declared alone: which one a call would take tells whether a
    // number converts to a complex<Float> without being asked to.
    template<typename Float>
    char
    converts(
        const re_std::complex<Float>& _z
    );

    template<typename Float>
    two_bytes
    converts(
        ...
    );

    // reference
    //   struct: a function, an argument and the value there, from mpmath.
    struct reference
    {
        int         m_which;
        long double m_real;
        long double m_imag;
        long double m_result_real;
        long double m_result_imag;
    };

    const reference references[] =
    {
        { 0, 0.75L, -1.25L,
          6.675374464291315869422019770159321120e-1L,
          -2.009000454940948762583472281458639091L },
        { 0, -2.5L, 0.375L,
          7.638071686419965897153242582503096287e-2L,
          3.006548004600014550368136259274940937e-2L },
        { 0, 0.0625L, 3.0L,
          -1.053841527001431977798586810843652858L,
          1.502214666221723202399087718116000132e-1L },
        { 1, 0.75L, -1.25L,
          3.768859011881900759989191267492984157e-1L,
          -1.030376826524312463787743327031151532L },
        { 1, -2.5L, 0.375L,
          9.274160363415649446050647401896633394e-1L,
          2.992702705980295987876112991623635603L },
        { 1, 0.0625L, 3.0L,
          1.098829255475593208817813777417650817L,
          1.549966006758679534278235813386892031L },
        { 1, -0.5L, -0.5L,
          -3.465735902799726547086160607290882840e-1L,
          -2.356194490192344928846982537459627163L },
        { 1, 20.0L, 10.0L,
          3.107304049211095871318371121297458027L,
          4.636476090008061162142562314612144020e-1L },
        { 2, 0.75L, -1.25L,
          1.636794671931651714494766050774289749e-1L,
          -4.474869700404930670699847243408556369e-1L },
        { 2, -2.5L, 0.375L,
          4.027716670117273161635346746947543147e-1L,
          1.299714271184172431074220238628161847L },
        { 2, 0.0625L, 3.0L,
          4.772154822069086940755158829834920481e-1L,
          6.731416838729128489865874599530651630e-1L },
        { 3, 0.75L, -1.25L,
          1.050651696260783923386566757608083262L,
          -5.948688820703790678819840306399326570e-1L },
        { 3, -2.5L, 0.375L,
          1.182551310083108982370187870452570647e-1L,
          1.585554879532648902541028625308887787L },
        { 3, 0.0625L, 3.0L,
          1.237568376098761455019994311824734915L,
          1.212054241987430809639697072435023250L },
        { 3, -0.5L, -0.5L,
          3.217971264527913123677217187091049045e-1L,
          -7.768869870150186536720794765315734741e-1L },
        { 3, 20.0L, 10.0L,
          4.602210326299630178826825971055433405L,
          1.086434483758200893956253295791385297L },
        { 4, 0.75L, -1.25L,
          1.287222910026491885758735107905654407L,
          -1.172106359892702561010812851161388626L },
        { 4, -2.5L, 0.375L,
          -6.410476599285493723406566252253360815e-1L,
          -3.075198323798647738452828684695575454e-1L },
        { 4, 0.0625L, 3.0L,
          6.288193005239352495610981284957862970e-1L,
          9.998315133806389057403926420699323677L },
        { 5, 0.75L, -1.25L,
          1.381738730634258885307299331390786446L,
          1.091930135553974661709195317220241283L },
        { 5, -2.5L, 0.375L,
          -8.581372501171087487666693973114933128e-1L,
          2.297241716308543290103784909228277101e-1L },
        { 5, 0.0625L, 3.0L,
          10.04800499345599131394019651333582674L,
          -6.257096341963065223950111128351376769e-1L },
        { 6, 0.75L, -1.25L,
          1.608077859162064267251660581734386632e-1L,
          -9.753632850312356461935817597552163790e-1L },
        { 6, -2.5L, 0.375L,
          6.075503068273375656095243853168851534e-1L,
          5.209992029583061597999845668484210006e-1L },
        { 6, 0.0625L, 3.0L,
          6.150464491401010501793391041414523518e-4L,
          9.950930538755695120848170485953809838e-1L },
        { 7, 0.75L, -1.25L,
          4.532761776387939134489211961019717486e-1L,
          -1.132393631605308195222663336968344666L },
        { 7, -2.5L, 0.375L,
          -1.408963826138803670093731574808411652L,
          1.581131950664166250086782707123292231L },
        { 7, 0.0625L, 3.0L,
          1.976204825606411283562680282017170458e-2L,
          1.818631721800239918825387569130202786L },
        { 8, 0.75L, -1.25L,
          1.117520149156102705782400495537779694L,
          1.132393631605308195222663336968344666L },
        { 8, -2.5L, 0.375L,
          2.979760152933700289325053266448163094L,
          -1.581131950664166250086782707123292231L },
        { 8, 0.0625L, 3.0L,
          1.551034278538832506395694888819579738L,
          -1.818631721800239918825387569130202786L },
        { 9, 0.75L, -1.25L,
          1.107148717794090503017065460178537040L,
          -5.493061443340548456976226184612628523e-1L },
        { 9, -2.5L, 0.375L,
          -1.196885389767534128479839436411474759L,
          5.091521820723752215946060554808366222e-2L },
        { 9, 0.0625L, 3.0L,
          1.562988274390000896505866579821791113L,
          3.463905964935906306619159742735398508e-1L },
        { 10, 0.75L, -1.25L,
          2.592948545511627791533498306184330276e-1L,
          -1.228634524095095522192146065157775939L },
        { 10, -2.5L, 0.375L,
          -5.629761383735560119257904589519949133L,
          2.246089176804180938754349623224739813L },
        { 10, 0.0625L, 3.0L,
          -6.191482180382399789722296587360261391e-2L,
          1.413957228089772880803619677938730422e-1L },
        { 11, 0.75L, -1.25L,
          4.082425918779688077888521463974990844e-1L,
          -7.803659308458532403913262163008631522e-1L },
        { 11, -2.5L, 0.375L,
          5.706142100599759778229437015344980096L,
          -2.216023696758180793250668260631990404L },
        { 11, 0.0625L, 3.0L,
          -9.919267051976079799013638449700502445e-1L,
          8.825743813195032159546804017726971047e-3L },
        { 12, 0.75L, -1.25L,
          1.372607570533783202580486065712268572L,
          -3.857959526097506641775967607207902205e-1L },
        { 12, -2.5L, 0.375L,
          -9.901466415526255870562645695028832060e-1L,
          9.095594701817725295287450956638407622e-3L },
        { 12, 0.0625L, 3.0L,
          6.368202402312954491235634914216571914e-2L,
          -1.419799273892792799139800280706832281e-1L },
        { 12, -0.5L, -0.5L,
          -5.640831412674984983013636044065706148e-1L,
          -4.038964553160257398697735622506820746e-1L },
        { 12, 20.0L, 10.0L,
          9.999999999999999965326456723738217792e-1L,
          7.757029681553927133052907633209522885e-18L },
        { 13, 0.75L, -1.25L,
          1.031718534447780273363640586310065936L,
          -9.117382909684876363584895643167312072e-1L },
        { 13, -2.5L, 0.375L,
          -1.656178765424610112096069681518420460L,
          1.385614730019691453586608140844564571e-1L },
        { 13, 0.0625L, 3.0L,
          1.763006041340822811423874330115508581L,
          1.548703508980217283075947763363528989L },
        { 13, -0.5L, -0.5L,
          -5.306375309525178260165094581067867429e-1L,
          -4.522784471511906820636583978309793607e-1L },
        { 13, 20.0L, 10.0L,
          3.800751334381502245108494859941321888L,
          4.632479688538462339864051404481900630e-1L },
        { 14, 0.75L, -1.25L,
          1.132393631605308195222663336968344666L,
          -1.117520149156102705782400495537779694L },
        { 14, -2.5L, 0.375L,
          1.581131950664166250086782707123292231L,
          2.979760152933700289325053266448163094L },
        { 14, 0.0625L, 3.0L,
          1.818631721800239918825387569130202786L,
          1.551034278538832506395694888819579738L },
        { 15, 0.75L, -1.25L,
          2.614921387956719270786520573665321398e-1L,
          -9.968251264639186660989022413104467079e-1L },
        { 15, -2.5L, 0.375L,
          -4.113463250606031304412128633181888516e-1L,
          1.501674831556032364581111995977275874L },
        { 15, 0.0625L, 3.0L,
          6.247884717174809280868325087624758851e-3L,
          1.249162923286457435724171572246076919L }
    };
}  // namespace

/*
tests_complex_class
  The class itself.
  Tests the following:
  - the two parts, their order in memory and the layout of an array of two
  - construction from nothing, a real number, two parts, and other types
  - a narrower type converts, and a wider one only where asked
  - the setters and the assignments
*/
static
bool
tests_complex_class()
{
    const re_std::complex<float>       narrow(1.5f, -2.5f);
    const re_std::complex<double>      middle = narrow;
    const re_std::complex<long double> wide(middle);
    const re_std::complex<float>       back(wide);
    re_std::complex<double>            z(3.0, 4.0);
    const double* const                parts =
        reinterpret_cast<const double*>(&z);
    bool passed = ( (sizeof(z) == (2 * sizeof(double)))         &&
                    (parts[0] == 3.0)                           &&
                    (parts[1] == 4.0)                           &&
                    (is(re_std::complex<double>(), 0.0, 0.0))   &&
                    (is(re_std::complex<double>(2), 2.0, 0.0))  &&
                    (is(back, 1.5, -2.5))                       &&
                    (sizeof(converts<double>(narrow)) == 1)     &&
                    (sizeof(converts<float>(middle)) == 2)      &&
                    (sizeof(converts<double>(wide)) == 2)       &&
                    (sizeof(converts<long double>(middle)) == 1) );

    z.real(-1.0);
    z.imag(0.5);
    passed = ( (passed) &&
               (is(z, -1.0, 0.5)) );
    z      = 7.0;
    passed = ( (passed) &&
               (is(z, 7.0, 0.0)) );
    z      = narrow;

    return ( (passed) &&
             (is(z, 1.5, -2.5)) );
}

/*
tests_complex_arithmetic
  The operators, on finite numbers.
  Tests the following:
  - + - * / of two numbers and of a number and a real one, either way round
  - the compound operators, with another part type too
  - signs, == and !=
  - a number type std leaves unspecified
*/
static
bool
tests_complex_arithmetic()
{
    const re_std::complex<double> z(3.0, 4.0);
    const re_std::complex<double> w(1.0, -2.0);
    const re_std::complex<int>    whole(3, 4);
    const re_std::complex<int>    divisor(1, 2);
    re_std::complex<double>       sum(1.0, 1.0);

    sum += z;
    sum -= 1.0;
    sum *= re_std::complex<float>(2.0f, 0.0f);
    sum /= 2.0;
    sum += 1.0;
    sum *= 2.0;
    sum /= w;
    sum -= z;

    return ( (is(z + w, 4.0, 2.0))                                &&
             (is(z - w, 2.0, 6.0))                                &&
             (is(z * w, 11.0, -2.0))                              &&
             (is(z / w, -1.0, 2.0))                               &&
             (is(z + 1.0, 4.0, 4.0))                              &&
             (is(1.0 + z, 4.0, 4.0))                              &&
             (is(z - 1.0, 2.0, 4.0))                              &&
             (is(1.0 - z, -2.0, -4.0))                            &&
             (is(z * 2.0, 6.0, 8.0))                              &&
             (is(2.0 * z, 6.0, 8.0))                              &&
             (is(z / 2.0, 1.5, 2.0))                              &&
             (is(25.0 / z, 3.0, -4.0))                            &&
             (is(-z, -3.0, -4.0))                                 &&
             (is(+z, 3.0, 4.0))                                   &&
             (near_number(sum,
                          re_std::complex<long double>(-5.4L, 1.2L),
                          4.0L))                                  &&
             (z == re_std::complex<double>(3.0, 4.0))             &&
             (z != w)                                             &&
             (z != re_std::complex<double>(3.0, 5.0))             &&
             (z != re_std::complex<double>(5.0, 4.0))             &&
             (re_std::complex<double>(3.0) == 3.0)                &&
             (3.0 != z)                                           &&
             ((whole * divisor) == re_std::complex<int>(-5, 10))  &&
             ((whole / divisor) == re_std::complex<int>(2, 0)) );
}

/*
tests_complex_annex_g
  Products and quotients where a part is infinite, a NaN or at an end of the
range.
  Tests the following:
  - an infinite operand makes a product infinite, though a term is a NaN
  - a quotient by 0 is infinite, and one by an infinity 0
  - a real operand is no complex number with a 0
  - a quotient neither overflows nor underflows on its way, and keeps a part
    far smaller than the other
*/
static
bool
tests_complex_annex_g()
{
    typedef re_std::complex<double> number;

    const double inf  = re_std::numeric_limits<double>::infinity();
    const double nan  = re_std::numeric_limits<double>::quiet_NaN();
    const double most = (re_std::numeric_limits<double>::max)();
    const double tiny = re_std::numeric_limits<double>::denorm_min();

    return ( (is(number(inf, nan) * number(1.0, 1.0), inf, inf))      &&
             (is(number(1.0, 1.0) * number(nan, -inf), inf, -inf))    &&
             (is(number(inf, inf) * number(inf, inf), nan, inf))      &&
             (is(number(nan, nan) * number(1.0, 1.0), nan, nan))      &&
             (is(number(1.0, 1.0) / number(0.0, 0.0), inf, inf))      &&
             (is(number(-1.0, 1.0) / 0.0, -inf, inf))                 &&
             (is(number(inf, nan) / number(1.0, 1.0), inf, -inf))     &&
             (is(number(1.0, 1.0) / number(inf, -inf), 0.0, 0.0))     &&
             (is(number(1.0, 1.0) / number(nan, inf), 0.0, -0.0))     &&
             (is(number(inf, 1.0) * 2.0, inf, 2.0))                   &&
             (is(number(1.0, inf) + 1.0, 2.0, inf))                   &&
             (is(number(most, most) / number(most, most), 1.0, 0.0))  &&
             (is(number(tiny, tiny) / number(tiny, tiny), 1.0, 0.0))  &&
             (is(number(most, tiny) / 1.0, most, tiny))               &&
             (is(number(1.0e300, 1.0e-300) / number(1.0, 0.0),
                 1.0e300,
                 1.0e-300))                                           &&
             (is(number(1.0e-300, 1.0e300) / number(0.0, 2.0),
                 5.0e299,
                 -5.0e-301)) );
}

/*
tests_complex_values
  The functions that give a real number, and the numbers near one.
  Tests the following:
  - real, imag, abs, arg, norm, conj, proj and polar
  - an abs that neither overflows nor is a NaN beside an infinity
  - real arguments, an integer as a double, and the types they return
*/
static
bool
tests_complex_values()
{
    typedef re_std::complex<double> number;

    const double inf = re_std::numeric_limits<double>::infinity();
    const double nan = re_std::numeric_limits<double>::quiet_NaN();
    const double pi  = 3.14159265358979323846;
    const number z(3.0, -4.0);
    const number unit = re_std::polar(2.0, pi / 2.0);

    return ( (re_std::real(z) == 3.0)                                   &&
             (re_std::imag(z) == -4.0)                                  &&
             (re_std::abs(z) == 5.0)                                    &&
             (re_std::norm(z) == 25.0)                                  &&
             (re_std::arg(number(-1.0, 0.0)) == pi)                     &&
             (re_std::arg(number(-1.0, -0.0)) == -pi)                   &&
             (is(re_std::conj(z), 3.0, 4.0))                            &&
             (is(re_std::proj(z), 3.0, -4.0))                           &&
             (is(re_std::proj(number(nan, -inf)), inf, -0.0))           &&
             (re_std::abs(number(nan, -inf)) == inf)                    &&
             (re_std::isfinite(re_std::abs(number(1.0e308, 1.0e308))))  &&
             (near_number(unit,
                          re_std::complex<long double>(0.0L, 2.0L),
                          2.0L))                                        &&
             (is(re_std::polar(2.0), 2.0, 0.0))                         &&
             (is(re_std::polar(inf, 0.0), inf, 0.0))                    &&
             (re_std::real(7) == 7.0)                                   &&
             (re_std::imag(7.0f) == 0.0f)                               &&
             (re_std::arg(-2) == pi)                                    &&
             (re_std::norm(3) == 9.0)                                   &&
             (is(re_std::conj(2), 2.0, -0.0))                           &&
             (is(re_std::proj(-inf), inf, 0.0))                         &&
             (sizeof(re_std::norm(3.0f)) == sizeof(float))              &&
             (sizeof(re_std::real(3)) == sizeof(double))                &&
             (sizeof(re_std::conj(3.0L)) == (2 * sizeof(3.0L))) );
}

/*
near_references
  Whether both halves of every function give the values mpmath does, in one
type.
*/
template<typename Float>
static
bool
near_references()
{
    const std::size_t count = sizeof(references) / sizeof(references[0]);
    bool              passed = true;

    for (std::size_t i = 0; i < count; ++i)
    {
        const reference&                   row = references[i];
        const re_std::complex<long double> expected(row.m_result_real,
                                                    row.m_result_imag);
        const re_std::complex<Float>       z(static_cast<Float>(row.m_real),
                                             static_cast<Float>(row.m_imag));
        const re_std::complex<long double> constant =
            re_std::internal::complex_of(
                constant_half(row.m_which,
                              re_std::internal::long_parts_of(z)));

        if ( (!near_number(run_time(row.m_which, z),
                           expected,
                           library_units<Float>()))  ||
             (!near_number(constant, expected, 4.0L)) )
        {
            std::printf("    function %d at (%g, %g)\n",
                        row.m_which,
                        static_cast<double>(row.m_real),
                        static_cast<double>(row.m_imag));
            passed = false;
        }
    }

    return passed;
}

/*
tests_complex_functions
  The sixteen functions of one number, against mpmath's values.
  Tests the following:
  - at run time, within a few last places in float, double and long double
  - as a constant expression computes them, within four of long double's
*/
static
bool
tests_complex_functions()
{
    return ( (near_references<float>())   &&
             (near_references<double>())  &&
             (near_references<long double>()) );
}

/*
tests_complex_special
  The functions at the zeros, the infinities, the NaNs and the range's ends.
  Tests the following:
  - the values C's Annex G gives, a zero's sign and a cut's side among them
  - the two halves agree at every pair of such parts: a NaN for a NaN, an
    infinity for an infinity
  - conj(f(z)) is f(conj(z))
  - a logarithm next to the unit circle, all of whose digits are |z| squared
    less 1's
  - e^x times the least value, in range where the square root of e^x is not
*/
static
bool
tests_complex_special()
{
    typedef re_std::complex<double> number;

    const double inf  = re_std::numeric_limits<double>::infinity();
    const double nan  = re_std::numeric_limits<double>::quiet_NaN();
    const double most = (re_std::numeric_limits<double>::max)();
    const double tiny = re_std::numeric_limits<double>::denorm_min();
    const double pi   = 3.14159265358979323846;
    const double values[] = { 0.0,      -0.0,  1.0,   -1.0, 0.5, -3.0, 3.0e200,
                              1.0e-200, most, -most, tiny, inf, -inf, nan };
    const int    count   = static_cast<int>(sizeof(values) / sizeof(double));
    const number far_out = re_std::exp(number(1452.0, tiny));
    bool         passed  = true;

    for (int i = 0; i < (functions * count * count); ++i)
    {
        const int    which = i / (count * count);
        const number z(values[(i / count) % count], values[i % count]);
        const number library  = run_time(which, z);
        const number mirrored = run_time(which, re_std::conj(z));
        const number constant(
            re_std::internal::complex_of(
                constant_half(which, re_std::internal::long_parts_of(z))));
        // a NaN has no sign to mirror, and where one part is a NaN the other's
        // zero or infinity may have either
        const bool   whole = ( (!is_nan(library.real())) &&
                               (!is_nan(library.imag())) );

        if ( (is_nan(library.real()) != is_nan(constant.real()))  ||
             (is_nan(library.imag()) != is_nan(constant.imag()))  ||
             (re_std::isinf(library.real()) !=
              re_std::isinf(constant.real()))                     ||
             (re_std::isinf(library.imag()) !=
              re_std::isinf(constant.imag()))                     ||
             ( (whole)                     &&
               (!is_nan(z.imag()))         &&
               (!is_nan(z.real()))         &&
               (!re_std::isinf(z.imag()))  &&
               (!is(mirrored,
                    library.real(),
                    -library.imag())) ) )
        {
            std::printf("    function %d at (%g, %g)\n",
                        which,
                        z.real(),
                        z.imag());
            passed = false;
        }
    }

    return ( (passed)                                              &&
             (is(re_std::exp(number(-inf, inf)), 0.0, 0.0))        &&
             (is(re_std::exp(number(0.0, inf)), nan, nan))         &&
             (is(re_std::exp(number(nan, 0.0)), nan, 0.0))         &&
             (is(re_std::exp(number(inf, -0.0)), inf, -0.0))       &&
             (near_number(number(re_std::log(number(0.6, 0.8)).real()),
                          re_std::complex<long double>(
                              2.220446049250313154802973200651493e-17L),
                          4.0L))                                   &&
             (is(re_std::log(number(0.0, 0.0)), -inf, 0.0))        &&
             (is(re_std::log(number(-0.0, 0.0)), -inf, pi))        &&
             (is(re_std::log(number(nan, -inf)), inf, nan))        &&
             (is(re_std::sqrt(number(-4.0, 0.0)), 0.0, 2.0))       &&
             (is(re_std::sqrt(number(-4.0, -0.0)), 0.0, -2.0))     &&
             (is(re_std::sqrt(number(nan, inf)), inf, inf))        &&
             (is(re_std::sqrt(number(-inf, 1.0)), 0.0, inf))       &&
             (is(re_std::sinh(number(3.0e200, tiny)), inf, inf))   &&
             (re_std::isinf(far_out.real()))                       &&
             (near_number(number(far_out.imag()),
                          re_std::complex<long double>(
                              1.94702882176462224452582589100896156e307L),
                          4.0L))                                   &&
             (near_number(number(re_std::sinh(number(1452.0, tiny)).imag()),
                          re_std::complex<long double>(
                              9.73514410882311122262912945504480780e306L),
                          4.0L))                                   &&
             (is(re_std::tanh(number(inf, 1.0)), 1.0, 0.0))        &&
             (is(re_std::acosh(number(0.0, nan)), nan, pi / 2.0))  &&
             (is(re_std::atanh(number(1.0, 0.0)), inf, 0.0))       &&
             (re_std::asin(number(2.0, 0.0)).imag() > 0.0)         &&
             (re_std::asin(number(2.0, -0.0)).imag() < 0.0) );
}

/*
tests_complex_power
  pow.
  Tests the following:
  - the types a call computes in, an integer as a double
  - whole powers, exact where the result is
  - a real or an imaginary base, whose power has no stray part, even infinite
  - powers of 0, and to the 0th power
  - a real base and a complex exponent
  - a long whole power against the constant half
*/
static
bool
tests_complex_power()
{
    typedef re_std::complex<double> number;

    const double inf = re_std::numeric_limits<double>::infinity();
    const number z(1.0, 2.0);
    const re_std::complex<long double> long_power(
        re_std::internal::complex_of(
            re_std::internal::complex_kernel::pow<
                re_std::internal::constant_power>(
                    re_std::internal::long_parts_of(number(1.0, 0.0625)),
                    re_std::internal::long_parts_of(number(1500.0)))));

    return ( (re_std::is_same<number::value_type, double>::value)       &&
             (sizeof(re_std::pow(re_std::complex<float>(2.0f), 2)) ==
              sizeof(number))                                           &&
             (sizeof(re_std::pow(re_std::complex<float>(2.0f), 2.0f)) ==
              sizeof(re_std::complex<float>))                           &&
             (is(re_std::pow(z, 2), -3.0, 4.0))                         &&
             (is(re_std::pow(z, 3.0), -11.0, -2.0))                     &&
             (is(re_std::pow(number(1.0, 1.0), -2), 0.0, -0.5))         &&
             (re_std::pow(number(1.0, 1.0), 40) == 1048576.0)           &&
             (is(re_std::pow(number(-4.0), 0.5), 0.0, 2.0))             &&
             (is(re_std::pow(number(0.0, 3.0e200), 60), inf, 0.0))      &&
             (re_std::pow(number(-1.0e300), 1.5) == number(0.0, -inf))  &&
             (is(re_std::pow(number(), z), 0.0, 0.0))                   &&
             (is(re_std::pow(number(), 0), 1.0, 0.0))                   &&
             (near_number(re_std::pow(2.0, z),
                          re_std::complex<long double>(
                              0.366913949486603353679882473618L,
                              1.966055480822487441172329700685L),
                          8.0L))                                        &&
             (near_number(re_std::pow(z, z),
                          re_std::complex<long double>(
                              -0.222517156801772608397104761147L,
                              0.100709131136075383712307754462L),
                          16.0L))                                       &&
             (near_number(re_std::pow(number(1.0, 0.0625), 1500),
                          long_power,
                          4000.0L)) );
}

#if RE_STD_TEST_CONSTANT

    // the whole module in constant expressions, checked by the compiler alone

    static_assert(re_std::complex<double>(1.0, 2.0) *
                      re_std::complex<double>(3.0, 4.0) ==
                      re_std::complex<double>(-5.0, 10.0),
                  "a product");
    static_assert(re_std::complex<float>(-5.0f, 10.0f) /
                      re_std::complex<float>(3.0f, 4.0f) ==
                      re_std::complex<float>(1.0f, 2.0f),
                  "a quotient");
    static_assert(re_std::abs(re_std::complex<double>(3.0, 4.0)) == 5.0,
                  "a modulus");
    static_assert(re_std::sqrt(re_std::complex<double>(-4.0, 0.0)) ==
                      re_std::complex<double>(0.0, 2.0),
                  "a square root");
    static_assert(re_std::pow(re_std::complex<double>(1.0, 2.0), 3) ==
                      re_std::complex<double>(-11.0, -2.0),
                  "a whole power");

#endif  // RE_STD_TEST_CONSTANT

/*
tests_complex_constant
  Constant expressions, from C++14.
  Tests the following:
  - every kind of function as a constant, against run time's value
  - an infinite operand in a constant expression
  - the products and quotients of the two halves are the same bits
*/
static
bool
tests_complex_constant()
{
#if RE_STD_TEST_CONSTANT
    typedef re_std::complex<double> number;

    constexpr double inf = re_std::numeric_limits<double>::infinity();
    constexpr double nan = re_std::numeric_limits<double>::quiet_NaN();
    constexpr number z(0.7, -1.3);
    constexpr number w(-2.1, 0.4);
    constexpr number exponential = re_std::exp(z);
    constexpr number logarithm   = re_std::log(z);
    constexpr number decimal     = re_std::log10(z);
    constexpr number sine        = re_std::sin(z);
    constexpr number tangent     = re_std::tanh(z);
    constexpr number arc         = re_std::acos(z);
    constexpr number inverse     = re_std::atanh(z);
    constexpr number power       = re_std::pow(z, w);
    constexpr number polar       = re_std::polar(2.0, 0.5);
    constexpr number product     = z * w;
    constexpr number quotient    = z / w;
    constexpr number infinite    = number(inf, nan) * z;
    constexpr number nothing     = z / number(inf, inf);
    // read at run time, so that nothing is computed before it
    volatile double  a = 0.7;
    volatile double  b = -1.3;
    volatile double  c = -2.1;
    volatile double  d = 0.4;
    const double     read[] = { a, b, c, d };
    const number     x(read[0], read[1]);
    const number     y(read[2], read[3]);

    #if ( RE_STD_HAS_FUSED_DOUBLE ||                                           \
          RE_STD_EVALUATES_WIDE )
        // a fused multiply-add rounds once where a constant rounds twice, and
        // an x87 rounds to more digits
        const long double units = 4.0L;
    #else
        const long double units = 0.0L;
    #endif

    return ( (near_number(re_std::exp(x), exponential, 8.0L))     &&
             (near_number(re_std::log(x), logarithm, 8.0L))       &&
             (near_number(re_std::log10(x), decimal, 8.0L))       &&
             (near_number(re_std::sin(x), sine, 8.0L))            &&
             (near_number(re_std::tanh(x), tangent, 8.0L))        &&
             (near_number(re_std::acos(x), arc, 8.0L))            &&
             (near_number(re_std::atanh(x), inverse, 8.0L))       &&
             (near_number(re_std::pow(x, y), power, 16.0L))       &&
             (near_number(re_std::polar(2.0, 0.5), polar, 4.0L))  &&
             (near_number(x * y, product, units))                 &&
             (near_number(x / y, quotient, units))                &&
             (re_std::isinf(infinite.real()))                     &&
             (nothing == 0.0) );
#else
    return true;
#endif  // RE_STD_TEST_CONSTANT
}

/*
reads
  Whether a text is read as this number, or, where the stream should fail,
leaves the number it had.
*/
static
bool
reads(
    const char* _text,
    double      _real,
    double      _imag,
    bool        _succeeds
)
{
    std::istringstream      stream(_text);
    re_std::complex<double> z(-7.0, -7.0);

    stream >> z;

    return _succeeds
        ? ( (!stream.fail()) &&
            (is(z, _real, _imag)) )
        : ( (stream.fail()) &&
            (is(z, -7.0, -7.0)) );
}

/*
tests_complex_streams
  << and >>.
  Tests the following:
  - the text of a number, in char and wchar_t
  - the width pads the whole, and the precision and the flags reach the parts
  - a text longer than the buffer's own room
  - the three texts >> reads, and those it refuses
*/
static
bool
tests_complex_streams()
{
    const re_std::complex<double> z(1.5, -2.25);
    std::ostringstream            text;
    std::ostringstream            padded;
    std::ostringstream            longer;
    std::wostringstream           wide;

    text << z;
    padded << std::setfill('*') << std::left << std::setw(14) << z << '|';
    longer << std::fixed << std::setprecision(200) << z;
    wide << std::showpos << std::setprecision(2) << z;

    return ( (text.str() == "(1.5,-2.25)")                &&
             (padded.str() == "(1.5,-2.25)***|")          &&
             (longer.str().size() == (2 * 202 + 4))       &&
             (longer.str().substr(200) ==
              std::string(3, '0') + ",-2.25" +
                  std::string(198, '0') + ")")            &&
             (wide.str() == L"(+1.5,-2.2)")               &&
             (reads("(1.5,-2)", 1.5, -2.0, true))         &&
             (reads("  ( 1.5 , -2 ) ", 1.5, -2.0, true))  &&
             (reads("(3)", 3.0, 0.0, true))               &&
             (reads("4", 4.0, 0.0, true))                 &&
             (reads("(1.5;2)", 0.0, 0.0, false))          &&
             (reads("(1.5,2", 0.0, 0.0, false))           &&
             (reads("x", 0.0, 0.0, false))                &&
             (reads("", 0.0, 0.0, false)) );
}

/*
tests_complex_tuple
  A number as a tuple of two, and the literals.
  Tests the following:
  - get<0> and get<1>, to read and to write, and as an operand of their own
    number
  - tuple_size and tuple_element, from C++11
  - the literals i, if and il, from C++14
*/
static
bool
tests_complex_tuple()
{
    re_std::complex<double>       z(3.0, 4.0);
    const re_std::complex<double> fixed(5.0, 6.0);

    re_std::get<1>(z) = 9.0;

    bool passed = ( (re_std::get<0>(z) == 3.0)  &&
                    (z.imag() == 9.0)           &&
                    (re_std::get<1>(fixed) == 6.0) );

    // a number changed by a part of itself
    z     *= re_std::get<0>(z);
    passed = ( (passed) &&
               (is(z, 9.0, 27.0)) );
    z     /= re_std::get<0>(z);
    passed = ( (passed) &&
               (is(z, 1.0, 3.0)) );

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    typedef re_std::complex<float> number;

    passed = ( (passed)                                  &&
               (re_std::tuple_size<number>::value == 2)  &&
               (re_std::is_same<re_std::tuple_element<1, number>::type,
                                float>::value)           &&
               (re_std::get<0>(number(8.0f)) == 8.0f) );
#endif

#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    using namespace re_std::complex_literals;

    passed = ( (passed)                    &&
               (is(1.0 + 2.0i, 1.0, 2.0))  &&
               (is(3if, 0.0, 3.0))         &&
               (is(4.5il, 0.0, 4.5))       &&
               (re_std::is_same<decltype(1if), number>::value) );
#endif

    return passed;
}

/*
main
  Runs each test and prints its result.
*/
int
main()
{
    typedef bool (*test_fn)();

    // test_entry
    //   struct: a test and the name its line prints.
    struct test_entry
    {
        const char* m_name;
        test_fn     m_test;
    };

    const test_entry tests[] =
    {
        { "class",      &tests_complex_class },
        { "arithmetic", &tests_complex_arithmetic },
        { "annex g",    &tests_complex_annex_g },
        { "values",     &tests_complex_values },
        { "functions",  &tests_complex_functions },
        { "special",    &tests_complex_special },
        { "power",      &tests_complex_power },
        { "constant",   &tests_complex_constant },
        { "streams",    &tests_complex_streams },
        { "tuple",      &tests_complex_tuple }
    };

    const std::size_t count  = sizeof(tests) / sizeof(tests[0]);
    int               failed = 0;

    // each test stands alone
    for (std::size_t i = 0; i < count; ++i)
    {
        const bool passed = tests[i].m_test();

        std::printf("%-20s %s\n",
                    tests[i].m_name,
                    passed ? "passed" : "FAILED");
        failed += passed ? 0 : 1;
    }

    return failed;
}
