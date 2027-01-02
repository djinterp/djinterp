/*******************************************************************************
* djinterp [render]                                                    scene2d.c
*
*   A scene's rows, and what can be asked of a whole scene (scene2d.h). Its
* boxes are found from the last item to the first, so that a group's is known
* when the group is reached.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // its header
// std
#include <math.h>    // fmax, fmin
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_uint
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_fit
#include "./render_room.h"  // d_render_internal_room


//==============================================================================
// 1.  MAKING ONE
//==============================================================================

// D_INTERNAL_SCENE2D_ROWS
//   x-macro: _row(items, count, room) for each of a scene's rows: the names
// of its three fields.
#define D_INTERNAL_SCENE2D_ROWS(_row)                                         \
    _row(items, item_count, item_room)                                        \
    _row(verbs, verb_count, verb_room)                                        \
    _row(points, point_count, point_room)                                     \
    _row(text, text_count, text_room)                                         \
    _row(gradients, gradient_count, gradient_room)                            \
    _row(stops, stop_count, stop_room)                                        \
    _row(shadows, shadow_count, shadow_room)                                  \
    _row(transforms, transform_count, transform_room)                         \
    _row(numbers, number_count, number_room)                                  \
    _row(pictures, picture_count, picture_room)

/*
d_scene2d_init
  Every field; the group of them all is made with the first item.
*/
void
d_scene2d_init(
    struct dj_scene2d* _scene
)
{
    memset(_scene,
           0,
           sizeof(*_scene));

#define D_INTERNAL_SCENE2D_INIT(_row, _count, _room) _scene->_row = NULL;
    D_INTERNAL_SCENE2D_ROWS(D_INTERNAL_SCENE2D_INIT)
#undef D_INTERNAL_SCENE2D_INIT

    _scene->boxes      = NULL;
    _scene->background = d_scene2d_paint_none();

    return;
}

/*
d_scene2d_release
  The pictures, the rows and the boxes.
*/
void
d_scene2d_release(
    struct dj_scene2d* _scene
)
{
    if (!_scene)
    {
        return;
    }

    for (uint32_t at = 0u; at < _scene->picture_count; ++at)
    {
        d_picture2d_release(&_scene->pictures[at]);
    }

#define D_INTERNAL_SCENE2D_FREE(_row, _count, _room) free(_scene->_row);
    D_INTERNAL_SCENE2D_ROWS(D_INTERNAL_SCENE2D_FREE)
#undef D_INTERNAL_SCENE2D_FREE

    free(_scene->boxes);
    d_scene2d_init(_scene);

    return;
}

/*
d_scene2d_clear
  Every count to 0.
*/
void
d_scene2d_clear(
    struct dj_scene2d* _scene
)
{
    struct dj_scene2d kept = *_scene;

    for (uint32_t at = 0u; at < _scene->picture_count; ++at)
    {
        d_picture2d_release(&_scene->pictures[at]);
    }

    free(_scene->boxes);
    d_scene2d_init(_scene);

#define D_INTERNAL_SCENE2D_KEEP(_row, _count, _room)                          \
    _scene->_row = kept._row;                                                 \
    _scene->_room = kept._room;
    D_INTERNAL_SCENE2D_ROWS(D_INTERNAL_SCENE2D_KEEP)
#undef D_INTERNAL_SCENE2D_KEEP

    return;
}

/**
 * @brief Copies one of a scene's rows into an empty one.
 *
 * @param[in,out] _out         the row.
 * @param[out]    _count       receives how many things it has.
 * @param[in,out] _room        how many it has room for.
 * @param[in]     _from        the row that is copied.
 * @param[in]     _from_count  how many things that has.
 * @param[in]     _size        how large one is.
 * @return true, or false without memory.
 */
static
bool
d_internal_scene2d_copy_row(
    void**      _out,
    uint32_t*   _count,
    uint32_t*   _room,
    const void* _from,
    uint32_t    _from_count,
    size_t      _size
)
{
    if (_from_count == 0u)
    {
        return true;
    }

    if (!d_render_internal_room(_out,
                                _room,
                                _from_count,
                                _size))
    {
        return false;
    }

    memcpy(*_out,
           _from,
           (size_t)_from_count * _size);
    *_count = _from_count;

    return true;
}

