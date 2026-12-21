/*******************************************************************************
* djinterp [utility]                                               sink_common.h
*
* A context-carrying byte consumer, and the two spans that go with it.
*   Compiled by both C and C++.
*
*   Why this is its own header. These types were born inside compress_common.h,
* because compression is where the need first appeared. They are not compression
* concepts. A sink is "somewhere bytes go"; a span is "borrowed bytes"; both are
* wanted by anything that produces output without owning a buffer - the archive
* writers, the test framework's parity emitter, and eventually the document
* renderers.
*
*   Leaving them in compress_common.h would have forced the test framework to
* include the compression facade to emit a line of text, which is the kind of
* dependency that reads as an accident and then calcifies. So they moved here,
* and compress_common.h includes this.
*
*   What a sink is for. Tier 0 has no growable byte buffer - dj_string lives
* above it - and putting an allocator in tier 0 would make every module inherit
* one. A sink inverts the problem: the producer streams, and the consumer
* decides where the bytes live. A counting sink measures, a bounded sink fills a
* caller array, and a C++ adapter appends to a std::string. Nothing in a
* producer changes when a new destination appears.
*   ostream.h builds on it: every sink is a stream's transport, and every stream
* lowers back to a sink, so a producer that takes a sink reaches the console, a
* file or a dj_string - the last written in place, through the string's own
* capacity.
*
*   Why not a bare write function. One shaped `size_t (*)(char* const,
* size_t)` has no context pointer, so it cannot drive a growable buffer or a
* file handle without global mutable state. struct dj_pack_sink carries a
* context and is otherwise the same idea.
*
* HOW TO USE
* ----------
*   A producer that writes output it does not own takes a struct dj_pack_sink
* and writes through d_sink_emit. A caller measures with a counter
* (d_pack_counting_sink_init, then d_pack_sink_from_counter), fills its own
* array (d_pack_buffer_sink_init, then d_pack_sink_from_buffer), or passes a
* stream lowered to a sink (d_ostream_as_sink). Borrowed bytes travel as a
* dj_pack_text or dj_pack_bytes span, made with d_pack_text_from_cstr,
* d_pack_text_from_span and d_pack_bytes_from_span.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What a sink does is its
* write function and its context.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/sink_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BORROWED SPANS
    --------------
    1.  The spans
         1.  dj_pack_text
         2.  dj_pack_bytes
         3.  D_PACK_TEXT_NONE
             D_PACK_BYTES_NONE
    2.  Making and comparing spans
    3.  Searching and trimming spans
         1.  D_PACK_TEXT_NPOS
         2.  Searching
         3.  Taking part of a span
2.  THE SINK
    --------
    1.  The sink
         1.  dj_pack_sink_write_fn
         2.  dj_pack_sink
    2.  Measuring and filling
         1.  dj_pack_counting_sink
         2.  dj_pack_buffer_sink
         3.  dj_pack_comparing_sink
    3.  Making sinks, and writing to one
*/

#ifndef DJINTERP_C_UTIL_SINK_COMMON_H
#define DJINTERP_C_UTIL_SINK_COMMON_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"  // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // fixed-width types, for users

#if !defined(D_EXTERN_C_BEGIN)
    #error "sink_common.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  BORROWED SPANS
//==============================================================================
//   Neither owns anything, both carry a length, and both are trivially
// copyable and identical under C and C++ - which is what lets a C++
// std::string reach a shared core without that core knowing std::string exists.
//
//   The length is authoritative, not the NUL.  A dj_pack_text may point at a
// buffer that is not NUL-terminated, and may contain an interior NUL.

// 1.1    The spans
//------------------------------------------------------------------------------
// 1.1.1
// dj_pack_text
//   struct: a borrowed character span - pointer plus length in bytes.
// Encoding is not implied; a consumer that cares records the intent separately.
struct dj_pack_text
{
    const char* data;
    size_t      length;
};

// 1.1.2
// dj_pack_bytes
//   struct: a borrowed byte span - pointer plus size.
struct dj_pack_bytes
{
    const void* data;
    size_t      size;
};

// 1.1.3
// D_PACK_TEXT_NONE, D_PACK_BYTES_NONE
//   macro: the empty spans, as brace initialisers.

// D_PACK_TEXT_NONE
//   macro: the empty text span, as a brace initialiser.
#define D_PACK_TEXT_NONE    { (const char*)0, (size_t)0 }

