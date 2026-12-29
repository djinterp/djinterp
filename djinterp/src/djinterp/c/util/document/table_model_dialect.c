/*******************************************************************************
* djinterp [utility]                                       table_model_dialect.c
*
* A table model as a whole document: the model and its format's options
* handed to d_doc_render_to_string as one template.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/table_model_dialect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/table_model_dialect.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_dialect.h"  // d_doc_render_to_string
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


// dj_internal_doc_tm_template
//   struct: a model and the options it renders with, as one template.
struct dj_internal_doc_tm_template
{
    const struct dj_doc_table_model*          model;
    const struct dj_doc_table_render_options* options;
};

/**
 * @brief Renders the template's model with its options; a dj_doc_render_fn.
 *
 * @param[in] _template  the template, a struct dj_internal_doc_tm_template.
 * @param[in] _renderer  the renderer.
 *
 * @return as d_doc_render_table_model.
 */
static int32_t
d_internal_doc_tm_render(
    const void*                   _template,
    const struct dj_doc_renderer* _renderer
)
{
    const struct dj_internal_doc_tm_template* t =
        (const struct dj_internal_doc_tm_template*)_template;

    return d_doc_render_table_model(t->model,
                                    _renderer,
                                    t->options);
}

/*
d_doc_table_model_to_string
  render_table_model_to_string.
*/
int32_t
d_doc_table_model_to_string(
    const struct dj_doc_table_model* _model,
    int32_t                          _format,
    const struct dj_doc_attributes*  _frame,
    struct dj_string*                _out
)
{
    const struct dj_doc_table_render_options options =
        d_doc_table_render_defaults(_format);
    struct dj_internal_doc_tm_template       t;  // filled before it is read

    if (_model == NULL)
    {
        return 0;
    }

    t.model   = _model;
    t.options = &options;

    return d_doc_render_to_string(_format,
                                  d_internal_doc_tm_render,
                                  &t,
                                  _frame,
                                  _out);
}
