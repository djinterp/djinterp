/*******************************************************************************
* djinterp [chart]                                                  chart_step.h
*
* What is done to a table before it is drawn, a step at a time, each of which
* makes a table of the one before it: only some of its rows, their sums, bins, a
* stack.
*   A step is a function and what it is told, as a value: some are here, and a
* program's own is one that it fills in. Whatever it does, it is told which
* columns its rows go together by, and it keeps those; a chart of many panels
* adds the columns that the panels are by, so that a sum is one panel's.
*   What a step makes it calls after what it was made of:
* d_chart_summary("units", D_CHART_SUM) makes a column "units_sum".
*
* HOW TO USE
* ----------
*     // how many of each kind are how heavy
*     struct dj_chart_step steps[2];
*
*     steps[0] = d_chart_binned("weight", 20.0);
*     steps[1] = d_chart_step_by(d_chart_summary(NULL, D_CHART_COUNT),
*                                "weight_from");
*     steps[1] = d_chart_step_by(steps[1], "weight_to");
*     steps[1] = d_chart_step_by(steps[1], "kind");
*
*     if (d_chart_steps_run(steps, 2u, &frame, &made))
*     {
*         // made has "weight_from", "weight_to", "kind" and "count"
*     }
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
* path:      /inc/djinterp/modules/chart/c/chart_step.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A STEP
    ------
    1.  The types
         1.  dj_chart_step_fn
         2.  dj_chart_pick_fn
         3.  dj_chart_number_fn
         4.  dj_chart_step
    2.  Running them
         1.  d_chart_steps_run
    3.  Making one
         1.  d_chart_step_of
         2.  d_chart_step_by
         3.  d_chart_step_as
         4.  d_chart_step_keeps
2.  SOME OF ITS ROWS
    ----------------
    1.  Which of them
         1.  d_chart_within
         2.  d_chart_where
    2.  In what order
         1.  d_chart_sorted
         2.  d_chart_ranked
3.  WHAT THEY COME TO
    -----------------
    1.  Which numbers
         1.  dj_chart_summary_kind
    2.  Finding them
         1.  d_chart_summary
4.  MORE COLUMNS
    ------------
    1.  Beside those there are
         1.  d_chart_made
    2.  Bins
         1.  d_chart_binned
         2.  d_chart_binned_wide
         3.  d_chart_binned_time
    3.  Stacks
         1.  dj_chart_stack_kind
         2.  d_chart_stacked
    4.  Rows that are not there
         1.  d_chart_filled
    5.  Columns side by side
         1.  d_chart_folded
*/

#ifndef DJINTERP_C_CHART_STEP_H
#define DJINTERP_C_CHART_STEP_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart_frame.h"        // dj_chart_frame
#include "./chart_groups.h"       // D_CHART_GROUPS_BY
#include "./chart_time.h"         // dj_chart_period
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A STEP
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
struct dj_chart_step;

// dj_chart_step_fn
//   callback: makes a table of another. _out is empty, and is the step's to
// fill; where it is false it has said why in the fault of that, whose columns
// are then released.
typedef bool (*dj_chart_step_fn)(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
);

// 1.1.2
// dj_chart_pick_fn
//   callback: whether a row stays.
typedef bool (*dj_chart_pick_fn)(
    const struct dj_chart_frame* _frame,
    uint32_t                     _row,
    const void*                  _how
);

// 1.1.3
// dj_chart_number_fn
//   callback: a number for a row; one that is not a number where it has none.
typedef double (*dj_chart_number_fn)(
    const struct dj_chart_frame* _frame,
    uint32_t                     _row,
    const void*                  _how
);

// 1.1.4
// dj_chart_step
//   struct: a step, and what it is told. A program's own has a function of its
// own in run, and reads of the rest what it will. The texts outlive it; a chart
// that is given one keeps its own.
struct dj_chart_step
{
    dj_chart_step_fn       run;
    const char*            of;                     // the column it is about
    const char*            to;                     // the last, where it is
                                                   // about several
    const char*            along;                  // the column it goes along
    const char*            as;                     // what it calls what it
                                                   // makes; NULL for a name
                                                   // after what that is made of
    const char*            by[D_CHART_GROUPS_BY];  // the columns whose same
                                                   // rows go together
    uint32_t               by_count;
    uint32_t               kind;                   // which of its ways
    bool                   keeps;                  // every row stays, and has
                                                   // beside it what was found
                                                   // of those it goes with
    bool                   falling;                // the greatest is first
    double                 numbers[2];
    struct dj_chart_period period;
    dj_chart_pick_fn       picks;
    dj_chart_number_fn     makes;
    const void*            how;                    // what a program's function
                                                   // is given
};

