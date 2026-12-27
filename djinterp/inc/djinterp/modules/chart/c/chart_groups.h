/*******************************************************************************
* djinterp [chart]                                                chart_groups.h
*
* The rows of a frame in groups: those that have the same in some columns are
* together, in the order those columns are in - names by the order of their
* names, numbers from the least - and in each group the rows are in the order
* they had. What is missing is a group too, after the others.
*   With no columns to be apart by, all the rows are one group.
*
* HOW TO USE
* ----------
*     const char* by[2] = { "region", "year" };
*     struct dj_chart_groups groups;
*
*     d_chart_groups_init(&groups);
*
*     if (d_chart_groups_make(&groups, &frame, by, 2u, &fault))
*     {
*         for (uint32_t at = 0u; at < groups.count; ++at)
*         {
*             sum(d_chart_groups_rows(&groups, at),
*                 d_chart_groups_size(&groups, at));
*         }
*     }
*
*     d_chart_groups_release(&groups);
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_groups.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GROUPS
    ------
    1.  The type
         1.  D_CHART_GROUPS_BY
         2.  dj_chart_groups
    2.  Their life
         1.  d_chart_groups_init
         2.  d_chart_groups_release
         3.  d_chart_rows_sort
         4.  d_chart_groups_make
    3.  One of them
         1.  d_chart_groups_size
         2.  d_chart_groups_rows
*/

#ifndef DJINTERP_C_CHART_GROUPS_H
#define DJINTERP_C_CHART_GROUPS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart_fault.h"        // dj_chart_fault
#include "./chart_frame.h"        // dj_chart_frame
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  GROUPS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// D_CHART_GROUPS_BY
//   constant: how many columns rows can be apart by.
#define D_CHART_GROUPS_BY 8u

// 1.1.2
// dj_chart_groups
//   struct: a frame's rows, group by group.
struct dj_chart_groups
{
    uint32_t* rows;    // which rows, those of a group together
    uint32_t* starts;  // where in them each group begins, and where the last
                       // one ends
    uint32_t* of;      // which group each of the frame's rows is in
    uint32_t  count;
};

// 1.2    Their life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins with none, and no memory.
 *
 * @param[out] _groups  the groups.
 */
D_STATIC_INLINE
void
d_chart_groups_init(
    struct dj_chart_groups* _groups
)
{
    _groups->rows   = NULL;
    _groups->starts = NULL;
    _groups->of     = NULL;
    _groups->count  = 0u;

    return;
}

// 1.2.2
/**
 * @brief Frees their memory, and leaves none.
 *
 * @param[in,out] _groups  the groups.
 */
void
d_chart_groups_release(
    struct dj_chart_groups* _groups
);

// 1.2.3
/**
 * @brief Puts rows in the order of a column's numbers, those that have the same
 *        as they were, and those that have none last.
 *
 * @param[in]     _column   the column; names are in their own order.
 * @param[in]     _falling  whether the greatest is first.
 * @param[in]     _rows     how many rows there are.
 * @param[in,out] _order    the rows, in an order.
 * @param[out]    _spare    as much room again.
 */
void
d_chart_rows_sort(
    const struct dj_chart_column* _column,
    bool                          _falling,
    uint32_t                      _rows,
    uint32_t*                     _order,
    uint32_t*                     _spare
);

// 1.2.4
/**
 * @brief Finds the groups of a frame's rows.
 *
 * @param[in,out] _groups  the groups.
 * @param[in]     _frame   the frame.
 * @param[in]     _by      the columns they are apart by, D_CHART_GROUPS_BY at
 *                         the most.
 * @param[in]     _count   how many; 0 for one group.
 * @param[in,out] _fault   receives why, where it could not be done; may be
 *                         NULL.
 * @return true, or false where there is no such column, or no memory, and
 *         _groups empty.
 */
bool
d_chart_groups_make(
    struct dj_chart_groups*      _groups,
    const struct dj_chart_frame* _frame,
    const char* const*           _by,
    uint32_t                     _count,
    struct dj_chart_fault*       _fault
);

// 1.3    One of them
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief How many rows a group has.
 *
 * @param[in] _groups  the groups.
 * @param[in] _at      which.
 * @return it, one or more.
 */
D_STATIC_INLINE
uint32_t
d_chart_groups_size(
    const struct dj_chart_groups* _groups,
    uint32_t                      _at
)
{
    return _groups->starts[_at + 1u] - _groups->starts[_at];
}

// 1.3.2
/**
 * @brief The rows of a group.
 *
 * @param[in] _groups  the groups.
 * @param[in] _at      which.
 * @return them, in the order they have in the frame.
 */
D_STATIC_INLINE
const uint32_t*
d_chart_groups_rows(
    const struct dj_chart_groups* _groups,
    uint32_t                      _at
)
{
    return _groups->rows + _groups->starts[_at];
}

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_GROUPS_H
