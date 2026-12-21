/*******************************************************************************
* djinterp [parse.commonmark]                                commonmark_inline.c
*
* The CommonMark reader's second phase: a paragraph's or a heading's text
* read into inlines, as the specification's appendix describes it; and the
* reference definitions, read from the start of a paragraph and looked up by
* their labels.
*   THE TEXT, LEFT TO RIGHT. Code spans, backslash escapes, character
* references, autolinks and raw HTML are read where they stand. A run of *
* or _ becomes text and, where it can open or close emphasis, a delimiter; [
* and ![ become text and a bracket. A ] looks back for its bracket and,
* after it, for an inline link's destination and title, or a reference's
* label; a link made, the emphasis inside it is read and the brackets before
* it may no longer open a link.
*   EMPHASIS. Once the text is read, each delimiter that can close looks back
* for the nearest that can open, as the rule of three allows, and the inlines
* between them go into emphasis or strong emphasis.
*   TEXT NODES. Adjacent text is joined at the end, so an event's text is
* each run of text whole.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark_inline.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_internal.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset


//==============================================================================
// 1.  THE SUBJECT
//==============================================================================

// dj_internal_cm_delim
//   struct: a run of * or _ that may open or close emphasis: its text node,
// where the run ends, its length as written, and what it can do.
struct dj_internal_cm_delim
{
    struct dj_internal_cm_delim*  prev;
    struct dj_internal_cm_delim*  next;
    struct dj_internal_cm_inline* node;
    uint32_t                      position;
    uint32_t                      length;
    uint8_t                       c;
    uint8_t                       can_open;
    uint8_t                       can_close;
    uint8_t                       reserved;
};

// dj_internal_cm_bracket
//   struct: a [ or ![ that may open a link or an image: its text node, where
// its text begins, and whether another bracket followed it.
struct dj_internal_cm_bracket
{
    struct dj_internal_cm_bracket* prev;
    struct dj_internal_cm_inline*  node;
    uint32_t                       position;
    uint8_t                        image;
    uint8_t                        bracket_after;
    uint8_t                        reserved[2];
};

// dj_internal_cm_subject
//   struct: the second phase's state: the text, where it stands, the inlines
// read so far, and the delimiters and brackets still open. `link_floor`: a
// link made, every [ before its own may open no link, so a [ below the
// floor is inactive, which takes no walk down the brackets.
struct dj_internal_cm_subject
{
    struct dj_parse_commonmark_reader* reader;
    struct dj_internal_cm_inline*      root;
    struct dj_internal_cm_delim*       last_delim;
    struct dj_internal_cm_bracket*     last_bracket;
    const char*                        text;
    uint32_t                           size;
    uint32_t                           pos;
    uint32_t                           link_floor;
    uint32_t                           ticks[D_INTERNAL_CM_TICKS_MAX + 1u];
    bool                               ticks_scanned;
    bool                               failed;
};

/**
 * @brief The byte at a place in the text; 0 past its end.
 *
 * @param[in] _s  the subject.
 * @param[in] _i  the place.
 * @return the byte.
 */
static
int
d_internal_cm_at(
    const struct dj_internal_cm_subject* _s,
    uint32_t                             _i
)
{
    return (_i < _s->size) ? (unsigned char)_s->text[_i] : 0;
}

/**
 * @brief A new inline, its offsets and its text set.
 *
 * @param[in,out] _s      the subject.
 * @param[in]     _type   its kind.
 * @param[in]     _start  where it begins in the text.
 * @param[in]     _end    where it ends.
 * @param[in]     _data   its text; may be NULL.
 * @param[in]     _size   its text's bytes.
 * @return the inline; NULL where no storage is left.
 */
static
struct dj_internal_cm_inline*
d_internal_cm_make(
    struct dj_internal_cm_subject* _s,
    uint8_t                        _type,
    uint32_t                       _start,
    uint32_t                       _end,
    const char*                    _data,
    uint32_t                       _size
)
{
    struct dj_internal_cm_inline* const node =
        (struct dj_internal_cm_inline*)d_internal_cm_take(
            _s->reader,
            (uint32_t)sizeof(struct dj_internal_cm_inline),
            "inlines");

    // the storage is full
    if (node == NULL)
    {
        _s->failed = true;

        return NULL;
    }

    node->type  = _type;
    node->start = _start;
    node->end   = _end;
    node->text  = _data;
    node->size  = _size;

    return node;
}

/**
 * @brief Appends an inline to a parent's children.
 *
 * @param[in,out] _parent  the parent.
 * @param[in,out] _node    the inline, not linked.
 */
static
void
d_internal_cm_append(
    struct dj_internal_cm_inline* _parent,
    struct dj_internal_cm_inline* _node
)
{
    _node->parent = _parent;
    _node->prev   = _parent->last;
    _node->next   = NULL;

    // after the parent's last child, or as its first
    if (_parent->last != NULL)
    {
        _parent->last->next = _node;
    }
    else
    {
        _parent->first = _node;
    }

    _parent->last = _node;

    return;
}

/**
 * @brief Takes an inline out of its parent's children.
 *
 * @param[in,out] _node  the inline.
 */
static
void
d_internal_cm_unlink(
    struct dj_internal_cm_inline* _node
)
{
    // its previous sibling, or its parent's first child
    if (_node->prev != NULL)
    {
        _node->prev->next = _node->next;
    }
    else if (_node->parent != NULL)
    {
        _node->parent->first = _node->next;
    }

    // its next sibling, or its parent's last child
    if (_node->next != NULL)
    {
        _node->next->prev = _node->prev;
    }
    else if (_node->parent != NULL)
    {
        _node->parent->last = _node->prev;
    }

    _node->prev = NULL;
    _node->next = NULL;

    return;
}

/**
 * @brief Puts an inline after another, with the same parent.
 *
 * @param[in,out] _at    the inline it follows.
 * @param[in,out] _node  the inline, not linked.
 */
static
void
d_internal_cm_insert_after(
    struct dj_internal_cm_inline* _at,
    struct dj_internal_cm_inline* _node
)
{
    _node->parent = _at->parent;
    _node->prev   = _at;
    _node->next   = _at->next;

    // before the next sibling, or as the parent's last child
    if (_at->next != NULL)
    {
        _at->next->prev = _node;
    }
    else if (_at->parent != NULL)
    {
        _at->parent->last = _node;
    }

    _at->next = _node;

    return;
}

/**
 * @brief Appends text to the subject's inlines: the text's own bytes.
 *
 * @param[in,out] _s      the subject.
 * @param[in]     _start  where it begins.
 * @param[in]     _end    where it ends.
 * @return the text node; NULL where no storage is left.
 */
