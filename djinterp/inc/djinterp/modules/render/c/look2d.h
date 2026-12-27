/*******************************************************************************
* djinterp [render]                                                     look2d.h
*
* What the words and the lines of a picture look like: its paints, how large its
* text is, its font, and what its parts are called. What writes about a picture
* takes one, so that a title, a key and an axis belong together (captions2d.h,
* axes2d.h, axes3d.h).
*   A look is made of a palette, and every field can be set to something else
* after. A paint may have a token, for a target that shows a colour by its name
* (scene2d_svg.h), and a part a role, for a program that finds what was drawn by
* what it is.
*
* HOW TO USE
* ----------
*     const struct dj_palette2d colors = d_palette2d_of_paper(white);
*     struct dj_look2d          look   = d_look2d_of(&colors);
*
*     look.text = 13.0;
*     d_look2d_open(&look, "Sales", scene);
*     word->fill = look.quiet;
*
* OPTIONS
* -------
*   A dj_look2d's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/look2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOOKS
    -----
    1.  The types
         1.  dj_look2d_roles
         2.  dj_look2d
    2.  Making one
         1.  d_look2d_of
    3.  With one
         1.  d_look2d_open
         2.  d_look2d_series
         3.  d_look2d_on
*/

#ifndef DJINTERP_C_RENDER_LOOK2D_H
#define DJINTERP_C_RENDER_LOOK2D_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./palette2d.h"          // dj_palette2d
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LOOKS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_look2d_roles
//   struct: what the parts of a picture are called: the program's own numbers,
// 0 for none.
struct dj_look2d_roles
{
    uint32_t title;
    uint32_t about;   // what is said under it
    uint32_t key;     // what a colour stands for
    uint32_t grid;    // a line behind the marks
    uint32_t axis;    // the line they stand on, and all that is along it
    uint32_t tick;    // a word along it
    uint32_t rule;    // a line at a number that someone asked for
    uint32_t label;   // its name, and any beside a mark
    uint32_t series;  // the marks of a run, together
    uint32_t mark;    // one of them: a bar, a line, a dot, a part, a cell
    uint32_t point;   // a dot at one of a line's numbers
    uint32_t under;   // the area under a line
    uint32_t room;    // the room a pointer finds a mark by
    uint32_t trend;   // a line through dots
    uint32_t total;   // the number of a whole
    uint32_t node;    // a thing with its name, among others
    uint32_t link;    // a line from one to another
};

// 1.1.2
// dj_look2d
//   struct: what words and lines look like.
struct dj_look2d
{
    struct dj_palette2d     palette;
    struct dj_scene2d_paint ink;    // what is read first
    struct dj_scene2d_paint quiet;  // what is read second
    struct dj_scene2d_paint grid;   // what is behind everything
    struct dj_scene2d_paint axis;   // where a scale stands
    struct dj_scene2d_paint paper;  // what is under it all, and between marks
                                    // that touch
    struct dj_scene2d_paint other;  // what has no hue of its own
    struct dj_scene2d_paint series[D_PALETTE2D_SERIES];
    double                  text;   // the size of its text: 12
    double                  title;  // of its title: 16
    const char*             font;   // a style sheet's list of families
    struct dj_look2d_roles  roles;
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The look of a palette: its paints with no token, its parts with no
 *        role.
 *
 * @param[in] _palette  the palette.
 * @return it.
 */
D_STATIC_INLINE
struct dj_look2d
d_look2d_of(
    const struct dj_palette2d* _palette
)
{
    struct dj_look2d look;  // filled before it is read

    look.palette      = *_palette;
    look.ink          = d_scene2d_paint_solid(_palette->ink,
                                              0u);
    look.quiet        = d_scene2d_paint_solid(_palette->quiet,
                                              0u);
    look.grid         = d_scene2d_paint_solid(_palette->grid,
                                              0u);
    look.axis         = d_scene2d_paint_solid(_palette->axis,
                                              0u);
    look.paper        = d_scene2d_paint_solid(_palette->paper,
                                              0u);
    look.text         = 12.0;
    look.title        = 16.0;
    look.font         = "system-ui, sans-serif";
    look.roles.title  = 0u;
    look.roles.about  = 0u;
    look.roles.key    = 0u;
    look.roles.grid   = 0u;
    look.roles.axis   = 0u;
    look.roles.tick   = 0u;
    look.roles.rule   = 0u;
    look.roles.label  = 0u;
    look.roles.series = 0u;
    look.roles.mark   = 0u;
    look.roles.point  = 0u;
    look.roles.under  = 0u;
    look.roles.room   = 0u;
    look.roles.trend  = 0u;
    look.roles.total  = 0u;
    look.roles.node   = 0u;
    look.roles.link   = 0u;
    look.other        = d_scene2d_paint_solid(_palette->other,
                                              0u);

    for (uint32_t at = 0u; at < D_PALETTE2D_SERIES; ++at)
    {
        look.series[at] = d_scene2d_paint_solid(_palette->series[at],
                                                0u);
    }

    return look;
}

// 1.3    With one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Begins a picture: its title, its font and its paper.
 *
 * @param[in]     _look   the look.
 * @param[in]     _title  what the picture is called; "" for nothing.
 * @param[in,out] _scene  the scene.
 */
void
d_look2d_open(
    const struct dj_look2d* _look,
    const char*             _title,
    struct dj_scene2d*      _scene
);

// 1.3.2
/**
 * @brief The paint of a series, or of a group.
 *
 * @param[in] _look  the look.
 * @param[in] _at    which, from 0, by its place in the data.
 * @return it; one grey for all that come after the last with a hue.
 */
D_STATIC_INLINE
struct dj_scene2d_paint
d_look2d_series(
    const struct dj_look2d* _look,
    uint32_t                _at
)
{
    return (_at < D_PALETTE2D_SERIES) ? _look->series[_at] : _look->other;
}

// 1.3.3
/**
 * @brief What is written on a colour, so that it can be read.
 *
 * @param[in] _color  what is behind the words.
 * @return its paint: white or near black.
 */
D_STATIC_INLINE
struct dj_scene2d_paint
d_look2d_on(
    struct dj_color_rgba_u8 _color
)
{
    return d_scene2d_paint_solid(d_palette2d_ink_on(_color),
                                 0u);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_LOOK2D_H
