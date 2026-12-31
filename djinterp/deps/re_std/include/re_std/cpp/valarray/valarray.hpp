/*******************************************************************************
* re_std [valarray]                                                 valarray.hpp
*
* The class template valarray:
*   An array of numbers whose operators work on all of it at once, and whose
* length may change. It is re_std's own class at every level, so std::valarray
* is a different type.
*
*   ANY PART OF ONE MAY BE NAMED, by a slice, a gslice, a mask of bool or a list
* of indices in the brackets. Of an array that may change the part is in place,
* and assigning to it changes the array; of a const one it is a copy.
*
*   A TWO-OPERAND COMPOUND NEEDS EQUAL LENGTHS, v *= w and the like, and the
* operators do too; it is undefined otherwise. An assignment does not: v = w
* gives v the length of w, C++11's rule, here at every level.
*
*   THREE THINGS CAME LATER IN std AND ARE HERE AT EVERY LEVEL: that rule;
* begin() and end(), which are members from C++26 and were functions from C++11;
* and valarray(const Type*, size_t) with a length of 0. Everything is constexpr
* from C++20, which std's never is.
*
*   IT IS SAFE TO KEEP WHAT AN OPERATOR GIVES: valarray_operators.hpp says why.
*
*   Type IS A NUMBER'S, or a class with a default value, a copy and the
* operators used, as std asks. Elements are made by new Type[size], so with
* their default value, and then assigned.
*
* HOW TO USE
* ----------
*   Include this header for re_std::valarray<Type>, its operators, and the parts
* a slice, a mask or a list of indices names. For a gslice include gslice.hpp,
* and for sin(v) and its kin transcendentals.hpp, part of re_std's <valarray>.
*
*     re_std::valarray<double> v(1.0, 8u);     // eight ones
*
*     v[re_std::slice(0u, 4u, 2u)] = 3.0;      // every other one
*     v = (v * v) + 1.0;                       // 10, 2, 10, 2 ...
*     v[v > 5.0] = 9.0;                        // 9, 2, 9, 2 ...
*     v.sum();                                 // 44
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
* path:      /include/re_std/cpp/valarray/valarray.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALARRAY
    --------
2.  DEDUCTION
    ---------
*/

#ifndef RE_STD_VALARRAY_HPP
#define RE_STD_VALARRAY_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"           // RE_STD_* configuration
#include "./valarray_internal.hpp"    // valarray_storage, valarray_map
#include "./valarray_operators.hpp"   // the operators of two operands
#include "./slice.hpp"                // slice
#include "./slice_array.hpp"          // slice_array
#include "./gslice_array.hpp"         // gslice_array
#include "./mask_array.hpp"           // mask_array
#include "./indirect_array.hpp"       // indirect_array
#include "../utility/move.hpp"        // move
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../initializer_list/initializer_list.hpp"  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  VALARRAY
//==============================================================================

