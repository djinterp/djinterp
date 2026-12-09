/*******************************************************************************
* djinterp [c][functional]                                         interpolate.c
*
* TBA
*
*
* path:      /src/djinterp/c/functional/interpolate.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/interpolate.h"  // corresponding header


/**
 * @brief Reports whether a byte may appear in a sigil-syntax key. A key runs to
 *        the first byte that is not alphanumeric or underscore, which is what
 *        lets `$name.` end at the period without the syntax needing a closing
 *        delimiter.
 *
 * @param[in] _byte  the byte to classify.
 * @return A boolean value corresponding to whether the byte continues a key.
 */
static
bool
d_internal_interp_is_key_byte(
    char _byte
)
{
    // classified directly rather than through <ctype.h>, whose functions are
    // locale-dependent and would make the syntax vary by environment
    if ( ( (_byte >= 'a') &&
           (_byte <= 'z') ) ||
         ( (_byte >= 'A') &&
           (_byte <= 'Z') ) ||
         ( (_byte >= '0') &&
           (_byte <= '9') ) ||
         (_byte == '_')                     )
    {
        return true;
    }

    return false;
}

/**
 * @brief Reports whether a byte is trimmed from around a brace-syntax key: a
 *        space, a tab, a line feed or a carriage return, the bytes the C++
 *        face's scanner trims.
 *
 * @param[in] _byte  the byte to classify.
 * @return A boolean value corresponding to whether the byte is trimmed.
 */
static
bool
d_internal_interp_is_space(
    char _byte
)
{
    return ( (_byte == ' ')  ||
             (_byte == '\t') ||
             (_byte == '\n') ||
             (_byte == '\r') );
}

/**
 * @brief Fills a piece as a literal run; its placeholder text is the run
 *        itself.
 *
 * @param[in,out] _piece   the piece to fill.
 * @param[in]     _begin   start of the run, in the source text.
 * @param[in]     _length  its length in bytes.
 */
static
void
d_internal_interp_literal(
    struct dj_interp_piece* _piece,
    const char*             _begin,
    size_t                  _length
)
{
    _piece->kind       = D_INTERP_LITERAL;
    _piece->begin      = _begin;
    _piece->length     = _length;
    _piece->raw        = _begin;
    _piece->raw_length = _length;

    return;
}

/**
 * @brief The brace scanner's pull step: yields one literal run or one key per
 *        call. A doubled delimiter is one literal delimiter, the name inside a
 *        placeholder is trimmed of spaces, and an opening delimiter never
 *        closed, or a lone closing one, is literal text rather than an error,
 *        so a malformed template degrades to its own source.
 *
 * @param[in,out] _state  the `dj_interp_scanner` to advance.
 * @param[out]    _out    destination for one `dj_interp_piece`.
 * @return A boolean value corresponding to whether a piece was produced.
 */
