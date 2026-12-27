/*******************************************************************************
* djinterp [render]                                            diagram2d_words.h
*
* Where the words of a diagram go: beside each dot, on the side its links leave
* free, and on the middle of each link, or beside it where they would hide it.
*
* HOW TO USE
* ----------
*   Included by diagram2d.c alone.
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
* path:      /src/djinterp/modules/render/c/diagram2d_words.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ABOUT A LINE
    ------------
    1.  What is kept free
         1.  D_DIAGRAM2D_INTERNAL_BARBS
         2.  D_DIAGRAM2D_INTERNAL_BARBS_MORE
         3.  d_diagram2d_internal_apart
         4.  d_diagram2d_internal_barbs
2.  WORDS
    -----
    1.  Beside a dot
         1.  d_diagram2d_internal_name
    2.  On a link
         1.  d_diagram2d_internal_trace
*/

#ifndef DJINTERP_C_RENDER_DIAGRAM2D_WORDS_H
#define DJINTERP_C_RENDER_DIAGRAM2D_WORDS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_rect2d
#include "../../../../../inc/djinterp/modules/render/c/diagram2d.h"  // dj_diagram2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ABOUT A LINE
//==============================================================================

// 1.1    What is kept free
//------------------------------------------------------------------------------
// 1.1.1
// D_DIAGRAM2D_INTERNAL_BARBS
//   constant: how long an arrow's barbs are, on a line of no width.
#define D_DIAGRAM2D_INTERNAL_BARBS 5.0

// 1.1.2
// D_DIAGRAM2D_INTERNAL_BARBS_MORE
//   constant: how much longer they are for each unit it is wide.
#define D_DIAGRAM2D_INTERNAL_BARBS_MORE 1.5

// 1.1.3
/**
 * @brief How much paper there is between a line and a node.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _wide     how wide the line is.
 * @return it, from the middle of the line.
 */
D_STATIC_INLINE
double
d_diagram2d_internal_apart(
    const struct dj_diagram2d* _diagram,
    double                     _wide
)
{
    return 1.0 + (_wide / 2.0) + ((_diagram->how.dots)
                                  ? _diagram->how.ring
                                  : 0.0);
}

// 1.1.4
/**
 * @brief How long the barbs of a line's arrow are.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _wide     how wide the line is.
 * @return it; 0 where links have no arrows.
 */
D_STATIC_INLINE
double
d_diagram2d_internal_barbs(
    const struct dj_diagram2d* _diagram,
    double                     _wide
)
{
    return (_diagram->how.arrows)
           ? (D_DIAGRAM2D_INTERNAL_BARBS +
              (_wide * D_DIAGRAM2D_INTERNAL_BARBS_MORE))
           : 0.0;
}


//==============================================================================
// 2.  WORDS
//==============================================================================

// 2.1    Beside a dot
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Decides which dots have words, and where: the heaviest and the best
 *        linked first, where not all have room.
 *
 * @param[in,out] _diagram  the diagram, its links planned.
 * @return true, or false without memory.
 */
bool
d_diagram2d_internal_name(
    struct dj_diagram2d* _diagram
);

// 2.2    On a link
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Looks at every link before one is drawn, and finds the places of their
 *        words.
 *
 * @param[in,out] _diagram  the diagram, its links planned and its dots named.
 * @return the box all of it is in.
 */
struct dj_rect2d
d_diagram2d_internal_trace(
    struct dj_diagram2d* _diagram
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DIAGRAM2D_WORDS_H
