/*******************************************************************************
* djinterp [parse.man]                                                man_mdoc.c
*
* A page read from a hand-written mdoc(7) page: definitions for man.h's
* d_parse_man_page_from_mdoc.
*   KEPT AS WRITTEN. The page's text is copied whole, and its mdoc output is
* that text; its man(7) and wiki outputs are made from the model read here.
*   THE PAGE. .Dd gives its date, the words after $Mdocdate: where it has
* them; .Dt its section; .Os its system line. NAME's first .Nm gives its
* name, and .Nd the line after it.
*   THE SYNOPSIS. Each .Nm block is a line: its name, with any .Cm after it,
* then its parts, each .Fl an option and each .Ar an argument, bracketed
* where .Op or .Oo holds them. An .Ar right after an option, in its
* brackets, is the option's value, and an optional one where .Ns and .Oo
* bracket it alone; an argument ending in ... repeats. A line with any other
* part is kept as its words, a paragraph of the section.
*   THE SECTIONS. Text and in-line macros make paragraphs, which .Pp, .Lp
* and .sp end and .br breaks; .Ss is a subsection; .Bl a list, numbered
* where it is -enum or its tags are its numbers in order, tagged where its
* items have heads; .Bd -literal, -unfilled and .Dl literal text; .Bd with an
* offset, and .D1, a quote; any other .Bd its blocks where it stands.
*   IN-LINE MACROS. Each of a kind is a code span of it: Fl, Va, Ev, Cm, Ic
* and Nm, Pa, Ar; Li and Ql plain code, as the writers write it; Em, Sx and
* Sy are emphasis and strength; Lk and Mt are links; Xr a cross-reference;
* Ex -std its sentence. The quoting macros give their quotes; any other
* macro its words. A word after .Ns, .Pf's prefix, or a closing delimiter,
* stands against what is before.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man_mdoc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // corresponding header
// std
#include <string.h>  // memcpy, memcmp, memmove, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/mdoc/mdoc_tree.h"  // the page's tree
#include "./man_internal.h"  // the page's storage

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  THE TREE
//==============================================================================

// D_INTERNAL_MAN_WORDS_MAX
//   constant: the most bytes of a macro's words run together: a title, a
// date, a link's text, a code span.
#define D_INTERNAL_MAN_WORDS_MAX  512u

// dj_internal_man_mdoc
//   struct: an mdoc page being read: its tree, the page, the sink, the
// paragraph open in the container being filled, whether the next inline
// stands against the one before it, whether the last was text that ends no
// sentence, and whether SYNOPSIS is being read.
struct dj_internal_man_mdoc
{
    const struct dj_parse_mdoc_tree* tree;
    struct dj_parse_man_page*        page;
    struct dj_parse_diag_sink*       sink;
    uint32_t                         paragraph;
    uint8_t                          against;
    uint8_t                          soft;
    uint8_t                          synopsis;
    uint8_t                          reserved;
};

// dj_internal_man_syn
//   struct: a synopsis line being read: the line, the option an .Ar after it
// gives a value to, whether the next part stands against the last, and
// whether an = stands between the option and its value.
struct dj_internal_man_syn
{
    uint32_t line;
    uint32_t option;
    uint8_t  against;
    uint8_t  equals;
    uint8_t  reserved[2];
};

/**
 * @brief The tree's node at an index.
 *
 * @param[in] _m      the reading.
 * @param[in] _index  the index.
 * @return the node.
 */
static
const struct dj_parse_mdoc_tree_node*
d_internal_man_md_node(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _index
)
{
    return d_parse_mdoc_tree_node(_m->tree,
                                  _index);
}

/**
 * @brief Whether a node is of a type and, for a macro's node, a macro.
 *
 * @param[in] _m      the reading.
 * @param[in] _index  the node; D_PARSE_MDOC_NO_NODE for none.
 * @param[in] _type   enum dj_parse_mdoc_node.
 * @param[in] _macro  enum dj_parse_mdoc_macro; D_PARSE_MDOC_MACRO_NONE for
 *                    any.
 * @return true where it is.
 */
static
bool
d_internal_man_md_is(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _index,
    uint8_t                            _type,
    uint16_t                           _macro
)
{
    const struct dj_parse_mdoc_tree_node* node = NULL;

    if (_index == D_PARSE_MDOC_NO_NODE)
    {
        return false;
    }

    node = d_internal_man_md_node(_m,
                                  _index);

    return ( (node->type == _type) &&
             ( (_macro == (uint16_t)D_PARSE_MDOC_MACRO_NONE) ||
               (node->macro == _macro) ) );
}

/**
 * @brief A node's first child of a type.
 *
 * @param[in] _m     the reading.
 * @param[in] _node  the node.
 * @param[in] _type  enum dj_parse_mdoc_node.
 * @return the child, or D_PARSE_MDOC_NO_NODE.
 */
static
uint32_t
d_internal_man_md_child(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _node,
    uint8_t                            _type
)
{
    uint32_t at = d_internal_man_md_node(_m,
                                         _node)->first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        if (node->type == _type)
        {
            return at;
        }

        at = node->next;
    }

    return D_PARSE_MDOC_NO_NODE;
}

/**
 * @brief A block's body's first child.
 *
 * @param[in] _m      the reading.
 * @param[in] _block  the block.
 * @return the child, or D_PARSE_MDOC_NO_NODE.
 */
static
uint32_t
d_internal_man_md_body(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _block
)
{
    const uint32_t body = d_internal_man_md_child(
                              _m,
                              _block,
                              (uint8_t)D_PARSE_MDOC_NODE_BODY);

    return (body != D_PARSE_MDOC_NO_NODE)
           ? d_internal_man_md_node(_m,
                                    body)->first
           : D_PARSE_MDOC_NO_NODE;
}

/**
 * @brief Whether a block has an argument, as -bullet or -offset.
 *
 * @param[in] _m         the reading.
 * @param[in] _block     the block.
 * @param[in] _argument  enum dj_parse_mdoc_argument.
 * @return true where it has.
 */
static
bool
d_internal_man_md_has(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _block,
    uint8_t                            _argument
)
{
    uint32_t at = d_internal_man_md_node(_m,
                                         _block)->first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT) &&
             (node->argument == _argument) )
        {
            return true;
        }

        at = node->next;
    }

    return false;
}

/**
 * @brief Whether a node is the roff request of a name, as .br.
 *
 * @param[in] _m      the reading.
 * @param[in] _index  the node.
 * @param[in] _name   the request's name.
 * @return true where it is.
 */
static
bool
d_internal_man_md_roff(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _index,
    const char*                        _name
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);

    return ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT)  &&
             (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_ROFF)  &&
             (strcmp(d_parse_mdoc_tree_text(_m->tree,
                                            _index,
                                            NULL),
                     _name) == 0) );
}

/**
 * @brief The words of a run of nodes and of all below them, run together:
 *        a space between two, none before a word written against the one
 *        before; arguments and comments are no words.
 *
 * @param[in]     _m         the reading.
 * @param[in]     _first     the run's first node.
 * @param[out]    _buffer    where they are written.
 * @param[in]     _capacity  its bytes.
 * @param[in,out] _used      the bytes written so far.
 * @param[in,out] _against   whether the next word stands against the last.
 */
static
void
d_internal_man_md_flatten(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _first,
    char*                              _buffer,
    uint32_t                           _capacity,
    uint32_t*                          _used,
    bool*                              _against
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        // a word, after a space where it takes one
        if (node->type == (uint8_t)D_PARSE_MDOC_NODE_TEXT)
        {
            uint32_t    size = 0u;
            const char* text = d_parse_mdoc_tree_text(_m->tree,
                                                      at,
                                                      &size);

            if ( (*_used != 0u)                                         &&
                 (!*_against)                                           &&
                 ((node->flags & D_PARSE_MDOC_FLAG_NOSPACE) == 0u)      &&
                 ((node->flags & D_PARSE_MDOC_FLAG_DELIM_CLOSE) == 0u)  &&
                 (*_used < _capacity) )
            {
                _buffer[*_used] = ' ';
                *_used         += 1u;
            }

            if (size > _capacity - *_used)
            {
                size = _capacity - *_used;
            }

            memcpy(_buffer + *_used,
                   text,
                   (size_t)size);
            *_used   += size;
            *_against = ((node->flags & D_PARSE_MDOC_FLAG_DELIM_OPEN) != 0u);
        }
        else if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT) &&
                  ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NS) ||
                    (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_PF) ) )
        {
            // .Pf's prefix, and the word after either, against the last
            d_internal_man_md_flatten(_m,
                                      node->first,
                                      _buffer,
                                      _capacity,
                                      _used,
                                      _against);
            *_against = true;
        }
        else if ( (node->type != (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT) &&
                  (node->type != (uint8_t)D_PARSE_MDOC_NODE_COMMENT) )
        {
            d_internal_man_md_flatten(_m,
                                      node->first,
                                      _buffer,
                                      _capacity,
                                      _used,
                                      _against);
        }

        at = node->next;
    }

    return;
}

/**
 * @brief A node's words, as d_internal_man_md_flatten gives them.
 *
 * @param[in]  _m         the reading.
 * @param[in]  _node      the node; D_PARSE_MDOC_NO_NODE for none.
 * @param[out] _buffer    where they are written.
 * @param[in]  _capacity  its bytes.
 * @return the bytes written; more words than fit are cut.
 */
static
uint32_t
d_internal_man_md_words(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _node,
    char*                              _buffer,
    uint32_t                           _capacity
)
{
    uint32_t used    = 0u;
    bool     against = false;

    if (_node != D_PARSE_MDOC_NO_NODE)
    {
        d_internal_man_md_flatten(_m,
                                  d_internal_man_md_node(_m,
                                                         _node)->first,
                                  _buffer,
                                  _capacity,
                                  &used,
                                  &against);
    }

    return used;
}


//==============================================================================
// 2.  INLINES
//==============================================================================

/**
 * @brief The paragraph inlines go into, opened in a container where none is.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _container  the container.
 * @param[in]     _span       the first inline's span.
 * @return the paragraph, or D_PARSE_MAN_NO_NODE.
 */
