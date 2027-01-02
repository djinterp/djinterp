/*******************************************************************************
* re_std [valarray]                                        valarray_internal.hpp
*
* What the headers of <valarray> share:
*   The memory an array owns, one struct for each operator, the loops that carry
* one over whole arrays, and the base of the four classes that name a part of
* an array.
*
*   A TEMPORARY'S MEMORY IS USED AGAIN. An operator takes its arrays as a
* valarray_operand, which knows from C++11 whether it was made from a temporary.
* The result is then written over it, so that a * b + c allocates once, and
* std::move(a) + b not at all.
*
*   AN ELEMENT IS READ BEFORE IT CAN CHANGE. v *= v[0] multiplies each element
* by what v[0] was, and an assignment between two parts of one array goes by way
* of a copy. The standard leaves the second undefined.
*
* HOW TO USE
* ----------
*   Not included directly: the headers of re_std's <valarray> include it.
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
* path:      /include/re_std/cpp/valarray/valarray_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMES DECLARED AHEAD
    --------------------
2.  MEMORY
    ------
3.  OPERATIONS
    ----------
4.  OPERANDS
    --------
5.  LOOPS OVER WHOLE ARRAYS
    -----------------------
6.  PARTS OF AN ARRAY
    -----------------
*/

#ifndef RE_STD_VALARRAY_INTERNAL_HPP
#define RE_STD_VALARRAY_INTERNAL_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "../utility/move.hpp"  // move


namespace re_std
{


//==============================================================================
// 1.  NAMES DECLARED AHEAD
//==============================================================================

// valarray
//   class: an array of numbers, in valarray.hpp.
template<typename Type>
class valarray;

// slice_array
//   class: the elements a slice names, in slice_array.hpp.
template<typename Type>
class slice_array;

// gslice_array
//   class: the elements a gslice names, in gslice_array.hpp.
template<typename Type>
class gslice_array;

// mask_array
//   class: the elements a mask names, in mask_array.hpp.
template<typename Type>
class mask_array;

// indirect_array
//   class: the elements a list of indices names, in indirect_array.hpp.
template<typename Type>
class indirect_array;

// gslice
//   class: which elements, in several dimensions, in gslice.hpp.
class gslice;

namespace internal
{


//==============================================================================
// 2.  MEMORY
//==============================================================================

    // valarray_unset
    //   struct: asks a constructor for elements that are not set yet.
    struct valarray_unset
    {};

    // valarray_memory
    //   class: owns an array of new's, or none for a length of 0. A base of
    // what fills it, so that it is freed should the filling throw.
    template<typename Type>
    class valarray_memory
    {
    public:
        /**
         * @brief Allocates elements as new does: a number's are not set.
         *
         * @param[in] _size  how many.
         */
        explicit RE_STD_CONSTEXPR_CPP20
        valarray_memory(
            std::size_t _size
        )
            : m_data((_size == 0u) ? RE_STD_NULLPTR : new Type[_size]),
              m_size(_size)
        {}

        /**
         * @brief Frees the elements.
         */
        RE_STD_CONSTEXPR_CPP20
        ~valarray_memory()
        {
            delete[] m_data;
        }

        // the elements, and how many
        Type*       m_data;
        std::size_t m_size;

    private:
        RE_STD_DELETED_FN(valarray_memory(const valarray_memory&))
        RE_STD_DELETED_FN(valarray_memory& operator=(const valarray_memory&))
    };