/*
d_scene2d_copy
  Row by row; the boxes are found again.
*/
bool
d_scene2d_copy(
    struct dj_scene2d*       _out,
    const struct dj_scene2d* _from
)
{
    bool whole = true;

    d_scene2d_init(_out);

#define D_INTERNAL_SCENE2D_COPY(_row, _count, _room)                          \
    whole = ( (whole) &&                                                      \
              (d_internal_scene2d_copy_row((void**)&_out->_row,               \
                                          &_out->_count,                      \
                                          &_out->_room,                       \
                                          _from->_row,                        \
                                          _from->_count,                      \
                                          sizeof(*_out->_row))) );
    D_INTERNAL_SCENE2D_ROWS(D_INTERNAL_SCENE2D_COPY)
#undef D_INTERNAL_SCENE2D_COPY

    // a picture's state is its own: until each has been copied, there are none
    _out->picture_count = 0u;

    for (uint32_t at = 0u; ( (whole) &&
                             (at < _from->picture_count) ); ++at)
    {
        whole                = d_picture2d_copy(&_out->pictures[at],
                                                &_from->pictures[at]);
        _out->picture_count += (whole) ? 1u : 0u;
    }

    _out->x          = _from->x;
    _out->y          = _from->y;
    _out->width      = _from->width;
    _out->height     = _from->height;
    _out->background = _from->background;
    _out->title      = _from->title;
    _out->font       = _from->font;
    _out->open       = _from->open;
    _out->lost       = _from->lost;

    if (!whole)
    {
        d_scene2d_release(_out);

        return false;
    }

    if (_from->boxes)
    {
        d_scene2d_finish(_out);
    }

    return true;
}

/*
d_scene2d_set_view
  The four numbers.
*/
void
d_scene2d_set_view(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _width,
    double             _height
)
{
    _scene->x      = _x;
    _scene->y      = _y;
    _scene->width  = _width;
    _scene->height = _height;

    return;
}

/**
 * @brief Keeps a text that is no item's.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _text   the text.
 * @param[in]     _size   its length in bytes.
 * @return where it is, and one; 0 for none, and without memory.
 */
static
uint32_t
d_internal_scene2d_say(
    struct dj_scene2d* _scene,
    const char*        _text,
    size_t             _size
)
{
    if (_size == 0u)
    {
        return 0u;
    }

    if (!d_render_internal_room((void**)&_scene->text,
                                &_scene->text_room,
                                _scene->text_count + _size + 1u,
                                1u))
    {
        _scene->lost = true;

        return 0u;
    }

    const uint32_t first = _scene->text_count;

    memcpy(&_scene->text[first],
           _text,
           _size);
    _scene->text_count                   += (uint32_t)_size + 1u;
    _scene->text[_scene->text_count - 1u] = '\0';

    return first + 1u;
}

/*
d_scene2d_set_title
  In the scene's row of letters.
*/
void
d_scene2d_set_title(
    struct dj_scene2d* _scene,
    const char*        _text,
    size_t             _size
)
{
    _scene->title = d_internal_scene2d_say(_scene,
                                           _text,
                                           _size);

    return;
}

/*
d_scene2d_set_font
  In the scene's row of letters. It is for a target that knows families, as a
page does.
*/
void
d_scene2d_set_font(
    struct dj_scene2d* _scene,
    const char*        _text,
    size_t             _size
)
{
    _scene->font = d_internal_scene2d_say(_scene,
                                          _text,
                                          _size);

    return;
}

/**
 * @brief An item's box, in the space it is in: what it covers, its line left
 *        out.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item; no group.
 * @return the box.
 */
static
struct dj_rect2d
d_internal_scene2d_item_box(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
)
{
    if (_item->shape == D_SCENE2D_SHAPE_PATH)
    {
        const struct dj_path2d path = d_scene2d_path_of(_scene,
                                                        _item);
        struct dj_rect2d       box  = d_rect2d_none();

        // its points hold it
        for (size_t at = 0u; at < path.point_count; ++at)
        {
            box = d_rect2d_add(box,
                               path.points[at].x,
                               path.points[at].y);
        }

        return box;
    }

    if (_item->shape == D_SCENE2D_SHAPE_CIRCLE)
    {
        return d_rect2d_make(_item->x - _item->radius,
                             _item->y - _item->radius,
                             2.0 * _item->radius,
                             2.0 * _item->radius);
    }

    if (_item->shape == D_SCENE2D_SHAPE_TEXT)
    {
        const double width = d_text2d_width(d_scene2d_text_of(_scene,
                                                              _item),
                                            _item->count,
                                            _item->em,
                                            _item->weight);
        const double back  =
            (_item->anchor == D_SCENE2D_ANCHOR_START)
            ? 0.0
            : (_item->anchor == D_SCENE2D_ANCHOR_MIDDLE)
            ? (width / 2.0)
            : width;

        return d_rect2d_make(_item->x - back,
                             _item->y - _item->em,
                             width,
                             _item->em);
    }

    return d_rect2d_make(_item->x,
                         _item->y,
                         _item->width,
                         _item->height);
}

