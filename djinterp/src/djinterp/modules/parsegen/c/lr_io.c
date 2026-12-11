/*******************************************************************************
* djinterp [parsegen]                                                    lr_io.c
*
*   Tables as text and as bytes: the dump, the rendering of productions
* and conflicts, and the carried form.
*   THE CARRIED FORM. Eight bytes "DJPGLR02", then every field of
* dj_parsegen_tables in declaration order, each integer little-endian at its
* declared width, each array as its entries in order, the bytemap only when
* the BYTES flag is set, and last the 64-bit FNV-1a digest of every byte
* before it, so that damage is found before a field is read. Nothing is a
* pointer and nothing is padding, so the same tables are the same bytes on
* every platform.
*
*
* path:      /src/djinterp/modules/parsegen/c/lr_io.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // snprintf, vsnprintf
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "./lr_internal.h"  // the generator's state


// D_INTERNAL_LR_MAGIC
//   macro: the first eight bytes of carried tables.
#define D_INTERNAL_LR_MAGIC     "DJPGLR02"

// D_INTERNAL_LR_HEADER
//   macro: the bytes before the names: the magic, two 64-bit fields and
// fourteen 32-bit ones.
#define D_INTERNAL_LR_HEADER    (8u + 16u + (14u * 4u))

// dj_parsegen_internal_lr_writer
//   struct: a bounded text cursor that keeps counting past its end.
struct dj_parsegen_internal_lr_writer
{
    char*  out;
    size_t size;
    size_t needed;
};

/**
 * @brief Appends formatted text to a bounded writer.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _format  a printf format.
 * @param[in]     ...      its arguments.
 */
static void
d_parsegen_lr_io_internal_put(
    struct dj_parsegen_internal_lr_writer* _writer,
    const char*                            _format,
    ...
)
{
    va_list   arguments;
    const int room = ( (_writer->out != NULL) &&
                       (_writer->needed < _writer->size) );

    va_start(arguments,
             _format);

    const int written = vsnprintf(room ? (_writer->out + _writer->needed)
                                       : NULL,
                                  room ? (_writer->size - _writer->needed)
                                       : 0u,
                                  _format,
                                  arguments);

    va_end(arguments);

    _writer->needed += (written > 0) ? (size_t)written : 0u;

    return;
}

/**
 * @brief Starts a writer over a caller's buffer.
 *
 * @param[in,out] _writer  the writer.
 * @param[out]    _out     the buffer; may be NULL when _size is 0.
 * @param[in]     _size    its size.
 */
static void
d_parsegen_lr_io_internal_begin(
    struct dj_parsegen_internal_lr_writer* _writer,
    char*                                  _out,
    size_t                                 _size
)
{
    _writer->out    = _out;
    _writer->size   = _size;
    _writer->needed = 0u;

    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    return;
}

/**
 * @brief Writes a symbol: a terminal in backquotes, a nonterminal bare.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _tables  the tables.
 * @param[in]     _symbol  the symbol.
 */
static void
d_parsegen_lr_io_internal_symbol(
    struct dj_parsegen_internal_lr_writer* _writer,
    const struct dj_parsegen_tables*       _tables,
    uint32_t                               _symbol
)
{
    d_parsegen_lr_io_internal_put(
        _writer,
        (_symbol < _tables->terminal_count) ? "`%s`" : "%s",
        d_parsegen_tables_symbol_name(_tables,
                                      _symbol));

    return;
}

/**
 * @brief Writes an item: its production with a dot, `lhs = a . b`.
 *
 * @param[in,out] _writer      the writer.
 * @param[in]     _tables      the tables.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot's position; past the end for no dot.
 */
static void
d_parsegen_lr_io_internal_item(
    struct dj_parsegen_internal_lr_writer* _writer,
    const struct dj_parsegen_tables*       _tables,
    uint32_t                               _production,
    uint32_t                               _dot
)
{
    const uint32_t first  = _tables->production_rhs[_production];
    const uint32_t length = _tables->production_rhs[_production + 1u] -
                            first;

    d_parsegen_lr_io_internal_put(
        _writer,
        "%s =",
        d_parsegen_tables_symbol_name(_tables,
                                      _tables->production_lhs[_production]));

    if ( (length == 0u)   &&
         (_dot > length)  )
    {
        d_parsegen_lr_io_internal_put(_writer,
                                      " ()");
    }

    // each symbol of the right side, the dot where the item has it
    for (uint32_t at = 0u; at <= length; at++)
    {
        if (at == _dot)
        {
            d_parsegen_lr_io_internal_put(_writer,
                                          " .");
        }

        if (at < length)
        {
            d_parsegen_lr_io_internal_put(_writer,
                                          " ");
            d_parsegen_lr_io_internal_symbol(_writer,
                                             _tables,
                                             _tables->rhs[first + at]);
        }
    }

    return;
}

/*
d_parsegen_lr_internal_production_text
  The production written as an item with no dot, through the counting writer.
*/
size_t
d_parsegen_lr_internal_production_text(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    char*                            _out,
    size_t                           _size
)
{
    struct dj_parsegen_internal_lr_writer writer = {0};

    d_parsegen_lr_io_internal_begin(&writer,
                                    _out,
                                    _size);

    // a production of the tables is written as its text
    if (_production < _tables->production_count)
    {
        d_parsegen_lr_io_internal_item(&writer,
                                       _tables,
                                       _production,
                                       0xFFFFFFFFu);
    }

    return writer.needed;
}