// 1.2    Running them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Does some steps to a table, one after another.
 *
 * @param[in]     _steps  the steps; may be NULL only where _count is 0.
 * @param[in]     _count  how many; for none the table is copied.
 * @param[in]     _from   the table, which stays as it is.
 * @param[in,out] _out    an empty frame, which receives what the last of them
 *                        makes.
 * @return true, or false where one of them could not be, and _out empty.
 */
bool
d_chart_steps_run(
    const struct dj_chart_step*  _steps,
    uint32_t                     _count,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
);

// 1.3    Making one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A step that is told nothing yet, for a program to fill in.
 *
 * @param[in] _run  what it does.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart_step
d_chart_step_of(
    dj_chart_step_fn _run
)
{
    struct dj_chart_step step;

    step.run        = _run;
    step.of         = NULL;
    step.to         = NULL;
    step.along      = NULL;
    step.as         = NULL;
    step.by_count   = 0u;
    step.kind       = 0u;
    step.keeps      = false;
    step.falling    = false;
    step.numbers[0] = 0.0;
    step.numbers[1] = 0.0;
    step.period     = d_chart_period_of(D_CHART_SECONDS,
                                        1.0);
    step.picks      = NULL;
    step.makes      = NULL;
    step.how        = NULL;

    for (uint32_t at = 0u; at < D_CHART_GROUPS_BY; ++at)
    {
        step.by[at] = NULL;
    }

    return step;
}

// 1.3.2
/**
 * @brief A step whose rows go together by one column more.
 *
 * @param[in] _step    the step.
 * @param[in] _column  the column.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart_step
d_chart_step_by(
    struct dj_chart_step _step,
    const char*          _column
)
{
    if (_step.by_count < D_CHART_GROUPS_BY)
    {
        _step.by[_step.by_count] = _column;
    }

    // one too many is counted, for the step to say so
    ++_step.by_count;

    return _step;
}

// 1.3.3
/**
 * @brief A step that calls what it makes something else.
 *
 * @param[in] _step  the step.
 * @param[in] _name  what: the name of the column it makes, or what the names of
 *                   all of them begin with.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart_step
d_chart_step_as(
    struct dj_chart_step _step,
    const char*          _name
)
{
    _step.as = _name;

    return _step;
}

// 1.3.4
/**
 * @brief A step that leaves every row there, with what it found beside it.
 *
 * @param[in] _step  the step: a summary, for a row to be held against those it
 *                   goes with.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart_step
d_chart_step_keeps(
    struct dj_chart_step _step
)
{
    _step.keeps = true;

    return _step;
}


//==============================================================================
// 2.  SOME OF ITS ROWS
//==============================================================================

// 2.1    Which of them
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The rows whose number in a column is in a range, its ends in it.
 *
 * @param[in] _of    the column.
 * @param[in] _from  the least; d_chart_missing() for no least.
 * @param[in] _to    the most; d_chart_missing() for no most.
 * @return the step.
 */
struct dj_chart_step
d_chart_within(
    const char* _of,
    double      _from,
    double      _to
);

// 2.1.2
/**
 * @brief The rows a program's function says stay.
 *
 * @param[in] _picks  the function.
 * @param[in] _how    what it is given, which outlives the step; may be NULL.
 * @return the step.
 */
struct dj_chart_step
d_chart_where(
    dj_chart_pick_fn _picks,
    const void*      _how
);

// 2.2    In what order
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief The rows in the order of a column, for what is drawn first and what
 *        over it.
 *
 * @param[in] _of       the column.
 * @param[in] _falling  whether the greatest is first.
 * @return the step.
 */
struct dj_chart_step
d_chart_sorted(
    const char* _of,
    bool        _falling
);

// 2.2.2
/**
 * @brief The names of a column in the order of what another comes to for each:
 *        the longest bar first.
 *
 * @param[in] _names    the column of names.
 * @param[in] _of       the column that is summed.
 * @param[in] _falling  whether the greatest is first.
 * @return the step.
 */
struct dj_chart_step
d_chart_ranked(
    const char* _names,
    const char* _of,
    bool        _falling
);


//==============================================================================
// 3.  WHAT THEY COME TO
//==============================================================================

// 3.1    Which numbers
//------------------------------------------------------------------------------
// 3.1.1
// dj_chart_summary_kind
//   enum: what is found of some numbers, a bit each. What a step makes of a
// column is called after it and this: "units_sum".
enum dj_chart_summary_kind
{
    D_CHART_COUNT      = 0x0001,  // "count": how many there are
    D_CHART_SUM        = 0x0002,  // "sum"
    D_CHART_MEAN       = 0x0004,  // "mean"
    D_CHART_SPREAD     = 0x0008,  // "spread": how far from it they are, the
                                  // standard deviation of a sample
    D_CHART_LEAST      = 0x0010,  // "least"
    D_CHART_LOW        = 0x0020,  // "low": a quarter are less
    D_CHART_MIDDLE     = 0x0040,  // "middle": half are
    D_CHART_HIGH       = 0x0080,  // "high": three quarters are
    D_CHART_MOST       = 0x0100,  // "most"
    D_CHART_NEAR_LEAST = 0x0200,  // "near_least": the least that is no farther
                                  // from low than one and a half times as far
                                  // as high is
    D_CHART_NEAR_MOST  = 0x0400,  // "near_most": the most so near to high
    D_CHART_FIRST      = 0x0800,  // "first": of their rows in their order
    D_CHART_LAST       = 0x1000,  // "last"
    D_CHART_BOX        = 0x06e0   // the five of a box and its whiskers
};