/*
d_scene2d_finish
  From the last item to the first: what is in a group is added up before the
group is reached.
*/
bool
d_scene2d_finish(
    struct dj_scene2d* _scene
)
{
    while (_scene->open != 0u)
    {
        d_scene2d_end(_scene);
    }

    if (_scene->item_count == 0u)
    {
        return !_scene->lost;
    }

    _scene->items[0].end = _scene->item_count;
    free(_scene->boxes);
    _scene->boxes =
        (struct dj_rect2d*)malloc((size_t)_scene->item_count *
                                  sizeof(struct dj_rect2d));

    if (!_scene->boxes)
    {
        _scene->lost = true;

        return false;
    }

    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        _scene->boxes[at] = d_rect2d_none();
    }

    for (uint32_t at = _scene->item_count; at > 0u; --at)
    {
        const struct dj_scene2d_item* item = &_scene->items[at - 1u];
        struct dj_rect2d*             box  = &_scene->boxes[at - 1u];

        if (item->shape != D_SCENE2D_SHAPE_GROUP)
        {
            *box = d_internal_scene2d_item_box(_scene,
                                               item);
        }
        else if (!d_rect2d_is_none(*box))
        {
            const struct dj_affine2d by = d_scene2d_transform_of(_scene,
                                                                 item);

            const struct dj_rect2d held =
                (item->clip) ? d_rect2d_make(0.0,
                                             0.0,
                                             item->width,
                                             item->height) : *box;

            *box = d_affine2d_apply_rect(&by,
                                         d_rect2d_meet(*box,
                                                       held));
        }

        if (at > 1u)
        {
            _scene->boxes[item->parent] = d_rect2d_join(
                                              _scene->boxes[item->parent],
                                              *box);
        }
    }

    return !_scene->lost;
}

/**
 * @brief Adds an item, the first of all the group that holds them.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _shape  what it is.
 * @param[in]     _x      where it is, across.
 * @param[in]     _y      where it is, down.
 * @return the item; the spare one, the scene lost, without memory.
 */
static
struct dj_scene2d_item*
d_internal_scene2d_add(
    struct dj_scene2d*    _scene,
    enum dj_scene2d_shape _shape,
    double                _x,
    double                _y
)
{
    const bool first = (_scene->item_count == 0u);

    memset(&_scene->spare,
           0,
           sizeof(_scene->spare));
    _scene->spare.fill    = d_scene2d_paint_none();
    _scene->spare.stroke  = d_scene2d_stroke_of(d_scene2d_paint_none(),
                                                0.0);
    _scene->spare.opacity = 1.0;

    if (!d_render_internal_room(
             (void**)&_scene->items,
             &_scene->item_room,
             (size_t)_scene->item_count + ((first) ? 2u : 1u),
             sizeof(struct dj_scene2d_item)))
    {
        _scene->lost = true;

        return &_scene->spare;
    }

    if (first)
    {
        _scene->items[0]   = _scene->spare;
        _scene->item_count = 1u;
        _scene->open       = 0u;
    }

    struct dj_scene2d_item* item = &_scene->items[_scene->item_count];

    *item               = _scene->spare;
    item->shape         = _shape;
    item->parent        = _scene->open;
    item->x             = _x;
    item->y             = _y;
    _scene->item_count += 1u;
    item->end           = _scene->item_count;

    return item;
}

/*
d_scene2d_begin
  An item whose end is not known yet.
*/
struct dj_scene2d_item*
d_scene2d_begin(
    struct dj_scene2d* _scene,
    uint32_t           _ref,
    double             _x,
    double             _y
)
{
    struct dj_scene2d_item* group = d_internal_scene2d_add(
                                        _scene,
                                        D_SCENE2D_SHAPE_GROUP,
                                        _x,
                                        _y);

    group->ref = _ref;

    if (group != &_scene->spare)
    {
        _scene->open = _scene->item_count - 1u;
        group->end   = 0u;
    }

    return group;
}

/*
d_scene2d_end
  What was added since is in it; what is added now is in the one it is in.
*/
void
d_scene2d_end(
    struct dj_scene2d* _scene
)
{
    if (_scene->open != 0u)
    {
        struct dj_scene2d_item* group = &_scene->items[_scene->open];

        group->end   = _scene->item_count;
        _scene->open = group->parent;
    }

    return;
}

/*
d_scene2d_clip
  Its size, which otherwise means nothing for a group.
*/
void
d_scene2d_clip(
    struct dj_scene2d_item* _group,
    double                  _width,
    double                  _height,
    double                  _radius
)
{
    _group->clip   = true;
    _group->width  = _width;
    _group->height = _height;
    _group->radius = _radius;

    return;
}

