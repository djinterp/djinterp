/*******************************************************************************
* djinterp [parse.mdoc]                                             mdoc_macro.c
*
* The mdoc reader's parser: a page's lines read into mdoc(7)'s nodes.
*   SCOPES. Each open node knows what closes it. A block's head, an in-line
* macro, a partial-implicit block and its body close at the end of their
* line; an explicit block, at its closing macro; a full-implicit block, at
* the next macro that ends it (.Sh ends every block, .Ss its section's, .It
* its list's item, .Nm the last .Nm block). At a line's end the nodes of the
* line close, innermost first, up to the first that is not the line's; so an
* .Xo left open keeps its line's head open until the line of its .Xc ends.
*   CALLS. A word that is a callable macro's name, unescaped, calls it,
* where the line's macro is parsed, quoted or not, as mandoc and groff read
* it, roff's quotes only grouping words: an in-line macro's scope ends
* there, and the called macro's node stands in its place.
*   DELIMITERS. As mdoc(7)'s Delimiters has them, quoted or not: opening
* ones before an in-line macro's first word stand before it, and spacing
* stops after them; a closing one, or the middle one, ends an in-line
* macro's scope, which resumes, a new element of the same macro, at the next
* word; the closing ones that end a line stand after a partial-implicit
* block.
*   WHAT IS WRONG is read as mandoc reads it, and reported: an .It outside a
* list, a closing macro with nothing open, a block never closed or closed
* inside another, a required argument missing.
*
*
* path:      /src/djinterp/modules/parse/c/mdoc/mdoc_macro.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "./mdoc_internal.h"  // corresponding header
// std
#include <string.h>  // memcmp, memset, strlen


//==============================================================================
// 1.  NODES
//==============================================================================

// D_INTERNAL_MD_AT_CHILDREN
//   constant: a close's end that is its children's, not a byte of the line.
#define D_INTERNAL_MD_AT_CHILDREN  0xFFFFFFFFu

/**
 * @brief A macro's name, as the node's text: the row's for mdoc's own.
 *
 * @param[in,out] _node   the node.
 * @param[in]     _macro  its macro.
 */
static
void
d_internal_md_name(
    struct dj_internal_md_node* _node,
    int                         _macro
)
{
    const char* name = d_parse_mdoc_macro_name(_macro);

    _node->text = name;
    _node->size = (uint32_t)strlen(name);

    return;
}

/**
 * @brief Where a byte of the page stands: its line's number and start.
 *
 * @param[in]  _p           the parser.
 * @param[in]  _offset      the byte, at or after the current line's start.
 * @param[out] _node        the node whose line and line start it sets.
 */
static
void
d_internal_md_place(
    const struct dj_internal_md_parser* _p,
    uint32_t                            _offset,
    struct dj_internal_md_node*         _node
)
{
    uint32_t line  = _p->number;
    uint32_t start = _p->start;

    // each line ending between the line's start and the byte
    for (uint32_t i = _p->start; ( (i < _offset) && (i < _p->length) ); ++i)
    {
        // a newline begins the next line
        if (_p->text[i] == '\n')
        {
            line  += 1u;
            start  = i + 1u;
        }
    }

    _node->offset     = _offset;
    _node->end        = _offset;
    _node->line       = line;
    _node->line_start = start;

    return;
}

/**
 * @brief Stops the read where a node would nest past the limit, said once,
 *        at the node's place.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _from  the node's first byte in the line.
 */
static
void
d_internal_md_too_deep(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from
)
{
    // reported once
    if (_p->failed == 0u)
    {
        struct dj_internal_md_node spot = {0};

        d_internal_md_place(_p,
                            _p->map[(_from < _p->size) ? _from : _p->size],
                            &spot);

        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_unsigned("limit",
                                       (unsigned long)_p->reader->depth_max);

        d_internal_md_report(_p->reader,
                             (int)D_PARSE_SEVERITY_FATAL,
                             (uint16_t)D_PARSE_MDOC_DIAG_TOO_DEEP,
                             d_internal_md_span(_p->reader,
                                                spot.offset,
                                                0u,
                                                spot.line_start,
                                                spot.line),
                             &fact,
                             1u);
    }

    _p->failed = 1u;

    return;
}

/*
d_internal_md_add
  The node is linked last under the current one; an open one becomes
current, and counts against the nesting limit.
*/
struct dj_internal_md_node*
d_internal_md_add(
    struct dj_internal_md_parser* _p,
    uint8_t                       _type,
    uint16_t                      _macro,
    uint32_t                      _from,
    uint8_t                       _scope
)
{
    // an open node past the nesting limit stops the read
    if ( (_scope != (uint8_t)D_INTERNAL_MD_SCOPE_NONE) &&
         (_p->depth + 1u > _p->reader->depth_max) )
    {
        d_internal_md_too_deep(_p,
                               _from);

        return NULL;
    }

    struct dj_internal_md_node* node = (struct dj_internal_md_node*)
        d_internal_md_take(_p->reader,
                           (uint32_t)sizeof(struct dj_internal_md_node),
                           "nodes");

    // no room for the node
    if (node == NULL)
    {
        _p->failed = 1u;

        return NULL;
    }

    d_internal_md_place(_p,
                        _p->map[(_from < _p->size) ? _from : _p->size],
                        node);
    node->type   = _type;
    node->macro  = _macro;
    node->parent = _p->current;

    // the last of its parent's children
    if (_p->current->last != NULL)
    {
        _p->current->last->next = node;
    }
    else
    {
        _p->current->first = node;
    }

    _p->current->last = node;

    // the nodes a line writes: blocks, elements, text, and the cells .Ta
    // and tabs begin
    const bool spoken = ( (_type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK)    ||
                          (_type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT)  ||
                          (_type == (uint8_t)D_PARSE_MDOC_NODE_TEXT)     ||
                          ( (_type == (uint8_t)D_PARSE_MDOC_NODE_CELL) &&
                            (_macro == (uint16_t)D_PARSE_MDOC_MACRO_TA) ) );

    // the line's first node begins it
    if ( (spoken) &&
         (_p->first != 0u) )
    {
        node->flags |= D_PARSE_MDOC_FLAG_LINE;
        _p->first    = 0u;
    }

    // a node with no space before it, after .Ns, \c or a delimiter, or with
    // spacing off on a macro line
    if ( (spoken) &&
         ( (_p->nospace != 0u) ||
           ( (_p->smoff != 0u) &&
             (_p->text_line == 0u) ) ) )
    {
        node->flags |= D_PARSE_MDOC_FLAG_NOSPACE;
        _p->nospace  = 0u;
    }

    // an open node takes the children that follow
    if (_scope != (uint8_t)D_INTERNAL_MD_SCOPE_NONE)
    {
        node->open  = 1u;
        node->scope = _scope;
        _p->current = node;
        _p->depth  += 1u;
    }

    return node;
}

/*
d_internal_md_close
  A head, a body or a cell begins where its first child does; every node
ends where its last child does, or at the byte given, whichever is later.
*/
void
d_internal_md_close(
    struct dj_internal_md_parser* _p,
    uint32_t                      _end
)
{
    struct dj_internal_md_node* node = _p->current;

    // the document is closed by the read's end alone
    if (node == _p->document)
    {
        return;
    }

    // a container of others begins where they do
    if ( ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_HEAD) ||
           (node->type == (uint8_t)D_PARSE_MDOC_NODE_BODY) ||
           (node->type == (uint8_t)D_PARSE_MDOC_NODE_TAIL) ||
           (node->type == (uint8_t)D_PARSE_MDOC_NODE_CELL) ) &&
         (node->first != NULL) )
    {
        node->offset     = node->first->offset;
        node->line       = node->first->line;
        node->line_start = node->first->line_start;
        node->end        = node->offset;
    }

    // the byte given, on the current line
    if (_end != D_INTERNAL_MD_AT_CHILDREN)
    {
        const uint32_t at = _p->map[(_end < _p->size) ? _end : _p->size];

        node->end = (at > node->end) ? at : node->end;
    }

    // the last child's end
    if ( (node->last != NULL) &&
         (node->last->end > node->end) )
    {
        node->end = node->last->end;
    }

    node->open  = 0u;
    node->scope = (uint8_t)D_INTERNAL_MD_SCOPE_NONE;
    _p->current = node->parent;
    _p->depth  -= 1u;

    return;
}

/*
d_internal_md_text
  The word decoded, or the run; spans are the page's, quotes and all.
*/
struct dj_internal_md_node*
d_internal_md_text(
    struct dj_internal_md_parser*     _p,
    const struct dj_internal_md_word* _word,
    uint32_t                          _from,
    uint32_t                          _to,
    uint32_t                          _flags
)
{
    struct dj_internal_md_text text   = {0};
    const uint32_t             start  = (_word != NULL) ? _word->start : _from;
    const uint32_t             end    = (_word != NULL) ? _word->end : _to;
    const bool                 quoted = ( (_word != NULL) &&
                                          (_word->quoted != 0u) );

    // no room for the text
    if (!d_internal_md_decode(_p,
                              start,
                              end,
                              quoted,
                              &text))
    {
        _p->failed = 1u;

        return NULL;
    }

    struct dj_internal_md_node* node =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_TEXT,
                          (uint16_t)D_PARSE_MDOC_MACRO_NONE,
                          (_word != NULL) ? _word->from : _from,
                          (uint8_t)D_INTERNAL_MD_SCOPE_NONE);

    // no room for the node
    if (node == NULL)
    {
        return NULL;
    }

    const uint32_t to = (_word != NULL) ? _word->to : _to;

    node->end    = _p->map[(to < _p->size) ? to : _p->size];
    node->text   = text.data;
    node->size   = text.size;
    node->flags |= _flags | text.flags;

    // a quoted word is flagged so
    if ( (_word != NULL) &&
         (_word->quoted != 0u) )
    {
        node->flags |= D_PARSE_MDOC_FLAG_QUOTED;
    }

    // a \c joins the node after it to this one
    if (text.joined != 0u)
    {
        _p->nospace = 1u;
    }

    return node;
}


//==============================================================================
// 2.  WORDS
//==============================================================================

/**
 * @brief Whether a word is a delimiter, and which: one character of mdoc(7)'s
 *        Delimiters, quoted or not, \. as a period, or \*(Ba as the middle
 *        one.
 *
 * @param[in] _p     the parser.
 * @param[in] _word  the word.
 * @return D_PARSE_MDOC_FLAG_DELIM_OPEN, _CLOSE or _MIDDLE; 0 for none.
 */