    // valarray_storage
    //   class: a valarray's elements, and the indices of a part of one.
    template<typename Type>
    class valarray_storage
        : private valarray_memory<Type>
    {
        typedef valarray_memory<Type> memory;

    public:
        /**
         * @brief Allocates elements as new does: a number's are not set.
         *
         * @param[in] _size  how many.
         */
        explicit RE_STD_CONSTEXPR_CPP20
        valarray_storage(
            std::size_t _size
        )
            : memory(_size)
        {}

        /**
         * @brief Copies another's elements.
         *
         * @param[in] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_storage(
            const valarray_storage& _other
        )
            : memory(_other.m_size)
        {
            for (std::size_t i = 0u; i < _other.m_size; ++i)
            {
                memory::m_data[i] = _other.m_data[i];
            }
        }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

        /**
         * @brief Takes another's elements, and leaves it none.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_storage(
            valarray_storage&& _other
        ) RE_STD_NOEXCEPT
            : memory(0u)
        {
            swap(_other);
        }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

        /**
         * @brief Takes the elements of a copy.
         *
         * @param[in] _other  the copy.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_storage&
        operator=(
            valarray_storage _other
        ) RE_STD_NOEXCEPT
        {
            swap(_other);

            return *this;
        }

        /**
         * @brief Exchanges two's elements.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            valarray_storage& _other
        ) RE_STD_NOEXCEPT
        {
            Type* const       data = memory::m_data;
            const std::size_t size = memory::m_size;

            memory::m_data = _other.m_data;
            memory::m_size = _other.m_size;
            _other.m_data  = data;
            _other.m_size  = size;

            return;
        }

        /**
         * @brief Finds the first element.
         *
         * @return a pointer to it; null if there is none.
         */
        RE_STD_CONSTEXPR_CPP20
        Type*
        data() const RE_STD_NOEXCEPT
        {
            return memory::m_data;
        }

        /**
         * @brief Counts the elements.
         *
         * @return how many.
         */
        RE_STD_CONSTEXPR_CPP20
        std::size_t
        size() const RE_STD_NOEXCEPT
        {
            return memory::m_size;
        }
    };


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