/**
 * @brief Writes a production with where it came from: its text, its handle, and
 *        its span and source.
 *
 * @param[in,out] _writer      the writer.
 * @param[in]     _tables      the tables.
 * @param[in]     _production  the production.
 */
static void
d_parsegen_lr_io_internal_production(
    struct dj_parsegen_internal_lr_writer* _writer,
    const struct dj_parsegen_tables*       _tables,
    uint32_t                               _production
)
{
    const char* const source = _tables->names +
                               _tables->production_source[_production];

    d_parsegen_lr_io_internal_put(_writer,
                                  "'");
    d_parsegen_lr_io_internal_item(_writer,
                                   _tables,
                                   _production,
                                   0xFFFFFFFFu);
    d_parsegen_lr_io_internal_put(_writer,
                                  "'");

    // a production with a handle names it
    if (_tables->production_handle[_production] != D_PARSEGEN_NO_HANDLE)
    {
        d_parsegen_lr_io_internal_put(
            _writer,
            " @%lu",
            (unsigned long)_tables->production_handle[_production]);
    }

    d_parsegen_lr_io_internal_put(
        _writer,
        " (at %lu+%lu%s%s)",
        (unsigned long)_tables->production_offset[_production],
        (unsigned long)_tables->production_length[_production],
        (source[0] != '\0') ? " in " : "",
        source);

    return;
}

/*
d_parsegen_conflict_render
  Through the counting writer: the terminal, the state, both actions with their
productions' spans and handles, then the state's kernel items, and whether the
conflict is the tables' alone.
*/
size_t
d_parsegen_conflict_render(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _conflict,
    char*                            _out,
    size_t                           _size
)
{
    struct dj_parsegen_internal_lr_writer writer = {0};

    d_parsegen_lr_io_internal_begin(&writer,
                                    _out,
                                    _size);

    if ( (!_tables)                                ||
         (_conflict >= _tables->conflict_count)    )
    {
        return 0u;
    }

    const struct dj_parsegen_conflict* const c = &_tables->conflicts[_conflict];

    d_parsegen_lr_io_internal_put(&writer,
                                  "on ");
    d_parsegen_lr_io_internal_symbol(&writer,
                                     _tables,
                                     c->terminal);
    d_parsegen_lr_io_internal_put(&writer,
                                  " in state %lu, reduce by ",
                                  (unsigned long)c->state);
    d_parsegen_lr_io_internal_production(&writer,
                                         _tables,
                                         c->first);

    // the second action: a shift or an accept, or another reduction
    if (c->second == D_PARSEGEN_LR_NONE)
    {
        d_parsegen_lr_io_internal_put(&writer,
                                      " or %s",
                                      (c->terminal == D_PARSEGEN_LR_END)
                                      ? "accept" : "shift");
    }
    else
    {
        d_parsegen_lr_io_internal_put(&writer,
                                      " or reduce by ");
        d_parsegen_lr_io_internal_production(&writer,
                                             _tables,
                                             c->second);
    }

    d_parsegen_lr_io_internal_put(&writer,
                                  "; the state's items:");

    // the conflict's state, as its kernel items
    for (uint32_t at = _tables->kernel_index[c->state];
         at < _tables->kernel_index[c->state + 1u];
         at++)
    {
        d_parsegen_lr_io_internal_put(&writer,
                                      " [");
        d_parsegen_lr_io_internal_item(&writer,
                                       _tables,
                                       _tables->kernels[at].production,
                                       _tables->kernels[at].dot);
        d_parsegen_lr_io_internal_put(&writer,
                                      "]");
    }

    // a conflict only the tables' lookaheads make is said to be so
    if (!c->own)
    {
        d_parsegen_lr_io_internal_put(
            &writer,
            "; the grammar does not have this conflict: only these "
            "tables' lookaheads make it, and IELR(1) tables do not");
    }

    return writer.needed;
}

/**
 * @brief Dumps one state: its kernel items, its actions, its gotos.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _tables  the tables.
 * @param[in]     _state   the state.
 */