static
uint32_t
d_internal_md_delim(
    const struct dj_internal_md_parser* _p,
    const struct dj_internal_md_word*   _word
)
{
    const char*    raw  = _p->line + _word->start;
    const uint32_t size = _word->end - _word->start;

    // a tab is never one
    if (_word->tab != 0u)
    {
        return 0u;
    }

    // \. is a period here, and \*(Ba the middle delimiter
    if ( (size == 2u) &&
         (memcmp(raw,
                 "\\.",
                 2u) == 0) )
    {
        return D_PARSE_MDOC_FLAG_DELIM_CLOSE;
    }

    // \*(Ba, as written either way, is the middle one
    if ( ( (size == 5u) &&
           (memcmp(raw,
                   "\\*(Ba",
                   5u) == 0) ) ||
         ( (size == 6u) &&
           (memcmp(raw,
                   "\\*[Ba]",
                   6u) == 0) ) )
    {
        return D_PARSE_MDOC_FLAG_DELIM_MIDDLE;
    }

    // one character, or none of them
    if (size != 1u)
    {
        return 0u;
    }

    // the opening, the closing, and the middle delimiters
    switch (raw[0])
    {
        case '(':
        case '[':
            return D_PARSE_MDOC_FLAG_DELIM_OPEN;
        case '.':
        case ',':
        case ':':
        case ';':
        case ')':
        case ']':
        case '?':
        case '!':
            return D_PARSE_MDOC_FLAG_DELIM_CLOSE;
        case '|':
            return D_PARSE_MDOC_FLAG_DELIM_MIDDLE;
        default:
            return 0u;
    }
}

/**
 * @brief The macro a word calls: its name as written, quoted or not, of a
 *        callable macro, and no tab touching it.
 *
 * @param[in] _p     the parser.
 * @param[in] _word  the word.
 * @return the macro; D_PARSE_MDOC_MACRO_NONE where it calls none.
 */
static
int
d_internal_md_call(
    const struct dj_internal_md_parser* _p,
    const struct dj_internal_md_word*   _word
)
{
    // a tab, or a word a tab touches, calls nothing
    if ( (_word->tab != 0u) ||
         (_word->bare != 0u) )
    {
        return (int)D_PARSE_MDOC_MACRO_NONE;
    }

    const int macro = d_parse_mdoc_macro_find(_p->line + _word->start,
                                              (size_t)(_word->end -
                                                       _word->start));

    return ( (d_parse_mdoc_macro_traits(macro) &
              D_PARSE_MDOC_TRAIT_CALLABLE) != 0u )
           ? macro : (int)D_PARSE_MDOC_MACRO_NONE;
}

/**
 * @brief Whether every word from one on is a closing delimiter: the
 *        punctuation that ends a line.
 *
 * @param[in] _p     the parser.
 * @param[in] _from  the first word.
 * @return true where it is, and there is at least one.
 */
static
bool
d_internal_md_trailing(
    const struct dj_internal_md_parser* _p,
    uint32_t                            _from
)
{
    // each word to the line's end
    for (uint32_t i = _from; i < _p->word_count; ++i)
    {
        // a word that is not closing punctuation
        if (d_internal_md_delim(_p,
                                &_p->words[i]) !=
            D_PARSE_MDOC_FLAG_DELIM_CLOSE)
        {
            return false;
        }
    }

    return (_from < _p->word_count);
}

/**
 * @brief Adds a word as TEXT under the current node: its delimiter's flags,
 *        no space before a closing one or after an opening one, and the end
 *        of a sentence only where it ends its line.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _index   the word's index.
 * @param[in]     _delims  true where delimiters count, on a parsed line.
 * @return the node; NULL where storage is full.
 */
static
struct dj_internal_md_node*
d_internal_md_word_text(
    struct dj_internal_md_parser* _p,
    uint32_t                      _index,
    bool                          _delims
)
{
    const struct dj_internal_md_word* word  = &_p->words[_index];
    const uint32_t                    delim = _delims
                                              ? d_internal_md_delim(_p,
                                                                    word)
                                              : 0u;
    struct dj_internal_md_node*       node  = d_internal_md_text(_p,
                                                                 word,
                                                                 0u,
                                                                 0u,
                                                                 delim);

    // no room for the node
    if (node == NULL)
    {
        return NULL;
    }

    // a closing delimiter takes no space before it
    if (delim == D_PARSE_MDOC_FLAG_DELIM_CLOSE)
    {
        node->flags |= D_PARSE_MDOC_FLAG_NOSPACE;
    }

    // an opening one gives none after it
    if (delim == D_PARSE_MDOC_FLAG_DELIM_OPEN)
    {
        _p->nospace = 1u;
    }

    // a sentence ends only at the line's end
    if (_index + 1u != _p->word_count)
    {
        node->flags &= ~D_PARSE_MDOC_FLAG_EOS;
    }

    return node;
}

/**
 * @brief Adds the words of a run as TEXT under the current node, as they
 *        stand, neither calls nor delimiters.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _index  the first word; past the last, after.
 */
static
void
d_internal_md_words_plain(
    struct dj_internal_md_parser* _p,
    uint32_t*                     _index
)
{
    // each word to the line's end
    while ( (*_index < _p->word_count) &&
            (_p->failed == 0u) )
    {
        (void)d_internal_md_word_text(_p,
                                      *_index,
                                      false);
        *_index += 1u;
    }

    return;
}

/**
 * @brief Reports a macro with a name and one more fact.
 *
 * @param[in,out] _p      the parser.
 * @param[in]     _code   enum dj_parse_mdoc_diag.
 * @param[in]     _from   the first byte in the line.
 * @param[in]     _to     one past the last.
 * @param[in]     _name   the macro's name, as the first fact `name`.
 * @param[in]     _fact   the second fact's name, or NULL.
 * @param[in]     _text   its text, NUL-terminated.
 */
static
void
d_internal_md_warn(
    struct dj_internal_md_parser* _p,
    uint16_t                      _code,
    uint32_t                      _from,
    uint32_t                      _to,
    const char*                   _name,
    const char*                   _fact,
    const char*                   _text
)
{
    const char* const names[2] = {"name", _fact};
    const char* const texts[2] = {_name, _text};
    const uint32_t    sizes[2] = {(uint32_t)strlen(_name),
                                  (_text != NULL) ? (uint32_t)strlen(_text)
                                                  : 0u};

    d_internal_md_say(_p,
                      _code,
                      _p->map[(_from < _p->size) ? _from : _p->size],
                      _p->map[(_to < _p->size) ? _to : _p->size],
                      names,
                      texts,
                      sizes);

    return;
}

/**
 * @brief Reports three facts: a macro's name, what it lacks, and what the
 *        reader takes in its place.
 *
 * @param[in,out] _p      the parser.
 * @param[in]     _name   the macro's name.
 * @param[in]     _what   what it lacks.
 * @param[in]     _taken  what is taken.
 */
static
void
d_internal_md_defaulted(
    struct dj_internal_md_parser* _p,
    const char*                   _name,
    const char*                   _what,
    const char*                   _taken
)
{
    struct dj_parse_diag_fact  facts[3] = {{0}};
    struct dj_internal_md_node spot     = {0};

    facts[0] = d_parse_diag_fact_text("name",
                                      _name,
                                      (uint32_t)strlen(_name));
    facts[1] = d_parse_diag_fact_text("what",
                                      _what,
                                      (uint32_t)strlen(_what));
    facts[2] = d_parse_diag_fact_text("taken",
                                      _taken,
                                      (uint32_t)strlen(_taken));
    d_internal_md_place(_p,
                        _p->map[0],
                        &spot);
    d_internal_md_report(_p->reader,
                         (int)D_PARSE_SEVERITY_WARNING,
                         (uint16_t)D_PARSE_MDOC_DIAG_DEFAULTED,
                         d_internal_md_span(_p->reader,
                                            spot.offset,
                                            _p->map[_p->size] - spot.offset,
                                            spot.line_start,
                                            spot.line),
                         facts,
                         3u);

    return;
}


//==============================================================================
// 3.  SCOPES
//==============================================================================

/**
 * @brief The innermost open node of a kind and a macro, from the current one
 *        out, past the nodes pending, whose end has come.
 *
 * @param[in] _p      the parser.
 * @param[in] _type   enum dj_parse_mdoc_node.
 * @param[in] _macro  its macro, or D_PARSE_MDOC_MACRO_NONE for any.
 * @return the node, or NULL.
 */
static
struct dj_internal_md_node*
d_internal_md_find(
    const struct dj_internal_md_parser* _p,
    uint8_t                             _type,
    int                                 _macro
)
{
    struct dj_internal_md_node* node = _p->current;

    // each open node, out to the document
    for (; node != NULL; node = node->parent)
    {
        // the kind, and the macro where one is asked for, its end yet to come
        if ( (node->pending == 0u)                         &&
             (node->type == _type)                         &&
             ( (_macro == (int)D_PARSE_MDOC_MACRO_NONE) ||
               (node->macro == (uint16_t)_macro) ) )
        {
            return node;
        }
    }

    return NULL;
}

/**
 * @brief Closes the open nodes inside one, innermost first, reporting each
 *        explicit block among them its closing macro never closed; a block
 *        pending, whose end has come, closes quietly.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _stop    the node to stop at, left open.
 * @param[in]     _end     what ends them: ".Sh", "the end of the page".
 * @param[in]     _at      where the macro that closes them stands in the
 *                         line, for the report's span; UINT32_MAX for the
 *                         page's end.
 */
static
void
d_internal_md_unwind(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_node*   _stop,
    const char*                   _end,
    uint32_t                      _at
)
{
    const bool page_end = (_at == UINT32_MAX);
    uint32_t   at       = _p->length;

    // the page's end: before the newline, and a CR before it, that end its
    // last line; else where the closing macro stands
    if (page_end)
    {
        // a newline ending the last line
        if ( (at > 0u) &&
             (_p->text[at - 1u] == '\n') )
        {
            at -= 1u;
        }

        // a CR before it
        if ( (at > 0u) &&
             (_p->text[at - 1u] == '\r') )
        {
            at -= 1u;
        }
    }
    else
    {
        at = _p->map[(_at < _p->size) ? _at : _p->size];
    }

    // each open node inside the one to stop at
    while ( (_p->current != _stop) &&
            (_p->current != _p->document) )
    {
        struct dj_internal_md_node* node = _p->current;

        // an explicit block its own closing macro did not close
        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK)       &&
             (node->scope == (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT) &&
             (node->pending == 0u) )
        {
            const char* const names[2] = {"name", "end"};
            const char* const texts[2] = {node->text, _end};

            // the page's end: past the last line's last character; else
            // the closing macro, to its line's end
            const uint32_t to = (page_end) ? at : _p->map[_p->size];

            d_internal_md_say_opened(_p,
                                     (uint16_t)D_PARSE_MDOC_DIAG_UNCLOSED,
                                     at,
                                     to,
                                     names,
                                     texts,
                                     node,
                                     page_end);
            node->flags |= D_PARSE_MDOC_FLAG_UNCLOSED;
        }

        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    return;
}

/**
 * @brief Opens a node named for a macro, its span from a byte to its name's
 *        end.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _type      enum dj_parse_mdoc_node.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte in the line.
 * @param[in]     _name_end  one past the macro's name.
 * @param[in]     _scope     enum dj_internal_md_scope.
 * @return the node; NULL where storage is full or the page nests too deep.
 */
static
struct dj_internal_md_node*
d_internal_md_open(
    struct dj_internal_md_parser* _p,
    uint8_t                       _type,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint8_t                       _scope
)
{
    struct dj_internal_md_node* node = d_internal_md_add(_p,
                                                         _type,
                                                         (uint16_t)_macro,
                                                         _from,
                                                         _scope);

    // the node takes the macro's name, and spans at least it
    if (node != NULL)
    {
        d_internal_md_name(node,
                           _macro);
        node->end = _p->map[(_name_end < _p->size) ? _name_end : _p->size];
    }

    return node;
}

