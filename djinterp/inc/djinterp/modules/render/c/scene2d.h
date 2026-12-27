/*******************************************************************************
* djinterp [render]                                                    scene2d.h
*
* A picture as what is in it, for whatever draws it: groups, boxes with round
* corners, circles, paths, lines of text and pictures, each with its fill, its
* line and its shadow. Nothing in it is a pixel. One is made once, and is then
* drawn as pixels (scene2d_draw.h), written as SVG (scene2d_svg.h), put in the
* cells of a terminal (scene2d_cells.h), or read item by item by a target of the
* program's own (dj_scene2d_walk).
*   The items stand in a row in the order they are drawn, each group followed by
* what is in it, so a target reads a scene from its beginning to its end. What
* an item has a variable amount of, points and letters and colours, is in rows
* of the scene's own.
*   An item can say what it shows. ref is the thing it draws, role the part of
* it that it is, key where its text came from: numbers whose meaning is the
* program's, 0 for none, by which an item is found again, picked by a pointer,
* or changed while a page shows it. A colour can carry one too, its token, for a
* target that lets the colour of that name change; a target that writes names
* asks the program for them.
*   A scene that memory ran out for is lost: what did not fit is left out, and
* d_scene2d_is_whole says so once for all of it.
*
* HOW TO USE
* ----------
*     struct dj_scene2d scene;
*
*     d_scene2d_init(&scene);
*     d_scene2d_begin(&scene, DOOR, 40.0, 25.0);   // a number of one's own
*
*     struct dj_scene2d_item* body =
*         d_scene2d_rect(&scene, 0.0, 0.0, 140.0, 90.0, 6.0);
*
*     body->fill = d_scene2d_paint_solid(color, 0u);
*     d_scene2d_text(&scene, 70.0, 50.0, "Door", 4u, 13.0, 600,
*                    D_SCENE2D_ANCHOR_MIDDLE);
*     d_scene2d_end(&scene);
*     d_scene2d_set_view(&scene, 0.0, 0.0, 220.0, 140.0);
*     d_scene2d_finish(&scene);
*     ...
*     d_scene2d_release(&scene);
*   An item's pointer is good until the next one is added.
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
* path:      /inc/djinterp/modules/render/c/scene2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAINTS
    ------
    1.  Colours
         1.  dj_scene2d_paint
         2.  d_scene2d_paint_none
         3.  d_scene2d_paint_solid
         4.  dj_scene2d_stop
         5.  dj_scene2d_gradient
    2.  Lines and shadows
         1.  dj_scene2d_stroke
         2.  d_scene2d_stroke_of
         3.  d_scene2d_stroke_round
         4.  d_scene2d_stroke_draws
         5.  dj_scene2d_shadow
2.  ITEMS
    -----
    1.  The types
         1.  dj_scene2d_shape
         2.  dj_scene2d_anchor
         3.  dj_scene2d_item
         4.  dj_scene2d
3.  MAKING ONE
    ----------
    1.  Its life
         1.  d_scene2d_init
         2.  d_scene2d_release
         3.  d_scene2d_clear
         4.  d_scene2d_copy
         5.  d_scene2d_is_whole
    2.  An item, whatever is added after it
         1.  dj_scene2d_ref
         2.  d_scene2d_ref_of
         3.  d_scene2d_ref_get
    3.  What it shows
         1.  d_scene2d_set_view
         2.  d_scene2d_view
         3.  d_scene2d_set_title
         4.  d_scene2d_set_font
         5.  d_scene2d_title
         6.  d_scene2d_font
         7.  d_scene2d_finish
    4.  Groups
         1.  d_scene2d_begin
         2.  d_scene2d_end
         3.  d_scene2d_clip
         4.  d_scene2d_transform
    5.  Shapes
         1.  d_scene2d_rect
         2.  d_scene2d_corners
         3.  d_scene2d_circle
         4.  d_scene2d_path
         5.  d_scene2d_line
         6.  d_scene2d_text
         7.  d_scene2d_text_within
         8.  d_scene2d_picture
    6.  Their paint
         1.  d_scene2d_gradient
         2.  d_scene2d_shade
         3.  d_scene2d_dash
         4.  d_scene2d_shadow
4.  READING ONE
    -----------
    1.  An item
         1.  d_scene2d_path_of
         2.  d_scene2d_text_of
         3.  d_scene2d_transform_of
         4.  d_scene2d_space_of
         5.  d_scene2d_outline
    2.  All of them
         1.  dj_scene2d_walk
         2.  d_scene2d_walk_begin
         3.  d_scene2d_walk_begin_item
         4.  d_scene2d_walk_next
         5.  d_scene2d_walk_skip
    3.  Questions
         1.  d_scene2d_bounds
         2.  d_scene2d_count
         3.  d_scene2d_find
         4.  d_scene2d_hit
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_H
#define DJINTERP_C_RENDER_SCENE2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_mix.h"  // d_color_rgba_u8_from_rgb_hex
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "./affine2d.h"                       // dj_affine2d
#include "./path2d.h"                         // dj_path2d
#include "./picture2d.h"                      // dj_picture2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PAINTS
//==============================================================================

// 1.1    Colours
//------------------------------------------------------------------------------
// 1.1.1
// dj_scene2d_paint_kind
//   enum: how a shape is filled, or its line drawn.
enum dj_scene2d_paint_kind
{
    D_SCENE2D_PAINT_NONE     = 0,
    D_SCENE2D_PAINT_SOLID    = 1,
    D_SCENE2D_PAINT_GRADIENT = 2
};

// dj_scene2d_paint
//   struct: nothing, a colour, or one of the scene's gradients, with the
// colour that stands for it where there can be none.
struct dj_scene2d_paint
{
    enum dj_scene2d_paint_kind kind;
    struct dj_color_rgba_u8    color;
    uint32_t                   token;     // the colour's name; 0 for none
    uint32_t                   gradient;  // which of the scene's
};

// 1.1.2
/**
 * @brief No paint.
 *
 * @return it.
 */