static void
d_parsegen_lr_io_internal_state(
    struct dj_parsegen_internal_lr_writer* _writer,
    const struct dj_parsegen_tables*       _tables,
    uint32_t                               _state
)
{
    d_parsegen_lr_io_internal_put(_writer,
                                  "state %lu\n",
                                  (unsigned long)_state);

    // the state's kernel items
    for (uint32_t at = _tables->kernel_index[_state];
         at < _tables->kernel_index[_state + 1u];
         at++)
    {
        d_parsegen_lr_io_internal_put(_writer,
                                      "    ");
        d_parsegen_lr_io_internal_item(_writer,
                                       _tables,
                                       _tables->kernels[at].production,
                                       _tables->kernels[at].dot);
        d_parsegen_lr_io_internal_put(_writer,
                                      "\n");
    }

    // its actions, by terminal
    for (uint32_t at = _tables->action_index[_state];
         at < _tables->action_index[_state + 1u];
         at++)
    {
        const struct dj_parsegen_action* const action = &_tables->actions[at];

        d_parsegen_lr_io_internal_put(_writer,
                                      "  on ");
        d_parsegen_lr_io_internal_symbol(_writer,
                                         _tables,
                                         action->terminal);

        // each kind with its value; a reduction also with its item
        if (action->kind == (uint16_t)D_PARSEGEN_ACTION_SHIFT)
        {
            d_parsegen_lr_io_internal_put(_writer,
                                          ": shift %lu\n",
                                          (unsigned long)action->value);
        }
        else if (action->kind == (uint16_t)D_PARSEGEN_ACTION_ACCEPT)
        {
            d_parsegen_lr_io_internal_put(_writer,
                                          ": accept %lu\n",
                                          (unsigned long)action->value);
        }
        else
        {
            d_parsegen_lr_io_internal_put(_writer,
                                          ": reduce %lu/%u [",
                                          (unsigned long)action->value,
                                          (unsigned)action->length);
            d_parsegen_lr_io_internal_item(_writer,
                                           _tables,
                                           action->value,
                                           action->length);
            d_parsegen_lr_io_internal_put(_writer,
                                          "]\n");
        }
    }

    // its gotos, by nonterminal
    for (uint32_t at = _tables->goto_index[_state];
         at < _tables->goto_index[_state + 1u];
         at++)
    {
        d_parsegen_lr_io_internal_put(
            _writer,
            "  goto %s: %lu\n",
            d_parsegen_tables_symbol_name(_tables,
                                          _tables->gotos[at].symbol),
            (unsigned long)_tables->gotos[at].state);
    }

    return;
}

/**
 * @brief The name a dump gives a kind of table.
 *
 * @param[in] _kind  the tables' kind.
 * @return The name, as the literature writes it.
 */
static const char*
d_parsegen_lr_io_internal_kind_name(
    uint32_t _kind
)
{
    // each action kind by its name
    switch (_kind)
    {
        case D_PARSEGEN_LR_LALR:
            return "LALR(1)";

        case D_PARSEGEN_LR_SLR:
            return "SLR(1)";

        case D_PARSEGEN_LR_LR0:
            return "LR(0)";

        default:
            return "IELR(1)";
    }
}

/*
d_parsegen_tables_dump
  Walks the states in order through the counting writer: each one's kernel
items, actions and gotos.
*/
size_t
d_parsegen_tables_dump(
    const struct dj_parsegen_tables* _tables,
    char*                            _out,
    size_t                           _size
)
{
    struct dj_parsegen_internal_lr_writer writer = {0};

    d_parsegen_lr_io_internal_begin(&writer,
                                    _out,
                                    _size);

    if (!_tables)
    {
        return 0u;
    }

    d_parsegen_lr_io_internal_put(
        &writer,
        "%s tables: %lu states, %lu productions, %lu conflicts\n",
        d_parsegen_lr_io_internal_kind_name(_tables->kind),
        (unsigned long)_tables->state_count,
        (unsigned long)_tables->production_count,
        (unsigned long)_tables->conflict_count);

    // every state, in order
    for (uint32_t state = 0u; state < _tables->state_count; state++)
    {
        d_parsegen_lr_io_internal_state(&writer,
                                        _tables,
                                        state);
    }

    return writer.needed;
}

// dj_parsegen_internal_lr_bytes
//   struct: a cursor over carried tables, writing or reading.
struct dj_parsegen_internal_lr_bytes
{
    unsigned char* data;
    size_t         size;
    size_t         at;
    int            ok;
};

/**
 * @brief Writes a 32-bit integer, little-endian; with no buffer, only counts
 *        it.
 *
 * @param[in,out] _bytes  the cursor.
 * @param[in]     _value  the integer.
 */
static void
d_parsegen_lr_io_internal_w32(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    uint32_t                              _value
)
{
    // the count pass writes nothing, only counts
    if (_bytes->data != NULL)
    {
        // little-endian, a byte at a time
        for (uint32_t index = 0u; index < 4u; index++)
        {
            _bytes->data[_bytes->at + index] =
                (unsigned char)((_value >> (8u * index)) & 0xFFu);
        }
    }

    _bytes->at += 4u;

    return;
}

/**
 * @brief Writes an array of 32-bit integers.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in]     _values  the integers.
 * @param[in]     _count   how many.
 */
static void
d_parsegen_lr_io_internal_warray(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    const uint32_t*                       _values,
    uint32_t                              _count
)
{
    // each value as four bytes
    for (uint32_t index = 0u; index < _count; index++)
    {
        d_parsegen_lr_io_internal_w32(_bytes,
                                      _values[index]);
    }

    return;
}

/**
 * @brief Writes the magic and the header's fields.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in]     _tables  the tables.
 */
static void
d_parsegen_lr_io_internal_header(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    const struct dj_parsegen_tables*      _tables
)
{
    const uint32_t s = _tables->state_count;

    // the count pass writes nothing, only counts
    if (_bytes->data != NULL)
    {
        memcpy(_bytes->data,
               D_INTERNAL_LR_MAGIC,
               8u);
    }

    _bytes->at = 8u;

    d_parsegen_lr_io_internal_w32(_bytes,
                                  (uint32_t)_tables->grammar_hash);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  (uint32_t)(_tables->grammar_hash >> 32));
    d_parsegen_lr_io_internal_w32(_bytes,
                                  (uint32_t)_tables->key);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  (uint32_t)(_tables->key >> 32));
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->kind);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->terminal_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->symbol_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->production_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  s);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->start_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->conflict_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->undeclared_count);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->names_size);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->flags);
    d_parsegen_lr_io_internal_w32(
        _bytes,
        _tables->production_rhs[_tables->production_count]);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->kernel_index[s]);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->action_index[s]);
    d_parsegen_lr_io_internal_w32(_bytes,
                                  _tables->goto_index[s]);

    return;
}

