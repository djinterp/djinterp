/*******************************************************************************
* djinterp [utility]                                               sink_common.c
*
*   The spans and the sink.  Nothing here allocates, opens anything, or knows
* what the bytes mean - which is what lets every producer in the framework
* share one destination abstraction instead of inventing its own.
*
*
* path:      /src/djinterp/c/util/sink_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "../../../../inc/djinterp/c/util/sink_common.h"  // corresponding header
// std
#include <string.h>  // memcpy, memcmp, strlen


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
