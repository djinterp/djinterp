/*******************************************************************************
* djinterp [render]                                             charts2d_tests.c
*
* What the charts' suite shares: a look with a role for every part, a chart of
* three runs, and what is asked of a scene.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/charts2d_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./charts2d_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, isfinite
#include <stddef.h>  // NULL
#include <string.h>  // strcmp


/*
d_tests_charts2d_look
  Black on white, and numbers for names.
*/
struct dj_look2d
d_tests_charts2d_look(void)
{
    const struct dj_color_rgba_u8 white   =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);
    const struct dj_palette2d     palette = d_palette2d_of_paper(white);
    struct dj_look2d              look    = d_look2d_of(&palette);

    look.roles.label  = D_TESTS_CHARTS2D_ROLE_LABEL;
    look.roles.tick   = D_TESTS_CHARTS2D_ROLE_TICK;
    look.roles.rule   = D_TESTS_CHARTS2D_ROLE_RULE;
    look.roles.key    = D_TESTS_CHARTS2D_ROLE_KEY;
    look.roles.series = D_TESTS_CHARTS2D_ROLE_SERIES;
    look.roles.mark   = D_TESTS_CHARTS2D_ROLE_MARK;
    look.roles.point  = D_TESTS_CHARTS2D_ROLE_POINT;
    look.roles.under  = D_TESTS_CHARTS2D_ROLE_UNDER;
    look.roles.room   = D_TESTS_CHARTS2D_ROLE_ROOM;
    look.roles.trend  = D_TESTS_CHARTS2D_ROLE_TREND;
    look.roles.total  = D_TESTS_CHARTS2D_ROLE_TOTAL;
    look.roles.node   = D_TESTS_CHARTS2D_ROLE_NODE;
    look.roles.link   = D_TESTS_CHARTS2D_ROLE_LINK;

    return look;
}

/*
d_tests_charts2d_open
  Each run with a hue of its own, and its marks with names.
*/
void
d_tests_charts2d_open(
    struct dj_tests_charts2d_sales*  _sales,
    const struct dj_chart2d_options* _options
)
{
    static const char* const MONTHS[D_TESTS_CHARTS2D_PLACES] = { "Jan", "Feb",
                                                                 "Mar", "Apr" };
    static const char* const NAMES[D_TESTS_CHARTS2D_RUNS]    = { "North",
                                                                 "South",
                                                                 "West" };
    static const double VALUES[D_TESTS_CHARTS2D_RUNS]
                              [D_TESTS_CHARTS2D_PLACES] =
    {
        { 30.0, 10.0, 40.0, 20.0 },
        { 5.0,  12.5, 20.0, 10.0 },
        { 1.5,  3.0,  3.0,  2.0  }
    };
    const struct dj_look2d look = d_tests_charts2d_look();

    d_scene2d_init(&_sales->scene);
    d_scene2d_set_view(&_sales->scene,
                       0.0,
                       0.0,
                       640.0,
                       360.0);
    d_chart2d_init(&_sales->chart,
                   &look,
                   d_rect2d_make(20.0,
                                 20.0,
                                 600.0,
                                 320.0),
                   _options);

    for (uint32_t run = 0u; run < D_TESTS_CHARTS2D_RUNS; ++run)
    {
        const struct dj_scene2d_paint hue = d_look2d_series(&look,
                                                            run);

        _sales->runs[run]      = d_chart2d_run_of(NAMES[run],
                                                  hue,
                                                  _sales->much[run]);
        _sales->runs[run].ref  = 201u + run;
        _sales->runs[run].refs = _sales->refs[run];

        for (uint32_t place = 0u; place < D_TESTS_CHARTS2D_PLACES; ++place)
        {
            _sales->much[run][place] = VALUES[run][place];
            _sales->refs[run][place] = 301u + (run * 10u) + place;
        }
    }

    _sales->chart.title       = "Sales";
    _sales->chart.runs        = _sales->runs;
    _sales->chart.run_count   = D_TESTS_CHARTS2D_RUNS;
    _sales->chart.names       = MONTHS;
    _sales->chart.place_count = D_TESTS_CHARTS2D_PLACES;

    return;
}

/*
d_tests_charts2d_close
  Both.
*/
void
d_tests_charts2d_close(
    struct dj_tests_charts2d_sales* _sales
)
{
    d_chart2d_release(&_sales->chart);
    d_scene2d_release(&_sales->scene);

    return;
}

/*
d_tests_charts2d_is_right
  By the box of all of it, and then item by item.
*/
bool
d_tests_charts2d_is_right(
    struct dj_scene2d* _scene
)
{
    bool right = d_scene2d_finish(_scene);

    const struct dj_rect2d all = d_scene2d_bounds(_scene);

    right = ( (right)            &&
              (all.x0 >= -1.0)   &&
              (all.y0 >= -1.0)   &&
              (all.x1 <= 641.0)  &&
              (all.y1 <= 361.0) );

    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        const struct dj_scene2d_item* item = &_scene->items[at];

        right = ( (right)                   &&
                  (isfinite(item->x))       &&
                  (isfinite(item->y))       &&
                  (isfinite(item->width))   &&
                  (isfinite(item->height))  &&
                  (item->width >= 0.0)      &&
                  (item->height >= 0.0) );
    }

    return right;
}

/*
d_tests_charts2d_mark
  The group, and then what is in it.
*/
const struct dj_scene2d_item*
d_tests_charts2d_mark(
    const struct dj_scene2d* _scene,
    uint32_t                 _ref
)
{
    const struct dj_scene2d_item* group = d_scene2d_find(_scene,
                                                         _ref);

    const uint32_t first = (group) ? (uint32_t)(group - _scene->items) : 0u;
    const uint32_t end   = (group) ? group->end : 0u;

    for (uint32_t at = first; at < end; ++at)
    {
        if (_scene->items[at].role == D_TESTS_CHARTS2D_ROLE_MARK)
        {
            return &_scene->items[at];
        }
    }

    return NULL;
}

/*
d_tests_charts2d_says
  Every text is looked at.
*/
bool
d_tests_charts2d_says(
    const struct dj_scene2d* _scene,
    const char*              _text
)
{
    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        if ( (_scene->items[at].shape == D_SCENE2D_SHAPE_TEXT) &&
             (strcmp(d_scene2d_text_of(_scene,
                                       &_scene->items[at]),
                     _text) == 0) )
        {
            return true;
        }
    }

    return false;
}

/*
d_tests_charts2d_near
  By what is between them.
*/
bool
d_tests_charts2d_near(
    double _a,
    double _b
)
{
    return (fabs(_a - _b) <= 1e-6);
}

/*
d_tests_charts2d_next
  A multiplication and an addition.
*/
uint32_t
d_tests_charts2d_next(
    uint32_t* _state,
    uint32_t  _below
)
{
    *_state = (*_state * 1664525u) + 1013904223u;

    return (*_state >> 16) % _below;
}
