/*******************************************************************************
* djinterp [utility]                                                     pdf.hpp
*
* The PDF subsystem's foundation: its value types, its backend protocol, and a
* built-in backend with no dependency.
*   It is the PDF analogue of print.hpp - a portable foundation that higher
* layers (pdf_template.hpp) build on without ever naming a concrete PDF library.
*
*   Greatest common subset. Every mainstream PDF engine (libHaru, PDFHummus,
* PoDoFo, cairo, ...) agrees on a small core of operations: open a document,
* start a page of a given size, place text at a point in a standard font and
* color, stroke lines, stroke/fill rectangles, attach document metadata, and
* serialize. That core - and only that core - is the abstract DPdfBackend
* interface. Anything richer (image XObjects, TrueType embedding, annotations,
* outlines, encryption) is reported through DPdfCapabilities and exposed, if at
* all, by backend-specific extension interfaces - never by this base.
*
*   Backend protocol. DPdfBackend is an abstract base class. Unlike print.hpp,
* which dispatches on a hot per-character path and therefore uses compile-time
* SFINAE, a PDF backend sits on a cold document-assembly path and is genuinely a
* runtime plug-in (chosen by configuration, swapped without recompiling
* callers), so a virtual interface is the right tool. The protocol is also
* described structurally in pdf_template_traits.hpp, so a duck-typed backend
* that does not derive from DPdfBackend is still recognized by is_pdf_backend<>
* and the C++20 concepts; inheritance is the recommended, not the required,
* route.
*
*   Built-in backend. DBuiltinPdfBackend implements the common subset with no
* third-party dependency, emitting an uncompressed PDF 1.4 document that uses
* the standard-14 fonts (no font embedding). It exists so the framework works
* out of the box; a production deployment can supply a libHaru / PDFHummus
* adapter deriving from DPdfBackend and pass it to DPdfDocument.
*
*   Coordinates. DPdfDocument and DPdfBackend operate in PDF user space: the
* origin is the bottom-left of the page and y increases upward, with all
* measures in points (1/72 inch). Top-down flow layout is the concern of
* pdf_template.hpp, not of this foundation.
*
*   Portability. C++11 minimum. Uses env.h / env_*.h for version detection
* (D_NOEXCEPT, D_CONSTEXPR) and operating-system detection (creation-date
* timestamp).
*
* HOW TO USE
* ----------
*   Include it for the whole foundation, then draw through DPdfDocument:
*
*     DPdfDocument doc;
*
*     doc.open();
*     doc.add_page(DPdfPageSize::letter());
*     doc.text(DPdfPoint(72, 720), "Hello", DPdfTextOptions());
*     doc.close();
*     doc.save("out.pdf");
*
* OPTIONS
* -------
*   The backend, given to DPdfDocument at construction; the compression and its
* level, set on a document.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.06
*******************************************************************************/

#ifndef DJINTERP_UTIL_PDF_HPP
#define DJINTERP_UTIL_PDF_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


// djinterp
// The PDF module is split into four layered submodules:
//   pdf_primitives.hpp       - geometry, page sizes, color, fonts, options,
//                              raster
//   pdf_backend.hpp          - capabilities + the abstract backend protocol
//   pdf_builtin_backend.hpp  - serialization primitives + the built-in backend
//   pdf_document.hpp         - the high-level document facade
// Include this umbrella for the whole module (the include surface is
// unchanged); include a submodule directly to pull in only what you need.
#include "./pdf_document.hpp"  // transitively includes the entire chain

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_HPP
