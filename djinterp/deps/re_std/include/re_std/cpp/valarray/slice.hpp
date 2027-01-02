/*******************************************************************************
* re_std [valarray]                                                    slice.hpp
*
* The class slice:
*   Which elements of a valarray: so many, from one on, each so many after the
* last. slice(1, 3, 4) names elements 1, 5 and 9, a column of a matrix whose
* rows are four long.
*
*   IT KNOWS NO ARRAY, so nothing here can tell that it names an element the
* array has not; using such a one is undefined.
*
* HOW TO USE
* ----------
*   Include this header for re_std::slice alone; valarray.hpp includes it, part
* of re_std's <valarray>.
*
*     re_std::valarray<double> matrix(12u);       // 3 rows of 4
*
*     matrix[re_std::slice(1u, 3u, 4u)] = 2.0;    // the second column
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
* path:      /include/re_std/cpp/valarray/slice.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_VALARRAY_SLICE_HPP
#define RE_STD_VALARRAY_SLICE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

// slice
//   class: where the elements named start, how many they are and how far apart.
class slice
{
public:
    /**
     * @brief Names no element.
     */
    RE_STD_CONSTEXPR
    slice() RE_STD_NOEXCEPT
        : m_start(0u),
          m_size(0u),
          m_stride(0u)
    {}

    /**
     * @brief Names elements.
     *
     * @param[in] _start   the first's index.
     * @param[in] _size    how many.
     * @param[in] _stride  how far apart they are.
     */
    RE_STD_CONSTEXPR
    slice(
        std::size_t _start,
        std::size_t _size,
        std::size_t _stride
    ) RE_STD_NOEXCEPT
        : m_start(_start),
          m_size(_size),
          m_stride(_stride)
    {}

    /**
     * @brief Finds where the elements start.
     *
     * @return the first's index.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    std::size_t
    start() const RE_STD_NOEXCEPT
    {
        return m_start;
    }

    /**
     * @brief Counts the elements.
     *
     * @return how many.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    std::size_t
    size() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Finds how far apart the elements are.
     *
     * @return the distance from each to the next.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    std::size_t
    stride() const RE_STD_NOEXCEPT
    {
        return m_stride;
    }

    /**
     * @brief Compares two slices.
     *
     * @param[in] _left   one.
     * @param[in] _right  the other.
     * @return true if all three numbers are the same.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const slice& _left,
        const slice& _right
    ) RE_STD_NOEXCEPT
    {
        return ( (_left.m_start == _right.m_start)  &&
                 (_left.m_size == _right.m_size)    &&
                 (_left.m_stride == _right.m_stride) );
    }

    /**
     * @brief Compares two slices.
     *
     * @param[in] _left   one.
     * @param[in] _right  the other.
     * @return true if one of the three numbers differs.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const slice& _left,
        const slice& _right
    ) RE_STD_NOEXCEPT
    {
        return !(_left == _right);
    }

private:
    std::size_t m_start;
    std::size_t m_size;
    std::size_t m_stride;
};

}  // re_std


#endif  // RE_STD_VALARRAY_SLICE_HPP
