/*******************************************************************************
* djinterp [render]                                                render_room.c
*
*   Room for arrays that grow (render_room.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/render_room.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render_room.h"  // corresponding header
// std
#include <stdlib.h>  // realloc


//==============================================================================
// 1.  ROOM
//==============================================================================

/*
d_render_internal_room
  By half as much again, eight at first.
*/
bool
d_render_internal_room(
    void**    _items,
    uint32_t* _capacity,
    size_t    _needed,
    size_t    _size
)
{
    if (_needed <= *_capacity)
    {
        return true;
    }

    size_t capacity = (size_t)*_capacity + ((size_t)*_capacity / 2u);

    capacity = (capacity < 8u) ? 8u : capacity;
    capacity = (capacity < _needed) ? _needed : capacity;

    // more than a number of 32 bits counts, or a size holds
    if ( (capacity > 0xFFFFFFFEu) ||
         (capacity > ((size_t)-1 / _size)) )
    {
        return false;
    }

    void* grown = realloc(*_items,
                          capacity * _size);

    if (!grown)
    {
        return false;
    }

    *_items    = grown;
    *_capacity = (uint32_t)capacity;

    return true;
}
