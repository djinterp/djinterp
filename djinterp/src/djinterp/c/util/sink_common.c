/*******************************************************************************
* djinterp [utility]                                               sink_common.c
*
*   The spans and the sink.  Nothing here allocates, opens anything, or knows
* what the bytes mean - which is what lets every producer in the framework
* share one destination abstraction instead of inventing its own.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/sink_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/util/sink_common.h"  // corresponding header
// std
#include <string.h>  // memchr, memcpy, memcmp, strlen


//==============================================================================
// 1.  SPANS
//==============================================================================

/*
d_pack_text_from_cstr
  A text span over a NUL-terminated string.  The only function in this file
that consults a terminator.
*/
struct dj_pack_text
d_pack_text_from_cstr(
    const char* _cstr
)
{
    struct dj_pack_text t =
        {
            .data   = _cstr,
            .length = (_cstr != NULL) ? strlen(_cstr) : (size_t)0
        };

    return t;
}

/*
d_pack_text_from_span
  A text span over an explicit pointer and length.
*/
struct dj_pack_text
d_pack_text_from_span(
    const char* _data,
    size_t      _length
)
{
    struct dj_pack_text t = { .data   = _data,
                              .length = (_data != NULL) ? _length : (size_t)0 };

    return t;
}

/*
d_pack_bytes_from_span
  A byte span over an explicit pointer and size.
*/
struct dj_pack_bytes
d_pack_bytes_from_span(
    const void* _data,
    size_t      _size
)
{
    struct dj_pack_bytes b = { .data = _data,
                               .size = (_data != NULL) ? _size : (size_t)0 };

    return b;
}

/*
d_pack_text_equal
  Whether two text spans carry the same bytes.

  Length first, then memcmp - never strcmp, because a span may contain an
interior NUL and may not be terminated at all.
*/
int
d_pack_text_equal(
    struct dj_pack_text _a,
    struct dj_pack_text _b
)
{
    if (_a.length != _b.length)
    {
        return 0;
    }

    if (_a.length == 0u)
    {
        return 1;
    }

    if ( (_a.data == NULL) ||
         (_b.data == NULL) )
    {
        return 0;
    }

    return (memcmp(_a.data,
                   _b.data,
                   _a.length) == 0) ? 1 : 0;
}

/*
d_pack_text_is_empty
  Whether a span carries no bytes.
*/
int
d_pack_text_is_empty(
    struct dj_pack_text _text
)
{
    return ( (_text.data == NULL) ||
             (_text.length == 0u) ) ? 1 : 0;
}

/**
 * @brief The bytes a span holds, a null pointer holding none.
 *
 * @param[in] _text  the span.
 * @return its length; 0 when its pointer is null.
 */
static size_t
d_internal_pack_text_length(
    struct dj_pack_text _text
)
{
    return (_text.data != NULL) ? _text.length : (size_t)0;
}

/**
 * @brief Whether a byte is one of the C locale's six spaces.
 *
 * @param[in] _c  the byte.
 * @return 1 for space, tab, line feed, vertical tab, form feed or carriage
 *         return; 0 for any other.
 */
static int
d_internal_pack_text_is_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\v')  ||
             (_c == '\f')  ||
             (_c == '\r') ) ? 1 : 0;
}

/**
 * @brief Whether a byte is one of a set.
 *
 * @param[in] _set  the set, a NUL among its bytes when it is one.
 * @param[in] _c    the byte.
 * @return 1 when it is; 0 otherwise.
 */
static int
d_internal_pack_text_in_set(
    struct dj_pack_text _set,
    char                _c
)
{
    const size_t length = d_internal_pack_text_length(_set);

    return ( (length > 0u) &&
             (memchr(_set.data,
                     (unsigned char)_c,
                     length) != NULL) ) ? 1 : 0;
}

