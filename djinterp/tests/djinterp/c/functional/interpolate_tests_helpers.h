/*******************************************************************************
* djinterp [functional]                              interpolate_tests_helpers.h
*
*   Bindings, a resolver over them, and the scan and render helpers the
* sections share; static inline, so each translation unit has its own.
*
*
* path:      /tests/djinterp/c/functional/interpolate_tests_helpers.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.06
*******************************************************************************/
#ifndef DJINTERP_TESTS_INTERPOLATE_HELPERS_
#define DJINTERP_TESTS_INTERPOLATE_HELPERS_ 1

// std
#include <stddef.h>  // size_t
#include <string.h>  // memcmp, strlen
// djinterp
#include "./interpolate_tests.h"  // the module under test


// dj_test_interp_row
//   struct: one binding, a key and its value.
struct dj_test_interp_row
{
    const char* key;
    const char* value;
};

// dj_test_interp_table
//   struct: a frame's bindings, the context of `interp_lookup`.
struct dj_test_interp_table
{
    const struct dj_test_interp_row* rows;
    size_t                           count;
};

/**
 * @brief A resolver over a dj_test_interp_table; a key no row holds misses.
 *
 * @param[in]  _key         the key; not NUL-terminated.
 * @param[in]  _key_length  its length.
 * @param[out] _out_value   receives the row's value.
 * @param[out] _out_length  receives its length.
 * @param[in]  _context     the table, a dj_test_interp_table.
 * @return true if a row holds the key, false otherwise.
 */
static
inline
bool
interp_lookup(
    const char*  _key,
    size_t       _key_length,
    const char** _out_value,
    size_t*      _out_length,
    void*        _context
)
{
    const struct dj_test_interp_table* table =
        (const struct dj_test_interp_table*)_context;

    for (size_t index = 0; index < table->count; index = index + 1)
    {
        if ( (strlen(table->rows[index].key) == _key_length)              &&
             (memcmp(table->rows[index].key,
                     _key,
                     _key_length) == 0)     )
        {
            *_out_value  = table->rows[index].value;
            *_out_length = strlen(table->rows[index].value);

            return true;
        }
    }

    return false;
}

/**
 * @brief Pulls every piece from a scanner, keeping the first _max.
 *
 * @param[in]  _scanner  the scanner.
 * @param[out] _pieces   receives the first _max pieces.
 * @param[in]  _max      the room in _pieces.
 * @return the number of pieces pulled, kept or not.
 */
static
inline
size_t
interp_scan(
    struct dj_producer      _scanner,
    struct dj_interp_piece* _pieces,
    size_t                  _max
)
{
    if (!_scanner.next)
    {
        return 0;
    }

    struct dj_interp_piece piece = {0};
    size_t                 count = 0;

    while (_scanner.next(_scanner.state,
                         &piece))
    {
        if (count < _max)
        {
            _pieces[count] = piece;
        }

        count = count + 1;
    }

    return count;
}

/**
 * @brief Whether a piece is of _kind, its run or name is _text and its
 *        placeholder text is _raw.
 *
 * @param[in] _piece  the piece.
 * @param[in] _kind   the kind wanted.
 * @param[in] _text   the run or name wanted.
 * @param[in] _raw    the placeholder text wanted.
 * @return true if all three match.
 */
static
inline
bool
interp_piece_is(
    const struct dj_interp_piece* _piece,
    enum dj_interp_piece_kind     _kind,
    const char*                   _text,
    const char*                   _raw
)
{
    return ( (_piece->kind == _kind)                                   &&
             (_piece->length == strlen(_text))                         &&
             (memcmp(_piece->begin,
                     _text,
                     _piece->length) == 0)       &&
             (_piece->raw != NULL)                                     &&
             (_piece->raw_length == strlen(_raw))                      &&
             (memcmp(_piece->raw,
                     _raw,
                     _piece->raw_length) == 0)      );
}

/**
 * @brief Renders brace-syntax text through a chain into _out, NUL-terminated.
 *
 * @param[in]  _text      the text.
 * @param[in]  _chain     the resolver chain.
 * @param[out] _out       receives the result.
 * @param[in]  _capacity  the room in _out, terminator included.
 * @param[out] _report    receives the report; not NULL.
 * @return what d_interpolate_text returned.
 */
static
inline
bool
interp_render(
    const char*                   _text,
    const struct dj_interp_chain* _chain,
    char*                         _out,
    size_t                        _capacity,
    struct dj_interp_report*      _report
)
{
    const bool done = d_interpolate_text(_text,
                                         strlen(_text),
                                         _chain,
                                         _out,
                                         _capacity - 1,
                                         _report);

    _out[_report->written] = '\0';

    return done;
}

/**
 * @brief Renders sigil-syntax text through a chain into _out, NUL-terminated.
 *
 * @param[in]  _text      the text.
 * @param[in]  _sigil     the sigil.
 * @param[in]  _chain     the resolver chain.
 * @param[out] _out       receives the result.
 * @param[in]  _capacity  the room in _out, terminator included.
 * @param[out] _report    receives the report; not NULL.
 * @return what d_interpolate returned.
 */
static
inline
bool
interp_render_sigil(
    const char*                   _text,
    char                          _sigil,
    const struct dj_interp_chain* _chain,
    char*                         _out,
    size_t                        _capacity,
    struct dj_interp_report*      _report
)
{
    struct dj_interp_sink sink = {0};

    // the sink keeps a byte for the terminator
    (void)d_interp_sink_init(&sink,
                             _out,
                             _capacity - 1);

    struct dj_interp_scanner state   = {0};
    struct dj_producer       scanner = d_interp_sigil_scanner(&state,
                                                              _text,
                                                              strlen(_text),
                                                              _sigil);

    const bool done = d_interpolate(&scanner,
                                    _chain,
                                    &sink,
                                    _report);

    _out[sink.written] = '\0';

    return done;
}

#endif  // DJINTERP_TESTS_INTERPOLATE_HELPERS_