static
uint32_t
d_internal_man_md_paragraph(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _container,
    struct dj_parse_span         _span
)
{
    // a paragraph open already
    if (_m->paragraph != D_PARSE_MAN_NO_NODE)
    {
        return _m->paragraph;
    }

    _m->paragraph = d_internal_man_add(_m->page,
                                       _container,
                                       (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                       _span,
                                       _m->sink);
    _m->against   = 1u;
    _m->soft      = 0u;

    return _m->paragraph;
}

/**
 * @brief Adds text to a parent, after the text that ends it where it ends in
 *        text, so a run of text is one node, as the prose's reader gives it.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _parent  the parent.
 * @param[in]     _text    the text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    where it was read from.
 */
static
void
d_internal_man_md_text(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _parent,
    const char*                  _text,
    uint32_t                     _size,
    struct dj_parse_span         _span
)
{
    struct dj_parse_man_page* page = _m->page;
    const uint32_t            last = ( (_parent != D_PARSE_MAN_NO_NODE) &&
                                       (page->failed == 0u) )
                                     ? page->nodes[_parent].last
                                     : D_PARSE_MAN_NO_NODE;

    // nothing to add
    if (_size == 0u)
    {
        return;
    }

    // after the text before it, or a text of its own
    if ( (last != D_PARSE_MAN_NO_NODE) &&
         (page->nodes[last].type == (uint8_t)D_PARSE_MAN_NODE_TEXT) )
    {
        (void)d_internal_man_extend(page,
                                    last,
                                    _text,
                                    _size,
                                    _m->sink);
    }
    else
    {
        (void)d_internal_man_add_text(page,
                                      _parent,
                                      (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                      _text,
                                      _size,
                                      _span,
                                      _m->sink);
    }

    return;
}

/**
 * @brief What goes between a parent's last inline and the next: nothing, a
 *        line's break, or a space. A line's break is kept between two lines
 *        of text where the first ends no sentence; any other is a space, as
 *        mdoc gives each macro a line of its own and each sentence its own
 *        line, which the writers give again.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _parent  the parent.
 * @param[in]     _flags   the next node's D_PARSE_MDOC_FLAG_* bits.
 * @param[in]     _text    whether the next node is text.
 */
static
void
d_internal_man_md_between(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _parent,
    uint32_t                     _flags,
    bool                         _text
)
{
    const bool against = ( (_m->against != 0u)                           ||
                           ((_flags & D_PARSE_MDOC_FLAG_NOSPACE) != 0u)  ||
                           ((_flags & D_PARSE_MDOC_FLAG_DELIM_CLOSE) != 0u) );
    const bool soft    = ( (_m->soft != 0u)  &&
                           (_text)           &&
                           ((_flags & D_PARSE_MDOC_FLAG_LINE) != 0u) );

    _m->against = ((_flags & D_PARSE_MDOC_FLAG_DELIM_OPEN) != 0u) ? 1u : 0u;
    _m->soft    = 0u;

    // nothing between
    if (against)
    {
        return;
    }

    // a line's break, or a space
    if (soft)
    {
        (void)d_internal_man_add(_m->page,
                                 _parent,
                                 (uint8_t)D_PARSE_MAN_NODE_SOFTBREAK,
                                 d_parse_span_unknown(),
                                 _m->sink);
    }
    else
    {
        d_internal_man_md_text(_m,
                               _parent,
                               " ",
                               1u,
                               d_parse_span_unknown());
    }

    return;
}

/**
 * @brief Adds a code span of a kind; an option's words follow its dash.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _parent  the parent.
 * @param[in]     _kind    enum dj_parse_man_kind.
 * @param[in]     _words   the words.
 * @param[in]     _size    their bytes.
 * @param[in]     _span    where it was read from.
 */
static
void
d_internal_man_md_code(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _parent,
    uint8_t                      _kind,
    const char*                  _words,
    uint32_t                     _size,
    struct dj_parse_span         _span
)
{
    // filled before it is read
    char                      text[D_INTERNAL_MAN_WORDS_MAX + 1u];
    struct dj_parse_man_page* page = _m->page;
    uint32_t                  size = 0u;
    uint32_t                  made = D_PARSE_MAN_NO_NODE;

    // an option's dash first
    if (_kind == (uint8_t)D_PARSE_MAN_KIND_OPT)
    {
        text[0] = '-';
        size    = 1u;
    }

    memcpy(text + size,
           _words,
           (size_t)_size);
    size += _size;
    made  = d_internal_man_add_text(page,
                                    _parent,
                                    (uint8_t)D_PARSE_MAN_NODE_CODE,
                                    text,
                                    size,
                                    _span,
                                    _m->sink);

    if (made != D_PARSE_MAN_NO_NODE)
    {
        page->nodes[made].kind = _kind;
    }

    return;
}

/**
 * @brief The code span's kind an in-line macro is.
 *
 * @param[in]  _macro  enum dj_parse_mdoc_macro.
 * @param[out] _kind   enum dj_parse_man_kind.
 * @return true where the macro is a code span's.
 */
static
bool
d_internal_man_md_kind(
    uint16_t _macro,
    uint8_t* _kind
)
{
    switch (_macro)
    {
        case D_PARSE_MDOC_MACRO_FL:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_OPT;
            break;

        case D_PARSE_MDOC_MACRO_VA:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_SET;
            break;

        case D_PARSE_MDOC_MACRO_EV:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_ENV;
            break;

        case D_PARSE_MDOC_MACRO_CM:
        case D_PARSE_MDOC_MACRO_IC:
        case D_PARSE_MDOC_MACRO_NM:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_CMD;
            break;

        case D_PARSE_MDOC_MACRO_PA:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_FILE;
            break;

        case D_PARSE_MDOC_MACRO_AR:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_ARG;
            break;

        case D_PARSE_MDOC_MACRO_LI:
        case D_PARSE_MDOC_MACRO_QL:
            *_kind = (uint8_t)D_PARSE_MAN_KIND_PLAIN;
            break;

        default:
            return false;
    }

    return true;
}

/**
 * @brief Adds a node with one TEXT child: emphasis, strength.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _parent  the parent.
 * @param[in]     _type    enum dj_parse_man_node.
 * @param[in]     _words   the child's text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    where it was read from.
 * @return the node, or D_PARSE_MAN_NO_NODE.
 */
static
uint32_t
d_internal_man_md_wrap(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _parent,
    uint8_t                      _type,
    const char*                  _words,
    uint32_t                     _size,
    struct dj_parse_span         _span
)
{
    const uint32_t made = d_internal_man_add(_m->page,
                                             _parent,
                                             _type,
                                             _span,
                                             _m->sink);

    d_internal_man_md_text(_m,
                           made,
                           _words,
                           _size,
                           _span);

    return made;
}

/**
 * @brief Adds .Lk or .Mt: a link to its address, its text the words after
 *        it, or, with none, an autolink.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent.
 */
static
void
d_internal_man_md_link(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    const struct dj_parse_mdoc_tree_node* node    = d_internal_man_md_node(
                                                        _m,
                                                        _index);
    struct dj_parse_man_page*             page    = _m->page;
    const bool                            mail    =
        (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_MT);
    const uint32_t                        first   = node->first;
    uint32_t                              dsize   = 0u;
    const char*                           dest    =
        (first != D_PARSE_MDOC_NO_NODE)
        ? d_parse_mdoc_tree_text(_m->tree,
                                 first,
                                 &dsize)
        : "";
    uint32_t                              size    = 0u;
    bool                                  against = false;
    uint32_t                              made    = D_PARSE_MAN_NO_NODE;

    // an address is a mailto: link
    if (mail)
    {
        memcpy(words,
               "mailto:",
               7u);
        size = (dsize < D_INTERNAL_MAN_WORDS_MAX - 7u)
               ? dsize
               : D_INTERNAL_MAN_WORDS_MAX - 7u;
        memcpy(words + 7u,
               dest,
               (size_t)size);
        made = d_internal_man_add_text(page,
                                       _parent,
                                       (uint8_t)D_PARSE_MAN_NODE_LINK,
                                       words,
                                       size + 7u,
                                       node->span,
                                       _m->sink);
    }
    else
    {
        made = d_internal_man_add_text(page,
                                       _parent,
                                       (uint8_t)D_PARSE_MAN_NODE_LINK,
                                       dest,
                                       dsize,
                                       node->span,
                                       _m->sink);
    }

    // the words after the address, the link's text
    size = 0u;

    if (first != D_PARSE_MDOC_NO_NODE)
    {
        d_internal_man_md_flatten(_m,
                                  d_internal_man_md_node(_m,
                                                         first)->next,
                                  words,
                                  D_INTERNAL_MAN_WORDS_MAX,
                                  &size,
                                  &against);
    }

    if (made == D_PARSE_MAN_NO_NODE)
    {
        return;
    }

    // its text, or, with none, its address alone
    if (size != 0u)
    {
        d_internal_man_md_text(_m,
                               made,
                               words,
                               size,
                               node->span);
    }
    else
    {
        page->nodes[made].flags = (uint16_t)
            (D_PARSE_MAN_FLAG_AUTOLINK |
             (mail ? D_PARSE_MAN_FLAG_EMAIL : 0u));
    }

    return;
}

/**
 * @brief Adds the utilities an .Ex names, with commas between them and
 *        "and" before the last.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent.
 * @param[in]     _names   how many it names.
 */
static
void
d_internal_man_md_exit_names(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent,
    uint32_t                     _names
)
{
    uint32_t done = 0u;
    uint32_t at   = d_internal_man_md_node(_m,
                                           _index)->first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* word =
            d_internal_man_md_node(_m,
                                   at);

        if (word->type == (uint8_t)D_PARSE_MDOC_NODE_TEXT)
        {
            uint32_t    size = 0u;
            const char* text = d_parse_mdoc_tree_text(_m->tree,
                                                      at,
                                                      &size);

            if ( (done != 0u) &&
                 (done + 1u == _names) )
            {
                d_internal_man_md_text(_m,
                                       _parent,
                                       (_names > 2u) ? ", and " : " and ",
                                       (_names > 2u) ? 6u : 5u,
                                       word->span);
            }
            else if (done != 0u)
            {
                d_internal_man_md_text(_m,
                                       _parent,
                                       ", ",
                                       2u,
                                       word->span);
            }

            d_internal_man_md_code(_m,
                                   _parent,
                                   (uint8_t)D_PARSE_MAN_KIND_CMD,
                                   text,
                                   size,
                                   word->span);
            done += 1u;
        }

        at = word->next;
    }

    return;
}

/**
 * @brief Adds .Ex -std's sentence: each utility named, or the page's own,
 *        exits 0 on success, and >0 if an error occurs.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent.
 */
static
void
d_internal_man_md_exit(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    const struct dj_parse_mdoc_tree_node* node  = d_internal_man_md_node(
                                                      _m,
                                                      _index);
    const struct dj_parse_man_page_node*  root  =
        &_m->page->nodes[_m->page->root];
    uint32_t                              names = 0u;
    uint32_t                              at    = node->first;
    const char*                           rest  = NULL;

    // how many it names
    while (at != D_PARSE_MDOC_NO_NODE)
    {
        if (d_internal_man_md_node(_m,
                                   at)->type ==
            (uint8_t)D_PARSE_MDOC_NODE_TEXT)
        {
            names += 1u;
        }

        at = d_internal_man_md_node(_m,
                                    at)->next;
    }

    d_internal_man_md_text(_m,
                           _parent,
                           "The ",
                           4u,
                           node->span);

    // none: the page's own
    if (names == 0u)
    {
        // filled before it is read
        char           name[D_INTERNAL_MAN_WORDS_MAX];
        const uint32_t size = (root->size < D_INTERNAL_MAN_WORDS_MAX)
                              ? root->size
                              : D_INTERNAL_MAN_WORDS_MAX;

        memcpy(name,
               _m->page->text + root->text,
               (size_t)size);
        d_internal_man_md_code(_m,
                               _parent,
                               (uint8_t)D_PARSE_MAN_KIND_CMD,
                               name,
                               size,
                               node->span);
    }

    // each named, with commas between and "and" before the last
    d_internal_man_md_exit_names(_m,
                                 _index,
                                 _parent,
                                 names);

    rest = (names > 1u)
           ? " utilities exit 0 on success, and >0 if an error occurs."
           : " utility exits 0 on success, and >0 if an error occurs.";
    d_internal_man_md_text(_m,
                           _parent,
                           rest,
                           (uint32_t)strlen(rest),
                           node->span);

    return;
}

/**
 * @brief Adds an .Xr cross-reference: the page's name, with its section
 *        as its info.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent.
 */
static
void
d_internal_man_md_xref(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    struct dj_parse_man_page* page    = _m->page;
    const uint32_t            first   = node->first;
    const uint32_t            second  = (first != D_PARSE_MDOC_NO_NODE)
                                        ? d_internal_man_md_node(_m,
                                                                 first)->next
                                        : D_PARSE_MDOC_NO_NODE;
    uint32_t                  nsize   = 0u;
    const char*               name    = (first != D_PARSE_MDOC_NO_NODE)
                                        ? d_parse_mdoc_tree_text(_m->tree,
                                                                 first,
                                                                 &nsize)
                                        : "";
    uint32_t                  ssize   = 0u;
    const char*               section = (second != D_PARSE_MDOC_NO_NODE)
                                        ? d_parse_mdoc_tree_text(_m->tree,
                                                                 second,
                                                                 &ssize)
                                        : "";
    const uint32_t            made    =
        d_internal_man_add_text(page,
                                _parent,
                                (uint8_t)D_PARSE_MAN_NODE_XREF,
                                name,
                                nsize,
                                node->span,
                                _m->sink);

    (void)d_internal_man_info(page,
                              made,
                              section,
                              ssize,
                              _m->sink);

    return;
}

/**
 * @brief Adds an in-line macro that is a code span of its kind; .Nm with no
 *        words is the page's name.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent.
 * @param[in]     _kind    its kind.
 * @param[in,out] _words   its words, room for D_INTERNAL_MAN_WORDS_MAX.
 * @param[in]     _size    their bytes.
 */
static
void
d_internal_man_md_code_macro(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent,
    uint8_t                      _kind,
    char*                        _words,
    uint32_t                     _size
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    struct dj_parse_man_page*             page = _m->page;
    uint32_t                              size = _size;

    // .Nm alone is the page's name; a page not named yet may hold no text
    if ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NM)  &&
         (size == 0u)                                      &&
         (page->nodes[page->root].size != 0u) )
    {
        const struct dj_parse_man_page_node* root =
            &page->nodes[page->root];

        size = (root->size < D_INTERNAL_MAN_WORDS_MAX)
               ? root->size
               : D_INTERNAL_MAN_WORDS_MAX;
        memcpy(_words,
               page->text + root->text,
               (size_t)size);
    }

    d_internal_man_md_code(_m,
                           _parent,
                           _kind,
                           _words,
                           size,
                           node->span);

    return;
}