/*
d_pack_text_find
  The first of a byte from a place on, by memchr over what is left.
*/
size_t
d_pack_text_find(
    struct dj_pack_text _text,
    char                _c,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);

    // nothing is left to search
    if (_from >= length)
    {
        return D_PACK_TEXT_NPOS;
    }

    const char* const found = (const char*)memchr(_text.data + _from,
                                                  (unsigned char)_c,
                                                  length - _from);

    return (found != NULL)
           ? (size_t)(found - _text.data)
           : D_PACK_TEXT_NPOS;
}

/*
d_pack_text_find_text
  The first place from `_from` on where the needle's bytes stand, each place
tried in turn; an empty needle stands at `_from` itself.
*/
size_t
d_pack_text_find_text(
    struct dj_pack_text _text,
    struct dj_pack_text _needle,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);
    const size_t size   = d_internal_pack_text_length(_needle);

    // past the end, or too little left for the needle
    if ( (_from > length) ||
         (size > (length - _from)) )
    {
        return D_PACK_TEXT_NPOS;
    }

    // an empty needle is found where the search begins
    if (size == 0u)
    {
        return _from;
    }

    // each place the needle could begin
    for (size_t at = _from; at <= (length - size); ++at)
    {
        if (memcmp(_text.data + at,
                   _needle.data,
                   size) == 0)
        {
            return at;
        }
    }

    return D_PACK_TEXT_NPOS;
}

/*
d_pack_text_find_any
  The first byte from a place on that the set holds.
*/
size_t
d_pack_text_find_any(
    struct dj_pack_text _text,
    struct dj_pack_text _set,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);

    // each byte from the place on
    for (size_t at = _from; at < length; ++at)
    {
        if (d_internal_pack_text_in_set(_set,
                                        _text.data[at]))
        {
            return at;
        }
    }

    return D_PACK_TEXT_NPOS;
}

/*
d_pack_text_find_not
  The first byte from a place on that is not the given one.
*/
size_t
d_pack_text_find_not(
    struct dj_pack_text _text,
    char                _c,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);

    // each byte from the place on
    for (size_t at = _from; at < length; ++at)
    {
        if (_text.data[at] != _c)
        {
            return at;
        }
    }

    return D_PACK_TEXT_NPOS;
}

/*
d_pack_text_find_not_any
  The first byte from a place on that the set does not hold.
*/
size_t
d_pack_text_find_not_any(
    struct dj_pack_text _text,
    struct dj_pack_text _set,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);

    // each byte from the place on
    for (size_t at = _from; at < length; ++at)
    {
        if (!d_internal_pack_text_in_set(_set,
                                         _text.data[at]))
        {
            return at;
        }
    }

    return D_PACK_TEXT_NPOS;
}

/*
d_pack_text_run
  How many of a byte stand in a row from a place.
*/
size_t
d_pack_text_run(
    struct dj_pack_text _text,
    size_t              _from,
    char                _c
)
{
    const size_t length = d_internal_pack_text_length(_text);
    size_t       at     = _from;

    // to the end of the run
    while ( (at < length) &&
            (_text.data[at] == _c) )
    {
        at++;
    }

    return (at > _from) ? (at - _from) : (size_t)0;
}

/*
d_pack_text_head
  The first `_count` bytes, or all of them.
*/
struct dj_pack_text
d_pack_text_head(
    struct dj_pack_text _text,
    size_t              _count
)
{
    const size_t length = d_internal_pack_text_length(_text);

    return d_pack_text_from_span(_text.data,
                                 (_count < length) ? _count : length);
}

/*
d_pack_text_tail
  The bytes from a place on, or none, at the end.
*/
struct dj_pack_text
d_pack_text_tail(
    struct dj_pack_text _text,
    size_t              _from
)
{
    const size_t length = d_internal_pack_text_length(_text);
    const size_t start  = (_from < length) ? _from : length;

    // a span with no bytes stays as it is: a null pointer takes no offset
    if (length == 0u)
    {
        return d_pack_text_from_span(_text.data,
                                     0u);
    }

    return d_pack_text_from_span(_text.data + start,
                                 length - start);
}

