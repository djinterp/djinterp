/*******************************************************************************
* re_std [valarray]                                       valarray_operators.hpp
*
* The operators of two operands, for valarray:
*   Element by element, of two arrays or of an array and a value on either side.
* The ten of arithmetic and of bits give an array of the same type; the two of
* logic and the six comparisons give an array of bool.
*
*   THEY ARE FRIENDS, NOT TEMPLATES, so that an operand converts: v * 2 works
* for a valarray<double>, where a template would find the int and the double at
* odds. Being friends, they are found by their operands alone.
*
*   WHAT THEY GIVE IS AN ARRAY. The standard lets a library give something else
* that stands for the sum still to be made, and libstdc++ and libc++ do; it
* refers to its operands, so that auto sum = a + b goes bad if one of them does.
* Here a sum is an array, and may be kept.
*
*   && AND || LOOK AT BOTH OPERANDS, as an operator of a program's own must.
*
* HOW TO USE
* ----------
*   Not included directly: valarray.hpp includes it, part of re_std's
* <valarray>.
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
* path:      /include/re_std/cpp/valarray/valarray_operators.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ARITHMETIC AND BITS
    -------------------
2.  LOGIC
    -----
3.  COMPARISON
    ----------
*/

#ifndef RE_STD_VALARRAY_OPERATORS_HPP
#define RE_STD_VALARRAY_OPERATORS_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./valarray_internal.hpp"  // valarray_combine, valarray_zip


namespace re_std
{

namespace internal
{

    // valarray_answer
    //   trait: what a comparison of two valarray<Type> gives: valarray<bool>,
    // by a name that waits for Type, as the class is not whole yet here.
    template<typename Type>
    struct valarray_answer
    {
        // type
        //   type: the array of answers.
        typedef valarray<bool> type;
    };

    // valarray_operators
    //   class: a base of valarray<Type>, for its operators' sake alone.
    template<typename Type>
    class valarray_operators
    {


//==============================================================================
// 1.  ARITHMETIC AND BITS
//==============================================================================