/**
 * @brief Reads a block's tail, or the END that marks where its content
 *        ends inside a block it broke: .Ec's closing word in either, where
 *        one follows that calls nothing; for any other macro, nothing.
 *
 * @param[in,out] _p         the parser: the block's body closed for a tail;
 *                           the innermost node open for an END.
 * @param[in]     _type      D_PARSE_MDOC_NODE_TAIL or D_PARSE_MDOC_NODE_END.
 * @param[in]     _macro     the macro that ends the block.
 * @param[in]     _from      its first byte in the line.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the closing word, after.
 */
static
void
d_internal_md_tail(
    struct dj_internal_md_parser* _p,
    uint8_t                       _type,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* tail =
        d_internal_md_open(_p,
                           _type,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // .Ec's word, where one follows that calls nothing
    if ( (tail != NULL)                              &&
         (_macro == (int)D_PARSE_MDOC_MACRO_EC)      &&
         (*_index < _p->word_count)                  &&
         (_p->words[*_index].tab == 0u)              &&
         (d_internal_md_call(_p,
                             &_p->words[*_index]) ==
          (int)D_PARSE_MDOC_MACRO_NONE) )
    {
        (void)d_internal_md_word_text(_p,
                                      *_index,
                                      false);
        *_index += 1u;
    }

    // the tail closed, where it opened
    if (tail != NULL)
    {
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    return;
}

/**
 * @brief Where a block ends while a block inside it is still open, keeps
 *        both scopes, as mandoc does: each block inside, explicit or
 *        partial-implicit but not an item, flagged broken, stays open to its
 *        own end; the block that ended, with each node between it and them,
 *        is pending, and closes when they have. Said once, naming the
 *        outermost of them, whose end it waits for, with a note at its
 *        macro. The caller marks where the block's content ends, with an END
 *        node.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _target  the block that ends.
 * @param[in]     _macro   what ends it: its closing macro, or its own for a
 *                         partial-implicit block at its line's end.
 * @param[in]     _from    the report's first byte in the page.
 * @param[in]     _to      one past its last.
 * @return true where a block inside it was open, the block now pending;
 *         false where none was, and the caller closes it.
 */
static
bool
d_internal_md_break(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_node*   _target,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _to
)
{
    const char* const           names[2]  = {"name", "inner"};
    struct dj_internal_md_node* outermost = NULL;

    // each block inside the target, innermost first, its end yet to come
    for (struct dj_internal_md_node* node = _p->current;
         ( (node != NULL) && (node != _target) );
         node = node->parent)
    {
        // an open explicit or partial-implicit block, not an item: broken
        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK)          &&
             (node->pending == 0u)                                     &&
             (node->macro != (uint16_t)D_PARSE_MDOC_MACRO_IT)          &&
             ( (node->scope == (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT) ||
               (node->scope == (uint8_t)D_INTERNAL_MD_SCOPE_LINE) ) )
        {
            node->flags |= D_PARSE_MDOC_FLAG_BROKEN;
            outermost    = node;
        }
    }

    // nothing inside it open: it closes as it is
    if (outermost == NULL)
    {
        return false;
    }

    const char* const texts[2] = {d_parse_mdoc_macro_name(_macro),
                                  outermost->text};

    d_internal_md_say_opened(_p,
                             (uint16_t)D_PARSE_MDOC_DIAG_BROKEN,
                             _from,
                             _to,
                             names,
                             texts,
                             outermost,
                             false);

    // the target, and what lies between it and the blocks it broke
    for (struct dj_internal_md_node* node = outermost->parent;
         ( (node != NULL) && (node != _target->parent) );
         node = node->parent)
    {
        node->pending = 1u;
    }

    return true;
}

/**
 * @brief Closes the pending nodes the current node stands in, from it out:
 *        the blocks whose end came while a block inside them was open, once
 *        that block has closed.
 *
 * @param[in,out] _p  the parser.
 */
static
void
d_internal_md_pending(
    struct dj_internal_md_parser* _p
)
{
    // each pending node, innermost first
    while ( (_p->current != _p->document) &&
            (_p->current->pending != 0u) )
    {
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    return;
}

/**
 * @brief Opens a block's body where its head has closed: a section's, an
 *        item's, a name's in the SYNOPSIS.
 *
 * @param[in,out] _p     the parser, its current node the block.
 * @param[in]     _head  the head, closed.
 */
static
void
d_internal_md_head_done(
    struct dj_internal_md_parser*     _p,
    const struct dj_internal_md_node* _head
)
{
    struct dj_internal_md_node* block = _p->current;

    // .Sh SYNOPSIS begins the section where .Nm and .Vt begin blocks
    if (block->macro == (uint16_t)D_PARSE_MDOC_MACRO_SH)
    {
        _p->synopsis = (uint8_t)( (_head->first != NULL)                 &&
                                  (_head->first == _head->last)          &&
                                  (_head->first->size == 8u)             &&
                                  (memcmp(_head->first->text,
                                          "SYNOPSIS",
                                          8u) == 0) );
    }

    struct dj_internal_md_node* body =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_BODY,
                          block->macro,
                          _p->size,
                          (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT);

    // the body takes the block's name
    if (body != NULL)
    {
        body->text = block->text;
        body->size = block->size;
    }

    return;
}

/**
 * @brief The line's block still open at the line's end above an explicit
 *        block opened in it: a partial-implicit block, such as .Op, whose
 *        content ends with the line while the explicit block stays open.
 *        A head, which an .Xo keeps open to its .Xc, is none.
 *
 * @param[in] _p  the parser, its line's own nodes closed.
 * @return the block; NULL where there is none.
 */
static
struct dj_internal_md_node*
d_internal_md_line_block(
    const struct dj_internal_md_parser* _p
)
{
    bool explicit_open = false;

    // each open node out from the current one, to the first not the line's
    for (struct dj_internal_md_node* node = _p->current;
         ( (node != NULL) && (node != _p->document) );
         node = node->parent)
    {
        // a node whose end has come stands aside
        if (node->pending != 0u)
        {
            continue;
        }

        // an explicit block opened in the line, open past it
        if (node->scope == (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT)
        {
            explicit_open = ( (explicit_open) ||
                              (node->type ==
                               (uint8_t)D_PARSE_MDOC_NODE_BLOCK) );

            continue;
        }

        // past the line's nodes, or a head, which waits for its .Xc
        if ( (node->scope != (uint8_t)D_INTERNAL_MD_SCOPE_LINE) ||
             (node->type == (uint8_t)D_PARSE_MDOC_NODE_HEAD) )
        {
            return NULL;
        }

        // the line's block above an explicit one
        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK) &&
             (explicit_open) )
        {
            return node;
        }
    }

    return NULL;
}

/**
 * @brief Closes what the line opened, innermost first, up to the first node
 *        that is not the line's: an explicit block, a full-implicit one, or
 *        the document. A head closed opens its block's body.
 *
 * @param[in,out] _p  the parser, a line read.
 */
static
void
d_internal_md_line_end(
    struct dj_internal_md_parser* _p
)
{
    // each node of the line, innermost first, and each pending node a
    // closing one of them lets close
    while ( (_p->current != _p->document)                                &&
            ( (_p->current->scope == (uint8_t)D_INTERNAL_MD_SCOPE_LINE) ||
              (_p->current->pending != 0u) )                             &&
            (_p->failed == 0u) )
    {
        struct dj_internal_md_node* node = _p->current;

        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);

        // a full-implicit block's head gives way to its body
        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_HEAD)        &&
             (_p->current->open != 0u)                              &&
             (_p->current->scope ==
              (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT)                &&
             ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_SH) ||
               (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_SS) ||
               (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_IT) ||
               (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NM) ) )
        {
            d_internal_md_head_done(_p,
                                    node);
        }
    }

    struct dj_internal_md_node* block = d_internal_md_line_block(_p);

    // each of the line's blocks above an explicit block still open: its
    // content ends with the line, an END marking it, and it ends with them
    while ( (block != NULL) &&
            (_p->failed == 0u) )
    {
        uint32_t none = _p->word_count;

        (void)d_internal_md_break(_p,
                                  block,
                                  (int)block->macro,
                                  block->offset,
                                  _p->map[_p->size]);
        d_internal_md_tail(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_END,
                           (int)block->macro,
                           _p->size,
                           _p->size,
                           &none);
        block = d_internal_md_line_block(_p);
    }

    return;
}

/**
 * @brief Whether text added now stands in a literal context: after .nf, or
 *        in a literal or unfilled display.
 *
 * @param[in] _p  the parser.
 * @return true where it does.
 */
static
bool
d_internal_md_literal(
    const struct dj_internal_md_parser* _p
)
{
    const struct dj_internal_md_node* node = _p->current;

    // .nf holds until .fi
    if (_p->nofill != 0u)
    {
        return true;
    }

    // a literal display's body, anywhere out, its content not yet ended
    for (; node != NULL; node = node->parent)
    {
        // a body flagged literal
        if ( (node->literal != 0u) &&
             (node->pending == 0u) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether the current node is a column list's body, where a line that
 *        is not an .It implies one, as mdoc(7)'s -column says for legacy
 *        pages.
 *
 * @param[in] _p  the parser.
 * @return true where it is.
 */
static
bool
d_internal_md_in_columns(
    const struct dj_internal_md_parser* _p
)
{
    const struct dj_internal_md_node* node = _p->current;

    return ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BODY)         &&
             (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_BL)        &&
             (node->parent != NULL)                                  &&
             (node->parent->list == (uint8_t)D_PARSE_MDOC_ARG_COLUMN) );
}

/**
 * @brief Reports a line's content standing in a list's body outside its
 *        items, where mdoc(7) allows only .It: text, or a macro other than
 *        .It and .El. A column list's lines imply items instead.
 *
 * @param[in,out] _p     the parser, a line read.
 * @param[in]     _name  the content's name: "text", or the macro's.
 */
static
void
d_internal_md_outside(
    struct dj_internal_md_parser* _p,
    const char*                   _name
)
{
    const struct dj_internal_md_node* node = _p->current;

    // a list's body other than a column list's, its items closed
    if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BODY)  &&
         (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_BL) &&
         (node->parent != NULL)                           &&
         (node->parent->list != (uint8_t)D_PARSE_MDOC_ARG_COLUMN) )
    {
        const char* const names[2] = {"name", NULL};
        const char* const texts[2] = {_name, NULL};
        const uint32_t    sizes[2] = {(uint32_t)strlen(_name), 0u};

        d_internal_md_say(_p,
                          (uint16_t)D_PARSE_MDOC_DIAG_OUTSIDE,
                          _p->map[0],
                          _p->map[_p->size],
                          names,
                          texts,
                          sizes);
    }

    return;
}

/**
 * @brief Opens the item a line of a legacy column list implies: its block,
 *        its body and its first cell, each closed at the line's end.
 *
 * @param[in,out] _p  the parser.
 */