static
bool
d_internal_interp_next_brace(
    void* _state,
    void* _out
)
{
    // a NULL state or destination is a caller error
    if ( (!_state) ||
         (!_out)   )
    {
        return false;
    }

    struct dj_interp_scanner* state = (struct dj_interp_scanner*)_state;
    struct dj_interp_piece*   piece = (struct dj_interp_piece*)_out;

    // exhaustion is the ordinary end of the text
    if (state->cursor >= state->end)
    {
        return false;
    }

    // a doubled delimiter is one literal delimiter
    if ( ((state->cursor + 1) < state->end)               &&
         ( (*(state->cursor) == state->open)  ||
           (*(state->cursor) == state->close) )            &&
         (state->cursor[1] == *(state->cursor))            )
    {
        d_internal_interp_literal(piece,
                                  state->cursor,
                                  1);

        state->cursor = state->cursor + 2;

        return true;
    }

    // a key begins here only if the delimiter is closed somewhere ahead
    if (*(state->cursor) == state->open)
    {
        const char* close = state->cursor + 1;

        while ( (close < state->end)        &&
                (*close != state->close)    )
        {
            close = close + 1;
        }

        if (close < state->end)
        {
            const char* name     = state->cursor + 1;
            const char* name_end = close;

            // spaces around the name are not part of it
            while ( (name < name_end)                     &&
                    (d_internal_interp_is_space(*name))   )
            {
                name = name + 1;
            }

            while ( (name_end > name)                             &&
                    (d_internal_interp_is_space(*(name_end - 1))) )
            {
                name_end = name_end - 1;
            }

            piece->kind       = D_INTERP_KEY;
            piece->begin      = name;
            piece->length     = (size_t)(name_end - name);
            piece->raw        = state->cursor;
            piece->raw_length = (size_t)((close + 1) - state->cursor);

            state->cursor = close + 1;

            return true;
        }
    }

    // otherwise this is a literal run up to the next opening delimiter or
    // doubled closing one; its first byte is taken whatever it is, being an
    // opening delimiter never closed, a lone closing one, or plain text
    const char* run = state->cursor + 1;

    while ( (run < state->end)                         &&
            (*run != state->open)                      &&
            (!( (*run == state->close)         &&
                ((run + 1) < state->end)       &&
                (run[1] == state->close)       ))      )
    {
        run = run + 1;
    }

    d_internal_interp_literal(piece,
                              state->cursor,
                              (size_t)(run - state->cursor));

    state->cursor = run;

    return true;
}

/**
 * @brief The sigil scanner's pull step. A doubled sigil is one literal sigil,
 *        and a sigil not followed by a key byte is literal text.
 *
 * @param[in,out] _state  the `dj_interp_scanner` to advance.
 * @param[out]    _out    destination for one `dj_interp_piece`.
 * @return A boolean value corresponding to whether a piece was produced.
 */
static
bool
d_internal_interp_next_sigil(
    void* _state,
    void* _out
)
{
    // a NULL state or destination is a caller error
    if ( (!_state) ||
         (!_out)   )
    {
        return false;
    }

    struct dj_interp_scanner* state = (struct dj_interp_scanner*)_state;
    struct dj_interp_piece*   piece = (struct dj_interp_piece*)_out;

    // exhaustion is the ordinary end of the text
    if (state->cursor >= state->end)
    {
        return false;
    }

    const char* run = NULL;

    if (*(state->cursor) == state->sigil)
    {
        // a doubled sigil is one literal sigil
        if ( ((state->cursor + 1) < state->end)    &&
             (state->cursor[1] == state->sigil)     )
        {
            d_internal_interp_literal(piece,
                                      state->cursor,
                                      1);

            state->cursor = state->cursor + 2;

            return true;
        }

        // a key begins at a sigil only when at least one key byte follows it
        run = state->cursor + 1;

        while ( (run < state->end)                          &&
                (d_internal_interp_is_key_byte(*run))       )
        {
            run = run + 1;
        }

        if (run > (state->cursor + 1))
        {
            piece->kind       = D_INTERP_KEY;
            piece->begin      = state->cursor + 1;
            piece->length     = (size_t)(run - (state->cursor + 1));
            piece->raw        = state->cursor;
            piece->raw_length = (size_t)(run - state->cursor);

            state->cursor = run;

            return true;
        }
    }

    // otherwise this is a literal run up to the next sigil; its first byte is
    // taken whatever it is, being a bare sigil or plain text
    run = state->cursor + 1;

    while ( (run < state->end)          &&
            (*run != state->sigil)      )
    {
        run = run + 1;
    }

    d_internal_interp_literal(piece,
                              state->cursor,
                              (size_t)(run - state->cursor));

    state->cursor = run;

    return true;
}