/**
 * @brief Adds an in-line macro to a parent: a code span, emphasis, a link, a
 *        cross-reference, .Ex's sentence; any other macro's words as text.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the macro.
 * @param[in]     _parent  the parent: a paragraph, a head.
 */
static
void
d_internal_man_md_inline(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    uint32_t                              size = d_internal_man_md_words(
                                                     _m,
                                                     _index,
                                                     words,
                                                     D_INTERNAL_MAN_WORDS_MAX);
    uint8_t                               kind = 0u;

    // a code span of its kind; .Nm with no words is the page's name
    if (d_internal_man_md_kind(node->macro,
                               &kind))
    {
        d_internal_man_md_code_macro(_m,
                                     _index,
                                     _parent,
                                     kind,
                                     words,
                                     size);

        return;
    }

    switch (node->macro)
    {
        case D_PARSE_MDOC_MACRO_EM:
        case D_PARSE_MDOC_MACRO_SX:
            (void)d_internal_man_md_wrap(_m,
                                         _parent,
                                         (uint8_t)D_PARSE_MAN_NODE_EMPH,
                                         words,
                                         size,
                                         node->span);
            break;

        case D_PARSE_MDOC_MACRO_SY:
            (void)d_internal_man_md_wrap(_m,
                                         _parent,
                                         (uint8_t)D_PARSE_MAN_NODE_STRONG,
                                         words,
                                         size,
                                         node->span);
            break;

        case D_PARSE_MDOC_MACRO_LK:
        case D_PARSE_MDOC_MACRO_MT:
            d_internal_man_md_link(_m,
                                   _index,
                                   _parent);
            break;

        case D_PARSE_MDOC_MACRO_XR:
            d_internal_man_md_xref(_m,
                                   _index,
                                   _parent);
            break;

        case D_PARSE_MDOC_MACRO_EX:
            d_internal_man_md_exit(_m,
                                   _index,
                                   _parent);
            break;

        case D_PARSE_MDOC_MACRO_PF:
            d_internal_man_md_text(_m,
                                   _parent,
                                   words,
                                   size,
                                   node->span);
            _m->against = 1u;
            break;

        default:
            d_internal_man_md_text(_m,
                                   _parent,
                                   words,
                                   size,
                                   node->span);
            break;
    }

    return;
}

/**
 * @brief A quoting block's quotes: Op's and Oo's brackets, Dq's double
 *        quotes, Sq's single ones, and the rest of mdoc's pairs.
 *
 * @param[in]  _macro  enum dj_parse_mdoc_macro.
 * @param[out] _open   the opening quote; "" for a block with none.
 * @param[out] _close  the closing quote.
 */
static
void
d_internal_man_md_quotes(
    uint16_t     _macro,
    const char** _open,
    const char** _close
)
{
    switch (_macro)
    {
        case D_PARSE_MDOC_MACRO_OP:
        case D_PARSE_MDOC_MACRO_OO:
        case D_PARSE_MDOC_MACRO_BQ:
        case D_PARSE_MDOC_MACRO_BO:
            *_open  = "[";
            *_close = "]";
            break;

        case D_PARSE_MDOC_MACRO_DQ:
        case D_PARSE_MDOC_MACRO_DO:
            *_open  = "\xE2\x80\x9C";
            *_close = "\xE2\x80\x9D";
            break;

        case D_PARSE_MDOC_MACRO_SQ:
        case D_PARSE_MDOC_MACRO_SO:
            *_open  = "\xE2\x80\x98";
            *_close = "\xE2\x80\x99";
            break;

        case D_PARSE_MDOC_MACRO_PQ:
        case D_PARSE_MDOC_MACRO_PO:
            *_open  = "(";
            *_close = ")";
            break;

        case D_PARSE_MDOC_MACRO_AQ:
        case D_PARSE_MDOC_MACRO_AO:
            *_open  = "\xE2\x9F\xA8";
            *_close = "\xE2\x9F\xA9";
            break;

        case D_PARSE_MDOC_MACRO_BRQ:
        case D_PARSE_MDOC_MACRO_BRO:
            *_open  = "{";
            *_close = "}";
            break;

        case D_PARSE_MDOC_MACRO_QQ:
        case D_PARSE_MDOC_MACRO_QO:
            *_open  = "\"";
            *_close = "\"";
            break;

        default:
            *_open  = "";
            *_close = "";
            break;
    }

    return;
}

/**
 * @brief Finds the = after a macro's word: after .Ns, or, for an option,
 *        inside the brackets after it.
 *
 * @param[in]  _m         the reading.
 * @param[in]  _index     the macro.
 * @param[out] _last      receives the last node the value takes: the
 *                        brackets; D_PARSE_MDOC_NO_NODE where it is the
 *                        value itself.
 * @param[out] _optional  receives whether brackets hold it.
 * @return the =, or D_PARSE_MDOC_NO_NODE where there is none.
 */