static
void
d_internal_md_implied_item(
    struct dj_internal_md_parser* _p
)
{
    struct dj_internal_md_node* item =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                          (uint16_t)D_PARSE_MDOC_MACRO_IT,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (item == NULL)
    {
        return;
    }

    item->flags |= D_PARSE_MDOC_FLAG_IMPLIED;
    item->list   = (uint8_t)D_PARSE_MDOC_ARG_COLUMN;
    d_internal_md_name(item,
                       (int)D_PARSE_MDOC_MACRO_IT);

    struct dj_internal_md_node* body =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_BODY,
                          (uint16_t)D_PARSE_MDOC_MACRO_IT,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (body == NULL)
    {
        return;
    }

    d_internal_md_name(body,
                       (int)D_PARSE_MDOC_MACRO_IT);
    (void)d_internal_md_add(_p,
                            (uint8_t)D_PARSE_MDOC_NODE_CELL,
                            (uint16_t)D_PARSE_MDOC_MACRO_IT,
                            0u,
                            (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    return;
}

/**
 * @brief Ends a column list's cell and begins the next, for .Ta or a tab.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _from  the cell's first byte in the line: .Ta's or the
 *                       tab's.
 * @param[in]     _tab   true for a tab.
 */
static
void
d_internal_md_next_cell(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    bool                          _tab
)
{
    struct dj_internal_md_node* cell =
        d_internal_md_find(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_CELL,
                           (int)D_PARSE_MDOC_MACRO_NONE);

    // .Ta stands only in a column list's item
    if (cell == NULL)
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_MISPLACED,
                           _from,
                           _p->size,
                           "Ta",
                           "where",
                           "outside a column list's item");
        _p->word_count = 0u;

        return;
    }

    const uint8_t scope = cell->scope;

    d_internal_md_unwind(_p,
                         cell,
                         ".Ta",
                         _from);
    d_internal_md_close(_p,
                        D_INTERNAL_MD_AT_CHILDREN);

    struct dj_internal_md_node* next =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_CELL,
                          (uint16_t)D_PARSE_MDOC_MACRO_TA,
                          _from,
                          scope);

    // no room, or too deep
    if (next == NULL)
    {
        return;
    }

    // a tab's cell is flagged so; .Ta's is named
    if (_tab)
    {
        next->flags |= D_PARSE_MDOC_FLAG_TAB;
    }
    else
    {
        d_internal_md_name(next,
                           (int)D_PARSE_MDOC_MACRO_TA);
    }

    return;
}


//==============================================================================
// 4.  MACROS
//==============================================================================

// forward declarations
/**
 * @brief Reads one macro, the line's or one a word called: its node, and the
 *        words its class gives it.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its node's first byte in the line.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the macro's words, after.
 */
static
void
d_internal_md_macro(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
);

/**
 * @brief Reads words into the current node: a called macro where the line is
 *        parsed, a tab's cell, or text.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _index   the next word; past the last read, after.
 * @param[in]     _parsed  true where words may call macros.
 * @param[in]     _stop    true to stop at the line's closing punctuation.
 */
static
void
d_internal_md_words(
    struct dj_internal_md_parser* _p,
    uint32_t*                     _index,
    bool                          _parsed,
    bool                          _stop
)
{
    // each word, to the line's end or its closing punctuation
    while ( (*_index < _p->word_count) &&
            (_p->failed == 0u) )
    {
        const struct dj_internal_md_word* word = &_p->words[*_index];

        // a tab ends a column list's cell
        if (word->tab != 0u)
        {
            *_index += 1u;
            d_internal_md_next_cell(_p,
                                    word->from,
                                    true);

            continue;
        }

        // the closing punctuation is the caller's
        if ( (_stop) &&
             (d_internal_md_trailing(_p,
                                     *_index)) )
        {
            return;
        }

        const int macro = _parsed ? d_internal_md_call(_p,
                                                       word)
                                  : (int)D_PARSE_MDOC_MACRO_NONE;

        // a call: the macro's node, in its place
        if (macro != (int)D_PARSE_MDOC_MACRO_NONE)
        {
            *_index += 1u;
            d_internal_md_macro(_p,
                                macro,
                                word->from,
                                word->to,
                                _index);

            continue;
        }

        (void)d_internal_md_word_text(_p,
                                      *_index,
                                      _parsed);
        *_index += 1u;
    }

    return;
}

/**
 * @brief Reads a macro's flags (-width and the like) into ARGUMENTs, each
 *        with its values: one for -offset and -width, the words up to the
 *        next flag for -column.
 *
 * @param[in,out] _p       the parser.
 * @param[in]     _macro   the macro.
 * @param[in,out] _index   the next word; past the flags, after.
 * @return the flags read, as a set of bits by enum dj_parse_mdoc_argument.
 */