    // valarray_multiplies
    //   struct: a * b, for the loops below.
    struct valarray_multiplies
    {
        /**
         * @brief Applies * to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left * _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left * _right);
        }
    };

    // valarray_divides
    //   struct: a / b, for the loops below.
    struct valarray_divides
    {
        /**
         * @brief Applies / to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left / _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left / _right);
        }
    };

    // valarray_modulus
    //   struct: a % b, for the loops below.
    struct valarray_modulus
    {
        /**
         * @brief Applies % to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left % _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left % _right);
        }
    };

    // valarray_plus
    //   struct: a + b, for the loops below.
    struct valarray_plus
    {
        /**
         * @brief Applies + to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left + _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left + _right);
        }
    };

    // valarray_minus
    //   struct: a - b, for the loops below.
    struct valarray_minus
    {
        /**
         * @brief Applies - to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left - _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left - _right);
        }
    };

    // valarray_bit_xor
    //   struct: a ^ b, for the loops below.
    struct valarray_bit_xor
    {
        /**
         * @brief Applies ^ to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left ^ _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left ^ _right);
        }
    };

    // valarray_bit_and
    //   struct: a & b, for the loops below.
    struct valarray_bit_and
    {
        /**
         * @brief Applies & to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left & _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left & _right);
        }
    };

    // valarray_bit_or
    //   struct: a | b, for the loops below.
    struct valarray_bit_or
    {
        /**
         * @brief Applies | to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left | _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left | _right);
        }
    };

    // valarray_shift_left
    //   struct: a << b, for the loops below.
    struct valarray_shift_left
    {
        /**
         * @brief Applies << to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left << _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left << _right);
        }
    };

    // valarray_shift_right
    //   struct: a >> b, for the loops below.
    struct valarray_shift_right
    {
        /**
         * @brief Applies >> to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left >> _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left >> _right);
        }
    };

    // valarray_logical_and
    //   struct: a && b, for the loops below.
    struct valarray_logical_and
    {
        /**
         * @brief Applies && to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left && _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left && _right);
        }
    };

    // valarray_logical_or
    //   struct: a || b, for the loops below.
    struct valarray_logical_or
    {
        /**
         * @brief Applies || to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left || _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left || _right);
        }
    };

    // valarray_equal_to
    //   struct: a == b, for the loops below.
    struct valarray_equal_to
    {
        /**
         * @brief Applies == to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left == _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left == _right);
        }
    };

    // valarray_not_equal_to
    //   struct: a != b, for the loops below.
    struct valarray_not_equal_to
    {
        /**
         * @brief Applies != to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left != _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left != _right);
        }
    };

    // valarray_less
    //   struct: a < b, for the loops below.
    struct valarray_less
    {
        /**
         * @brief Applies < to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left < _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left < _right);
        }
    };

    // valarray_greater
    //   struct: a > b, for the loops below.
    struct valarray_greater
    {
        /**
         * @brief Applies > to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left > _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left > _right);
        }
    };

    // valarray_less_equal
    //   struct: a <= b, for the loops below.
    struct valarray_less_equal
    {
        /**
         * @brief Applies <= to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left <= _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left <= _right);
        }
    };

    // valarray_greater_equal
    //   struct: a >= b, for the loops below.
    struct valarray_greater_equal
    {
        /**
         * @brief Applies >= to two elements.
         *
         * @param[in] _left   the left one.
         * @param[in] _right  the right one.
         * @return _left >= _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _left,
            const Type& _right
        )
        {
            return static_cast<Result>(_left >= _right);
        }
    };

    // valarray_assigns
    //   struct: b in place of a, so that an assignment is one more operation.
    struct valarray_assigns
    {
        /**
         * @brief Gives the right one of two elements.
         *
         * @param[in] _right  the right one.
         * @return _right.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        const Type&
        apply(
            const Type&,
            const Type& _right
        )
        {
            return _right;
        }
    };

    // valarray_identity
    //   struct: +a, for the loops below.
    struct valarray_identity
    {
        /**
         * @brief Applies + to an element.
         *
         * @param[in] _value  the element.
         * @return +_value.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _value
        )
        {
            return static_cast<Result>(+_value);
        }
    };

    // valarray_negate
    //   struct: -a, for the loops below.
    struct valarray_negate
    {
        /**
         * @brief Applies - to an element.
         *
         * @param[in] _value  the element.
         * @return -_value.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _value
        )
        {
            return static_cast<Result>(-_value);
        }
    };

    // valarray_bit_not
    //   struct: ~a, for the loops below.
    struct valarray_bit_not
    {
        /**
         * @brief Applies ~ to an element.
         *
         * @param[in] _value  the element.
         * @return ~_value.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _value
        )
        {
            return static_cast<Result>(~_value);
        }
    };

    // valarray_logical_not
    //   struct: !a, for the loops below.
    struct valarray_logical_not
    {
        /**
         * @brief Applies ! to an element.
         *
         * @param[in] _value  the element.
         * @return !_value.
         */
        template<typename Result,
                 typename Type>
        static RE_STD_CONSTEXPR
        Result
        apply(
            const Type& _value
        )
        {
            return static_cast<Result>(!_value);
        }
    };


//==============================================================================
// 4.  OPERANDS
//==============================================================================

    // valarray_operand
    //   class: an array an operator is given, and whether it is a temporary,
    // whose memory the result may take.
    template<typename Type>
    class valarray_operand
    {
    public:
        /**
         * @brief Refers to an array to read.
         *
         * @param[in] _values  the array.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_operand(
            const valarray<Type>& _values
        )
            : m_values(&_values),
              m_temporary(RE_STD_NULLPTR)
        {}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

        /**
         * @brief Refers to an array to write the result over.
         *
         * @param[in,out] _values  the array.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_operand(
            valarray<Type>&& _values
        )
            : m_values(&_values),
              m_temporary(&_values)
        {}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

        /**
         * @brief Finds the array.
         *
         * @return the array.
         */
        RE_STD_CONSTEXPR_CPP20
        const valarray<Type>&
        values() const
        {
            return *m_values;
        }

