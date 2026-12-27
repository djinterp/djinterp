/*******************************************************************************
* djinterp [render]                                                render_room.h
*
* Room for arrays that grow, for what render keeps in rows: items, points,
* letters, faces. Nothing installs it.
*
* HOW TO USE
* ----------
*     if (!d_render_internal_room((void**)&scene->items, &scene->item_room,
*                                 (size_t)scene->item_count + 1u,
*                                 sizeof(struct dj_scene2d_item)))
*     {
*         return NULL;
*     }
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
* path:      /src/djinterp/modules/render/c/render_room.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROOM
    ----
    1.  Growing
         1.  d_render_internal_room
*/

#ifndef DJINTERP_C_RENDER_ROOM_H
#define DJINTERP_C_RENDER_ROOM_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ROOM
//==============================================================================

// 1.1    Growing
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Sees that an array has room for some things.
 *
 * @param[in,out] _items     the array; NULL for one that is empty.
 * @param[in,out] _capacity  how many things it has room for.
 * @param[in]     _needed    how many it must have room for.
 * @param[in]     _size      how large a thing is.
 * @return true, or false without memory, the array as it was.
 */
bool
d_render_internal_room(
    void**    _items,
    uint32_t* _capacity,
    size_t    _needed,
    size_t    _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_ROOM_H