static
uint32_t
d_internal_md_arguments(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t*                     _index
)
{
    uint32_t set = 0u;

    // each word that is a flag the macro takes
    while ( (*_index < _p->word_count) &&
            (_p->failed == 0u) )
    {
        const struct dj_internal_md_word* word = &_p->words[*_index];
        const char*                       raw  = _p->line + word->start;
        const uint32_t                    size = word->end - word->start;

        // a flag: unquoted, a hyphen, a name the macro takes
        if ( (word->quoted != 0u) ||
             (word->tab != 0u)    ||
             (size < 2u)          ||
             (raw[0] != '-') )
        {
            break;
        }

        const int argument = d_internal_md_argument_find(_macro,
                                                         raw + 1,
                                                         size - 1u);

        // a hyphened word the macro does not take is a word
        if (argument == (int)D_PARSE_MDOC_ARG_NONE)
        {
            break;
        }

        struct dj_internal_md_node* node =
            d_internal_md_add(_p,
                              (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT,
                              (uint16_t)_macro,
                              word->from,
                              (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

        // no room, or too deep
        if (node == NULL)
        {
            break;
        }

        node->argument = (uint8_t)argument;
        node->text     = d_parse_mdoc_argument_name(argument);
        node->size     = size - 1u;
        node->end      = _p->map[word->to];
        set           |= 1u << (unsigned)argument;
        *_index       += 1u;

        // -offset and -width take a value
        if ( ( (argument == (int)D_PARSE_MDOC_ARG_OFFSET) ||
               (argument == (int)D_PARSE_MDOC_ARG_WIDTH) ) &&
             (*_index < _p->word_count)                    &&
             (_p->words[*_index].tab == 0u) )
        {
            (void)d_internal_md_word_text(_p,
                                          *_index,
                                          false);
            *_index += 1u;
        }

        // -column takes the words up to the next flag
        while ( (argument == (int)D_PARSE_MDOC_ARG_COLUMN) &&
                (*_index < _p->word_count) )
        {
            const struct dj_internal_md_word* value = &_p->words[*_index];
            const char*                       text  = _p->line + value->start;
            const uint32_t                    bytes = value->end - value->start;

            // the next flag ends the columns
            if ( (value->tab != 0u) ||
                 ( (value->quoted == 0u) &&
                   (bytes >= 2u)         &&
                   (text[0] == '-')      &&
                   (d_internal_md_argument_find(_macro,
                                                text + 1,
                                                bytes - 1u) !=
                    (int)D_PARSE_MDOC_ARG_NONE) ) )
            {
                break;
            }

            (void)d_internal_md_word_text(_p,
                                          *_index,
                                          false);
            *_index += 1u;
        }

        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    return set;
}

/**
 * @brief The first of a set of flags that is among some, or NONE.
 *
 * @param[in] _set    the flags read.
 * @param[in] _among  the flags of one kind, as bits.
 * @return the first, enum dj_parse_mdoc_argument.
 */
static
int
d_internal_md_first_of(
    uint32_t _set,
    uint32_t _among
)
{
    // each flag, in the enumeration's order
    for (int i = 1; i <= (int)D_PARSE_MDOC_ARG_WORDS; ++i)
    {
        // the first of the kind that was read
        if ((_set & _among & (1u << (unsigned)i)) != 0u)
        {
            return i;
        }
    }

    return (int)D_PARSE_MDOC_ARG_NONE;
}

// D_INTERNAL_MD_LIST_TYPES
//   constant: the flags that give a list's type, as bits.
#define D_INTERNAL_MD_LIST_TYPES                                              \
    ( (1u << D_PARSE_MDOC_ARG_BULLET) | (1u << D_PARSE_MDOC_ARG_COLUMN) |     \
      (1u << D_PARSE_MDOC_ARG_DASH)   | (1u << D_PARSE_MDOC_ARG_DIAG)   |     \
      (1u << D_PARSE_MDOC_ARG_ENUM)   | (1u << D_PARSE_MDOC_ARG_HANG)   |     \
      (1u << D_PARSE_MDOC_ARG_HYPHEN) | (1u << D_PARSE_MDOC_ARG_INSET)  |     \
      (1u << D_PARSE_MDOC_ARG_ITEM)   | (1u << D_PARSE_MDOC_ARG_OHANG)  |     \
      (1u << D_PARSE_MDOC_ARG_TAG) )
// D_INTERNAL_MD_DISPLAY_TYPES
//   constant: the flags that give a display's type, as bits.
#define D_INTERNAL_MD_DISPLAY_TYPES                                           \
    ( (1u << D_PARSE_MDOC_ARG_CENTERED) | (1u << D_PARSE_MDOC_ARG_FILLED) |   \
      (1u << D_PARSE_MDOC_ARG_LITERAL)  | (1u << D_PARSE_MDOC_ARG_RAGGED) |   \
      (1u << D_PARSE_MDOC_ARG_UNFILLED) )
// D_INTERNAL_MD_FONT_TYPES
//   constant: the flags that give a font block's font, as bits.
#define D_INTERNAL_MD_FONT_TYPES                                              \
    ( (1u << D_PARSE_MDOC_ARG_EMPHASIS) | (1u << D_PARSE_MDOC_ARG_LITERAL) |  \
      (1u << D_PARSE_MDOC_ARG_SYMBOLIC) )

/**
 * @brief Whether a word is .Bf's font given as a macro's name: Em, Li or Sy.
 *
 * @param[in] _p      the parser, its line split.
 * @param[in] _index  the word.
 * @return true where it is.
 */
static
bool
d_internal_md_font_word(
    const struct dj_internal_md_parser* _p,
    uint32_t                            _index
)
{
    // no such word, or not two characters
    if ( (_index >= _p->word_count) ||
         (_p->words[_index].end - _p->words[_index].start != 2u) )
    {
        return false;
    }

    const char* word = _p->line + _p->words[_index].start;

    return ( (memcmp(word,
                     "Em",
                     2u) == 0) ||
             (memcmp(word,
                     "Li",
                     2u) == 0) ||
             (memcmp(word,
                     "Sy",
                     2u) == 0) );
}

/**
 * @brief Reads a full-explicit block's type from its flags: a list's, kept
 *        on the block; a display's, whether it is literal; a font block's;
 *        each missing said, and the default taken.
 *
 * @param[in,out] _p       the parser.
 * @param[in,out] _block   the block.
 * @param[in]     _set     the flags given, a bit by argument.
 * @param[in]     _fonted  whether .Bf's font is given as a word.
 * @return 1 for a literal display, else 0.
 */
static
uint8_t
d_internal_md_explicit_type(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_node*   _block,
    uint32_t                      _set,
    bool                          _fonted
)
{
    const int macro   = (int)_block->macro;
    uint8_t   literal = 0u;

    // a list's type: the first given, or -item
    if (macro == (int)D_PARSE_MDOC_MACRO_BL)
    {
        _block->list =
            (uint8_t)d_internal_md_first_of(_set,
                                            D_INTERNAL_MD_LIST_TYPES);

        // no type given
        if (_block->list == (uint8_t)D_PARSE_MDOC_ARG_NONE)
        {
            d_internal_md_defaulted(_p,
                                    "Bl",
                                    "list type",
                                    "-item");
            _block->list = (uint8_t)D_PARSE_MDOC_ARG_ITEM;
        }
    }
    else if (macro == (int)D_PARSE_MDOC_MACRO_BD)
    {
        const int type = d_internal_md_first_of(_set,
                                                D_INTERNAL_MD_DISPLAY_TYPES);

        // no type given
        if (type == (int)D_PARSE_MDOC_ARG_NONE)
        {
            d_internal_md_defaulted(_p,
                                    "Bd",
                                    "display type",
                                    "-ragged");
        }

        literal = (uint8_t)( (type == (int)D_PARSE_MDOC_ARG_LITERAL) ||
                             (type == (int)D_PARSE_MDOC_ARG_UNFILLED) );
    }
    else if ( (macro == (int)D_PARSE_MDOC_MACRO_BF)                &&
              (d_internal_md_first_of(_set,
                                      D_INTERNAL_MD_FONT_TYPES) ==
               (int)D_PARSE_MDOC_ARG_NONE)                         &&
              (!_fonted) )
    {
        d_internal_md_defaulted(_p,
                                "Bf",
                                "font",
                                "no change of font");
    }
    else if ( (macro == (int)D_PARSE_MDOC_MACRO_BK) &&
              (_set == 0u) )
    {
        d_internal_md_defaulted(_p,
                                "Bk",
                                "-words",
                                "-words");
    }

    return literal;
}

/**
 * @brief Reads a full-explicit block's line: .Bd, .Bf, .Bk, .Bl. Its flags,
 *        then any words as its head, then its body, open to its closing
 *        macro.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_full_explicit(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* block =
        d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT);

    // no room, or too deep
    if (block == NULL)
    {
        return;
    }

    const uint32_t set     = d_internal_md_arguments(_p,
                                                     _macro,
                                                     _index);
    const uint8_t  literal =
        d_internal_md_explicit_type(_p,
                                    block,
                                    set,
                                    d_internal_md_font_word(_p,
                                                            *_index));

    // the words after the flags, a head
    if (*_index < _p->word_count)
    {
        // .Bd and .Bk take none
        if ( (_macro == (int)D_PARSE_MDOC_MACRO_BD) ||
             (_macro == (int)D_PARSE_MDOC_MACRO_BK) )
        {
            d_internal_md_warn(_p,
                               (uint16_t)D_PARSE_MDOC_DIAG_IGNORED,
                               _p->words[*_index].from,
                               _p->size,
                               block->text,
                               "what",
                               "words after its flags");
        }

        struct dj_internal_md_node* node =
            d_internal_md_open(_p,
                               (uint8_t)D_PARSE_MDOC_NODE_HEAD,
                               _macro,
                               _p->words[*_index].from,
                               _p->words[*_index].from,
                               (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

        // no room, or too deep
        if (node == NULL)
        {
            return;
        }

        d_internal_md_words_plain(_p,
                                  _index);
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    struct dj_internal_md_node* body =
        d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BODY,
                           _macro,
                           _p->size,
                           _p->size,
                           (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT);

    // a literal display's body keeps its lines as written
    if (body != NULL)
    {
        body->literal = literal;
    }

    return;
}

/**
 * @brief Reports a closing macro with nothing open for it to close, and
 *        drops it.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the closing macro.
 * @param[in]     _from      its first byte in the line.
 * @param[in]     _name_end  one past its name.
 */
static
void
d_internal_md_stray(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end
)
{
    d_internal_md_warn(_p,
                       (uint16_t)D_PARSE_MDOC_DIAG_STRAY,
                       _from,
                       _name_end,
                       d_parse_mdoc_macro_name(_macro),
                       NULL,
                       NULL);

    return;
}

/**
 * @brief Reads a closing macro: closes its block, what is still open inside
 *        it reported as broken; .Ec's word is the block's tail.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the closing macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the tail's, after.
 */
static
void
d_internal_md_closing(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    const char*                 name   = d_parse_mdoc_macro_name(_macro);
    struct dj_internal_md_node* target =
        d_internal_md_find(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           d_internal_md_row_pair(_macro));

    // nothing open for it to close
    if ( (target == NULL) ||
         (target->scope != (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT) )
    {
        d_internal_md_stray(_p,
                            _macro,
                            _from,
                            _name_end);

        return;
    }

    // a block inside still open: an END where the target's content ends,
    // the target closing when that block does
    if (d_internal_md_break(_p,
                            target,
                            _macro,
                            _p->map[_from],
                            _p->map[_p->size]))
    {
        d_internal_md_tail(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_END,
                           _macro,
                           _from,
                           _name_end,
                           _index);
    }
    else
    {
        d_internal_md_unwind(_p,
                             target,
                             NULL,
                             _from);

        // .Ec's closing delimiter is the block's tail
        if (_macro == (int)D_PARSE_MDOC_MACRO_EC)
        {
            d_internal_md_tail(_p,
                               (uint8_t)D_PARSE_MDOC_NODE_TAIL,
                               _macro,
                               _from,
                               _name_end,
                               _index);
        }

        d_internal_md_close(_p,
                            _name_end);
        d_internal_md_pending(_p);
    }

    // the closing macros of displays, lists and references take no words
    if ( ((d_parse_mdoc_macro_traits(_macro) &
           D_PARSE_MDOC_TRAIT_PARSED) == 0u) &&
         (*_index < _p->word_count) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_IGNORED,
                           _p->words[*_index].from,
                           _p->size,
                           name,
                           "what",
                           "words");
        d_internal_md_words_plain(_p,
                                  _index);
    }

    return;
}

/**
 * @brief Reads a section's or a subsection's line: .Sh closes every block
 *        open, .Ss those of its section; then the block, its head open to
 *        the line's end.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     .Sh or .Ss.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_section(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* stop = _p->document;

    // .Ss stays inside its section's body
    if (_macro == (int)D_PARSE_MDOC_MACRO_SS)
    {
        struct dj_internal_md_node* body =
            d_internal_md_find(_p,
                               (uint8_t)D_PARSE_MDOC_NODE_BODY,
                               (int)D_PARSE_MDOC_MACRO_SH);

        stop = (body != NULL) ? body : _p->document;
    }
    else
    {
        _p->synopsis = 0u;
    }

    d_internal_md_unwind(_p,
                         stop,
                         (_macro == (int)D_PARSE_MDOC_MACRO_SH) ? ".Sh"
                                                                : ".Ss",
                         _from);

    // no room, or too deep
    if ( (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                             _macro,
                             _from,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) == NULL) ||
         (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_HEAD,
                             _macro,
                             _name_end,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL) )
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        true,
                        false);

    return;
}

/**
 * @brief Reads .Nd: a block whose body holds its line's words and the lines
 *        after it, to the next .Sh.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_description(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    // no room, or too deep
    if ( (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                             (int)D_PARSE_MDOC_MACRO_ND,
                             _from,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) == NULL) ||
         (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_BODY,
                             (int)D_PARSE_MDOC_MACRO_ND,
                             _name_end,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) == NULL) )
    {
        return;
    }

    d_internal_md_words_plain(_p,
                              _index);

    return;
}

/**
 * @brief Reads a column list's item: its body, its first cell open, the
 *        line's words in it, its tabs and .Ta beginning the next cells.
 *
 * @param[in,out] _p         the parser, the item's block open.
 * @param[in]     _first     the first cell's first byte in the line.
 * @param[in]     _name_end  one past .It's name.
 * @param[in,out] _index     the next word; past the line's, after.
 */
static
void
d_internal_md_column_item(
    struct dj_internal_md_parser* _p,
    uint32_t                      _first,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    // no room, or too deep
    if ( (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_BODY,
                             (int)D_PARSE_MDOC_MACRO_IT,
                             _name_end,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) ==
          NULL)                                                        ||
         (d_internal_md_add(_p,
                            (uint8_t)D_PARSE_MDOC_NODE_CELL,
                            (uint16_t)D_PARSE_MDOC_MACRO_IT,
                            _first,
                            (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) ==
          NULL) )
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        true,
                        false);

    return;
}

/**
 * @brief Reads an item's head, where its list's type has heads: the line's
 *        words, its body opened at the line's end; where the type has none,
 *        the body at once, or, where words are given, a head of them, read
 *        as mandoc reads them, macros called, and said.
 *
 * @param[in,out] _p         the parser, the item's block open.
 * @param[in]     _type      the list's type, enum dj_parse_mdoc_argument.
 * @param[in]     _first     the first word's first byte in the line.
 * @param[in]     _name_end  one past .It's name.
 * @param[in,out] _index     the next word; past the line's, after.
 */
static
void
d_internal_md_item_head(
    struct dj_internal_md_parser* _p,
    uint8_t                       _type,
    uint32_t                      _first,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    const bool headless = ( (_type == (uint8_t)D_PARSE_MDOC_ARG_BULLET) ||
                            (_type == (uint8_t)D_PARSE_MDOC_ARG_DASH)   ||
                            (_type == (uint8_t)D_PARSE_MDOC_ARG_HYPHEN) ||
                            (_type == (uint8_t)D_PARSE_MDOC_ARG_ENUM)   ||
                            (_type == (uint8_t)D_PARSE_MDOC_ARG_ITEM) );

    // a headless list's item with words: they are kept, as a head, and said
    if ( (headless) &&
         (*_index < _p->word_count) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_IGNORED,
                           _first,
                           _p->size,
                           "It",
                           "what",
                           "words in a list of this type");
    }

    // a headless list's item without words: its body now
    if ( (headless) &&
         (*_index >= _p->word_count) )
    {
        (void)d_internal_md_open(_p,
                                 (uint8_t)D_PARSE_MDOC_NODE_BODY,
                                 (int)D_PARSE_MDOC_MACRO_IT,
                                 _name_end,
                                 _name_end,
                                 (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT);

        return;
    }

    // a head of the line's words, its body opened at the line's end
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_HEAD,
                           (int)D_PARSE_MDOC_MACRO_IT,
                           _first,
                           _first,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL)
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        (_type != (uint8_t)D_PARSE_MDOC_ARG_DIAG),
                        false);

    return;
}

/**
 * @brief Reads .It: it closes its list's last item, then opens one as its
 *        list's type gives it: a head of its words (parsed but in a -diag
 *        list), no head in a -bullet list and its kin, or a first cell in a
 *        -column list.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_item(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* list =
        d_internal_md_find(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           (int)D_PARSE_MDOC_MACRO_BL);

    // .It stands only in a list
    if ( (list == NULL)                                        ||
         (list->last == NULL)                                  ||
         (list->last->type != (uint8_t)D_PARSE_MDOC_NODE_BODY) ||
         (list->last->open == 0u) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_MISPLACED,
                           _from,
                           _p->size,
                           "It",
                           "where",
                           "outside a list");
        *_index = _p->word_count;

        return;
    }

    const uint8_t type = list->list;

    d_internal_md_unwind(_p,
                         list->last,
                         ".It",
                         _from);

    struct dj_internal_md_node* item =
        d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           (int)D_PARSE_MDOC_MACRO_IT,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT);

    // no room, or too deep
    if (item == NULL)
    {
        return;
    }

    item->list = type;

    const uint32_t first = (*_index < _p->word_count)
                           ? _p->words[*_index].from : _name_end;

    // a column list's item: a body, its first cell open
    if (type == (uint8_t)D_PARSE_MDOC_ARG_COLUMN)
    {
        d_internal_md_column_item(_p,
                                  first,
                                  _name_end,
                                  _index);

        return;
    }

    d_internal_md_item_head(_p,
                            type,
                            first,
                            _name_end,
                            _index);

    return;
}

/**
 * @brief Reads .Nm where it begins a SYNOPSIS line: it closes the last such
 *        block, then opens one whose head is its leading words and whose
 *        body is the rest, to the next .Nm, .Sh or .Ss.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_synopsis_name(
    struct dj_internal_md_parser* _p,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* last =
        d_internal_md_find(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           (int)D_PARSE_MDOC_MACRO_NM);

    // the last .Nm block, where one is open, closes
    if ( (last != NULL) &&
         (last->scope == (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) )
    {
        d_internal_md_unwind(_p,
                             last,
                             ".Nm",
                             _from);
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    // no room, or too deep
    if ( (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                             (int)D_PARSE_MDOC_MACRO_NM,
                             _from,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) == NULL) ||
         (d_internal_md_open(_p,
                             (uint8_t)D_PARSE_MDOC_NODE_HEAD,
                             (int)D_PARSE_MDOC_MACRO_NM,
                             _name_end,
                             _name_end,
                             (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL) )
    {
        return;
    }

    // the head: the words before the first call or delimiter
    while ( (*_index < _p->word_count)                         &&
            (_p->words[*_index].tab == 0u)                     &&
            (d_internal_md_call(_p,
                                &_p->words[*_index]) ==
             (int)D_PARSE_MDOC_MACRO_NONE)                     &&
            (d_internal_md_delim(_p,
                                 &_p->words[*_index]) == 0u) )
    {
        (void)d_internal_md_word_text(_p,
                                      *_index,
                                      false);
        *_index += 1u;
    }

    d_internal_md_close(_p,
                        D_INTERNAL_MD_AT_CHILDREN);

    // no room, or too deep
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BODY,
                           (int)D_PARSE_MDOC_MACRO_NM,
                           _name_end,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_IMPLICIT) == NULL)
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        true,
                        false);

    return;
}

/**
 * @brief Reads a partial-explicit block's opening macro: .Ao and its kin,
 *        .Eo with its head, .Fo with its name, .Rs; its body open to its
 *        closing macro.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the words read, after.
 */
static
void
d_internal_md_partial_explicit(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    // no room, or too deep
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT) == NULL)
    {
        return;
    }

    // .Eo's opening delimiter, .Fo's name: a head
    if ( (_macro == (int)D_PARSE_MDOC_MACRO_EO) ||
         (_macro == (int)D_PARSE_MDOC_MACRO_FO) )
    {
        // no room, or too deep
        if (d_internal_md_open(_p,
                               (uint8_t)D_PARSE_MDOC_NODE_HEAD,
                               _macro,
                               _name_end,
                               _name_end,
                               (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL)
        {
            return;
        }

        // its one word, where one follows that calls nothing
        if ( (*_index < _p->word_count)       &&
             (_p->words[*_index].tab == 0u)   &&
             (d_internal_md_call(_p,
                                 &_p->words[*_index]) ==
              (int)D_PARSE_MDOC_MACRO_NONE) )
        {
            (void)d_internal_md_word_text(_p,
                                          *_index,
                                          false);
            *_index += 1u;
        }

        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    const uint32_t first = (*_index < _p->word_count)
                           ? _p->words[*_index].from : _name_end;

    // no room, or too deep
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BODY,
                           _macro,
                           first,
                           first,
                           (uint8_t)D_INTERNAL_MD_SCOPE_EXPLICIT) == NULL)
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        ( (d_parse_mdoc_macro_traits(_macro) &
                           D_PARSE_MDOC_TRAIT_PARSED) != 0u ),
                        false);

    return;
}