        /**
         * @brief Finds the array if it may be written over.
         *
         * @return a pointer to it, or null.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray<Type>*
        temporary() const
        {
            return m_temporary;
        }

    private:
        const valarray<Type>* m_values;
        valarray<Type>*       m_temporary;
    };


//==============================================================================
// 5.  LOOPS OVER WHOLE ARRAYS
//==============================================================================

    /**
     * @brief Applies an operation to each element of an array.
     *
     * @param[in] _values  the array.
     * @return the results, a new array.
     */
    template<typename Operation,
             typename Result,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Result>
    valarray_map(
        const valarray<Type>& _values
    )
    {
        const std::size_t count = _values.size();
        valarray<Result>  result(valarray_unset(), count);
        Result* const     to    = result.begin();
        const Type* const from  = _values.begin();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Result>(from[i]);
        }

        return result;
    }

    /**
     * @brief Applies an operation to each two elements of two arrays.
     *
     * @param[in] _left   the left array, whose length the result has.
     * @param[in] _right  the right array, no shorter.
     * @return the results, a new array.
     */
    template<typename Operation,
             typename Result,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Result>
    valarray_zip(
        const valarray<Type>& _left,
        const valarray<Type>& _right
    )
    {
        const std::size_t count = _left.size();
        valarray<Result>  result(valarray_unset(), count);
        Result* const     to    = result.begin();
        const Type* const left  = _left.begin();
        const Type* const right = _right.begin();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Result>(left[i], right[i]);
        }

        return result;
    }

    /**
     * @brief Applies an operation to each element of an array and a value.
     *
     * @param[in] _left   the array.
     * @param[in] _right  the value.
     * @return the results, a new array.
     */
    template<typename Operation,
             typename Result,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Result>
    valarray_zip_right(
        const valarray<Type>& _left,
        const Type&           _right
    )
    {
        const std::size_t count = _left.size();
        valarray<Result>  result(valarray_unset(), count);
        Result* const     to    = result.begin();
        const Type* const left  = _left.begin();
        const Type        right = _right;

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Result>(left[i], right);
        }

        return result;
    }

    /**
     * @brief Applies an operation to a value and each element of an array.
     *
     * @param[in] _left   the value.
     * @param[in] _right  the array.
     * @return the results, a new array.
     */
    template<typename Operation,
             typename Result,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Result>
    valarray_zip_left(
        const Type&           _left,
        const valarray<Type>& _right
    )
    {
        const std::size_t count = _right.size();
        valarray<Result>  result(valarray_unset(), count);
        Result* const     to    = result.begin();
        const Type        left  = _left;
        const Type* const right = _right.begin();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Result>(left, right[i]);
        }

        return result;
    }

    /**
     * @brief Applies an operation to two arrays, the result in the array's own
     *        type and in a temporary's memory if one of the two is.
     *
     * @param[in] _left   the left array.
     * @param[in] _right  the right array.
     * @return the results.
     */
    template<typename Operation,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Type>
    valarray_combine(
        valarray_operand<Type> _left,
        valarray_operand<Type> _right
    )
    {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        valarray<Type>* const memory =
            (_left.temporary() != nullptr) ? _left.temporary()
                                           : _right.temporary();

        if (memory != nullptr)
        {
            const std::size_t count = memory->size();
            Type* const       to    = memory->begin();
            const Type* const left  = _left.values().begin();
            const Type* const right = _right.values().begin();

            for (std::size_t i = 0u; i < count; ++i)
            {
                to[i] = Operation::template apply<Type>(left[i], right[i]);
            }

            return re_std::move(*memory);
        }
#endif

        return valarray_zip<Operation, Type>(_left.values(), _right.values());
    }

    /**
     * @brief Applies an operation to an array and a value, the result in the
     *        array's memory if it is a temporary.
     *
     * @param[in] _left   the array.
     * @param[in] _right  the value.
     * @return the results.
     */
    template<typename Operation,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Type>
    valarray_combine_right(
        valarray_operand<Type> _left,
        const Type&            _right
    )
    {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        if (_left.temporary() != nullptr)
        {
            const std::size_t count = _left.temporary()->size();
            Type* const       to    = _left.temporary()->begin();
            const Type        right = _right;

            for (std::size_t i = 0u; i < count; ++i)
            {
                to[i] = Operation::template apply<Type>(to[i], right);
            }

            return re_std::move(*_left.temporary());
        }
#endif

        return valarray_zip_right<Operation, Type>(_left.values(), _right);
    }

    /**
     * @brief Applies an operation to a value and an array, the result in the
     *        array's memory if it is a temporary.
     *
     * @param[in] _left   the value.
     * @param[in] _right  the array.
     * @return the results.
     */
    template<typename Operation,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    valarray<Type>
    valarray_combine_left(
        const Type&            _left,
        valarray_operand<Type> _right
    )
    {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        if (_right.temporary() != nullptr)
        {
            const std::size_t count = _right.temporary()->size();
            Type* const       to    = _right.temporary()->begin();
            const Type        left  = _left;

            for (std::size_t i = 0u; i < count; ++i)
            {
                to[i] = Operation::template apply<Type>(left, to[i]);
            }

            return re_std::move(*_right.temporary());
        }
#endif

        return valarray_zip_left<Operation, Type>(_left, _right.values());
    }


