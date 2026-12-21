/*******************************************************************************
* djinterp [utility]                                             sort_common.hpp
*
* The ordering vocabulary the C++ sort algorithms share: the direction a sort
* arranges its range in, and the adapter that folds that direction into a
* comparator.
*   This is the C++ counterpart of the C module's c/util/sort/sort_common.h.
* There the direction is passed to every call; here bubble_sort_ordered,
* insertion_sort_ordered, merge_sort_ordered and selection_sort_ordered fold it
* into the comparator through internal::DOrderComparator, so the algorithms
* themselves see one strict-weak-ordering predicate and never branch on the
* direction.
*   sort_order keeps the C enum's values, so a direction crosses the C API as
* the same integer. It is scoped inside a struct at every language level, as
* decision 3.4 has it for C++98-floor modules: `sort_order::descending` spells
* the same at C++98 and C++23, and the type is `sort_order::value`.
*   Reconstructed on 2026.09.30 from its users: the four sort headers named both
* entities but nothing defined them, so none of the four could compile.
*
* HOW TO USE
* ----------
*   The algorithm headers include it. A caller names a direction as
* sort_order::ascending or sort_order::descending, of type sort_order::value,
* and passes it to an algorithm's _ordered entry point.
*
* OPTIONS
* -------
*   The direction, a sort_order::value, at each call.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/sort/sort_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_SORT_COMMON_HPP
#define DJINTERP_UTIL_SORT_COMMON_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

// sort_order
//   enum: the direction a sort arranges its range in, with the values of the
// C module's dj_sort_order. `none` is treated as ascending everywhere; it
// exists so that a value-initialised request is usable rather than
// meaningless.
struct sort_order
{
    enum value
    {
        none       = 0,
        ascending  = 1,
        descending = 2
    };
};

NS_INTERNAL

    // DOrderComparator
    //   class: a std::sort-convention binary predicate that applies Comparator
    // in the direction a sort_order asks for. Descending exchanges the
    // operands, which turns the strict weak ordering "left precedes right"
    // into its converse, itself a strict weak ordering; ascending and none
    // pass them through unchanged.
    //   The call operator is const, so the wrapper models is_comparator like
    // the comparator it wraps; the comparator it holds is mutable, so a
    // Comparator whose call operator is not const - one that tallies its
    // calls, say - works too. The two operands may differ in type, so a
    // comparator that orders across types - a key against an element, as a
    // search does - keeps working when wrapped.
    //   Every copy of the held comparator is made from a const lvalue - the
    // constructor takes it by const reference, and the copy operations are
    // written out because the implicit ones would copy the mutable member as
    // a non-const lvalue. A comparator with an unconstrained forwarding
    // constructor would take that for itself instead of copying.
    template<typename Comparator>
    class DOrderComparator
    {
    public:
        /**
         * @brief Constructs a comparator that applies a comparison in the order
         *        asked: as it is ascending, its operands swapped descending.
         *
         * @param[in] _comparator  the comparison.
         * @param[in] _order       ascending or descending.
         */
        DOrderComparator(
            const Comparator& _comparator,
            sort_order::value _order
        )
            : m_comparator(_comparator),
              m_descending(_order == sort_order::descending)
        {}

        /**
         * @brief Copies another order comparator, its comparison taken by const
         *        reference.
         *
         * @param[in] _other  the comparator copied.
         */
        DOrderComparator(
            const DOrderComparator& _other
        )
            : m_comparator(static_cast<const Comparator&>(
                  _other.m_comparator)),
              m_descending(_other.m_descending)
        {}

        /**
         * @brief Copies another order comparator into this one.
         *
         * @param[in] _other  the comparator copied.
         * @return this comparator.
         */
        DOrderComparator& operator=(
            const DOrderComparator& _other
        )
        {
            m_comparator = static_cast<const Comparator&>(
                _other.m_comparator);
            m_descending = _other.m_descending;

            return *this;
        }

        /**
         * @brief Compares two elements in the order asked.
         *
         * @tparam    Left    the left operand's type.
         * @tparam    Right   the right operand's type.
         * @param[in] _left   the left operand.
         * @param[in] _right  the right operand.
         * @return true if `_left` precedes `_right` in the order asked.
         */
        template<typename Left,
                 typename Right>
        bool operator()(
            const Left&  _left,
            const Right& _right
        ) const
        {
            if (m_descending)
            {
                return m_comparator(_right,
                                    _left);
            }

            return m_comparator(_left,
                                _right);
        }

    private:
        mutable Comparator m_comparator;
        bool               m_descending;
    };

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_COMMON_HPP