// D_PACK_BYTES_NONE
//   macro: the empty byte span, as a brace initialiser.
#define D_PACK_BYTES_NONE   { (const void*)0, (size_t)0 }

D_STATIC_ASSERT(sizeof(struct dj_pack_text) == sizeof(struct dj_pack_bytes),
                "dj_pack_text / dj_pack_bytes: spans must share a shape");

D_STATIC_ASSERT(offsetof(struct dj_pack_text,
                         data) == 0,
                "dj_pack_text: field drift at data");

D_STATIC_ASSERT(offsetof(struct dj_pack_bytes,
                         data) == 0,
                "dj_pack_bytes: field drift at data");

// 1.2    Making and comparing spans
//------------------------------------------------------------------------------
// none allocates or fails: a null pointer is the empty span, and two empty
// spans are equal whatever their pointers
/**
 * @brief A text span over a NUL-terminated string.
 *
 * @param[in] _cstr  the string; NULL gives the empty span.
 * @return the span, its length strlen(_cstr).
 */
struct dj_pack_text
d_pack_text_from_cstr(
    const char* _cstr
);

/**
 * @brief A text span over counted bytes.
 *
 * @param[in] _data    the bytes; NULL gives the empty span.
 * @param[in] _length  how many.
 * @return the span.
 */
struct dj_pack_text
d_pack_text_from_span(
    const char* _data,
    size_t      _length
);

/**
 * @brief A byte span over counted bytes.
 *
 * @param[in] _data  the bytes; NULL gives the empty span.
 * @param[in] _size  how many.
 * @return the span.
 */
struct dj_pack_bytes
d_pack_bytes_from_span(
    const void* _data,
    size_t      _size
);

/**
 * @brief Whether two text spans hold the same bytes.
 *
 * @param[in] _a  one span.
 * @param[in] _b  the other.
 * @return 1 if they do, else 0; two empty spans are equal whatever their
 *         pointers.
 */
int
d_pack_text_equal(
    struct dj_pack_text _a,
    struct dj_pack_text _b
);

/**
 * @brief Whether a text span holds no bytes.
 *
 * @param[in] _text  the span.
 * @return 1 if it is empty, else 0.
 */
int
d_pack_text_is_empty(
    struct dj_pack_text _text
);

// 1.3    Searching and trimming spans
//------------------------------------------------------------------------------
//   std::string's searches and its substr, over a span: none allocates or
// fails, none reads past the length, and a span may hold a NUL like any
// other byte. A search from a place past the end finds nothing.

// 1.3.1
// D_PACK_TEXT_NPOS
//   constant: the position a search gives when it finds nothing, as
// std::string::npos is.
#define D_PACK_TEXT_NPOS    ((size_t)-1)

// 1.3.2  Searching
/**
 * @brief Finds the first of a byte at or after a place, as
 *        std::string::find(_c, _from).
 *
 * @param[in] _text  the span searched.
 * @param[in] _c     the byte sought.
 * @param[in] _from  where the search begins.
 * @return its position; D_PACK_TEXT_NPOS when there is none, or when `_from`
 *         is at or past the end.
 */
size_t
d_pack_text_find(
    struct dj_pack_text _text,
    char                _c,
    size_t              _from
);

/**
 * @brief Finds the first of a run of bytes at or after a place, as
 *        std::string::find(_needle, _from).
 *
 * @param[in] _text    the span searched.
 * @param[in] _needle  the bytes sought.
 * @param[in] _from    where the search begins.
 * @return where they begin; D_PACK_TEXT_NPOS when they do not occur there.
 *         An empty `_needle` is found at `_from` when `_from` is at most the
 *         length, as std::string's is.
 */
size_t
d_pack_text_find_text(
    struct dj_pack_text _text,
    struct dj_pack_text _needle,
    size_t              _from
);

/**
 * @brief Finds the first byte at or after a place that is one of a set, as
 *        std::string::find_first_of(_set, _from).
 *
 * @param[in] _text  the span searched.
 * @param[in] _set   the bytes sought, a NUL among them when it is one.
 * @param[in] _from  where the search begins.
 * @return its position; D_PACK_TEXT_NPOS when there is none.
 */
size_t
d_pack_text_find_any(
    struct dj_pack_text _text,
    struct dj_pack_text _set,
    size_t              _from
);

/**
 * @brief Finds the first byte at or after a place that is not a given byte,
 *        as std::string::find_first_not_of(_c, _from).
 *
 * @param[in] _text  the span searched.
 * @param[in] _c     the byte passed over.
 * @param[in] _from  where the search begins.
 * @return its position; D_PACK_TEXT_NPOS when there is none.
 */
