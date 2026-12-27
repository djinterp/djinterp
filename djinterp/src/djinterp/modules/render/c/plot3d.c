/*******************************************************************************
* djinterp [render]                                                     plot3d.c
*
*   What is about a space in a scene (plot3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/plot3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/plot3d.h"  // its header
// std
#include <math.h>    // fmax
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/picture2d.h"  // dj_picture2d


//==============================================================================
// 1.  A SPACE IN A PICTURE
//==============================================================================

/*
d_plot3d_init
  What it is of is set after.
*/
void
d_plot3d_init(
    struct dj_plot3d*       _out,
    const struct dj_look2d* _look,
    struct dj_rect2d        _whole
)
{
    _out->look  = *_look;
    _out->title = "";
    _out->about = "";
    _out->whole = _whole;
    _out->room  = _whole;
    _out->eye   = d_stage3d_eye_plain();
    _out->low   = d_vec3d_make(-1.0,
                               0.0,
                               -1.0);
    _out->high  = d_vec3d_make(1.0,
                               1.26,
                               1.0);

    for (uint32_t way = 0u; way < 3u; ++way)
    {
        _out->axes[way] = d_axis3d_over(0.0,
                                        1.0,
                                        5u,
                                        false,
                                        false);
    }

    d_labels2d_init(&_out->words,
                    d_rect2d_none());

    return;
}

/*
d_plot3d_release
  Where its words are.
*/
void
d_plot3d_release(
    struct dj_plot3d* _plot
)
{
    d_labels2d_release(&_plot->words);

    return;
}


//==============================================================================
// 2.  WHAT IS ABOUT IT
//==============================================================================

/*
d_plot3d_head
  By captions2d.h.
*/
void
d_plot3d_head(
    struct dj_plot3d*      _plot,
    const struct dj_key2d* _keys,
    uint32_t               _count,
    struct dj_scene2d*     _scene
)
{
    const double wide = _plot->whole.x1 - _plot->whole.x0;

    _plot->room     = _plot->whole;
    _plot->room.y0 += d_captions2d_title(_scene,
                                         &_plot->look,
                                         _plot->room.x0,
                                         _plot->room.y0,
                                         wide,
                                         _plot->title,
                                         _plot->about);

    if (_count > 0u)
    {
        _plot->room.y0 += d_captions2d_keys(_scene,
                                            &_plot->look,
                                            _plot->room.x0,
                                            _plot->room.y0,
                                            wide,
                                            _keys,
                                            _count);
    }

    _plot->room.y1 = fmax(_plot->room.y1,
                          _plot->room.y0 + 24.0);

    return;
}


//==============================================================================
// 3.  DRAWING IT
//==============================================================================

/*
d_plot3d_frame
  By axes3d.h.
*/
void
d_plot3d_frame(
    struct dj_plot3d*        _plot,
    const struct dj_stage3d* _stage,
    struct dj_scene2d*       _scene
)
{
    const struct dj_point2d corner = { _plot->room.x0, _plot->room.y0 };

    d_axes3d_draw(_plot->axes,
                  &_plot->look,
                  _stage,
                  corner,
                  _plot->low,
                  _plot->high,
                  &_plot->words,
                  _scene);

    return;
}

/*
d_plot3d_show
  Drawn when what shows the scene asks for it.
*/
struct dj_scene2d_item*
d_plot3d_show(
    const struct dj_plot3d* _plot,
    struct dj_stage3d*      _stage,
    struct dj_scene2d*      _scene
)
{
    const struct dj_rect2d room = _plot->room;
    struct dj_picture2d    picture;  // filled before it is read

    if (!d_stage3d_picture(_stage,
                           &picture))
    {
        return NULL;
    }

    return d_scene2d_picture(_scene,
                             room.x0,
                             room.y0,
                             room.x1 - room.x0,
                             room.y1 - room.y0,
                             &picture);
}

/*
d_plot3d_word
  The words of its axes stand outside it, and are there already.
*/
bool
d_plot3d_word(
    struct dj_plot3d*  _plot,
    struct dj_point2d  _at,
    const char*        _text,
    struct dj_scene2d* _scene
)
{
    const struct dj_rect2d view = d_rect2d_make(_scene->x,
                                                _scene->y,
                                                _scene->width,
                                                _scene->height);

    // over the picture or in it, as far as the scene is seen, and not in the
    // title
    _plot->words.within    = (_scene->width > 0.0) ? view : _plot->whole;
    _plot->words.within.y0 = _plot->room.y0 - 12.0;

    return d_captions2d_name(_scene,
                             &_plot->look,
                             &_plot->words,
                             _at,
                             _text);
}

/*
d_plot3d_outline
  A path the item has a copy of.
*/
struct dj_scene2d_item*
d_plot3d_outline(
    const struct dj_plot3d*  _plot,
    const struct dj_stage3d* _stage,
    const struct dj_mesh3d*  _mesh,
    struct dj_rect2d*        _box,
    struct dj_scene2d*       _scene
)
{
    const struct dj_point2d corner = { _plot->room.x0, _plot->room.y0 };
    struct dj_scene2d_item* item   = NULL;
    struct dj_path2d        path;  // filled before it is read

    d_path2d_init(&path);

    if (d_stage3d_outline(_stage,
                          _mesh,
                          corner,
                          &path,
                          _box))
    {
        item = d_scene2d_path(_scene,
                              &path);
    }

    d_path2d_release(&path);

    return item;
}
