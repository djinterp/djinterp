/*******************************************************************************
* djinterp [re_std]                                         constant_signbit.hpp
*
* the sign bit of a floating-point number, in a constant expression too:
*   signbit is no constant expression of every compiler, and < says nothing of a
* zero's sign or a NaN's. The function here does both, from C++11; at C++98,
* where nothing is evaluated as the program compiles, it is < alone.
*
*   It is what re_std's own <cmath> rests on, and so does the order of
* floating-point numbers in <compare>, which has no other need of <cmath>.
*
* HOW TO USE
* ----------
*   Include it from a re_std header; a program calls re_std::signbit.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/cmath/constant_signbit.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CMATH_CONSTANT_SIGNBIT_HPP
#define RE_STD_CMATH_CONSTANT_SIGNBIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER)  &&                                     \
      !defined(RE_STD_COMPILER_GCC)     &&                                     \
      !defined(RE_STD_COMPILER_CLANG) )
    // re_std
    #include "../bit/bit_cast.hpp"     // bit_cast
    #include "../cstdint/cstdint.hpp"  // uint64_t
#endif


namespace re_std
{

namespace internal
{

#if ( defined(RE_STD_COMPILER_GCC) ||                                          \
      defined(RE_STD_COMPILER_CLANG) )

    /**
     * @brief Tells whether a value's sign bit is set, zeros and NaNs included.
     *
     * @note    copysign is the one builtin that reads the sign of a zero in a
     *          constant expression of both compilers: Clang 18 refuses signbit.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        float _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysignf(1.0f, _value) < 0.0f;
    }

    /**
     * @brief Tells whether a double's sign bit is set, as float's does.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        double _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysign(1.0, _value) < 0.0;
    }

    /**
     * @brief Tells whether a long double's sign bit is set, as float's does.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        long double _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysignl(1.0L, _value) < 0.0L;
    }

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tells whether a value's sign bit is set, zeros and NaNs included.
     *
     * @note    Read from a double's bits: a conversion to double keeps the
     *          sign of every value, a zero's and an underflowing one's too.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_signbit(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return (re_std::bit_cast<uint64_t>(static_cast<double>(_value)) >> 63)
                   != 0;
    }

#else

    /**
     * @brief Tells whether a value is negative; at C++98 nothing evaluates it.
     *
     * @param[in] _value  the value.
     * @return true if the value is less than zero.
     */
    template<typename Float>
    bool
    constant_signbit(
        Float _value
    )
    {
        return (_value < static_cast<Float>(0));
    }

#endif  // RE_STD_COMPILER_GCC, RE_STD_COMPILER_CLANG

}  // internal

}  // re_std


#endif  // RE_STD_CMATH_CONSTANT_SIGNBIT_HPP