D_STATIC_INLINE
struct dj_scene2d_paint
d_scene2d_paint_none(void)
{
    struct dj_scene2d_paint paint;  // filled before it is read

    paint.kind     = D_SCENE2D_PAINT_NONE;
    paint.color    = d_color_rgba_u8_from_rgb_hex(0u);
    paint.token    = 0u;
    paint.gradient = 0u;

    return paint;
}

// 1.1.3
/**
 * @brief A paint of one colour.
 *
 * @param[in] _color  the colour.
 * @param[in] _token  the colour's name; 0 for none.
 * @return it.
 */
D_STATIC_INLINE
struct dj_scene2d_paint
d_scene2d_paint_solid(
    struct dj_color_rgba_u8 _color,
    uint32_t                _token
)
{
    struct dj_scene2d_paint paint;  // filled before it is read

    paint.kind     = D_SCENE2D_PAINT_SOLID;
    paint.color    = _color;
    paint.token    = _token;
    paint.gradient = 0u;

    return paint;
}

// 1.1.4
// dj_scene2d_stop
//   struct: a colour of a gradient, and where it is, 0 to 1.
struct dj_scene2d_stop
{
    double                  at;
    struct dj_color_rgba_u8 color;
    uint32_t                token;
};

// 1.1.5
// dj_scene2d_gradient
//   struct: colours along a line from one point to another, or out from a
// point as far as radius. The points are parts of the shape's own box, 0 to
// 1, unless they are the space's the shape is in.
struct dj_scene2d_gradient
{
    bool              radial;
    bool              in_space;
    uint32_t          first;  // of the scene's stops
    uint32_t          count;
    struct dj_point2d from;   // the middle, for one that goes out
    struct dj_point2d to;
    double            radius;
};

// 1.2    Lines and shadows
//------------------------------------------------------------------------------
// 1.2.1
// dj_scene2d_stroke
//   struct: a shape's line. The scene's numbers hold its dashes.
struct dj_scene2d_stroke
{
    struct dj_scene2d_paint paint;
    double                  width;
    uint32_t                dashes;      // the first of them
    uint32_t                dash_count;  // 0 for a whole line
    enum dj_path2d_cap      cap;
    enum dj_path2d_join     join;
};

// 1.2.2
/**
 * @brief A whole line, its ends cut square and its corners sharp.
 *
 * @param[in] _paint  the paint.
 * @param[in] _width  how wide.
 * @return it.
 */