static
uint32_t
d_internal_man_md_equals(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _index,
    uint32_t*                          _last,
    bool*                              _optional
)
{
    const bool     option = d_internal_man_md_is(
                                _m,
                                _index,
                                (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                (uint16_t)D_PARSE_MDOC_MACRO_FL);
    const uint32_t ns     = d_internal_man_md_node(_m,
                                                   _index)->next;
    const uint32_t after  = d_internal_man_md_is(
                                _m,
                                ns,
                                (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                (uint16_t)D_PARSE_MDOC_MACRO_NS)
                            ? d_internal_man_md_node(_m,
                                                     ns)->next
                            : D_PARSE_MDOC_NO_NODE;

    *_last     = _index;
    *_optional = false;

    // = after .Ns
    if (d_internal_man_md_is(_m,
                             after,
                             (uint8_t)D_PARSE_MDOC_NODE_TEXT,
                             (uint16_t)D_PARSE_MDOC_MACRO_NONE))
    {
        *_last = D_PARSE_MDOC_NO_NODE;

        return after;
    }

    // for an option, brackets holding it
    if ( (option) &&
         ( (d_internal_man_md_is(_m,
                                 after,
                                 (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                                 (uint16_t)D_PARSE_MDOC_MACRO_OP)) ||
           (d_internal_man_md_is(_m,
                                 after,
                                 (uint8_t)D_PARSE_MDOC_NODE_BLOCK,
                                 (uint16_t)D_PARSE_MDOC_MACRO_OO)) ) )
    {
        *_last     = after;
        *_optional = true;

        return d_internal_man_md_body(_m,
                                      after);
    }

    return D_PARSE_MDOC_NO_NODE;
}

/**
 * @brief Adds =VALUE to a word, or [=VALUE] where brackets held the value,
 *        where it fits.
 *
 * @param[in,out] _words     the word.
 * @param[in,out] _size      its bytes, the value's added.
 * @param[in]     _value     the value's words.
 * @param[in]     _vsize     their bytes.
 * @param[in]     _optional  whether brackets held it.
 * @return true where it fit.
 */
static
bool
d_internal_man_md_join(
    char*       _words,
    uint32_t*   _size,
    const char* _value,
    uint32_t    _vsize,
    bool        _optional
)
{
    if (*_size + _vsize + 3u > D_INTERNAL_MAN_WORDS_MAX)
    {
        return false;
    }

    if (_optional)
    {
        _words[*_size] = '[';
        *_size        += 1u;
    }

    _words[*_size] = '=';
    *_size        += 1u;
    memcpy(_words + *_size,
           _value,
           (size_t)_vsize);
    *_size += _vsize;

    if (_optional)
    {
        _words[*_size] = ']';
        *_size        += 1u;
    }

    return true;
}

/**
 * @brief Reads the value written after an option or a setting, as the
 *        writers write a code span that has one: .Fl name Ns = Ns Ar VALUE,
 *        .Fl name Ns Op = Ns Ar VALUE, .Va name Ns = Ns Cm value.
 *
 * @param[in]     _m       the reading.
 * @param[in]     _index   the .Fl or .Va.
 * @param[in,out] _words   the macro's words; the value is added after them.
 * @param[in,out] _size    their bytes.
 * @return the last node read; _index where no value follows.
 */
static
uint32_t
d_internal_man_md_value(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _index,
    char*                              _words,
    uint32_t*                          _size
)
{
    // filled before it is read
    char           words[D_INTERNAL_MAN_WORDS_MAX];
    const bool     option   = d_internal_man_md_is(
                                  _m,
                                  _index,
                                  (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                  (uint16_t)D_PARSE_MDOC_MACRO_FL);
    uint32_t       last     = _index;
    bool           optional = false;
    const uint32_t equals   = d_internal_man_md_equals(_m,
                                                       _index,
                                                       &last,
                                                       &optional);
    uint32_t       ns       = D_PARSE_MDOC_NO_NODE;
    uint32_t       value    = D_PARSE_MDOC_NO_NODE;
    uint32_t       size     = 0u;

    // the = itself, then .Ns, then the value, then, in brackets, nothing
    if ( (equals == D_PARSE_MDOC_NO_NODE)                            ||
         (!d_internal_man_md_is(_m,
                                equals,
                                (uint8_t)D_PARSE_MDOC_NODE_TEXT,
                                (uint16_t)D_PARSE_MDOC_MACRO_NONE))  ||
         (strcmp(d_parse_mdoc_tree_text(_m->tree,
                                        equals,
                                        NULL),
                 "=") != 0) )
    {
        return _index;
    }

    ns = d_internal_man_md_node(_m,
                                equals)->next;

    if (d_internal_man_md_is(_m,
                             ns,
                             (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                             (uint16_t)D_PARSE_MDOC_MACRO_NS))
    {
        value = d_internal_man_md_node(_m,
                                       ns)->next;
    }

    if ( ( (!d_internal_man_md_is(_m,
                                  value,
                                  (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                  (uint16_t)D_PARSE_MDOC_MACRO_CM)) &&
           ( (!option) ||
             (!d_internal_man_md_is(_m,
                                    value,
                                    (uint8_t)D_PARSE_MDOC_NODE_ELEMENT,
                                    (uint16_t)D_PARSE_MDOC_MACRO_AR)) ) ) ||
         ( (optional) &&
           (d_internal_man_md_node(_m,
                                   value)->next != D_PARSE_MDOC_NO_NODE) ) )
    {
        return _index;
    }

    size = d_internal_man_md_words(_m,
                                   value,
                                   words,
                                   D_INTERNAL_MAN_WORDS_MAX);

    // =VALUE, or [=VALUE], where it fits
    if (!d_internal_man_md_join(_words,
                                _size,
                                words,
                                size,
                                optional))
    {
        return _index;
    }

    return (last != D_PARSE_MDOC_NO_NODE) ? last : value;
}

static
void
d_internal_man_md_inlines(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _first,
    uint32_t                     _parent
);

/**
 * @brief Adds a block that stands in a paragraph: .Ql's words as a code
 *        span; a SYNOPSIS .Nm block as its name and words; any other its
 *        quotes about its body's inlines.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the block.
 * @param[in]     _parent  the parent.
 */
static
void
d_internal_man_md_block_inline(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    const struct dj_parse_mdoc_tree_node* node  = d_internal_man_md_node(
                                                      _m,
                                                      _index);
    uint32_t                              size  = 0u;
    const char*                           open  = NULL;
    const char*                           close = NULL;

    d_internal_man_md_between(_m,
                              _parent,
                              node->flags,
                              false);

    // .Ql: a code span of its words
    if (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_QL)
    {
        size = d_internal_man_md_words(_m,
                                       _index,
                                       words,
                                       D_INTERNAL_MAN_WORDS_MAX);
        d_internal_man_md_code(_m,
                               _parent,
                               (uint8_t)D_PARSE_MAN_KIND_PLAIN,
                               words,
                               size,
                               node->span);

        return;
    }

    // a SYNOPSIS line kept as words: its name, then its parts
    if (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NM)
    {
        size = d_internal_man_md_words(
                   _m,
                   d_internal_man_md_child(_m,
                                           _index,
                                           (uint8_t)D_PARSE_MDOC_NODE_HEAD),
                   words,
                   D_INTERNAL_MAN_WORDS_MAX);
        d_internal_man_md_code(_m,
                               _parent,
                               (uint8_t)D_PARSE_MAN_KIND_CMD,
                               words,
                               size,
                               node->span);
        d_internal_man_md_inlines(_m,
                                  d_internal_man_md_body(_m,
                                                         _index),
                                  _parent);

        return;
    }

    // any other: its quotes about its body
    d_internal_man_md_quotes(node->macro,
                             &open,
                             &close);

    if (open[0] != '\0')
    {
        d_internal_man_md_text(_m,
                               _parent,
                               open,
                               (uint32_t)strlen(open),
                               node->span);
    }

    _m->against = 1u;
    d_internal_man_md_inlines(_m,
                              d_internal_man_md_body(_m,
                                                     _index),
                              _parent);

    if (close[0] != '\0')
    {
        d_internal_man_md_text(_m,
                               _parent,
                               close,
                               (uint32_t)strlen(close),
                               node->span);
    }

    _m->against = 0u;
    _m->soft    = 0u;

    return;
}

/**
 * @brief Adds one element of a run: .Ns sets the next against it, .br
 *        breaks the line, another request is no text of the page; an
 *        option or a setting with its value after it is one code span;
 *        any other macro is added as its kind is.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the element.
 * @param[in]     _parent  the parent.
 * @return the node after what it took.
 */
static
uint32_t
d_internal_man_md_element(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    uint32_t                              size = 0u;
    uint32_t                              last = _index;
    uint8_t                               kind = 0u;

    // .Ns: the next against this
    if (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NS)
    {
        _m->against = 1u;

        return node->next;
    }

    // .br: a line's break; any other request is no text of the page
    if (d_internal_man_md_roff(_m,
                               _index,
                               "br"))
    {
        (void)d_internal_man_add(_m->page,
                                 _parent,
                                 (uint8_t)D_PARSE_MAN_NODE_LINEBREAK,
                                 node->span,
                                 _m->sink);
        _m->against = 1u;
        _m->soft    = 0u;

        return node->next;
    }

    if (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_ROFF)
    {
        return node->next;
    }

    d_internal_man_md_between(_m,
                              _parent,
                              node->flags,
                              false);

    // an option or a setting with its value after it: one code span
    if ( ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_FL) ||
           (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_VA) ) &&
         (d_internal_man_md_kind(node->macro,
                                 &kind)) )
    {
        size = d_internal_man_md_words(_m,
                                       _index,
                                       words,
                                       D_INTERNAL_MAN_WORDS_MAX);
        last = d_internal_man_md_value(_m,
                                       _index,
                                       words,
                                       &size);

        if (last != _index)
        {
            d_internal_man_md_code(_m,
                                   _parent,
                                   kind,
                                   words,
                                   size,
                                   node->span);

            return d_internal_man_md_node(_m,
                                          last)->next;
        }
    }

    d_internal_man_md_inline(_m,
                             _index,
                             _parent);

    return node->next;
}

/**
 * @brief Adds one node of a run of inlines: text; an in-line macro, with
 *        the value after it where it has one; .Ql's words as a code span; a
 *        SYNOPSIS .Nm block as its name and words; any other block its
 *        quotes about its body's inlines.
 *
 * @param[in,out] _m       the reading.
 * @param[in]     _index   the node.
 * @param[in]     _parent  the parent.
 * @return the node after what it read.
 */
static
uint32_t
d_internal_man_md_one(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _parent
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);

    switch (node->type)
    {
        case D_PARSE_MDOC_NODE_TEXT:
        {
            uint32_t    size = 0u;
            const char* text = d_parse_mdoc_tree_text(_m->tree,
                                                      _index,
                                                      &size);

            d_internal_man_md_between(_m,
                                      _parent,
                                      node->flags,
                                      true);
            d_internal_man_md_text(_m,
                                   _parent,
                                   text,
                                   size,
                                   node->span);
            _m->soft = ( ((node->flags & D_PARSE_MDOC_FLAG_LINE) != 0u) &&
                         ((node->flags & D_PARSE_MDOC_FLAG_EOS) == 0u) )
                       ? 1u
                       : 0u;

            return node->next;
        }

        case D_PARSE_MDOC_NODE_ELEMENT:
            return d_internal_man_md_element(_m,
                                             _index,
                                             _parent);

        case D_PARSE_MDOC_NODE_BLOCK:
            d_internal_man_md_block_inline(_m,
                                           _index,
                                           _parent);

            return node->next;

        default:
            return node->next;
    }
}

/*
d_internal_man_md_inlines
  Each node of a run, in turn, into a parent.
*/
static
void
d_internal_man_md_inlines(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _first,
    uint32_t                     _parent
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        at = d_internal_man_md_one(_m,
                                   at,
                                   _parent);
    }

    return;
}


//==============================================================================
// 3.  THE SYNOPSIS
//==============================================================================

/**
 * @brief Whether a run of a synopsis line's parts is one the model holds:
 *        .Fl, .Ar, .Ns, an =, and .Op and .Oo of these.
 *
 * @param[in] _m      the reading.
 * @param[in] _first  the run's first node.
 * @return true where it is.
 */
static
bool
d_internal_man_md_syn_fits(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _first
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);
        bool                                  fits = false;

        switch (node->type)
        {
            case D_PARSE_MDOC_NODE_ELEMENT:
                fits = ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_FL)  ||
                         (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_AR)  ||
                         (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NS) );
                break;

            case D_PARSE_MDOC_NODE_TEXT:
                fits = (strcmp(d_parse_mdoc_tree_text(_m->tree,
                                                      at,
                                                      NULL),
                               "=") == 0);
                break;

            case D_PARSE_MDOC_NODE_BLOCK:
                fits = ( ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_OP) ||
                           (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_OO) ) &&
                         (d_internal_man_md_syn_fits(
                              _m,
                              d_internal_man_md_body(_m,
                                                     at))) );
                break;

            case D_PARSE_MDOC_NODE_COMMENT:
                fits = true;
                break;

            default:
                break;
        }

        // a part the model has no place for
        if (!fits)
        {
            return false;
        }

        at = node->next;
    }

    return true;
}

