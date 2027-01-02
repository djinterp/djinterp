/*******************************************************************************
* re_std [valarray]                                               mask_array.hpp
*
* The class template mask_array:
*   What v[mask] gives for a valarray that may change and an array of bool: the
* elements where the mask is true, in place. An assignment to it changes them.
*
*   IT IS NOT AN ARRAY BUT NAMES ELEMENTS OF ONE, and must not outlive it, nor
* its next resize. It has the assignments, plain and compound, and becomes an
* array of its own by valarray<Type>(part), which is what an operator needs.
*
* HOW TO USE
* ----------
*   Not included directly: valarray.hpp includes it, part of re_std's
* <valarray>. A program does not name the class.
*
*     v[v < 0.0] = 0.0;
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
* path:      /include/re_std/cpp/valarray/mask_array.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VALARRAY_MASK_ARRAY_HPP
#define RE_STD_VALARRAY_MASK_ARRAY_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./valarray_internal.hpp"  // valarray_listed_part


namespace re_std
{

// mask_array
//   class: the elements of an array a mask names.
template<typename Type>
class mask_array
    : public internal::valarray_listed_part<mask_array<Type>, Type>
{
    friend class  valarray<Type>;
    friend struct internal::valarray_access;

    // part
    //   type: the base, which holds the array and the indices.
    typedef internal::valarray_listed_part<mask_array<Type>, Type> part;

public:
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Names the same elements.
     *
     * @param[in] _other  the other.
     */
    mask_array(
        const mask_array& _other
    ) = default;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Assigns an array's elements to those named.
     *
     * @param[in] _values  the array, one element for each named.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    operator=(
        const valarray<Type>& _values
    ) const
    {
        this->template update<internal::valarray_assigns>(_values);

        return;
    }

    /**
     * @brief Assigns the elements another names to those this one does.
     *
     * @param[in] _other  the other, which names as many.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    const mask_array&
    operator=(
        const mask_array& _other
    ) const
    {
        this->copy(_other);

        return *this;
    }

    /**
     * @brief Assigns one value to each element named.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    operator=(
        const Type& _value
    ) const
    {
        this->fill(_value);

        return;
    }

private:
    /**
     * @brief Names elements of an array.
     *
     * @param[in] _data  the array's first element.
     * @param[in] _mask  the mask's first element: true for each named.
     * @param[in] _size  the mask's length.
     */
    RE_STD_CONSTEXPR_CPP20
    mask_array(
        Type*       _data,
        const bool* _mask,
        std::size_t _size
    )
        : part(_data, count_true(_mask, _size))
    {
        std::size_t* const to   = this->index();
        std::size_t        next = 0u;

        for (std::size_t i = 0u; i < _size; ++i)
        {
            if (_mask[i])
            {
                to[next] = i;
                ++next;
            }
        }
    }

    /**
     * @brief Counts the elements a mask names.
     *
     * @param[in] _mask  the mask's first element.
     * @param[in] _size  the mask's length.
     * @return how many of it are true.
     */
    static RE_STD_CONSTEXPR_CPP20
    std::size_t
    count_true(
        const bool* _mask,
        std::size_t _size
    )
    {
        std::size_t count = 0u;

        for (std::size_t i = 0u; i < _size; ++i)
        {
            count += _mask[i] ? 1u : 0u;
        }

        return count;
    }
};

}  // re_std


#endif  // RE_STD_VALARRAY_MASK_ARRAY_HPP