D_STATIC_INLINE
struct dj_scene2d_stroke
d_scene2d_stroke_of(
    struct dj_scene2d_paint _paint,
    double                  _width
)
{
    struct dj_scene2d_stroke stroke;  // filled before it is read

    stroke.paint      = _paint;
    stroke.width      = _width;
    stroke.dashes     = 0u;
    stroke.dash_count = 0u;
    stroke.cap        = D_PATH2D_CAP_BUTT;
    stroke.join       = D_PATH2D_JOIN_MITER;

    return stroke;
}

// 1.2.3
/**
 * @brief A whole line, its ends and its corners round.
 *
 * @param[in] _paint  the paint.
 * @param[in] _width  how wide.
 * @return it.
 */
D_STATIC_INLINE
struct dj_scene2d_stroke
d_scene2d_stroke_round(
    struct dj_scene2d_paint _paint,
    double                  _width
)
{
    struct dj_scene2d_stroke stroke = d_scene2d_stroke_of(_paint,
                                                          _width);

    stroke.cap  = D_PATH2D_CAP_ROUND;
    stroke.join = D_PATH2D_JOIN_ROUND;

    return stroke;
}

// 1.2.4
/**
 * @brief Whether a line draws anything.
 *
 * @param[in] _stroke  the line.
 * @return true if so.
 */
D_STATIC_INLINE
bool
d_scene2d_stroke_draws(
    const struct dj_scene2d_stroke* _stroke
)
{
    return ( (_stroke->paint.kind != D_SCENE2D_PAINT_NONE) &&
             (_stroke->width > 0.0) );
}

// 1.2.5
// dj_scene2d_shadow
//   struct: a soft shadow under a shape: how far off it is, and how far it
// spreads.
struct dj_scene2d_shadow
{
    double                  dx;
    double                  dy;
    double                  blur;
    struct dj_color_rgba_u8 color;
};


//==============================================================================
// 2.  ITEMS
//==============================================================================

// 2.1    The types
//------------------------------------------------------------------------------
// 2.1.1
// dj_scene2d_shape
//   enum: what an item is.
enum dj_scene2d_shape
{
    D_SCENE2D_SHAPE_GROUP   = 0,
    D_SCENE2D_SHAPE_RECT    = 1,
    D_SCENE2D_SHAPE_CIRCLE  = 2,
    D_SCENE2D_SHAPE_PATH    = 3,
    D_SCENE2D_SHAPE_TEXT    = 4,
    D_SCENE2D_SHAPE_PICTURE = 5
};

// 2.1.2
// dj_scene2d_anchor
//   enum: which end of a line of text is at its place.
enum dj_scene2d_anchor
{
    D_SCENE2D_ANCHOR_START  = 0,
    D_SCENE2D_ANCHOR_MIDDLE = 1,
    D_SCENE2D_ANCHOR_END    = 2
};

// 2.1.3
// dj_scene2d_item
//   struct: one thing in a scene. A group's x and y move what is in it; a
// box's and a picture's are their near corner, a circle's its middle, a
// text's its baseline at its anchor. What has no meaning for a shape is 0.
struct dj_scene2d_item
{
    enum dj_scene2d_shape    shape;
    enum dj_scene2d_anchor   anchor;
    uint32_t                 parent;     // the group it is in
    uint32_t                 end;        // one past the last in it; one past
                                         // itself
    uint32_t                 id;         // its own name, which no other has
    uint32_t                 ref;        // the thing it shows
    uint32_t                 role;       // which part of that it is
    uint32_t                 key;        // where its text came from
    uint32_t                 cls;        // the class a page gives it
    bool                     hit;        // a pointer can pick it
    bool                     clip;       // a group's things end at its own size
    int                      weight;     // a text's
    double                   x;
    double                   y;
    double                   width;
    double                   height;
    double                   radius;     // a circle's, or a box's corners'
    double                   em;         // a text's size
    double                   opacity;    // 1 unless it is changed
    uint32_t                 first;      // its verbs, its bytes, its picture
    uint32_t                 count;      // how many of them
    uint32_t                 points;     // a path's first
    uint32_t                 point_count;
    uint32_t                 corners;    // the scene's numbers', and one, or 0
    uint32_t                 transform;  // the scene's, and one, or 0
    uint32_t                 shadow;     // the same
    struct dj_scene2d_paint  fill;
    struct dj_scene2d_stroke stroke;
};