/**
 * @brief Adds an .Ar to a synopsis line: the value of the option before it,
 *        or an argument, repeating where its last word is ..., and file ...
 *        where it has no words, as mdoc writes it.
 *
 * @param[in,out] _m         the reading.
 * @param[in,out] _syn       the line.
 * @param[in]     _index     the .Ar.
 * @param[in]     _optional  whether it is bracketed.
 * @param[in]     _value     whether it is an option's value bracketed alone.
 */
static
void
d_internal_man_md_syn_arg(
    struct dj_internal_man_mdoc* _m,
    struct dj_internal_man_syn*  _syn,
    uint32_t                     _index,
    bool                         _optional,
    bool                         _value
)
{
    // filled before it is read
    char                      words[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page    = _m->page;
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    uint32_t                  size    = d_internal_man_md_words(
                                            _m,
                                            _index,
                                            words,
                                            D_INTERNAL_MAN_WORDS_MAX);
    bool                      repeats = false;
    uint32_t                  made    = D_PARSE_MAN_NO_NODE;

    // no words: mdoc's file ...
    if (size == 0u)
    {
        memcpy(words,
               "file",
               4u);
        size    = 4u;
        repeats = true;
    }

    // a last word of ...
    if ( (size >= 3u) &&
         (memcmp(words + size - 3u,
                 "...",
                 3u) == 0) )
    {
        size    -= 3u;
        repeats  = true;

        while ( (size != 0u) &&
                (words[size - 1u] == ' ') )
        {
            size -= 1u;
        }
    }

    // the value of the option before it
    if ( (_syn->option != D_PARSE_MAN_NO_NODE) &&
         (!repeats) )
    {
        (void)d_internal_man_info(page,
                                  _syn->option,
                                  words,
                                  size,
                                  _m->sink);

        // bracketed alone, an optional value; after an =, a value so written
        if ( (_value) &&
             (page->failed == 0u) )
        {
            page->nodes[_syn->option].flags |=
                (uint16_t)D_PARSE_MAN_FLAG_OPTIONAL_VALUE;
        }
        else if ( (_syn->equals != 0u) &&
                  (page->failed == 0u) )
        {
            page->nodes[_syn->option].flags |=
                (uint16_t)D_PARSE_MAN_FLAG_EQUALS;
        }

        _syn->option = D_PARSE_MAN_NO_NODE;
        _syn->equals = 0u;

        return;
    }

    made = d_internal_man_add_text(page,
                                   _syn->line,
                                   (uint8_t)D_PARSE_MAN_NODE_SYN_ARG,
                                   words,
                                   size,
                                   node->span,
                                   _m->sink);

    if (made != D_PARSE_MAN_NO_NODE)
    {
        page->nodes[made].flags = (uint16_t)
            ( (_optional ? D_PARSE_MAN_FLAG_OPTIONAL : 0u) |
              (repeats ? D_PARSE_MAN_FLAG_REPEATS : 0u) );
    }

    _syn->option = D_PARSE_MAN_NO_NODE;

    return;
}

/**
 * @brief Adds an option to a synopsis line from an .Fl: its words after
 *        its dash, in brackets where they hold it.
 *
 * @param[in,out] _m         the reading.
 * @param[in,out] _syn       the line being read.
 * @param[in]     _index     the .Fl.
 * @param[in]     _optional  whether brackets hold it.
 */
static
void
d_internal_man_md_syn_option(
    struct dj_internal_man_mdoc* _m,
    struct dj_internal_man_syn*  _syn,
    uint32_t                     _index,
    bool                         _optional
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page*             page = _m->page;
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    const uint32_t                        size =
        d_internal_man_md_words(_m,
                                _index,
                                words + 1u,
                                D_INTERNAL_MAN_WORDS_MAX - 1u);

    // an option, its words after its dash
    words[0]      = '-';
    _syn->equals  = 0u;
    _syn->option  = d_internal_man_add_text(
                        page,
                        _syn->line,
                        (uint8_t)D_PARSE_MAN_NODE_SYN_OPTION,
                        words,
                        size + 1u,
                        node->span,
                        _m->sink);
    _syn->against = 0u;

    if ( (_syn->option != D_PARSE_MAN_NO_NODE) &&
         (_optional) )
    {
        page->nodes[_syn->option].flags =
            (uint16_t)D_PARSE_MAN_FLAG_OPTIONAL;
    }

    return;
}

/**
 * @brief Adds a run of a synopsis line's parts.
 *
 * @param[in,out] _m         the reading.
 * @param[in,out] _syn       the line.
 * @param[in]     _first     the run's first node.
 * @param[in]     _optional  whether the run is bracketed.
 * @param[in]     _value     whether the run brackets an option's value.
 */
static
void
d_internal_man_md_syn_parts(
    struct dj_internal_man_mdoc* _m,
    struct dj_internal_man_syn*  _syn,
    uint32_t                     _first,
    bool                         _optional,
    bool                         _value
)
{
    uint32_t at = _first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        // .Ns: the next part against the last; an = after an option, its
        // value after the =
        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT) &&
             (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NS) )
        {
            _syn->against = 1u;
        }
        else if (node->type == (uint8_t)D_PARSE_MDOC_NODE_TEXT)
        {
            _syn->equals  = (_syn->option != D_PARSE_MAN_NO_NODE) ? 1u : 0u;
            _syn->against = 1u;
        }
        else if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT) &&
                  (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_FL) )
        {
            d_internal_man_md_syn_option(_m,
                                         _syn,
                                         at,
                                         _optional);
        }
        else if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT) &&
                  (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_AR) )
        {
            d_internal_man_md_syn_arg(_m,
                                      _syn,
                                      at,
                                      _optional,
                                      _value);
            _syn->against = 0u;
        }
        else if (node->type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK)
        {
            // brackets against an option hold its value; others, parts
            const bool value = ( (_syn->option != D_PARSE_MAN_NO_NODE) &&
                                 (_syn->against != 0u) );

            if (!value)
            {
                _syn->option = D_PARSE_MAN_NO_NODE;
            }

            _syn->against = 0u;
            d_internal_man_md_syn_parts(_m,
                                        _syn,
                                        d_internal_man_md_body(_m,
                                                               at),
                                        (value ? _optional : true),
                                        value);
            _syn->option  = D_PARSE_MAN_NO_NODE;
            _syn->against = 0u;
        }

        at = node->next;
    }

    // an option bracketed takes no value from beyond its brackets
    if (_optional)
    {
        _syn->option = D_PARSE_MAN_NO_NODE;
    }

    return;
}

/**
 * @brief Adds a synopsis line's commands after its name to the name, each
 *        after a space: the command's path.
 *
 * @param[in]     _m      the reading.
 * @param[in]     _first  the first node after the name.
 * @param[in,out] _name   the name, with room for D_INTERNAL_MAN_WORDS_MAX.
 * @param[in,out] _size   its bytes, the commands' added.
 * @return the node after the commands.
 */
static
uint32_t
d_internal_man_md_syn_path(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _first,
    char*                              _name,
    uint32_t*                          _size
)
{
    uint32_t at = _first;

    while ( (at != D_PARSE_MDOC_NO_NODE)          &&
            (d_internal_man_md_node(_m,
                                    at)->type ==
             (uint8_t)D_PARSE_MDOC_NODE_ELEMENT)  &&
            (d_internal_man_md_node(_m,
                                    at)->macro ==
             (uint16_t)D_PARSE_MDOC_MACRO_CM) )
    {
        if (*_size < D_INTERNAL_MAN_WORDS_MAX)
        {
            _name[*_size]  = ' ';
            *_size        += 1u;
        }

        *_size += d_internal_man_md_words(_m,
                                          at,
                                          _name + *_size,
                                          D_INTERNAL_MAN_WORDS_MAX - *_size);
        at      = d_internal_man_md_node(_m,
                                         at)->next;
    }

    return at;
}

/**
 * @brief Adds a SYNOPSIS .Nm block: a line where the model holds its parts,
 *        or its words, a paragraph of the section.
 *
 * @param[in,out] _m        the reading.
 * @param[in]     _block    the .Nm block.
 * @param[in]     _section  the section.
 */
static
void
d_internal_man_md_syn_line(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _block,
    uint32_t                     _section
)
{
    // filled before it is read
    char                       name[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page*  page = _m->page;
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _block);
    uint32_t                   size = d_internal_man_md_words(
                                          _m,
                                          d_internal_man_md_child(
                                              _m,
                                              _block,
                                              (uint8_t)
                                              D_PARSE_MDOC_NODE_HEAD),
                                          name,
                                          D_INTERNAL_MAN_WORDS_MAX);
    uint32_t                   at   = d_internal_man_md_body(
                                          _m,
                                          _block);
    struct dj_internal_man_syn syn  = { 0 };

    // .Nm with no words is the page's name
    if (size == 0u)
    {
        const struct dj_parse_man_page_node* root = &page->nodes[page->root];

        size = (root->size < D_INTERNAL_MAN_WORDS_MAX)
               ? root->size
               : D_INTERNAL_MAN_WORDS_MAX;
        memcpy(name,
               page->text + root->text,
               (size_t)size);
    }

    // the commands after the name, its path
    at = d_internal_man_md_syn_path(_m,
                                    at,
                                    name,
                                    &size);

    // a part the model has no place for: the line's words
    if (!d_internal_man_md_syn_fits(_m,
                                    at))
    {
        const uint32_t paragraph = d_internal_man_md_paragraph(_m,
                                                               _section,
                                                               node->span);

        d_internal_man_md_block_inline(_m,
                                       _block,
                                       paragraph);
        _m->paragraph = D_PARSE_MAN_NO_NODE;

        return;
    }

    _m->paragraph = D_PARSE_MAN_NO_NODE;
    syn.line      = d_internal_man_add(page,
                                       _section,
                                       (uint8_t)D_PARSE_MAN_NODE_SYNOPSIS,
                                       node->span,
                                       _m->sink);
    syn.option    = D_PARSE_MAN_NO_NODE;
    (void)d_internal_man_add_text(page,
                                  syn.line,
                                  (uint8_t)D_PARSE_MAN_NODE_SYN_NAME,
                                  name,
                                  size,
                                  node->span,
                                  _m->sink);
    d_internal_man_md_syn_parts(_m,
                                &syn,
                                at,
                                false,
                                false);

    return;
}