size_t
d_pack_text_find_not(
    struct dj_pack_text _text,
    char                _c,
    size_t              _from
);

/**
 * @brief Finds the first byte at or after a place that is none of a set, as
 *        std::string::find_first_not_of(_set, _from).
 *
 * @param[in] _text  the span searched.
 * @param[in] _set   the bytes passed over, a NUL among them when it is one.
 * @param[in] _from  where the search begins.
 * @return its position; D_PACK_TEXT_NPOS when there is none.
 */
size_t
d_pack_text_find_not_any(
    struct dj_pack_text _text,
    struct dj_pack_text _set,
    size_t              _from
);

/**
 * @brief Counts how many of a byte stand in a row from a place.
 *
 * @param[in] _text  the span.
 * @param[in] _from  where the run begins.
 * @param[in] _c     the byte.
 * @return the run's length; 0 when `_from` is at or past the end, or the byte
 *         there is another.
 */
size_t
d_pack_text_run(
    struct dj_pack_text _text,
    size_t              _from,
    char                _c
);

// 1.3.3  Taking part of a span
//   The six spaces trimmed are the C locale's: space, tab, line feed,
// vertical tab, form feed and carriage return, which isspace() names there.
/**
 * @brief The first bytes of a span, as std::string::substr(0, _count).
 *
 * @param[in] _text   the span.
 * @param[in] _count  how many; D_PACK_TEXT_NPOS, or any count past the
 *                    length, for all of them.
 * @return the span of the first `_count` bytes, or of all of them.
 */
struct dj_pack_text
d_pack_text_head(
    struct dj_pack_text _text,
    size_t              _count
);

/**
 * @brief A span from a place to its end, as std::string::substr(_from).
 *
 * @param[in] _text  the span.
 * @param[in] _from  the place.
 * @return the bytes from `_from` on; an empty span at the end when `_from` is
 *         at or past it.
 */
struct dj_pack_text
d_pack_text_tail(
    struct dj_pack_text _text,
    size_t              _from
);

/**
 * @brief A span without its leading spaces.
 *
 * @param[in] _text  the span.
 * @return the span from its first byte that is not one of the C locale's six
 *         spaces; an empty span at its end when every byte is one.
 */
struct dj_pack_text
d_pack_text_trim_left(
    struct dj_pack_text _text
);

/**
 * @brief A span without its trailing spaces.
 *
 * @param[in] _text  the span.
 * @return the span up to and with its last byte that is not one of the C
 *         locale's six spaces; an empty span at its start when every byte is
 *         one.
 */
struct dj_pack_text
d_pack_text_trim_right(
    struct dj_pack_text _text
);

/**
 * @brief A span without its leading and trailing spaces.
 *
 * @param[in] _text  the span.
 * @return d_pack_text_trim_right of d_pack_text_trim_left of `_text`.
 */
struct dj_pack_text
d_pack_text_trim(
    struct dj_pack_text _text
);


//==============================================================================
// 2.  THE SINK
//==============================================================================
//   A context-carrying byte consumer.  It is what lets a growable consumer
// avoid the measure pass; a dj_string is reached through a stream over it
// (c/util/ostream/ostream.h), lowered to a sink with d_ostream_as_sink.
//
//   `write` returns the number of bytes accepted.  A short write is a sink
// failure and aborts the transform with D_PACK_STATUS_SINK_ERROR: partial
// acceptance has no meaning for a codec that cannot rewind.

// 2.1    The sink
//------------------------------------------------------------------------------
// 2.1.1
// dj_pack_sink_write_fn
//   function pointer: accepts _size bytes from _data on behalf of _context,
// returning the number of bytes taken.  Any value other than _size ends the
// transform.
typedef size_t (*dj_pack_sink_write_fn)(void*       _context,
                                        const void* _data,
                                        size_t      _size);

// 2.1.2
// dj_pack_sink
//   struct: a byte consumer plus its context.  Passed by value; holds no
// ownership of _context.
struct dj_pack_sink
{
    dj_pack_sink_write_fn write;
    void*                 context;
};

// 2.2    Measuring and filling
//------------------------------------------------------------------------------
// 2.2.1
// dj_pack_counting_sink
//   struct: the context of a sink that accepts everything and records only
// the total.  This is how the measure pass is implemented, so measuring and
// producing run the same code path and cannot disagree about the size.
struct dj_pack_counting_sink
{
    size_t total;
};

