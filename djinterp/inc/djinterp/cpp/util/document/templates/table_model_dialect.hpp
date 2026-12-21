/*******************************************************************************
* djinterp [utility]                                     table_model_dialect.hpp
*
* The one-shot convenience over table_model_render.hpp: render a table model in
* a named format and hand back the bytes.
*   It is separate because it needs document_dialect.hpp, which pulls in every
* renderer - and the bridge itself needs none of them. A caller that already
* holds a renderer includes only table_model_render.hpp and pays for nothing
* more; a caller that just wants "this table, as HTML" includes this and gets
* the whole dialect set. The same split as document_format.hpp /
* document_format_policy.hpp.
*
*   Portability. C++11 baseline (matches the bridge and the renderers it selects
* between).
*
* HOW TO USE
* ----------
*   Render a table model in a named format:
*
*     std::string html = render_table_model_to_string(
*                            model, DDocumentFormat::html);
*
* OPTIONS
* -------
*   The format, a value at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/table_model_dialect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_DIALECT_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_DIALECT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../djinterp.hpp"     // framework root
#include "../document_format.hpp"    // DDocumentFormat
#include "./document_dialect.hpp"    // DDocumentDialect, make_document_dialect
#include "./table_model_render.hpp"  // render_table_model, table_render_*


NS_DJINTERP

/**
 * @brief Renders a table model as a whole document in a format, with the
 *        dialect's span and header defaults applied.
 *
 * @note A format the dialect factory does not serve, pdf, tex or wiki, gives an
 *       empty string: a PDF caller builds pdf_document_renderer itself and
 *       calls render_table_model, the opt-in split the rest of the document
 *       layer keeps.
 *
 * @tparam    Model    the table model's type.
 * @param[in] _model   the model.
 * @param[in] _format  the format.
 * @param[in] _frame   the document's hints.
 * @return the document.
 */
template<typename Model>
D_NODISCARD inline
std::string
render_table_model_to_string(
    const Model&          _model,
    DDocumentFormat       _format,
    const DDocAttributes& _frame = DDocAttributes()
)
{
    DDocumentDialect _dialect = make_document_dialect(_format);

    // an unserved format renders to nothing, not to a wrong dialect
    if (!_dialect.valid())
    {
        return std::string();
    }

    _dialect.renderer().begin_document(_frame);

    render_table_model(_model,
                       _dialect.renderer(),
                       table_render_defaults(_format));

    _dialect.renderer().end_document();

    return _dialect.str();
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_DIALECT_HPP