//==============================================================================
// 4.  BLOCKS
//==============================================================================

static
void
d_internal_man_md_blocks(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _first,
    uint32_t                     _container
);

/**
 * @brief Whether a list's every item has a head that is its number in
 *        order, as 1. 2. 3., so the list is a numbered one.
 *
 * @param[in]  _m      the reading.
 * @param[in]  _first  the list's first item.
 * @param[out] _start  the first number.
 * @return true where it is numbered.
 */
static
bool
d_internal_man_md_numbered(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _first,
    uint32_t*                          _start
)
{
    uint32_t at       = _first;
    uint32_t expected = 0u;
    bool     first    = true;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const uint32_t head  = d_internal_man_md_child(
                                   _m,
                                   at,
                                   (uint8_t)D_PARSE_MDOC_NODE_HEAD);
        char           words[16];  // filled before it is read
        const uint32_t size  = d_internal_man_md_words(_m,
                                                       head,
                                                       words,
                                                       15u);
        uint32_t       value = 0u;
        uint32_t       i     = 0u;

        // a number and a dot, and nothing else
        if ( (size < 2u) ||
             (words[size - 1u] != '.') )
        {
            return false;
        }

        for (i = 0u; i + 1u < size; ++i)
        {
            if ( (words[i] < '0') ||
                 (words[i] > '9') )
            {
                return false;
            }

            value = (value * 10u) + (uint32_t)(words[i] - '0');
        }

        // each the one after the last
        if ( (!first) &&
             (value != expected) )
        {
            return false;
        }

        if (first)
        {
            *_start = value;
        }

        first    = false;
        expected = value + 1u;
        at       = d_internal_man_md_node(_m,
                                          at)->next;
    }

    return !first;
}

/**
 * @brief Adds one .It of a list: a tag, its head and then its blocks, or an
 *        item and its blocks.
 *
 * @param[in,out] _m     the reading.
 * @param[in]     _item  the .It.
 * @param[in]     _list  the list it goes in.
 * @param[in]     _tags  whether the list is tagged.
 */
static
void
d_internal_man_md_list_item(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _item,
    uint32_t                     _list,
    bool                         _tags
)
{
    struct dj_parse_man_page*             page  = _m->page;
    const struct dj_parse_mdoc_tree_node* item  =
        d_internal_man_md_node(_m,
                               _item);
    const uint32_t                        head  =
        d_internal_man_md_child(_m,
                                _item,
                                (uint8_t)D_PARSE_MDOC_NODE_HEAD);
    uint32_t                              entry = D_PARSE_MAN_NO_NODE;

    if (item->macro == (uint16_t)D_PARSE_MDOC_MACRO_IT)
    {
        entry = d_internal_man_add(page,
                                   _list,
                                   _tags ? (uint8_t)D_PARSE_MAN_NODE_TAG
                                         : (uint8_t)D_PARSE_MAN_NODE_ITEM,
                                   item->span,
                                   _m->sink);

        if ( (_tags) &&
             (head != D_PARSE_MDOC_NO_NODE) )
        {
            const uint32_t phead =
                d_internal_man_add(page,
                                   entry,
                                   (uint8_t)D_PARSE_MAN_NODE_HEAD,
                                   item->span,
                                   _m->sink);

            _m->against = 1u;
            d_internal_man_md_inlines(_m,
                                      d_internal_man_md_node(_m,
                                                             head)->first,
                                      phead);
        }

        d_internal_man_md_blocks(_m,
                                 d_internal_man_md_body(_m,
                                                        _item),
                                 entry);
    }

    return;
}

/**
 * @brief Adds a .Bl: a list, numbered or not, or a list of tags.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _block      the .Bl.
 * @param[in]     _container  where it goes.
 */
static
void
d_internal_man_md_list(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _block,
    uint32_t                     _container
)
{
    struct dj_parse_man_page* page    = _m->page;
    const uint32_t            first   = d_internal_man_md_body(_m,
                                                               _block);
    uint32_t                  start   = 1u;
    const bool                heads   =
        ( (!d_internal_man_md_has(_m,
                                  _block,
                                  (uint8_t)D_PARSE_MDOC_ARG_BULLET))  &&
          (!d_internal_man_md_has(_m,
                                  _block,
                                  (uint8_t)D_PARSE_MDOC_ARG_DASH))    &&
          (!d_internal_man_md_has(_m,
                                  _block,
                                  (uint8_t)D_PARSE_MDOC_ARG_HYPHEN))  &&
          (!d_internal_man_md_has(_m,
                                  _block,
                                  (uint8_t)D_PARSE_MDOC_ARG_ENUM))    &&
          (!d_internal_man_md_has(_m,
                                  _block,
                                  (uint8_t)D_PARSE_MDOC_ARG_ITEM)) );
    const bool                numbers = ( (heads) &&
                                          (d_internal_man_md_numbered(
                                               _m,
                                               first,
                                               &start)) );
    const bool                tags    = ( (heads) &&
                                          (!numbers) );
    const bool                ordered =
        ( (numbers) ||
          (d_internal_man_md_has(_m,
                                 _block,
                                 (uint8_t)D_PARSE_MDOC_ARG_ENUM)) );
    const uint32_t            list    =
        d_internal_man_add(page,
                           _container,
                           tags ? (uint8_t)D_PARSE_MAN_NODE_TAGS
                                : (uint8_t)D_PARSE_MAN_NODE_LIST,
                           d_internal_man_md_node(_m,
                                                  _block)->span,
                           _m->sink);
    uint32_t                  at      = first;

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    // the storage is full
    if (list == D_PARSE_MAN_NO_NODE)
    {
        return;
    }

    page->nodes[list].flags = (uint16_t)
        ( (ordered ? D_PARSE_MAN_FLAG_ORDERED : 0u) |
          ( (d_internal_man_md_has(_m,
                                   _block,
                                   (uint8_t)D_PARSE_MDOC_ARG_COMPACT))
            ? D_PARSE_MAN_FLAG_TIGHT
            : 0u ) );
    page->nodes[list].start = start;

    // each .It: a tag, its head and then its blocks, or an item, its blocks
    while (at != D_PARSE_MDOC_NO_NODE)
    {
        d_internal_man_md_list_item(_m,
                                    at,
                                    list,
                                    tags);
        at = d_internal_man_md_node(_m,
                                    at)->next;
    }

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    return;
}

/**
 * @brief Adds literal text: a .Bd -literal's lines, each text a line, or
 *        .Dl's words, one line.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _first      the first of the texts.
 * @param[in]     _container  where it goes.
 * @param[in]     _span       where it was read from.
 */
static
void
d_internal_man_md_literal(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _first,
    uint32_t                     _container,
    struct dj_parse_span         _span
)
{
    // filled before it is read
    char                      words[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page    = _m->page;
    const uint32_t            literal =
        d_internal_man_add(page,
                           _container,
                           (uint8_t)D_PARSE_MAN_NODE_LITERAL,
                           _span,
                           _m->sink);
    uint32_t                  at      = _first;
    bool                      started = false;

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    // each text a line of its own, or a word of the one line
    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);
        uint32_t                              size = 0u;
        const char*                           text = NULL;

        if (node->type == (uint8_t)D_PARSE_MDOC_NODE_TEXT)
        {
            text = d_parse_mdoc_tree_text(_m->tree,
                                          at,
                                          &size);
        }
        else if (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT)
        {
            size = d_internal_man_md_words(_m,
                                           at,
                                           words,
                                           D_INTERNAL_MAN_WORDS_MAX);
            text = words;
        }

        if (text != NULL)
        {
            const bool line = ((node->flags & D_PARSE_MDOC_FLAG_LITERAL) !=
                               0u);

            // a line's end before the next line, a space before a word
            if (started)
            {
                (void)d_internal_man_extend(page,
                                            literal,
                                            line ? "\n" : " ",
                                            1u,
                                            _m->sink);
            }

            (void)d_internal_man_extend(page,
                                        literal,
                                        text,
                                        size,
                                        _m->sink);
            started = true;
        }

        at = node->next;
    }

    // the last line's end, which the writers take as the block's
    (void)d_internal_man_extend(page,
                                literal,
                                "\n",
                                1u,
                                _m->sink);

    return;
}

/**
 * @brief How deep a display's offset holds it in: 2 for indent-two, 1 for
 *        any other.
 *
 * @param[in] _m      the reading.
 * @param[in] _block  the .Bd.
 * @return the depth.
 */
static
uint32_t
d_internal_man_md_depth(
    const struct dj_internal_man_mdoc* _m,
    uint32_t                           _block
)
{
    uint32_t at = d_internal_man_md_node(_m,
                                         _block)->first;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ARGUMENT)   &&
             (node->argument == (uint8_t)D_PARSE_MDOC_ARG_OFFSET)  &&
             (node->first != D_PARSE_MDOC_NO_NODE) )
        {
            return (strcmp(d_parse_mdoc_tree_text(_m->tree,
                                                  node->first,
                                                  NULL),
                           "indent-two") == 0)
                   ? 2u
                   : 1u;
        }

        at = node->next;
    }

    return 1u;
}

/**
 * @brief Adds a quote of a body's blocks. A display held in deeper, right
 *        after a quote, is a quote inside it; one held in by indent, right
 *        after a quote that ends in a quote, goes on with the outer one: so
 *        a quote inside a quote, which the mdoc writer writes as displays
 *        side by side, reads back as it was.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _block      the block: .Bd, .D1.
 * @param[in]     _container  where it goes.
 * @param[in]     _depth      how deep its offset holds it in.
 */