/*
d_scene2d_transform
  In the scene's row of them.
*/
void
d_scene2d_transform(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _group,
    struct dj_affine2d      _by
)
{
    if (!d_render_internal_room((void**)&_scene->transforms,
                                &_scene->transform_room,
                                (size_t)_scene->transform_count + 1u,
                                sizeof(struct dj_affine2d)))
    {
        _scene->lost = true;

        return;
    }

    _scene->transforms[_scene->transform_count] = _by;
    _scene->transform_count                    += 1u;
    _group->transform                           = _scene->transform_count;

    return;
}

/*
d_scene2d_rect
  An item and its size.
*/
struct dj_scene2d_item*
d_scene2d_rect(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _width,
    double             _height,
    double             _radius
)
{
    struct dj_scene2d_item* item = d_internal_scene2d_add(_scene,
                                                          D_SCENE2D_SHAPE_RECT,
                                                          _x,
                                                          _y);

    item->width  = _width;
    item->height = _height;
    item->radius = _radius;

    return item;
}

/**
 * @brief Adds numbers to a scene's row of them.
 *
 * @param[in,out] _scene    the scene.
 * @param[in]     _numbers  the numbers.
 * @param[in]     _count    how many.
 * @return where the first is; one less than none, without memory.
 */
static
uint32_t
d_internal_scene2d_numbers(
    struct dj_scene2d* _scene,
    const double*      _numbers,
    uint32_t           _count
)
{
    const uint32_t first = _scene->number_count;

    if (!d_render_internal_room((void**)&_scene->numbers,
                                &_scene->number_room,
                                (size_t)first + _count,
                                sizeof(double)))
    {
        _scene->lost = true;

        return (uint32_t)-1;
    }

    memcpy(&_scene->numbers[first],
           _numbers,
           (size_t)_count * sizeof(double));
    _scene->number_count = first + _count;

    return first;
}

/*
d_scene2d_corners
  In the scene's row of numbers.
*/
void
d_scene2d_corners(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _box,
    double                  _a,
    double                  _b,
    double                  _c,
    double                  _d
)
{
    const double corners[4] = { _a, _b, _c, _d };

    _box->corners = d_internal_scene2d_numbers(_scene,
                                               corners,
                                               4u) + 1u;

    return;
}

/*
d_scene2d_circle
  An item and its radius.
*/
struct dj_scene2d_item*
d_scene2d_circle(
    struct dj_scene2d* _scene,
    double             _x,
    double             _y,
    double             _radius
)
{
    struct dj_scene2d_item* item = d_internal_scene2d_add(
                                       _scene,
                                       D_SCENE2D_SHAPE_CIRCLE,
                                       _x,
                                       _y);

    item->radius = _radius;

    return item;
}

/*
d_scene2d_path
  Its verbs and points at the end of the rows.
*/
struct dj_scene2d_item*
d_scene2d_path(
    struct dj_scene2d*      _scene,
    const struct dj_path2d* _path
)
{
    struct dj_scene2d_item* item = d_internal_scene2d_add(_scene,
                                                          D_SCENE2D_SHAPE_PATH,
                                                          0.0,
                                                          0.0);

    item->first  = _scene->verb_count;
    item->points = _scene->point_count;

    if ( (!d_path2d_is_whole(_path))                 ||
         (!d_render_internal_room((void**)&_scene->verbs,
                                  &_scene->verb_room,
                                  _scene->verb_count + _path->verb_count,
                                  sizeof(uint8_t)))  ||
         (!d_render_internal_room((void**)&_scene->points,
                                  &_scene->point_room,
                                  _scene->point_count + _path->point_count,
                                  sizeof(struct dj_point2d))) )
    {
        _scene->lost = true;

        return item;
    }

    if (_path->verb_count > 0u)
    {
        memcpy(&_scene->verbs[_scene->verb_count],
               _path->verbs,
               _path->verb_count);
        memcpy(&_scene->points[_scene->point_count],
               _path->points,
               _path->point_count * sizeof(struct dj_point2d));
    }

    item->count          = (uint32_t)_path->verb_count;
    item->point_count    = (uint32_t)_path->point_count;
    _scene->verb_count  += (uint32_t)_path->verb_count;
    _scene->point_count += (uint32_t)_path->point_count;

    return item;
}

/*
d_scene2d_line
  A path of two points that borrows them.
*/
struct dj_scene2d_item*
d_scene2d_line(
    struct dj_scene2d* _scene,
    double             _x0,
    double             _y0,
    double             _x1,
    double             _y1
)
{
    uint8_t           verbs[2] =
        { (uint8_t)D_PATH2D_MOVE, (uint8_t)D_PATH2D_LINE };
    struct dj_point2d points[2] = { { _x0, _y0 }, { _x1, _y1 } };
    struct dj_path2d  path;  // filled before it is read

    d_path2d_init(&path);
    path.verbs       = verbs;
    path.points      = points;
    path.verb_count  = 2u;
    path.point_count = 2u;

    return d_scene2d_path(_scene,
                          &path);
}

