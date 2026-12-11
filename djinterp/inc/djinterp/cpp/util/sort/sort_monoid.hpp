/*******************************************************************************
* djinterp [cpp][utility]                                        sort_monoid.hpp
*
* The merge monoid: where the sort subsystem joins the functional algebra.
*   Sorting does not fit the Functor / Monad / Comonad cluster - it fixes the
* element type, rearranges rather than maps, and must see the whole sequence
* before it yields anything. It does fit Semigroup and Monoid: two sorted runs
* combine, associatively, by merging, and the empty run is the identity. "Sorted
* runs under merge" is a monoid, and mconcat over a Foldable of singleton runs
* is a merge sort - bottom-up, written entirely in the functional vocabulary.
*
*   DSortedRun<Type, Compare> is the newtype that carries the algebra: a
* value-semantic sequence holding its elements in Compare order, together with
* the Compare that ordered them. It specializes both protocols against the
* SFINAE-hooked primaries of semigroup.hpp and monoid.hpp,
*
*     - semigroup_traits : combine is a stable merge of the two runs
*     - monoid_traits    : empty is the empty run, the identity for merge
*
*   so the rest of the monoid surface works on it unchanged:
*
*     std::vector<DSortedRun<int> > runs =
*         to_singleton_runs(std::vector<int>{ 5, 2, 8, 1, 9, 3 });
*     std::vector<int> ordered = mconcat(runs).data();    // 1 2 3 5 8 9
*     DSortedRun<int>  both    = mappend(run_a, run_b);   // a merge
*
*   The algebra assumes one ordering: every run combined with another should
* share the same Compare semantics, as monoid.hpp's numeric and container
* monoids assume one operation per type. combine is identity-exact even for a
* stateful Compare - an empty operand is returned as it is, so its
* default-constructed comparator is never consulted.
*
*   mempty, and so mconcat, needs a Compare that default-constructs: the
* identity is the empty run, and it carries a default-constructed comparator.
* std::less, std::greater and natural<T>() do; the algebra's adapters -
* reversed, by_key, then - do not, so a fold over runs ordered by one of those
* starts from the first run with mappend rather than from mempty.
*
*   The header requires C++11, as the functional protocols it specializes do;
* before C++11 it is empty.
*
* HOW TO USE
* ----------
*   Make runs with make_sorted_run (which sorts), adopt_sorted_run (which trusts
* the order), singleton_run or to_singleton_runs; combine them with mappend, or
* fold a sequence of them with mconcat; data() is the merged sequence. The
* example above shows all three.
*
* OPTIONS
* -------
*   The comparator, a template argument of DSortedRun given to each run.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/sort/sort_monoid.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORTED RUN
    ----------
2.  MERGE PRIMITIVE
    ---------------
3.  ALGEBRA REGISTRATION
    --------------------
4.  FACTORIES
    ---------
*/

#ifndef DJINTERP_UTIL_SORT_MONOID_HPP
#define DJINTERP_UTIL_SORT_MONOID_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::less
#include <type_traits>  // std::true_type
#include <utility>      // std::move
#include <vector>       // std::vector
// djinterp
#include "../../functional/semigroup.hpp"  // semigroup_traits, mappend
#include "../../functional/monoid.hpp"     // monoid_traits, mempty, mconcat
#include "../../functional/foldable.hpp"   // the Foldable mconcat folds
#include "./merge_sort.hpp"                // merge_sort, which establishes
                                           // a run's order


NS_DJINTERP


//==============================================================================
// 1.  SORTED RUN
//==============================================================================

// DSortedRun
//   class: a value-semantic sequence of Type held in Compare order - the
// newtype carrying the merge monoid.  Its invariant is that data() is sorted
// under compare(); every constructor and factory below establishes it.
// Compare defaults to std::less<Type>, ascending, and may be any model of
// is_comparator<Compare, Type>, a composed comparator from the algebra
// (by_key, reversed, then) included.
template<typename Type,
         typename Compare = std::less<Type> >
class DSortedRun
{
public:
    typedef Type              value_type;
    typedef Compare           compare_type;
    typedef std::vector<Type> container_type;

    /**
     * @brief Constructs the empty run, the monoid's identity, with a default
     *        comparator.
     */
    DSortedRun()
        : m_data(),
          m_compare()
    {}

    /**
     * @brief Constructs an empty run that carries a comparator.
     *
     * @param[in] _compare  the comparator.
     */
    explicit
    DSortedRun(
        const Compare& _compare
    )
        : m_data(),
          m_compare(_compare)
    {}

