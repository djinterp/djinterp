/*******************************************************************************
* re_std [valarray]                                          transcendentals.hpp
*
* The functions of a valarray:
*   abs, the trigonometric and hyperbolic functions, exp, log, log10, pow, sqrt
* and atan2, element by element.
*
*   EACH IS <cmath>'S FUNCTION OF AN ELEMENT, re_std's, for a number; for a
* class it is the function of that name in the class's own namespace, so that a
* valarray of complex numbers takes them once <complex> is included.
*
*   AN INTEGER ELEMENT IS COMPUTED IN double and cut back to its type, as the
* standard's wording has it; abs alone stays with the integers.
*
* HOW TO USE
* ----------
*   Include this header for the functions of a re_std::valarray, part of
* re_std's <valarray>.
*
*     re_std::valarray<double> x(0.5, 4u);
*
*     (re_std::sin(x) * re_std::sin(x)) + (re_std::cos(x) * re_std::cos(x));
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
* path:      /include/re_std/cpp/valarray/transcendentals.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
2.  OF ONE ARRAY
    ------------
3.  OF TWO OPERANDS
    ---------------
*/

#ifndef RE_STD_VALARRAY_TRANSCENDENTALS_HPP
#define RE_STD_VALARRAY_TRANSCENDENTALS_HPP 1

// re_std
#include "../../config.hpp"                    // RE_STD_* configuration
#include "./valarray_internal.hpp"             // valarray_map, valarray_zip
#include "./valarray.hpp"                      // valarray
#include "../cmath/absolute_value.hpp"         // abs, fabs
#include "../cmath/exponential.hpp"            // exp, log, log10
#include "../cmath/hyperbolic.hpp"             // cosh, sinh, tanh
#include "../cmath/power.hpp"                  // pow, sqrt
#include "../cmath/trigonometric.hpp"          // sin, cos, tan, their inverses
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "../type_traits/is_integral.hpp"      // is_integral


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

    // valarray_number_kind
    //   trait: 2 for a floating-point type, 1 for an integer one and 0 for
    // another. long long is an integer wherever the build has it.
    template<typename Type>
    struct valarray_number_kind
    {
        // value
        //   constant: the kind.
        static const int value = is_floating_point<Type>::value
                                     ? 2
                                     : (is_integral<Type>::value ? 1 : 0);
    };

#if RE_STD_HAS_LONG_LONG

    RE_STD_LONG_LONG_DIAG_PUSH

    // valarray_number_kind<long long>
    //   trait: 1, below C++11 too.
    template<>
    struct valarray_number_kind<long long>
    {
        // value
        //   constant: an integer.
        static const int value = 1;
    };

    // valarray_number_kind<unsigned long long>
    //   trait: 1, below C++11 too.
    template<>
    struct valarray_number_kind<unsigned long long>
    {
        // value
        //   constant: an integer.
        static const int value = 1;
    };

    RE_STD_LONG_LONG_DIAG_POP