// 2.1.4
// dj_scene2d
//   struct: a picture. x, y, width and height are the part of the plane it
// shows. The rows are read freely, and written by the functions below.
struct dj_scene2d
{
    double                      x;
    double                      y;
    double                      width;
    double                      height;
    struct dj_scene2d_paint     background;
    uint32_t                    title;    // the scene's text's, and one; 0 for
                                          // none
    uint32_t                    font;     // the same: the family its text is in
    struct dj_scene2d_item*     items;    // the first is the group of them all
    uint32_t                    item_count;
    uint32_t                    item_room;
    uint8_t*                    verbs;
    uint32_t                    verb_count;
    uint32_t                    verb_room;
    struct dj_point2d*          points;
    uint32_t                    point_count;
    uint32_t                    point_room;
    char*                       text;
    uint32_t                    text_count;
    uint32_t                    text_room;
    struct dj_scene2d_gradient* gradients;
    uint32_t                    gradient_count;
    uint32_t                    gradient_room;
    struct dj_scene2d_stop*     stops;
    uint32_t                    stop_count;
    uint32_t                    stop_room;
    struct dj_scene2d_shadow*   shadows;
    uint32_t                    shadow_count;
    uint32_t                    shadow_room;
    struct dj_affine2d*         transforms;
    uint32_t                    transform_count;
    uint32_t                    transform_room;
    double*                     numbers;  // dashes, and corners by four
    uint32_t                    number_count;
    uint32_t                    number_room;
    struct dj_picture2d*        pictures;
    uint32_t                    picture_count;
    uint32_t                    picture_room;
    struct dj_rect2d*           boxes;    // each item's, once it is finished
    uint32_t                    open;     // the group things are added to
    bool                        lost;
    struct dj_scene2d_item      spare;    // given for an item that is lost
};


//==============================================================================
// 3.  MAKING ONE
//==============================================================================

// 3.1    Its life
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Makes an empty scene, which holds no memory.
 *
 * @param[out] _scene  the scene.
 */
void
d_scene2d_init(
    struct dj_scene2d* _scene
);

// 3.1.2
/**
 * @brief Frees a scene's memory, and leaves it empty.
 *
 * @param[in,out] _scene  the scene; NULL does nothing.
 */
void
d_scene2d_release(
    struct dj_scene2d* _scene
);

// 3.1.3
/**
 * @brief Empties a scene, keeping the memory of its rows, for one that is made
 *        again and again.
 *
 * @param[in,out] _scene  the scene.
 */
void
d_scene2d_clear(
    struct dj_scene2d* _scene
);

// 3.1.4
/**
 * @brief Copies a scene.
 *
 * @param[out] _out   receives the copy, which d_scene2d_release frees.
 * @param[in]  _from  the scene.
 * @return true, or false without memory, the copy empty.
 */
bool
d_scene2d_copy(
    struct dj_scene2d*       _out,
    const struct dj_scene2d* _from
);

// 3.1.5
/**
 * @brief Whether everything added is there.
 *
 * @param[in] _scene  the scene.
 * @return true if so; false where memory ran out for something.
 */
D_STATIC_INLINE
bool
d_scene2d_is_whole(
    const struct dj_scene2d* _scene
)
{
    return !_scene->lost;
}

// 3.2    An item, whatever is added after it
//------------------------------------------------------------------------------
// 3.2.1
// dj_scene2d_ref
//   struct: an item by its number. An item itself is somewhere else once the
// next is added: a scene's rows move as they grow.
struct dj_scene2d_ref
{
    struct dj_scene2d* scene;
    uint32_t           at;  // past them all for an item that is lost
};

// 3.2.2
/**
 * @brief An item by its number.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   one of its items.
 * @return it, good while the scene is and nothing is taken from it.
 */