    /**
     * @brief Adopts data already sorted under a comparator, at no cost;
     *        make_sorted_run sorts and then wraps.
     *
     * @note The unnamed bool only tells this constructor from a sorting one;
     *       data not in order breaks the run's invariant.
     *
     * @param[in] _sorted_data  the elements, in order.
     * @param[in] _compare      the comparator they are ordered by.
     */
    DSortedRun(
        container_type _sorted_data,
        const Compare& _compare,
        bool           /* _already_sorted */
    )
        : m_data(std::move(_sorted_data)),
          m_compare(_compare)
    {}

    /**
     * @brief Gives the elements.
     *
     * @return the elements, in order.
     */
    D_NODISCARD
    const container_type& data() const
    {
        return m_data;
    }

    /**
     * @brief Gives the comparator that orders the elements.
     *
     * @return the comparator.
     */
    D_NODISCARD
    const Compare& compare() const
    {
        return m_compare;
    }

    /**
     * @brief Counts the elements.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t size() const
    {
        return m_data.size();
    }

    /**
     * @brief Tells whether this is the identity, the empty run.
     *
     * @return true if it has no element.
     */
    D_NODISCARD
    bool empty() const
    {
        return m_data.empty();
    }

private:
    container_type m_data;
    Compare        m_compare;
};


//==============================================================================
// 2.  MERGE PRIMITIVE
//==============================================================================

NS_INTERNAL

    /**
     * @brief Merges two vectors ordered by a comparator into one ordered
     *        vector, two pointers at a time, stably.
     *
     * @note An element of `_b` goes first only when it strictly precedes the
     *       element of `_a` it is compared with; on a tie `_a`'s goes first.
     *       That keeps equivalent elements in a-then-b order, which makes the
     *       merge, and every mconcat built on it, stable: the rule merge_runs
     *       follows in merge_sort_common.hpp, for the same reason.
     *
     * @tparam    Type      the element type.
     * @tparam    Compare   a strict weak order on Type.
     * @param[in] _a        the first vector, in order.
     * @param[in] _b        the second vector, in order.
     * @param[in] _compare  the comparator.
     * @return the merged vector.
     */
    template<typename Type,
             typename Compare>
    std::vector<Type>
    merge_sorted_helper(
        const std::vector<Type>& _a,
        const std::vector<Type>& _b,
        const Compare&           _compare
    )
    {
        typedef typename std::vector<Type>::size_type size_type;

        std::vector<Type> result;
        size_type         i;
        size_type         j;

        result.reserve(_a.size() + _b.size());

        i = 0;
        j = 0;

        // interleave while both have elements left
        while ( (i < _a.size()) &&
                (j < _b.size()) )
        {
            if (_compare(_b[j],
                         _a[i]))
            {
                result.push_back(_b[j]);

                ++j;
            }
            else
            {
                result.push_back(_a[i]);

                ++i;
            }
        }

        // at most one of the two tails is non-empty
        result.insert(
            result.end(),
            _a.begin() +
                static_cast<typename std::vector<Type>::difference_type>(i),
            _a.end());
        result.insert(
            result.end(),
            _b.begin() +
                static_cast<typename std::vector<Type>::difference_type>(j),
            _b.end());

        return result;
    }

NS_END  // internal


//==============================================================================
// 3.  ALGEBRA REGISTRATION
//==============================================================================
//   Both protocols are specialized in the explicit two-argument <T, void>
// form against the SFINAE-hooked primaries of semigroup.hpp and monoid.hpp,
// as every instance in monoid.hpp is written.  Neither operation is
// D_CONSTEXPR: a run holds a std::vector, so - like monoid.hpp's std::string
// and std::vector instances - they run at run time.

// semigroup_traits<DSortedRun<Type, Compare> >
//   instance: the associative combine is a stable merge.  An empty operand is
// returned as it is, so the identity laws hold exactly and a stateful
// comparator on the empty side is never consulted; otherwise the runs are
// merged under the left operand's comparator and the result adopted without
// re-sorting.
template<typename Type,
         typename Compare>
struct semigroup_traits<DSortedRun<Type, Compare>, void>
{
    using is_specialized = std::true_type;

    /**
     * @brief Combines two runs into one: the semigroup's operation, a stable
     *        merge.
     *
     * @param[in] _a  the first run.
     * @param[in] _b  the second run.
     * @return the merged run; either run as it is where the other is empty.
     */
    static
    DSortedRun<Type, Compare> combine(
        const DSortedRun<Type, Compare>& _a,
        const DSortedRun<Type, Compare>& _b
    )
    {
        if (_a.empty())
        {
            return _b;
        }

        if (_b.empty())
        {
            return _a;
        }

        return DSortedRun<Type, Compare>(internal::merge_sorted_helper(
                                                       _a.data(),
                                                       _b.data(),
                                                       _a.compare()),
                                         _a.compare(),
                                         true);
    }
};

