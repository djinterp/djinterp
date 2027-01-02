/*******************************************************************************
* re_std [valarray]                                                   gslice.hpp
*
* The class gslice:
*   Which elements of a valarray, in several dimensions: from one on, so many
* along each, and each dimension with a stride of its own. From 1, sizes 2 and 3
* with strides 12 and 4 name a 2 by 3 part of an array, the last dimension
* running fastest: elements 1, 5, 9, 13, 17 and 21.
*
*   THE INDICES ARE WORKED OUT AT EACH USE, not kept: a gslice used many times
* in a tight loop is better turned into a list of indices once.
*
*   IT KNOWS NO ARRAY, so nothing here can tell that it names an element the
* array has not; using such a one is undefined, and so is naming one twice in an
* assignment.
*
* HOW TO USE
* ----------
*   Include this header for re_std::gslice, and for a valarray's brackets to
* take one, part of re_std's <valarray>.
*
*     const std::size_t            many[2] = { 2u, 3u };
*     const std::size_t            step[2] = { 12u, 4u };
*     re_std::valarray<double>     v(24u);
*     re_std::valarray<std::size_t> sizes(many, 2u);
*     re_std::valarray<std::size_t> strides(step, 2u);
*
*     v[re_std::gslice(1u, sizes, strides)] = 1.0;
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
* path:      /include/re_std/cpp/valarray/gslice.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GSLICE
    ------
2.  VALARRAY'S BRACKETS
    -------------------
*/

#ifndef RE_STD_VALARRAY_GSLICE_HPP
#define RE_STD_VALARRAY_GSLICE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./gslice_array.hpp"  // gslice_array
#include "./valarray.hpp"      // valarray


namespace re_std
{


//==============================================================================
// 1.  GSLICE
//==============================================================================

// gslice
//   class: where the elements named start, and for each dimension how many they
// are and how far apart.
class gslice
{
    template<typename Type>
    friend class valarray;

public:
    /**
     * @brief Names no element.
     */
    RE_STD_CONSTEXPR_CPP20
    gslice()
        : m_start(0u),
          m_size(),
          m_stride()
    {}

    /**
     * @brief Names elements.
     *
     * @param[in] _start   the first's index.
     * @param[in] _size    how many along each dimension.
     * @param[in] _stride  how far apart along each; as many numbers.
     */
    RE_STD_CONSTEXPR_CPP20
    gslice(
        std::size_t                  _start,
        const valarray<std::size_t>& _size,
        const valarray<std::size_t>& _stride
    )
        : m_start(_start),
          m_size(_size),
          m_stride(_stride)
    {}

    /**
     * @brief Finds where the elements start.
     *
     * @return the first's index.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    std::size_t
    start() const RE_STD_NOEXCEPT
    {
        return m_start;
    }

    /**
     * @brief Counts the elements along each dimension.
     *
     * @return how many along each.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray<std::size_t>
    size() const
    {
        return m_size;
    }

    /**
     * @brief Finds how far apart the elements are along each dimension.
     *
     * @return the distance from each to the next, along each.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    valarray<std::size_t>
    stride() const
    {
        return m_stride;
    }

private:
    std::size_t           m_start;
    valarray<std::size_t> m_size;
    valarray<std::size_t> m_stride;

    /**
     * @brief Counts the elements named, along all dimensions.
     *
     * @return how many: none if there is no dimension.
     */
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    count() const
    {
        std::size_t total = (m_size.size() == 0u) ? 0u : 1u;

        for (std::size_t i = 0u; i < m_size.size(); ++i)
        {
            total *= m_size[i];
        }

        return total;
    }

    /**
     * @brief Lists the elements named, the last dimension running fastest.
     *
     * @param[out] _index  their indices, count() of them.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    list(
        std::size_t* _index
    ) const
    {
        if (count() == 0u)
        {
            return;
        }

        std::size_t listed = 1u;

        _index[0] = m_start;

        // from the last dimension to the first, what is listed so far is
        // repeated a stride further on each time
        for (std::size_t dimension = m_size.size(); dimension > 0u; --dimension)
        {
            const std::size_t times  = m_size[dimension - 1u];
            const std::size_t stride = m_stride[dimension - 1u];

            for (std::size_t i = listed; i < (listed * times); ++i)
            {
                _index[i] = _index[i - listed] + stride;
            }

            listed *= times;
        }

        return;
    }
};


//==============================================================================
// 2.  VALARRAY'S BRACKETS
//==============================================================================

template<typename Type>
RE_STD_CONSTEXPR_CPP20
valarray<Type>
valarray<Type>::operator[](
    const gslice& _gslice
) const
{
    const std::size_t                       count = _gslice.count();
    internal::valarray_storage<std::size_t> index(count);
    valarray<Type>                          result(internal::valarray_unset(),
                                                   count);

    _gslice.list(index.data());

    for (std::size_t i = 0u; i < count; ++i)
    {
        result[i] = (*this)[index.data()[i]];
    }

    return result;
}

template<typename Type>
RE_STD_CONSTEXPR_CPP20
gslice_array<Type>
valarray<Type>::operator[](
    const gslice& _gslice
)
{
    gslice_array<Type> result(begin(), _gslice.count());

    _gslice.list(result.index());

    return result;
}

}  // re_std


#endif  // RE_STD_VALARRAY_GSLICE_HPP
