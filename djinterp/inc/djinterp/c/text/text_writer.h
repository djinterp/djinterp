/*******************************************************************************
* djinterp [text]                                                  text_writer.h
*
* Text written to a sink a little at a time: a few bytes, a number, words made
* safe for where they stand. What is written waits in a little room and goes on
* when that is full, so that a page of small pieces is not a call for each.
*   It is what a writer of a format writes through: it holds the spellings
* formats share, numbers in C's own spelling whatever the locale (float_text.h),
* and text that is safe in XML and in JSON. Any other is a function
* (dj_text_writer_spelling_fn).
*   Nothing here fails by itself. A sink that takes less than it is given ends
* the writing, what comes after is dropped, and d_text_writer_end says so once
* for all of it.
*
* HOW TO USE
* ----------
*     struct dj_text_writer out;
*
*     d_text_writer_begin(&out, sink);
*     d_text_writer_put(&out, "<text x=\"");
*     d_text_writer_put_fixed(&out, 12.25, 2);
*     d_text_writer_put(&out, "\">");
*     d_text_writer_put_xml(&out, words, size);
*     d_text_writer_put(&out, "</text>");
*
*     return d_text_writer_end(&out);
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
* path:      /inc/djinterp/c/text/text_writer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WRITERS
    -------
    1.  The types
         1.  dj_text_writer
         2.  dj_text_writer_spelling_fn
    2.  Its life
         1.  d_text_writer_begin
         2.  d_text_writer_flush
         3.  d_text_writer_end
    3.  Bytes and numbers
         1.  d_text_writer_put_bytes
         2.  d_text_writer_put
         3.  d_text_writer_put_integer
         4.  d_text_writer_put_real
         5.  d_text_writer_put_fixed
    4.  Words
         1.  d_text_writer_put_spelled
         2.  d_text_writer_put_xml
         3.  d_text_writer_put_json
         4.  d_text_writer_put_json_part
*/

#ifndef DJINTERP_C_TEXT_WRITER_H
#define DJINTERP_C_TEXT_WRITER_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../djinterp.h"          // framework root
#include "../util/sink_common.h"  // dj_pack_sink
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WRITERS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_text_writer
//   struct: a sink, what waits to go to it, and whether it has taken all.
struct dj_text_writer
{
    struct dj_pack_sink sink;
    size_t              used;
    bool                lost;
    char                room[2048];
};

// 1.1.2
// dj_text_writer_spelling_fn
//   type: how what is left of a text begins to be spelled, or NULL where its
// first byte is its own spelling; and how many bytes that spells, where it is
// more than one.
typedef const char* (*dj_text_writer_spelling_fn)(const char* _at,
                                                  size_t      _left,
                                                  size_t*     _taken);

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins writing to a sink.
 *
 * @param[out] _out   the writer.
 * @param[in]  _sink  where the bytes go.
 */
void
d_text_writer_begin(
    struct dj_text_writer* _out,
    struct dj_pack_sink    _sink
);

// 1.2.2
/**
 * @brief Gives the sink what waits, so that the room is empty.
 *
 * @param[in,out] _out  the writer.
 */
void
d_text_writer_flush(
    struct dj_text_writer* _out
);

// 1.2.3
/**
 * @brief Ends writing: the last of it goes to the sink.
 *
 * @param[in,out] _out  the writer.
 * @return true if the sink took everything.
 */
bool
d_text_writer_end(
    struct dj_text_writer* _out
);

// 1.3    Bytes and numbers
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Writes some bytes.
 *
 * @param[in,out] _out    the writer.
 * @param[in]     _bytes  the bytes; may be NULL only where _size is 0.
 * @param[in]     _size   how many.
 */
void
d_text_writer_put_bytes(
    struct dj_text_writer* _out,
    const char*            _bytes,
    size_t                 _size
);

// 1.3.2
/**
 * @brief Writes a terminated text.
 *
 * @param[in,out] _out   the writer.
 * @param[in]     _text  the text.
 */
void
d_text_writer_put(
    struct dj_text_writer* _out,
    const char*            _text
);

// 1.3.3
/**
 * @brief Writes a whole number.
 *
 * @param[in,out] _out    the writer.
 * @param[in]     _value  the number.
 */
void
d_text_writer_put_integer(
    struct dj_text_writer* _out,
    int64_t                _value
);

// 1.3.4
/**
 * @brief Writes a real as short as reads back exactly, as
 *        d_float_text_write_double has it.
 *
 * @param[in,out] _out    the writer.
 * @param[in]     _value  the number.
 */
void
d_text_writer_put_real(
    struct dj_text_writer* _out,
    double                 _value
);

// 1.3.5
/**
 * @brief Writes a real to a count of decimals at most, the zeros that say
 *        nothing left out: for places in a drawing, where what is past a
 *        hundredth is noise.
 *
 * @param[in,out] _out     the writer.
 * @param[in]     _value   the number.
 * @param[in]     _places  the most decimals, 0 to D_FLOAT_TEXT_PLACES_MAX.
 */
void
d_text_writer_put_fixed(
    struct dj_text_writer* _out,
    double                 _value,
    int                    _places
);

// 1.4    Words
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Writes a text with some of its bytes spelled otherwise.
 *
 * @param[in,out] _out       the writer.
 * @param[in]     _text      the text.
 * @param[in]     _size      its length.
 * @param[in]     _spelling  what spells a byte.
 */
void
d_text_writer_put_spelled(
    struct dj_text_writer*     _out,
    const char*                _text,
    size_t                     _size,
    dj_text_writer_spelling_fn _spelling
);

// 1.4.2
/**
 * @brief Writes a text made safe inside an XML element, or an attribute between
 *        double quotes. U+FFFD stands for what is not UTF-8, and for the
 *        control characters, which XML cannot hold: one of them would end the
 *        reading of all of it. The tab, the newline and the carriage return,
 *        which it can, are written by their numbers, so that what reads it
 *        back has the text as it was.
 *
 * @param[in,out] _out   the writer.
 * @param[in]     _text  the text.
 * @param[in]     _size  its length.
 */
void
d_text_writer_put_xml(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
);

// 1.4.3
/**
 * @brief Writes a text as a JSON string, quotes and all, safe inside a script
 *        element of a page as well.
 *
 * @param[in,out] _out   the writer.
 * @param[in]     _text  the text.
 * @param[in]     _size  its length.
 */
void
d_text_writer_put_json(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
);

// 1.4.4
/**
 * @brief Writes a part of a JSON string, whose quotes the caller writes.
 *
 * @param[in,out] _out   the writer.
 * @param[in]     _text  the text.
 * @param[in]     _size  its length.
 */
void
d_text_writer_put_json_part(
    struct dj_text_writer* _out,
    const char*            _text,
    size_t                 _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_WRITER_H