D_STATIC_INLINE
struct dj_scene2d_ref
d_scene2d_ref_of(
    struct dj_scene2d*            _scene,
    const struct dj_scene2d_item* _item
)
{
    struct dj_scene2d_ref ref;  // filled before it is read

    ref.scene = _scene;
    ref.at    =
        (_item == &_scene->spare)
        ? 0xFFFFFFFFu
        : (uint32_t)(_item - _scene->items);

    return ref;
}

// 3.2.3
/**
 * @brief An item where it is now.
 *
 * @param[in] _ref  the item.
 * @return it, good until the next is added.
 */
D_STATIC_INLINE
struct dj_scene2d_item*
d_scene2d_ref_get(
    struct dj_scene2d_ref _ref
)
{
    return (_ref.at < _ref.scene->item_count)
           ? &_ref.scene->items[_ref.at]
           : &_ref.scene->spare;
}

// 3.3    What it shows
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Says which part of the plane a scene shows.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _x       its near corner's x.
 * @param[in]     _y       its near corner's y.
 * @param[in]     _width   its width.
 * @param[in]     _height  its height.
 */
void
d_scene2d_set_view(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _width,
    double             _height
);

// 3.3.2
/**
 * @brief Which part of the plane a scene shows.
 *
 * @param[in] _scene  the scene.
 * @return it, for a camera to fit (camera2d.h).
 */
D_STATIC_INLINE
struct dj_rect2d
d_scene2d_view(
    const struct dj_scene2d* _scene
)
{
    return d_rect2d_make(_scene->x,
                         _scene->y,
                         _scene->width,
                         _scene->height);
}

// 3.3.3
/**
 * @brief Says what a scene is called.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _text   the title, UTF-8, which is copied; may be NULL only
 *                        where _size is 0.
 * @param[in]     _size   its length in bytes; 0 for none.
 */
void
d_scene2d_set_title(
    struct dj_scene2d* _scene,
    const char*        _text,
    size_t             _size
);

// 3.3.4
/**
 * @brief Says which family of letters a scene is written in.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _text   the family as a style sheet names it, UTF-8, which is
 *                        copied; may be NULL only where _size is 0.
 * @param[in]     _size   its length in bytes; 0 for none.
 */
void
d_scene2d_set_font(
    struct dj_scene2d* _scene,
    const char*        _text,
    size_t             _size
);

// 3.3.5
/**
 * @brief What a scene is called.
 *
 * @param[in] _scene  the scene.
 * @return its title, terminated; an empty text for none. Good until text is
 *         added.
 */
D_STATIC_INLINE
const char*
d_scene2d_title(
    const struct dj_scene2d* _scene
)
{
    return (_scene->title != 0u) ? (_scene->text + _scene->title - 1u) : "";
}

// 3.3.6
/**
 * @brief Which family of letters a scene is written in.
 *
 * @param[in] _scene  the scene.
 * @return the family, terminated; an empty text for none. Good until text is
 *         added.
 */
D_STATIC_INLINE
const char*
d_scene2d_font(
    const struct dj_scene2d* _scene
)
{
    return (_scene->font != 0u) ? (_scene->text + _scene->font - 1u) : "";
}

// 3.3.7
/**
 * @brief Ends the making of a scene: every group is closed, and every box
 *        found.
 *
 * @param[in,out] _scene  the scene.
 * @return true if everything added is there.
 */
bool
d_scene2d_finish(
    struct dj_scene2d* _scene
);

// 3.4    Groups
//------------------------------------------------------------------------------
// 3.4.1
/**
 * @brief Begins a group: what is added from here on is in it, moved with it,
 *        until it ends.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _ref    what it shows; 0 for nothing.
 * @param[in]     _x      how far it is moved to the right.
 * @param[in]     _y      how far down.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_begin(
    struct dj_scene2d* _scene,
    uint32_t           _ref,
    double             _x,
    double             _y
);

// 3.4.2
/**
 * @brief Ends the group begun last.
 *
 * @param[in,out] _scene  the scene.
 */
void
d_scene2d_end(
    struct dj_scene2d* _scene
);

// 3.4.3
/**
 * @brief Holds what is in a group to a box of its own: from its near corner, so
 *        wide and so high.
 *
 * @param[in,out] _group   the group.
 * @param[in]     _width   how wide.
 * @param[in]     _height  how high.
 * @param[in]     _radius  how round its corners are.
 */