#endif  // RE_STD_HAS_LONG_LONG

    // valarray_magnitude
    //   struct: abs of a class, by the class's own function.
    template<int Kind>
    struct valarray_magnitude
    {
        /**
         * @brief Finds a value's magnitude.
         *
         * @param[in] _value  the value.
         * @return the magnitude, in the value's type.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Type
        of(
            const Type& _value
        )
        {
            using re_std::abs;

            return static_cast<Type>(abs(_value));
        }
    };

    // valarray_magnitude<1>
    //   struct: abs of an integer. std's has no overload for one narrower than
    // int, nor for an unsigned one.
    template<>
    struct valarray_magnitude<1>
    {
        /**
         * @brief Finds an integer's magnitude.
         *
         * @param[in] _value  the integer.
         * @return the magnitude; undefined of the least int, as abs is.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR
        Type
        of(
            const Type& _value
        )
        {
            return (_value < Type()) ? static_cast<Type>(Type() - _value)
                                     : _value;
        }
    };

    // valarray_magnitude<2>
    //   struct: abs of a floating-point value.
    template<>
    struct valarray_magnitude<2>
    {
        /**
         * @brief Finds a floating-point value's magnitude.
         *
         * @param[in] _value  the value.
         * @return the magnitude.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR_CPP14
        Type
        of(
            const Type& _value
        )
        {
            return re_std::fabs(_value);
        }
    };

    // valarray_abs
    //   struct: abs, for the loops.
    struct valarray_abs
    {
        /**
         * @brief Applies abs to an element.
         *
         * @param[in] _value  the element.
         * @return its magnitude.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            return valarray_magnitude<valarray_number_kind<Type>::value>::of(
                       _value);
        }
    };

    // valarray_acos
    //   struct: acos, for the loops.
    struct valarray_acos
    {
        /**
         * @brief Applies acos to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::acos;

            return static_cast<Result>(acos(_value));
        }
    };

    // valarray_asin
    //   struct: asin, for the loops.
    struct valarray_asin
    {
        /**
         * @brief Applies asin to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::asin;

            return static_cast<Result>(asin(_value));
        }
    };

    // valarray_atan
    //   struct: atan, for the loops.
    struct valarray_atan
    {
        /**
         * @brief Applies atan to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::atan;

            return static_cast<Result>(atan(_value));
        }
    };

    // valarray_cos
    //   struct: cos, for the loops.
    struct valarray_cos
    {
        /**
         * @brief Applies cos to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::cos;

            return static_cast<Result>(cos(_value));
        }
    };

    // valarray_cosh
    //   struct: cosh, for the loops.
    struct valarray_cosh
    {
        /**
         * @brief Applies cosh to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::cosh;

            return static_cast<Result>(cosh(_value));
        }
    };

    // valarray_exp
    //   struct: exp, for the loops.
    struct valarray_exp
    {
        /**
         * @brief Applies exp to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::exp;

            return static_cast<Result>(exp(_value));
        }
    };

    // valarray_log
    //   struct: log, for the loops.
    struct valarray_log
    {
        /**
         * @brief Applies log to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::log;

            return static_cast<Result>(log(_value));
        }
    };

    // valarray_log10
    //   struct: log10, for the loops.
    struct valarray_log10
    {
        /**
         * @brief Applies log10 to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::log10;

            return static_cast<Result>(log10(_value));
        }
    };

    // valarray_sin
    //   struct: sin, for the loops.
    struct valarray_sin
    {
        /**
         * @brief Applies sin to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::sin;

            return static_cast<Result>(sin(_value));
        }
    };

    // valarray_sinh
    //   struct: sinh, for the loops.
    struct valarray_sinh
    {
        /**
         * @brief Applies sinh to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::sinh;

            return static_cast<Result>(sinh(_value));
        }
    };

    // valarray_sqrt
    //   struct: sqrt, for the loops.
    struct valarray_sqrt
    {
        /**
         * @brief Applies sqrt to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::sqrt;

            return static_cast<Result>(sqrt(_value));
        }
    };

    // valarray_tan
    //   struct: tan, for the loops.
    struct valarray_tan
    {
        /**
         * @brief Applies tan to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::tan;

            return static_cast<Result>(tan(_value));
        }
    };

    // valarray_tanh
    //   struct: tanh, for the loops.
    struct valarray_tanh
    {
        /**
         * @brief Applies tanh to an element.
         *
         * @param[in] _value  the element.
         * @return the result, in the element's type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _value
        )
        {
            using re_std::tanh;

            return static_cast<Result>(tanh(_value));
        }
    };

    // valarray_atan2
    //   struct: atan2, for the loops.
    struct valarray_atan2
    {
        /**
         * @brief Applies atan2 to two elements.
         *
         * @param[in] _left   the first argument.
         * @param[in] _right  the second.
         * @return the result, in the elements' type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            using re_std::atan2;

            return static_cast<Result>(atan2(_left, _right));
        }
    };

    // valarray_pow
    //   struct: pow, for the loops.
    struct valarray_pow
    {
        /**
         * @brief Applies pow to two elements.
         *
         * @param[in] _left   the first argument.
         * @param[in] _right  the second.
         * @return the result, in the elements' type.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR_CPP20
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            using re_std::pow;

            return static_cast<Result>(pow(_left, _right));
        }
    };

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Applies an operation to each element of a temporary, in place.
     *
     * @param[in,out] _values  the array.
     * @return the array.
     */
    template<typename Operation,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Type>
    valarray_map_over(
        valarray<Type>& _values
    )
    {
        const std::size_t count = _values.size();
        Type* const       to    = _values.begin();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Type>(to[i]);
        }

        return re_std::move(_values);
    }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

}  // internal


//==============================================================================
// 2.  OF ONE ARRAY
//==============================================================================

