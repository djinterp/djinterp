/*******************************************************************************
* djinterp [render]                                                     look2d.c
*
*   How a picture that has a look begins (look2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/look2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // its header
// std
#include <string.h>  // strlen


//==============================================================================
// 1.  LOOKS
//==============================================================================

/*
d_look2d_open
  The title is what the picture says of itself, and is not drawn.
*/
void
d_look2d_open(
    const struct dj_look2d* _look,
    const char*             _title,
    struct dj_scene2d*      _scene
)
{
    d_scene2d_set_title(_scene,
                        _title,
                        strlen(_title));
    d_scene2d_set_font(_scene,
                       _look->font,
                       strlen(_look->font));
    _scene->background = _look->paper;

    return;
}