/*
d_scene2d_text
  Its letters at the end of the row, terminated.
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
)
{
    struct dj_scene2d_item* item = d_internal_scene2d_add(_scene,
                                                          D_SCENE2D_SHAPE_TEXT,
                                                          _x,
                                                          _y);

    item->em     = _em;
    item->weight = _weight;
    item->anchor = _anchor;
    item->first  = _scene->text_count;

    if (!d_render_internal_room((void**)&_scene->text,
                                &_scene->text_room,
                                _scene->text_count + _size + 1u,
                                1u))
    {
        _scene->lost = true;

        return item;
    }

    if (_size > 0u)
    {
        memcpy(&_scene->text[_scene->text_count],
               _text,
               _size);
    }

    item->count                           = (uint32_t)_size;
    _scene->text_count                   += (uint32_t)_size + 1u;
    _scene->text[_scene->text_count - 1u] = '\0';

    return item;
}

/*
d_scene2d_text_within
  As much as text2d.h's table says fits.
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
)
{
    bool         cut  = false;
    const size_t kept = d_text2d_fit(_text,
                                     _size,
                                     _em,
                                     _width,
                                     _weight,
                                     &cut);

    if (!cut)
    {
        return d_scene2d_text(_scene,
                              _x,
                              _y,
                              _text,
                              _size,
                              _em,
                              _weight,
                              _anchor);
    }

    // three bytes more, over the end of what was kept
    struct dj_scene2d_item* item = d_scene2d_text(_scene,
                                                  _x,
                                                  _y,
                                                  _text,
                                                  kept,
                                                  _em,
                                                  _weight,
                                                  _anchor);

    if ( (_scene->lost) ||
         (!d_render_internal_room((void**)&_scene->text,
                                  &_scene->text_room,
                                  (size_t)_scene->text_count + 3u,
                                  1u)) )
    {
        _scene->lost = true;

        return item;
    }

    memcpy(&_scene->text[item->first + kept],
           D_TEXT2D_ELLIPSIS,
           sizeof(D_TEXT2D_ELLIPSIS));
    item->count        += 3u;
    _scene->text_count += 3u;

    return item;
}

// d_internal_scene2d_serials
//   how many pictures scenes have been given, on any thread.
static dj_atomic_uint d_internal_scene2d_serials = D_ATOMIC_VAR_INIT(0u);

/*
d_scene2d_picture
  In the row of them, whose state is then the scene's to free.
*/
struct dj_scene2d_item*
d_scene2d_picture(
    struct dj_scene2d*   _scene,
    double               _x,
    double               _y,
    double               _width,
    double               _height,
    struct dj_picture2d* _picture
)
{
    struct dj_scene2d_item* item = d_internal_scene2d_add(
                                       _scene,
                                       D_SCENE2D_SHAPE_PICTURE,
                                       _x,
                                       _y);

    item->width  = _width;
    item->height = _height;
    item->first  = _scene->picture_count;

    if (!d_render_internal_room((void**)&_scene->pictures,
                                &_scene->picture_room,
                                (size_t)_scene->picture_count + 1u,
                                sizeof(struct dj_picture2d)))
    {
        _scene->lost = true;
        d_picture2d_release(_picture);
    }
    else
    {
        _scene->pictures[_scene->picture_count]        = *_picture;
        _scene->pictures[_scene->picture_count].serial =
            (uint32_t)d_atomic_fetch_add_uint(&d_internal_scene2d_serials,
                                              1u) + 1u;
        _scene->picture_count                         += 1u;
        item->count                                    = 1u;
    }

    _picture->state = NULL;

    return item;
}

/*
d_scene2d_gradient
  In the rows of gradients and of stops.
*/
struct dj_scene2d_paint
d_scene2d_gradient(
    struct dj_scene2d*                _scene,
    const struct dj_scene2d_gradient* _gradient,
    const struct dj_scene2d_stop*     _stops,
    uint32_t                          _count
)
{
    struct dj_scene2d_paint paint = d_scene2d_paint_none();

    if (_count > 0u)
    {
        paint = d_scene2d_paint_solid(_stops[0].color,
                                      _stops[0].token);
    }

    if ( (_count == 0u)                                                 ||
         (!d_render_internal_room((void**)&_scene->gradients,
                                  &_scene->gradient_room,
                                  (size_t)_scene->gradient_count + 1u,
                                  sizeof(struct dj_scene2d_gradient)))  ||
         (!d_render_internal_room((void**)&_scene->stops,
                                  &_scene->stop_room,
                                  (size_t)_scene->stop_count + _count,
                                  sizeof(struct dj_scene2d_stop))) )
    {
        _scene->lost = ( (_scene->lost) ||
                         (_count > 0u) );

        return paint;
    }

    struct dj_scene2d_gradient* gradient =
        &_scene->gradients[_scene->gradient_count];

    *gradient       = *_gradient;
    gradient->first = _scene->stop_count;
    gradient->count = _count;
    memcpy(&_scene->stops[_scene->stop_count],
           _stops,
           (size_t)_count * sizeof(struct dj_scene2d_stop));
    paint.kind              = D_SCENE2D_PAINT_GRADIENT;
    paint.token             = 0u;
    paint.gradient          = _scene->gradient_count;
    _scene->gradient_count += 1u;
    _scene->stop_count     += _count;

    return paint;
}

