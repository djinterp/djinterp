/*******************************************************************************
* djinterp [render]                                             diagram2d_draw.h
*
* What is drawn of a diagram (diagram2d.h): all of it at once, or its nodes, its
* links and their words one by one, for a program that says more of them.
*   A dot has paper about it and its words beside it, and a box its words in it.
* A box with a colour of its own is that colour, faint, and one with none a
* little darker than the paper; a dot with none has the first of the look's
* series.
*
* HOW TO USE
* ----------
*     d_scene2d_begin(&scene, node->ref, node->at.x, node->at.y);
*     d_diagram2d_draw_body(&diagram, 0u, &look,
*                           d_diagram2d_outline(&diagram, 0u, &look), &scene);
*     d_diagram2d_draw_label(&diagram, 0u, &look, &scene);
*     d_scene2d_end(&scene);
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
* path:      /inc/djinterp/modules/render/c/diagram2d_draw.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ONE BY ONE
    ----------
    1.  A node
         1.  d_diagram2d_outline
         2.  d_diagram2d_draw_body
         3.  d_diagram2d_draw_label
    2.  A link
         1.  D_DIAGRAM2D_WORDS_SIZE
         2.  d_diagram2d_draw_words
2.  ALL OF IT
    ---------
    1.  A scene
         1.  d_diagram2d_draw
*/

#ifndef DJINTERP_C_RENDER_DIAGRAM2D_DRAW_H
#define DJINTERP_C_RENDER_DIAGRAM2D_DRAW_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./diagram2d.h"          // dj_diagram2d
#include "./look2d.h"             // dj_look2d
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ONE BY ONE
//==============================================================================

// 1.1    A node
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief What a node nobody has picked is lined with: the paper about a dot;
 *        the colour of a box, or of an axis where it has none.
 *
 * @param[in] _diagram  the diagram, laid out.
 * @param[in] _node     the node's number.
 * @param[in] _look     what it looks like.
 * @return the line.
 */
struct dj_scene2d_stroke
d_diagram2d_outline(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look
);

// 1.1.2
/**
 * @brief Draws a dot, or a box without its words, about 0, 0: in a group that
 *        has been begun at the middle of the node.
 *
 * @param[in]     _diagram  the diagram, laid out.
 * @param[in]     _node     the node's number.
 * @param[in]     _look     what it looks like.
 * @param[in]     _stroke   its line: d_diagram2d_outline, or another for one
 *                          that is picked.
 * @param[in,out] _scene    the scene.
 * @return its item, for a role of its own; good until the next is added.
 */
struct dj_scene2d_item*
d_diagram2d_draw_body(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look,
    struct dj_scene2d_stroke   _stroke,
    struct dj_scene2d*         _scene
);

// 1.1.3
/**
 * @brief Draws the words of a node, in the same group: within a box, or beside
 *        a dot on a little paper, for a line may run under them.
 *
 * @param[in]     _diagram  the diagram, laid out.
 * @param[in]     _node     the node's number.
 * @param[in]     _look     what it looks like.
 * @param[in,out] _scene    the scene.
 * @return the item of the words; NULL for those that have no room.
 */
struct dj_scene2d_item*
d_diagram2d_draw_label(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look,
    struct dj_scene2d*         _scene
);

// 1.2    A link
//------------------------------------------------------------------------------
// 1.2.1
// D_DIAGRAM2D_WORDS_SIZE
//   constant: how large the words on a link are, for the diagram's own.
#define D_DIAGRAM2D_WORDS_SIZE 0.9

// 1.2.2
/**
 * @brief Draws the words of a link, in a group of their own at the middle of
 *        its line.
 *
 * @param[in]     _diagram  the diagram, laid out.
 * @param[in]     _link     the link's number.
 * @param[in]     _look     what they look like.
 * @param[in]     _ref      what their group is called; 0 for nothing.
 * @param[in,out] _scene    the scene.
 * @return the item of the words; NULL for a link with none, or no room for
 *         them.
 */
struct dj_scene2d_item*
d_diagram2d_draw_words(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    const struct dj_look2d*    _look,
    uint32_t                   _ref,
    struct dj_scene2d*         _scene
);


//==============================================================================
// 2.  ALL OF IT
//==============================================================================

// 2.1    A scene
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a diagram: its links, their words, and then its nodes, each
 *        called what its row says and picked by a pointer where that is
 *        something.
 *
 * @param[in]     _diagram  the diagram, laid out.
 * @param[in]     _look     what it looks like.
 * @param[in,out] _scene    the scene.
 */
void
d_diagram2d_draw(
    const struct dj_diagram2d* _diagram,
    const struct dj_look2d*    _look,
    struct dj_scene2d*         _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DIAGRAM2D_DRAW_H