/*
d_interp_brace_scanner
  Builds a scanner over brace syntax, `{key}`, as a producer of pieces.
*/
struct dj_producer
d_interp_brace_scanner(
    struct dj_interp_scanner* _state,
    const char*               _text,
    size_t                    _length
)
{
    // an unusable request degrades to the empty producer
    if ( (!_state) ||
         (!_text)  )
    {
        return d_producer_empty(sizeof(struct dj_interp_piece));
    }

    _state->cursor = _text;
    _state->end    = _text + _length;
    _state->open   = '{';
    _state->close  = '}';
    _state->sigil  = 0;

    return d_producer_make(&d_internal_interp_next_brace,
                           _state,
                           sizeof(struct dj_interp_piece));
}

/*
d_interp_sigil_scanner
  Builds a scanner over sigil syntax, `$key`, as a producer of pieces.
*/
struct dj_producer
d_interp_sigil_scanner(
    struct dj_interp_scanner* _state,
    const char*               _text,
    size_t                    _length,
    char                      _sigil
)
{
    // a zero sigil would match the string terminator, so it is refused
    if ( (!_state)     ||
         (!_text)      ||
         (_sigil == 0) )
    {
        return d_producer_empty(sizeof(struct dj_interp_piece));
    }

    _state->cursor = _text;
    _state->end    = _text + _length;
    _state->open   = 0;
    _state->close  = 0;
    _state->sigil  = _sigil;

    return d_producer_make(&d_internal_interp_next_sigil,
                           _state,
                           sizeof(struct dj_interp_piece));
}

/*
d_interp_frame_make
  Binds a resolver to its context.
*/
struct dj_interp_frame
d_interp_frame_make(
    fn_resolver _resolve,
    void*       _context
)
{
    struct dj_interp_frame frame = {0};

    frame.resolve = _resolve;
    frame.context = _context;

    return frame;
}

/*
d_interp_chain_init
  Composes an ordered set of frames.
*/
bool
d_interp_chain_init(
    struct dj_interp_chain*       _chain,
    const struct dj_interp_frame* _frames,
    size_t                        _count
)
{
    // a chain claiming frames must have them
    if ( (!_chain)                       ||
         ( (!_frames) &&
           (_count > 0) )  )
    {
        return false;
    }

    _chain->frames = _frames;
    _chain->count  = _count;

    return true;
}

/*
d_interp_chain_resolve
  Tries each frame in order and stops at the first hit. This is `alt` over the
resolution: a later frame is consulted only when every earlier one has missed,
which is what makes an N-frame chain cost no more than the frame that answers.
*/
bool
d_interp_chain_resolve(
    const struct dj_interp_chain* _chain,
    const char*                   _key,
    size_t                        _key_length,
    const char**                  _out_value,
    size_t*                       _out_length
)
{
    // an unusable request misses
    if ( (!_chain)      ||
         (!_key)        ||
         (!_out_value)  ||
         (!_out_length) )
    {
        return false;
    }

    // the first frame to answer wins; the rest are never consulted
    for (size_t index = 0; index < _chain->count; index = index + 1)
    {
        if (!_chain->frames[index].resolve)
        {
            continue;
        }

        if (_chain->frames[index].resolve(_key,
                                          _key_length,
                                          _out_value,
                                          _out_length,
                                          _chain->frames[index].context))
        {
            return true;
        }
    }

    return false;
}

/*
d_interp_sink_init
  Initialises a bounded output buffer.
*/
bool
d_interp_sink_init(
    struct dj_interp_sink* _sink,
    char*                  _buffer,
    size_t                 _capacity
)
{
    // an unusable request leaves the sink untouched
    if ( (!_sink)                         ||
         ( (!_buffer) &&
           (_capacity > 0) ) )
    {
        return false;
    }

    _sink->buffer   = _buffer;
    _sink->capacity = _capacity;
    _sink->written  = 0;
    _sink->overflow = 0;

    return true;
}