/*
d_pack_text_trim_left
  The span from its first byte that is not a space.
*/
struct dj_pack_text
d_pack_text_trim_left(
    struct dj_pack_text _text
)
{
    const size_t length = d_internal_pack_text_length(_text);
    size_t       at     = 0u;

    // past the leading spaces
    while ( (at < length) &&
            (d_internal_pack_text_is_space(_text.data[at])) )
    {
        at++;
    }

    return d_pack_text_tail(_text,
                            at);
}

/*
d_pack_text_trim_right
  The span up to and with its last byte that is not a space.
*/
struct dj_pack_text
d_pack_text_trim_right(
    struct dj_pack_text _text
)
{
    size_t length = d_internal_pack_text_length(_text);

    // back past the trailing spaces
    while ( (length > 0u) &&
            (d_internal_pack_text_is_space(_text.data[length - 1u])) )
    {
        length--;
    }

    return d_pack_text_head(_text,
                            length);
}

/*
d_pack_text_trim
  The span without its leading and trailing spaces.
*/
struct dj_pack_text
d_pack_text_trim(
    struct dj_pack_text _text
)
{
    return d_pack_text_trim_right(d_pack_text_trim_left(_text));
}


//==============================================================================
// 2.  SINKS
//==============================================================================

/*
d_sink_emit
  Push bytes to a sink, reporting only whether the sink took all of them.

  Deliberately status-FREE.  Compression and archiving each have their own
result vocabulary, and a shared sink has no business knowing either; each maps
a 0 here onto its own "the sink refused" status in one line.  A short write is
a failure rather than a partial success, because a producer that cannot rewind
has no meaningful way to continue from one.
*/
int
d_sink_emit(
    struct dj_pack_sink _sink,
    const void*         _data,
    size_t              _size
)
{
    if (_sink.write == NULL)
    {
        return 0;
    }

    if (_size == 0u)
    {
        return 1;
    }

    return (_sink.write(_sink.context,
                        _data,
                        _size) == _size) ? 1 : 0;
}

/**
 * @brief The counting sink's write: accept everything, record the total.
 *
 * @param[in] _context  a struct dj_pack_counting_sink.
 * @param[in] _data     ignored.
 * @param[in] _size     the byte count to add.
 * @return _size always - a counting sink never refuses.
 */
static
size_t
d_internal_count_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_pack_counting_sink* c = (struct dj_pack_counting_sink*)_context;

    (void)_data;

    if (c != NULL)
    {
        c->total += _size;
    }

    return _size;
}

/**
 * @brief The buffer sink's write: copy a write that fits whole, and count
 *        every byte offered.
 *
 * @param[in] _context  a struct dj_pack_buffer_sink.
 * @param[in] _data     the bytes offered.
 * @param[in] _size     how many.
 * @return _size always; the caller checks `overflow` rather than the return.
 *
 * A short write would abort the transform, so this ACCEPTS every byte and
 * records the overflow instead.  That is what lets one failed pass report the
 * exact size to grow to: the encoder runs to completion, the sink knows the
 * full requirement, and the caller retries once rather than measuring
 * separately.
 *
 * A write that does not fit whole copies nothing, and raises `overflow`; from
 * then on nothing more is copied, so the buffer always holds the output's
 * first `written` bytes and never a later piece after a gap.  `needed` stops
 * at SIZE_MAX rather than wrapping.
 */
static
size_t
d_internal_buffer_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_pack_buffer_sink* b = (struct dj_pack_buffer_sink*)_context;

    if (b == NULL)
    {
        return 0;
    }

    // (size_t)-1 is SIZE_MAX, without <stdint.h>
    b->needed = (_size <= ((size_t)-1 - b->needed)) ? (b->needed + _size)
                                                    : (size_t)-1;

    // written never exceeds capacity, so the room left cannot wrap
    if ( (!b->overflow)       &&
         (b->buffer != NULL)  &&
         (_size <= (b->capacity - b->written)) )
    {
        if (_size != 0u)
        {
            memcpy(b->buffer + b->written,
                   _data,
                   _size);
        }

        b->written += _size;
    }
    else if (_size != 0u)
    {
        b->overflow = 1;
    }

    return _size;
}