// 3.2    Finding them
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief What the numbers of a column come to: a row for all, or one for each
 *        that go together.
 *
 * @param[in] _of     the column; NULL to count rows, whatever they have, in a
 *                    column "count".
 * @param[in] _kinds  bits of dj_chart_summary_kind.
 * @return the step.
 */
struct dj_chart_step
d_chart_summary(
    const char* _of,
    uint32_t    _kinds
);


//==============================================================================
// 4.  MORE COLUMNS
//==============================================================================

// 4.1    Beside those there are
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief A column more, whose numbers a program's function finds.
 *
 * @param[in] _as     what it is called.
 * @param[in] _makes  the function.
 * @param[in] _how    what it is given, which outlives the step; may be NULL.
 * @return the step.
 */
struct dj_chart_step
d_chart_made(
    const char*        _as,
    dj_chart_number_fn _makes,
    const void*        _how
);

// 4.2    Bins
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Where the bin that each row is in begins and ends: two columns more,
 *        "_from" and "_to".
 *
 * @param[in] _of      the column.
 * @param[in] _wanted  about how many bins; 0 for as many as the numbers are
 *                     worth.
 * @return the step.
 */
struct dj_chart_step
d_chart_binned(
    const char* _of,
    double      _wanted
);

// 4.2.2
/**
 * @brief The same, of bins that are so wide.
 *
 * @param[in] _of    the column.
 * @param[in] _wide  how wide, above 0.
 * @return the step.
 */
struct dj_chart_step
d_chart_binned_wide(
    const char* _of,
    double      _wide
);

// 4.2.3
/**
 * @brief The same, of a column of times: a month to a bin, a week, or six
 *        hours.
 *
 * @param[in] _of    the column.
 * @param[in] _unit  what they are counted in.
 * @param[in] _each  how many of it to a bin.
 * @return the step.
 */
struct dj_chart_step
d_chart_binned_time(
    const char*        _of,
    enum dj_chart_unit _unit,
    double             _each
);

// 4.3    Stacks
//------------------------------------------------------------------------------
// 4.3.1
// dj_chart_stack_kind
//   enum: how what goes together is laid end to end.
enum dj_chart_stack_kind
{
    D_CHART_STACK_APART   = 0,  // up from 0, and what is below it down from 0
    D_CHART_STACK_RUNNING = 1,  // each from where the one before it ended, and
                                // back for one below 0
    D_CHART_STACK_SHARE   = 2,  // as parts of what they come to, from 0 to 1
    D_CHART_STACK_CENTRED = 3   // as many above 0 as below it
};

// 4.3.2
/**
 * @brief The numbers of rows that go together, laid end to end: three columns
 *        more, where each begins, "_from", where it ends, "_to", and what part
 *        it is of them all, "_share".
 *
 * @param[in] _of     the numbers.
 * @param[in] _along  the column whose order they are laid in; NULL for the
 *                    order they are in.
 * @param[in] _kind   how.
 * @return the step.
 */
struct dj_chart_step
d_chart_stacked(
    const char*              _of,
    const char*              _along,
    enum dj_chart_stack_kind _kind
);

// 4.4    Rows that are not there
//------------------------------------------------------------------------------
// 4.4.1
/**
 * @brief A row for every group at every place there is along a column, for a
 *        stack whose parts are not all there, or a line that is to fall to
 *        nothing.
 *
 * @param[in] _of     the numbers.
 * @param[in] _along  the column whose places all of them have.
 * @param[in] _with   the number of a row that was not there; d_chart_missing()
 *                    for none.
 * @return the step.
 */
struct dj_chart_step
d_chart_filled(
    const char* _of,
    const char* _along,
    double      _with
);

// 4.5    Columns side by side
//------------------------------------------------------------------------------
// 4.5.1
/**
 * @brief Many columns side by side as one, and beside it which of them each
 *        number was in: a year's apples and pears in two rows, and not in two
 *        columns.
 *
 * @param[in] _first    the first of the columns, by their order in the table.
 * @param[in] _last     the last.
 * @param[in] _names    what the column that says which it was is called.
 * @param[in] _numbers  what the column of all their numbers is.
 * @return the step.
 */
struct dj_chart_step
d_chart_folded(
    const char* _first,
    const char* _last,
    const char* _names,
    const char* _numbers
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_STEP_H
