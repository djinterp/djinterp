/*******************************************************************************
* djinterp [utility]                                   insertion_sort_common.hpp
*
* The primitives every insertion sort is built from, sequential or otherwise.
*   An insertion sort is a driver wrapped around two operations: place one
* element into the ordered run behind it, and do that for each element of a run.
*
*     - The sequential driver (insertion_sort.hpp) places every element of
*       [0, count) into the run growing behind it.  One sweep is the whole
*       sort, which is the difference between this family and the bubble
*       family: both move elements one place at a time between adjacent
*       neighbours, but bubble needs O(n) sweeps to finish and insertion needs
*       exactly one.
*
*     - A block-partitioned concurrent driver hands each worker a sub-range and
*       calls insertion_pass on it, then merges the ordered blocks - the
*       standard first phase of a parallel merge sort, and the reason this is a
*       range operation rather than a whole-array one.
*
*     - quick_sort.hpp calls into this family for the sub-ranges it stops
*       subdividing, where insertion's low constant factor wins outright.
*
*   Placement shifts; it does not swap. The candidate is moved out once, the run
* is assigned over the slot it vacated, and it is moved back - k+2 element
* assignments to travel k places, against the 3k a chain of swaps would cost.
* This is what separates insertion from bubble in cost rather than in shape, and
* it is why insertion_place holds the candidate rather than calling
* bubble_compare_exchange in a loop.
*
*   Stability lives in the scan. Placement stops at the first element the
* candidate does not strictly precede, so a candidate never travels past an
* equivalent and equal elements keep their input order.
*
* HOW TO USE
* ----------
*   A caller sorting a range includes insertion_sort.hpp instead; this header is
* for the drivers. insertion_sort_traits holds the family's properties, and the
* primitives (insertion_place, insertion_pass) are in internal::.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/sort/insertion_sort_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALGORITHM TRAITS
    ----------------
2.  PRIMITIVES
    ----------
*/

#ifndef DJINTERP_UTIL_SORT_INSERTION_SORT_COMMON_HPP
#define DJINTERP_UTIL_SORT_INSERTION_SORT_COMMON_HPP 1

// std
#include <iterator>  // std::iterator_traits
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  ALGORITHM TRAITS
//==============================================================================

// insertion_sort_traits
//   struct: compile-time properties of the insertion sort family, so a caller
// choosing between algorithms can branch on the property rather than the name.
// The C module publishes the same three as D_INSERTION_SORT_IS_STABLE,
// _IS_IN_PLACE and _IS_ADAPTIVE.
//   - is_stable:   yes  (a candidate never travels past an equivalent)
//   - is_in_place: yes  (O(1) auxiliary memory; one held candidate)
//   - is_adaptive: yes  (an element already in order is never written)
struct insertion_sort_traits
{
    static D_CONSTEXPR_VAR bool is_stable   = true;
    static D_CONSTEXPR_VAR bool is_in_place = true;
    static D_CONSTEXPR_VAR bool is_adaptive = true;
};


//==============================================================================
// 2.  PRIMITIVES
//==============================================================================

NS_INTERNAL

    /**
     * @brief Places the element at _index into the ordered run [_lower, _index)
     *        and returns the index it landed at.
     *
     * @note The candidate is compared in place first, so an element already in
     *       order relative to its predecessor is never moved out at all - that
     *       test is what gives ordered input its O(n) best case and its zero
     *       writes.
     *
     * @note Otherwise the candidate is held while the run is assigned forward
     *       over the slot it vacated. The loop stops at the first element the
     *       candidate does not strictly precede, which is what keeps
     *       equivalents in their input order.
     *
     * @tparam    RandomIterator  a random-access iterator.
     * @tparam    Difference      the iterator's difference type.
     * @tparam    Comparator      a strict weak order on the elements.
     * @param[in] _first          the range's first element; the indices count
     *                            from it.
     * @param[in] _lower          the ordered run's first index.
     * @param[in] _index          the element's index; [_lower, _index) is
     *                            ordered.
     * @param[in] _comparator     the comparison, a strict weak order.
     * @return the index it landed at.
     */
    template<typename RandomIterator,
             typename Difference,
             typename Comparator>
    Difference
    insertion_place(
        RandomIterator _first,
        Difference     _lower,
        Difference     _index,
        Comparator     _comparator
    )
    {
        typedef typename std::iterator_traits<RandomIterator>::value_type
            value_type;

        // the run's first element has nothing behind it to be placed among
        if (_index <= _lower)
        {
            return _index;
        }

        // already in order relative to its predecessor: the O(n) best case
        if (!_comparator(_first[_index],
                         _first[_index - 1]))
        {
            return _index;
        }

        Difference hole = _index;

        // the candidate, held out of the range while the run moves over the
        // slot it vacated.  Copy-initialised, so the element type needs no
        // default constructor.
        value_type candidate = _first[_index];

        // walk back over everything the candidate strictly precedes
        while ( (hole > _lower) &&
                (_comparator(candidate,
                             _first[hole - 1])) )
        {
            _first[hole] = _first[hole - 1];

            --hole;
        }

        _first[hole] = candidate;

        return hole;
    }

    /**
     * @brief Sorts the run [_begin, _end) by placing each of its elements into
     *        the ordered prefix growing behind it.
     *
     * @note One sweep is the whole sort, which is where this differs from
     *       bubble_pass: that one must be called until it reports no exchange,
     *       this one is called once.
     *
     * @note The caller owns the range; a pass does not check it, because it is
     *       called by a driver that checked once per sort.
     *
     * @tparam    RandomIterator  a random-access iterator.
     * @tparam    Difference      the iterator's difference type.
     * @tparam    Comparator      a strict weak order on the elements.
     * @param[in] _first          the range's first element; the indices count
     *                            from it.
     * @param[in] _begin          the run's first index.
     * @param[in] _end            one past the run's last index.
     * @param[in] _comparator     the comparison, a strict weak order.
     */
    template<typename RandomIterator,
             typename Difference,
             typename Comparator>
    void
    insertion_pass(
        RandomIterator _first,
        Difference     _begin,
        Difference     _end,
        Comparator     _comparator
    )
    {
        // a run of 0 or 1 elements is already sorted
        if ((_end - _begin) < 2)
        {
            return;
        }

        // the run's first element is the ordered prefix; place each of the
        // rest into it
        for (Difference index = _begin + 1; index < _end; ++index)
        {
            insertion_place(_first,
                            _begin,
                            index,
                            _comparator);
        }

        return;
    }

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_INSERTION_SORT_COMMON_HPP
