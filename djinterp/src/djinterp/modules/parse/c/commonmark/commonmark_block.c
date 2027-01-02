/*******************************************************************************
* djinterp [parse.commonmark]                                 commonmark_block.c
*
* The CommonMark reader's first phase: a source read line by line into
* blocks, as the specification's appendix describes it.
*   EACH LINE. First the open blocks it continues are matched, from the
* document down: a block quote by its >, an item by its indentation, a code
* block, an HTML block or a paragraph as each continues. Then new blocks may
* start where the last match left off, each inside the one before: a block
* quote, a heading, a fence, an HTML block, a setext underline, a thematic
* break, a list item, an indented code block. Then what is left of the line
* is added to the block it belongs to: a paragraph's lazy continuation, a
* leaf's next line, or a new paragraph; the open blocks it did not match are
* closed first.
*   COLUMNS. Indentation is counted in columns, a tab to the next stop of four;
* a tab only partly taken by indentation leaves the rest as spaces before the
* content.
*   CLOSING A BLOCK. A leaf's text is put together from its lines; a
* paragraph's leading reference definitions are kept and taken out of it,
* and a paragraph of nothing else goes; a fenced code block's first line is
* its info string; an indented one loses its trailing blank lines; a list is
* tight unless a blank line stands between its items or their blocks.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark_block.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./commonmark_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset


//==============================================================================
// 1.  THE PARSER
//==============================================================================

// dj_internal_cm_parser_state
//   struct: the first phase's state: the document and the block lines go to,
// and the line read now, with where in it the last match left off.
struct dj_internal_cm_parser_state
{
    struct dj_parse_commonmark_reader* reader;
    struct dj_internal_cm_block*       root;
    struct dj_internal_cm_block*       current;
    const char*                        line;     // the line's first byte
    uint32_t                           start;    // its first byte's offset
    uint32_t                           head;     // where its line begins
    uint32_t                           length;   // its bytes, ending excluded
    uint32_t                           eol;      // its ending's bytes
    uint32_t                           number;   // the line, from 1
    uint32_t                           offset;
    uint32_t                           column;
    uint32_t                           first_nonspace;
    uint32_t                           first_nonspace_column;
    uint32_t                           indent;
    bool                               blank;
    bool                               partial_tab;
    bool                               failed;
};

// dj_internal_cm_list_data
//   struct: what a list marker says: its kind, its bullet or delimiter, its
// first number, and the columns its content stands at.
struct dj_internal_cm_list_data
{
    uint32_t start;
    uint32_t marker_offset;
    uint32_t padding;
    uint8_t  ordered;
    uint8_t  marker;
};

/**
 * @brief The byte at a place in the line: the line's end reads as a line
 *        feed, and past it as 0.
 *
 * @param[in] _p  the parser.
 * @param[in] _i  the place.
 * @return the byte.
 */
static
int
d_internal_cm_peek(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _i
)
{
    // within the line; past it, its end reads as a line feed
    if (_i < _p->length)
    {
        return (unsigned char)_p->line[_i];
    }

    return (_i == _p->length) ? '\n' : 0;
}

/**
 * @brief Whether a byte is a space or a tab.
 *
 * @param[in] _c  the byte.
 * @return true where it is.
 */
static
bool
d_internal_cm_is_space_or_tab(
    int _c
)
{
    return ( (_c == ' ') ||
             (_c == '\t') );
}

/**
 * @brief Finds the line's first character that is not a space or a tab,
 *        from where the last match left off, and the indentation to it.
 *
 * @param[in,out] _p  the parser.
 */
static
void
d_internal_cm_find_first_nonspace(
    struct dj_internal_cm_parser_state* _p
)
{
    uint32_t to_tab = D_INTERNAL_CM_TAB_STOP -
                      (_p->column % D_INTERNAL_CM_TAB_STOP);
    int      c = 0;

    // found afresh only once the offset has passed the last one found
    if (_p->first_nonspace <= _p->offset)
    {
        _p->first_nonspace        = _p->offset;
        _p->first_nonspace_column = _p->column;

        // each space or tab after the offset
        for (;;)
        {
            c = d_internal_cm_peek(_p,
                                   _p->first_nonspace);

            // a space: one column, to the next tab stop
            if (c == ' ')
            {
                _p->first_nonspace        += 1u;
                _p->first_nonspace_column += 1u;
                to_tab -= 1u;

                // a tab stop reached
                if (to_tab == 0u)
                {
                    to_tab = D_INTERNAL_CM_TAB_STOP;
                }
            }
            else if (c == '\t')
            {
                _p->first_nonspace        += 1u;
                _p->first_nonspace_column += to_tab;
                to_tab = D_INTERNAL_CM_TAB_STOP;
            }
            else
            {
                break;
            }
        }
    }

    _p->indent = _p->first_nonspace_column - _p->column;
    c          = d_internal_cm_peek(_p,
                                    _p->first_nonspace);
    _p->blank  = ( (c == '\n') ||
                   (c == '\r') );

    return;
}

/**
 * @brief Moves the offset on by characters, or by columns where a tab may be
 *        taken only in part.
 *
 * @param[in,out] _p        the parser.
 * @param[in]     _count    how far.
 * @param[in]     _columns  true to count columns; false, characters.
 */
static
void
d_internal_cm_advance(
    struct dj_internal_cm_parser_state* _p,
    uint32_t                            _count,
    bool                                _columns
)
{
    uint32_t to_tab = 0u;
    uint32_t step   = 0u;
    int      c      = 0;

    // by columns or characters, to the line's end
    while ( (_count > 0u)                                  &&
            ( (c = d_internal_cm_peek(_p,
                                      _p->offset)) != 0 )  &&
            (_p->offset < _p->length) )
    {
        // a tab: to its stop, or the part of it the count reaches
        if (c == '\t')
        {
            to_tab = D_INTERNAL_CM_TAB_STOP -
                     (_p->column % D_INTERNAL_CM_TAB_STOP);

            // columns: a tab may be taken only in part
            if (_columns)
            {
                _p->partial_tab = (to_tab > _count);
                step            = (to_tab < _count) ? to_tab : _count;
                _p->column     += step;
                _p->offset     += _p->partial_tab ? 0u : 1u;
                _count         -= step;
            }
            else
            {
                _p->partial_tab = false;
                _p->column     += to_tab;
                _p->offset     += 1u;
                _count         -= 1u;
            }
        }
        else
        {
            _p->partial_tab = false;
            _p->offset     += 1u;
            _p->column     += 1u;
            _count         -= 1u;
        }
    }

    return;
}

/**
 * @brief Whether a block may hold another of a kind.
 *
 * @param[in] _parent  the block's kind.
 * @param[in] _child   the other's.
 * @return true for an item in a list, and any block but an item in the
 *         document, a block quote or an item.
 */
