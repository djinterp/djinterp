/*******************************************************************************
* re_std [valarray]                                           indirect_array.hpp
*
* The class template indirect_array:
*   What v[indices] gives for a valarray that may change and an array of size_t:
* the elements so numbered, in place and in that order. An assignment to it
* changes them; one named twice makes the assignment undefined.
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
* path:      /include/re_std/cpp/valarray/indirect_array.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VALARRAY_INDIRECT_ARRAY_HPP
#define RE_STD_VALARRAY_INDIRECT_ARRAY_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./valarray_internal.hpp"  // valarray_listed_part


namespace re_std
{

// indirect_array
//   class: the elements of an array a list of indices names.
template<typename Type>
class indirect_array
    : public internal::valarray_listed_part<indirect_array<Type>, Type>
{
    friend class  valarray<Type>;
    friend struct internal::valarray_access;

    // part
    //   type: the base, which holds the array and the indices.
    typedef internal::valarray_listed_part<indirect_array<Type>, Type> part;

public:
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Names the same elements.
     *
     * @param[in] _other  the other.
     */
    indirect_array(
        const indirect_array& _other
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
    const indirect_array&
    operator=(
        const indirect_array& _other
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
     * @param[in] _data     the array's first element.
     * @param[in] _indices  the first index; copied, so the list may go first.
     * @param[in] _size     how many indices.
     */
    RE_STD_CONSTEXPR_CPP20
    indirect_array(
        Type*              _data,
        const std::size_t* _indices,
        std::size_t        _size
    )
        : part(_data, _size)
    {
        std::size_t* const to = this->index();

        for (std::size_t i = 0u; i < _size; ++i)
        {
            to[i] = _indices[i];
        }
    }
};

}  // re_std


#endif  // RE_STD_VALARRAY_INDIRECT_ARRAY_HPP