//==============================================================================
// 6.  PARTS OF AN ARRAY
//==============================================================================

    // valarray_access
    //   struct: reads what the four classes that name a part of an array keep
    // to themselves.
    struct valarray_access
    {
        /**
         * @brief Counts a part's elements.
         *
         * @param[in] _part  the part.
         * @return how many.
         */
        template<typename Part>
        static RE_STD_CONSTEXPR_CPP20
        std::size_t
        count(
            const Part& _part
        )
        {
            return _part.count();
        }

        /**
         * @brief Finds an element of a part.
         *
         * @param[in] _part   the part.
         * @param[in] _index  which, from 0.
         * @return the element, of the array itself.
         */
        template<typename Part>
        static RE_STD_CONSTEXPR_CPP20
        typename Part::value_type&
        element(
            const Part& _part,
            std::size_t _index
        )
        {
            return _part.element(_index);
        }

        /**
         * @brief Finds the array a part is of.
         *
         * @param[in] _part  the part.
         * @return the array's first element.
         */
        template<typename Part>
        static RE_STD_CONSTEXPR_CPP20
        const typename Part::value_type*
        array(
            const Part& _part
        )
        {
            return _part.m_data;
        }
    };

    // valarray_part
    //   class: what the four classes that name a part of an array share: the
    // compound assignments, which change the array itself. Part is the class.
    template<typename Part,
             typename Type>
    class valarray_part
    {
    public:
        // value_type
        //   type: the type of an element.
        typedef Type value_type;

        /**
         * @brief Applies * to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator*=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_multiplies>(_values);

            return;
        }

        /**
         * @brief Applies / to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator/=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_divides>(_values);

            return;
        }

        /**
         * @brief Applies % to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator%=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_modulus>(_values);

            return;
        }

        /**
         * @brief Applies + to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator+=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_plus>(_values);

            return;
        }

        /**
         * @brief Applies - to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator-=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_minus>(_values);

            return;
        }

        /**
         * @brief Applies ^ to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator^=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_bit_xor>(_values);

            return;
        }

        /**
         * @brief Applies & to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator&=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_bit_and>(_values);

            return;
        }

        /**
         * @brief Applies | to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator|=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_bit_or>(_values);

            return;
        }

        /**
         * @brief Applies << to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator<<=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_shift_left>(_values);

            return;
        }

        /**
         * @brief Applies >> to each element named and an array's.
         *
         * @param[in] _values  the array, one element for each named.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator>>=(
            const valarray<Type>& _values
        ) const
        {
            update<valarray_shift_right>(_values);

            return;
        }

    protected:
        /**
         * @brief Applies an operation to each element named and an array's.
         *
         * @param[in] _values  the array.
         */
        template<typename Operation>
        RE_STD_CONSTEXPR_CPP20
        void
        update(
            const valarray<Type>& _values
        ) const
        {
            const Part& part = static_cast<const Part&>(*this);

            if (_values.begin() == valarray_access::array(part))
            {
                // the array itself: a copy, as its elements are to change
                update_from<Operation>(valarray<Type>(_values));
            }
            else
            {
                update_from<Operation>(_values);
            }

            return;
        }

        /**
         * @brief Assigns the elements another part names.
         *
         * @param[in] _other  the other part.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        copy(
            const Part& _other
        ) const
        {
            const Part& part = static_cast<const Part&>(*this);

            if (valarray_access::array(_other) == valarray_access::array(part))
            {
                // of one array: a copy, as the two may overlap
                update_from<valarray_assigns>(valarray<Type>(_other));
            }
            else
            {
                const std::size_t count = valarray_access::count(part);

                for (std::size_t i = 0u; i < count; ++i)
                {
                    valarray_access::element(part, i) =
                        valarray_access::element(_other, i);
                }
            }

            return;
        }

        /**
         * @brief Assigns one value to each element named.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        fill(
            const Type& _value
        ) const
        {
            const Part&       part  = static_cast<const Part&>(*this);
            const std::size_t count = valarray_access::count(part);
            const Type        value = _value;

            for (std::size_t i = 0u; i < count; ++i)
            {
                valarray_access::element(part, i) = value;
            }

            return;
        }

    private:
        /**
         * @brief Applies an operation to each element named and those of
         *        another array.
         *
         * @param[in] _values  the other array.
         */
        template<typename Operation>
        RE_STD_CONSTEXPR_CPP20
        void
        update_from(
            const valarray<Type>& _values
        ) const
        {
            const Part&       part  = static_cast<const Part&>(*this);
            const std::size_t count = valarray_access::count(part);
            const Type* const from  = _values.begin();

            for (std::size_t i = 0u; i < count; ++i)
            {
                Type& to = valarray_access::element(part, i);

                to = Operation::template apply<Type>(to, from[i]);
            }

            return;
        }
    };

    // valarray_listed_part
    //   class: a part whose elements are named one by one, by a list of
    // indices it owns.
    template<typename Part,
             typename Type>
    class valarray_listed_part
        : public valarray_part<Part, Type>
    {
        friend struct valarray_access;

    protected:
        /**
         * @brief Names elements of an array, by indices still to be set.
         *
         * @param[in] _data   the array's first element.
         * @param[in] _count  how many are named.
         */
        RE_STD_CONSTEXPR_CPP20
        valarray_listed_part(
            Type*       _data,
            std::size_t _count
        )
            : m_data(_data),
              m_index(_count)
        {}

        /**
         * @brief Finds the indices, to set them.
         *
         * @return the first.
         */
        RE_STD_CONSTEXPR_CPP20
        std::size_t*
        index() const RE_STD_NOEXCEPT
        {
            return m_index.data();
        }

    private:
        // the array's first element, and which of its elements are named
        Type*                         m_data;
        valarray_storage<std::size_t> m_index;

        /**
         * @brief Counts the elements named.
         *
         * @return how many.
         */
        RE_STD_CONSTEXPR_CPP20
        std::size_t
        count() const
        {
            return m_index.size();
        }

        /**
         * @brief Finds an element named.
         *
         * @param[in] _index  which, from 0.
         * @return the element.
         */
        RE_STD_CONSTEXPR_CPP20
        Type&
        element(
            std::size_t _index
        ) const
        {
            return m_data[m_index.data()[_index]];
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_VALARRAY_INTERNAL_HPP
