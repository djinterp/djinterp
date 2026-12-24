/*******************************************************************************
* djinterp [utility]                                table_model_render_options.c
*
* The table model's rendering options: DTableRenderOptions' defaults,
* for every dialect and for one format, in C.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/table_model_render_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/table_model_render_options.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // d_doc_format_is_markup
#include "../../../../../inc/djinterp/c/util/document/table_model_render.h"  // D_DOC_SPAN_*, D_DOC_HEADER_LEVELS_*
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_doc_table_render_options_init
  DTableRenderOptions' defaults.
*/
struct dj_doc_table_render_options
d_doc_table_render_options_init(void)
{
    struct dj_doc_table_render_options options;  // filled below

    options.spans              = (int32_t)D_DOC_SPAN_FILL;
    options.header_levels      = (int32_t)D_DOC_HEADER_LEVELS_JOIN;
    options.level_separator    = " / ";
    options.emit_row_headers   = 1;
    options.column_aligns      = NULL;
    options.column_align_count = 0u;

    return options;
}

/*
d_doc_table_render_defaults
  table_render_defaults: hinted spans for markup.
*/
struct dj_doc_table_render_options
d_doc_table_render_defaults(
    int32_t _format
)
{
    struct dj_doc_table_render_options options =
        d_doc_table_render_options_init();

    options.spans = d_doc_format_is_markup(_format)
                        ? (int32_t)D_DOC_SPAN_HINT
                        : (int32_t)D_DOC_SPAN_FILL;

    return options;
}
