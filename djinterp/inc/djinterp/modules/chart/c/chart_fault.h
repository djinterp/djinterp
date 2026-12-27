/*******************************************************************************
* djinterp [chart]                                                 chart_fault.h
*
* What kept a chart from being made, said for a person: which of its layers it
* was in, and in words what was asked for and what there is.
*   A function that can fail is false then, and has said why: in the fault of
* the table or of the chart it was making, or in one that it was given. What is
* said first stays, for what goes wrong after it is mostly for want of that.
*
* HOW TO USE
* ----------
*     if (!d_chart_draw(&chart, &scene))
*     {
*         // "there is no column 'contry'; there is 'country'"
*         fprintf(stderr, "%s\n", chart.fault.text);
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
* path:      /inc/djinterp/modules/chart/c/chart_fault.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FAULTS
    ------
    1.  The type
         1.  dj_chart_fault_code
         2.  D_CHART_NO_LAYER
         3.  dj_chart_fault
    2.  Saying one
         1.  d_chart_fault_init
         2.  d_chart_fault_say
         3.  d_chart_fault_memory
*/

#ifndef DJINTERP_C_CHART_FAULT_H
#define DJINTERP_C_CHART_FAULT_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FAULTS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_fault_code
//   enum: what kind of thing it was.
enum dj_chart_fault_code
{
    D_CHART_FAULT_NONE    = 0,
    D_CHART_FAULT_MEMORY  = 1,  // there was none left
    D_CHART_FAULT_COLUMN  = 2,  // a column the data has not got
    D_CHART_FAULT_TYPE    = 3,  // one of a type that will not do
    D_CHART_FAULT_CHANNEL = 4,  // a mark was not told what it is drawn by
    D_CHART_FAULT_ASK     = 5   // what was asked for can not be
};

// 1.1.2
// D_CHART_NO_LAYER, D_CHART_FAULT_TEXT
//   constants: the layer of a fault that is in none; and how many bytes its
// words may take, with the one that ends them.
#define D_CHART_NO_LAYER   ((uint32_t)-1)
#define D_CHART_FAULT_TEXT 224

// 1.1.3
// dj_chart_fault
//   struct: what kept a chart from being made.
struct dj_chart_fault
{
    enum dj_chart_fault_code code;
    uint32_t                 layer;  // which of the chart's, from 0
    char                     text[D_CHART_FAULT_TEXT];
};

// 1.2    Saying one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins with nothing wrong.
 *
 * @param[out] _fault  the fault.
 */
D_STATIC_INLINE
void
d_chart_fault_init(
    struct dj_chart_fault* _fault
)
{
    _fault->code    = D_CHART_FAULT_NONE;
    _fault->layer   = D_CHART_NO_LAYER;
    _fault->text[0] = 0;

    return;
}

// 1.2.2
/**
 * @brief Says what is wrong, where nothing was before it.
 *
 * @param[in,out] _fault   receives it; may be NULL.
 * @param[in]     _code    what kind of thing it is.
 * @param[in]     _format  the words, as printf has them.
 * @param[in]     ...      what goes in them.
 * @return false, always, for the function that failed to give in its turn.
 */
bool
d_chart_fault_say(
    struct dj_chart_fault*   _fault,
    enum dj_chart_fault_code _code,
    const char*              _format,
    ...
);

// 1.2.3
/**
 * @brief Says that there was no memory.
 *
 * @param[in,out] _fault  receives it; may be NULL.
 * @return false, always.
 */
bool
d_chart_fault_memory(
    struct dj_chart_fault* _fault
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_FAULT_H
