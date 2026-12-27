/*******************************************************************************
* djinterp [render]                                                     dots3d.h
*
* Three numbers of each of many things, as dots in a space, each on a stem that
* stands on the floor where that is asked for.
*   The numbers are along the axes of a plot (plot3d.h); a dot is a ball, as
* large as there is much of it, or all alike and the smaller the more there are.
*
* HOW TO USE
* ----------
*     struct dj_dots3d_dot dots[200];
*
*     dots[0] = d_dots3d_dot_of(d_vec3d_make(3.5, 120.0, 18.0), 0u);
*     ...
*     plot.axes[0] = d_axis3d_over(0.0, 5.0, 5u, false, false);
*     ...
*     d_dots3d_lay(&plot, dots, 200u, false);
*
*     if (d_dots3d_stand(&plot, dots, 200u, true, stage))
*     {
*         d_plot3d_look(&plot, stage);
*         d_plot3d_frame(&plot, stage, &scene);
*         d_plot3d_show(&plot, stage, &scene);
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
* path:      /inc/djinterp/modules/render/c/dots3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOTS IN A SPACE
    ---------------
    1.  The type
         1.  dj_dots3d_dot
         2.  d_dots3d_dot_of
    2.  In a space
         1.  d_dots3d_lay
         2.  d_dots3d_stand
    3.  Where they are found
         1.  d_dots3d_order
         2.  d_dots3d_reach
*/

#ifndef DJINTERP_C_RENDER_DOTS3D_H
#define DJINTERP_C_RENDER_DOTS3D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./plot3d.h"             // dj_plot3d
#include "./stage3d.h"            // dj_stage3d
#include "./vec3d.h"              // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DOTS IN A SPACE
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_dots3d_dot
//   struct: a dot. What is under "found" is written when it is laid out.
struct dj_dots3d_dot
{
    struct dj_vec3d numbers;  // along, up and nearer
    double          much;     // how much there is of it, 0 or more; not a
                              // number where nobody knows
    uint32_t        hue;      // which of the look's series it is as
    bool            picked;   // it is lit
    struct dj_vec3d at;       // found: where in the space it is
    double          radius;   // found: how large
};

// 1.1.2
/**
 * @brief A dot with no size of its own.
 *
 * @param[in] _numbers  its three numbers, none of them missing.
 * @param[in] _hue      which of the look's series it is as, from 0.
 * @return it.
 */
D_STATIC_INLINE
struct dj_dots3d_dot
d_dots3d_dot_of(
    struct dj_vec3d _numbers,
    uint32_t        _hue
)
{
    struct dj_dots3d_dot dot;  // filled before it is read

    dot.numbers = _numbers;
    dot.much    = 0.0;
    dot.hue     = _hue;
    dot.picked  = false;
    dot.at      = _numbers;
    dot.radius  = 0.0;

    return dot;
}

// 1.2    In a space
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Says where every dot is, by the axes of a plot, and how large: as much
 *        of a ball as there is of it, or all alike.
 *
 * @param[in]     _plot   the plot.
 * @param[in,out] _dots   the dots.
 * @param[in]     _count  how many.
 * @param[in]     _sized  whether a dot is as large as there is much of it.
 */
void
d_dots3d_lay(
    const struct dj_plot3d* _plot,
    struct dj_dots3d_dot*   _dots,
    uint32_t                _count,
    bool                    _sized
);

// 1.2.2
/**
 * @brief Puts dots on a stage, each lit where it is picked, and their stems.
 *
 * @param[in]     _plot   the plot.
 * @param[in]     _dots   the dots, laid out.
 * @param[in]     _count  how many.
 * @param[in]     _stems  whether each stands on the floor.
 * @param[in,out] _stage  the stage.
 * @return true, or false without memory, some of them there.
 */
bool
d_dots3d_stand(
    const struct dj_plot3d*     _plot,
    const struct dj_dots3d_dot* _dots,
    uint32_t                    _count,
    bool                        _stems,
    struct dj_stage3d*          _stage
);

// 1.3    Where they are found
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Puts dots in an order, the farthest from the eye first. A pointer
 *        finds the last of what lies over it, which is then the nearest.
 *
 * @param[in]  _dots   the dots, laid out.
 * @param[in]  _count  how many.
 * @param[in]  _stage  the stage, looked at.
 * @param[out] _out    receives a dot's number for each.
 * @return true, or false without memory.
 */
bool
d_dots3d_order(
    const struct dj_dots3d_dot* _dots,
    uint32_t                    _count,
    const struct dj_stage3d*    _stage,
    uint32_t*                   _out
);

// 1.3.2
/**
 * @brief How large a dot is in the picture, for a pointer to find it: never
 *        smaller than a finger can.
 *
 * @param[in] _plot   the plot.
 * @param[in] _stage  the stage, looked at.
 * @param[in] _dot    the dot.
 * @return its radius there.
 */
double
d_dots3d_reach(
    const struct dj_plot3d*     _plot,
    const struct dj_stage3d*    _stage,
    const struct dj_dots3d_dot* _dot
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DOTS3D_H