void
d_scene2d_clip(
    struct dj_scene2d_item* _group,
    double                  _width,
    double                  _height,
    double                  _radius
);

// 3.4.4
/**
 * @brief Turns, stretches or slants what is in a group, about the place it is
 *        moved to.
 *
 * @param[in,out] _scene  the scene.
 * @param[in,out] _group  the group.
 * @param[in]     _by     the transform.
 */
void
d_scene2d_transform(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _group,
    struct dj_affine2d      _by
);

// 3.5    Shapes
//------------------------------------------------------------------------------
// 3.5.1
/**
 * @brief Adds a box.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _x       its near corner's x.
 * @param[in]     _y       its near corner's y.
 * @param[in]     _width   its width.
 * @param[in]     _height  its height.
 * @param[in]     _radius  how round its corners are.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_rect(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _width,
    double             _height,
    double             _radius
);

// 3.5.2
/**
 * @brief Makes each corner of a box as round as it is given.
 *
 * @param[in,out] _scene  the scene.
 * @param[in,out] _box    the box.
 * @param[in]     _a      the near corner, then clockwise.
 * @param[in]     _b      the second.
 * @param[in]     _c      the third.
 * @param[in]     _d      the last.
 */
void
d_scene2d_corners(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _box,
    double                  _a,
    double                  _b,
    double                  _c,
    double                  _d
);

// 3.5.3
/**
 * @brief Adds a circle.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _x       its middle's x.
 * @param[in]     _y       its middle's y.
 * @param[in]     _radius  its radius.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_circle(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _radius
);

// 3.5.4
/**
 * @brief Adds a path.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _path   the path, which is copied.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_path(
    struct dj_scene2d*      _scene,
    const struct dj_path2d* _path
);

// 3.5.5
/**
 * @brief Adds a straight line.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _x0     where it begins, across.
 * @param[in]     _y0     where it begins, down.
 * @param[in]     _x1     where it ends, across.
 * @param[in]     _y1     where it ends, down.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_line(
    struct dj_scene2d* _scene,
    double             _x0,
    double             _y0,
    double             _x1,
    double             _y1
);

// 3.5.6
/**
 * @brief Adds a line of text.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _x       where its anchor is.
 * @param[in]     _y       its baseline.
 * @param[in]     _text    the text, UTF-8; may be NULL only where _size is 0.
 * @param[in]     _size    its length in bytes.
 * @param[in]     _em      its size.
 * @param[in]     _weight  its weight, 400 for regular.
 * @param[in]     _anchor  which end of it is at _x.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_text(
    struct dj_scene2d*     _scene,
    double                 _x,
    double                 _y,
    const char*            _text,
    size_t                 _size,
    double                 _em,
    int                    _weight,
    enum dj_scene2d_anchor _anchor
);

// 3.5.7
/**
 * @brief Adds a line of text, cut to a width, with an ellipsis where some is
 *        left out.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _x       where its anchor is.
 * @param[in]     _y       its baseline.
 * @param[in]     _text    the text, UTF-8.
 * @param[in]     _size    its length in bytes.
 * @param[in]     _em      its size.
 * @param[in]     _weight  its weight, 400 for regular.
 * @param[in]     _anchor  which end of it is at _x.
 * @param[in]     _width   the width there is.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_text_within(
    struct dj_scene2d*     _scene,
    double                 _x,
    double                 _y,
    const char*            _text,
    size_t                 _size,
    double                 _em,
    int                    _weight,
    enum dj_scene2d_anchor _anchor,
    double                 _width
);

// 3.5.8
/**
 * @brief Adds a picture.
 *
 * @param[in,out] _scene    the scene.
 * @param[in]     _x        its near corner's x.
 * @param[in]     _y        its near corner's y.
 * @param[in]     _width    how wide it is drawn.
 * @param[in]     _height   how high.
 * @param[in,out] _picture  the picture, which the scene takes.
 * @return the item, for its paint and the rest to be set; good until the next
 *         is added.
 */
struct dj_scene2d_item*
d_scene2d_picture(
    struct dj_scene2d*   _scene,
    double               _x,
    double               _y,
    double               _width,
    double               _height,
    struct dj_picture2d* _picture
);

