/*******************************************************************************
* djinterp [render]                                                  heights3d.h
*
* Numbers over a floor, as a landscape: along, and one row behind another, each
* as high as it says. It is a mesh with a shade at every number, which a stage
* has a colour for (d_stage3d_colors), and the lines from number to number that
* lie on it. Where a number is missing there is a hole.
*
* HOW TO USE
* ----------
*     const struct dj_heights3d land = d_heights3d_of(numbers, 40u, 30u);
*     struct dj_mesh3d          mesh;
*
*     d_mesh3d_init(&mesh);
*     d_heights3d_add_faces(&land, &mesh);
*     d_stage3d_add(stage, &mesh, d_stage3d_surface_of(any), false);
*     d_heights3d_add_lines(&land, 0.007, &mesh);
*     d_stage3d_add(stage, &mesh, d_stage3d_surface_flat(ink), false);
*     d_stage3d_look(stage, land.low, land.high, &eye, 640.0, 440.0, paper,
*                    ink);
*
* OPTIONS
* -------
*   A dj_heights3d's fields once it is made: the box it is in, how high a number
* is there, which way its rows go.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/heights3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NUMBERS OVER A FLOOR
    --------------------
    1.  The type
         1.  dj_heights3d
    2.  Making one
         1.  d_heights3d_of
    3.  Where a number is
         1.  d_heights3d_at
         2.  d_heights3d_place
2.  ITS MESH
    --------
    1.  Faces and lines
         1.  d_heights3d_add_faces
         2.  d_heights3d_add_lines
3.  ON A STAGE
    ----------
    1.  Drawn, and found
         1.  d_heights3d_stand
         2.  d_heights3d_order
*/

#ifndef DJINTERP_C_RENDER_HEIGHTS3D_H
#define DJINTERP_C_RENDER_HEIGHTS3D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./mesh3d.h"             // dj_mesh3d
#include "./palette2d.h"          // dj_palette2d
#include "./scale2d.h"            // dj_scale2d
#include "./stage3d.h"            // dj_stage3d
#include "./vec3d.h"              // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  NUMBERS OVER A FLOOR
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_heights3d
//   struct: numbers by where they are, and the box they are in. It holds no
// memory.
struct dj_heights3d
{
    const double*     numbers;  // row by row, which outlive it; not a number
                                // where one is missing
    uint32_t          columns;  // how many go along: at least two
    uint32_t          rows;     // how many go behind one another: at least two
    bool              behind;   // a row is behind the one before it, and not
                                // before it: no
    bool              whole;    // no number has a fraction
    double            least;    // of the numbers; more than the most for none
    double            most;
    struct dj_scale2d scale;    // how high a number is: 0 to 1 of the box
    struct dj_vec3d   low;      // the box
    struct dj_vec3d   high;
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Finds how far some numbers reach, and gives them a box: 2 wide, 1.05
 *        high, and as deep as goes with how many rows there are.
 *
 * @param[in] _numbers  the numbers, row by row.
 * @param[in] _columns  how many go along.
 * @param[in] _rows     how many rows there are.
 * @return them.
 */
struct dj_heights3d
d_heights3d_of(
    const double* _numbers,
    uint32_t      _columns,
    uint32_t      _rows
);

// 1.3    Where a number is
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A number.
 *
 * @param[in] _land    the numbers.
 * @param[in] _column  how far along.
 * @param[in] _row     which row.
 * @return it; not one where it is missing.
 */
D_STATIC_INLINE
double
d_heights3d_at(
    const struct dj_heights3d* _land,
    uint32_t                   _column,
    uint32_t                   _row
)
{
    return _land->numbers[((size_t)_row * _land->columns) + _column];
}

// 1.3.2
/**
 * @brief Where a height is over a place of the floor.
 *
 * @param[in] _land    the numbers.
 * @param[in] _column  how far along.
 * @param[in] _row     which row.
 * @param[in] _height  the height, as the numbers have it.
 * @return it.
 */
struct dj_vec3d
d_heights3d_place(
    const struct dj_heights3d* _land,
    uint32_t                   _column,
    uint32_t                   _row,
    double                     _height
);


//==============================================================================
// 2.  ITS MESH
//==============================================================================

// 2.1    Faces and lines
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Adds the numbers as a landscape, a shade at each: 0 for the least, 1
 *        for the most.
 *
 * @param[in]     _land  the numbers.
 * @param[in,out] _mesh  the mesh.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_heights3d_add_faces(
    const struct dj_heights3d* _land,
    struct dj_mesh3d*          _mesh
);

// 2.1.2
/**
 * @brief Adds the lines of a landscape, from number to number, along it and
 *        behind.
 *
 * @param[in]     _land   the numbers.
 * @param[in]     _thick  how thick they are.
 * @param[in,out] _mesh   the mesh.
 * @return true, or false without memory, some of them added.
 */
bool
d_heights3d_add_lines(
    const struct dj_heights3d* _land,
    double                     _thick,
    struct dj_mesh3d*          _mesh
);


//==============================================================================
// 3.  ON A STAGE
//==============================================================================

// 3.1    Drawn, and found
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Puts a landscape on a stage: its faces, in the colours of how high
 *        they are, and the lines from number to number.
 *
 * @param[in]     _land     the numbers.
 * @param[in]     _palette  the colours.
 * @param[in]     _lines    whether there are lines.
 * @param[in,out] _stage    the stage.
 * @return true, or false without memory, some of it there.
 */
bool
d_heights3d_stand(
    const struct dj_heights3d* _land,
    const struct dj_palette2d* _palette,
    bool                       _lines,
    struct dj_stage3d*         _stage
);

// 3.1.2
/**
 * @brief Puts the places of a landscape in an order, the farthest from the eye
 *        first; those where a number is missing are left out. A pointer finds
 *        the last of what lies over it, which is then the nearest.
 *
 * @param[in]  _land   the numbers.
 * @param[in]  _stage  the stage, looked at.
 * @param[out] _out    receives the places' numbers, as many as there are
 *                     numbers at the most: a row's number times how many go
 *                     along, and how far along.
 * @param[out] _count  receives how many.
 * @return true, or false without memory.
 */
bool
d_heights3d_order(
    const struct dj_heights3d* _land,
    const struct dj_stage3d*   _stage,
    uint32_t*                  _out,
    uint32_t*                  _count
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_HEIGHTS3D_H