// monoid_traits<DSortedRun<Type, Compare> >
//   instance: the empty run is the identity for merge.
template<typename Type,
         typename Compare>
struct monoid_traits<DSortedRun<Type, Compare>, void>
{
    using is_specialized = std::true_type;

    /**
     * @brief Gives the monoid's identity.
     *
     * @return the empty run.
     */
    static
    DSortedRun<Type, Compare> empty()
    {
        return DSortedRun<Type, Compare>();
    }
};


//==============================================================================
// 4.  FACTORIES
//==============================================================================

/**
 * @brief Sorts data with merge_sort, which is stable, and wraps the result;
 *        adopt_sorted_run is the free one for data already in order.
 *
 * @tparam    Type      the element type.
 * @tparam    Compare   a strict weak order on Type.
 * @param[in] _data     the elements.
 * @param[in] _compare  the comparator.
 * @return the run.
 */
template<typename Type,
         typename Compare>
D_NODISCARD
DSortedRun<Type, Compare>
make_sorted_run(
    std::vector<Type> _data,
    Compare           _compare
)
{
    ::djinterp::merge_sort(_data.begin(),
                           _data.end(),
                           _compare);

    return DSortedRun<Type, Compare>(std::move(_data),
                                     _compare,
                                     true);
}

/**
 * @brief Sorts data ascending, under std::less<Type>, and wraps the result.
 *
 * @tparam    Type   the element type.
 * @param[in] _data  the elements.
 * @return the run.
 */
template<typename Type>
D_NODISCARD
DSortedRun<Type>
make_sorted_run(
    std::vector<Type> _data
)
{
    return make_sorted_run(std::move(_data),
                           std::less<Type>());
}

/**
 * @brief Wraps data already ordered by a comparator, without sorting it.
 *
 * @tparam    Type      the element type.
 * @tparam    Compare   a strict weak order on Type.
 * @param[in] _data     the elements, in order.
 * @param[in] _compare  the comparator.
 * @return the run.
 */
template<typename Type,
         typename Compare>
D_NODISCARD
DSortedRun<Type, Compare>
adopt_sorted_run(
    std::vector<Type> _data,
    Compare           _compare
)
{
    return DSortedRun<Type, Compare>(std::move(_data),
                                     _compare,
                                     true);
}

/**
 * @brief Makes a run of one element, sorted without a comparison: the atom of
 *        the bottom-up merge sort that to_singleton_runs and mconcat spell out.
 *
 * @tparam    Type      the element type.
 * @tparam    Compare   a strict weak order on Type.
 * @param[in] _value    the element.
 * @param[in] _compare  the comparator.
 * @return the run.
 */
template<typename Type,
         typename Compare>
D_NODISCARD
DSortedRun<Type, Compare>
singleton_run(
    const Type&    _value,
    const Compare& _compare
)
{
    return DSortedRun<Type, Compare>(std::vector<Type>(1,
                                                       _value),
                                     _compare,
                                     true);
}

/**
 * @brief Makes a run of one element, under std::less<Type>.
 *
 * @tparam    Type    the element type.
 * @param[in] _value  the element.
 * @return the run.
 */
template<typename Type>
D_NODISCARD
DSortedRun<Type>
singleton_run(
    const Type& _value
)
{
    return singleton_run(_value,
                         std::less<Type>());
}

/**
 * @brief Lifts every element into a run of its own, a Foldable of runs that
 *        mconcat merges back into one: std::vector<int> ordered =
 *        mconcat(to_singleton_runs(values)).data();
 *
 * @tparam    Type      the element type.
 * @tparam    Compare   a strict weak order on Type.
 * @param[in] _values   the elements.
 * @param[in] _compare  the comparator.
 * @return the runs, in the elements' order.
 */
template<typename Type,
         typename Compare>
D_NODISCARD
std::vector<DSortedRun<Type, Compare> >
to_singleton_runs(
    const std::vector<Type>& _values,
    const Compare&           _compare
)
{
    std::vector<DSortedRun<Type, Compare> > runs;
    std::size_t                             index;

    runs.reserve(_values.size());

    for (index = 0; index < _values.size(); ++index)
    {
        runs.push_back(singleton_run(_values[index],
                                     _compare));
    }

    return runs;
}

/**
 * @brief Lifts every element into a run of its own, under std::less<Type>.
 *
 * @tparam    Type     the element type.
 * @param[in] _values  the elements.
 * @return the runs, in the elements' order.
 */
template<typename Type>
D_NODISCARD
std::vector<DSortedRun<Type> >
to_singleton_runs(
    const std::vector<Type>& _values
)
{
    return to_singleton_runs(_values,
                             std::less<Type>());
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_UTIL_SORT_MONOID_HPP