/**
 * @brief Writes the arrays of the automaton and what follows them: kernels,
 *        actions, gotos, the byte map and the conflicts.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in]     _tables  the tables.
 */
static void
d_parsegen_lr_io_internal_automaton(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    const struct dj_parsegen_tables*      _tables
)
{
    const uint32_t s = _tables->state_count;

    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->kernel_index,
                                     s + 1u);
    d_parsegen_lr_io_internal_warray(
        _bytes,
        (const uint32_t*)(const void*)_tables->kernels,
        2u * _tables->kernel_index[s]);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->action_index,
                                     s + 1u);

    // each action as its terminal, then its kind and length, then its value
    for (uint32_t at = 0u; at < _tables->action_index[s]; at++)
    {
        const struct dj_parsegen_action* const action = &_tables->actions[at];
        const uint32_t                         packed =
            (uint32_t)action->kind | ((uint32_t)action->length << 16);

        d_parsegen_lr_io_internal_w32(_bytes,
                                      action->terminal);
        d_parsegen_lr_io_internal_w32(_bytes,
                                      packed);
        d_parsegen_lr_io_internal_w32(_bytes,
                                      action->value);
    }

    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->goto_index,
                                     s + 1u);
    d_parsegen_lr_io_internal_warray(
        _bytes,
        (const uint32_t*)(const void*)_tables->gotos,
        2u * _tables->goto_index[s]);

    // the byte map, where the tables read bytes
    for (uint32_t at = 0u;
         ( (_tables->bytemap != NULL) &&
           (at < 256u) );
         at++)
    {
        d_parsegen_lr_io_internal_w32(_bytes,
                                      _tables->bytemap[at]);
    }

    d_parsegen_lr_io_internal_warray(
        _bytes,
        (const uint32_t*)(const void*)_tables->conflicts,
        6u * _tables->conflict_count);

    return;
}

/**
 * @brief Writes every array after the header, in the carried form's order.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in]     _tables  the tables.
 */
static void
d_parsegen_lr_io_internal_body(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    const struct dj_parsegen_tables*      _tables
)
{
    const uint32_t S = _tables->symbol_count;
    const uint32_t P = _tables->production_count;
    const uint32_t K = _tables->start_count;

    // the names' bytes, with the count pass writing nothing
    for (uint32_t at = 0u; at < _tables->names_size; at++)
    {
        if (_bytes->data != NULL)
        {
            _bytes->data[_bytes->at] = (unsigned char)_tables->names[at];
        }

        _bytes->at++;
    }

    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->symbol_name,
                                     S);

    // each symbol's flags
    for (uint32_t at = 0u; at < S; at++)
    {
        d_parsegen_lr_io_internal_w32(_bytes,
                                      _tables->symbol_flags[at]);
    }

    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_lhs,
                                     P);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_rhs,
                                     P + 1u);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->rhs,
                                     _tables->production_rhs[P]);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_handle,
                                     P);
    d_parsegen_lr_io_internal_warray(
        _bytes,
        (const uint32_t*)_tables->production_priority,
        P);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_offset,
                                     P);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_length,
                                     P);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->production_source,
                                     P);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->start_symbol,
                                     K);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->start_state,
                                     K);
    d_parsegen_lr_io_internal_warray(_bytes,
                                     _tables->accept_state,
                                     K);
    d_parsegen_lr_io_internal_automaton(_bytes,
                                        _tables);

    return;
}

/**
 * @brief The 64-bit FNV-1a digest of bytes, which closes the carried form.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return The digest.
 */
static uint64_t
d_parsegen_lr_io_internal_digest(
    const unsigned char* _data,
    size_t               _size
)
{
    uint64_t digest = 14695981039346656037ULL;

    // FNV-1a over every byte
    for (size_t at = 0u; at < _size; at++)
    {
        digest ^= (uint64_t)_data[at];
        digest *= 1099511628211ULL;
    }

    return digest;
}

/*
d_parsegen_tables_write
  One pass counts the bytes, the next writes them into one allocation, and the
digest of everything before it closes the form.
*/
int
d_parsegen_tables_write(
    const struct dj_parsegen_tables* _tables,
    struct dj_arena*                 _arena,
    const void**                     _bytes,
    size_t*                          _size
)
{
    if ( (!_tables) ||
         (!_arena)  ||
         (!_bytes)  ||
         (!_size) )
    {
        return -1;
    }

    struct dj_parsegen_internal_lr_bytes bytes = {0};

    // one pass counts, the next writes; the digest follows
    memset(&bytes,
           0,
           sizeof(bytes));
    d_parsegen_lr_io_internal_header(&bytes,
                                     _tables);
    d_parsegen_lr_io_internal_body(&bytes,
                                   _tables);

    bytes.size = bytes.at + 8u;
    bytes.data = (unsigned char*)d_arena_allocate(_arena,
                                                  bytes.size,
                                                  8u);

    // an arena that refused leaves nothing written
    if (!bytes.data)
    {
        return -1;
    }

    d_parsegen_lr_io_internal_header(&bytes,
                                     _tables);
    d_parsegen_lr_io_internal_body(&bytes,
                                   _tables);

    const uint64_t digest = d_parsegen_lr_io_internal_digest(bytes.data,
                                                             bytes.at);

    d_parsegen_lr_io_internal_w32(&bytes,
                                  (uint32_t)digest);
    d_parsegen_lr_io_internal_w32(&bytes,
                                  (uint32_t)(digest >> 32));

    *_bytes = bytes.data;
    *_size  = bytes.size;

    return 0;
}