        /**
         * @brief Applies * to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator*(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_multiplies>(_left, _right);
        }

        /**
         * @brief Applies * to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator*(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_multiplies>(_left, _right);
        }

        /**
         * @brief Applies * to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator*(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_multiplies>(_left, _right);
        }

        /**
         * @brief Applies / to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator/(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_divides>(_left, _right);
        }

        /**
         * @brief Applies / to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator/(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_divides>(_left, _right);
        }

        /**
         * @brief Applies / to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator/(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_divides>(_left, _right);
        }

        /**
         * @brief Applies % to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator%(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_modulus>(_left, _right);
        }

        /**
         * @brief Applies % to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator%(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_modulus>(_left, _right);
        }

        /**
         * @brief Applies % to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator%(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_modulus>(_left, _right);
        }

        /**
         * @brief Applies + to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator+(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_plus>(_left, _right);
        }

        /**
         * @brief Applies + to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator+(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_plus>(_left, _right);
        }

        /**
         * @brief Applies + to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator+(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_plus>(_left, _right);
        }

        /**
         * @brief Applies - to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator-(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_minus>(_left, _right);
        }

        /**
         * @brief Applies - to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator-(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_minus>(_left, _right);
        }

        /**
         * @brief Applies - to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator-(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_minus>(_left, _right);
        }

        /**
         * @brief Applies ^ to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator^(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_bit_xor>(_left, _right);
        }

        /**
         * @brief Applies ^ to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator^(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_bit_xor>(_left, _right);
        }

        /**
         * @brief Applies ^ to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator^(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_bit_xor>(_left, _right);
        }

        /**
         * @brief Applies & to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator&(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_bit_and>(_left, _right);
        }

        /**
         * @brief Applies & to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator&(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_bit_and>(_left, _right);
        }

        /**
         * @brief Applies & to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator&(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_bit_and>(_left, _right);
        }

        /**
         * @brief Applies | to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator|(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_bit_or>(_left, _right);
        }

        /**
         * @brief Applies | to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator|(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_bit_or>(_left, _right);
        }

        /**
         * @brief Applies | to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator|(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_bit_or>(_left, _right);
        }

        /**
         * @brief Applies << to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator<<(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_shift_left>(_left, _right);
        }

        /**
         * @brief Applies << to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator<<(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_shift_left>(_left, _right);
        }

        /**
         * @brief Applies << to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator<<(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_shift_left>(_left, _right);
        }

        /**
         * @brief Applies >> to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator>>(
            valarray_operand<Type> _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine<valarray_shift_right>(_left, _right);
        }

        /**
         * @brief Applies >> to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator>>(
            valarray_operand<Type> _left,
            const Type&            _right
        )
        {
            return valarray_combine_right<valarray_shift_right>(_left, _right);
        }

        /**
         * @brief Applies >> to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        valarray<Type>
        operator>>(
            const Type&            _left,
            valarray_operand<Type> _right
        )
        {
            return valarray_combine_left<valarray_shift_right>(_left, _right);
        }


//==============================================================================
// 2.  LOGIC
//==============================================================================

        /**
         * @brief Applies && to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator&&(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_logical_and, bool>(_left, _right);
        }

        /**
         * @brief Applies && to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator&&(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_logical_and, bool>(
                _left, _right);
        }

        /**
         * @brief Applies && to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator&&(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_logical_and, bool>(_left, _right);
        }

        /**
         * @brief Applies || to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator||(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_logical_or, bool>(_left, _right);
        }

        /**
         * @brief Applies || to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator||(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_logical_or, bool>(_left, _right);
        }

        /**
         * @brief Applies || to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator||(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_logical_or, bool>(_left, _right);
        }


//==============================================================================
// 3.  COMPARISON
//==============================================================================

        /**
         * @brief Applies == to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator==(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_equal_to, bool>(_left, _right);
        }

        /**
         * @brief Applies == to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator==(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_equal_to, bool>(_left, _right);
        }

        /**
         * @brief Applies == to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator==(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_equal_to, bool>(_left, _right);
        }

        /**
         * @brief Applies != to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator!=(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_not_equal_to, bool>(_left, _right);
        }

        /**
         * @brief Applies != to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator!=(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_not_equal_to, bool>(
                _left, _right);
        }

        /**
         * @brief Applies != to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator!=(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_not_equal_to, bool>(
                _left, _right);
        }

        /**
         * @brief Applies < to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_less, bool>(_left, _right);
        }

        /**
         * @brief Applies < to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_less, bool>(_left, _right);
        }

        /**
         * @brief Applies < to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_less, bool>(_left, _right);
        }

        /**
         * @brief Applies > to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_greater, bool>(_left, _right);
        }

        /**
         * @brief Applies > to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_greater, bool>(_left, _right);
        }

        /**
         * @brief Applies > to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_greater, bool>(_left, _right);
        }

        /**
         * @brief Applies <= to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<=(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_less_equal, bool>(_left, _right);
        }

        /**
         * @brief Applies <= to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<=(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_less_equal, bool>(_left, _right);
        }

        /**
         * @brief Applies <= to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator<=(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_less_equal, bool>(_left, _right);
        }

        /**
         * @brief Applies >= to two arrays, element by element.
         *
         * @param[in] _left   the left array.
         * @param[in] _right  the right array, as long.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>=(
            const valarray<Type>& _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip<valarray_greater_equal, bool>(_left, _right);
        }

        /**
         * @brief Applies >= to an array's elements and a value.
         *
         * @param[in] _left   the array.
         * @param[in] _right  the value.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>=(
            const valarray<Type>& _left,
            const Type&           _right
        )
        {
            return valarray_zip_right<valarray_greater_equal, bool>(
                _left, _right);
        }

        /**
         * @brief Applies >= to a value and an array's elements.
         *
         * @param[in] _left   the value.
         * @param[in] _right  the array.
         * @return an array of the results.
         */
        friend RE_STD_CONSTEXPR_CPP20
        typename valarray_answer<Type>::type
        operator>=(
            const Type&           _left,
            const valarray<Type>& _right
        )
        {
            return valarray_zip_left<valarray_greater_equal, bool>(
                _left, _right);
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_VALARRAY_OPERATORS_HPP