// 3.6    Their paint
//------------------------------------------------------------------------------
// 3.6.1
/**
 * @brief Adds a gradient.
 *
 * @param[in,out] _scene     the scene.
 * @param[in]     _gradient  the gradient; its first and count are not read.
 * @param[in]     _stops     its colours, from its start to its end, which are
 *                           copied.
 * @param[in]     _count     how many.
 * @return the paint; its first colour alone without memory, and none for no
 *         colours.
 */
struct dj_scene2d_paint
d_scene2d_gradient(
    struct dj_scene2d*                _scene,
    const struct dj_scene2d_gradient* _gradient,
    const struct dj_scene2d_stop*     _stops,
    uint32_t                          _count
);

// 3.6.2
/**
 * @brief Adds a gradient of two colours down a shape, or across it.
 *
 * @param[in,out] _scene       the scene.
 * @param[in]     _from        the first colour.
 * @param[in]     _from_token  its token; 0 for none.
 * @param[in]     _to          the second.
 * @param[in]     _to_token    its token; 0 for none.
 * @param[in]     _across      whether it runs to the right, and not down.
 * @return the paint.
 */
struct dj_scene2d_paint
d_scene2d_shade(
    struct dj_scene2d*      _scene,
    struct dj_color_rgba_u8 _from,
    uint32_t                _from_token,
    struct dj_color_rgba_u8 _to,
    uint32_t                _to_token,
    bool                    _across
);

// 3.6.3
/**
 * @brief Breaks a line into dashes.
 *
 * @param[in,out] _scene   the scene.
 * @param[in,out] _stroke  the line.
 * @param[in]     _dashes  the lengths of a dash, a gap and so on, which are
 *                         copied.
 * @param[in]     _count   how many.
 */
void
d_scene2d_dash(
    struct dj_scene2d*        _scene,
    struct dj_scene2d_stroke* _stroke,
    const double*             _dashes,
    uint32_t                  _count
);

// 3.6.4
/**
 * @brief Gives a shape a shadow.
 *
 * @param[in,out] _scene  the scene.
 * @param[in,out] _item   the shape.
 * @param[in]     _dx     how far to the right it is.
 * @param[in]     _dy     how far down.
 * @param[in]     _blur   how far it spreads.
 * @param[in]     _color  its colour.
 */
void
d_scene2d_shadow(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _item,
    double                  _dx,
    double                  _dy,
    double                  _blur,
    struct dj_color_rgba_u8 _color
);


//==============================================================================
// 4.  READING ONE
//==============================================================================

// 4.1    An item
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief A path's verbs and points, as a path.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item.
 * @return the path, which borrows the scene's rows: it is only to be read, and
 *         not released.
 */
D_STATIC_INLINE
struct dj_path2d
d_scene2d_path_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
)
{
    struct dj_path2d path;  // filled before it is read

    d_path2d_init(&path);

    if ( (_item->shape == D_SCENE2D_SHAPE_PATH) &&
         (_item->count > 0u) )
    {
        path.verbs       = _scene->verbs + _item->first;
        path.verb_count  = _item->count;
        path.points      = _scene->points + _item->points;
        path.point_count = _item->point_count;
    }

    return path;
}

// 4.1.2
/**
 * @brief A text's letters.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item.
 * @return them, terminated; _item->count is how many bytes there are.
 */
D_STATIC_INLINE
const char*
d_scene2d_text_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
)
{
    return ( (_item->shape == D_SCENE2D_SHAPE_TEXT) &&
             (_scene->text) ) ? (_scene->text + _item->first) : "";
}

// 4.1.3
/**
 * @brief What a group does to what is in it: its move, after its transform.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item.
 * @return from the space in it to the space it is in.
 */
struct dj_affine2d
d_scene2d_transform_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
);

// 4.1.4
/**
 * @brief What the groups an item is in do to it together.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item.
 * @return from the space the item is in to the scene's.
 */
struct dj_affine2d
d_scene2d_space_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
);

