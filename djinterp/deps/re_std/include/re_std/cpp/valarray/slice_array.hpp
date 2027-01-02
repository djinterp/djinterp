/*******************************************************************************
* re_std [valarray]                                              slice_array.hpp
*
* The class template slice_array:
*   What v[slice(...)] gives for a valarray that may change: the elements the
* slice names, in place. An assignment to it changes them.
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
*     v[re_std::slice(0u, 3u, 2u)] *= w;    // elements 0, 2 and 4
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
* path:      /include/re_std/cpp/valarray/slice_array.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VALARRAY_SLICE_ARRAY_HPP
#define RE_STD_VALARRAY_SLICE_ARRAY_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./slice.hpp"              // slice
#include "./valarray_internal.hpp"  // valarray_part


namespace re_std
{

// slice_array
//   class: the elements of an array a slice names.
template<typename Type>
class slice_array
    : public internal::valarray_part<slice_array<Type>, Type>
{
    friend class  valarray<Type>;
    friend struct internal::valarray_access;

public:
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Names the same elements.
     *
     * @param[in] _other  the other.
     */
    slice_array(
        const slice_array& _other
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
    const slice_array&
    operator=(
        const slice_array& _other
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
     * @param[in] _data   the array's first element.
     * @param[in] _slice  which.
     */
    RE_STD_CONSTEXPR_CPP20
    slice_array(
        Type*        _data,
        const slice& _slice
    )
        : m_data(_data),
          m_slice(_slice)
    {}

    /**
     * @brief Counts the elements named.
     *
     * @return how many.
     */
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    count() const
    {
        return m_slice.size();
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
        return m_data[m_slice.start() + (_index * m_slice.stride())];
    }

    // the array's first element, and which of its elements are named
    Type* m_data;
    slice m_slice;
};

}  // re_std


#endif  // RE_STD_VALARRAY_SLICE_ARRAY_HPP