/**
 * @brief Reads a 32-bit integer, little-endian, refusing to read past the end.
 *
 * @param[in,out] _bytes  the cursor.
 * @return The integer, or 0 once the cursor has failed.
 */
static uint32_t
d_parsegen_lr_io_internal_r32(
    struct dj_parsegen_internal_lr_bytes* _bytes
)
{
    if ( (!_bytes->ok)                         ||
         (_bytes->size - _bytes->at < 4u)      )
    {
        _bytes->ok = 0;

        return 0u;
    }

    uint32_t value = 0u;

    // little-endian, a byte at a time
    for (uint32_t index = 0u; index < 4u; index++)
    {
        value |= (uint32_t)_bytes->data[_bytes->at + index] << (8u * index);
    }

    _bytes->at += 4u;

    return value;
}

/**
 * @brief Reads an array of 32-bit integers into storage drawn from an arena,
 *        each checked to be below a bound.
 *
 * @param[in,out] _bytes  the cursor.
 * @param[in,out] _arena  the arena.
 * @param[in]     _count  how many.
 * @param[in]     _bound  every entry must be below it; 0 checks nothing.
 * @return The array, or NULL when the cursor failed, an entry was out of
 *         bounds, or the arena refused.
 */
static uint32_t*
d_parsegen_lr_io_internal_rarray(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    struct dj_arena*                      _arena,
    uint32_t                              _count,
    uint32_t                              _bound
)
{
    // a count the bytes cannot hold is refused before anything is drawn
    if ( (!_bytes->ok)                                          ||
         ((_bytes->size - _bytes->at) / 4u < (size_t)_count)    )
    {
        _bytes->ok = 0;

        return NULL;
    }

    uint32_t* const values =
        (uint32_t*)d_arena_allocate_array(_arena,
                                          (_count > 0u) ? _count : 1u,
                                          4u,
                                          8u);

    if (!values)
    {
        _bytes->ok = 0;

        return NULL;
    }

    // each value read, and checked against its bound where it has one
    for (uint32_t index = 0u; index < _count; index++)
    {
        values[index] = d_parsegen_lr_io_internal_r32(_bytes);

        if ( (_bound > 0u)                 &&
             (values[index] >= _bound)     )
        {
            _bytes->ok = 0;

            return NULL;
        }
    }

    return values;
}

