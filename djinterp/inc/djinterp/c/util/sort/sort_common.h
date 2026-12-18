/*******************************************************************************
* djinterp [utility]                                               sort_common.h
*
* The C sort subsystem's shared base.
*   Everything here is vocabulary the algorithms have in common: how an ordering
* is expressed, how a call reports failure, and how one element is reached and
* compared. No algorithm lives here, and nothing here knows which algorithms
* exist.
*
*   Direction is A parameter, not A property of the ordering. A comparator
* answers "how do these two relate"; ascending or descending is the caller's
* question about a particular call. Keeping them separate means one comparator
* serves both directions without being copied or rebuilt, and d_sort_precedes
* applies the direction once, by exchanging its operands, so no algorithm needs
* a second code path for descending.
*
*   Three-way, not A predicate. Dj_sort_compare_fn is identical in signature to
* the framework's fn_function_comparator (functional/functional_common.h), so a
* comparator written for either is accepted by the other. When the functional
* layer is in the build this typedef should become an alias for it; it is
* spelled out here so the sort subsystem builds standalone.
*
*   Nothing is allocated, by anyone. No function in the C sort subsystem calls
* malloc. In-place algorithms need no storage beyond an exchange temporary,
* which lives on the stack; an algorithm needing scratch takes the buffer from
* its caller and reports D_SORT_STATUS_BUFFER_TOO_SMALL rather than allocating
* one.
*
* HOW TO USE
* ----------
*   Make an ordering with d_sort_comparator_make(compare, context) and pass it,
* with a direction, to any driver: d_bubble_sort, d_insertion_sort,
* d_selection_sort or d_merge_sort. d_sort_verify checks a request the way every
* driver does first, and d_sort_is_sorted checks a result. A status at or above
* D_SORT_STATUS_MECHANICAL_FLOOR says the machinery ran short and the call may
* be retried with more; below it, the request was wrong.
*
* OPTIONS
* -------
*   Each call's comparator, with its context, and its direction, enum
* dj_sort_order; there is no program-wide setting.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The sort subsystem has no knobs, and
* nothing in it allocates.
*
*
* path:      /inc/djinterp/c/util/sort/sort_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.07
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS
    ------
2.  ORDERING
    --------
3.  ORDERING CONSTRUCTION
    ---------------------
4.  REQUEST VALIDATION
    ------------------
5.  RANGE PREDICATES
    ----------------
6.  ELEMENT ACCESS
    --------------
*/

#ifndef DJINTERP_C_UTIL_SORT_COMMON_H
#define DJINTERP_C_UTIL_SORT_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // fixed-width types,
                                                   // for users


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STATUS
//==============================================================================

// dj_sort_status
//   enum: the outcome of a sort call. Values are pinned and must not be
// reordered. The set is split: a FORMAL status says the operation was not
// defined and no amount of storage would help, a MECHANICAL status says it
// was defined and the machinery ran short. The first is a bug, the second a
// resource decision.
enum dj_sort_status
{
    D_SORT_STATUS_OK               = 0,

    D_SORT_STATUS_INVALID_ARGUMENT = 0x001,
    D_SORT_STATUS_OVERFLOW         = 0x002,

    D_SORT_STATUS_BUFFER_TOO_SMALL = 0x100
};

// D_SORT_STATUS_MECHANICAL_FLOOR
//   macro: the first mechanical status. A status at or above this value
// describes the machinery; below it, the request itself.
#define D_SORT_STATUS_MECHANICAL_FLOOR  0x100

// D_SORT_STATUS_IS_FORMAL
//   macro: 1 when the status reports that the operation is not defined.
#define D_SORT_STATUS_IS_FORMAL(_status)                                    \
    ( ((_status) != D_SORT_STATUS_OK) &&                                    \
      ((_status) <  D_SORT_STATUS_MECHANICAL_FLOOR) )

// D_SORT_STATUS_IS_MECHANICAL
//   macro: 1 when the status reports that the machinery ran short.
#define D_SORT_STATUS_IS_MECHANICAL(_status)                                \
    ( (_status) >= D_SORT_STATUS_MECHANICAL_FLOOR )


//==============================================================================
// 2.  ORDERING
//==============================================================================

// dj_sort_order
//   enum: the direction a sort arranges its range in. NONE is treated as
// ascending everywhere; it exists so a zero-initialised request is usable
// rather than meaningless.
enum dj_sort_order
{
    D_SORT_ORDER_NONE       = 0,
    D_SORT_ORDER_ASCENDING  = 1,
    D_SORT_ORDER_DESCENDING = 2
};

// dj_sort_compare_fn
//   type: a three-way comparison returning negative when the first operand
// precedes the second, zero when neither precedes the other, and positive
// otherwise. The context may be NULL.
typedef int (*dj_sort_compare_fn)(const void* _first,
                                  const void* _second,
                                  void*       _context);