// 4.1.5
/**
 * @brief Adds the outline of an item to a path: of a box, a circle or a path
 *        itself; of a text or a picture, its box; of a group, the box it is
 *        held to.
 *
 * @param[in]     _scene  the scene.
 * @param[in]     _item   the item.
 * @param[in,out] _out    the path.
 */
void
d_scene2d_outline(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_path2d*             _out
);

// 4.2    All of them
//------------------------------------------------------------------------------
// 4.2.1
// dj_scene2d_walk
//   struct: a scene, or an item of one, read from its beginning to its end,
// with where each item is and how clear it is. A group is come to twice, before
// what is in it and after.
struct dj_scene2d_walk
{
    const struct dj_scene2d*      scene;
    const struct dj_scene2d_item* item;     // the one it is at
    struct dj_affine2d            by;       // from the item's space to the
                                            // target's; for a group, from the
                                            // space in it
    double                        opacity;  // all its groups' together, a
                                            // group's own with them
    bool                          leaves;   // a group, after what is in it
    uint32_t                      next;
    uint32_t                      last;     // one past the last it comes to
    uint32_t                      group;    // the one the next is in
    uint32_t                      within;   // the one it began in, whose space
                                            // base is from
    struct dj_affine2d            base;
};

// 4.2.2
/**
 * @brief Begins reading a scene.
 *
 * @param[out] _walk   the walk.
 * @param[in]  _scene  the scene, finished.
 * @param[in]  _base   from the scene's space to the target's.
 */
void
d_scene2d_walk_begin(
    struct dj_scene2d_walk*  _walk,
    const struct dj_scene2d* _scene,
    struct dj_affine2d       _base
);

// 4.2.3
/**
 * @brief Begins reading one item of a scene, and all that is in it.
 *
 * @param[out] _walk   the walk.
 * @param[in]  _scene  the scene, finished.
 * @param[in]  _item   the item; not the group of them all.
 * @param[in]  _base   from the space the item is in to the target's.
 */
void
d_scene2d_walk_begin_item(
    struct dj_scene2d_walk*       _walk,
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_affine2d            _base
);

// 4.2.4
/**
 * @brief Goes on to the next item, or to the end of a group.
 *
 * @param[in,out] _walk  the walk.
 * @return true, or false at the end of what it reads.
 */
bool
d_scene2d_walk_next(
    struct dj_scene2d_walk* _walk
);

// 4.2.5
/**
 * @brief Passes over what is in the group a walk has just come to.
 *
 * @param[in,out] _walk  the walk, before a group.
 */
D_STATIC_INLINE
void
d_scene2d_walk_skip(
    struct dj_scene2d_walk* _walk
)
{
    _walk->next = _walk->item->end;

    return;
}

// 4.3    Questions
//------------------------------------------------------------------------------
// 4.3.1
/**
 * @brief The box everything drawn is in, lines left out.
 *
 * @param[in] _scene  the scene.
 * @return the box; one that holds nothing for a scene with nothing in it, or
 *         not finished.
 */
D_STATIC_INLINE
struct dj_rect2d
d_scene2d_bounds(
    const struct dj_scene2d* _scene
)
{
    return (_scene->boxes) ? _scene->boxes[0] : d_rect2d_none();
}

// 4.3.2
/**
 * @brief How many items have a role.
 *
 * @param[in] _scene  the scene.
 * @param[in] _role   the role.
 * @return how many.
 */
uint32_t
d_scene2d_count(
    const struct dj_scene2d* _scene,
    uint32_t                 _role
);

// 4.3.3
/**
 * @brief The first item that shows a thing.
 *
 * @param[in] _scene  the scene.
 * @param[in] _ref    what it shows.
 * @return the item; NULL where none does.
 */
const struct dj_scene2d_item*
d_scene2d_find(
    const struct dj_scene2d* _scene,
    uint32_t                 _ref
);

// 4.3.4
/**
 * @brief The frontmost item under a place, of those a pointer can pick.
 *
 * @param[in] _scene  the scene, finished.
 * @param[in] _x      the place's x, in the scene's space.
 * @param[in] _y      the place's y.
 * @return the item, which has a ref; NULL where there is none.
 */
const struct dj_scene2d_item*
d_scene2d_hit(
    const struct dj_scene2d* _scene,
    double                   _x,
    double                   _y
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_H