/**
 * @brief Whether a CSR index starts at 0, never decreases, and ends at a total.
 *
 * @param[in] _index  the index.
 * @param[in] _count  its entries less one.
 * @param[in] _total  what its last entry must be.
 * @return 1 if it is sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_monotone(
    const uint32_t* _index,
    uint32_t        _count,
    uint32_t        _total
)
{
    if ( (!_index)                  ||
         (_index[0] != 0u)          ||
         (_index[_count] != _total) )
    {
        return 0;
    }

    // an index never decreases
    for (uint32_t at = 0u; at < _count; at++)
    {
        if (_index[at] > _index[at + 1u])
        {
            return 0;
        }
    }

    return 1;
}

// dj_parsegen_internal_lr_counts
//   struct: the header's counts, as read.
struct dj_parsegen_internal_lr_counts
{
    uint32_t rhs;
    uint32_t kernels;
    uint32_t actions;
    uint32_t gotos;
};

/**
 * @brief Reads the magic and the header into the tables and counts, checking
 *        the counts against each other.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[out]    _tables  receives the header's fields.
 * @param[out]    _counts  receives the array lengths.
 * @return 1 if the header is sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_header(
    struct dj_parsegen_internal_lr_bytes*  _bytes,
    struct dj_parsegen_tables*             _tables,
    struct dj_parsegen_internal_lr_counts* _counts
)
{
    if ( (_bytes->size < D_INTERNAL_LR_HEADER) ||
         (memcmp(_bytes->data,
                 D_INTERNAL_LR_MAGIC,
                 8u) != 0)                     )
    {
        return 0;
    }

    _bytes->at = 8u;

    const uint32_t hash_low  = d_parsegen_lr_io_internal_r32(_bytes);
    const uint32_t hash_high = d_parsegen_lr_io_internal_r32(_bytes);
    const uint32_t key_low   = d_parsegen_lr_io_internal_r32(_bytes);
    const uint32_t key_high  = d_parsegen_lr_io_internal_r32(_bytes);

    _tables->grammar_hash     = ((uint64_t)hash_high << 32) | hash_low;
    _tables->key              = ((uint64_t)key_high << 32) | key_low;
    _tables->kind             = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->terminal_count   = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->symbol_count     = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->production_count = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->state_count      = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->start_count      = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->conflict_count   = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->undeclared_count = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->names_size       = d_parsegen_lr_io_internal_r32(_bytes);
    _tables->flags            = d_parsegen_lr_io_internal_r32(_bytes);
    _counts->rhs              = d_parsegen_lr_io_internal_r32(_bytes);
    _counts->kernels          = d_parsegen_lr_io_internal_r32(_bytes);
    _counts->actions          = d_parsegen_lr_io_internal_r32(_bytes);
    _counts->gotos            = d_parsegen_lr_io_internal_r32(_bytes);

    // every count must leave room for what it implies, and none may wrap
    return ( (_bytes->ok)                                                 &&
             (_tables->kind <= D_PARSEGEN_LR_LR0)                         &&
             (_tables->terminal_count >= 1u)                              &&
             (_tables->symbol_count > _tables->terminal_count)            &&
             (_tables->symbol_count < 0x10000000u)                        &&
             (_tables->start_count >= 1u)                                 &&
             (_tables->production_count >= _tables->start_count)          &&
             (_tables->production_count < 0x10000000u)                    &&
             (_tables->state_count >= _tables->start_count)               &&
             (_tables->state_count < 0x10000000u)                         &&
             (_tables->undeclared_count <= _tables->conflict_count)       &&
             (_tables->conflict_count < 0x10000000u)                      &&
             (_tables->names_size >= 1u)                                  &&
             ((size_t)_tables->names_size <= _bytes->size - _bytes->at)   &&
             ((_tables->flags & ~(uint32_t)D_PARSEGEN_TABLES_BYTES) == 0u) )
           ? 1
           : 0;
}

/**
 * @brief Reads the names and the symbols, checking each name lies inside them.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in,out] _arena   the arena.
 * @param[in,out] _tables  the tables being read.
 * @return 1 if they are sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_symbols(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    struct dj_arena*                      _arena,
    struct dj_parsegen_tables*            _tables
)
{
    char* const    names = (char*)d_arena_allocate(_arena,
                                                   _tables->names_size,
                                                   8u);
    uint8_t* const flags = (uint8_t*)d_arena_allocate(_arena,
                                                      _tables->symbol_count,
                                                      8u);

    if ( (!names) ||
         (!flags) )
    {
        return 0;
    }

    memcpy(names,
           _bytes->data + _bytes->at,
           _tables->names_size);
    _bytes->at += _tables->names_size;

    // the last name ends the buffer, so every offset inside it ends too
    if (names[_tables->names_size - 1u] != '\0')
    {
        return 0;
    }

    _tables->names       = names;
    _tables->symbol_name =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         _tables->symbol_count,
                                         _tables->names_size);

    // each symbol's flags, which use three bits
    for (uint32_t at = 0u; at < _tables->symbol_count; at++)
    {
        const uint32_t value = d_parsegen_lr_io_internal_r32(_bytes);

        if (value > 0x07u)
        {
            return 0;
        }

        flags[at] = (uint8_t)value;
    }

    _tables->symbol_flags = flags;

    return ( (_bytes->ok) &&
             (_tables->symbol_name != NULL) ) ? 1 : 0;
}

/**
 * @brief Reads the productions, checking every symbol and offset.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in,out] _arena   the arena.
 * @param[in,out] _tables  the tables being read.
 * @param[in]     _counts  the header's counts.
 * @return 1 if they are sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_productions(
    struct dj_parsegen_internal_lr_bytes*        _bytes,
    struct dj_arena*                             _arena,
    struct dj_parsegen_tables*                   _tables,
    const struct dj_parsegen_internal_lr_counts* _counts
)
{
    const uint32_t  P   = _tables->production_count;
    uint32_t* const lhs =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         P,
                                         _tables->symbol_count);

    _tables->production_lhs      = lhs;
    _tables->production_rhs      =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         P + 1u,
                                         _counts->rhs + 1u);
    _tables->rhs                 =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         _counts->rhs,
                                         _tables->symbol_count);
    _tables->production_handle   = d_parsegen_lr_io_internal_rarray(_bytes,
                                                                    _arena,
                                                                    P,
                                                                    0u);
    _tables->production_priority = (const int32_t*)
                                   d_parsegen_lr_io_internal_rarray(_bytes,
                                                                    _arena,
                                                                    P,
                                                                    0u);
    _tables->production_offset   = d_parsegen_lr_io_internal_rarray(_bytes,
                                                                    _arena,
                                                                    P,
                                                                    0u);
    _tables->production_length   = d_parsegen_lr_io_internal_rarray(_bytes,
                                                                    _arena,
                                                                    P,
                                                                    0u);
    _tables->production_source   =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         P,
                                         _tables->names_size);

    if ( (!_bytes->ok)                                                  ||
         (!d_parsegen_lr_io_internal_monotone(_tables->production_rhs,
                                              P,
                                              _counts->rhs))            )
    {
        return 0;
    }

    // a left-hand side is a nonterminal; $accept's are the starts'
    for (uint32_t p = 0u; p < P; p++)
    {
        if ( (lhs[p] < _tables->terminal_count)                       ||
             ( (p < _tables->start_count) !=
               (lhs[p] == _tables->terminal_count) )                  )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Reads every state's actions, checking each against the tables' counts.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in,out] _arena   the arena.
 * @param[in,out] _tables  the tables being read.
 * @param[in]     _count   how many actions.
 * @return 1 if they are sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_actions(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    struct dj_arena*                      _arena,
    struct dj_parsegen_tables*            _tables,
    uint32_t                              _count
)
{
    struct dj_parsegen_action* const actions = (struct dj_parsegen_action*)
        d_arena_allocate_array(_arena,
                               (_count > 0u) ? _count : 1u,
                               sizeof(struct dj_parsegen_action),
                               8u);

    if ( (!actions)                                                   ||
         ((_bytes->size - _bytes->at) / 12u < (size_t)_count)         )
    {
        return 0;
    }

    // each action read and checked: its terminal, kind and value in range
    for (uint32_t at = 0u; at < _count; at++)
    {
        const uint32_t terminal = d_parsegen_lr_io_internal_r32(_bytes);
        const uint32_t packed   = d_parsegen_lr_io_internal_r32(_bytes);
        const uint32_t value    = d_parsegen_lr_io_internal_r32(_bytes);
        const uint32_t kind     = packed & 0xFFFFu;
        const uint32_t length   = packed >> 16;

        if ( (terminal >= _tables->terminal_count)                        ||
             (kind > (uint32_t)D_PARSEGEN_ACTION_ACCEPT)                  ||
             ( (kind == (uint32_t)D_PARSEGEN_ACTION_SHIFT) &&
               (value >= _tables->state_count) )                          ||
             ( (kind == (uint32_t)D_PARSEGEN_ACTION_ACCEPT) &&
               (value >= _tables->start_count) )                          ||
             ( (kind == (uint32_t)D_PARSEGEN_ACTION_REDUCE) &&
               ( (value >= _tables->production_count) ||
                 (length > d_parsegen_tables_rhs_length(_tables,
                                                        value)) ) )       )
        {
            return 0;
        }

        actions[at].terminal = terminal;
        actions[at].kind     = (uint16_t)kind;
        actions[at].length   = (uint16_t)length;
        actions[at].value    = value;
    }

    _tables->actions = actions;

    return _bytes->ok;
}

/**
 * @brief Reads the starts, kernels, actions and gotos, checking every index.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in,out] _arena   the arena.
 * @param[in,out] _tables  the tables being read.
 * @param[in]     _counts  the header's counts.
 * @return 1 if they are sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_states(
    struct dj_parsegen_internal_lr_bytes*        _bytes,
    struct dj_arena*                             _arena,
    struct dj_parsegen_tables*                   _tables,
    const struct dj_parsegen_internal_lr_counts* _counts
)
{
    const uint32_t s = _tables->state_count;
    const uint32_t K = _tables->start_count;

    _tables->start_symbol =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         K,
                                         _tables->symbol_count);
    _tables->start_state  = d_parsegen_lr_io_internal_rarray(_bytes,
                                                             _arena,
                                                             K,
                                                             s);
    _tables->accept_state = d_parsegen_lr_io_internal_rarray(_bytes,
                                                             _arena,
                                                             K,
                                                             s);
    _tables->kernel_index =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         s + 1u,
                                         _counts->kernels + 1u);

    const uint32_t* const items =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         2u * _counts->kernels,
                                         0u);

    _tables->kernels      = (const struct dj_parsegen_item*)
                            (const void*)items;
    _tables->action_index =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         s + 1u,
                                         _counts->actions + 1u);

    if ( (!_bytes->ok)                                                     ||
         (_counts->kernels > 0x7FFFFFFFu)                                  ||
         (!d_parsegen_lr_io_internal_monotone(_tables->kernel_index,
                                              s,
                                              _counts->kernels))           ||
         (!d_parsegen_lr_io_internal_monotone(_tables->action_index,
                                              s,
                                              _counts->actions))           ||
         (!d_parsegen_lr_io_internal_read_actions(_bytes,
                                                  _arena,
                                                  _tables,
                                                  _counts->actions))       )
    {
        return 0;
    }

    // each kernel item: a production of the tables, a dot within it
    for (uint32_t at = 0u; at < _counts->kernels; at++)
    {
        if ( (items[2u * at] >= _tables->production_count)  ||
             (items[(2u * at) + 1u] >
              d_parsegen_tables_rhs_length(_tables,
                                           items[2u * at])) )
        {
            return 0;
        }
    }

    _tables->goto_index = d_parsegen_lr_io_internal_rarray(_bytes,
                                                           _arena,
                                                           s + 1u,
                                                           _counts->gotos + 1u);

    const uint32_t* const gotos =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         2u * _counts->gotos,
                                         0u);

    _tables->gotos = (const struct dj_parsegen_goto*)(const void*)gotos;

    if ( (!_bytes->ok)                                                     ||
         (_counts->gotos > 0x7FFFFFFFu)                                    ||
         (!d_parsegen_lr_io_internal_monotone(_tables->goto_index,
                                              s,
                                              _counts->gotos))             )
    {
        return 0;
    }

    // each goto: a nonterminal, and a state of the tables
    for (uint32_t at = 0u; at < _counts->gotos; at++)
    {
        if ( (gotos[2u * at] < _tables->terminal_count)       ||
             (gotos[2u * at] >= _tables->symbol_count)        ||
             (gotos[(2u * at) + 1u] >= s)                     )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Reads the bytemap, when the tables have one, and the conflicts.
 *
 * @param[in,out] _bytes   the cursor.
 * @param[in,out] _arena   the arena.
 * @param[in,out] _tables  the tables being read.
 * @return 1 if they are sound; 0 otherwise.
 */