static
struct dj_internal_cm_inline*
d_internal_cm_text(
    struct dj_internal_cm_subject* _s,
    uint32_t                       _start,
    uint32_t                       _end
)
{
    struct dj_internal_cm_inline* node =
        d_internal_cm_make(_s,
                           (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT,
                           _start,
                           _end,
                           _s->text + _start,
                           _end - _start);

    // made, where the storage had room
    if (node != NULL)
    {
        d_internal_cm_append(_s->root,
                             node);
    }

    return node;
}


//==============================================================================
// 2.  CODE, ESCAPES, REFERENCES, AUTOLINKS, RAW HTML, BREAKS
//==============================================================================

/**
 * @brief A line ending: a hard break where two spaces or more stand before
 *        it, else a soft one; the next line's leading space passed over.
 *
 * @param[in,out] _s  the subject, at the line feed.
 */
static
void
d_internal_cm_newline(
    struct dj_internal_cm_subject* _s
)
{
    uint32_t at   = _s->pos;
    bool     hard = ( (at > 1u)                   &&
                      (_s->text[at - 1u] == ' ')  &&
                      (_s->text[at - 2u] == ' ') );
    uint32_t from = at;

    // the spaces before it belong to the break
    while ( (from > 0u) &&
            (_s->text[from - 1u] == ' ') )
    {
        from -= 1u;
    }

    _s->pos += 1u;

    // a hard break's trailing spaces, and the next line's leading ones
    while ( (d_internal_cm_at(_s,
                              _s->pos) == ' ') ||
            (d_internal_cm_at(_s,
                              _s->pos) == '\t') )
    {
        _s->pos += 1u;
    }

    struct dj_internal_cm_inline* node =
        d_internal_cm_make(_s,
                           (uint8_t)(hard
                                     ? D_PARSE_COMMONMARK_NODE_LINEBREAK
                                     : D_PARSE_COMMONMARK_NODE_SOFTBREAK),
                           hard ? from : at,
                           at + 1u,
                           NULL,
                           0u);

    // made, where the storage had room
    if (node != NULL)
    {
        d_internal_cm_append(_s->root,
                             node);
    }

    return;
}

/**
 * @brief Where a run of backticks of a length closes, from the subject's
 *        place, remembering each run it passes.
 *
 * @param[in,out] _s       the subject, after the opening run.
 * @param[in]     _length  the opening run's length.
 * @return the place after the closing run; 0 where none closes it.
 */
static
uint32_t
d_internal_cm_close_ticks(
    struct dj_internal_cm_subject* _s,
    uint32_t                       _length
)
{
    uint32_t i = _s->pos;
    uint32_t n = 0u;

    // a run already known not to follow
    if ( (_length > D_INTERNAL_CM_TICKS_MAX) ||
         ( (_s->ticks_scanned) &&
           (_s->ticks[_length] <= _s->pos) ) )
    {
        return 0u;
    }

    // each run of backticks after the opening one
    while (i < _s->size)
    {
        // not a backtick
        if (_s->text[i] != '`')
        {
            i += 1u;
            continue;
        }

        // the run's length
        for (n = 0u;
             ( (i < _s->size) &&
               (_s->text[i] == '`') );
             ++i)
        {
            n += 1u;
        }

        // the last run of each length: a later scan from further on must
        // not put back an earlier one
        if ( (n <= D_INTERNAL_CM_TICKS_MAX) &&
             (i - n > _s->ticks[n]) )
        {
            _s->ticks[n] = i - n;
        }

        // a run as long as the opening one closes it
        if (n == _length)
        {
            return i;
        }
    }

    _s->ticks_scanned = true;

    return 0u;
}

/**
 * @brief A code span, or the backticks as text where none closes them.
 *
 * @param[in,out] _s  the subject, at the first backtick.
 */
static
void
d_internal_cm_backticks(
    struct dj_internal_cm_subject* _s
)
{
    uint32_t start    = _s->pos;
    uint32_t n        = 0u;
    uint32_t w        = 0u;
    bool     nonspace = false;

    // the opening run's length
    while (d_internal_cm_at(_s,
                            _s->pos) == '`')
    {
        _s->pos += 1u;
        n       += 1u;
    }

    const uint32_t end = d_internal_cm_close_ticks(_s,
                                                   n);

    // no closing run: the backticks are text
    if (end == 0u)
    {
        (void)d_internal_cm_text(_s,
                                 start,
                                 start + n);

        return;
    }

    // its content: line endings as spaces, one space trimmed each side
    char* code = (char*)d_internal_cm_take(_s->reader,
                                           end - start,
                                           "text");

    // no room for the code's text
    if (code == NULL)
    {
        _s->failed = true;

        return;
    }

    // line endings as spaces
    for (uint32_t i = start + n; i < end - n; ++i)
    {
        code[w++] = (_s->text[i] == '\n') ? ' ' : _s->text[i];
        nonspace  = ( (nonspace) ||
                      (code[w - 1u] != ' ') );
    }

    // one space stripped from each end, where both have one and the code is not
    // all spaces
    if ( (nonspace)        &&
         (w >= 2u)         &&
         (code[0] == ' ')  &&
         (code[w - 1u] == ' ') )
    {
        code += 1;
        w    -= 2u;
    }

    struct dj_internal_cm_inline* node =
        d_internal_cm_make(_s,
                           (uint8_t)D_PARSE_COMMONMARK_NODE_CODE,
                           start,
                           end,
                           code,
                           w);

    // made, where the storage had room
    if (node != NULL)
    {
        d_internal_cm_append(_s->root,
                             node);
    }

    _s->pos = end;

    return;
}

/**
 * @brief A backslash: an escaped punctuation character, a hard break before
 *        a line ending, or a backslash.
 *
 * @param[in,out] _s  the subject, at the backslash.
 */
static
void
d_internal_cm_backslash(
    struct dj_internal_cm_subject* _s
)
{
    struct dj_internal_cm_inline* node  = NULL;
    uint32_t                      start = _s->pos;
    int                           next  = d_internal_cm_at(_s,
                                                           start + 1u);

    // an escape: the punctuation as text
    if (d_internal_cm_is_ascii_punct(next))
    {
        node = d_internal_cm_text(_s,
                                  start + 1u,
                                  start + 2u);

        // made, where the storage had room
        if (node != NULL)
        {
            node->start = start;
            node->flags = D_PARSE_COMMONMARK_FLAG_DECODED;
        }

        _s->pos = start + 2u;

        return;
    }

    // a hard break; the next line's leading space is no part of it
    if ( (next == '\n') &&
         (start + 1u < _s->size) )
    {
        node = d_internal_cm_make(_s,
                                  (uint8_t)D_PARSE_COMMONMARK_NODE_LINEBREAK,
                                  start,
                                  start + 2u,
                                  NULL,
                                  0u);

        // made, where the storage had room
        if (node != NULL)
        {
            d_internal_cm_append(_s->root,
                                 node);
        }

        _s->pos = start + 2u;

        // the next line's leading spaces and tabs
        while ( (d_internal_cm_at(_s,
                                  _s->pos) == ' ') ||
                (d_internal_cm_at(_s,
                                  _s->pos) == '\t') )
        {
            _s->pos += 1u;
        }

        return;
    }

    (void)d_internal_cm_text(_s,
                             start,
                             start + 1u);
    _s->pos = start + 1u;

    return;
}

/**
 * @brief A character reference, decoded, or an & as text.
 *
 * @param[in,out] _s  the subject, at the &.
 */
static
void
d_internal_cm_ampersand(
    struct dj_internal_cm_subject* _s
)
{
    char     out[8] = {0};
    uint32_t used   = 0u;
    uint32_t start  = _s->pos;

    const uint32_t n = d_internal_cm_reference(_s->text + start + 1u,
                                               _s->size - start - 1u,
                                               out,
                                               &used);

    // no reference: the & is text
    if (n == 0u)
    {
        (void)d_internal_cm_text(_s,
                                 start,
                                 start + 1u);
        _s->pos = start + 1u;

        return;
    }

    struct dj_internal_cm_inline* node =
        d_internal_cm_make(_s,
                           (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT,
                           start,
                           start + 1u + used,
                           d_internal_cm_copy(_s->reader,
                                              out,
                                              n),
                           n);

    // the decoded text, where the storage had room
    if ( (node != NULL) &&
         (node->text != NULL) )
    {
        node->flags = D_PARSE_COMMONMARK_FLAG_DECODED;
        d_internal_cm_append(_s->root,
                             node);
    }
    else
    {
        _s->failed = true;
    }

    _s->pos = start + 1u + used;

    return;
}

/**
 * @brief Decodes the character references in a text, and nothing else, as
 *        an autolink's are.
 *
 * @param[in,out] _s     the subject, whose reader's storage takes it.
 * @param[in]     _pre   bytes to put before it; may be NULL with 0.
 * @param[in]     _n     their count.
 * @param[in]     _text  the text.
 * @param[in]     _size  its bytes.
 * @param[out]    _out   the result.
 */
static
void
d_internal_cm_decode_refs(
    struct dj_internal_cm_subject* _s,
    const char*                    _pre,
    uint32_t                       _n,
    const char*                    _text,
    uint32_t                       _size,
    struct dj_internal_cm_text*    _out
)
{
    char*    out  = (char*)d_internal_cm_take(_s->reader,
                                              _n + _size + 8u,
                                              "text");
    uint32_t i    = 0u;
    uint32_t w    = _n;
    uint32_t used = 0u;
    uint32_t k    = 0u;

    _out->data = NULL;
    _out->size = 0u;

    // no room for the copy
    if (out == NULL)
    {
        _s->failed = true;

        return;
    }

    // the prefix: mailto: for an email address
    if (_n > 0u)
    {
        memcpy(out,
               _pre,
               (size_t)_n);
    }

    // each character, references decoded
    while (i < _size)
    {
        // a reference, decoded where it is one
        if ( (_text[i] == '&') &&
             ( (k = d_internal_cm_reference(_text + i + 1,
                                            _size - i - 1u,
                                            out + w,
                                            &used)) != 0u ) )
        {
            w += k;
            i += used + 1u;
            continue;
        }

        out[w++] = _text[i++];
    }

    _out->data = out;
    _out->size = w;

    return;
}

/**
 * @brief An autolink: a link to what stands between the < and the >, with
 *        that as its text, references decoded in both; an email address's
 *        destination begins mailto:.
 *
 * @param[in,out] _s      the subject, at the <.
 * @param[in]     _size   the autolink's bytes after the <, its > among them.
 * @param[in]     _email  whether it is an email address.
 */
static
void
d_internal_cm_autolink(
    struct dj_internal_cm_subject* _s,
    uint32_t                       _size,
    bool                           _email
)
{
    const uint32_t             start = _s->pos;
    const char* const          rest  = _s->text + start + 1u;
    struct dj_internal_cm_text url   = {0};
    struct dj_internal_cm_text text  = {0};

    d_internal_cm_decode_refs(_s,
                              _email ? "mailto:" : NULL,
                              _email ? 7u : 0u,
                              rest,
                              _size - 1u,
                              &url);
    d_internal_cm_decode_refs(_s,
                              NULL,
                              0u,
                              rest,
                              _size - 1u,
                              &text);

    struct dj_internal_cm_inline* const link =
        d_internal_cm_make(_s,
                           (uint8_t)D_PARSE_COMMONMARK_NODE_LINK,
                           start,
                           start + 1u + _size,
                           url.data,
                           url.size);
    struct dj_internal_cm_inline* const node =
        d_internal_cm_make(_s,
                           (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT,
                           start + 1u,
                           start + _size,
                           text.data,
                           text.size);

    // the storage is full
    if ( (link == NULL)      ||
         (node == NULL)      ||
         (url.data == NULL)  ||
         (text.data == NULL) )
    {
        _s->failed = true;

        return;
    }

    link->flags = (uint16_t)(D_PARSE_COMMONMARK_FLAG_AUTOLINK |
                             (_email ? D_PARSE_COMMONMARK_FLAG_EMAIL : 0u));
    d_internal_cm_append(_s->root,
                         link);
    d_internal_cm_append(link,
                         node);
    _s->pos = start + 1u + _size;

    return;
}

/**
 * @brief An autolink, raw HTML, or a < as text.
 *
 * @param[in,out] _s  the subject, at the <.
 */
static
void
d_internal_cm_pointy(
    struct dj_internal_cm_subject* _s
)
{
    const uint32_t    start = _s->pos;
    const char* const rest  = _s->text + start + 1u;
    const uint32_t    left  = _s->size - start - 1u;
    const uint32_t    uri   = d_internal_cm_scan_uri(rest,
                                                     left);
    const uint32_t    email = (uri == 0u)
                              ? d_internal_cm_scan_email(rest,
                                                         left)
                              : 0u;

    // an autolink, to a URI or to an email address
    if ( (uri != 0u) ||
         (email != 0u) )
    {
        d_internal_cm_autolink(_s,
                               (uri != 0u) ? uri : email,
                               (email != 0u));

        return;
    }

    const uint32_t html = d_internal_cm_scan_html(rest,
                                                  left);

    // raw HTML
    if (html != 0u)
    {
        struct dj_internal_cm_inline* const node =
            d_internal_cm_make(_s,
                               (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_INLINE,
                               start,
                               start + 1u + html,
                               _s->text + start,
                               html + 1u);

        // made, where the storage had room
        if (node != NULL)
        {
            d_internal_cm_append(_s->root,
                                 node);
        }

        _s->pos = start + 1u + html;

        return;
    }

    // a < alone is text
    (void)d_internal_cm_text(_s,
                             start,
                             start + 1u);
    _s->pos = start + 1u;

    return;
}


//==============================================================================
// 3.  EMPHASIS
//==============================================================================

/**
 * @brief The code point before a place in the text; a line feed at its start.
 *
 * @param[in] _s   the subject.
 * @param[in] _at  the place.
 * @return the code point.
 */
static
uint32_t
d_internal_cm_before(
    const struct dj_internal_cm_subject* _s,
    uint32_t                             _at
)
{
    uint32_t back = _at;
    uint32_t code = '\n';

    // the text's start: a line ending's place
    if (_at == 0u)
    {
        return '\n';
    }

    // back to the character's first byte
    do
    {
        back -= 1u;
    } while ( (back > 0u)                        &&
              ((_s->text[back] & 0xC0) == 0x80)  &&
              (_at - back < 4u) );

    // bytes that are no UTF-8 count as one character, not whitespace
    if (d_internal_cm_utf8(_s->text + back,
                           _at - back,
                           &code) != _at - back)
    {
        return '\n';
    }

    return code;
}

/**
 * @brief The code point at a place in the text; a line feed past its end.
 *
 * @param[in] _s   the subject.
 * @param[in] _at  the place.
 * @return the code point.
 */
static
uint32_t
d_internal_cm_after(
    const struct dj_internal_cm_subject* _s,
    uint32_t                             _at
)
{
    uint32_t code = '\n';

    // the text's end: a line ending's place
    if ( (_at >= _s->size) ||
         (d_internal_cm_utf8(_s->text + _at,
                             _s->size - _at,
                             &code) == 0u) )
    {
        return '\n';
    }

    return code;
}

/**
 * @brief A run of * or _: its text, and a delimiter where it can open or
 *        close emphasis, as the flanking rules say.
 *
 * @param[in,out] _s  the subject, at the run.
 */
static
void
d_internal_cm_delim_run(
    struct dj_internal_cm_subject* _s
)
{
    const uint32_t start  = _s->pos;
    const int      c      = d_internal_cm_at(_s,
                                             start);
    const uint32_t before = d_internal_cm_before(_s,
                                                 start);

    // the run's length
    while (d_internal_cm_at(_s,
                            _s->pos) == c)
    {
        _s->pos += 1u;
    }

    const uint32_t after = d_internal_cm_after(_s,
                                               _s->pos);
    const bool     left  = ( (!d_internal_cm_is_space(after)) &&
                             ( (!d_internal_cm_is_punct(after))  ||
                               (d_internal_cm_is_space(before))  ||
                               (d_internal_cm_is_punct(before)) ) );
    const bool     right = ( (!d_internal_cm_is_space(before)) &&
                             ( (!d_internal_cm_is_punct(before))  ||
                               (d_internal_cm_is_space(after))    ||
                               (d_internal_cm_is_punct(after)) ) );

    // an underscore opens or closes only at a word's edge
    const bool open  = (c == '_')
                       ? ( (left) &&
                           ( (!right) ||
                             (d_internal_cm_is_punct(before)) ) )
                       : left;
    const bool close = (c == '_')
                       ? ( (right) &&
                           ( (!left) ||
                             (d_internal_cm_is_punct(after)) ) )
                       : right;

    struct dj_internal_cm_inline* node = d_internal_cm_text(_s,
                                                            start,
                                                            _s->pos);

    // text alone: the storage is full, or the run can neither open nor
    // close
    if ( (node == NULL) ||
         ( (!open) &&
           (!close) ) )
    {
        return;
    }

    struct dj_internal_cm_delim* const delim =
        (struct dj_internal_cm_delim*)d_internal_cm_take(
            _s->reader,
            (uint32_t)sizeof(struct dj_internal_cm_delim),
            "inlines");

    // the storage is full
    if (delim == NULL)
    {
        _s->failed = true;

        return;
    }

    delim->node      = node;
    delim->position  = _s->pos;
    delim->length    = _s->pos - start;
    delim->c         = (uint8_t)c;
    delim->can_open  = open ? 1u : 0u;
    delim->can_close = close ? 1u : 0u;
    delim->prev      = _s->last_delim;

    // after the last delimiter, or as the first
    if (_s->last_delim != NULL)
    {
        _s->last_delim->next = delim;
    }

    _s->last_delim = delim;

    return;
}

/**
 * @brief Takes a delimiter off the stack.
 *
 * @param[in,out] _s      the subject.
 * @param[in,out] _delim  the delimiter.
 */
static
void
d_internal_cm_remove_delim(
    struct dj_internal_cm_subject* _s,
    struct dj_internal_cm_delim*   _delim
)
{
    // its next, or the stack's top
    if (_delim->next != NULL)
    {
        _delim->next->prev = _delim->prev;
    }
    else
    {
        _s->last_delim = _delim->prev;
    }

    // its previous
    if (_delim->prev != NULL)
    {
        _delim->prev->next = _delim->next;
    }

    return;
}

/**
 * @brief Makes emphasis of an opener and a closer: one or two of each
 *        delimiter's characters, around the inlines between them.
 *
 * @param[in,out] _s       the subject.
 * @param[in,out] _opener  the opener.
 * @param[in,out] _closer  the closer.
 * @return the delimiter to go on from.
 */
static
struct dj_internal_cm_delim*
d_internal_cm_insert_emph(
    struct dj_internal_cm_subject* _s,
    struct dj_internal_cm_delim*   _opener,
    struct dj_internal_cm_delim*   _closer
)
{
    struct dj_internal_cm_inline* open  = _opener->node;
    struct dj_internal_cm_inline* close = _closer->node;
    struct dj_internal_cm_inline* next  = NULL;
    struct dj_internal_cm_delim*  delim = NULL;
    uint32_t                      use   = ( (open->size >= 2u) &&
                                            (close->size >= 2u) ) ? 2u : 1u;

    struct dj_internal_cm_inline* emph =
        d_internal_cm_make(_s,
                           (uint8_t)((use == 2u)
                                     ? D_PARSE_COMMONMARK_NODE_STRONG
                                     : D_PARSE_COMMONMARK_NODE_EMPH),
                           open->end - use,
                           close->start + use,
                           NULL,
                           0u);

    // the storage is full
    if (emph == NULL)
    {
        return NULL;
    }

    // the opener keeps its first characters, the closer its last
    open->size   -= use;
    open->end    -= use;
    close->text  += use;
    close->size  -= use;
    close->start += use;

    // the delimiters between them are spent
    for (delim = _closer->prev;
         ( (delim != NULL) &&
           (delim != _opener) );
         delim = _closer->prev)
    {
        d_internal_cm_remove_delim(_s,
                                   delim);
    }

    // the inlines between the delimiters move into the emphasis
    for (struct dj_internal_cm_inline* node = open->next;
         ( (node != NULL) &&
           (node != close) );
         node = next)
    {
        next = node->next;
        d_internal_cm_unlink(node);
        d_internal_cm_append(emph,
                             node);
    }

    d_internal_cm_insert_after(open,
                               emph);

    // an opener used up goes
    if (open->size == 0u)
    {
        d_internal_cm_unlink(open);
        d_internal_cm_remove_delim(_s,
                                   _opener);
    }

    // and a closer used up
    if (close->size == 0u)
    {
        next = NULL;
        delim = _closer->next;
        d_internal_cm_unlink(close);
        d_internal_cm_remove_delim(_s,
                                   _closer);

        return delim;
    }

    return _closer;
}

/**
 * @brief The slot of the lowest opener a closer may look back to: by its
 *        character, whether it can open, and its length modulo 3.
 *
 * @param[in] _closer  the closer.
 * @return 0 to 11.
 */
static
uint32_t
d_internal_cm_bottom_slot(
    const struct dj_internal_cm_delim* _closer
)
{
    return ((_closer->c == '*') ? 6u : 0u) +
           ((_closer->can_open != 0u) ? 3u : 0u) +
           (_closer->length % 3u);
}

/**
 * @brief The nearest opener a closer may match, above a bottom, as the rule
 *        of three allows.
 *
 * @param[in] _closer  the closer.
 * @param[in] _bottom  the lowest position an opener may stand at.
 * @return the opener; NULL for none.
 */
static
struct dj_internal_cm_delim*
d_internal_cm_find_opener(
    struct dj_internal_cm_delim* _closer,
    uint32_t                     _bottom
)
{
    // down the stack to the bottom
    for (struct dj_internal_cm_delim* opener = _closer->prev;
         ( (opener != NULL) &&
           (opener->position >= _bottom) );
         opener = opener->prev)
    {
        // a match: the same character, and no sum of lengths that is a multiple
        // of three unless both are
        if ( (opener->can_open != 0u)   &&
             (opener->c == _closer->c)  &&
             ( (!( (_closer->can_open != 0u) ||
                   (opener->can_close != 0u) ))  ||
               ((_closer->length % 3u) == 0u)    ||
               (((opener->length + _closer->length) % 3u) != 0u) ) )
        {
            return opener;
        }
    }

    return NULL;
}

/**
 * @brief Matches the delimiters above a position into emphasis, then takes
 *        them all off the stack.
 *
 * @param[in,out] _s       the subject.
 * @param[in]     _bottom  the lowest position a delimiter may stand at.
 */
static
void
d_internal_cm_process_emphasis(
    struct dj_internal_cm_subject* _s,
    uint32_t                       _bottom
)
{
    struct dj_internal_cm_delim* closer      = NULL;
    struct dj_internal_cm_delim* opener      = NULL;
    struct dj_internal_cm_delim* old         = NULL;
    uint32_t                     bottoms[12] = {0};
    uint32_t                     k           = 0u;

    // each slot's bottom
    for (k = 0u; k < 12u; ++k)
    {
        bottoms[k] = _bottom;
    }

    // back to the first delimiter above the bottom
    for (struct dj_internal_cm_delim* candidate = _s->last_delim;
         ( (candidate != NULL) &&
           (candidate->position >= _bottom) );
         candidate = candidate->prev)
    {
        closer = candidate;
    }

    // each closer, up the stack
    while ( (closer != NULL) &&
            (!_s->failed) )
    {
        // not a closer
        if (closer->can_close == 0u)
        {
            closer = closer->next;
            continue;
        }

        k      = d_internal_cm_bottom_slot(closer);
        opener = d_internal_cm_find_opener(closer,
                                           bottoms[k]);
        old    = closer;
        closer = (opener != NULL) ? d_internal_cm_insert_emph(_s,
                                                              opener,
                                                              closer)
                                  : closer->next;

        // no opener: the next closer
        if (opener == NULL)
        {
            bottoms[k] = old->position;

            // a closer that cannot open goes; one that can stays as an opener
            if (old->can_open == 0u)
            {
                d_internal_cm_remove_delim(_s,
                                           old);
            }
        }
    }

    // the delimiters above the bottom go
    while ( (_s->last_delim != NULL) &&
            (_s->last_delim->position >= _bottom) )
    {
        d_internal_cm_remove_delim(_s,
                                   _s->last_delim);
    }

    return;
}


//==============================================================================
// 4.  LINKS AND IMAGES
//==============================================================================

/**
 * @brief Pushes a [ or ![: its text, and a bracket.
 *
 * @param[in,out] _s      the subject, at the [ or the !.
 * @param[in]     _image  true for ![.
 */
static
void
d_internal_cm_open_bracket(
    struct dj_internal_cm_subject* _s,
    bool                           _image
)
{
    const uint32_t start = _s->pos;

    _s->pos += _image ? 2u : 1u;

    struct dj_internal_cm_inline* const  node    = d_internal_cm_text(_s,
                                                                      start,
                                                                      _s->pos);
    struct dj_internal_cm_bracket* const bracket =
        (struct dj_internal_cm_bracket*)d_internal_cm_take(
            _s->reader,
            (uint32_t)sizeof(struct dj_internal_cm_bracket),
            "inlines");

    // the storage is full
    if ( (node == NULL) ||
         (bracket == NULL) )
    {
        _s->failed = true;

        return;
    }

    // on top of the bracket stack
    if (_s->last_bracket != NULL)
    {
        _s->last_bracket->bracket_after = 1u;
    }

    bracket->prev     = _s->last_bracket;
    bracket->node     = node;
    bracket->position = _s->pos;
    bracket->image    = _image ? 1u : 0u;
    _s->last_bracket  = bracket;

    return;
}

/**
 * @brief An inline link's destination and title after a ], in parentheses.
 *
 * @param[in,out] _s     the subject, after the ].
 * @param[out]    _link  the link's destination and title, decoded.
 * @return true where they stand there; the subject after the ).
 */
static
bool
d_internal_cm_inline_link(
    struct dj_internal_cm_subject* _s,
    struct dj_internal_cm_inline*  _link
)
{
    struct dj_internal_cm_text url = {0};
    struct dj_internal_cm_text out = {0};
    uint32_t                   at  = _s->pos + 1u;

    // no ( after the ]
    if (d_internal_cm_at(_s,
                         _s->pos) != '(')
    {
        return false;
    }

    at += d_internal_cm_scan_spacechars(_s->text + at,
                                        _s->size - at);
    const int32_t n = d_internal_cm_scan_url(_s->text + at,
                                             _s->size - at,
                                             &url);

    // no destination
    if (n < 0)
    {
        return false;
    }

    const uint32_t end_url = at + (uint32_t)n;
    const uint32_t title =
        end_url + d_internal_cm_scan_spacechars(_s->text + end_url,
                                                _s->size - end_url);
    const uint32_t end_title =
        (title == end_url) ? title
        : title + d_internal_cm_scan_title(_s->text + title,
                                           _s->size - title);
    const uint32_t end = end_title +
                         d_internal_cm_scan_spacechars(_s->text + end_title,
                                                       _s->size - end_title);

    // no ) after the destination and its title
    if (d_internal_cm_at(_s,
                         end) != ')')
    {
        return false;
    }

    (void)d_internal_cm_unescape(_s->reader,
                                 url.data,
                                 url.size,
                                 &out);
    _link->text = out.data;
    _link->size = out.size;

    // a title
    if (end_title > title)
    {
        (void)d_internal_cm_unescape(_s->reader,
                                     _s->text + title + 1u,
                                     end_title - title - 2u,
                                     &out);
        _link->title      = out.data;
        _link->title_size = out.size;
        _link->flags      = (uint16_t)(_link->flags |
                                       D_PARSE_COMMONMARK_FLAG_TITLED);
    }

    _s->pos = end + 1u;

    return true;
}

/**
 * @brief The reference definition a label names.
 *
 * @param[in,out] _s      the subject.
 * @param[in]     _label  the label as written.
 * @param[in]     _size   its bytes.
 * @return the definition; NULL for none.
 */
static
const struct dj_internal_cm_ref*
d_internal_cm_lookup(
    struct dj_internal_cm_subject* _s,
    const char*                    _label,
    uint32_t                       _size
)
{
    const struct dj_internal_cm_refs* refs =
        (const struct dj_internal_cm_refs*)_s->reader->references;
    struct dj_internal_cm_text        key  = {0};
    uint32_t                          hash = 2166136261u;

    // no definitions, or no label
    if ( (refs == NULL)           ||
         (refs->buckets == NULL)  ||
         (!d_internal_cm_normalize(_s->reader,
                                   _label,
                                   _size,
                                   &key)) )
    {
        return NULL;
    }

    // the label's FNV-1a hash, which picks its bucket
    for (uint32_t i = 0u; i < key.size; ++i)
    {
        hash = (hash ^ (unsigned char)key.data[i]) * 16777619u;
    }

    const uint32_t slot = hash & refs->mask;

    // the bucket's chain, for the definition with this label
    for (const struct dj_internal_cm_ref* ref = refs->buckets[slot];
         ref != NULL;
         ref = ref->chain)
    {
        // this label
        if ( (ref->hash == hash)            &&
             (ref->label_size == key.size)  &&
             (memcmp(ref->label,
                     key.data,
                     (size_t)key.size) == 0) )
        {
            return ref;
        }
    }

    return NULL;
}

/**
 * @brief A reference link's definition after a ]: a full or collapsed
 *        reference's label, or a shortcut's own text.
 *
 * @param[in,out] _s        the subject, after the ].
 * @param[in]     _bracket  the bracket the link text began at.
 * @param[out]    _link     the link's destination and title.
 * @return true where a definition gives them.
 */
static
bool
d_internal_cm_reference_link(
    struct dj_internal_cm_subject*       _s,
    const struct dj_internal_cm_bracket* _bracket,
    struct dj_internal_cm_inline*        _link
)
{
    struct dj_internal_cm_text label = {0};
    uint32_t                   after = _s->pos;

    uint32_t n = d_internal_cm_scan_label(_s->text + after,
                                          _s->size - after,
                                          &label);

    // a full or collapsed reference: the label in brackets after it
    if (n != 0u)
    {
        _s->pos = after + n;
    }

    // a shortcut's or a collapsed reference's label is the link text
    if ( ( (n == 0u) ||
           (label.size == 0u) ) &&
         (_bracket->bracket_after == 0u) )
    {
        label.data = _s->text + _bracket->position;
        label.size = after - 1u - _bracket->position;
        n          = 1u;
    }

    const struct dj_internal_cm_ref* ref =
        (n != 0u) ? d_internal_cm_lookup(_s,
                                         label.data,
                                         label.size)
                  : NULL;

    // no definition of the label
    if (ref == NULL)
    {
        _s->pos = after;

        return false;
    }

    _link->text       = ref->url;
    _link->size       = ref->url_size;
    _link->title      = ref->title;
    _link->title_size = ref->title_size;
    _link->flags      = (uint16_t)(D_PARSE_COMMONMARK_FLAG_REFERENCE |
                                   ((ref->titled != 0u)
                                    ? D_PARSE_COMMONMARK_FLAG_TITLED : 0u));

    return true;
}

/**
 * @brief A ]: a link or an image where its bracket and what follows make
 *        one, else a ] as text.
 *
 * @param[in,out] _s  the subject, at the ].
 */
static
void
d_internal_cm_close_bracket(
    struct dj_internal_cm_subject* _s
)
{
    struct dj_internal_cm_bracket* bracket = _s->last_bracket;
    struct dj_internal_cm_inline*  node    = NULL;
    struct dj_internal_cm_inline*  next    = NULL;
    uint32_t                       start   = _s->pos;

    _s->pos += 1u;

    // a [ a link has since passed may open no link
    if ( (bracket == NULL) ||
         ( (bracket->image == 0u) &&
           (bracket->position < _s->link_floor) ) )
    {
        // the nearest bracket opened
        if (bracket != NULL)
        {
            _s->last_bracket = bracket->prev;
        }

        (void)d_internal_cm_text(_s,
                                 start,
                                 start + 1u);

        return;
    }

    struct dj_internal_cm_inline* link =
        d_internal_cm_make(_s,
                           (uint8_t)((bracket->image != 0u)
                                     ? D_PARSE_COMMONMARK_NODE_IMAGE
                                     : D_PARSE_COMMONMARK_NODE_LINK),
                           bracket->node->start,
                           0u,
                           NULL,
                           0u);

    // the storage is full
    if (link == NULL)
    {
        return;
    }

    // neither an inline link nor a reference
    if ( (!d_internal_cm_inline_link(_s,
                                     link)) &&
         (!d_internal_cm_reference_link(_s,
                                        bracket,
                                        link)) )
    {
        _s->last_bracket = bracket->prev;
        _s->pos          = start + 1u;
        (void)d_internal_cm_text(_s,
                                 start,
                                 start + 1u);

        return;
    }

    // the link text: everything after the bracket's own text
    link->end = _s->pos;
    d_internal_cm_insert_after(bracket->node,
                               link);

    // each inline after the bracket's moves into the link
    for (node = link->next; node != NULL; node = next)
    {
        next = node->next;
        d_internal_cm_unlink(node);
        d_internal_cm_append(link,
                             node);
    }

    d_internal_cm_unlink(bracket->node);
    d_internal_cm_process_emphasis(_s,
                                   bracket->position);
    _s->last_bracket = bracket->prev;

    // a link may not hold a link: the brackets before it may open none
    if (bracket->image == 0u)
    {
        _s->link_floor = bracket->position;
    }

    return;
}


//==============================================================================
// 5.  THE TEXT, LEFT TO RIGHT
//==============================================================================

/**
 * @brief Whether a byte may begin something other than plain text.
 *
 * @param[in] _c  the byte.
 * @return true for a line feed, `, \, &, <, *, _, [, ], !.
 */
static
bool
d_internal_cm_is_special(
    int _c
)
{
    // the characters that may begin an inline other than text
    switch (_c)
    {
        case '\n': case '`': case '\\': case '&': case '<':
        case '*':  case '_': case '[':  case ']': case '!':
            return true;
        default:
            return false;
    }
}

/**
 * @brief Plain text to the next special byte; its trailing spaces before a
 *        line ending left to the break.
 *
 * @param[in,out] _s  the subject.
 */
static
void
d_internal_cm_plain(
    struct dj_internal_cm_subject* _s
)
{
    uint32_t start = _s->pos;

    // to the next special character, or a line ending
    do
    {
        _s->pos += 1u;
    } while ( (_s->pos < _s->size) &&
              (!d_internal_cm_is_special((unsigned char)_s->text[_s->pos])) );

    uint32_t end = _s->pos;

    // a line ending ends the text
    if (d_internal_cm_at(_s,
                         _s->pos) == '\n')
    {
        // its trailing spaces go to the line ending
        while ( (end > start) &&
                (_s->text[end - 1u] == ' ') )
        {
            end -= 1u;
        }
    }

    // text, where any is left
    if (end > start)
    {
        (void)d_internal_cm_text(_s,
                                 start,
                                 end);
    }

    return;
}

/**
 * @brief Reads one inline at the subject's place.
 *
 * @param[in,out] _s  the subject.
 */
static
void
d_internal_cm_parse_one(
    struct dj_internal_cm_subject* _s
)
{
    // each special character begins its own inline
    switch (_s->text[_s->pos])
    {
        case '\n': d_internal_cm_newline(_s);        break;
        case '`':  d_internal_cm_backticks(_s);      break;
        case '\\': d_internal_cm_backslash(_s);      break;
        case '&':  d_internal_cm_ampersand(_s);      break;
        case '<':  d_internal_cm_pointy(_s);         break;
        case '*':
        case '_':  d_internal_cm_delim_run(_s);      break;
        case '[':  d_internal_cm_open_bracket(_s,
                                              false); break;
        case ']':  d_internal_cm_close_bracket(_s);  break;
        case '!':
            // ![ opens an image
            if (d_internal_cm_at(_s,
                                 _s->pos + 1u) == '[')
            {
                d_internal_cm_open_bracket(_s,
                                           true);
            }
            else
            {
                (void)d_internal_cm_text(_s,
                                         _s->pos,
                                         _s->pos + 1u);
                _s->pos += 1u;
            }

            break;
        default:   d_internal_cm_plain(_s);          break;
    }

    return;
}

/**
 * @brief Joins each run of adjacent text under a parent into one node,
 *        drops empty text, and does the same under each child.
 *
 * @param[in,out] _s       the subject.
 * @param[in,out] _parent  the parent.
 */
static
void
d_internal_cm_join_text(
    struct dj_internal_cm_subject* _s,
    struct dj_internal_cm_inline*  _parent
)
{
    struct dj_internal_cm_inline* node   = _parent->first;
    struct dj_internal_cm_inline* next   = NULL;
    char*                         joined = NULL;

    // each inline, adjacent texts joined
    while ( (node != NULL) &&
            (!_s->failed) )
    {
        next = node->next;

        // an empty text goes
        if ( (node->type == (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT) &&
             (node->size == 0u) )
        {
            d_internal_cm_unlink(node);
        }
        else if ( (node->type == (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT)  &&
                  (next != NULL)                                         &&
                  (next->type == (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT) )
        {
            // text that does not adjoin in the leaf's text needs a copy
            if (node->text + node->size != next->text)
            {
                joined = (char*)d_internal_cm_take(_s->reader,
                                                   node->size + next->size
                                                   + 1u,
                                                   "text");

                // no room for the copy
                if (joined == NULL)
                {
                    _s->failed = true;

                    return;
                }

                memcpy(joined,
                       node->text,
                       (size_t)node->size);
                memcpy(joined + node->size,
                       next->text,
                       (size_t)next->size);
                node->text = joined;
            }

            node->size  += next->size;
            node->end    = next->end;
            node->flags  = (uint16_t)(node->flags | next->flags);
            d_internal_cm_unlink(next);
            continue;
        }
        else if (node->first != NULL)
        {
            d_internal_cm_join_text(_s,
                                    node);
        }

        node = next;
    }

    return;
}

/*
d_internal_cm_read_inlines
  A leaf's text, trimmed at its end, read into inlines.
*/
bool
d_internal_cm_read_inlines(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_internal_cm_block*       _block
)
{
    _block->read = 1u;

    // the leaf's text, assembled once
    if (_block->text == NULL)
    {
        return true;
    }

    struct dj_internal_cm_subject* const s =
        (struct dj_internal_cm_subject*)d_internal_cm_take(
            _reader,
            (uint32_t)sizeof(struct dj_internal_cm_subject),
            "inlines");

    // the storage is full
    if (s == NULL)
    {
        return false;
    }

    s->reader = _reader;
    s->text   = _block->text;
    s->size   = _block->size;
    s->root   = d_internal_cm_make(s,
                                   (uint8_t)D_PARSE_COMMONMARK_NODE_NONE,
                                   0u,
                                   0u,
                                   NULL,
                                   0u);

    // its leading spaces and tabs are no part of it, nor its trailing space
    // and line endings
    while ( (s->pos < s->size) &&
            ( (s->text[s->pos] == ' ') ||
              (s->text[s->pos] == '\t') ) )
    {
        s->pos += 1u;
    }

    // the leaf's trailing whitespace left out
    while ( (s->size > 0u) &&
            ( (s->text[s->size - 1u] == ' ')   ||
              (s->text[s->size - 1u] == '\t')  ||
              (s->text[s->size - 1u] == '\n') ) )
    {
        s->size -= 1u;
    }

    // each inline, to the text's end
    while ( (s->root != NULL)   &&
            (s->pos < s->size)  &&
            (!s->failed) )
    {
        d_internal_cm_parse_one(s);
    }

    // the storage failed
    if ( (s->root == NULL) ||
         (s->failed) )
    {
        return false;
    }

    d_internal_cm_process_emphasis(s,
                                   0u);
    d_internal_cm_join_text(s,
                            s->root);

    // each inline's span, from its bytes
    for (struct dj_internal_cm_inline* node = s->root->first;
         node != NULL;
         node = node->next)
    {
        node->parent = NULL;
    }

    _block->inlines = s->root->first;

    return ( (!s->failed) &&
             (_reader->state != (uint8_t)D_INTERNAL_CM_FAILED) );
}


//==============================================================================
// 6.  REFERENCE DEFINITIONS
//==============================================================================

/**
 * @brief Spaces and tabs, at most one line ending, then spaces and tabs.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    where to begin.
 * @return where they end.
 */
static
uint32_t
d_internal_cm_spnl(
    const char* _text,
    uint32_t    _size,
    uint32_t    _at
)
{
    // spaces and tabs
    while ( (_at < _size) &&
            ( (_text[_at] == ' ') ||
              (_text[_at] == '\t') ) )
    {
        _at += 1u;
    }

    // at most one line ending
    if ( (_at < _size) &&
         (_text[_at] == '\n') )
    {
        _at += 1u;
    }

    // and spaces and tabs after it
    while ( (_at < _size) &&
            ( (_text[_at] == ' ') ||
              (_text[_at] == '\t') ) )
    {
        _at += 1u;
    }

    return _at;
}

/**
 * @brief Whether only spaces and tabs stand before a line's end, from a
 *        place; where its end is.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its bytes.
 * @param[in]  _at    the place.
 * @param[out] _end   after the line ending, or the text's end.
 * @return true where they do.
 */
static
bool
d_internal_cm_line_end(
    const char* _text,
    uint32_t    _size,
    uint32_t    _at,
    uint32_t*   _end
)
{
    // spaces and tabs
    while ( (_at < _size) &&
            ( (_text[_at] == ' ') ||
              (_text[_at] == '\t') ) )
    {
        _at += 1u;
    }

    // the text's end ends the line
    if (_at >= _size)
    {
        *_end = _size;

        return true;
    }

    *_end = _at + 1u;

    return (_text[_at] == '\n');
}

/**
 * @brief Keeps a definition: its label normalized, its destination and
 *        title decoded.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _label   the label as written.
 * @param[in]     _url     the destination as written.
 * @param[in]     _title   the title, without its delimiters; NULL for none.
 * @param[in]     _tsize   its bytes.
 */
static
void
d_internal_cm_keep_reference(
    struct dj_parse_commonmark_reader* _reader,
    const struct dj_internal_cm_text*  _label,
    const struct dj_internal_cm_text*  _url,
    const char*                        _title,
    uint32_t                           _tsize
)
{
    struct dj_internal_cm_refs* refs = (struct dj_internal_cm_refs*)
                                       _reader->references;
    struct dj_internal_cm_text  text = {0};

    // the definitions' list, made with the first
    if (refs == NULL)
    {
        refs = (struct dj_internal_cm_refs*)d_internal_cm_take(
                   _reader,
                   (uint32_t)sizeof(*refs),
                   "definitions");
        _reader->references = refs;
    }

    struct dj_internal_cm_ref* const ref =
        (struct dj_internal_cm_ref*)d_internal_cm_take(
            _reader,
            (uint32_t)sizeof(struct dj_internal_cm_ref),
            "definitions");

    // the storage is full
    if ( (refs == NULL)  ||
         (ref == NULL)   ||
         (!d_internal_cm_normalize(_reader,
                                   _label->data,
                                   _label->size,
                                   &text)) )
    {
        return;
    }

    ref->label      = text.data;
    ref->label_size = text.size;
    ref->hash       = 2166136261u;

    // the label's FNV-1a hash
    for (uint32_t i = 0u; i < text.size; ++i)
    {
        ref->hash = (ref->hash ^ (unsigned char)text.data[i]) * 16777619u;
    }

    (void)d_internal_cm_unescape(_reader,
                                 _url->data,
                                 _url->size,
                                 &text);
    ref->url      = d_internal_cm_copy(_reader,
                                       text.data,
                                       text.size);
    ref->url_size = text.size;

    // a title
    if (_title != NULL)
    {
        (void)d_internal_cm_unescape(_reader,
                                     _title,
                                     _tsize,
                                     &text);
        ref->title      = d_internal_cm_copy(_reader,
                                             text.data,
                                             text.size);
        ref->title_size = text.size;
        ref->titled     = 1u;
    }

    // after the last definition, or as the first
    if (refs->last != NULL)
    {
        refs->last->next = ref;
    }
    else
    {
        refs->first = ref;
    }

    refs->last   = ref;
    refs->count += 1u;

    return;
}

/*
d_internal_cm_read_reference
  [label]: destination "title", each part where the specification allows it.
*/
uint32_t
d_internal_cm_read_reference(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size
)
{
    struct dj_internal_cm_text label = {0};
    struct dj_internal_cm_text url   = {0};
    uint32_t                   title = 0u;
    uint32_t                   t     = 0u;
    uint32_t                   end   = 0u;

    uint32_t at = d_internal_cm_scan_label(_text,
                                           _size,
                                           &label);

    // no label, or no colon after it
    if ( (at == 0u)          ||
         (label.size == 0u)  ||
         (at >= _size)       ||
         (_text[at] != ':') )
    {
        return 0u;
    }

    at = d_internal_cm_spnl(_text,
                            _size,
                            at + 1u);
    const int32_t n = d_internal_cm_scan_url(_text + at,
                                             _size - at,
                                             &url);

    // no destination
    if (n < 0)
    {
        return 0u;
    }

    const uint32_t before = at + (uint32_t)n;
    at     = d_internal_cm_spnl(_text,
                                _size,
                                before);

    // a title must follow whitespace
    if (at != before)
    {
        t     = d_internal_cm_scan_title(_text + at,
                                         _size - at);
        title = at;
    }

    // after the title only space, to the line's end; else try without it
    if ( (t == 0u) ||
         (!d_internal_cm_line_end(_text,
                                  _size,
                                  title + t,
                                  &end)) )
    {
        t = 0u;

        // a title not alone on its line's rest: the definition ends before it
        if (!d_internal_cm_line_end(_text,
                                    _size,
                                    before,
                                    &end))
        {
            return 0u;
        }
    }

    d_internal_cm_keep_reference(_reader,
                                 &label,
                                 &url,
                                 (t != 0u) ? _text + title + 1u : NULL,
                                 (t != 0u) ? t - 2u : 0u);

    return end;
}

/*
d_internal_cm_index_references
  The definitions in buckets by their label's hash, the first of a label
kept.
*/
bool
d_internal_cm_index_references(
    struct dj_parse_commonmark_reader* _reader
)
{
    struct dj_internal_cm_refs* refs    = (struct dj_internal_cm_refs*)
                                          _reader->references;
    struct dj_internal_cm_ref*  seen    = NULL;
    uint32_t                    buckets = 16u;
    uint32_t                    k       = 0u;

    // no definitions, or the storage failed
    if ( (refs == NULL) ||
         (refs->count == 0u) )
    {
        return true;
    }

    // buckets enough for half full at most
    while ( (buckets < refs->count * 2u) &&
            (buckets < 0x10000000u) )
    {
        buckets *= 2u;
    }

    refs->buckets = (struct dj_internal_cm_ref**)d_internal_cm_take(
                        _reader,
                        buckets * (uint32_t)sizeof(struct dj_internal_cm_ref*),
                        "definitions");

    // the storage is full
    if (refs->buckets == NULL)
    {
        return false;
    }

    refs->mask = buckets - 1u;

    // each definition
    for (struct dj_internal_cm_ref* ref = refs->first;
         ref != NULL;
         ref = ref->next)
    {
        k = ref->hash & refs->mask;

        // the label's chain
        for (seen = refs->buckets[k]; seen != NULL; seen = seen->chain)
        {
            // the first definition of a label stands
            if ( (seen->label_size == ref->label_size) &&
                 (memcmp(seen->label,
                         ref->label,
                         (size_t)ref->label_size) == 0) )
            {
                break;
            }
        }

        // the first definition of a label stands
        if (seen == NULL)
        {
            ref->chain       = refs->buckets[k];
            refs->buckets[k] = ref;
        }
    }

    return true;
}