/*
d_scene2d_shade
  Along the shape's own box.
*/
struct dj_scene2d_paint
d_scene2d_shade(
    struct dj_scene2d*      _scene,
    struct dj_color_rgba_u8 _from,
    uint32_t                _from_token,
    struct dj_color_rgba_u8 _to,
    uint32_t                _to_token,
    bool                    _across
)
{
    const struct dj_scene2d_stop     stops[2] =
        { { 0.0, _from, _from_token }, { 1.0, _to, _to_token } };
    const struct dj_scene2d_gradient gradient =
        { false, false, 0u, 0u, { 0.0, 0.0 },
          { (_across) ? 1.0 : 0.0, (_across) ? 0.0 : 1.0 }, 0.0 };

    return d_scene2d_gradient(_scene,
                              &gradient,
                              stops,
                              2u);
}

/*
d_scene2d_dash
  In the scene's row of numbers.
*/
void
d_scene2d_dash(
    struct dj_scene2d*        _scene,
    struct dj_scene2d_stroke* _stroke,
    const double*             _dashes,
    uint32_t                  _count
)
{
    const uint32_t first = d_internal_scene2d_numbers(_scene,
                                                      _dashes,
                                                      _count);

    _stroke->dashes     = (first == (uint32_t)-1) ? 0u : first;
    _stroke->dash_count = (first == (uint32_t)-1) ? 0u : _count;

    return;
}

/*
d_scene2d_shadow
  In the scene's row of them.
*/
void
d_scene2d_shadow(
    struct dj_scene2d*      _scene,
    struct dj_scene2d_item* _item,
    double                  _dx,
    double                  _dy,
    double                  _blur,
    struct dj_color_rgba_u8 _color
)
{
    const struct dj_scene2d_shadow  shadow = { _dx, _dy, _blur, _color };
    const struct dj_scene2d_shadow* last   =
        (_scene->shadow_count > 0u)
        ? &_scene->shadows[_scene->shadow_count - 1u]
        : NULL;

    // the last is often the same: a hundred nodes cast one shadow
    if ( (!last)                ||
         (last->dx != _dx)      ||
         (last->dy != _dy)      ||
         (last->blur != _blur)  ||
         (!d_color_rgba_u8_equal(last->color,
                                 _color)) )
    {
        if (!d_render_internal_room((void**)&_scene->shadows,
                                    &_scene->shadow_room,
                                    (size_t)_scene->shadow_count + 1u,
                                    sizeof(struct dj_scene2d_shadow)))
        {
            _scene->lost = true;

            return;
        }

        _scene->shadows[_scene->shadow_count] = shadow;
        _scene->shadow_count                 += 1u;
    }

    _item->shadow = _scene->shadow_count;

    return;
}


//==============================================================================
// 2.  READING ONE
//==============================================================================

/*
d_scene2d_transform_of
  A move alone, for nearly all.
*/
struct dj_affine2d
d_scene2d_transform_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
)
{
    struct dj_affine2d by = d_affine2d_make_translate(_item->x,
                                                      _item->y);

    if (_item->transform != 0u)
    {
        by = d_affine2d_after(by,
                              _scene->transforms[_item->transform - 1u]);
    }

    return by;
}

/*
d_scene2d_space_of
  From the nearest group out. A walk gives the same as it goes, for less.
*/
struct dj_affine2d
d_scene2d_space_of(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item
)
{
    struct dj_affine2d by = d_affine2d_identity();

    for (uint32_t group = _item->parent;
         group != 0u;
         group = _scene->items[group].parent)
    {
        by = d_affine2d_after(d_scene2d_transform_of(_scene,
                                                     &_scene->items[group]),
                              by);
    }

    return by;
}