/**
 * @brief Reads a partial-implicit block: its opening delimiters before its
 *        body, its body the line's words, and the line's closing punctuation
 *        after the block.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the words read, after.
 */
static
void
d_internal_md_partial_implicit(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_node* block =
        d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (block == NULL)
    {
        return;
    }

    // the opening delimiters stand before the body
    while ( (*_index < _p->word_count) &&
            (d_internal_md_delim(_p,
                                 &_p->words[*_index]) ==
             D_PARSE_MDOC_FLAG_DELIM_OPEN) )
    {
        (void)d_internal_md_word_text(_p,
                                      *_index,
                                      true);
        *_index += 1u;
    }

    const uint32_t first = (*_index < _p->word_count)
                           ? _p->words[*_index].from : _name_end;

    // no room, or too deep
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BODY,
                           _macro,
                           first,
                           first,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL)
    {
        return;
    }

    d_internal_md_words(_p,
                        _index,
                        true,
                        true);

    // the line's closing punctuation: the block ends before it; or, where
    // an explicit block inside it is open, its content ends there, and it
    // with that block
    if ( (block->open != 0u) &&
         (d_internal_md_trailing(_p,
                                 *_index)) )
    {
        const uint32_t at = *_index;

        // a block inside still open: an END before the punctuation
        if (d_internal_md_break(_p,
                                block,
                                _macro,
                                block->offset,
                                _p->map[_p->size]))
        {
            d_internal_md_tail(_p,
                               (uint8_t)D_PARSE_MDOC_NODE_END,
                               _macro,
                               _p->words[at].from,
                               _p->words[at].from,
                               _index);
        }
        else
        {
            d_internal_md_unwind(_p,
                                 block,
                                 NULL,
                                 _p->words[at].from);
            d_internal_md_close(_p,
                                D_INTERNAL_MD_AT_CHILDREN);
        }

        // the punctuation, after the block or its END
        while ( (*_index < _p->word_count) &&
                (_p->failed == 0u) )
        {
            (void)d_internal_md_word_text(_p,
                                          *_index,
                                          true);
            *_index += 1u;
        }
    }

    return;
}

/**
 * @brief Reads an in-line macro that takes its whole line: no calls, no
 *        delimiters set apart (.Dd, .Pp, .%A, .Ex, .Sm, ...).
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the line's words, after.
 */
static
void
d_internal_md_whole_line(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    // no room, or too deep
    if (d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE) == NULL)
    {
        return;
    }

    // .Ex and .Rv take -std, and say so when it is missing
    if ( ((d_internal_md_row_flags(_macro) & D_INTERNAL_MD_ROW_ARGS) != 0u) &&
         (d_internal_md_arguments(_p,
                                  _macro,
                                  _index) == 0u) )
    {
        d_internal_md_defaulted(_p,
                                d_parse_mdoc_macro_name(_macro),
                                "-std",
                                "-std");
    }

    const int most = d_internal_md_row_args(_macro);

    // a macro of no words given some, or of one word given more: what is
    // past its count is kept as read, and said
    if ( (most >= 0) &&
         (*_index + (uint32_t)most < _p->word_count) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_IGNORED,
                           _p->words[*_index + (uint32_t)most].from,
                           _p->size,
                           d_parse_mdoc_macro_name(_macro),
                           "what",
                           (most == 0) ? "words" : "words past its first");
    }

    const uint32_t word = *_index;

    // a macro of at least one word given none
    if ( (most == D_INTERNAL_MD_ARGS_SOME) &&
         (word >= _p->word_count) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_EMPTY,
                           _from,
                           _name_end,
                           d_parse_mdoc_macro_name(_macro),
                           NULL,
                           NULL);
    }

    d_internal_md_words_plain(_p,
                              _index);
    d_internal_md_close(_p,
                        D_INTERNAL_MD_AT_CHILDREN);

    // .Sm on, off, or, with no word, the other, from the next node on
    if (_macro == (int)D_PARSE_MDOC_MACRO_SM)
    {
        const bool any = (word < _p->word_count);

        // no word: spacing turns over; else off is off, anything else on
        if (!any)
        {
            _p->smoff = (uint8_t)((_p->smoff == 0u) ? 1u : 0u);
        }
        else
        {
            _p->smoff = (uint8_t)( (_p->words[word].end -
                                    _p->words[word].start == 3u) &&
                                   (memcmp(_p->line + _p->words[word].start,
                                           "off",
                                           3u) == 0) );
        }
    }

    return;
}

// dj_internal_md_inline
//   struct: an in-line macro's scope as it is read: the macro, where its name
// stands, its count of words, whether it takes them as they stand and
// whether it calls macros, its first word, its element open now, the words
// it has taken, and whether its scope resumes after a delimiter.
struct dj_internal_md_inline
{
    struct dj_internal_md_node* element;
    uint32_t                    from;
    uint32_t                    name_end;
    uint32_t                    start;
    int                         macro;
    int                         most;
    int                         taken;
    bool                        literal;
    bool                        parsed;
    bool                        resume;
};

/**
 * @brief Reads a macro that takes no words, .Ap, .Ns and the like: its
 *        element, closed at once, the spacing it takes away taken before any
 *        word that follows, and before it too for .Ap.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte in the line.
 * @param[in]     _name_end  one past its name.
 */