// dj_sort_comparator
//   struct: an ordering - a three-way comparison and the context it reads.
// A comparison that is not a strict weak ordering is a caller error that no
// algorithm detects; the consequence is an arbitrary arrangement, not an
// out-of-range access, since every loop is bounded by the element count.
struct dj_sort_comparator
{
    dj_sort_compare_fn compare;   // three-way ordering; never NULL
    void*              context;   // instance configuration; may be NULL
};


//==============================================================================
// 3.  ORDERING CONSTRUCTION
//==============================================================================

/**
 * @brief Builds an ordering from a comparison and the context it reads.
 *
 * @param[in] _compare  the three-way comparison; must be non-NULL to be
 *                      usable.
 * @param[in] _context  passed to `_compare` unchanged; may be NULL.
 * @return the ordering, by value.
 */
struct dj_sort_comparator
d_sort_comparator_make(
    dj_sort_compare_fn _compare,
    void*              _context
);


//==============================================================================
// 4.  REQUEST VALIDATION
//==============================================================================

/**
 * @brief The request check every entry point performs first, factored out so
 *        that all of them report the same status for the same mistake.
 *
 * @param[in] _base        the range; may be NULL only when `_count` is 0.
 * @param[in] _count       element count.
 * @param[in] _elem_size   element width in bytes.
 * @param[in] _comparator  the ordering.
 * @return D_SORT_STATUS_OK when the request is well formed, otherwise the
 *         formal status describing what is wrong with it.
 */
enum dj_sort_status
d_sort_verify(
    const void*                      _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator
);


//==============================================================================
// 5.  RANGE PREDICATES
//==============================================================================

/**
 * @brief Whether the range is arranged in the requested order.
 *
 * @param[in] _base        the range; may be NULL only when `_count` is 0.
 * @param[in] _count       element count.
 * @param[in] _elem_size   element width in bytes; must be non-zero.
 * @param[in] _comparator  the ordering; must be non-NULL with a non-NULL
 *                         compare.
 * @param[in] _order       the direction; NONE behaves as ascending.
 * @return true when the range is ordered, and true for a malformed request,
 *         since an unsortable range is not an unsorted one.
 */
bool
d_sort_is_sorted(
    const void*                      _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);


//==============================================================================
// 6.  ELEMENT ACCESS
//==============================================================================

/**
 * @brief The address of element `_index` in a range of `_elem_size`-byte
 *        elements based at `_base`.
 *
 * @param[in,out] _base       the range; never NULL.
 * @param[in]     _index      element index; must be within the range.
 * @param[in]     _elem_size  element width in bytes.
 * @return the address of the element.
 */
D_STATIC_INLINE
void*
d_sort_at(
    void*  _base,
    size_t _index,
    size_t _elem_size
)
{
    return (void*)( ((char*)_base) + (_index * _elem_size) );
}

/**
 * @brief D_sort_at over a range the caller only reads.
 *
 * @param[in] _base       the range; never NULL.
 * @param[in] _index      element index; must be within the range.
 * @param[in] _elem_size  element width in bytes.
 * @return the address of the element.
 */
D_STATIC_INLINE
const void*
d_sort_at_const(
    const void* _base,
    size_t      _index,
    size_t      _elem_size
)
{
    return (const void*)( ((const char*)_base) + (_index * _elem_size) );
}

/**
 * @brief Whether `_first` strictly precedes `_second` under the ordering, in
 *        the requested direction.
 *
 * @param[in] _comparator  the ordering; must be non-NULL with a non-NULL
 *                         compare.
 * @param[in] _order       the direction; NONE behaves as ascending.
 * @param[in] _first       left operand; never NULL.
 * @param[in] _second      right operand; never NULL.
 * @return true when `_first` strictly precedes `_second` in the requested
 *         direction.
 *
 * Descending asks the same question with the operands exchanged, which is the
 * whole cost of direction: every algorithm asks only this, and none of them
 * contains a second code path for it.
 *
 * STRICT is the operative word. Returning false for equivalent elements is what
 * makes a stable algorithm stable, so no caller should relax it.
 */
D_STATIC_INLINE
bool
d_sort_precedes(
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order,
    const void*                      _first,
    const void*                      _second
)
{
    if (_order == D_SORT_ORDER_DESCENDING)
    {
        return (_comparator->compare(_second,
                                     _first,
                                     _comparator->context) < 0);
    }

    return (_comparator->compare(_first,
                                 _second,
                                 _comparator->context) < 0);
}

D_EXTERN_C_END

#endif  // DJINTERP_C_UTIL_SORT_COMMON_H