// valarray
//   class: an array of numbers, its elements of type Type.
template<typename Type>
class valarray
    : public internal::valarray_operators<Type>
{
    // the elements
    internal::valarray_storage<Type> m_elements;

public:
    // value_type
    //   type: the type of an element.
    typedef Type value_type;

    // iterator
    //   type: what begin() and end() give: a pointer.
    typedef Type* iterator;

    // const_iterator
    //   type: what begin() and end() of a const array give: a pointer.
    typedef const Type* const_iterator;

    // -----------------------------------------------------------------------
    // construction
    // -----------------------------------------------------------------------

    /**
     * @brief Makes an array of no elements.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray()
        : m_elements(0u)
    {}

    /**
     * @brief Makes an array of zeros, or of whatever Type() is.
     *
     * @param[in] _size  how many.
     */
    explicit RE_STD_CONSTEXPR_CPP20
    valarray(
        std::size_t _size
    )
        : m_elements(_size)
    {
        set_all(Type());
    }

    /**
     * @brief Makes an array of one value.
     *
     * @param[in] _value  the value.
     * @param[in] _size   how many. After the value, unlike a container's.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const Type& _value,
        std::size_t _size
    )
        : m_elements(_size)
    {
        set_all(_value);
    }

    /**
     * @brief Makes an array of elements copied from elsewhere.
     *
     * @param[in] _values  the first.
     * @param[in] _size    how many.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const Type* _values,
        std::size_t _size
    )
        : m_elements(_size)
    {
        set_each(_values);
    }

    /**
     * @brief Copies an array.
     *
     * @param[in] _other  the other array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const valarray& _other
    )
        : internal::valarray_operators<Type>(),
          m_elements(_other.m_elements)
    {}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Takes another array's elements, and leaves it none.
     *
     * @param[in,out] _other  the other array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        valarray&& _other
    ) RE_STD_NOEXCEPT
        : internal::valarray_operators<Type>(),
          m_elements(re_std::move(_other.m_elements))
    {}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Copies the elements a slice names.
     *
     * @param[in] _part  the part of another array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const slice_array<Type>& _part
    )
        : m_elements(internal::valarray_access::count(_part))
    {
        set_part(_part);
    }

    /**
     * @brief Copies the elements a gslice names.
     *
     * @param[in] _part  the part of another array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const gslice_array<Type>& _part
    )
        : m_elements(internal::valarray_access::count(_part))
    {
        set_part(_part);
    }

    /**
     * @brief Copies the elements a mask names.
     *
     * @param[in] _part  the part of another array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const mask_array<Type>& _part
    )
        : m_elements(internal::valarray_access::count(_part))
    {
        set_part(_part);
    }

    /**
     * @brief Copies the elements a list of indices names.
     *
     * @param[in] _part  the part of another array.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        const indirect_array<Type>& _part
    )
        : m_elements(internal::valarray_access::count(_part))
    {
        set_part(_part);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an array of the values listed.
     *
     * @param[in] _values  the values.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        initializer_list<Type> _values
    )
        : m_elements(_values.size())
    {
        set_each(_values.begin());
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an array whose elements are still to be set. For re_std
     *        itself.
     *
     * @param[in] _size  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray(
        internal::valarray_unset,
        std::size_t _size
    )
        : m_elements(_size)
    {}

    // -----------------------------------------------------------------------
    // assignment
    // -----------------------------------------------------------------------

    /**
     * @brief Copies an array, its length with it.
     *
     * @param[in] _other  the other array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const valarray& _other
    )
    {
        if (size() == _other.size())
        {
            set_each(_other.begin());
        }
        else
        {
            m_elements = _other.m_elements;
        }

        return *this;
    }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Takes another array's elements.
     *
     * @param[in,out] _other  the other array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        valarray&& _other
    ) RE_STD_NOEXCEPT
    {
        m_elements.swap(_other.m_elements);

        return *this;
    }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Assigns one value to each element.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const Type& _value
    )
    {
        set_all(_value);

        return *this;
    }

    /**
     * @brief Copies the elements a slice names, and has as many.
     *
     * @param[in] _part  the part, of any array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const slice_array<Type>& _part
    )
    {
        assign_part(_part);

        return *this;
    }

    /**
     * @brief Copies the elements a gslice names, and has as many.
     *
     * @param[in] _part  the part, of any array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const gslice_array<Type>& _part
    )
    {
        assign_part(_part);

        return *this;
    }

    /**
     * @brief Copies the elements a mask names, and has as many.
     *
     * @param[in] _part  the part, of any array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const mask_array<Type>& _part
    )
    {
        assign_part(_part);

        return *this;
    }

    /**
     * @brief Copies the elements a list of indices names, and has as many.
     *
     * @param[in] _part  the part, of any array.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        const indirect_array<Type>& _part
    )
    {
        assign_part(_part);

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Assigns the values listed, and has as many.
     *
     * @param[in] _values  the values.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator=(
        initializer_list<Type> _values
    )
    {
        if (size() == _values.size())
        {
            set_each(_values.begin());
        }
        else
        {
            valarray(_values).swap(*this);
        }

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -----------------------------------------------------------------------
    // elements, and parts
    // -----------------------------------------------------------------------

    /**
     * @brief Finds an element.
     *
     * @param[in] _index  which, from 0; less than size().
     * @return the element.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    const Type&
    operator[](
        std::size_t _index
    ) const
    {
        return m_elements.data()[_index];
    }

    /**
     * @brief Finds an element, to change it.
     *
     * @param[in] _index  which, from 0; less than size().
     * @return the element.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    Type&
    operator[](
        std::size_t _index
    )
    {
        return m_elements.data()[_index];
    }

    /**
     * @brief Copies the elements a slice names.
     *
     * @param[in] _slice  which.
     * @return an array of them.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator[](
        slice _slice
    ) const
    {
        const Type* const from = begin() + _slice.start();
        valarray          result(internal::valarray_unset(), _slice.size());

        for (std::size_t i = 0u; i < _slice.size(); ++i)
        {
            result[i] = from[i * _slice.stride()];
        }

        return result;
    }

    /**
     * @brief Names the elements a slice does, in place.
     *
     * @param[in] _slice  which.
     * @return the part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    slice_array<Type>
    operator[](
        slice _slice
    )
    {
        return slice_array<Type>(begin(), _slice);
    }

    /**
     * @brief Copies the elements a gslice names; defined in gslice.hpp.
     *
     * @param[in] _gslice  which.
     * @return an array of them.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator[](
        const gslice& _gslice
    ) const;

    /**
     * @brief Names the elements a gslice does, in place; defined in gslice.hpp.
     *
     * @param[in] _gslice  which.
     * @return the part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    gslice_array<Type>
    operator[](
        const gslice& _gslice
    );

    /**
     * @brief Copies the elements where a mask is true.
     *
     * @param[in] _mask  the mask, no longer than the array.
     * @return an array of them.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator[](
        const valarray<bool>& _mask
    ) const
    {
        const std::size_t size = _mask.size();
        valarray          result(internal::valarray_unset(),
                                 mask_array<Type>::count_true(_mask.begin(),
                                                              size));
        std::size_t       next = 0u;

        for (std::size_t i = 0u; i < size; ++i)
        {
            if (_mask[i])
            {
                result[next] = (*this)[i];
                ++next;
            }
        }

        return result;
    }

    /**
     * @brief Names the elements where a mask is true, in place.
     *
     * @param[in] _mask  the mask, no longer than the array.
     * @return the part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    mask_array<Type>
    operator[](
        const valarray<bool>& _mask
    )
    {
        return mask_array<Type>(begin(), _mask.begin(), _mask.size());
    }

    /**
     * @brief Copies the elements a list of indices names, in its order.
     *
     * @param[in] _indices  which, each less than size().
     * @return an array of them.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator[](
        const valarray<std::size_t>& _indices
    ) const
    {
        valarray result(internal::valarray_unset(), _indices.size());

        for (std::size_t i = 0u; i < _indices.size(); ++i)
        {
            result[i] = (*this)[_indices[i]];
        }

        return result;
    }

    /**
     * @brief Names the elements a list of indices does, in place.
     *
     * @param[in] _indices  which, each less than size() and named once.
     * @return the part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    indirect_array<Type>
    operator[](
        const valarray<std::size_t>& _indices
    )
    {
        return indirect_array<Type>(begin(), _indices.begin(),
                                    _indices.size());
    }

    /**
     * @brief Finds the first element.
     *
     * @return a pointer to it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    iterator
    begin() RE_STD_NOEXCEPT
    {
        return m_elements.data();
    }

    /**
     * @brief Finds the first element.
     *
     * @return a pointer to it.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    const_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return m_elements.data();
    }

    /**
     * @brief Finds the end of the elements.
     *
     * @return a pointer after the last.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    iterator
    end() RE_STD_NOEXCEPT
    {
        return m_elements.data() + m_elements.size();
    }

    /**
     * @brief Finds the end of the elements.
     *
     * @return a pointer after the last.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    const_iterator
    end() const RE_STD_NOEXCEPT
    {
        return m_elements.data() + m_elements.size();
    }

    // -----------------------------------------------------------------------
    // the operators of one operand
    // -----------------------------------------------------------------------

    /**
     * @brief Applies + to each element.
     *
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator+() const
    {
        return internal::valarray_map<internal::valarray_identity, Type>(*this);
    }

    /**
     * @brief Applies - to each element.
     *
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator-() const
    {
        return internal::valarray_map<internal::valarray_negate, Type>(*this);
    }

    /**
     * @brief Applies ~ to each element.
     *
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    operator~() const
    {
        return internal::valarray_map<internal::valarray_bit_not, Type>(*this);
    }

    /**
     * @brief Applies ! to each element.
     *
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray<bool>
    operator!() const
    {
        return internal::valarray_map<internal::valarray_logical_not, bool>(
                   *this);
    }

    // -----------------------------------------------------------------------
    // the compound assignments
    // -----------------------------------------------------------------------

    /**
     * @brief Applies * to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator*=(
        const Type& _value
    )
    {
        update<internal::valarray_multiplies>(_value);

        return *this;
    }

    /**
     * @brief Applies * to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator*=(
        const valarray& _other
    )
    {
        update<internal::valarray_multiplies>(_other);

        return *this;
    }

    /**
     * @brief Applies / to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator/=(
        const Type& _value
    )
    {
        update<internal::valarray_divides>(_value);

        return *this;
    }

    /**
     * @brief Applies / to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator/=(
        const valarray& _other
    )
    {
        update<internal::valarray_divides>(_other);

        return *this;
    }

    /**
     * @brief Applies % to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator%=(
        const Type& _value
    )
    {
        update<internal::valarray_modulus>(_value);

        return *this;
    }

    /**
     * @brief Applies % to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator%=(
        const valarray& _other
    )
    {
        update<internal::valarray_modulus>(_other);

        return *this;
    }

    /**
     * @brief Applies + to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator+=(
        const Type& _value
    )
    {
        update<internal::valarray_plus>(_value);

        return *this;
    }

    /**
     * @brief Applies + to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator+=(
        const valarray& _other
    )
    {
        update<internal::valarray_plus>(_other);

        return *this;
    }

    /**
     * @brief Applies - to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator-=(
        const Type& _value
    )
    {
        update<internal::valarray_minus>(_value);

        return *this;
    }

    /**
     * @brief Applies - to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator-=(
        const valarray& _other
    )
    {
        update<internal::valarray_minus>(_other);

        return *this;
    }

    /**
     * @brief Applies ^ to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator^=(
        const Type& _value
    )
    {
        update<internal::valarray_bit_xor>(_value);

        return *this;
    }

    /**
     * @brief Applies ^ to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator^=(
        const valarray& _other
    )
    {
        update<internal::valarray_bit_xor>(_other);

        return *this;
    }

    /**
     * @brief Applies & to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator&=(
        const Type& _value
    )
    {
        update<internal::valarray_bit_and>(_value);

        return *this;
    }

    /**
     * @brief Applies & to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator&=(
        const valarray& _other
    )
    {
        update<internal::valarray_bit_and>(_other);

        return *this;
    }

    /**
     * @brief Applies | to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator|=(
        const Type& _value
    )
    {
        update<internal::valarray_bit_or>(_value);

        return *this;
    }

    /**
     * @brief Applies | to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator|=(
        const valarray& _other
    )
    {
        update<internal::valarray_bit_or>(_other);

        return *this;
    }

    /**
     * @brief Applies << to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator<<=(
        const Type& _value
    )
    {
        update<internal::valarray_shift_left>(_value);

        return *this;
    }

    /**
     * @brief Applies << to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator<<=(
        const valarray& _other
    )
    {
        update<internal::valarray_shift_left>(_other);

        return *this;
    }

    /**
     * @brief Applies >> to each element and a value.
     *
     * @param[in] _value  the value, on the right.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator>>=(
        const Type& _value
    )
    {
        update<internal::valarray_shift_right>(_value);

        return *this;
    }

    /**
     * @brief Applies >> to each element and another array's.
     *
     * @param[in] _other  the other array, on the right and as long.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    valarray&
    operator>>=(
        const valarray& _other
    )
    {
        update<internal::valarray_shift_right>(_other);

        return *this;
    }

    // -----------------------------------------------------------------------
    // the whole
    // -----------------------------------------------------------------------

    /**
     * @brief Exchanges two arrays' elements.
     *
     * @param[in,out] _other  the other array.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        valarray& _other
    ) RE_STD_NOEXCEPT
    {
        m_elements.swap(_other.m_elements);

        return;
    }

    /**
     * @brief Counts the elements.
     *
     * @return how many.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    std::size_t
    size() const RE_STD_NOEXCEPT
    {
        return m_elements.size();
    }

    /**
     * @brief Adds the elements up, from the first to the last.
     *
     * @return the sum; Type() of none, which std leaves undefined.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    Type
    sum() const
    {
        if (size() == 0u)
        {
            return Type();
        }

        const Type* const from  = begin();
        const std::size_t count = size();
        Type              total = from[0];

        for (std::size_t i = 1u; i < count; ++i)
        {
            total += from[i];
        }

        return total;
    }

    /**
     * @brief Finds the least element, by <.
     *
     * @return the first such; Type() of none, which std leaves undefined.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    Type
    (min)() const
    {
        if (size() == 0u)
        {
            return Type();
        }

        const Type* const from  = begin();
        const std::size_t count = size();
        Type              best  = from[0];

        for (std::size_t i = 1u; i < count; ++i)
        {
            if (from[i] < best)
            {
                best = from[i];
            }
        }

        return best;
    }

    /**
     * @brief Finds the greatest element, by <.
     *
     * @return the first such; Type() of none, which std leaves undefined.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    Type
    (max)() const
    {
        if (size() == 0u)
        {
            return Type();
        }

        const Type* const from  = begin();
        const std::size_t count = size();
        Type              best  = from[0];

        for (std::size_t i = 1u; i < count; ++i)
        {
            if (best < from[i])
            {
                best = from[i];
            }
        }

        return best;
    }

    /**
     * @brief Moves the elements along, and fills up with Type().
     *
     * @param[in] _count  how far: to the front, or to the back if negative.
     * @return the array so moved.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    shift(
        int _count
    ) const
    {
        const std::size_t count = size();
        const std::size_t away  = distance(_count);
        const std::size_t moved = (away < count) ? away : count;
        const std::size_t kept  = count - moved;
        const std::size_t from  = (_count < 0) ? 0u : moved;
        const std::size_t to    = (_count < 0) ? moved : 0u;
        valarray          result(count);

        for (std::size_t i = 0u; i < kept; ++i)
        {
            result[to + i] = (*this)[from + i];
        }

        return result;
    }

    /**
     * @brief Moves the elements along, and brings round those that leave.
     *
     * @param[in] _count  how far: to the front, or to the back if negative.
     * @return the array so moved.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    cshift(
        int _count
    ) const
    {
        const std::size_t count = size();
        valarray          result(internal::valarray_unset(), count);

        if (count != 0u)
        {
            const std::size_t turned = distance(_count) % count;
            const std::size_t first  = ( (_count < 0) && (turned != 0u) )
                                           ? (count - turned)
                                           : turned;
            const std::size_t before = count - first;

            for (std::size_t i = 0u; i < before; ++i)
            {
                result[i] = (*this)[first + i];
            }

            for (std::size_t i = 0u; i < first; ++i)
            {
                result[before + i] = (*this)[i];
            }
        }

        return result;
    }

    /**
     * @brief Applies a function to each element.
     *
     * @param[in] _function  the function.
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    apply(
        Type _function(Type)
    ) const
    {
        return apply_each(_function);
    }

    /**
     * @brief Applies a function that takes a reference to each element.
     *
     * @param[in] _function  the function.
     * @return an array of the results.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray
    apply(
        Type _function(const Type&)
    ) const
    {
        return apply_each(_function);
    }

    /**
     * @brief Changes the length, and every element.
     *
     * @note    Nothing is kept: it is no container's resize.
     *
     * @param[in] _size   the new length.
     * @param[in] _value  the value of each element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        std::size_t _size,
        Type        _value = Type()
    )
    {
        if (_size != size())
        {
            valarray(internal::valarray_unset(), _size).swap(*this);
        }

        set_all(_value);

        return;
    }

private:
    /**
     * @brief Finds how far a shift goes, whichever way.
     *
     * @param[in] _count  the shift.
     * @return its magnitude, the least int's too.
     */
    static RE_STD_CONSTEXPR
    std::size_t
    distance(
        int _count
    )
    {
        return (_count < 0) ? (static_cast<std::size_t>(-(_count + 1)) + 1u)
                            : static_cast<std::size_t>(_count);
    }

    /**
     * @brief Sets each element to a value.
     *
     * @param[in] _value  the value, which may be an element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    set_all(
        const Type& _value
    )
    {
        Type* const       to    = begin();
        const std::size_t count = size();
        const Type        value = _value;

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = value;
        }

        return;
    }

    /**
     * @brief Sets each element to another's.
     *
     * @param[in] _values  the first of the others, as many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    set_each(
        const Type* _values
    )
    {
        Type* const       to    = begin();
        const std::size_t count = size();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = _values[i];
        }

        return;
    }

    /**
     * @brief Sets each element to one a part names.
     *
     * @param[in] _part  the part, of another array.
     */
    template<typename Part>
    RE_STD_CONSTEXPR_CPP20
    void
    set_part(
        const Part& _part
    )
    {
        Type* const       to    = begin();
        const std::size_t count = size();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = internal::valarray_access::element(_part, i);
        }

        return;
    }

    /**
     * @brief Assigns the elements a part names, and has as many.
     *
     * @param[in] _part  the part, of any array.
     */
    template<typename Part>
    RE_STD_CONSTEXPR_CPP20
    void
    assign_part(
        const Part& _part
    )
    {
        if ( (internal::valarray_access::count(_part) == size()) &&
             (internal::valarray_access::array(_part) != begin()) )
        {
            set_part(_part);
        }
        else
        {
            // another length, or a part of this array itself
            valarray(_part).swap(*this);
        }

        return;
    }

    /**
     * @brief Applies an operation to each element and a value.
     *
     * @param[in] _value  the value, which may be an element.
     */
    template<typename Operation>
    RE_STD_CONSTEXPR_CPP20
    void
    update(
        const Type& _value
    )
    {
        Type* const       to    = begin();
        const std::size_t count = size();
        const Type        value = _value;

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Type>(to[i], value);
        }

        return;
    }

    /**
     * @brief Applies an operation to each element and another array's.
     *
     * @param[in] _other  the other array, as long.
     */
    template<typename Operation>
    RE_STD_CONSTEXPR_CPP20
    void
    update(
        const valarray& _other
    )
    {
        Type* const       to    = begin();
        const std::size_t count = size();
        const Type* const from  = _other.begin();

        for (std::size_t i = 0u; i < count; ++i)
        {
            to[i] = Operation::template apply<Type>(to[i], from[i]);
        }

        return;
    }

    /**
     * @brief Applies a function to each element.
     *
     * @param[in] _function  the function.
     * @return an array of the results.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP20
    valarray
    apply_each(
        Function _function
    ) const
    {
        valarray result(internal::valarray_unset(), size());

        for (std::size_t i = 0u; i < size(); ++i)
        {
            result[i] = _function((*this)[i]);
        }

        return result;
    }
};


//==============================================================================
// 2.  DEDUCTION
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// valarray
//   guide: an array of an array's elements, as valarray(array, size) makes.
template<typename Type,
         std::size_t Size>
valarray(
    const Type (&)[Size],
    std::size_t
) -> valarray<Type>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_VALARRAY_HPP
