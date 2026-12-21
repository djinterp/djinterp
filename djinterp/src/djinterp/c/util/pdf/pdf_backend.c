/*******************************************************************************
* djinterp [utility]                                               pdf_backend.c
*
* Backend capabilities and the backend taxonomy.
*   Defines what pdf_backend.h declares. Availability and the preferred backend
* are read from env_pdf.h's D_ENV_PDF_* detection; the builtin serializer is
* always available.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_backend.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/pdf/pdf_backend.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/env/env_pdf.h"  // D_ENV_PDF_LIBHARU_NAME
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


/*
d_pdf_capabilities_init
  Text only, the C++ constructor's defaults.
*/
struct dj_pdf_capabilities
d_pdf_capabilities_init(void)
{
    struct dj_pdf_capabilities caps = { .text            = 1,
                                        .vector_graphics = 0,
                                        .metadata        = 0,
                                        .images          = 0,
                                        .custom_fonts    = 0,
                                        .outlines        = 0,
                                        .annotations     = 0,
                                        .encryption      = 0,
                                        .compression     = 0 };

    return caps;
}

/*
d_pdf_capabilities_builtin
  What the built-in backend reports, in both tiers (pdf_builtin_writer.h and
DBuiltinPdfBackend): text, vector graphics, metadata and images. Compression
is left out: it depends on the build's zlib and the document's setting, and a
backend's own capabilities report it.
*/
struct dj_pdf_capabilities
d_pdf_capabilities_builtin(void)
{
    struct dj_pdf_capabilities caps = d_pdf_capabilities_init();

    caps.vector_graphics = 1;
    caps.metadata        = 1;
    caps.images          = 1;

    return caps;
}

/*
d_pdf_capabilities_supports_all
  1 when every capability `_need` asks for is one `_have` offers. Nothing
needed is always supported; a missing `_have` supports nothing.
*/
int32_t
d_pdf_capabilities_supports_all(
    const struct dj_pdf_capabilities* _have,
    const struct dj_pdf_capabilities* _need
)
{
    // no requirement: trivially met
    if (!_need)
    {
        return 1;
    }

    const int32_t need[D_PDF_CAPABILITY_COUNT] =
    {
        _need->text,        _need->vector_graphics, _need->metadata,
        _need->images,      _need->custom_fonts,    _need->outlines,
        _need->annotations, _need->encryption,      _need->compression
    };
    int32_t       have[D_PDF_CAPABILITY_COUNT] = { 0 };

    if (_have)
    {
        have[0] = _have->text;
        have[1] = _have->vector_graphics;
        have[2] = _have->metadata;
        have[3] = _have->images;
        have[4] = _have->custom_fonts;
        have[5] = _have->outlines;
        have[6] = _have->annotations;
        have[7] = _have->encryption;
        have[8] = _have->compression;
    }

    // every capability needed must be had
    for (int i = 0; i < D_PDF_CAPABILITY_COUNT; ++i)
    {
        if ( (need[i] != 0) &&
             (have[i] == 0) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_pdf_backend_name
  The display names env_pdf.h defines, and the builtin's own. An unknown kind
has no name and gets "unknown" rather than NULL.
*/
const char*
d_pdf_backend_name(
    int32_t _kind
)
{
    switch (_kind)
    {
        case D_PDF_BACKEND_BUILTIN:   return D_PDF_BACKEND_BUILTIN_NAME;
        case D_PDF_BACKEND_LIBHARU:   return D_ENV_PDF_LIBHARU_NAME;
        case D_PDF_BACKEND_PDFHUMMUS: return D_ENV_PDF_PDFHUMMUS_NAME;
        case D_PDF_BACKEND_PODOFO:    return D_ENV_PDF_PODOFO_NAME;
        case D_PDF_BACKEND_CAIRO:     return D_ENV_PDF_CAIRO_PDF_NAME;
        default:                      return "unknown";
    }
}

/*
d_pdf_backend_is_available
  A switch from each kind to env_pdf.h's detection of its library; the built-in
backend needs none.
*/
int32_t
d_pdf_backend_is_available(
    int32_t _kind
)
{
    switch (_kind)
    {
        case D_PDF_BACKEND_BUILTIN:   return 1;
        case D_PDF_BACKEND_LIBHARU:   return D_ENV_PDF_HAS_LIBHARU ? 1 : 0;
        case D_PDF_BACKEND_PDFHUMMUS: return D_ENV_PDF_HAS_PDFHUMMUS ? 1 : 0;
        case D_PDF_BACKEND_PODOFO:    return D_ENV_PDF_HAS_PODOFO ? 1 : 0;
        case D_PDF_BACKEND_CAIRO:     return D_ENV_PDF_HAS_CAIRO_PDF ? 1 : 0;
        default:                      return 0;
    }
}

/*
d_pdf_backend_preferred
  env_pdf.h's D_ENV_PDF_PREFERRED_BACKEND, as a kind.
*/
int32_t
d_pdf_backend_preferred(void)
{
    return (int32_t)D_ENV_PDF_PREFERRED_BACKEND;
}