static
void
d_internal_man_md_quote(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _block,
    uint32_t                     _container,
    uint32_t                     _depth
)
{
    struct dj_parse_man_page* page   = _m->page;
    const uint32_t            before = (page->failed == 0u)
                                       ? page->nodes[_container].last
                                       : D_PARSE_MAN_NO_NODE;
    const bool                quoted =
        ( (before != D_PARSE_MAN_NO_NODE) &&
          (page->nodes[before].type == (uint8_t)D_PARSE_MAN_NODE_QUOTE) );
    const uint32_t            inner  = quoted
                                       ? page->nodes[before].last
                                       : D_PARSE_MAN_NO_NODE;
    uint32_t                  quote  = D_PARSE_MAN_NO_NODE;

    // inside the quote before, or on with it after its own quote
    if ( (quoted) &&
         (_depth == 2u) )
    {
        quote = d_internal_man_add(page,
                                   before,
                                   (uint8_t)D_PARSE_MAN_NODE_QUOTE,
                                   d_internal_man_md_node(_m,
                                                          _block)->span,
                                   _m->sink);
    }
    else if ( (quoted)                        &&
              (inner != D_PARSE_MAN_NO_NODE)  &&
              (page->nodes[inner].type == (uint8_t)D_PARSE_MAN_NODE_QUOTE) )
    {
        quote = before;
    }
    else
    {
        quote = d_internal_man_add(page,
                                   _container,
                                   (uint8_t)D_PARSE_MAN_NODE_QUOTE,
                                   d_internal_man_md_node(_m,
                                                          _block)->span,
                                   _m->sink);
    }

    d_internal_man_md_blocks(_m,
                             d_internal_man_md_body(_m,
                                                    _block),
                             quote);

    return;
}

/**
 * @brief Adds an .Ss subsection: its title from its head, then its
 *        blocks.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _index      the macro.
 * @param[in]     _container  the container.
 */
static
void
d_internal_man_md_subsection(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _container
)
{
    // filled before it is read
    char                                  words[D_INTERNAL_MAN_WORDS_MAX];
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);
    const uint32_t                        size =
        d_internal_man_md_words(_m,
                                d_internal_man_md_child(
                                    _m,
                                    _index,
                                    (uint8_t)D_PARSE_MDOC_NODE_HEAD),
                                words,
                                D_INTERNAL_MAN_WORDS_MAX);
    const uint32_t                        made =
        d_internal_man_add_text(_m->page,
                                _container,
                                (uint8_t)D_PARSE_MAN_NODE_SUBSECTION,
                                words,
                                size,
                                node->span,
                                _m->sink);

    _m->paragraph = D_PARSE_MAN_NO_NODE;
    d_internal_man_md_blocks(_m,
                             d_internal_man_md_body(_m,
                                                    _index),
                             made);

    return;
}

/**
 * @brief Adds a .Bd display: a literal one's lines as written, one held
 *        in by an offset as a quote, any other's blocks where it stands.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _index      the macro.
 * @param[in]     _container  the container.
 */
static
void
d_internal_man_md_display(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _container
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    // literal: its lines as written; held in: a quote; otherwise its
    // blocks where it stands
    if ( (d_internal_man_md_has(_m,
                                _index,
                                (uint8_t)D_PARSE_MDOC_ARG_LITERAL)) ||
         (d_internal_man_md_has(_m,
                                _index,
                                (uint8_t)D_PARSE_MDOC_ARG_UNFILLED)) )
    {
        d_internal_man_md_literal(_m,
                                  d_internal_man_md_body(_m,
                                                         _index),
                                  _container,
                                  node->span);
    }
    else if (d_internal_man_md_has(_m,
                                   _index,
                                   (uint8_t)D_PARSE_MDOC_ARG_OFFSET))
    {
        d_internal_man_md_quote(_m,
                                _index,
                                _container,
                                d_internal_man_md_depth(_m,
                                                        _index));
    }
    else
    {
        d_internal_man_md_blocks(_m,
                                 d_internal_man_md_body(_m,
                                                        _index),
                                 _container);
    }

    return;
}

/**
 * @brief Adds a node of a body that is a block, or ends or breaks the open
 *        paragraph.
 *
 * @param[in,out] _m          the reading.
 * @param[in]     _index      the node.
 * @param[in]     _container  where blocks go.
 * @return true where it was one; false for an inline.
 */
static
bool
d_internal_man_md_block(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _index,
    uint32_t                     _container
)
{
    const struct dj_parse_mdoc_tree_node* node = d_internal_man_md_node(
                                                     _m,
                                                     _index);

    // a paragraph's end
    if ( ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_ELEMENT) &&
           ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_PP) ||
             (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_LP) ) ) ||
         (d_internal_man_md_roff(_m,
                                 _index,
                                 "sp")) )
    {
        _m->paragraph = D_PARSE_MAN_NO_NODE;

        return true;
    }

    // no block, or a comment
    if (node->type == (uint8_t)D_PARSE_MDOC_NODE_COMMENT)
    {
        return true;
    }

    if (node->type != (uint8_t)D_PARSE_MDOC_NODE_BLOCK)
    {
        return false;
    }

    switch (node->macro)
    {
        case D_PARSE_MDOC_MACRO_SS:
            d_internal_man_md_subsection(_m,
                                         _index,
                                         _container);
            break;

        case D_PARSE_MDOC_MACRO_BL:
            d_internal_man_md_list(_m,
                                   _index,
                                   _container);
            break;

        case D_PARSE_MDOC_MACRO_BD:
            d_internal_man_md_display(_m,
                                      _index,
                                      _container);
            break;

        case D_PARSE_MDOC_MACRO_D1:
            _m->paragraph = D_PARSE_MAN_NO_NODE;
            d_internal_man_md_quote(_m,
                                    _index,
                                    _container,
                                    1u);
            break;

        case D_PARSE_MDOC_MACRO_DL:
            d_internal_man_md_literal(_m,
                                      d_internal_man_md_body(_m,
                                                             _index),
                                      _container,
                                      node->span);
            break;

        case D_PARSE_MDOC_MACRO_NM:
            // a SYNOPSIS line; elsewhere, words of a paragraph
            if (_m->synopsis == 0u)
            {
                return false;
            }

            d_internal_man_md_syn_line(_m,
                                       _index,
                                       _container);
            break;

        default:
            return false;
    }

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    return true;
}

/*
d_internal_man_md_blocks
  Each node of a body in turn: its blocks as blocks, its inlines gathered
into paragraphs. SYNOPSIS's lines are read at its top only.
*/
static
void
d_internal_man_md_blocks(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _first,
    uint32_t                     _container
)
{
    const uint8_t synopsis = _m->synopsis;
    uint32_t      at       = _first;

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);
        uint32_t                              next = node->next;

        // an inline: into the open paragraph
        if (!d_internal_man_md_block(_m,
                                     at,
                                     _container))
        {
            const uint32_t paragraph =
                d_internal_man_md_paragraph(_m,
                                            _container,
                                            node->span);

            next = d_internal_man_md_one(_m,
                                         at,
                                         paragraph);
        }

        // a block's own blocks hold no SYNOPSIS line
        _m->synopsis = synopsis;
        at           = next;
    }

    _m->paragraph = D_PARSE_MAN_NO_NODE;

    return;
}


//==============================================================================
// 5.  THE PAGE
//==============================================================================

/**
 * @brief Sets the page's date from a .Dd's words: $Mdocdate$ alone is no
 *        date, and $Mdocdate: Month DD YYYY $ is Month DD, YYYY, as mdoc(7)
 *        writes it; other words are the date as they stand.
 *
 * @param[in,out] _m      the reading.
 * @param[in,out] _words  the .Dd's words, where the date is made.
 * @param[in]     _size   their bytes.
 */
static
void
d_internal_man_md_date(
    struct dj_internal_man_mdoc* _m,
    char*                        _words,
    uint32_t                     _size
)
{
    struct dj_parse_man_page* page  = _m->page;
    uint32_t                  size  = _size;
    uint32_t                  start = 0u;
    uint32_t                  i     = 0u;

    // $Mdocdate$ alone is no date; $Mdocdate: X $ is X
    if ( (size >= 11u) &&
         (memcmp(_words,
                 "$Mdocdate:",
                 10u) == 0) )
    {
        start = 11u;

        if (_words[size - 1u] == '$')
        {
            size -= 1u;
        }

        while ( (size > start) &&
                (_words[size - 1u] == ' ') )
        {
            size -= 1u;
        }
    }
    else if ( (size == 10u) &&
              (memcmp(_words,
                      "$Mdocdate$",
                      10u) == 0) )
    {
        size = 0u;
    }

    // $Mdocdate: Month DD YYYY $ gives Month DD, YYYY, as
    // mdoc(7) writes it
    if ( (start != 0u)   &&
         (size > start)  &&
         (size < D_INTERNAL_MAN_WORDS_MAX) )
    {
        uint32_t spaces = 0u;
        uint32_t second = 0u;

        for (i = start; i < size; ++i)
        {
            if (_words[i] == ' ')
            {
                spaces += 1u;
                second  = i;
            }
        }

        if ( (spaces == 2u) &&
             (_words[second - 1u] != ',') )
        {
            memmove(_words + second + 1u,
                    _words + second,
                    (size_t)(size - second));
            _words[second] = ',';
            size         += 1u;
        }
    }

    if (size > start)
    {
        page->date_size = size - start;
        (void)d_internal_man_copy(page,
                                  _words + start,
                                  page->date_size,
                                  _m->sink,
                                  &page->date);
    }

    return;
}

/**
 * @brief Gives the page the run's date and operating system line where its
 *        prologue gave none.
 *
 * @param[in,out] _m        the reading.
 * @param[in]     _options  the run's choices.
 */
static
void
d_internal_man_md_defaults(
    struct dj_internal_man_mdoc*       _m,
    const struct dj_parse_man_options* _options
)
{
    struct dj_parse_man_page* page = _m->page;

    if ( (page->date_size == 0u) &&
         (_options->date != NULL) )
    {
        page->date_size = (uint32_t)strlen(_options->date);
        (void)d_internal_man_copy(page,
                                  _options->date,
                                  page->date_size,
                                  _m->sink,
                                  &page->date);
    }

    if ( (page->os_size == 0u) &&
         (_options->os != NULL) )
    {
        page->os_size = (uint32_t)strlen(_options->os);
        (void)d_internal_man_copy(page,
                                  _options->os,
                                  page->os_size,
                                  _m->sink,
                                  &page->os);
    }

    return;
}

/**
 * @brief Reads the prologue: .Dd's date, .Dt's title and section, .Os's
 *        line; the run's own where the page gives none.
 *
 * @param[in,out] _m        the reading.
 * @param[in]     _doc      the tree's document.
 * @param[in]     _options  the run's choices.
 * @param[out]    _title    .Dt's title, for a page with no NAME.
 * @param[out]    _tsize    its bytes.
 */