static
bool
d_internal_cm_can_contain(
    uint8_t _parent,
    uint8_t _child
)
{
    // which blocks each block may hold
    switch (_parent)
    {
        case D_PARSE_COMMONMARK_NODE_DOCUMENT:
        case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
        case D_PARSE_COMMONMARK_NODE_ITEM:
            return (_child != (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM);
        case D_PARSE_COMMONMARK_NODE_LIST:
            return (_child == (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM);
        default:
            return false;
    }
}

/**
 * @brief Whether a block takes lines of text: a paragraph, a heading, a code
 *        block.
 *
 * @param[in] _type  its kind.
 * @return true where it does.
 */
static
bool
d_internal_cm_accepts_lines(
    uint8_t _type
)
{
    return ( (_type == (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH)  ||
             (_type == (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING)    ||
             (_type == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK) );
}

// forward declarations
/**
 * @brief Closes a block, as its kind asks.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _block  the block to close.
 * @return its parent, or the block itself where it has none (the document).
 *
 * A paragraph's text is put together from its lines and its link reference
 * definitions taken out, so a paragraph of definitions alone leaves the tree;
 * an ATX heading, a code block and an HTML block put their text together; a
 * list learns whether it is tight.  The block's lines are let go after.
 */
static
struct dj_internal_cm_block*
d_internal_cm_finalize(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block
);

/**
 * @brief Opens a block as the last child of the nearest block that may hold
 *        it, closing those that may not.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _parent  the block it would go in.
 * @param[in]     _type    its kind.
 * @param[in]     _at      where it begins in the line.
 * @return the block; NULL where a limit stopped the parser.
 */
static
struct dj_internal_cm_block*
d_internal_cm_add_child(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _parent,
    uint8_t                             _type,
    uint32_t                            _at
)
{
    // close what cannot hold it, up to what can
    while (!d_internal_cm_can_contain(_parent->type,
                                      _type))
    {
        _parent = d_internal_cm_finalize(_p,
                                         _parent);
    }

    struct dj_internal_cm_block* const block =
        (struct dj_internal_cm_block*)d_internal_cm_take(
            _p->reader,
            (uint32_t)sizeof(struct dj_internal_cm_block),
            "blocks");

    // the storage is full
    if (block == NULL)
    {
        _p->failed = true;

        return NULL;
    }

    block->type       = _type;
    block->open       = 1u;
    block->parent     = _parent;
    block->prev       = _parent->last;
    block->depth      = _parent->depth + 1u;
    block->offset     = _p->start + _at;
    block->end        = _p->start + _p->length;
    block->line       = _p->number;
    block->line_start = _p->head;

    // after its parent's last child, or as its first
    if (_parent->last != NULL)
    {
        _parent->last->next = block;
    }
    else
    {
        _parent->first = block;
    }

    _parent->last = block;

    // a block past the nesting limit stops the parser
    if (block->depth + 1u > _p->reader->depth_max)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_unsigned("limit",
                                       (unsigned long)_p->reader->depth_max);

        d_internal_cm_report(_p->reader,
                             (int)D_PARSE_SEVERITY_FATAL,
                             (uint16_t)D_PARSE_COMMONMARK_DIAG_TOO_DEEP,
                             d_internal_cm_span(_p->reader,
                                                block->offset,
                                                1u,
                                                _p->head,
                                                _p->number),
                             &fact);
        _p->reader->state = (uint8_t)D_INTERNAL_CM_FAILED;
        _p->failed        = true;

        return NULL;
    }

    return block;
}

/**
 * @brief Adds what is left of the line, from the offset, to a leaf.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _block  the leaf.
 * @param[in]     _end    where its content ends in the line.
 */
static
void
d_internal_cm_add_line(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block,
    uint32_t                            _end
)
{
    struct dj_internal_cm_line* line = NULL;
    uint32_t                    from = _p->offset;

    line =
        (struct dj_internal_cm_line*)d_internal_cm_take(_p->reader,
                                                        (uint32_t)sizeof(*line),
                                                        "lines");

    // the storage is full
    if (line == NULL)
    {
        _p->failed = true;

        return;
    }

    // a tab taken in part leaves its other columns as spaces
    if (_p->partial_tab)
    {
        from        += 1u;
        line->spaces = D_INTERNAL_CM_TAB_STOP -
                       (_p->column % D_INTERNAL_CM_TAB_STOP);
    }

    // nothing of the line left to add
    if (from > _end)
    {
        from = _end;
    }

    line->offset = _p->start + from;
    line->length = _end - from;
    line->eol    = _p->eol;
    line->start  = _p->head;
    line->number = _p->number;

    // after the block's last line, or as its first
    if (_block->tail != NULL)
    {
        _block->tail->next = line;
    }
    else
    {
        _block->lines = line;
    }

    _block->tail = line;

    return;
}


//==============================================================================
// 2.  A LEAF'S TEXT
//==============================================================================

/**
 * @brief Appends a piece to a text being put together, and its map's entry.
 *
 * @param[in,out] _text    the text.
 * @param[in,out] _size    its bytes so far.
 * @param[in,out] _segs    the map.
 * @param[in,out] _count   its entries so far.
 * @param[in]     _bytes   the piece.
 * @param[in]     _n       its bytes.
 * @param[in]     _line    the line it is part of.
 * @param[in]     _offset  the source it stands for.
 * @param[in]     _length  that source's bytes.
 */
static
void
d_internal_cm_put_piece(
    char*                             _text,
    uint32_t*                         _size,
    struct dj_internal_cm_seg*        _segs,
    uint32_t*                         _count,
    const char*                       _bytes,
    uint32_t                          _n,
    const struct dj_internal_cm_line* _line,
    uint32_t                          _offset,
    uint32_t                          _length
)
{
    struct dj_internal_cm_seg* seg = &_segs[*_count];

    // a run of the source's own bytes joins the piece before it
    if ( (*_count > 0u)                                &&
         (seg[-1].size == seg[-1].length)              &&
         (_n == _length)                               &&
         (seg[-1].offset + seg[-1].length == _offset)  &&
         (seg[-1].number == _line->number) )
    {
        seg -= 1;
    }
    else
    {
        seg->text   = *_size;
        seg->size   = 0u;
        seg->offset = _offset;
        seg->length = 0u;
        seg->start  = _line->start;
        seg->number = _line->number;
        *_count    += 1u;
    }

    memcpy(_text + *_size,
           _bytes,
           (size_t)_n);
    *_size      += _n;
    seg->size   += _n;
    seg->length += _length;

    return;
}

/**
 * @brief Puts one line into a text being put together: its spaces, its bytes
 *        with U+FFFD for each that cannot be read, and a line feed.
 *
 * @param[in]     _source  the source's bytes.
 * @param[in]     _line    the line.
 * @param[in,out] _text    the text.
 * @param[in,out] _size    its bytes so far.
 * @param[in,out] _segs    the map.
 * @param[in,out] _count   its entries so far.
 */
static
void
d_internal_cm_put_line(
    const char*                       _source,
    const struct dj_internal_cm_line* _line,
    char*                             _text,
    uint32_t*                         _size,
    struct dj_internal_cm_seg*        _segs,
    uint32_t*                         _count
)
{
    static const char dj_internal_cm_fffd[] = "\xEF\xBF\xBD";

    uint32_t i    = 0u;
    uint32_t n    = 0u;
    uint32_t run  = 0u;
    uint32_t code = 0u;

    // the spaces a partly taken tab left
    for (i = 0u; i < _line->spaces; ++i)
    {
        d_internal_cm_put_piece(_text,
                                _size,
                                _segs,
                                _count,
                                " ",
                                1u,
                                _line,
                                _line->offset,
                                0u);
    }

    // the bytes, in runs that are UTF-8, each other byte U+FFFD
    for (i = 0u; i < _line->length; i += n)
    {
        n = d_internal_cm_utf8(_source + _line->offset + i,
                               _line->length - i,
                               &code);

        // a byte that is no UTF-8, or U+0000, as U+FFFD
        if ( (n == 0u) ||
             (code == 0u) )
        {
            n = 1u;
            d_internal_cm_put_piece(_text,
                                    _size,
                                    _segs,
                                    _count,
                                    dj_internal_cm_fffd,
                                    3u,
                                    _line,
                                    _line->offset + i,
                                    1u);
            continue;
        }

        // the run of valid UTF-8 that follows
        for (run = n; i + run < _line->length; run += n)
        {
            n = d_internal_cm_utf8(_source + _line->offset + i + run,
                                   _line->length - i - run,
                                   &code);

            // its end: a byte that is no UTF-8, or U+0000
            if ( (n == 0u) ||
                 (code == 0u) )
            {
                break;
            }
        }

        d_internal_cm_put_piece(_text,
                                _size,
                                _segs,
                                _count,
                                _source + _line->offset + i,
                                run,
                                _line,
                                _line->offset + i,
                                run);
        n = run;
    }

    d_internal_cm_put_piece(_text,
                            _size,
                            _segs,
                            _count,
                            "\n",
                            1u,
                            _line,
                            _line->offset + _line->length,
                            _line->eol);

    return;
}

/**
 * @brief Puts a leaf's text together from its lines, from a line on, with
 *        its map.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _block  the leaf.
 * @param[in]     _first  the first line to put in.
 * @return true; false where no storage is left.
 */
static
bool
d_internal_cm_assemble(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block,
    const struct dj_internal_cm_line*   _first
)
{
    const struct dj_internal_cm_line* line   = NULL;
    uint32_t                          bytes  = 1u;
    uint32_t                          pieces = 0u;

    // room for the worst: each byte U+FFFD, each a piece of its own
    for (line = _first; line != NULL; line = line->next)
    {
        bytes  += line->spaces + (line->length * 3u) + 1u;
        pieces += line->spaces + line->length + 1u;
    }

    _block->text = (char*)d_internal_cm_take(_p->reader,
                                             bytes,
                                             "text");
    _block->segs = (struct dj_internal_cm_seg*)d_internal_cm_take(
                       _p->reader,
                       pieces * (uint32_t)sizeof(struct dj_internal_cm_seg),
                       "text");
    _block->size      = 0u;
    _block->seg_count = 0u;

    // the text and its map, room for both
    if ( (_block->text == NULL) ||
         (_block->segs == NULL) )
    {
        _p->failed = true;

        return false;
    }

    // each line's bytes, its line feed after it
    for (line = _first; line != NULL; line = line->next)
    {
        d_internal_cm_put_line(_p->reader->source->text,
                               line,
                               _block->text,
                               &_block->size,
                               _block->segs,
                               &_block->seg_count);
    }

    _block->text[_block->size] = '\0';

    return true;
}


//==============================================================================
// 3.  CLOSING BLOCKS
//==============================================================================

/**
 * @brief Takes a paragraph's leading reference definitions out of its text,
 *        keeping each.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _block  the paragraph, its text put together.
 * @return true where text is left that is not blank.
 */
static
bool
d_internal_cm_resolve_references(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block
)
{
    uint32_t used = 0u;
    uint32_t n    = 0u;
    uint32_t k    = 0u;
    uint32_t i    = 0u;

    // one definition after another, while one stands at the start
    while ( (used < _block->size)        &&
            (_block->text[used] == '[')  &&
            ( (n = d_internal_cm_read_reference(_p->reader,
                                                _block->text + used,
                                                _block->size - used))
              != 0u ) )
    {
        used += n;
    }

    // the storage failed
    if (_p->reader->state == (uint8_t)D_INTERNAL_CM_FAILED)
    {
        _p->failed = true;
    }

    // the text and its map, from what is left
    if (used > 0u)
    {
        // the pieces the definitions used up
        for (k = 0u;
             ( (k < _block->seg_count) &&
               (_block->segs[k].text < used) );
             ++k)
        {
        }

        _block->segs      += k;
        _block->seg_count -= k;
        _block->text      += used;
        _block->size      -= used;

        // the rest move to the front
        for (i = 0u; i < _block->seg_count; ++i)
        {
            _block->segs[i].text -= used;
        }

        // the paragraph now begins where its text does
        if (_block->seg_count > 0u)
        {
            _block->offset     = _block->segs[0].offset;
            _block->line       = _block->segs[0].number;
            _block->line_start = _block->segs[0].start;
        }
    }

    // whether anything is left but whitespace
    for (i = 0u; i < _block->size; ++i)
    {
        // a character that is not whitespace
        if ( (_block->text[i] != ' ')   &&
             (_block->text[i] != '\t')  &&
             (_block->text[i] != '\n') )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Takes a block out of its parent: a paragraph that held only
 *        reference definitions.
 *
 * @param[in,out] _block  the block.
 */
static
void
d_internal_cm_unlink(
    struct dj_internal_cm_block* _block
)
{
    // its previous sibling, or its parent's first child
    if (_block->prev != NULL)
    {
        _block->prev->next = _block->next;
    }
    else
    {
        _block->parent->first = _block->next;
    }

    // its next sibling, or its parent's last child
    if (_block->next != NULL)
    {
        _block->next->prev = _block->prev;
    }
    else
    {
        _block->parent->last = _block->prev;
    }

    return;
}

/**
 * @brief Closes a code block: a fenced one's first line its info string,
 *        decoded and trimmed; an indented one without its trailing blank
 *        lines.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _block  the code block.
 */
static
void
d_internal_cm_finalize_code(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block
)
{
    const struct dj_internal_cm_line* first = _block->lines;
    struct dj_internal_cm_line*       keep  = NULL;
    struct dj_internal_cm_text        info  = {0};
    const char*                       text  = _p->reader->source->text;
    uint32_t                          a     = 0u;
    uint32_t                          b     = 0u;
    uint32_t                          i     = 0u;

    // fenced: its first line the info string; indented: its trailing blank
    // lines dropped
    if ((_block->flags & D_PARSE_COMMONMARK_FLAG_FENCED) != 0u)
    {
        // the info string: the first line, trimmed, then decoded
        if (first != NULL)
        {
            a = first->offset;
            b = first->offset + first->length;

            // the info string's leading whitespace left out
            while ( (a < b) &&
                    (d_internal_cm_is_space_or_tab(text[a])) )
            {
                a += 1u;
            }

            // and its trailing whitespace
            while ( (b > a) &&
                    (d_internal_cm_is_space_or_tab(text[b - 1u])) )
            {
                b -= 1u;
            }

            (void)d_internal_cm_unescape(_p->reader,
                                         text + a,
                                         b - a,
                                         &info);
            _block->info      = d_internal_cm_copy(_p->reader,
                                                   info.data,
                                                   info.size);
            _block->info_size = info.size;
            first             = first->next;
        }

        (void)d_internal_cm_assemble(_p,
                                     _block,
                                     first);

        return;
    }

    // an indented block ends at its last line that is not blank
    for (struct dj_internal_cm_line* line = _block->lines;
         line != NULL;
         line = line->next)
    {
        // whether the line has anything but spaces and tabs
        for (i = 0u; i < line->length; ++i)
        {
            // a character that is not a space or a tab
            if (!d_internal_cm_is_space_or_tab(text[line->offset + i]))
            {
                keep = line;
                break;
            }
        }
    }

    // its span ends with that line, its trailing blank ones left out
    if (keep != NULL)
    {
        keep->next  = NULL;
        _block->end = keep->offset + keep->length;
    }

    (void)d_internal_cm_assemble(_p,
                                 _block,
                                 (keep != NULL)
                                 ? _block->lines : NULL);

    return;
}

/**
 * @brief Whether a block ends with a blank line: it, or the last of its
 *        last children down through lists and items.
 *
 * @param[in] _block  the block.
 * @return true where it does.
 */
static
bool
d_internal_cm_ends_blank(
    const struct dj_internal_cm_block* _block
)
{
    // down the last children
    while (_block != NULL)
    {
        // a blank line at the end
        if (_block->last_line_blank != 0u)
        {
            return true;
        }

        // only a list or an item passes it down
        if ( (_block->type != (uint8_t)D_PARSE_COMMONMARK_NODE_LIST) &&
             (_block->type != (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM) )
        {
            return false;
        }

        _block = _block->last;
    }

    return false;
}

/**
 * @brief Closes a list: tight unless an item but the last ends blank, or
 *        a blank line stands between an item's blocks; its items take its
 *        tightness.
 *
 * @param[in,out] _block  the list.
 */
static
void
d_internal_cm_finalize_list(
    struct dj_internal_cm_block* _block
)
{
    struct dj_internal_cm_block* item  = NULL;
    struct dj_internal_cm_block* sub   = NULL;
    bool                         tight = true;

    // loose where a blank line separates items, or an item's children
    for (item = _block->first;
         ( (item != NULL) &&
           (tight) );
         item = item->next)
    {
        // a blank line after an item that is not the last
        if ( (item->last_line_blank != 0u) &&
             (item->next != NULL) )
        {
            tight = false;
            break;
        }

        // or between an item's children
        for (sub = item->first; sub != NULL; sub = sub->next)
        {
            // a blank line inside, not at the list's very end
            if ( ( (item->next != NULL) ||
                   (sub->next != NULL) ) &&
                 (d_internal_cm_ends_blank(sub)) )
            {
                tight = false;
                break;
            }
        }
    }

    // a tight list's items are tight
    if (tight)
    {
        _block->flags = (uint16_t)(_block->flags |
                                   D_PARSE_COMMONMARK_FLAG_TIGHT);
    }

    // each item
    for (item = _block->first; item != NULL; item = item->next)
    {
        item->flags = (uint16_t)(item->flags |
                                 (_block->flags &
                                  D_PARSE_COMMONMARK_FLAG_TIGHT));
    }

    return;
}

/*
d_internal_cm_finalize
  Closes the block, each kind in its own way, and gives its parent, which is
where the next line's text goes.
*/
static
struct dj_internal_cm_block*
d_internal_cm_finalize(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _block
)
{
    struct dj_internal_cm_block* parent = _block->parent;

    _block->open = 0u;

    // each kind of block closes its own way
    switch (_block->type)
    {
        case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
            // its text, from its lines, unless storage fails
            if ( (_block->text == NULL) &&
                 (!d_internal_cm_assemble(_p,
                                          _block,
                                          _block->lines)) )
            {
                break;
            }

            // definitions alone, or storage that failed: no paragraph
            if (!d_internal_cm_resolve_references(_p,
                                                  _block))
            {
                d_internal_cm_unlink(_block);
            }

            break;
        case D_PARSE_COMMONMARK_NODE_HEADING:
            // an ATX heading's text, from its line; a setext heading's was
            // put together when it was underlined
            if (_block->text == NULL)
            {
                (void)d_internal_cm_assemble(_p,
                                             _block,
                                             _block->lines);
            }

            break;
        case D_PARSE_COMMONMARK_NODE_CODE_BLOCK:
            d_internal_cm_finalize_code(_p,
                                        _block);
            break;
        case D_PARSE_COMMONMARK_NODE_HTML_BLOCK:
            (void)d_internal_cm_assemble(_p,
                                         _block,
                                         _block->lines);
            break;
        case D_PARSE_COMMONMARK_NODE_LIST:
            d_internal_cm_finalize_list(_block);
            break;
        default:
            break;
    }

    _block->lines = NULL;
    _block->tail  = NULL;

    return (parent != NULL) ? parent : _block;
}


//==============================================================================
// 4.  LINE SCANNERS
//==============================================================================

/**
 * @brief An ATX heading's opening: one to six #, then a space, a tab or the
 *        line's end.
 *
 * @param[in]  _p      the parser.
 * @param[in]  _at     where it would begin.
 * @param[out] _level  the heading's level.
 * @return its bytes, the space after it with them; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_atx(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at,
    uint32_t*                                 _level
)
{
    uint32_t i = _at;

    // one to six #s
    while ( (d_internal_cm_peek(_p,
                                i) == '#') &&
            (i - _at < 7u) )
    {
        i += 1u;
    }

    *_level = i - _at;
    const int c = d_internal_cm_peek(_p,
                                     i);

    // none, too many, or not followed by a space, a tab or the line's end
    if ( (*_level == 0u)  ||
         (*_level > 6u)   ||
         ( (!d_internal_cm_is_space_or_tab(c)) &&
           (c != '\n') ) )
    {
        return 0u;
    }

    // the spaces and tabs after them
    while (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                            i)))
    {
        i += 1u;
    }

    return i - _at;
}

/**
 * @brief A code fence's opening: three or more backticks or tildes, a
 *        backtick fence's info string holding no backtick.
 *
 * @param[in] _p   the parser.
 * @param[in] _at  where it would begin.
 * @return the fence's characters; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_open_fence(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at
)
{
    int      fence = d_internal_cm_peek(_p,
                                        _at);
    uint32_t i     = _at;

    // a fence is backticks or tildes
    if ( (fence != '`') &&
         (fence != '~') )
    {
        return 0u;
    }

    // the fence's characters
    while (d_internal_cm_peek(_p,
                              i) == fence)
    {
        i += 1u;
    }

    const uint32_t n = i - _at;

    // fewer than three
    if (n < 3u)
    {
        return 0u;
    }

    // a backtick fence's info string holds no backtick
    for (;
         ( (fence == '`') &&
           (i < _p->length) );
         ++i)
    {
        // a backtick fence's info string may hold no backtick
        if (_p->line[i] == '`')
        {
            return 0u;
        }
    }

    return n;
}

/**
 * @brief A code fence's closing: three or more of the fence's character,
 *        then only spaces and tabs.
 *
 * @param[in] _p      the parser.
 * @param[in] _at     where it would begin.
 * @param[in] _fence  the fence's character.
 * @return the fence's characters; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_close_fence(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at,
    int                                       _fence
)
{
    uint32_t i = _at;

    // the fence's characters
    while (d_internal_cm_peek(_p,
                              i) == _fence)
    {
        i += 1u;
    }

    const uint32_t n = i - _at;

    // trailing spaces and tabs
    while (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                            i)))
    {
        i += 1u;
    }

    return ( (n >= 3u) &&
             (i >= _p->length) ) ? n : 0u;
}

/**
 * @brief A setext underline: = or -, as many as there are, then only spaces
 *        and tabs.
 *
 * @param[in] _p   the parser.
 * @param[in] _at  where it would begin.
 * @return 1 for =, 2 for -; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_setext(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at
)
{
    int      c = d_internal_cm_peek(_p,
                                    _at);
    uint32_t i = _at;

    // an underline is = or -
    if ( (c != '=') &&
         (c != '-') )
    {
        return 0u;
    }

    // the underline's characters
    while (d_internal_cm_peek(_p,
                              i) == c)
    {
        i += 1u;
    }

    // trailing spaces and tabs
    while (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                            i)))
    {
        i += 1u;
    }

    // anything more makes it none
    if (i < _p->length)
    {
        return 0u;
    }

    return (c == '=') ? 1u : 2u;
}

/**
 * @brief A thematic break: three or more of one of *, - and _, with spaces
 *        and tabs between, and nothing else.
 *
 * @param[in] _p   the parser.
 * @param[in] _at  where it would begin.
 * @return true where it is one.
 */
static
bool
d_internal_cm_scan_thematic(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at
)
{
    int      mark = d_internal_cm_peek(_p,
                                       _at);
    uint32_t n    = 0u;
    int      c    = 0;

    // a break is *, - or _
    if ( (mark != '*')  &&
         (mark != '-')  &&
         (mark != '_') )
    {
        return false;
    }

    // each character to the line's end
    for (uint32_t i = _at; i < _p->length; ++i)
    {
        c = (unsigned char)_p->line[i];

        // another of the mark
        if (c == mark)
        {
            n += 1u;
        }
        else if (!d_internal_cm_is_space_or_tab(c))
        {
            return false;
        }
    }

    return (n >= 3u);
}

/**
 * @brief A list marker: a bullet, or one to nine digits and . or ), then a
 *        space, a tab or the line's end; one that would interrupt a
 *        paragraph must start at 1 and have content after it.
 *
 * @param[in]  _p          the parser.
 * @param[in]  _at         where it would begin.
 * @param[in]  _paragraph  whether it would interrupt a paragraph.
 * @param[out] _data       what it says.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_marker(
    const struct dj_internal_cm_parser_state* _p,
    uint32_t                                  _at,
    bool                                      _paragraph,
    struct dj_internal_cm_list_data*          _data
)
{
    uint32_t i      = _at;
    uint32_t digits = 0u;
    int      c      = d_internal_cm_peek(_p,
                                         i);

    memset(_data,
           0,
           sizeof(*_data));

    // a bullet
    if ( (c == '*')  ||
         (c == '-')  ||
         (c == '+') )
    {
        _data->marker = (uint8_t)c;
        i            += 1u;
    }
    else
    {
        // up to nine digits
        while ( (digits < 9u)                           &&
                ( (c = d_internal_cm_peek(_p,
                                          i)) >= '0' )  &&
                (c <= '9') )
        {
            _data->start = (_data->start * 10u) + (uint32_t)(c - '0');
            digits      += 1u;
            i           += 1u;
        }

        c = d_internal_cm_peek(_p,
                               i);

        // no digits, or not followed by . or )
        if ( (digits == 0u)  ||
             ( (c != '.') &&
               (c != ')') )  ||
             ( (_paragraph) &&
               (_data->start != 1u) ) )
        {
            return 0u;
        }

        _data->ordered = 1u;
        _data->marker  = (uint8_t)c;
        i             += 1u;
    }

    c = d_internal_cm_peek(_p,
                           i);

    // a marker must be followed by a space, a tab or the line's end
    if ( (!d_internal_cm_is_space_or_tab(c)) &&
         (c != '\n') )
    {
        return 0u;
    }

    // interrupting a paragraph, it needs content after it
    if (_paragraph)
    {
        uint32_t j = i;

        // spaces and tabs after it
        while (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                                j)))
        {
            j += 1u;
        }

        // an empty item cannot interrupt a paragraph
        if (d_internal_cm_peek(_p,
                               j) == '\n')
        {
            return 0u;
        }
    }

    return i - _at;
}


//==============================================================================
// 5.  EACH LINE
//==============================================================================

/**
 * @brief Matches a block quote's > and the one space after it.
 *
 * @param[in,out] _p  the parser.
 * @return true where it continues.
 */
static
bool
d_internal_cm_match_quote(
    struct dj_internal_cm_parser_state* _p
)
{
    // indented four columns or more, or no >
    if ( (_p->indent > 3u) ||
         (d_internal_cm_peek(_p,
                             _p->first_nonspace) != '>') )
    {
        return false;
    }

    d_internal_cm_advance(_p,
                          _p->indent + 1u,
                          true);

    // the one space or tab after the > is the marker's
    if (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                         _p->offset)))
    {
        d_internal_cm_advance(_p,
                              1u,
                              true);
    }

    return true;
}

/**
 * @brief Matches an item's indentation, or a blank line in an item with
 *        content; a blank line, spaces in it or none, ends an item without.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _item  the item.
 * @return true where it continues.
 */
static
bool
d_internal_cm_match_item(
    struct dj_internal_cm_parser_state* _p,
    const struct dj_internal_cm_block*  _item
)
{
    // an item begins with one blank line at most: the second ends it
    if ( (_p->blank) &&
         (_item->first == NULL) )
    {
        return false;
    }

    // indented to its content: the item continues
    if (_p->indent >= _item->marker_offset + _item->padding)
    {
        d_internal_cm_advance(_p,
                              _item->marker_offset + _item->padding,
                              true);

        return true;
    }

    // a blank line continues an item that has begun its content
    if (_p->blank)
    {
        d_internal_cm_advance(_p,
                              _p->first_nonspace - _p->offset,
                              false);

        return true;
    }

    return false;
}

/**
 * @brief Matches a code block's continuation; a fenced one's closing fence
 *        closes it and ends the line.
 *
 * @param[in,out] _p     the parser.
 * @param[in,out] _code  the code block.
 * @param[out]    _done  true where the line is the closing fence.
 * @return true where it continues.
 */
static
bool
d_internal_cm_match_code(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _code,
    bool*                               _done
)
{
    // indented code
    if ((_code->flags & D_PARSE_COMMONMARK_FLAG_FENCED) == 0u)
    {
        // indented four columns or more: the code continues
        if (_p->indent >= D_INTERNAL_CM_CODE_INDENT)
        {
            d_internal_cm_advance(_p,
                                  D_INTERNAL_CM_CODE_INDENT,
                                  true);

            return true;
        }

        // a blank line continues it
        if (_p->blank)
        {
            d_internal_cm_advance(_p,
                                  _p->first_nonspace - _p->offset,
                                  false);

            return true;
        }

        return false;
    }

    const uint32_t n =
        ( (_p->indent <= 3u) &&
          (d_internal_cm_peek(_p,
                              _p->first_nonspace) == (int)_code->marker) )
        ? d_internal_cm_scan_close_fence(_p,
                                         _p->first_nonspace,
                                         (int)_code->marker)
        : 0u;

    // the closing fence: the block's last line
    if ( (n >= _code->fence_length) &&
         (n > 0u) )
    {
        // the closing fence ends the block and those around it on this line
        for (struct dj_internal_cm_block* up = _code;
             up != NULL;
             up = up->parent)
        {
            up->end = _p->start + _p->length;
        }

        *_done      = true;
        _p->current = d_internal_cm_finalize(_p,
                                             _code);

        return true;
    }

    uint32_t spaces = _code->fence_offset;

    // as many spaces as the opening fence had before it
    while ( (spaces > 0u) &&
            (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                              _p->offset))) )
    {
        d_internal_cm_advance(_p,
                              1u,
                              true);
        spaces -= 1u;
    }

    return true;
}

/**
 * @brief Matches the line against the open blocks, from the document down.
 *
 * @param[in,out] _p            the parser.
 * @param[out]    _all_matched  true where every open block matched.
 * @return the last block matched; NULL where the line is done (a closing
 *         fence).
 */
static
struct dj_internal_cm_block*
d_internal_cm_check_open(
    struct dj_internal_cm_parser_state* _p,
    bool*                               _all_matched
)
{
    struct dj_internal_cm_block* block = _p->root;
    bool                         done  = false;
    bool                         ok    = false;

    *_all_matched = false;

    // down the last open child of each open block
    while ( (block->last != NULL) &&
            (block->last->open != 0u) )
    {
        block = block->last;
        d_internal_cm_find_first_nonspace(_p);

        // each kind of block matches the line its own way
        switch (block->type)
        {
            case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
                ok = d_internal_cm_match_quote(_p);
                break;
            case D_PARSE_COMMONMARK_NODE_ITEM:
                ok = d_internal_cm_match_item(_p,
                                              block);
                break;
            case D_PARSE_COMMONMARK_NODE_CODE_BLOCK:
                ok = d_internal_cm_match_code(_p,
                                              block,
                                              &done);
                break;
            // a line each: a blank one after it is the block's around it
            case D_PARSE_COMMONMARK_NODE_HEADING:
            case D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK:
                ok = false;
                break;
            case D_PARSE_COMMONMARK_NODE_HTML_BLOCK:
                ok = ( (block->level <= 5u) ||
                       (!_p->blank) );
                break;
            case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
                ok = !_p->blank;
                break;
            default:
                ok = true;
                break;
        }

        // a closing fence took the whole line
        if (done)
        {
            return NULL;
        }

        // this block does not continue: its parent was the last matched
        if (!ok)
        {
            return block->parent;
        }
    }

    *_all_matched = true;

    return block;
}

/**
 * @brief Opens a list item, and its list where the last block is not a list
 *        it continues, measuring the item's content's indentation.
 *
 * @param[in,out] _p          the parser.
 * @param[in]     _container  the block it goes in.
 * @param[in]     _matched    the marker's bytes.
 * @param[in,out] _data       what the marker says; its padding is set.
 * @return the item; NULL where a limit stopped the parser.
 */
static
struct dj_internal_cm_block*
d_internal_cm_open_item(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _container,
    uint32_t                            _matched,
    struct dj_internal_cm_list_data*    _data
)
{
    uint32_t at = _p->first_nonspace;

    d_internal_cm_advance(_p,
                          _p->first_nonspace + _matched - _p->offset,
                          false);
    const uint32_t save_offset = _p->offset;
    const uint32_t save_column = _p->column;
    const bool save_tab = _p->partial_tab;

    // up to five columns of spaces after the marker
    while ( (_p->column - save_column <= 5u) &&
            (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                              _p->offset))) )
    {
        d_internal_cm_advance(_p,
                              1u,
                              true);
    }

    const uint32_t spaces = _p->column - save_column;

    // five spaces or more begin indented code; none, an empty item
    if ( (spaces >= 5u)  ||
         (spaces < 1u)   ||
         (d_internal_cm_peek(_p,
                             _p->offset) == '\n') )
    {
        _data->padding  = _matched + 1u;
        _p->offset      = save_offset;
        _p->column      = save_column;
        _p->partial_tab = save_tab;

        // the one space the marker takes
        if (spaces > 0u)
        {
            d_internal_cm_advance(_p,
                                  1u,
                                  true);
        }
    }
    else
    {
        _data->padding = _matched + spaces;
    }

    _data->marker_offset = _p->indent;
    struct dj_internal_cm_block* list = _container;

    // a new list where the container is no list of this marker's kind
    if ( (_container->type != (uint8_t)D_PARSE_COMMONMARK_NODE_LIST)  ||
         ( (_container->flags & D_PARSE_COMMONMARK_FLAG_ORDERED) !=
           (_data->ordered ? D_PARSE_COMMONMARK_FLAG_ORDERED : 0u) )  ||
         (_container->marker != _data->marker) )
    {
        list = d_internal_cm_add_child(_p,
                                       _container,
                                       (uint8_t)D_PARSE_COMMONMARK_NODE_LIST,
                                       at);

        // the storage is full
        if (list == NULL)
        {
            return NULL;
        }

        list->flags      = (uint16_t)(_data->ordered
                                      ? D_PARSE_COMMONMARK_FLAG_ORDERED : 0u);
        list->marker     = _data->marker;
        list->list_start = _data->start;
    }

    struct dj_internal_cm_block* item =
        d_internal_cm_add_child(_p,
                                list,
                                (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM,
                                at);

    // opened, where the storage had room
    if (item != NULL)
    {
        item->flags         = list->flags;
        item->marker        = _data->marker;
        item->list_start    = _data->start;
        item->marker_offset = _data->marker_offset;
        item->padding       = _data->padding;
    }

    return item;
}

/**
 * @brief Opens a block quote at its >, the one space or tab after it taken
 *        as part of its marker.
 *
 * @param[in,out] _p          the parser.
 * @param[in]     _container  the block it goes in.
 * @param[in]     _at         where its > is, in the line.
 * @return the quote; NULL where a limit stopped the parser.
 */
static
struct dj_internal_cm_block*
d_internal_cm_open_quote(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _container,
    uint32_t                            _at
)
{
    d_internal_cm_advance(_p,
                          _at + 1u - _p->offset,
                          false);

    // the one space or tab after the > is the marker's
    if (d_internal_cm_is_space_or_tab(d_internal_cm_peek(_p,
                                                         _p->offset)))
    {
        d_internal_cm_advance(_p,
                              1u,
                              true);
    }

    return d_internal_cm_add_child(
               _p,
               _container,
               (uint8_t)D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE,
               _at);
}

/**
 * @brief Tries the starts of a block quote, an ATX heading, a fence and an
 *        HTML block, which need no more than three spaces of indentation.
 *
 * @param[in,out] _p           the parser.
 * @param[in]     _container   the block they would go in.
 * @param[in]     _maybe_lazy  whether the line could continue the open
 *                             paragraph lazily, which an HTML block of the
 *                             seventh kind may not interrupt either.
 * @param[out]    _opened      the block opened; NULL where a limit stopped
 *                             the parser.
 * @return true where one started.
 */
static
bool
d_internal_cm_open_simple(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _container,
    bool                                _maybe_lazy,
    struct dj_internal_cm_block**       _opened
)
{
    const uint32_t at = _p->first_nonspace;

    // a block quote's >
    if (d_internal_cm_peek(_p,
                           at) == '>')
    {
        *_opened = d_internal_cm_open_quote(_p,
                                            _container,
                                            at);

        return true;
    }

    // filled before it is read
    uint32_t       level = 0u;
    const uint32_t atx   = d_internal_cm_scan_atx(_p,
                                                  at,
                                                  &level);

    // an ATX heading
    if (atx != 0u)
    {
        d_internal_cm_advance(_p,
                              at + atx - _p->offset,
                              false);
        *_opened =
            d_internal_cm_add_child(_p,
                                    _container,
                                    (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING,
                                    at);

        // opened, where the storage had room
        if (*_opened != NULL)
        {
            (*_opened)->level = (uint8_t)level;
        }

        return true;
    }

    const uint32_t fence = d_internal_cm_scan_open_fence(_p,
                                                         at);

    // an opening fence
    if (fence != 0u)
    {
        *_opened =
            d_internal_cm_add_child(_p,
                                    _container,
                                    (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK,
                                    at);

        // opened, where the storage had room
        if (*_opened != NULL)
        {
            (*_opened)->flags        = D_PARSE_COMMONMARK_FLAG_FENCED;
            (*_opened)->marker       = (uint8_t)d_internal_cm_peek(_p,
                                                                   at);
            (*_opened)->fence_length = fence;
            (*_opened)->fence_offset = at - _p->offset;
        }

        d_internal_cm_advance(_p,
                              at + fence - _p->offset,
                              false);

        return true;
    }

    const uint32_t html = d_internal_cm_scan_html_start(
                              _p->line + at,
                              (_p->length > at) ? (_p->length - at) : 0u,
                              ( (_container->type ==
                                 (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH) ||
                                (_maybe_lazy) ));

    // an HTML block, of its start condition
    if (html != 0u)
    {
        *_opened =
            d_internal_cm_add_child(_p,
                                    _container,
                                    (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_BLOCK,
                                    at);

        // opened, where the storage had room
        if (*_opened != NULL)
        {
            (*_opened)->level = (uint8_t)html;
        }

        return true;
    }

    return false;
}

/**
 * @brief Turns a paragraph into a setext heading where its text, without
 *        its reference definitions, is not blank.
 *
 * @param[in,out] _p          the parser.
 * @param[in,out] _paragraph  the paragraph.
 * @param[in]     _level      the heading's level.
 * @return true where it became a heading.
 */
static
bool
d_internal_cm_open_setext(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _paragraph,
    uint32_t                            _level
)
{
    // the paragraph's text, assembled for its definitions
    if ( (_paragraph->text == NULL) &&
         (!d_internal_cm_assemble(_p,
                                  _paragraph,
                                  _paragraph->lines)) )
    {
        return false;
    }

    _paragraph->lines = NULL;
    _paragraph->tail  = NULL;

    // only definitions: the underline is the paragraph's text, from here
    if (!d_internal_cm_resolve_references(_p,
                                          _paragraph))
    {
        _paragraph->text       = NULL;
        _paragraph->segs       = NULL;
        _paragraph->size       = 0u;
        _paragraph->seg_count  = 0u;
        _paragraph->offset     = _p->start + _p->first_nonspace;
        _paragraph->line       = _p->number;
        _paragraph->line_start = _p->head;

        return false;
    }

    // the underline is the heading's last line
    _paragraph->type  = (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING;
    _paragraph->level = (uint8_t)_level;
    _paragraph->flags = (uint16_t)(_paragraph->flags |
                                   D_PARSE_COMMONMARK_FLAG_SETEXT);
    _paragraph->end   = _p->start + _p->length;
    d_internal_cm_advance(_p,
                          _p->length - _p->offset,
                          false);

    return true;
}

/**
 * @brief Closes a paragraph that held only reference definitions, under a
 *        setext underline, so the line is read as if it stood alone.
 *
 * @param[in,out] _p             the parser.
 * @param[in,out] _container     the paragraph; its parent after.
 * @param[in,out] _last_matched  the same.
 */
static
void
d_internal_cm_drop_definitions(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block**       _container,
    struct dj_internal_cm_block**       _last_matched
)
{
    struct dj_internal_cm_block* paragraph = *_container;

    (void)d_internal_cm_finalize(_p,
                                 paragraph);
    *_container    = paragraph->parent;
    *_last_matched = paragraph->parent;
    _p->current    = paragraph->parent;

    return;
}

/**
 * @brief A setext underline below a paragraph, which becomes a heading.
 *        Under definitions alone, which are no text to underline, a
 *        thematic break stands as one, and any other underline is the
 *        paragraph's first line, as the reference readers take it.
 *
 * @param[in,out] _p             the parser.
 * @param[in,out] _container     the paragraph; its parent where the
 *                               definitions close.
 * @param[in,out] _last_matched  the same.
 * @param[in]     _level         the heading's level.
 * @param[out]    _opened        the heading.
 * @return 1 where the heading was made, 0 where the line is the
 *         paragraph's text, -1 where the definitions closed and the line is
 *         to be tried again.
 */
static
int
d_internal_cm_underline(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block**       _container,
    struct dj_internal_cm_block**       _last_matched,
    uint32_t                            _level,
    struct dj_internal_cm_block**       _opened
)
{
    // the paragraph, a heading
    if (d_internal_cm_open_setext(_p,
                                  *_container,
                                  _level))
    {
        *_opened = *_container;

        return 1;
    }

    // definitions alone: any line but a thematic break is the paragraph's
    if (!d_internal_cm_scan_thematic(_p,
                                     _p->first_nonspace))
    {
        return 0;
    }

    d_internal_cm_drop_definitions(_p,
                                   _container,
                                   _last_matched);

    return -1;
}

/**
 * @brief Tries, at the line's first character that is not a space or a tab,
 *        each block a line may open, in the specification's order: a quote,
 *        an ATX heading, a fence or an HTML block; a setext underline below
 *        a paragraph; a thematic break; a list item; indented code.
 *
 * @param[in,out] _p             the parser, its first non-space found.
 * @param[in,out] _container     the block the new one would go in; its
 *                               parent where a paragraph of definitions
 *                               alone is closed.
 * @param[in,out] _last_matched  the last block matched; its parent where a
 *                               paragraph of definitions alone is closed.
 * @param[in]     _all_matched   whether every open block matched.
 * @param[in]     _maybe_lazy    whether the line may continue a paragraph.
 * @param[out]    _opened        the block opened; NULL where storage failed.
 * @return 1 where a block opened, 0 where none, -1 where a paragraph of
 *         definitions alone closed and the line is to be tried again.
 */
static
int
d_internal_cm_open_one(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block**       _container,
    struct dj_internal_cm_block**       _last_matched,
    bool                                _all_matched,
    bool                                _maybe_lazy,
    struct dj_internal_cm_block**       _opened
)
{
    const bool indented  = (_p->indent >= D_INTERNAL_CM_CODE_INDENT);
    const bool paragraph = ( (*_container)->type ==
                             (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH );

    *_opened = NULL;

    // a quote, an ATX heading, a fence or an HTML block
    if ( (!indented) &&
         (d_internal_cm_open_simple(_p,
                                    *_container,
                                    _maybe_lazy,
                                    _opened)) )
    {
        return 1;
    }

    const uint32_t level = ( (!indented) &&
                             (paragraph) )
                           ? d_internal_cm_scan_setext(_p,
                                                       _p->first_nonspace)
                           : 0u;

    // a setext underline
    if (level != 0u)
    {
        return d_internal_cm_underline(_p,
                                       _container,
                                       _last_matched,
                                       level,
                                       _opened);
    }

    // a thematic break, which a lazy line of a paragraph cannot be
    if ( (!indented)         &&
         ( (!paragraph) ||
           (_all_matched) )  &&
         (d_internal_cm_scan_thematic(_p,
                                      _p->first_nonspace)) )
    {
        *_opened = d_internal_cm_add_child(
                       _p,
                       *_container,
                       (uint8_t)D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK,
                       _p->first_nonspace);
        d_internal_cm_advance(_p,
                              _p->length - _p->offset,
                              false);

        return 1;
    }

    struct dj_internal_cm_list_data data   = {0};
    const uint32_t                  marker = (!indented)
                                             ? d_internal_cm_scan_marker(
                                                   _p,
                                                   _p->first_nonspace,
                                                   paragraph,
                                                   &data)
                                             : 0u;

    // a list item's marker
    if (marker != 0u)
    {
        *_opened = d_internal_cm_open_item(_p,
                                           *_container,
                                           marker,
                                           &data);

        return 1;
    }

    // indented code, which neither interrupts a paragraph nor starts on a
    // blank line
    if ( (indented)      &&
         (!_maybe_lazy)  &&
         (!_p->blank) )
    {
        d_internal_cm_advance(_p,
                              D_INTERNAL_CM_CODE_INDENT,
                              true);
        *_opened = d_internal_cm_add_child(
                       _p,
                       *_container,
                       (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK,
                       _p->offset);

        return 1;
    }

    return 0;
}

/**
 * @brief Opens the new blocks the rest of the line starts, each inside the
 *        one before, until a leaf or plain text.
 *
 * @param[in,out] _p             the parser.
 * @param[in,out] _container     the last block matched; the last opened.
 * @param[in,out] _last_matched  the last block matched; its parent where a
 *                               paragraph of definitions alone is closed.
 * @param[in]     _all_matched   whether every open block matched.
 */
static
void
d_internal_cm_open_new(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block**       _container,
    struct dj_internal_cm_block**       _last_matched,
    bool                                _all_matched
)
{
    bool maybe_lazy = ( _p->current->type ==
                        (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH );

    // blocks open, each inside the last, until one that takes the line
    while ( (!_p->failed)                                    &&
            ( (*_container)->type !=
              (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK )  &&
            ( (*_container)->type !=
              (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_BLOCK ) )
    {
        struct dj_internal_cm_block* opened = NULL;

        d_internal_cm_find_first_nonspace(_p);

        const int tried = d_internal_cm_open_one(_p,
                                                 _container,
                                                 _last_matched,
                                                 _all_matched,
                                                 maybe_lazy,
                                                 &opened);

        // a paragraph of definitions closed: the line again, not lazy
        if (tried < 0)
        {
            maybe_lazy = false;

            continue;
        }

        // nothing more opens on this line
        if (tried == 0)
        {
            break;
        }

        // the storage is full
        if (opened == NULL)
        {
            _p->failed = true;

            return;
        }

        *_container = opened;
        maybe_lazy  = false;

        // a block that takes the line's text is the last
        if (d_internal_cm_accepts_lines(opened->type))
        {
            break;
        }
    }

    return;
}

/**
 * @brief Where a heading's text ends: before its closing #s, where they
 *        follow a space or a tab, and its trailing space.
 *
 * @param[in] _p  the parser.
 * @return the end, in the line.
 */
static
uint32_t
d_internal_cm_atx_end(
    const struct dj_internal_cm_parser_state* _p
)
{
    uint32_t end = _p->length;

    // trailing spaces and tabs
    while ( (end > 0u) &&
            (d_internal_cm_is_space_or_tab(_p->line[end - 1u])) )
    {
        end -= 1u;
    }

    uint32_t n = end;

    // the closing #s
    while ( (n > 0u) &&
            (_p->line[n - 1u] == '#') )
    {
        n -= 1u;
    }

    // which count only after a space or a tab
    if ( (n != end)  &&
         (n > 0u)    &&
         (d_internal_cm_is_space_or_tab(_p->line[n - 1u])) )
    {
        end = n - 1u;

        // and the spaces and tabs before them
        while ( (end > 0u) &&
                (d_internal_cm_is_space_or_tab(_p->line[end - 1u])) )
        {
            end -= 1u;
        }
    }

    return end;
}

/**
 * @brief Marks whether the line leaves a block ending blank, for a list's
 *        tightness.
 *
 * @param[in,out] _p          the parser.
 * @param[in,out] _container  the block the line went to.
 */
static
void
d_internal_cm_mark_blank(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _container
)
{
    uint8_t type   = _container->type;
    bool    fenced = false;
    bool    opened = false;
    bool    blank  = false;

    // a blank line after the container's last child
    if ( (_p->blank) &&
         (_container->last != NULL) )
    {
        _container->last->last_line_blank = 1u;
    }

    // a quote's, a heading's, a break's, a fence's or an empty item's first
    // blank line does not count
    fenced =
        ( (type == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK) &&
          ((_container->flags & D_PARSE_COMMONMARK_FLAG_FENCED) != 0u) );
    opened =
        ( (type == (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM)  &&
          (_container->first == NULL)                      &&
          (_container->line == _p->number) );
    blank  =
        ( (_p->blank)                                                &&
          (type != (uint8_t)D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE)     &&
          (type != (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING)         &&
          (type != (uint8_t)D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK)  &&
          (!fenced)                                                  &&
          (!opened) );

    _container->last_line_blank = blank ? 1u : 0u;

    // every container around it ends blank too
    for (struct dj_internal_cm_block* up = _container->parent;
         up != NULL;
         up = up->parent)
    {
        up->last_line_blank = 0u;
    }

    return;
}

/**
 * @brief Adds the line to an HTML block, and closes the block where the
 *        line meets the end condition of its start.
 *
 * @param[in,out] _p     the parser.
 * @param[in,out] _html  the HTML block.
 * @return the block; its parent where the line closed it.
 */
static
struct dj_internal_cm_block*
d_internal_cm_add_html(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _html
)
{
    d_internal_cm_add_line(_p,
                           _html,
                           _p->length);

    // the line that ends it is its last
    if ( (_html->level <= 5u) &&
         (d_internal_cm_scan_html_end(
              _p->line + _p->first_nonspace,
              (_p->length > _p->first_nonspace)
              ? (_p->length - _p->first_nonspace) : 0u,
              _html->level)) )
    {
        _html->end = _p->start + _p->length;

        return d_internal_cm_finalize(_p,
                                      _html);
    }

    return _html;
}

/**
 * @brief Adds what is left of the line to the block it belongs to: a lazy
 *        paragraph's, a leaf's, or a new paragraph's; the open blocks it did
 *        not match closed first.
 *
 * @param[in,out] _p             the parser.
 * @param[in]     _container     the last block opened or matched.
 * @param[in]     _last_matched  the last block matched.
 */
static
void
d_internal_cm_add_text(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _container,
    struct dj_internal_cm_block*        _last_matched
)
{
    d_internal_cm_find_first_nonspace(_p);
    d_internal_cm_mark_blank(_p,
                             _container);

    // a lazy continuation line goes to the open paragraph, without its
    // leading space, as every paragraph line goes
    if ( (_p->current != _last_matched)  &&
         (_container == _last_matched)   &&
         (!_p->blank)                    &&
         (_p->current->type == (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH) )
    {
        d_internal_cm_advance(_p,
                              _p->first_nonspace - _p->offset,
                              false);
        d_internal_cm_add_line(_p,
                               _p->current,
                               _p->length);

        return;
    }

    // the open blocks that did not match close
    while ( (_p->current != _last_matched) &&
            (!_p->failed) )
    {
        _p->current = d_internal_cm_finalize(_p,
                                             _p->current);
    }

    const uint8_t type = _container->type;

    // code takes the line whole
    if (type == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK)
    {
        d_internal_cm_add_line(_p,
                               _container,
                               _p->length);
    }
    else if (type == (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_BLOCK)
    {
        _container = d_internal_cm_add_html(_p,
                                            _container);
    }
    else if (_p->blank)
    {
        // a blank line adds no text and opens no paragraph
    }
    else if (d_internal_cm_accepts_lines(type))
    {
        d_internal_cm_advance(_p,
                              _p->first_nonspace - _p->offset,
                              false);
        d_internal_cm_add_line(_p,
                               _container,
                               ( (type ==
                                  (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING) &&
                                 ((_container->flags &
                                   D_PARSE_COMMONMARK_FLAG_SETEXT) == 0u) )
                               ? d_internal_cm_atx_end(_p) : _p->length);
    }
    else
    {
        _container =
            d_internal_cm_add_child(_p,
                                    _container,
                                    (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH,
                                    _p->first_nonspace);

        // the storage is full
        if (_container == NULL)
        {
            return;
        }

        d_internal_cm_advance(_p,
                              _p->first_nonspace - _p->offset,
                              false);
        d_internal_cm_add_line(_p,
                               _container,
                               _p->length);
    }

    _p->current = _container;

    return;
}

/**
 * @brief Ends at this line every block that has some of it: with content
 *        after the open blocks' markers, every open block; blank after
 *        them, the deepest quote whose > the line holds and the blocks
 *        around it, and a code block the blank line is part of.
 *
 * @param[in,out] _p        the parser, the line read.
 * @param[in]     _from     the deepest block: the current with content,
 *                          else the last matched.
 * @param[in]     _content  whether the line has content after the markers.
 */
static
void
d_internal_cm_extend(
    struct dj_internal_cm_parser_state* _p,
    struct dj_internal_cm_block*        _from,
    bool                                _content
)
{
    struct dj_internal_cm_block* up = _from;

    // blank after the markers
    if (!_content)
    {
        // a code block keeps the blank line
        if (_p->current->type == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK)
        {
            _p->current->end = _p->start + _p->length;
        }

        // the deepest quote whose > the line holds
        while ( (up != NULL) &&
                (up->type != (uint8_t)D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE) )
        {
            up = up->parent;
        }
    }

    // it, or the current block, and every block around it
    for (; up != NULL; up = up->parent)
    {
        up->end = _p->start + _p->length;
    }

    return;
}

/**
 * @brief Reads one line: matches the open blocks, opens new ones, and adds
 *        its text; marks where each block it reaches ends.
 *
 * @param[in,out] _p  the parser, its line set.
 */
static
void
d_internal_cm_process_line(
    struct dj_internal_cm_parser_state* _p
)
{
    bool all_matched = false;

    _p->offset                = 0u;
    _p->column                = 0u;
    _p->first_nonspace        = 0u;
    _p->first_nonspace_column = 0u;
    _p->indent                = 0u;
    _p->blank                 = false;
    _p->partial_tab           = false;

    struct dj_internal_cm_block* last_matched =
        d_internal_cm_check_open(_p,
                                 &all_matched);

    // a closing fence took the line, or the storage failed
    if ( (last_matched == NULL) ||
         (_p->failed) )
    {
        return;
    }

    // whether anything follows the markers the open blocks matched
    d_internal_cm_find_first_nonspace(_p);
    const bool content = !_p->blank;
    struct dj_internal_cm_block* container = last_matched;
    d_internal_cm_open_new(_p,
                           &container,
                           &last_matched,
                           all_matched);

    // the storage failed
    if (_p->failed)
    {
        return;
    }

    d_internal_cm_add_text(_p,
                           container,
                           last_matched);
    d_internal_cm_extend(_p,
                         content ? _p->current : last_matched,
                         content);

    return;
}

/**
 * @brief Reports each byte the source holds that cannot be read: one that
 *        is not UTF-8, and U+0000.
 *
 * @param[in,out] _reader  the reader.
 */
static
void
d_internal_cm_check_source(
    struct dj_parse_commonmark_reader* _reader
)
{
    const char* text   = _reader->source->text;
    uint32_t    length = (uint32_t)_reader->source->length;
    uint32_t    i      = 0u;
    uint32_t    head   = 0u;
    uint32_t    number = 1u;
    uint32_t    code   = 0u;
    uint32_t    n      = 0u;

    // each character, its line counted
    while (i < length)
    {
        n = d_internal_cm_utf8(text + i,
                               length - i,
                               &code);

        // a byte that is no UTF-8, or U+0000
        if ( (n == 0u) ||
             (code == 0u) )
        {
            d_internal_cm_report(_reader,
                                 (int)D_PARSE_SEVERITY_WARNING,
                                 (uint16_t)((n == 0u)
                                            ? D_PARSE_COMMONMARK_DIAG_UTF8
                                            : D_PARSE_COMMONMARK_DIAG_NUL),
                                 d_internal_cm_span(_reader,
                                                    i,
                                                    1u,
                                                    head,
                                                    number),
                                 NULL);
            n = 1u;
        }
        else if ( (code == '\n') ||
                  ( (code == '\r') &&
                    ( (i + 1u >= length) ||
                      (text[i + 1u] != '\n') ) ) )
        {
            head    = i + 1u;
            number += 1u;
        }

        i += n;
    }

    return;
}

/*
d_internal_cm_read_blocks
  The whole source, line by line, into blocks; then every block closed and
the definitions indexed.
*/
bool
d_internal_cm_read_blocks(
    struct dj_parse_commonmark_reader* _reader
)
{
    struct dj_internal_cm_parser_state p      = {0};
    const char*                        text   = _reader->source->text;
    uint32_t                           length = 0u;
    uint32_t                           at     = 0u;
    uint32_t                           end    = 0u;

    // a span reaches only 4 GiB
    if (_reader->source->length >= (size_t)0xFFFFFFFFu)
    {
        d_internal_cm_report(_reader,
                             (int)D_PARSE_SEVERITY_FATAL,
                             (uint16_t)D_PARSE_COMMONMARK_DIAG_TOO_LARGE,
                             d_parse_span_unknown(),
                             NULL);
        _reader->state = (uint8_t)D_INTERNAL_CM_FAILED;

        return false;
    }

    length = (uint32_t)_reader->source->length;
    d_internal_cm_check_source(_reader);
    memset(&p,
           0,
           sizeof(p));
    p.reader = _reader;
    p.root   = (struct dj_internal_cm_block*)d_internal_cm_take(
                   _reader,
                   (uint32_t)sizeof(struct dj_internal_cm_block),
                   "blocks");

    // the storage is full
    if (p.root == NULL)
    {
        return false;
    }

    p.root->type = (uint8_t)D_PARSE_COMMONMARK_NODE_DOCUMENT;
    p.root->open = 1u;
    p.root->line = 1u;
    p.root->end  = length;
    p.current    = p.root;

    // a byte-order mark at the start is passed over
    if ( (length >= 3u) &&
         (memcmp(text,
                 "\xEF\xBB\xBF",
                 3u) == 0) )
    {
        at = 3u;
    }

    // each line, to its line feed, carriage return, or both
    while ( (at < length) &&
            (!p.failed) )
    {
        end = at;

        // the line's end
        while ( (end < length)       &&
                (text[end] != '\n')  &&
                (text[end] != '\r') )
        {
            end += 1u;
        }

        p.line    = text + at;
        p.start   = at;
        p.head    = (p.number == 0u) ? 0u : at;
        p.length  = end - at;
        p.eol     = (end >= length) ? 0u
                    : ( ( (text[end] == '\r')  &&
                          (end + 1u < length)  &&
                          (text[end + 1u] == '\n') ) ? 2u : 1u );
        p.number += 1u;
        d_internal_cm_process_line(&p);
        at        = end + p.eol;
    }

    // every block left open closes
    while ( (!p.failed) &&
            (p.current != p.root) )
    {
        p.current = d_internal_cm_finalize(&p,
                                           p.current);
    }

    // the definitions indexed, where the blocks were read
    if (!p.failed)
    {
        (void)d_internal_cm_finalize(&p,
                                     p.root);
    }

    _reader->document = p.root;

    return ( (!p.failed)                                        &&
             (_reader->state != (uint8_t)D_INTERNAL_CM_FAILED)  &&
             (d_internal_cm_index_references(_reader)) );
}