static int
d_parsegen_lr_io_internal_read_rest(
    struct dj_parsegen_internal_lr_bytes* _bytes,
    struct dj_arena*                      _arena,
    struct dj_parsegen_tables*            _tables
)
{
    // tables over bytes carry the byte map
    if ((_tables->flags & D_PARSEGEN_TABLES_BYTES) != 0u)
    {
        uint16_t* const map = (uint16_t*)d_arena_allocate_array(_arena,
                                                                256u,
                                                                2u,
                                                                8u);

        if (!map)
        {
            return 0;
        }

        // each byte's terminal, or none
        for (uint32_t at = 0u; at < 256u; at++)
        {
            const uint32_t value = d_parsegen_lr_io_internal_r32(_bytes);

            if ( (value != 0xFFFFu)                       &&
                 (value >= _tables->terminal_count)       )
            {
                return 0;
            }

            map[at] = (uint16_t)value;
        }

        _tables->bytemap = map;
    }

    const uint32_t* const raw =
        d_parsegen_lr_io_internal_rarray(_bytes,
                                         _arena,
                                         6u * _tables->conflict_count,
                                         0u);

    if (!raw)
    {
        return 0;
    }

    // each conflict: its state, terminal and productions in range
    for (uint32_t at = 0u; at < _tables->conflict_count; at++)
    {
        const uint32_t* const c = &raw[6u * at];

        if ( (c[0] >= _tables->state_count)                             ||
             (c[1] >= _tables->terminal_count)                          ||
             (c[2] >= _tables->production_count)                        ||
             ( (c[3] != D_PARSEGEN_LR_NONE) &&
               (c[3] >= _tables->production_count) )                    ||
             (c[5] > 1u)                                                )
        {
            return 0;
        }
    }

    _tables->conflicts = (const struct dj_parsegen_conflict*)
                         (const void*)raw;

    return ( (_bytes->ok) &&
             (_bytes->at == _bytes->size) ) ? 1 : 0;
}