/*
d_scene2d_outline
  By its shape; a corner is never rounder than half the side it is on.
*/
void
d_scene2d_outline(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_path2d*             _out
)
{
    if (_item->shape == D_SCENE2D_SHAPE_PATH)
    {
        const struct dj_path2d path = d_scene2d_path_of(_scene,
                                                        _item);

        d_path2d_add_path(_out,
                          &path,
                          NULL);

        return;
    }

    if (_item->shape == D_SCENE2D_SHAPE_CIRCLE)
    {
        d_path2d_add_ellipse(_out,
                             _item->x,
                             _item->y,
                             _item->radius,
                             _item->radius);

        return;
    }

    const bool       group = (_item->shape == D_SCENE2D_SHAPE_GROUP);
    struct dj_rect2d box   = d_rect2d_make((group) ? 0.0 : _item->x,
                                           (group) ? 0.0 : _item->y,
                                           _item->width,
                                           _item->height);
    const double     most  = fmax(0.0,
                                  fmin(_item->width,
                                       _item->height) / 2.0);
    double           corners[4];  // filled before it is read

    if (_item->shape == D_SCENE2D_SHAPE_TEXT)
    {
        box = d_internal_scene2d_item_box(_scene,
                                          _item);
    }

    for (size_t each = 0u; each < 4u; ++each)
    {
        corners[each] = fmin(
            (_item->corners != 0u)
                             ? _scene->numbers[_item->corners - 1u + each]
                             : _item->radius,
            most);
    }

    d_path2d_add_round_rect(_out,
                            box,
                            corners);

    return;
}

/*
d_scene2d_walk_begin
  Before the first item; the group of them all is not come to.
*/
void
d_scene2d_walk_begin(
    struct dj_scene2d_walk*  _walk,
    const struct dj_scene2d* _scene,
    struct dj_affine2d       _base
)
{
    _walk->scene   = _scene;
    _walk->item    = NULL;
    _walk->by      = _base;
    _walk->opacity = 1.0;
    _walk->leaves  = false;
    _walk->next    = 1u;
    _walk->last    = _scene->item_count;
    _walk->group   = 0u;
    _walk->within  = 0u;
    _walk->base    = _base;

    return;
}

/*
d_scene2d_walk_begin_item
  What is outside the item is as if it were not there.
*/
void
d_scene2d_walk_begin_item(
    struct dj_scene2d_walk*       _walk,
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_affine2d            _base
)
{
    d_scene2d_walk_begin(_walk,
                         _scene,
                         _base);
    _walk->next   = (uint32_t)(_item - _scene->items);
    _walk->last   = _item->end;
    _walk->group  = _item->parent;
    _walk->within = _item->parent;

    return;
}

/*
d_scene2d_walk_next
  In the order they stand.
*/
bool
d_scene2d_walk_next(
    struct dj_scene2d_walk* _walk
)
{
    const struct dj_scene2d* scene = _walk->scene;

    // what a group did ends with it: its own is found again from the outside
    if (_walk->leaves)
    {
        struct dj_affine2d by      = d_affine2d_identity();
        double             opacity = 1.0;

        _walk->group = _walk->item->parent;

        for (uint32_t group = _walk->group;
             group != _walk->within;
             group = scene->items[group].parent)
        {
            by       = d_affine2d_after(d_scene2d_transform_of(
                                            scene,
                                            &scene->items[group]),
                                        by);
            opacity *= scene->items[group].opacity;
        }

        _walk->by      = d_affine2d_after(_walk->base,
                                          by);
        _walk->opacity = opacity;
        _walk->leaves  = false;
    }

    if ( (_walk->group != _walk->within) &&
         (_walk->next >= scene->items[_walk->group].end) )
    {
        _walk->item   = &scene->items[_walk->group];
        _walk->leaves = true;

        return true;
    }

    if (_walk->next >= _walk->last)
    {
        return false;
    }

    _walk->item = &scene->items[_walk->next];

    if (_walk->item->shape == D_SCENE2D_SHAPE_GROUP)
    {
        _walk->by       = d_affine2d_after(_walk->by,
                                           d_scene2d_transform_of(scene,
                                                                  _walk->item));
        _walk->opacity *= _walk->item->opacity;
        _walk->group    = _walk->next;
    }

    _walk->next += 1u;

    return true;
}

/*
d_scene2d_count
  Every one is looked at.
*/
uint32_t
d_scene2d_count(
    const struct dj_scene2d* _scene,
    uint32_t                 _role
)
{
    uint32_t count = 0u;

    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        count += (_scene->items[at].role == _role) ? 1u : 0u;
    }

    return count;
}

/*
d_scene2d_find
  From the first.
*/
const struct dj_scene2d_item*
d_scene2d_find(
    const struct dj_scene2d* _scene,
    uint32_t                 _ref
)
{
    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        if (_scene->items[at].ref == _ref)
        {
            return &_scene->items[at];
        }
    }

    return NULL;
}

// D_INTERNAL_SCENE2D_HIT_SLACK
//   constant: how far outside its box a line may be picked: as far as the
// widest one is taken to be.
#define D_INTERNAL_SCENE2D_HIT_SLACK 12.0