/*
d_pack_counting_sink_init
  Reset a counting sink to zero.
*/
void
d_pack_counting_sink_init(
    struct dj_pack_counting_sink* _counter
)
{
    if (_counter != NULL)
    {
        _counter->total = 0u;
    }

    return;
}

/*
d_pack_buffer_sink_init
  Point a buffer sink at caller-owned memory.
*/
void
d_pack_buffer_sink_init(
    struct dj_pack_buffer_sink* _sink,
    void*                       _buffer,
    size_t                      _capacity
)
{
    if (_sink == NULL)
    {
        return;
    }

    _sink->buffer   = (unsigned char*)_buffer;
    _sink->capacity = _capacity;
    _sink->written  = 0u;
    _sink->needed   = 0u;
    _sink->overflow = 0;

    return;
}

/*
d_pack_sink_from_counter
  A sink driving a counting context.
*/
struct dj_pack_sink
d_pack_sink_from_counter(
    struct dj_pack_counting_sink* _counter
)
{
    struct dj_pack_sink s = { .write   = &d_internal_count_write,
                              .context = _counter };

    return s;
}

/*
d_pack_sink_from_buffer
  A sink driving a fixed-buffer context.
*/
struct dj_pack_sink
d_pack_sink_from_buffer(
    struct dj_pack_buffer_sink* _buffer
)
{
    struct dj_pack_sink s = { .write   = &d_internal_buffer_write,
                              .context = _buffer };

    return s;
}

/**
 * @brief Holds `_size` bytes of `_data` against a comparing context, keeping
 *        none.
 *
 * @param[in,out] _context  the struct dj_pack_comparing_sink.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return `_size` always: a comparison never ends the transform.
 *
 * Once a byte differs, or one comes past the expected end, `differs` is
 * raised and stays raised; `seen` counts on, stopping at SIZE_MAX.
 */
static size_t
d_internal_compare_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_pack_comparing_sink* c = (struct dj_pack_comparing_sink*)_context;

    if ( (c == NULL) ||
         (_size == 0u) )
    {
        return _size;
    }

    // past the end, or other bytes
    if ( (!c->differs)                           &&
         ( (c->seen > c->expected_size)            ||
           (_size > (c->expected_size - c->seen))  ||
           (memcmp(c->expected + c->seen,
                   _data,
                   _size) != 0) ) )
    {
        c->differs = 1;
    }

    // (size_t)-1 is SIZE_MAX, without <stdint.h>
    c->seen = (_size <= ((size_t)-1 - c->seen)) ? (c->seen + _size)
                                                : (size_t)-1;

    return _size;
}

/*
d_pack_comparing_sink_init
  Point a comparing sink at the bytes it expects, with nothing seen.
*/
void
d_pack_comparing_sink_init(
    struct dj_pack_comparing_sink* _comparer,
    const void*                    _expected,
    size_t                         _expected_size
)
{
    if (_comparer == NULL)
    {
        return;
    }

    _comparer->expected      = (const unsigned char*)_expected;
    _comparer->expected_size = _expected_size;
    _comparer->seen          = 0u;
    _comparer->differs       = 0;

    return;
}

/*
d_pack_sink_from_comparer
  A sink driving a comparing context.
*/
struct dj_pack_sink
d_pack_sink_from_comparer(
    struct dj_pack_comparing_sink* _comparer
)
{
    struct dj_pack_sink s = { NULL, NULL };

    s.write   = &d_internal_compare_write;
    s.context = _comparer;

    return s;
}

/*
d_pack_comparing_sink_matched
  Whether every byte matched and as many came as were expected.
*/
int
d_pack_comparing_sink_matched(
    const struct dj_pack_comparing_sink* _comparer
)
{
    if (_comparer == NULL)
    {
        return 0;
    }

    return ( (!_comparer->differs) &&
             (_comparer->seen == _comparer->expected_size) ) ? 1 : 0;
}
