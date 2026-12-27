/*******************************************************************************
* djinterp [render]                                            chart2d_options.h
*
* What is chosen of any chart, and the words the choices are made in: how far
* its numbers go, when it has keys, which words are shown, and whether runs
* stand on one another.
*
* HOW TO USE
* ----------
*     struct dj_chart2d_options options;
*
*     d_chart2d_options_init(&options);
*     options.from = 0.0;
*     options.to   = 100.0;
*
* OPTIONS
* -------
*   dj_chart2d_options:
*     from   the number its scale begins at; not a number, for where a person
*            would begin
*     to     the number it ends at; likewise
*     zero   whether 0 is on the scale whatever the numbers are; a bar's always
*            has it; false
*     log    whether the scale goes up by powers of ten, where every number is
*            above 0; false
*     ruled  whether a line goes across at each number of the scale; true
*     keys   when the chart has keys: D_CHART2D_KEYS_FITTING for where more than
*            one run has no name of its own beside it, _ALWAYS or _NEVER
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/chart2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  What is chosen
         1.  dj_chart2d_words
         2.  dj_chart2d_keys
         3.  dj_chart2d_stack
         4.  dj_chart2d_options
         5.  d_chart2d_options_init
*/

#ifndef DJINTERP_C_RENDER_CHART2D_OPTIONS_H
#define DJINTERP_C_RENDER_CHART2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    What is chosen
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart2d_words
//   enum: which words are shown with the marks of a chart: their numbers, or
// their names.
enum dj_chart2d_words
{
    D_CHART2D_WORDS_NONE    = 0,
    D_CHART2D_WORDS_FITTING = 1,  // those that have room, where they are few
    D_CHART2D_WORDS_ALL     = 2   // those that have room, however many
};

// 1.1.2
// dj_chart2d_keys
//   enum: when a chart says what its colours are.
enum dj_chart2d_keys
{
    D_CHART2D_KEYS_NEVER   = 0,
    D_CHART2D_KEYS_FITTING = 1,  // where nothing else says it
    D_CHART2D_KEYS_ALWAYS  = 2
};

// 1.1.3
// dj_chart2d_stack
//   enum: whether the runs of a chart stand on one another.
enum dj_chart2d_stack
{
    D_CHART2D_STACK_NONE  = 0,  // each from nothing
    D_CHART2D_STACK_SUM   = 1,  // each from where the one before it ends
    D_CHART2D_STACK_SHARE = 2   // the same, in parts of all there is there
};

// 1.1.4
// dj_chart2d_options
//   struct: what is chosen of any chart; what each does is under OPTIONS above.
struct dj_chart2d_options
{
    double               from;
    double               to;
    bool                 zero;
    bool                 log;
    bool                 ruled;
    enum dj_chart2d_keys keys;
};

// 1.1.5
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_chart2d_options_init(
    struct dj_chart2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CHART2D_OPTIONS_H