static
void
d_internal_md_in_line_none(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end
)
{
    struct dj_internal_md_node* element =
        d_internal_md_open(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                           _macro,
                           _from,
                           _name_end,
                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (element == NULL)
    {
        return;
    }

    d_internal_md_close(_p,
                        D_INTERNAL_MD_AT_CHILDREN);
    _p->nospace = 1u;

    // .Ap takes the space before it away too
    if (_macro == (int)D_PARSE_MDOC_MACRO_AP)
    {
        element->flags |= D_PARSE_MDOC_FLAG_NOSPACE;
    }

    return;
}

/**
 * @brief Whether a word ends an in-line macro's scope: a tab, a call, or the
 *        line's closing punctuation; .Es and .Pf take their words as they
 *        stand.
 *
 * @param[in] _p      the parser.
 * @param[in] _run    the scope.
 * @param[in] _index  the word.
 * @return true where it does.
 */
static
bool
d_internal_md_in_line_ends(
    const struct dj_internal_md_parser* _p,
    const struct dj_internal_md_inline* _run,
    uint32_t                            _index
)
{
    const struct dj_internal_md_word* word = &_p->words[_index];

    return ( (word->tab != 0u)                                         ||
             ( (_run->parsed) &&
               (d_internal_md_call(_p,
                                   word) !=
                (int)D_PARSE_MDOC_MACRO_NONE) )                        ||
             ( ( (!_run->literal) ||
                 (_run->macro == (int)D_PARSE_MDOC_MACRO_LK) ) &&
               (d_internal_md_trailing(_p,
                                       _index)) ) );
}

/**
 * @brief Reads a delimiter in an in-line macro's scope: the element open
 *        closed before it, an empty element first where closing punctuation
 *        comes before any word; the delimiter's text after; the scope
 *        resuming at the next word, but for .Fn.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _run    the scope.
 * @param[in]     _delim  the delimiter's kind, D_PARSE_MDOC_FLAG_DELIM_*.
 * @param[in,out] _index  the delimiter; past it, after.
 */
static
void
d_internal_md_in_line_delim(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_inline* _run,
    uint32_t                      _delim,
    uint32_t*                     _index
)
{
    // closing punctuation with no word yet: the macro, empty
    if ( (_run->element == NULL) &&
         (_delim == D_PARSE_MDOC_FLAG_DELIM_CLOSE) )
    {
        _run->element = d_internal_md_open(_p,
                                           (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                           _run->macro,
                                           _run->from,
                                           _run->name_end,
                                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);
    }

    // the element open, closed before the delimiter
    if ( (_run->element != NULL) &&
         (_run->element->open != 0u) )
    {
        d_internal_md_unwind(_p,
                             _run->element,
                             NULL,
                             _p->words[*_index].from);
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    (void)d_internal_md_word_text(_p,
                                  *_index,
                                  true);
    *_index      += 1u;
    _run->resume  = (_run->macro != (int)D_PARSE_MDOC_MACRO_FN);

    return;
}

/**
 * @brief Takes a word into an in-line macro's scope, a closed scope resumed
 *        as a new element first; the scope ended where its count is reached.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _run    the scope.
 * @param[in,out] _index  the word; past it, after.
 * @return false where the scope is done, before the word or with it.
 */
static
bool
d_internal_md_in_line_word(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_inline* _run,
    uint32_t*                     _index
)
{
    const struct dj_internal_md_word* word = &_p->words[*_index];

    // a closed scope resumes, but where it has taken its count
    if ( (_run->element == NULL) ||
         (_run->element->open == 0u) )
    {
        const bool first = (*_index == _run->start);

        // .Fn does not resume, and a counted macro is done
        if ( (!_run->resume) ||
             ( (_run->most >= 0) &&
               (_run->taken >= _run->most) ) )
        {
            return false;
        }

        _run->element = d_internal_md_open(_p,
                                           (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                           _run->macro,
                                           first ? _run->from : word->from,
                                           first ? _run->name_end
                                                 : word->from,
                                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

        // no room, or too deep
        if (_run->element == NULL)
        {
            return false;
        }
    }

    (void)d_internal_md_word_text(_p,
                                  *_index,
                                  false);
    *_index     += 1u;
    _run->taken += 1;

    // the count reached: the scope ends
    if ( (_run->most >= 0) &&
         (_run->taken >= _run->most) )
    {
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);

        return false;
    }

    return true;
}

/**
 * @brief Ends an in-line macro's scope: an element made where it was given
 *        no word, the element open closed, a macro of at least one word
 *        given none said, and .Pf's spacing taken away.
 *
 * @param[in,out] _p      the parser.
 * @param[in,out] _run    the scope.
 * @param[in]     _flags  the flags .An was given, a bit by argument.
 * @param[in]     _index  the next word.
 */
static
void
d_internal_md_in_line_end(
    struct dj_internal_md_parser* _p,
    struct dj_internal_md_inline* _run,
    uint32_t                      _flags,
    uint32_t                      _index
)
{
    // a macro given no word at all: the macro, empty
    if (_run->element == NULL)
    {
        _run->element = d_internal_md_open(_p,
                                           (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                           _run->macro,
                                           _run->from,
                                           _run->name_end,
                                           (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

        // no room, or too deep
        if (_run->element == NULL)
        {
            return;
        }
    }

    // the scope still open, closed here
    if (_run->element->open != 0u)
    {
        d_internal_md_unwind(_p,
                             _run->element,
                             NULL,
                             (_index < _p->word_count)
                             ? _p->words[_index].from : _p->size);
        d_internal_md_close(_p,
                            D_INTERNAL_MD_AT_CHILDREN);
    }

    // a macro of at least one word given none, nor a flag (.An -split)
    if ( (_run->most == D_INTERNAL_MD_ARGS_SOME) &&
         (_run->taken == 0)                      &&
         (_flags == 0u) )
    {
        d_internal_md_warn(_p,
                           (uint16_t)D_PARSE_MDOC_DIAG_EMPTY,
                           _run->from,
                           _run->name_end,
                           d_parse_mdoc_macro_name(_run->macro),
                           NULL,
                           NULL);
    }

    // .Pf takes the space after its prefix away
    if (_run->macro == (int)D_PARSE_MDOC_MACRO_PF)
    {
        _p->nospace = 1u;
    }

    return;
}

/**
 * @brief Reads an in-line macro: its words up to a call, a delimiter, its
 *        count, or the line's closing punctuation; after a delimiter, its
 *        scope resumes as a new element at the next word, but for .Fn.
 *        Opening delimiters before its first word stand before it.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the words read, after.
 */
static
void
d_internal_md_in_line(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    struct dj_internal_md_inline run   = {0};
    uint32_t                     flags = 0u;

    run.macro    = _macro;
    run.from     = _from;
    run.name_end = _name_end;
    run.start    = *_index;
    run.most     = d_internal_md_row_args(_macro);
    run.literal  = ((d_internal_md_row_flags(_macro) &
                     D_INTERNAL_MD_ROW_LITERAL) != 0u);
    run.parsed   = ((d_parse_mdoc_macro_traits(_macro) &
                     D_PARSE_MDOC_TRAIT_PARSED) != 0u);
    run.resume   = true;

    // a macro of no words
    if (run.most == 0)
    {
        d_internal_md_in_line_none(_p,
                                   _macro,
                                   _from,
                                   _name_end);

        return;
    }

    // .An's flags stand in its first element
    if ((d_internal_md_row_flags(_macro) & D_INTERNAL_MD_ROW_ARGS) != 0u)
    {
        run.element = d_internal_md_open(_p,
                                         (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                         _macro,
                                         _from,
                                         _name_end,
                                         (uint8_t)D_INTERNAL_MD_SCOPE_LINE);
        flags       = d_internal_md_arguments(_p,
                                              _macro,
                                              _index);
    }

    // each word the macro may take, to what ends its scope
    while ( (*_index < _p->word_count)          &&
            (_p->failed == 0u)                  &&
            (!d_internal_md_in_line_ends(_p,
                                         &run,
                                         *_index)) )
    {
        const uint32_t delim = (run.literal)
                               ? 0u
                               : d_internal_md_delim(_p,
                                                     &_p->words[*_index]);

        // a delimiter interrupts the scope, and stands between elements
        if (delim != 0u)
        {
            d_internal_md_in_line_delim(_p,
                                        &run,
                                        delim,
                                        _index);

            continue;
        }

        // a word taken, or the scope done
        if (!d_internal_md_in_line_word(_p,
                                        &run,
                                        _index))
        {
            break;
        }
    }

    // no room, or too deep: the read stops
    if ( (_p->failed != 0u) &&
         (run.element == NULL) )
    {
        return;
    }

    d_internal_md_in_line_end(_p,
                              &run,
                              flags,
                              *_index);

    return;
}

/**
 * @brief Reads a full-implicit macro: .Sh and .Ss, .Nd, or .It.
 *
 * @param[in,out] _p         the parser.
 * @param[in]     _macro     the macro.
 * @param[in]     _from      its first byte in the line.
 * @param[in]     _name_end  one past its name.
 * @param[in,out] _index     the next word; past the words read, after.
 */
static
void
d_internal_md_full_implicit(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    // .Sh and .Ss, .Nd, .It
    if ( (_macro == (int)D_PARSE_MDOC_MACRO_SH) ||
         (_macro == (int)D_PARSE_MDOC_MACRO_SS) )
    {
        d_internal_md_section(_p,
                              _macro,
                              _from,
                              _name_end,
                              _index);
    }
    else if (_macro == (int)D_PARSE_MDOC_MACRO_ND)
    {
        d_internal_md_description(_p,
                                  _from,
                                  _name_end,
                                  _index);
    }
    else
    {
        d_internal_md_item(_p,
                           _from,
                           _name_end,
                           _index);
    }

    return;
}

/*
d_internal_md_macro
  By the macro's class; .Nm and .Vt begin blocks where they begin a SYNOPSIS
line.
*/
static
void
d_internal_md_macro(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _from,
    uint32_t                      _name_end,
    uint32_t*                     _index
)
{
    const uint32_t kind  = d_parse_mdoc_macro_traits(_macro) &
                           D_PARSE_MDOC_TRAIT_CLASS;
    const bool     first = (_from == 0u);

    // .Nm and .Vt, first on a SYNOPSIS line, begin blocks
    if ( (first)                                  &&
         (_p->synopsis != 0u)                     &&
         (_macro == (int)D_PARSE_MDOC_MACRO_NM) )
    {
        d_internal_md_synopsis_name(_p,
                                    _from,
                                    _name_end,
                                    _index);

        return;
    }

    // .Vt there is a partial-implicit block
    if ( (first)                                  &&
         (_p->synopsis != 0u)                     &&
         (_macro == (int)D_PARSE_MDOC_MACRO_VT) )
    {
        d_internal_md_partial_implicit(_p,
                                       _macro,
                                       _from,
                                       _name_end,
                                       _index);

        return;
    }

    // each class reads its own way
    switch (kind)
    {
        case D_PARSE_MDOC_CLASS_FULL_EXPLICIT:
            d_internal_md_full_explicit(_p,
                                        _macro,
                                        _from,
                                        _name_end,
                                        _index);
            break;
        case D_PARSE_MDOC_CLASS_FULL_IMPLICIT:
            d_internal_md_full_implicit(_p,
                                        _macro,
                                        _from,
                                        _name_end,
                                        _index);
            break;
        case D_PARSE_MDOC_CLASS_PARTIAL_EXPLICIT:
            d_internal_md_partial_explicit(_p,
                                           _macro,
                                           _from,
                                           _name_end,
                                           _index);
            break;
        case D_PARSE_MDOC_CLASS_PARTIAL_IMPLICIT:
            d_internal_md_partial_implicit(_p,
                                           _macro,
                                           _from,
                                           _name_end,
                                           _index);
            break;
        case D_PARSE_MDOC_CLASS_SPECIAL:
            d_internal_md_next_cell(_p,
                                    _from,
                                    false);
            break;
        case D_PARSE_MDOC_CLASS_CLOSE:
            d_internal_md_closing(_p,
                                  _macro,
                                  _from,
                                  _name_end,
                                  _index);
            break;
        default:
            // an in-line macro: its whole line, or its own scope
            if ((d_internal_md_row_flags(_macro) &
                 D_INTERNAL_MD_ROW_EOLN) != 0u)
            {
                d_internal_md_whole_line(_p,
                                         _macro,
                                         _from,
                                         _name_end,
                                         _index);
            }
            else
            {
                d_internal_md_in_line(_p,
                                      _macro,
                                      _from,
                                      _name_end,
                                      _index);
            }

            break;
    }

    return;
}


//==============================================================================
// 5.  LINES
//==============================================================================

/**
 * @brief Reads a macro line: its macro, its words as the macro takes them,
 *        and the words left after it, as text or calls.
 *
 * @param[in,out] _p         the parser, a control line read.
 * @param[in]     _macro     the line's macro.
 * @param[in]     _name_end  one past its name in the line.
 */
static
void
d_internal_md_macro_line(
    struct dj_internal_md_parser* _p,
    int                           _macro,
    uint32_t                      _name_end
)
{
    uint32_t index = 0u;

    // a macro in a list's body is outside its items, but .It, a closing
    // macro, and those that print nothing: .Sm, .Tg, .Db
    if ( (_macro != (int)D_PARSE_MDOC_MACRO_IT)                   &&
         ((d_parse_mdoc_macro_traits(_macro) &
           D_PARSE_MDOC_TRAIT_CLASS) !=
          (uint32_t)D_PARSE_MDOC_CLASS_CLOSE)                     &&
         (_macro != (int)D_PARSE_MDOC_MACRO_SM)                   &&
         (_macro != (int)D_PARSE_MDOC_MACRO_TG)                   &&
         (_macro != (int)D_PARSE_MDOC_MACRO_DB) )
    {
        d_internal_md_outside(_p,
                              d_parse_mdoc_macro_name(_macro));
    }

    // a line of a legacy column list implies an item
    const bool implied = ( (d_internal_md_in_columns(_p))             &&
                           (_macro != (int)D_PARSE_MDOC_MACRO_IT)     &&
                           (_macro != (int)D_PARSE_MDOC_MACRO_EL) );

    // the item's block, body and first cell
    if (implied)
    {
        d_internal_md_implied_item(_p);
    }

    const struct dj_internal_md_node* list =
        d_internal_md_find(_p,
                           (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                           (int)D_PARSE_MDOC_MACRO_BL);

    d_internal_md_split(_p,
                        _name_end,
                        ( (implied) ||
                          ( (_macro == (int)D_PARSE_MDOC_MACRO_IT) &&
                            (list != NULL)                         &&
                            (list->list ==
                             (uint8_t)D_PARSE_MDOC_ARG_COLUMN) ) ));
    d_internal_md_macro(_p,
                        _macro,
                        0u,
                        _name_end,
                        &index);
    d_internal_md_words(_p,
                        &index,
                        ( (d_parse_mdoc_macro_traits(_macro) &
                           D_PARSE_MDOC_TRAIT_PARSED) != 0u ),
                        false);

    return;
}

/**
 * @brief Reads a line whose name neither mdoc(7) nor roff(7) knows: an
 *        element of its own, its words as text, reported.
 *
 * @param[in,out] _p         the parser, a control line read.
 * @param[in]     _name      the name's first byte in the line.
 * @param[in]     _name_end  one past it.
 */
static
void
d_internal_md_unknown_line(
    struct dj_internal_md_parser* _p,
    uint32_t                      _name,
    uint32_t                      _name_end
)
{
    uint32_t                    index   = 0u;
    struct dj_internal_md_node* element =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                          (uint16_t)D_PARSE_MDOC_MACRO_UNKNOWN,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_LINE);

    // no room, or too deep
    if (element == NULL)
    {
        return;
    }

    element->text = d_internal_md_copy(_p->reader,
                                       _p->line + _name,
                                       _name_end - _name);
    element->size = (element->text != NULL) ? (_name_end - _name) : 0u;
    element->end  = _p->map[_name_end];

    // the name, reported as no macro
    if (element->text != NULL)
    {
        const char* const names[2] = {"name", NULL};
        const char* const texts[2] = {element->text, NULL};
        const uint32_t    sizes[2] = {element->size, 0u};

        d_internal_md_say(_p,
                          (uint16_t)D_PARSE_MDOC_DIAG_UNKNOWN,
                          _p->map[0],
                          _p->map[_name_end],
                          names,
                          texts,
                          sizes);
    }

    d_internal_md_split(_p,
                        _name_end,
                        false);
    d_internal_md_words_plain(_p,
                              &index);
    d_internal_md_close(_p,
                        D_INTERNAL_MD_AT_CHILDREN);

    return;
}

/**
 * @brief Reads a blank line outside a literal context as the .sp it stands
 *        for, implied, with a note.
 *
 * @param[in,out] _p  the parser, its line read.
 */
static
void
d_internal_md_blank_line(
    struct dj_internal_md_parser* _p
)
{
    struct dj_internal_md_node* element =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                          (uint16_t)D_PARSE_MDOC_MACRO_ROFF,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_NONE);

    // the request it stands for, implied
    if (element != NULL)
    {
        const char* const names[2] = {NULL, NULL};
        const char* const texts[2] = {NULL, NULL};
        const uint32_t    sizes[2] = {0u, 0u};

        element->text   = "sp";
        element->size   = 2u;
        element->flags |= D_PARSE_MDOC_FLAG_IMPLIED;
        element->end    = _p->map[_p->size];
        d_internal_md_say(_p,
                          (uint16_t)D_PARSE_MDOC_DIAG_BLANK,
                          _p->map[0],
                          _p->map[_p->size],
                          names,
                          texts,
                          sizes);
    }

    return;
}

/**
 * @brief Reads a text line in a legacy column list: an item implied, its
 *        cells split at tabs.
 *
 * @param[in,out] _p    the parser, its line read.
 * @param[in]     _end  the line's end, its trailing spaces dropped.
 */
static
void
d_internal_md_column_line(
    struct dj_internal_md_parser* _p,
    uint32_t                      _end
)
{
    uint32_t from = 0u;

    d_internal_md_implied_item(_p);

    // each cell's text, a tab ending it
    for (uint32_t i = 0u; ( (i <= _end) && (_p->failed == 0u) ); ++i)
    {
        // a cell ends at a tab, or at the line's end
        if ( (i < _end) &&
             (_p->line[i] != '\t') )
        {
            continue;
        }

        // its text, where it has any
        if (i > from)
        {
            (void)d_internal_md_text(_p,
                                     NULL,
                                     from,
                                     i,
                                     0u);
        }

        // the tab begins the next cell
        if (i < _end)
        {
            d_internal_md_next_cell(_p,
                                    i,
                                    true);
        }

        from = i + 1u;
    }

    return;
}

/**
 * @brief Reads a text line: its text, decoded, its trailing spaces dropped
 *        outside a literal context; a blank line, as .sp outside one; in a
 *        legacy column list, an item of its own, a tab ending each cell.
 *
 * @param[in,out] _p  the parser, a text line read.
 */
static
void
d_internal_md_text_line(
    struct dj_internal_md_parser* _p
)
{
    const bool literal = d_internal_md_literal(_p);
    uint32_t   end     = _p->size;
    bool       blank   = true;

    // a line of spaces alone is blank
    for (uint32_t i = 0u; i < _p->size; ++i)
    {
        // anything but a space or a tab
        if ( (_p->line[i] != ' ') &&
             (_p->line[i] != '\t') )
        {
            blank = false;
            break;
        }
    }

    // a line that held only a comment is nothing
    if ( (blank) &&
         (_p->comment_end != 0u) )
    {
        return;
    }

    // a blank line outside a literal context reads as .sp
    if ( (blank) &&
         (!literal) )
    {
        d_internal_md_blank_line(_p);

        return;
    }

    d_internal_md_outside(_p,
                          "text");

    // trailing spaces are dropped, but a space escaped
    while ( (!literal)                          &&
            (end > 0u)                          &&
            (_p->line[end - 1u] == ' ')         &&
            ( (end < 2u) ||
              (_p->line[end - 2u] != '\\') ) )
    {
        end -= 1u;
    }

    // a legacy column list: an item, its cells split at tabs
    if (d_internal_md_in_columns(_p))
    {
        d_internal_md_column_line(_p,
                                  end);

        return;
    }

    (void)d_internal_md_text(_p,
                             NULL,
                             0u,
                             end,
                             literal ? D_PARSE_MDOC_FLAG_LITERAL : 0u);

    return;
}

/**
 * @brief Adds the line's comment as a COMMENT, where the reader gives them.
 *
 * @param[in,out] _p  the parser, a line read.
 */
static
void
d_internal_md_comment_node(
    struct dj_internal_md_parser* _p
)
{
    // no comment, or none asked for
    if ( (_p->comment_end == 0u) ||
         ((_p->reader->options & D_PARSE_MDOC_OPT_COMMENTS) == 0u) )
    {
        return;
    }

    struct dj_internal_md_node* node =
        d_internal_md_add(_p,
                          (uint8_t)D_PARSE_MDOC_NODE_COMMENT,
                          (uint16_t)D_PARSE_MDOC_MACRO_NONE,
                          0u,
                          (uint8_t)D_INTERNAL_MD_SCOPE_NONE);

    // no room
    if (node == NULL)
    {
        return;
    }

    const uint32_t text = _p->comment + 2u;

    d_internal_md_place(_p,
                        _p->comment,
                        node);
    node->end  = _p->comment_end;
    node->text = d_internal_md_copy(_p->reader,
                                    _p->text + text,
                                    _p->comment_end - text);
    node->size = (node->text != NULL) ? (_p->comment_end - text) : 0u;

    return;
}

/**
 * @brief Reads a control line: a macro, a request, or a name neither knows;
 *        a line of the control character alone is nothing.
 *
 * @param[in,out] _p  the parser, a control line read.
 */
static
void
d_internal_md_control_line(
    struct dj_internal_md_parser* _p
)
{
    uint32_t name = 1u;

    // spaces may come between the control character and the name
    while ( (name < _p->size) &&
            ( (_p->line[name] == ' ') ||
              (_p->line[name] == '\t') ) )
    {
        name += 1u;
    }

    // the control character alone: nothing
    if (name >= _p->size)
    {
        return;
    }

    uint32_t end = name;

    // the name, to a space or the line's end
    while ( (end < _p->size)         &&
            (_p->line[end] != ' ')   &&
            (_p->line[end] != '\t') )
    {
        end += 1u;
    }

    const int macro = d_parse_mdoc_macro_find(_p->line + name,
                                              (size_t)(end - name));

    // mdoc's macro, roff's request, or neither
    if (macro != (int)D_PARSE_MDOC_MACRO_NONE)
    {
        d_internal_md_macro_line(_p,
                                 macro,
                                 end);
    }
    else if (d_internal_md_is_request(_p->line + name,
                                      end - name))
    {
        d_internal_md_request(_p,
                              name,
                              end);
    }
    else
    {
        d_internal_md_unknown_line(_p,
                                   name,
                                   end);
    }

    return;
}

/*
d_internal_md_parse
  Each line read in turn, what it opened closed at its end; then every node
still open closed, an explicit block among them reported.
*/
bool
d_internal_md_parse(
    struct dj_internal_md_parser* _p
)
{
    // each logical line, until the page's end or a limit
    while ( (_p->failed == 0u) &&
            (d_internal_md_next_line(_p)) )
    {
        _p->first     = 1u;
        _p->text_line = (uint8_t)( (_p->size == 0u) ||
                                   ( (_p->line[0] != '.') &&
                                     (_p->line[0] != '\'') ) );

        // a comment alone on a control line is the comment
        if (_p->text_line != 0u)
        {
            d_internal_md_text_line(_p);
        }
        else
        {
            d_internal_md_control_line(_p);
        }

        d_internal_md_comment_node(_p);
        d_internal_md_line_end(_p);
    }

    // a limit stopped the read
    if ( (_p->failed != 0u) ||
         (_p->reader->state == (uint8_t)D_INTERNAL_MD_FAILED) )
    {
        return false;
    }

    // what is left open closes at the page's end
    _p->size = 0u;
    _p->map[0] = _p->length;
    d_internal_md_unwind(_p,
                         _p->document,
                         "the end of the page",
                         UINT32_MAX);
    _p->document->end  = _p->length;
    _p->document->open = 0u;

    return (_p->failed == 0u);
}