static
void
d_internal_man_md_prologue(
    struct dj_internal_man_mdoc*       _m,
    uint32_t                           _doc,
    const struct dj_parse_man_options* _options,
    char*                              _title,
    uint32_t*                          _tsize
)
{
    // filled before it is read
    char                      words[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page  = _m->page;
    uint32_t                  at    = d_internal_man_md_node(_m,
                                                             _doc)->first;
    uint32_t                  size  = 0u;
    uint32_t                  i     = 0u;

    page->nodes[page->root].start = ( (_options->section >= 1u) &&
                                      (_options->section <= 9u) )
                                    ? _options->section
                                    : 1u;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        if (node->type != (uint8_t)D_PARSE_MDOC_NODE_ELEMENT)
        {
            at = node->next;

            continue;
        }

        size = d_internal_man_md_words(_m,
                                       at,
                                       words,
                                       D_INTERNAL_MAN_WORDS_MAX);

        switch (node->macro)
        {
            case D_PARSE_MDOC_MACRO_DD:
                d_internal_man_md_date(_m,
                                       words,
                                       size);
                break;

            case D_PARSE_MDOC_MACRO_DT:
                // the title, to the first space; the section, its digit
                for (i = 0u; (i < size) && (words[i] != ' '); ++i)
                {
                    _title[i] = ( (words[i] >= 'A') &&
                                  (words[i] <= 'Z') )
                                ? (char)(words[i] - 'A' + 'a')
                                : words[i];
                }

                *_tsize = i;

                if ( (i + 1u < size)         &&
                     (words[i + 1u] >= '1')  &&
                     (words[i + 1u] <= '9') )
                {
                    page->nodes[page->root].start =
                        (uint32_t)(words[i + 1u] - '0');
                }

                break;

            case D_PARSE_MDOC_MACRO_OS:
                if (size != 0u)
                {
                    page->os_size = size;
                    (void)d_internal_man_copy(page,
                                              words,
                                              size,
                                              _m->sink,
                                              &page->os);
                }

                break;

            default:
                break;
        }

        at = node->next;
    }

    // the run's date and line where the page has none
    d_internal_man_md_defaults(_m,
                               _options);

    return;
}

/**
 * @brief Reads NAME: its first .Nm, the page's name, and .Nd, its line.
 *
 * @param[in,out] _m     the reading.
 * @param[in]     _body  the section's first node.
 * @return true where it named the page.
 */
static
bool
d_internal_man_md_name(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _body
)
{
    // filled before it is read
    char                      words[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page  = _m->page;
    uint32_t                  at    = _body;
    bool                      named = false;
    uint32_t                  size  = 0u;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        size = d_internal_man_md_words(_m,
                                       at,
                                       words,
                                       D_INTERNAL_MAN_WORDS_MAX);

        if ( (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_NM)  &&
             (!named)                                          &&
             (size != 0u) )
        {
            named = d_internal_man_text(page,
                                        page->root,
                                        words,
                                        size,
                                        _m->sink);
        }
        else if (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_ND)
        {
            (void)d_internal_man_info(page,
                                      page->root,
                                      words,
                                      size,
                                      _m->sink);
        }

        at = node->next;
    }

    return named;
}

/**
 * @brief Reads each section after NAME into the page, in its order.
 *
 * @param[in,out] _m    the reading.
 * @param[in]     _doc  the tree's document.
 */
static
void
d_internal_man_md_sections(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _doc
)
{
    // filled before it is read
    char                      title[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page = _m->page;
    uint32_t                  at   = d_internal_man_md_node(_m,
                                                            _doc)->first;
    uint32_t                  size = 0u;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);

        if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_BLOCK) &&
             (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_SH) )
        {
            size = d_internal_man_md_words(
                       _m,
                       d_internal_man_md_child(_m,
                                               at,
                                               (uint8_t)D_PARSE_MDOC_NODE_HEAD),
                       title,
                       D_INTERNAL_MAN_WORDS_MAX);

            // NAME is the page's own; each other section its blocks
            if ( (size != 4u) ||
                 (memcmp(title,
                         "NAME",
                         4u) != 0) )
            {
                const uint32_t section =
                    d_internal_man_add_text(page,
                                            page->root,
                                            (uint8_t)D_PARSE_MAN_NODE_SECTION,
                                            title,
                                            size,
                                            node->span,
                                            _m->sink);

                _m->synopsis = ( (size == 8u) &&
                                 (memcmp(title,
                                         "SYNOPSIS",
                                         8u) == 0) )
                               ? 1u
                               : 0u;
                d_internal_man_md_blocks(_m,
                                         d_internal_man_md_body(_m,
                                                                at),
                                         section);
                _m->synopsis = 0u;
            }
        }

        at = node->next;
    }

    return;
}

/**
 * @brief Reads the page's NAME section, wherever it stands among the
 *        sections.
 *
 * @param[in,out] _m    the reading.
 * @param[in]     _doc  the document.
 * @return true where a NAME section named the page.
 */
static
bool
d_internal_man_md_find_name(
    struct dj_internal_man_mdoc* _m,
    uint32_t                     _doc
)
{
    uint32_t at    = d_internal_man_md_node(_m,
                                            _doc)->first;
    bool     named = false;

    while (at != D_PARSE_MDOC_NO_NODE)
    {
        const struct dj_parse_mdoc_tree_node* node =
            d_internal_man_md_node(_m,
                                   at);
        char words[8];  // filled before it is read
        const uint32_t                        size =
            (node->macro == (uint16_t)D_PARSE_MDOC_MACRO_SH)
            ? d_internal_man_md_words(
                  _m,
                  d_internal_man_md_child(_m,
                                          at,
                                          (uint8_t)D_PARSE_MDOC_NODE_HEAD),
                  words,
                  (uint32_t)sizeof(words))
            : 0u;

        if ( (size == 4u) &&
             (memcmp(words,
                     "NAME",
                     4u) == 0) )
        {
            named = d_internal_man_md_name(_m,
                                           d_internal_man_md_body(_m,
                                                                  at));
        }

        at = node->next;
    }

    return named;
}

/**
 * @brief Reads the tree into the page: its prologue, its name, its
 *        sections, and its text, as written.
 *
 * @param[in,out] _m        the reading.
 * @param[in]     _source   the page.
 * @param[in]     _options  the run's choices.
 */
static
void
d_internal_man_md_page(
    struct dj_internal_man_mdoc*       _m,
    const struct dj_source*            _source,
    const struct dj_parse_man_options* _options
)
{
    // filled before it is read
    char                      title[D_INTERNAL_MAN_WORDS_MAX];
    struct dj_parse_man_page* page  = _m->page;
    const uint32_t            doc   = d_parse_mdoc_tree_root(_m->tree);
    uint32_t                  tsize = 0u;
    bool                      named = false;
    uint32_t                  root  = d_internal_man_add(
                                          page,
                                          D_PARSE_MAN_NO_NODE,
                                          (uint8_t)D_PARSE_MAN_NODE_PAGE,
                                          d_parse_span_unknown(),
                                          _m->sink);

    // the storage is full, or an empty tree
    if ( (root == D_PARSE_MAN_NO_NODE) ||
         (doc == D_PARSE_MDOC_NO_NODE) )
    {
        return;
    }

    d_internal_man_md_prologue(_m,
                               doc,
                               _options,
                               title,
                               &tsize);

    // NAME, wherever it stands
    named = d_internal_man_md_find_name(_m,
                                        doc);

    // no NAME: .Dt's title, or nothing to call the page
    if ( (!named) &&
         (tsize != 0u) )
    {
        named = d_internal_man_text(page,
                                    page->root,
                                    title,
                                    tsize,
                                    _m->sink);
    }

    if (!named)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   "page's NAME section",
                                   19u);

        d_internal_man_report(page,
                              _m->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_READER,
                              d_parse_span_unknown(),
                              &fact,
                              1u);
    }

    d_internal_man_md_sections(_m,
                               doc);

    // the text, as written, which is the page's mdoc
    page->written_size = (uint32_t)_source->length;
    (void)d_internal_man_copy(page,
                              _source->text,
                              page->written_size,
                              _m->sink,
                              &page->written);

    if (page->failed == 0u)
    {
        page->nodes[page->root].flags |= (uint16_t)D_PARSE_MAN_FLAG_WRITTEN;
    }

    return;
}

/*
d_parse_man_page_from_mdoc
  The page read whole into the tree, then the tree into
the model.
*/
bool
d_parse_man_page_from_mdoc(
    struct dj_parse_man_page*          _page,
    const struct dj_source*            _source,
    const struct dj_parse_man_options* _options,
    struct dj_parse_diag_sink*         _sink
)
{
    struct dj_parse_mdoc_reader reader   = { 0 };
    struct dj_parse_mdoc_tree   tree     = { 0 };
    struct dj_parse_man_options defaults = { 0 };
    struct dj_internal_man_mdoc m        = { 0 };
    bool                        ok       = false;

    // a page already built, or nothing to read
    if ( (_page == NULL)       ||
         (_page->count != 0u)  ||
         (_source == NULL)     ||
         (_source->length > 0xFFFFFFF0u) )
    {
        return false;
    }

    // no choices: the defaults
    if (_options == NULL)
    {
        d_parse_man_options_init(&defaults);
        _options = &defaults;
    }

    // the tree's first storage
    if (!d_parse_mdoc_tree_init_heap(&tree))
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   "the page's tree",
                                   15u);

        d_internal_man_report(_page,
                              _sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_STORAGE,
                              d_parse_span_unknown(),
                              &fact,
                              1u);

        return false;
    }

    d_parse_mdoc_reader_init(&reader,
                             _source,
                             _sink,
                             D_PARSE_MDOC_OPT_NONE);
    ok = d_parse_mdoc_tree_read(&tree,
                                &reader);

    // the reader stopped: nothing of it is read into the page
    if (!ok)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   "mdoc page",
                                   9u);

        d_internal_man_report(_page,
                              _sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_READER,
                              d_parse_span_unknown(),
                              &fact,
                              1u);
    }
    else
    {
        m.tree      = &tree;
        m.page      = _page;
        m.sink      = _sink;
        m.paragraph = D_PARSE_MAN_NO_NODE;
        d_internal_man_md_page(&m,
                               _source,
                               _options);
    }

    d_parse_mdoc_reader_release(&reader);
    d_parse_mdoc_tree_release(&tree);

    return ( (ok)                   &&
             (_page->failed == 0u)  &&
             (_page->errors == 0u) );
}


#endif  // D_INTERNAL_PARSE_MAN