/*
d_parsegen_tables_read
  The digest first, so damaged bytes are refused before a field is read; then
the header and its counts, the symbols, the productions, the states and the
rest, in that order, every index checked against the count it indexes; then the
key. Any failure is one report, BAD_TABLES.
*/
int
d_parsegen_tables_read(
    const void*                       _bytes,
    size_t                            _size,
    uint64_t                          _key,
    struct dj_arena*                  _arena,
    const struct dj_parsegen_tables** _tables,
    struct dj_parse_diag_sink*        _diag
)
{
    struct dj_parsegen_internal_lr_bytes  bytes  = {0};
    struct dj_parsegen_internal_lr_counts counts = {0};
    struct dj_parsegen_tables* const      tables =
        (_arena != NULL)
        ? (struct dj_parsegen_tables*)d_arena_allocate(
              _arena,
              sizeof(struct dj_parsegen_tables),
              8u)
        : NULL;

    if ( (!_bytes)  ||
         (!_tables) ||
         (!tables) )
    {
        return -1;
    }

    memset(tables,
           0,
           sizeof(*tables));

    bytes.data = (unsigned char*)(uintptr_t)_bytes;
    bytes.size = (_size >= 8u) ? _size - 8u : 0u;
    bytes.at   = 0u;
    bytes.ok   = (_size >= 8u) ? 1 : 0;
    *_tables   = NULL;

    // the digest first: damaged bytes are refused before a field is read
    if (bytes.ok)
    {
        const unsigned char* const tail  = bytes.data + bytes.size;
        uint64_t                   given = 0u;

        // the digest stored last, little-endian
        for (uint32_t at = 8u; at-- > 0u; )
        {
            given = (given << 8) | (uint64_t)tail[at];
        }

        bytes.ok = (given == d_parsegen_lr_io_internal_digest(bytes.data,
                                                              bytes.size));
    }

    // the header, then every array in order, each checked as read
    if ( (!bytes.ok)                                            ||
         (!d_parsegen_lr_io_internal_read_header(&bytes,
                                                 tables,
                                                 &counts))      ||
         (!d_parsegen_lr_io_internal_read_symbols(&bytes,
                                                  _arena,
                                                  tables))      ||
         (!d_parsegen_lr_io_internal_read_productions(&bytes,
                                                      _arena,
                                                      tables,
                                                      &counts)) ||
         (!d_parsegen_lr_io_internal_read_states(&bytes,
                                                 _arena,
                                                 tables,
                                                 &counts))      ||
         (!d_parsegen_lr_io_internal_read_rest(&bytes,
                                               _arena,
                                               tables))         )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_BAD_TABLES,
                                d_parse_span_unknown(),
                                "the bytes are not sound tables");

        return -1;
    }

    // tables made under another key are refused
    if ( (_key != 0u)           &&
         (tables->key != _key)  )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_STALE_TABLES,
                                d_parse_span_unknown(),
                                "the tables were made for another grammar "
                                "or other options");

        return -1;
    }

    *_tables = tables;

    return 0;
}