// 2.2.2
// dj_pack_buffer_sink
//   struct: the context of a sink that writes into a fixed caller-owned
// buffer.  A write that would pass `capacity` copies nothing and raises
// `overflow`, and nothing is copied after that, so the buffer always holds the
// output's first `written` bytes.  `needed` keeps accumulating the full
// requirement (stopping at SIZE_MAX), which is what lets the buffer form report
// the size to grow to on failure.
struct dj_pack_buffer_sink
{
    unsigned char* buffer;
    size_t         capacity;
    size_t         written;
    size_t         needed;
    int            overflow;
};

// 2.2.3
// dj_pack_comparing_sink
//   struct: the context of a sink that holds what it is given against
// `expected`, keeping nothing.  `seen` counts the bytes given (stopping at
// SIZE_MAX); `differs` is raised once a byte differs or runs past the end.  It
// never refuses a byte, so the producer's status says how the producer fared,
// never how the comparison did: "does this stream decode to that payload?"
// is answered without the decoded bytes ever being held.
struct dj_pack_comparing_sink
{
    const unsigned char* expected;
    size_t               expected_size;
    size_t               seen;
    int                  differs;
};

// 2.3    Making sinks, and writing to one
//------------------------------------------------------------------------------
// a sink over a counter, a buffer or a comparer borrows it, which must
// outlive the sink; the initialisers zero the counts and set no other state
/**
 * @brief A sink that counts what it is given and keeps none of it.
 *
 * @param[in,out] _counter  the counter, which must outlive the sink.
 * @return the sink.
 */
struct dj_pack_sink
d_pack_sink_from_counter(
    struct dj_pack_counting_sink* _counter
);

/**
 * @brief A sink that copies what it is given into a buffer, and counts what did
 *        not fit.
 *
 * @param[out] _buffer  the buffer's record, which must outlive the sink.
 * @return the sink.
 */
struct dj_pack_sink
d_pack_sink_from_buffer(
    struct dj_pack_buffer_sink* _buffer
);

/**
 * @brief A sink that holds each byte against a comparer's expected bytes.
 *
 * @param[in,out] _comparer  the comparer, which must outlive the sink.
 * @return the sink; it takes every byte, so a producer never stops on it.
 */
struct dj_pack_sink
d_pack_sink_from_comparer(
    struct dj_pack_comparing_sink* _comparer
);

/**
 * @brief Zeroes a counter's count, and sets no other state.
 *
 * @param[in,out] _counter  the counter.
 */
void
d_pack_counting_sink_init(
    struct dj_pack_counting_sink* _counter
);

/**
 * @brief Points a buffer's record at its storage and zeroes its counts.
 *
 * @param[in,out] _sink      the buffer's record.
 * @param[in]     _buffer    the storage.
 * @param[in]     _capacity  its size in bytes.
 */
void
d_pack_buffer_sink_init(
    struct dj_pack_buffer_sink* _sink,
    void*                       _buffer,
    size_t                      _capacity
);

/**
 * @brief Points a comparer at the bytes it expects, with none seen.
 *
 * @param[out] _comparer       the comparer; NULL does nothing.
 * @param[in]  _expected       the bytes; NULL only when _expected_size is 0.
 * @param[in]  _expected_size  how many.
 */
void
d_pack_comparing_sink_init(
    struct dj_pack_comparing_sink* _comparer,
    const void*                    _expected,
    size_t                         _expected_size
);

/**
 * @brief Says whether a comparer was given exactly its expected bytes.
 *
 * @param[in] _comparer  the comparer.
 * @return 1 when every byte matched and as many came as were expected; 0
 *         otherwise, and for NULL.
 */
int
d_pack_comparing_sink_matched(
    const struct dj_pack_comparing_sink* _comparer
);

/**
 * @brief Writes every byte to a sink, or reports that it did not take them.
 *
 * @param[in] _sink  the destination.
 * @param[in] _data  the bytes; may be NULL when _size is 0.
 * @param[in] _size  how many.
 * @return 1 when the sink accepted every byte, 0 otherwise: a short write,
 *         or a sink with no write function, whatever the size. A zero-size
 *         write to a sink with one succeeds without calling it.
 */
int
d_sink_emit(
    struct dj_pack_sink _sink,
    const void*         _data,
    size_t              _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SINK_COMMON_H
