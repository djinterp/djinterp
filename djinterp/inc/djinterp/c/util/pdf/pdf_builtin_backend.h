/*******************************************************************************
* djinterp [utility]                                       pdf_builtin_backend.h
*
* Serialization primitives for the built-in PDF writer.
*   Escaping, number formatting, colour operators, date stamps and object
* markers - the byte-level vocabulary a PDF content stream is written in.
*
*   Every emitter takes a caller buffer and returns the length it needed, in
* snprintf's sense: the return is what would have been written, so a caller
* sizes by calling with a null buffer and retries. The C++ originals return
* std::string, which this tier has no allocator for. A caller wanting one call
* rather than two can use the D_PDF_*_MAX bounds below, all of which are exact
* rather than generous.
*
*   The decimal point is always '.', in both tiers. "%g" takes its decimal
* separator from LC_NUMERIC, so under a German or French locale a coordinate
* emitted as "1,5" - which is not a number in a PDF content stream, and makes a
* file every reader rejects. Both tiers now write numbers through
* d_ostream_write_double (c/text/ostream_format.h), which gives "%g"'s bytes in
* the C locale whatever the program's locale: the decimal-point ruling (stream
* 1, 2026.11.03), made in one change to both, so they still write the same
* bytes, and under the C locale the same bytes as before.
*
*   The date is local time, and therefore not reproducible. `pdf_creation_date`
* stamps a document with the machine's wall clock in its own timezone, so two
* builds of one document differ - which defeats byte-comparison of output and is
* worth knowing before anyone tries it. The C++ side does the same; a
* reproducible build wants the caller to supply the timestamp instead, which is
* why `d_pdf_format_date` is exposed separately from `d_pdf_creation_date`.
*
*   The backend is not here. `DBuiltinPdfBackend` implements nine pure virtuals,
* and its C form is a struct of function pointers plus a context - who owns the
* context, what a null slot means, whether the table is versioned. Those were
* decisions, not translations, and pdf_document.h, which dispatches through the
* table, took them. The backend that fills the table is pdf_builtin_writer.h,
* which writes what DBuiltinPdfBackend writes, byte for byte. This header
* carries the primitives both are built out of, which need no dispatch at all.
*
* HOW TO USE
* ----------
*   Call an emitter with a NULL buffer and a capacity of 0 to learn the length,
* then again with a buffer at least one byte longer; or size the buffer once by
* its D_PDF_*_MAX bound. d_pdf_escape_text, d_pdf_num, d_pdf_set_color and
* d_pdf_begin_object write a content stream's pieces; d_pdf_format_date writes a
* given instant, and d_pdf_creation_date the current one.
*
* OPTIONS
* -------
*   d_pdf_format_date's choice of local time or UTC, and d_pdf_set_color's of
* the fill colour or the stroke.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_builtin_backend.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ESCAPING
    --------
2.  SCALARS
    -------
3.  COLOUR OPERATORS
    ----------------
4.  DATES
    -----
5.  OBJECT MARKERS
    --------------
6.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_PDF_BUILTIN_BACKEND_H
#define DJINTERP_C_UTIL_PDF_BUILTIN_BACKEND_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"    // framework root
#include "./pdf_primitives.h"  // dj_pdf_color
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, int64_t


D_EXTERN_C_BEGIN

// D_PDF_NUM_MAX
//   constant: bytes a formatted scalar can occupy, excluding the terminator.
// "%g" emits at most sign, 17 significant digits, a point and a five-character
// exponent; 31 covers that with room and is a round number a caller can put on
// the stack without thinking about it.
#define D_PDF_NUM_MAX  31

// D_PDF_DATE_MAX
//   constant: bytes in a PDF date string, excluding the terminator. The form
// is "D:YYYYMMDDHHmmSS" - exactly 16, and fixed, so a caller may size to it
// rather than query.
#define D_PDF_DATE_MAX  16

// D_PDF_ESCAPE_WORST_CASE
//   constant: the factor by which escaping can expand a run. A byte outside
// printable ASCII becomes a four-character octal escape ("\\303"), so the
// bound is four bytes out per byte in - not three, which is the count of
// octal digits and the number a reader is likely to guess.
#define D_PDF_ESCAPE_WORST_CASE  4


//==============================================================================
// 1.  ESCAPING
//==============================================================================

/**
 * @brief Escapes text for a PDF string literal, as the C++ writer does.
 *
 * @param[in]  _text          the text; NULL is no text.
 * @param[in]  _length        its length in bytes.
 * @param[out] _out           the buffer; NULL with _out_capacity 0 only
 *                            measures.
 * @param[in]  _out_capacity  its size in bytes.
 * @return the length the text needs, without its NUL, as snprintf counts it:
 *         written, NUL-terminated, only as far as _out_capacity allows.
 */
