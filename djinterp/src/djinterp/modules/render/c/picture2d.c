/*******************************************************************************
* djinterp [render]                                                  picture2d.c
*
*   The ops of an image that is held as pixels (picture2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/picture2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/picture2d.h"  // its header
// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"  // dj_raster2d


//==============================================================================
// 1.  PICTURES
//==============================================================================

// dj_internal_picture2d_image
//   struct: an image's pixels, and whether they are blended where it is
// enlarged.
struct dj_internal_picture2d_image
{
    struct dj_surface2d pixels;
    bool                smooth;
};

/**
 * @brief Copies an image.
 *
 * @param[in] _state  the image.
 * @return the copy; NULL without memory.
 */
static
void*
d_internal_picture2d_copy(
    const void* _state
)
{
    const struct dj_internal_picture2d_image* from  =
        (const struct dj_internal_picture2d_image*)_state;
    struct dj_internal_picture2d_image*       image =
        (struct dj_internal_picture2d_image*)malloc(sizeof(*image));

    if ( (!image) ||
         (!d_surface2d_init(&image->pixels,
                            from->pixels.width,
                            from->pixels.height)) )
    {
        free(image);

        return NULL;
    }

    image->smooth = from->smooth;

    for (size_t y = 0u; y < from->pixels.height; ++y)
    {
        memcpy(image->pixels.pixels + (y * image->pixels.stride),
               from->pixels.pixels + (y * from->pixels.stride),
               4u * from->pixels.width);
    }

    return image;
}

/**
 * @brief Frees an image.
 *
 * @param[in,out] _state  the image.
 */
static
void
d_internal_picture2d_release(
    void* _state
)
{
    struct dj_internal_picture2d_image* image =
        (struct dj_internal_picture2d_image*)_state;

    d_surface2d_release(&image->pixels);
    free(image);

    return;
}

/**
 * @brief Draws an image to fill a surface.
 *
 * @param[in]     _state  the image.
 * @param[in,out] _out    the surface.
 * @return true, or false without memory.
 */
static
bool
d_internal_picture2d_draw(
    const void*          _state,
    struct dj_surface2d* _out
)
{
    const struct dj_internal_picture2d_image* image =
        (const struct dj_internal_picture2d_image*)_state;
    // filled before it is read
    struct dj_raster2d                        raster;
    struct dj_path2d                          box;     // likewise

    if ( (image->pixels.width == 0u) ||
         (image->pixels.height == 0u) )
    {
        return true;
    }

    const struct dj_affine2d place = d_affine2d_make_scale(
        (double)_out->width / (double)image->pixels.width,
        (double)_out->height / (double)image->pixels.height);
    struct dj_paint2d        paint = d_paint2d_surface(&image->pixels,
                                                       place);

    paint.smooth = image->smooth;
    d_path2d_init(&box);
    d_path2d_add_rect(&box,
                      d_rect2d_make(0.0,
                                    0.0,
                                    (double)_out->width,
                                    (double)_out->height));
    d_raster2d_init(&raster,
                    _out);
    d_raster2d_fill(&raster,
                    &box,
                    NULL,
                    D_PATH2D_NONZERO,
                    &paint,
                    1.0);

    const bool whole = ( (d_raster2d_is_whole(&raster)) &&
                         (d_path2d_is_whole(&box)) );

    d_raster2d_release(&raster);
    d_path2d_release(&box);

    return whole;
}

/*
d_picture2d_of_surface
  A copy of them, under the ops of an image.
*/
bool
d_picture2d_of_surface(
    const struct dj_surface2d* _pixels,
    bool                       _smooth,
    struct dj_picture2d*       _out
)
{
    static const struct dj_picture2d_ops IMAGE =
        { &d_internal_picture2d_draw, &d_internal_picture2d_copy,
          &d_internal_picture2d_release };
    struct dj_internal_picture2d_image   borrowed;  // filled before it is read

    borrowed.pixels = *_pixels;
    borrowed.smooth = _smooth;
    _out->ops       = &IMAGE;
    _out->state     = d_internal_picture2d_copy(&borrowed);
    _out->width     = (uint32_t)_pixels->width;
    _out->height    = (uint32_t)_pixels->height;
    _out->serial    = 0u;

    return (_out->state != NULL);
}