/**
 * @brief Finds the magnitude of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
abs(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_abs, Type>(_values);
}

/**
 * @brief Finds the arc cosine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
acos(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_acos, Type>(_values);
}

/**
 * @brief Finds the arc sine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
asin(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_asin, Type>(_values);
}

/**
 * @brief Finds the arc tangent of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
atan(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_atan, Type>(_values);
}

/**
 * @brief Finds the cosine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
cos(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_cos, Type>(_values);
}

/**
 * @brief Finds the hyperbolic cosine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
cosh(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_cosh, Type>(_values);
}

/**
 * @brief Raises e to the power of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
exp(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_exp, Type>(_values);
}

/**
 * @brief Finds the natural logarithm of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
log(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_log, Type>(_values);
}

/**
 * @brief Finds the logarithm to base 10 of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
log10(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_log10, Type>(_values);
}

/**
 * @brief Finds the sine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sin(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_sin, Type>(_values);
}

/**
 * @brief Finds the hyperbolic sine of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sinh(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_sinh, Type>(_values);
}

/**
 * @brief Finds the square root of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sqrt(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_sqrt, Type>(_values);
}

/**
 * @brief Finds the tangent of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
tan(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_tan, Type>(_values);
}

/**
 * @brief Finds the hyperbolic tangent of each element.
 *
 * @param[in] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
tanh(
    const valarray<Type>& _values
)
{
    return internal::valarray_map<internal::valarray_tanh, Type>(_values);
}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

/**
 * @brief Finds the magnitude of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
abs(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_abs>(_values);
}

/**
 * @brief Finds the arc cosine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
acos(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_acos>(_values);
}

/**
 * @brief Finds the arc sine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
asin(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_asin>(_values);
}

/**
 * @brief Finds the arc tangent of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
atan(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_atan>(_values);
}

/**
 * @brief Finds the cosine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
cos(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_cos>(_values);
}

/**
 * @brief Finds the hyperbolic cosine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
cosh(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_cosh>(_values);
}

/**
 * @brief Raises e to the power of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
exp(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_exp>(_values);
}

/**
 * @brief Finds the natural logarithm of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
log(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_log>(_values);
}

/**
 * @brief Finds the logarithm to base 10 of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
log10(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_log10>(_values);
}

/**
 * @brief Finds the sine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sin(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_sin>(_values);
}

/**
 * @brief Finds the hyperbolic sine of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sinh(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_sinh>(_values);
}

/**
 * @brief Finds the square root of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
sqrt(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_sqrt>(_values);
}

/**
 * @brief Finds the tangent of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
tan(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_tan>(_values);
}

/**
 * @brief Finds the hyperbolic tangent of each element of a temporary,
 *        in its memory.
 *
 * @param[in,out] _values  the array.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
tanh(
    valarray<Type>&& _values
)
{
    return internal::valarray_map_over<internal::valarray_tanh>(_values);
}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


//==============================================================================
// 3.  OF TWO OPERANDS
//==============================================================================

/**
 * @brief Finds the angle of each point, element by element of two arrays.
 *
 * @param[in] _left   the ordinates.
 * @param[in] _right  the abscissas.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
atan2(
    const valarray<Type>& _left,
    const valarray<Type>& _right
)
{
    return internal::valarray_zip<internal::valarray_atan2, Type>(
               _left, _right);
}

/**
 * @brief Finds the angle of each point, an array and a value.
 *
 * @param[in] _left   the ordinates.
 * @param[in] _right  the abscissa.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
atan2(
    const valarray<Type>&                      _left,
    const typename valarray<Type>::value_type& _right
)
{
    return internal::valarray_zip_right<internal::valarray_atan2, Type>(
               _left, _right);
}

/**
 * @brief Finds the angle of each point, a value and an array.
 *
 * @param[in] _left   the ordinate.
 * @param[in] _right  the abscissas.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
atan2(
    const typename valarray<Type>::value_type& _left,
    const valarray<Type>&                      _right
)
{
    return internal::valarray_zip_left<internal::valarray_atan2, Type>(
               _left, _right);
}

/**
 * @brief Raises to a power, element by element of two arrays.
 *
 * @param[in] _left   the bases.
 * @param[in] _right  the exponents.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
pow(
    const valarray<Type>& _left,
    const valarray<Type>& _right
)
{
    return internal::valarray_zip<internal::valarray_pow, Type>(_left, _right);
}

/**
 * @brief Raises to a power, an array and a value.
 *
 * @param[in] _left   the bases.
 * @param[in] _right  the exponent.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
pow(
    const valarray<Type>&                      _left,
    const typename valarray<Type>::value_type& _right
)
{
    return internal::valarray_zip_right<internal::valarray_pow, Type>(
               _left, _right);
}

/**
 * @brief Raises to a power, a value and an array.
 *
 * @param[in] _left   the base.
 * @param[in] _right  the exponents.
 * @return an array of the results.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
valarray<Type>
pow(
    const typename valarray<Type>::value_type& _left,
    const valarray<Type>&                      _right
)
{
    return internal::valarray_zip_left<internal::valarray_pow, Type>(
               _left, _right);
}

}  // re_std


#endif  // RE_STD_VALARRAY_TRANSCENDENTALS_HPP