/**
 * @brief Whether a box holds a place, or nearly.
 *
 * @param[in] _box    the box.
 * @param[in] _place  the place.
 * @param[in] _slack  how far outside is near enough.
 * @return true if so.
 */
static
bool
d_internal_scene2d_holds(
    struct dj_rect2d  _box,
    struct dj_point2d _place,
    double            _slack
)
{
    return ( (_place.x >= (_box.x0 - _slack))  &&
             (_place.x <= (_box.x1 + _slack))  &&
             (_place.y >= (_box.y0 - _slack))  &&
             (_place.y <= (_box.y1 + _slack)) );
}

/**
 * @brief Whether an item is picked at a place near its box.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the item.
 * @param[in] _box    its box.
 * @param[in] _place  the place, in the space the item is in.
 * @return true if so.
 */
static
bool
d_internal_scene2d_item_holds(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_rect2d              _box,
    struct dj_point2d             _place
)
{
    if (_item->shape == D_SCENE2D_SHAPE_CIRCLE)
    {
        // a small one is easier to pick than it is to see
        const double reach = _item->radius + 2.0;
        const double dx    = _place.x - _item->x;
        const double dy    = _place.y - _item->y;

        return (((dx * dx) + (dy * dy)) <= (reach * reach));
    }

    if (_item->shape != D_SCENE2D_SHAPE_PATH)
    {
        return d_internal_scene2d_holds(_box,
                                        _place,
                                        0.0);
    }

    const struct dj_path2d path  = d_scene2d_path_of(_scene,
                                                     _item);
    const double           reach = fmin(fmax(3.0,
                                             2.0 * _item->stroke.width),
                                        D_INTERNAL_SCENE2D_HIT_SLACK);
    const bool             line  = d_scene2d_stroke_draws(&_item->stroke);

    // one that is not seen at all is there to be found in, all of it
    const bool whole = ( (_item->fill.kind != D_SCENE2D_PAINT_NONE) ||
                         (!line) );

    return ( ((whole) && (d_path2d_contains(&path,
                                            _place.x,
                                            _place.y,
                                            D_PATH2D_NONZERO,
                                            0.25))) ||
             ((line) && (d_path2d_distance(&path,
                                           _place.x,
                                           _place.y,
                                           0.25) <= reach)) );
}

/*
d_scene2d_hit
  From the back to the front, the last that holds the place kept; a group
whose box is far from it is passed over with all that is in it.
*/
const struct dj_scene2d_item*
d_scene2d_hit(
    const struct dj_scene2d* _scene,
    double                   _x,
    double                   _y
)
{
    const struct dj_scene2d_item* found = NULL;
    struct dj_scene2d_walk        walk;  // filled before it is read

    if (!_scene->boxes)
    {
        return NULL;
    }

    d_scene2d_walk_begin(&walk,
                         _scene,
                         d_affine2d_identity());

    // what is drawn later is in front, and what is in a group before the group
    while (d_scene2d_walk_next(&walk))
    {
        const struct dj_scene2d_item* item = walk.item;
        const uint32_t                at   = (uint32_t)(item - _scene->items);

        if (walk.leaves)
        {
            continue;
        }

        // a group's own box is in the space it is in, which is the one before
        const bool         group = (item->shape == D_SCENE2D_SHAPE_GROUP);
        struct dj_affine2d back;  // likewise

        if (!d_affine2d_invert(walk.by,
                               &back))
        {
            continue;
        }

        struct dj_point2d place  = d_affine2d_apply(&back,
                                                    _x,
                                                    _y);
        bool              within = true;

        if (group)
        {
            const struct dj_affine2d by = d_scene2d_transform_of(_scene,
                                                                 item);

            within = ( (!item->clip) ||
                       (d_internal_scene2d_holds(d_rect2d_make(0.0,
                                                               0.0,
                                                               item->width,
                                                               item->height),
                                                 place,
                                                 0.0)) );
            place  = d_affine2d_apply(&by,
                                      place.x,
                                      place.y);
        }

        if ( (!within) ||
             (!d_internal_scene2d_holds(_scene->boxes[at],
                                        place,
                                        D_INTERNAL_SCENE2D_HIT_SLACK)) )
        {
            // nothing in a group is outside it, but for a line's width, and
            // that not where the group holds it in
            if (group)
            {
                d_scene2d_walk_skip(&walk);
            }

            continue;
        }

        if ( (item->hit)        &&
             (item->ref != 0u)  &&
             (d_internal_scene2d_item_holds(_scene,
                                            item,
                                            _scene->boxes[at],
                                            place)) )
        {
            found = item;
        }
    }

    return found;
}
