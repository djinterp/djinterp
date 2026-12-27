/*******************************************************************************
* djinterp [render]                                             render2d_tests.c
*
* The 2D renderer's suite, what its blocks share.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <math.h>    // fabs
#include <string.h>  // strlen


/*
d_tests_render2d_next
  Marsaglia's xorshift, 64 bits, its high half used.
*/
uint32_t
d_tests_render2d_next(
    uint64_t* _state,
    uint32_t  _below
)
{
    uint64_t state = *_state;

    state  ^= state << 13;
    state  ^= state >> 7;
    state  ^= state << 17;
    *_state = state;

    return (uint32_t)(((state >> 32) * _below) >> 32);
}

/*
d_tests_render2d_near
  NaN is no nearer than anything.
*/
bool
d_tests_render2d_near(
    double _a,
    double _b,
    double _within
)
{
    return (fabs(_a - _b) <= _within);
}

/*
d_tests_render2d_path
  The path is made first, so that it can be released whatever the data.
*/
bool
d_tests_render2d_path(
    struct dj_path2d* _path,
    const char*       _data
)
{
    d_path2d_init(_path);

    return d_path2d_read_svg(_data,
                             strlen(_data),
                             _path);
}

/*
d_tests_render2d_random
  One to three parts, each of three to six lines or curves, every second one
closed.
*/
void
d_tests_render2d_random(
    uint64_t*         _state,
    double            _size,
    struct dj_path2d* _path
)
{
    const uint32_t parts = 1u + d_tests_render2d_next(_state,
                                                      3u);

    d_path2d_init(_path);

    for (uint32_t part = 0u; part < parts; ++part)
    {
        const uint32_t steps = 3u + d_tests_render2d_next(_state,
                                                          4u);

        for (uint32_t step = 0u; step <= steps; ++step)
        {
            double at[6];

            for (size_t each = 0u; each < 6u; ++each)
            {
                at[each] =
                    (_size * (double)d_tests_render2d_next(_state,
                                                           100000u)) / 100000.0;
            }

            if (step == 0u)
            {
                d_path2d_move_to(_path,
                                 at[0],
                                 at[1]);
            }
            else if (d_tests_render2d_next(_state,
                                           2u) == 0u)
            {
                d_path2d_line_to(_path,
                                 at[0],
                                 at[1]);
            }
            else
            {
                d_path2d_cubic_to(_path,
                                  at[0],
                                  at[1],
                                  at[2],
                                  at[3],
                                  at[4],
                                  at[5]);
            }
        }

        if ((part % 2u) == 0u)
        {
            d_path2d_close(_path);
        }
    }

    return;
}