size_t
d_pdf_escape_text(
    const char* _text,
    size_t      _length,
    char*       _out,
    size_t      _out_capacity
);


//==============================================================================
// 2.  SCALARS
//==============================================================================

/**
 * @brief Writes a number as a PDF operand: "%g"'s bytes in the C locale.
 *
 * @note The decimal point is '.' whatever the program's locale.
 *
 * @param[in]  _value         the number.
 * @param[out] _out           the buffer; NULL with _out_capacity 0 only
 *                            measures.
 * @param[in]  _out_capacity  its size in bytes.
 * @return the length the text needs, without its NUL, as snprintf counts it:
 *         written, NUL-terminated, only as far as _out_capacity allows.
 */
size_t
d_pdf_num(
    double _value,
    char*  _out,
    size_t _out_capacity
);


//==============================================================================
// 3.  COLOUR OPERATORS
//==============================================================================

/**
 * @brief Writes the operator that sets a colour, for filling or for stroking.
 *
 * @param[in]  _color         the colour; NULL writes nothing.
 * @param[in]  _fill          non-zero for the fill colour, 0 for the stroke.
 * @param[out] _out           the buffer; NULL with _out_capacity 0 only
 *                            measures.
 * @param[in]  _out_capacity  its size in bytes.
 * @return the length the text needs, without its NUL, as snprintf counts it:
 *         written, NUL-terminated, only as far as _out_capacity allows.
 */
size_t
d_pdf_set_color(
    const struct dj_pdf_color* _color,
    int32_t                    _fill,
    char*                      _out,
    size_t                     _out_capacity
);


//==============================================================================
// 4.  DATES
//==============================================================================

/**
 * @brief Writes an instant as a PDF date, "D:YYYYMMDDHHmmSS".
 *
 * @note Safe to call from two threads at once where dtime breaks a time down
 *       thread-safely: d_localtime and d_gmtime fill storage of the call's
 *       own, by localtime_r and gmtime_r or localtime_s and gmtime_s.
 *
 * @param[in]  _unix_seconds    the instant, in seconds since 1970.
 * @param[in]  _use_local_time  non-zero for local time, 0 for UTC.
 * @param[out] _out             the buffer; NULL with _out_capacity 0 only
 *                              measures.
 * @param[in]  _out_capacity    its size in bytes.
 * @return the length the text needs, without its NUL, as snprintf counts it:
 *         written, NUL-terminated, only as far as _out_capacity allows. 0 for a
 *         time the platform cannot break down.
 */
size_t
d_pdf_format_date(
    int64_t _unix_seconds,
    int32_t _use_local_time,
    char*   _out,
    size_t  _out_capacity
);

/**
 * @brief Writes the current time, local, as a PDF date.
 *
 * @note Not reproducible: two runs stamp two times. A reproducible build passes
 *       its own instant to d_pdf_format_date.
 *
 * @param[out] _out           the buffer; NULL with _out_capacity 0 only
 *                            measures.
 * @param[in]  _out_capacity  its size in bytes.
 * @return as d_pdf_format_date.
 */
size_t
d_pdf_creation_date(
    char*  _out,
    size_t _out_capacity
);


//==============================================================================
// 5.  OBJECT MARKERS
//==============================================================================

/**
 * @brief Records an object's byte offset and writes its marker, "N 0 obj\n".
 *
 * @param[out] _out            the output; NULL with _out_capacity 0 only
 *                             measures.
 * @param[in]  _out_capacity   its size in bytes.
 * @param[in]  _out_length     the bytes already in _out: where the marker
 *                             starts.
 * @param[out] _offsets        the offset table; may be NULL.
 * @param[in]  _offset_count   its length.
 * @param[in]  _object_number  the object's number; negative is no object.
 * @return the marker's length, written at _out + _out_length under the snprintf
 *         rule for the room left; 0 for a negative number.
 */
size_t
d_pdf_begin_object(
    char*   _out,
    size_t  _out_capacity,
    size_t  _out_length,
    size_t* _offsets,
    size_t  _offset_count,
    int32_t _object_number
);


//==============================================================================
// 6.  LAYOUT ASSERTIONS
//==============================================================================

D_STATIC_ASSERT(D_PDF_DATE_MAX == 16,
                "a PDF date is D:YYYYMMDDHHmmSS - exactly sixteen bytes");

D_STATIC_ASSERT(D_PDF_ESCAPE_WORST_CASE == 4,
                "an octal escape is a backslash and three digits");

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_BUILTIN_BACKEND_H
