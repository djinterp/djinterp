/*******************************************************************************
* djinterp [render]                                            lines2d_options.h
*
* How lines are drawn: the options of lines2d.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_lines2d_options options;
*
*     d_lines2d_options_init(&options);
*     options.course = D_PATH2D_COURSE_SMOOTH;
*
* OPTIONS
* -------
*   dj_lines2d_options:
*     area     whether what is under a line is drawn too, for parts that add up;
*              the chart then has 0 on its scale; false
*     stack    whether areas stand on one another (chart2d_options.h);
*              D_CHART2D_STACK_NONE
*     course   how a line goes from a number to the next (path2d_shapes.h);
*              D_PATH2D_COURSE_STRAIGHT
*     markers  whether every number has a dot; false
*     words    whether each line has its name and its last number where it ends:
*              D_CHART2D_WORDS_NONE for neither, or else where the lines are few
*              and end apart, and keys for those that do not;
*              D_CHART2D_WORDS_FITTING
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/lines2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How lines are drawn
         1.  dj_lines2d_options
         2.  d_lines2d_options_init
*/

#ifndef DJINTERP_C_RENDER_LINES2D_OPTIONS_H
#define DJINTERP_C_RENDER_LINES2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart2d_options.h"    // dj_chart2d_stack
#include "./path2d_shapes.h"      // dj_path2d_course


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How lines are drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_lines2d_options
//   struct: how lines are drawn; what each does is under OPTIONS above.
struct dj_lines2d_options
{
    bool                  area;
    enum dj_chart2d_stack stack;
    enum dj_path2d_course course;
    bool                  markers;
    enum dj_chart2d_words words;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_lines2d_options_init(
    struct dj_lines2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_LINES2D_OPTIONS_H