/*
d_interp_sink_append
  Appends bytes, taking as many as fit and counting the rest. A full sink is a
reported condition rather than a corruption or a silent truncation.
*/
bool
d_interp_sink_append(
    struct dj_interp_sink* _sink,
    const char*            _bytes,
    size_t                 _length
)
{
    // an unusable request appends nothing
    if ( (!_sink)  ||
         (!_bytes) )
    {
        return false;
    }

    // an empty run always fits
    if (_length == 0)
    {
        return true;
    }

    size_t room  = _sink->capacity - _sink->written;
    size_t taken = (_length < room) ? _length : room;

    // take what fits, and count what does not
    if (taken > 0)
    {
        memcpy(_sink->buffer + _sink->written,
               _bytes,
               taken);

        _sink->written = _sink->written + taken;
    }

    if (taken < _length)
    {
        _sink->overflow = _sink->overflow + (_length - taken);

        return false;
    }

    return true;
}

/*
d_interpolate
  The engine: one left-to-right pass, pulling pieces from the scanner, putting
each key through the chain, and appending to the sink. A key that no frame
answers is written back exactly as it was scanned, delimiters and spaces
included (the piece's `raw` text), so the output remains a valid template. That
is what makes PARTIAL interpolation well-defined, and it is a reported outcome
rather than a failure.
*/
bool
d_interpolate(
    struct dj_producer*           _scanner,
    const struct dj_interp_chain* _chain,
    struct dj_interp_sink*        _sink,
    struct dj_interp_report*      _report
)
{
    struct dj_interp_report report = {0};

    report.pieces   = 0;
    report.resolved = 0;
    report.missed   = 0;
    report.written  = 0;
    report.overflow = 0;

    // an unusable request interpolates nothing
    if ( (!d_producer_is_valid(_scanner)) ||
         (!_sink)                         )
    {
        if (_report)
        {
            *_report = report;
        }

        return false;
    }

    struct dj_interp_piece piece  = {0};
    const char*            value  = NULL;
    size_t                 length = 0;

    // one pass, one piece at a time, with no intermediate structure
    for (;;)
    {
        // a scanner of the caller's own may leave the placeholder text unset
        piece.raw        = NULL;
        piece.raw_length = 0;

        if (!_scanner->next(_scanner->state,
                            &piece))
        {
            break;
        }

        report.pieces = report.pieces + 1;

        // a literal run is copied through untouched
        if (piece.kind == D_INTERP_LITERAL)
        {
            d_interp_sink_append(_sink,
                                 piece.begin,
                                 piece.length);

            continue;
        }

        value  = NULL;
        length = 0;

        // a hit substitutes; a miss puts the placeholder back verbatim
        if (d_interp_chain_resolve(_chain,
                                   piece.begin,
                                   piece.length,
                                   &value,
                                   &length))
        {
            report.resolved = report.resolved + 1;

            d_interp_sink_append(_sink,
                                 value,
                                 length);
        }
        else
        {
            report.missed = report.missed + 1;

            // the placeholder as written; without it, the name alone
            if (piece.raw)
            {
                d_interp_sink_append(_sink,
                                     piece.raw,
                                     piece.raw_length);
            }
            else
            {
                d_interp_sink_append(_sink,
                                     piece.begin,
                                     piece.length);
            }
        }
    }

    report.written  = _sink->written;
    report.overflow = _sink->overflow;

    // handing back the report is optional
    if (_report)
    {
        *_report = report;
    }

    return (report.overflow == 0);
}

/*
d_interpolate_text
  Interpolates brace-syntax text into a caller-owned buffer, which is the common
case with the scanner and sink supplied for the caller.
*/
bool
d_interpolate_text(
    const char*                   _text,
    size_t                        _length,
    const struct dj_interp_chain* _chain,
    char*                         _out,
    size_t                        _capacity,
    struct dj_interp_report*      _report
)
{
    struct dj_interp_sink sink = {0};

    // an unusable request interpolates nothing
    if (!d_interp_sink_init(&sink,
                            _out,
                            _capacity))
    {
        return false;
    }

    struct dj_interp_scanner state = {0};

    struct dj_producer scanner = d_interp_brace_scanner(&state,
                                                        _text,
                                                        _length);

    return d_interpolate(&scanner,
                         _chain,
                         &sink,
                         _report);
}
