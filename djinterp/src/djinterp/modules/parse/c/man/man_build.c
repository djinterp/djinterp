/*******************************************************************************
* djinterp [parse.man]                                               man_build.c
*
* A page built from a description and its prose: definitions for man.h's
* d_parse_man_page_from_help.
*   THE PROSE FIRST. The prose is read whole into a CommonMark tree, then
* walked: a heading of level 1 opens a section, of level 2 a subsection, and
* each block goes into the one open. What mdoc cannot express is refused at
* its node's line and column, and walked no further; the rest of the prose is
* still read, so every refusal is reported at once.
*   THE DESCRIPTION'S PARTS NEXT. The SYNOPSIS: a line for the page's command,
* with every option, then a line for each command below it, with its own.
* After DESCRIPTION's prose, the page's command's own options and its
* commands, each a tagged list; after ENVIRONMENT's, the variables; EXIT
* STATUS where the prose has none; djinterp-cli(7) in SEE ALSO where the
* command has the kit's standard options. The description's own sections
* follow the section each names.
*   THEN THE ORDER. Sections stand in mdoc(7)'s order, a section of no
* standard name after the one it follows, DESCRIPTION by default.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man_build.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/man/man.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark_tree.h"  // the prose's tree
#include "./man_internal.h"  // dj_internal_man_build

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  SECTIONS
//==============================================================================

// D_INTERNAL_MAN_SORT_MAX
//   constant: the most sections put in their order; any after stay where
// they are.
#define D_INTERNAL_MAN_SORT_MAX  64u

// dj_internal_man_standard
//   variable: mdoc(7)'s sections, in their order.
static const char* const dj_internal_man_standard[] =
{
    "NAME",
    "LIBRARY",
    "SYNOPSIS",
    "DESCRIPTION",
    "CONTEXT",
    "IMPLEMENTATION NOTES",
    "RETURN VALUES",
    "ENVIRONMENT",
    "FILES",
    "EXIT STATUS",
    "EXAMPLES",
    "DIAGNOSTICS",
    "ERRORS",
    "SEE ALSO",
    "STANDARDS",
    "HISTORY",
    "AUTHORS",
    "CAVEATS",
    "BUGS",
    "SECURITY CONSIDERATIONS"
};

// dj_internal_man_standard_count
//   variable: how many there are.
static const uint32_t dj_internal_man_standard_count =
    (uint32_t)(sizeof(dj_internal_man_standard) /
               sizeof(dj_internal_man_standard[0]));

/**
 * @brief A standard section's place in mdoc(7)'s order.
 *
 * @param[in] _title  the title.
 * @param[in] _size   its bytes.
 * @return its place, or dj_internal_man_standard_count for no standard one.
 */
static
uint32_t
d_internal_man_standard_at(
    const char* _title,
    uint32_t    _size
)
{
    uint32_t i = 0u;

    for (i = 0u; i < dj_internal_man_standard_count; ++i)
    {
        if ( (strlen(dj_internal_man_standard[i]) == (size_t)_size) &&
             (memcmp(dj_internal_man_standard[i],
                     _title,
                     (size_t)_size) == 0) )
        {
            return i;
        }
    }

    return dj_internal_man_standard_count;
}

/**
 * @brief The page's section of a title, added where it has none; its order
 *        key set as its title's place, a section of no standard name after
 *        the one named.
 *
 * @param[in,out] _build       the build.
 * @param[in]     _title       the title.
 * @param[in]     _size        its bytes.
 * @param[in]     _after       for a section of no standard name, the one it
 *                             follows; NULL for DESCRIPTION.
 * @param[in]     _after_size  its bytes.
 * @param[in]     _span        where its heading is.
 * @return the section, or D_PARSE_MAN_NO_NODE where the storage is full.
 */
static
uint32_t
d_internal_man_section(
    struct dj_internal_man_build* _build,
    const char*                   _title,
    uint32_t                      _size,
    const char*                   _after,
    uint32_t                      _after_size,
    struct dj_parse_span          _span
)
{
    struct dj_parse_man_page* page    = _build->page;
    uint32_t                  at      = page->nodes[page->root].first;
    uint32_t                  section = D_PARSE_MAN_NO_NODE;
    uint32_t                  place   = d_internal_man_standard_at(_title,
                                                                   _size);

    // a section of that title already
    while (at != D_PARSE_MAN_NO_NODE)
    {
        if ( (page->nodes[at].type == (uint8_t)D_PARSE_MAN_NODE_SECTION)  &&
             (page->nodes[at].size == _size)                              &&
             (memcmp(page->text + page->nodes[at].text,
                     _title,
                     (size_t)_size) == 0) )
        {
            return at;
        }

        at = page->nodes[at].next;
    }

    section = d_internal_man_add_text(page,
                                      page->root,
                                      (uint8_t)D_PARSE_MAN_NODE_SECTION,
                                      _title,
                                      _size,
                                      _span,
                                      _build->sink);

    // the storage is full
    if (section == D_PARSE_MAN_NO_NODE)
    {
        return D_PARSE_MAN_NO_NODE;
    }

    // a standard section at its place; any other just after the one it names
    if (place < dj_internal_man_standard_count)
    {
        page->nodes[section].start = place * 2u;
    }
    else
    {
        uint32_t after = (_after != NULL)
                         ? d_internal_man_standard_at(_after,
                                                      _after_size)
                         : 3u;

        // a section named that is no standard one: after DESCRIPTION
        if (after >= dj_internal_man_standard_count)
        {
            after = 3u;
        }

        page->nodes[section].start = (after * 2u) + 1u;
    }

    return section;
}

/**
 * @brief Puts the page's sections in their order, keeping the order of
 *        sections with one key, and in each its subsections after its own
 *        blocks.
 *
 * @param[in,out] _page  the page.
 */
static
void
d_internal_man_order(
    struct dj_parse_man_page* _page
)
{
    uint32_t sections[D_INTERNAL_MAN_SORT_MAX];  // filled before it is read
    uint32_t count = 0u;
    uint32_t at    = _page->nodes[_page->root].first;
    uint32_t key   = 0u;
    uint32_t i     = 0u;

    // the sections in their order now
    while ( (at != D_PARSE_MAN_NO_NODE) &&
            (count < D_INTERNAL_MAN_SORT_MAX) )
    {
        sections[count] = at;
        count          += 1u;
        at              = _page->nodes[at].next;
    }

    // each key's sections to the end in turn, in their order
    for (key = 0u; key <= dj_internal_man_standard_count * 2u; ++key)
    {
        for (i = 0u; i < count; ++i)
        {
            if (_page->nodes[sections[i]].start == key)
            {
                d_internal_man_to_last(_page,
                                       sections[i]);
            }
        }
    }

    // in each section, its subsections after its own blocks, the lists the
    // page makes among them: in mdoc, a block after .Ss is the
    // subsection's
    for (i = 0u; i < count; ++i)
    {
        // filled before it is read
        uint32_t subsections[D_INTERNAL_MAN_SORT_MAX];
        uint32_t found = 0u;
        uint32_t j     = 0u;

        at = _page->nodes[sections[i]].first;

        while ( (at != D_PARSE_MAN_NO_NODE) &&
                (found < D_INTERNAL_MAN_SORT_MAX) )
        {
            if (_page->nodes[at].type ==
                (uint8_t)D_PARSE_MAN_NODE_SUBSECTION)
            {
                subsections[found] = at;
                found             += 1u;
            }

            at = _page->nodes[at].next;
        }

        for (j = 0u; j < found; ++j)
        {
            d_internal_man_to_last(_page,
                                   subsections[j]);
        }
    }

    return;
}

/**
 * @brief Adds a node with one TEXT child.
 *
 * @param[in,out] _build   the build.
 * @param[in]     _parent  the parent.
 * @param[in]     _type    enum dj_parse_man_node.
 * @param[in]     _text    the text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    its span.
 * @return the node, or D_PARSE_MAN_NO_NODE.
 */
static
uint32_t
d_internal_man_with_text(
    struct dj_internal_man_build* _build,
    uint32_t                      _parent,
    uint8_t                       _type,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const uint32_t node = d_internal_man_add(_build->page,
                                             _parent,
                                             _type,
                                             _span,
                                             _build->sink);

    (void)d_internal_man_add_text(_build->page,
                                  node,
                                  (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                  _text,
                                  _size,
                                  _span,
                                  _build->sink);

    return node;
}


//==============================================================================
// 2.  THE PROSE
//==============================================================================

// D_INTERNAL_MAN_IN_LIST
//   constant: a block is in a list's item.
#define D_INTERNAL_MAN_IN_LIST     0x01u
// D_INTERNAL_MAN_IN_QUOTE
//   constant: a block is in a quote.
#define D_INTERNAL_MAN_IN_QUOTE    0x02u
// D_INTERNAL_MAN_IN_EMPH
//   constant: an inline is in emphasis.
#define D_INTERNAL_MAN_IN_EMPH     0x04u
// D_INTERNAL_MAN_IN_STRONG
//   constant: an inline is in strong emphasis.
#define D_INTERNAL_MAN_IN_STRONG   0x08u
// D_INTERNAL_MAN_IN_HEADING
//   constant: an inline is in a heading.
#define D_INTERNAL_MAN_IN_HEADING  0x10u

// dj_internal_man_prose
//   struct: the prose being walked: its tree, the build, and how far into a
// TEXT a mark already read reaches.
struct dj_internal_man_prose
{
    struct dj_internal_man_build*          build;
    const struct dj_parse_commonmark_tree* tree;
    uint32_t                               mark_end;
    uint8_t                                outside;
    uint8_t                                reserved[3];
};

/**
 * @brief Refuses a construct mdoc cannot express, at its node.
 *
 * @param[in,out] _prose  the prose.
 * @param[in]     _span   the node's span.
 * @param[in]     _what   the construct, as a report names it.
 */
static
void
d_internal_man_refuse(
    struct dj_internal_man_prose* _prose,
    struct dj_parse_span          _span,
    const char*                   _what
)
{
    const struct dj_parse_diag_fact fact =
        d_parse_diag_fact_text("what",
                               _what,
                               (uint32_t)strlen(_what));

    d_internal_man_report(_prose->build->page,
                          _prose->build->sink,
                          (int)D_PARSE_SEVERITY_ERROR,
                          (uint16_t)D_PARSE_MAN_DIAG_REFUSED,
                          _span,
                          &fact,
                          1u);

    return;
}

/**
 * @brief The CommonMark node at an index.
 *
 * @param[in] _prose  the prose.
 * @param[in] _index  the index.
 * @return the node, or NULL.
 */
static
const struct dj_parse_commonmark_tree_node*
d_internal_man_cm(
    const struct dj_internal_man_prose* _prose,
    uint32_t                            _index
)
{
    return d_parse_commonmark_tree_node(_prose->tree,
                                        _index);
}

/**
 * @brief Whether a byte may stand in a page's name, as a cross-reference
 *        writes it.
 *
 * @param[in] _c  the byte.
 * @return true where it may.
 */
static
bool
d_internal_man_xref_byte(
    char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_')      ||
             (_c == '-')      ||
             (_c == '.')      ||
             (_c == '+') );
}

/**
 * @brief Finds a cross-reference in text, name(N): a page's name, a section
 *        digit and an optional letter.
 *
 * @param[in]  _text   the text.
 * @param[in]  _size   its bytes.
 * @param[out] _start  where its name starts.
 * @param[out] _paren  where its parenthesis opens.
 * @param[out] _end    just past its closing parenthesis.
 * @return true where one was found.
 */
static
bool
d_internal_man_xref_find(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _start,
    uint32_t*   _paren,
    uint32_t*   _end
)
{
    uint32_t i = 0u;

    for (i = 1u; i + 2u < _size; ++i)
    {
        uint32_t start = i;
        uint32_t close = i + 2u;
        bool     alpha = false;

        // a digit 1 to 9 in parentheses after a name's byte
        if ( (_text[i] != '(')      ||
             (_text[i + 1u] < '1')  ||
             (_text[i + 1u] > '9')  ||
             (!d_internal_man_xref_byte(_text[i - 1u])) )
        {
            continue;
        }

        // a letter may follow the digit
        if ( (close < _size)        &&
             (_text[close] >= 'a')  &&
             (_text[close] <= 'z') )
        {
            close += 1u;
        }

        // the parenthesis closes, and no word goes on after it
        if ( (close >= _size)       ||
             (_text[close] != ')')  ||
             ( (close + 1u < _size)                           &&
               (d_internal_man_xref_byte(_text[close + 1u]))  &&
               (_text[close + 1u] != '.') ) )
        {
            continue;
        }

        // the name back to the first byte that cannot be in it
        while ( (start > 0u) &&
                (d_internal_man_xref_byte(_text[start - 1u])) )
        {
            start -= 1u;
        }

        // a name holds a letter, and does not start or end with a dot
        for (close = start; close < i; ++close)
        {
            if ( ( (_text[close] >= 'a') &&
                   (_text[close] <= 'z') ) ||
                 ( (_text[close] >= 'A') &&
                   (_text[close] <= 'Z') ) )
            {
                alpha = true;
            }
        }

        if ( (!alpha)               ||
             (_text[start] == '.')  ||
             (_text[i - 1u] == '.') )
        {
            continue;
        }

        *_start = start;
        *_paren = i;
        *_end   = i + 3u + ((_text[i + 2u] != ')') ? 1u : 0u);

        return true;
    }

    return false;
}

/**
 * @brief Adds text, each cross-reference in it a node of its own.
 *
 * @param[in,out] _prose   the prose.
 * @param[in]     _parent  the inline's parent.
 * @param[in]     _text    the text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    its node's span.
 */
static
void
d_internal_man_text_xrefs(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _parent,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    struct dj_parse_man_page*  page  = _prose->build->page;
    struct dj_parse_diag_sink* sink  = _prose->build->sink;
    uint32_t                   start = 0u;
    uint32_t                   paren = 0u;
    uint32_t                   end   = 0u;

    while (d_internal_man_xref_find(_text,
                                    _size,
                                    &start,
                                    &paren,
                                    &end))
    {
        uint32_t xref = D_PARSE_MAN_NO_NODE;

        // the text before it
        if (start != 0u)
        {
            (void)d_internal_man_add_text(page,
                                          _parent,
                                          (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                          _text,
                                          start,
                                          _span,
                                          sink);
        }

        xref = d_internal_man_add_text(page,
                                       _parent,
                                       (uint8_t)D_PARSE_MAN_NODE_XREF,
                                       _text + start,
                                       paren - start,
                                       _span,
                                       sink);
        (void)d_internal_man_info(page,
                                  xref,
                                  _text + paren + 1u,
                                  end - paren - 2u,
                                  sink);
        _text += end;
        _size -= end;
    }

    // what is left after the last
    if (_size != 0u)
    {
        (void)d_internal_man_add_text(page,
                                      _parent,
                                      (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                      _text,
                                      _size,
                                      _span,
                                      sink);
    }

    return;
}

/**
 * @brief Reads a code span's mark, Pandoc's attribute, from the text after
 *        it: "{.kind}" at the text's start.
 *
 * @param[in]  _prose  the prose.
 * @param[in]  _next   the node after the span.
 * @param[out] _kind   the mark's kind, where it names one.
 * @param[out] _known  whether it names a kind.
 * @param[out] _word   the mark's word.
 * @param[out] _wsize  its bytes.
 * @return the mark's bytes, with its braces; 0 for no mark.
 */
static
uint32_t
d_internal_man_mark_after(
    const struct dj_internal_man_prose* _prose,
    uint32_t                            _next,
    uint8_t*                            _kind,
    bool*                               _known,
    const char**                        _word,
    uint32_t*                           _wsize
)
{
    const struct dj_parse_commonmark_tree_node* next =
        d_internal_man_cm(_prose,
                          _next);
    uint32_t                                    size = 0u;
    const char*                                 text = NULL;
    uint32_t                                    end  = 2u;

    // only text right after the span holds a mark
    if ( (next == NULL) ||
         (next->type != (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT) )
    {
        return 0u;
    }

    text = d_parse_commonmark_tree_text(_prose->tree,
                                        _next,
                                        &size);

    // "{." first
    if ( (size < 4u)       ||
         (text[0] != '{')  ||
         (text[1] != '.') )
    {
        return 0u;
    }

    // a word of lower-case letters, then "}"
    while ( (end < size)        &&
            (text[end] >= 'a')  &&
            (text[end] <= 'z') )
    {
        ++end;
    }

    if ( (end == 2u)    ||
         (end >= size)  ||
         (text[end] != '}') )
    {
        return 0u;
    }

    *_word  = text + 2u;
    *_wsize = end - 2u;
    *_known = d_internal_man_mark(text + 2u,
                                  end - 2u,
                                  _kind);

    return end + 1u;
}

static
void
d_internal_man_inlines(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _from,
    uint32_t                      _parent,
    uint8_t                       _in
);

/**
 * @brief Adds a link, refusing a title, markup in its text, and a link in a
 *        heading.
 *
 * @param[in,out] _prose   the prose.
 * @param[in]     _index   the link's node.
 * @param[in]     _parent  the inline's parent.
 * @param[in]     _in      D_INTERNAL_MAN_IN_* bits.
 */
static
void
d_internal_man_link(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _index,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    const struct dj_parse_commonmark_tree_node* node  = d_internal_man_cm(
                                                            _prose,
                                                            _index);
    struct dj_parse_man_page*                   page  = _prose->build->page;
    struct dj_parse_diag_sink*                  sink  = _prose->build->sink;
    uint32_t                                    size  = 0u;
    const char*                                 dest  =
        d_parse_commonmark_tree_text(_prose->tree,
                                     _index,
                                     &size);
    uint32_t                                    child = node->first;
    uint32_t                                    link  = D_PARSE_MAN_NO_NODE;
    bool                                        ok    = true;

    // a link in a heading: a section's title is plain words
    if ((_in & D_INTERNAL_MAN_IN_HEADING) != 0u)
    {
        d_internal_man_refuse(_prose,
                              node->span,
                              "a link in a heading");

        return;
    }

    // a title, which mdoc has no place for
    if ((node->flags & D_PARSE_COMMONMARK_FLAG_TITLED) != 0u)
    {
        d_internal_man_refuse(_prose,
                              node->span,
                              "a link's title");
        ok = false;
    }

    // markup in its text, where mdoc's Lk takes words
    while (child != D_PARSE_COMMONMARK_NO_NODE)
    {
        const struct dj_parse_commonmark_tree_node* inner =
            d_internal_man_cm(_prose,
                              child);

        if ( (inner->type != (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT) &&
             (inner->type != (uint8_t)D_PARSE_COMMONMARK_NODE_SOFTBREAK) )
        {
            d_internal_man_refuse(_prose,
                                  inner->span,
                                  "markup in a link's text");
            ok = false;

            break;
        }

        child = inner->next;
    }

    // refused: walked no further
    if (!ok)
    {
        return;
    }

    link = d_internal_man_add_text(page,
                                   _parent,
                                   (uint8_t)D_PARSE_MAN_NODE_LINK,
                                   dest,
                                   size,
                                   node->span,
                                   sink);

    // an autolink is its destination
    if ((node->flags & D_PARSE_COMMONMARK_FLAG_AUTOLINK) != 0u)
    {
        if (link != D_PARSE_MAN_NO_NODE)
        {
            page->nodes[link].flags |= (uint16_t)D_PARSE_MAN_FLAG_AUTOLINK;

            if ((node->flags & D_PARSE_COMMONMARK_FLAG_EMAIL) != 0u)
            {
                page->nodes[link].flags |= (uint16_t)D_PARSE_MAN_FLAG_EMAIL;
            }
        }

        return;
    }

    d_internal_man_inlines(_prose,
                           node->first,
                           link,
                           _in);

    return;
}

/**
 * @brief Adds a code span of its kind, reading its mark where marks are read.
 *
 * @param[in,out] _prose   the prose.
 * @param[in]     _index   the span's node.
 * @param[in]     _parent  the inline's parent.
 */
static
void
d_internal_man_code(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _index,
    uint32_t                      _parent
)
{
    const struct dj_parse_commonmark_tree_node* node   = d_internal_man_cm(
                                                             _prose,
                                                             _index);
    struct dj_internal_man_build*               build  = _prose->build;
    uint32_t                                    size   = 0u;
    const char*                                 text   =
        d_parse_commonmark_tree_text(_prose->tree,
                                     _index,
                                     &size);
    uint8_t                                     mark   = 0u;
    bool                                        known  = false;
    const char*                                 word   = NULL;
    uint32_t                                    wsize  = 0u;
    uint32_t                                    marked = 0u;
    uint32_t                                    code   = D_PARSE_MAN_NO_NODE;

    // a mark, where marks are read
    if ((build->options->spans & D_PARSE_MAN_SPANS_MARKUP) != 0u)
    {
        marked = d_internal_man_mark_after(_prose,
                                           node->next,
                                           &mark,
                                           &known,
                                           &word,
                                           &wsize);
    }

    // a mark of no kind: reported at the mark, and the span read as if
    // unmarked
    if ( (marked != 0u) &&
         (!known) )
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("kind",
                                   word,
                                   wsize);
        struct dj_parse_span            at   =
            d_internal_man_cm(_prose,
                              node->next)->span;

        at.length = marked;
        d_internal_man_report(build->page,
                              build->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_MARK,
                              at,
                              &fact,
                              1u);
    }

    _prose->mark_end = marked;
    code             = d_internal_man_add_text(build->page,
                                               _parent,
                                               (uint8_t)D_PARSE_MAN_NODE_CODE,
                                               text,
                                               size,
                                               node->span,
                                               build->sink);

    // its kind, as the modes read it, checked
    if (code != D_PARSE_MAN_NO_NODE)
    {
        build->page->nodes[code].kind =
            d_internal_man_span_kind(build,
                                     text,
                                     size,
                                     known,
                                     mark,
                                     node->span);
    }

    return;
}

/**
 * @brief Builds emphasis or strong emphasis from the prose, refusing one
 *        inside the other, as mdoc's fonts do not nest.
 *
 * @param[in,out] _prose   the prose being read.
 * @param[in]     _at      the emphasis, in the prose's tree.
 * @param[in]     _parent  the page node it goes in.
 * @param[in]     _in      D_INTERNAL_MAN_IN_* bits: what it is inside.
 */
static
void
d_internal_man_emphasis(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _at,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    struct dj_parse_man_page*                   page = _prose->build->page;
    struct dj_parse_diag_sink*                  sink = _prose->build->sink;
    const struct dj_parse_commonmark_tree_node* node =
        d_internal_man_cm(_prose,
                          _at);
    const bool                                  emph =
        (node->type == (uint8_t)D_PARSE_COMMONMARK_NODE_EMPH);
    uint32_t                                    made = D_PARSE_MAN_NO_NODE;

    // one inside the other: mdoc's fonts do not nest
    if ((_in & (emph ? D_INTERNAL_MAN_IN_STRONG
                     : D_INTERNAL_MAN_IN_EMPH)) != 0u)
    {
        d_internal_man_refuse(_prose,
                              node->span,
                              "strong emphasis inside emphasis");

        return;
    }

    made = d_internal_man_add(page,
                              _parent,
                              emph
                              ? (uint8_t)D_PARSE_MAN_NODE_EMPH
                              : (uint8_t)D_PARSE_MAN_NODE_STRONG,
                              node->span,
                              sink);
    d_internal_man_inlines(_prose,
                           node->first,
                           made,
                           (uint8_t)(_in |
                                     (emph
                                      ? D_INTERNAL_MAN_IN_EMPH
                                      : D_INTERNAL_MAN_IN_STRONG)));

    return;
}

/**
 * @brief Adds a run of inlines, refusing what mdoc cannot express.
 *
 * @param[in,out] _prose   the prose.
 * @param[in]     _from    the first inline's node.
 * @param[in]     _parent  their parent on the page.
 * @param[in]     _in      D_INTERNAL_MAN_IN_* bits.
 */
static
void
d_internal_man_inlines(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _from,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    struct dj_parse_man_page*  page = _prose->build->page;
    struct dj_parse_diag_sink* sink = _prose->build->sink;
    uint32_t                   at   = _from;

    while (at != D_PARSE_COMMONMARK_NO_NODE)
    {
        const struct dj_parse_commonmark_tree_node* node =
            d_internal_man_cm(_prose,
                              at);
        uint32_t                                    size = 0u;
        const char*                                 text =
            d_parse_commonmark_tree_text(_prose->tree,
                                         at,
                                         &size);
        const uint32_t                              skip = _prose->mark_end;

        _prose->mark_end = 0u;

        switch (node->type)
        {
            case D_PARSE_COMMONMARK_NODE_TEXT:
                d_internal_man_text_xrefs(_prose,
                                          _parent,
                                          text + skip,
                                          size - skip,
                                          node->span);
                break;

            case D_PARSE_COMMONMARK_NODE_SOFTBREAK:
                (void)d_internal_man_add(page,
                                         _parent,
                                         (uint8_t)D_PARSE_MAN_NODE_SOFTBREAK,
                                         node->span,
                                         sink);
                break;

            case D_PARSE_COMMONMARK_NODE_LINEBREAK:
                (void)d_internal_man_add(page,
                                         _parent,
                                         (uint8_t)D_PARSE_MAN_NODE_LINEBREAK,
                                         node->span,
                                         sink);
                break;

            case D_PARSE_COMMONMARK_NODE_CODE:
                d_internal_man_code(_prose,
                                    at,
                                    _parent);
                break;

            case D_PARSE_COMMONMARK_NODE_EMPH:
            case D_PARSE_COMMONMARK_NODE_STRONG:
                d_internal_man_emphasis(_prose,
                                        at,
                                        _parent,
                                        _in);
                break;

            case D_PARSE_COMMONMARK_NODE_LINK:
                d_internal_man_link(_prose,
                                    at,
                                    _parent,
                                    _in);
                break;

            case D_PARSE_COMMONMARK_NODE_IMAGE:
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "an image");
                break;

            case D_PARSE_COMMONMARK_NODE_HTML_INLINE:
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "raw HTML");
                break;

            default:
                break;
        }

        at = node->next;
    }

    return;
}

static
void
d_internal_man_blocks(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _from,
    uint32_t                      _parent,
    uint8_t                       _in
);

/**
 * @brief Builds a list from the prose: its kind, tightness and first
 *        number, then each item's blocks.
 *
 * @param[in,out] _prose   the prose being read.
 * @param[in]     _index   the list, in the prose's tree.
 * @param[in]     _parent  the page node it goes in.
 * @param[in]     _in      D_INTERNAL_MAN_IN_* bits: what it is inside.
 */
static
void
d_internal_man_list(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _index,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    const struct dj_parse_commonmark_tree_node* node = d_internal_man_cm(
                                                           _prose,
                                                           _index);
    struct dj_parse_man_page*                   page = _prose->build->page;
    struct dj_parse_diag_sink*                  sink = _prose->build->sink;
    const uint32_t                              made =
        d_internal_man_add(page,
                           _parent,
                           (uint8_t)D_PARSE_MAN_NODE_LIST,
                           node->span,
                           sink);
    uint32_t                                    item = node->first;

    // its kind, tightness and first number
    if (made != D_PARSE_MAN_NO_NODE)
    {
        page->nodes[made].flags = (uint16_t)
            ( ( ((node->flags & D_PARSE_COMMONMARK_FLAG_ORDERED) != 0u)
                ? D_PARSE_MAN_FLAG_ORDERED
                : 0u ) |
              ( ((node->flags & D_PARSE_COMMONMARK_FLAG_TIGHT) != 0u)
                ? D_PARSE_MAN_FLAG_TIGHT
                : 0u ) );
        page->nodes[made].start = node->start;
    }

    // each item's blocks
    while (item != D_PARSE_COMMONMARK_NO_NODE)
    {
        const struct dj_parse_commonmark_tree_node* inner =
            d_internal_man_cm(_prose,
                              item);
        const uint32_t                              entry =
            d_internal_man_add(page,
                               made,
                               (uint8_t)D_PARSE_MAN_NODE_ITEM,
                               inner->span,
                               sink);

        d_internal_man_blocks(_prose,
                              inner->first,
                              entry,
                              (uint8_t)(_in | D_INTERNAL_MAN_IN_LIST));
        item = inner->next;
    }

    return;
}

/**
 * @brief Builds literal text from a code block of the prose, with its
 *        info string.
 *
 * @param[in,out] _prose   the prose being read.
 * @param[in]     _index   the code block, in the prose's tree.
 * @param[in]     _parent  the page node it goes in.
 */
static
void
d_internal_man_literal(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _index,
    uint32_t                      _parent
)
{
    const struct dj_parse_commonmark_tree_node* node      = d_internal_man_cm(
                                                                _prose,
                                                                _index);
    struct dj_parse_man_page*                   page      = _prose->build->page;
    struct dj_parse_diag_sink*                  sink      = _prose->build->sink;
    uint32_t                                    size      = 0u;
    const char*                                 text      =
        d_parse_commonmark_tree_text(_prose->tree,
                                     _index,
                                     &size);
    uint32_t                                    info_size = 0u;
    const char*                                 info      =
        d_parse_commonmark_tree_info(_prose->tree,
                                     _index,
                                     &info_size);
    const uint32_t                              made      =
        d_internal_man_add_text(page,
                                _parent,
                                (uint8_t)D_PARSE_MAN_NODE_LITERAL,
                                text,
                                size,
                                node->span,
                                sink);

    (void)d_internal_man_info(page,
                              made,
                              info,
                              info_size,
                              sink);

    return;
}

/**
 * @brief Adds one block, refusing what mdoc cannot express.
 *
 * @param[in,out] _prose   the prose.
 * @param[in]     _index   the block's node.
 * @param[in]     _parent  its parent on the page.
 * @param[in]     _in      D_INTERNAL_MAN_IN_* bits.
 */
static
void
d_internal_man_block(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _index,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    const struct dj_parse_commonmark_tree_node* node = d_internal_man_cm(
                                                           _prose,
                                                           _index);
    struct dj_parse_man_page*                   page = _prose->build->page;
    struct dj_parse_diag_sink*                  sink = _prose->build->sink;
    uint32_t                                    made = D_PARSE_MAN_NO_NODE;

    switch (node->type)
    {
        case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
            made = d_internal_man_add(page,
                                      _parent,
                                      (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                      node->span,
                                      sink);
            d_internal_man_inlines(_prose,
                                   node->first,
                                   made,
                                   0u);
            break;

        case D_PARSE_COMMONMARK_NODE_LIST:
            d_internal_man_list(_prose,
                                _index,
                                _parent,
                                _in);
            break;

        case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
            made = d_internal_man_add(page,
                                      _parent,
                                      (uint8_t)D_PARSE_MAN_NODE_QUOTE,
                                      node->span,
                                      sink);
            d_internal_man_blocks(_prose,
                                  node->first,
                                  made,
                                  (uint8_t)(_in | D_INTERNAL_MAN_IN_QUOTE));
            break;

        case D_PARSE_COMMONMARK_NODE_CODE_BLOCK:
            d_internal_man_literal(_prose,
                                   _index,
                                   _parent);
            break;

        case D_PARSE_COMMONMARK_NODE_HEADING:
            d_internal_man_refuse(_prose,
                                  node->span,
                                  ((_in & D_INTERNAL_MAN_IN_LIST) != 0u)
                                  ? "a heading in a list"
                                  : "a heading in a quote");
            break;

        case D_PARSE_COMMONMARK_NODE_HTML_BLOCK:
            d_internal_man_refuse(_prose,
                                  node->span,
                                  "raw HTML");
            break;

        case D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK:
            d_internal_man_refuse(_prose,
                                  node->span,
                                  "a thematic break");
            break;

        default:
            break;
    }

    return;
}

/*
d_internal_man_blocks
  Each block of a run, in turn.
*/
static
void
d_internal_man_blocks(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _from,
    uint32_t                      _parent,
    uint8_t                       _in
)
{
    uint32_t at = _from;

    while (at != D_PARSE_COMMONMARK_NO_NODE)
    {
        d_internal_man_block(_prose,
                             at,
                             _parent,
                             _in);
        at = d_internal_man_cm(_prose,
                               at)->next;
    }

    return;
}

/**
 * @brief A heading's title: its inlines' text, run together, links and
 *        whatever else mdoc cannot hold refused.
 *
 * @param[in,out] _prose     the prose.
 * @param[in]     _heading   the heading's node.
 * @param[out]    _buffer    where the title is written.
 * @param[in]     _capacity  its bytes.
 * @return the title's bytes; a longer title is cut at the capacity.
 */
static
uint32_t
d_internal_man_title(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _heading,
    char*                         _buffer,
    uint32_t                      _capacity
)
{
    uint32_t at   = d_internal_man_cm(_prose,
                                      _heading)->first;
    uint32_t used = 0u;

    while (at != D_PARSE_COMMONMARK_NO_NODE)
    {
        const struct dj_parse_commonmark_tree_node* node =
            d_internal_man_cm(_prose,
                              at);

        switch (node->type)
        {
            case D_PARSE_COMMONMARK_NODE_TEXT:
            case D_PARSE_COMMONMARK_NODE_CODE:
            {
                uint32_t    size = 0u;
                const char* text = d_parse_commonmark_tree_text(_prose->tree,
                                                                at,
                                                                &size);

                // as much as fits
                if (size > _capacity - used)
                {
                    size = _capacity - used;
                }

                memcpy(_buffer + used,
                       text,
                       (size_t)size);
                used += size;

                break;
            }

            case D_PARSE_COMMONMARK_NODE_EMPH:
            case D_PARSE_COMMONMARK_NODE_STRONG:
                used += d_internal_man_title(_prose,
                                             at,
                                             _buffer + used,
                                             _capacity - used);
                break;

            case D_PARSE_COMMONMARK_NODE_LINK:
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "a link in a heading");
                break;

            case D_PARSE_COMMONMARK_NODE_IMAGE:
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "an image");
                break;

            case D_PARSE_COMMONMARK_NODE_HTML_INLINE:
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "raw HTML");
                break;

            default:
                break;
        }

        at = node->next;
    }

    return used;
}

/**
 * @brief Opens the section a level-1 heading of the prose names, refusing
 *        NAME and SYNOPSIS, which the description makes.
 *
 * @param[in,out] _prose    the prose.
 * @param[in]     _at       the heading's node.
 * @param[in]     _title    its title, as the page writes it.
 * @param[in]     _size     the title's bytes.
 * @param[out]    _refused  receives whether the heading was refused.
 * @return the section; D_PARSE_MAN_NO_NODE where refused.
 */
static
uint32_t
d_internal_man_prose_section(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _at,
    const char*                   _title,
    uint32_t                      _size,
    bool*                         _refused
)
{
    struct dj_internal_man_build*               build = _prose->build;
    const struct dj_parse_commonmark_tree_node* node  =
        d_internal_man_cm(_prose,
                          _at);
    const uint32_t                              place =
        d_internal_man_standard_at(_title,
                                   _size);

    // NAME and SYNOPSIS are the description's
    *_refused = (place <= 2u);

    if (*_refused)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("section",
                                   _title,
                                   _size);

        d_internal_man_report(build->page,
                              build->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_GENERATED,
                              node->span,
                              &fact,
                              1u);

        return D_PARSE_MAN_NO_NODE;
    }

    return d_internal_man_section(build,
                                  _title,
                                  _size,
                                  NULL,
                                  0u,
                                  node->span);
}

/**
 * @brief Reports prose that stands before the first section, once a page.
 *
 * @param[in,out] _prose  the prose.
 * @param[in]     _span   where it stands.
 */
static
void
d_internal_man_outside(
    struct dj_internal_man_prose* _prose,
    struct dj_parse_span          _span
)
{
    // the first such block says it for the rest
    if (_prose->outside == 0u)
    {
        _prose->outside = 1u;
        d_internal_man_report(_prose->build->page,
                              _prose->build->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_OUTSIDE,
                              _span,
                              NULL,
                              0u);
    }

    return;
}

/**
 * @brief Walks the prose's document: headings open sections and
 *        subsections, every other block goes into the one open. A section
 *        the page makes is refused at its heading, and its text with it,
 *        so nothing under it is said again.
 *
 * @param[in,out] _prose    the prose.
 * @param[in]     _section  a section the text belongs to whole, its headings
 *                          of level 1 refused; D_PARSE_MAN_NO_NODE where the
 *                          prose opens its own.
 */
static
void
d_internal_man_document(
    struct dj_internal_man_prose* _prose,
    uint32_t                      _section
)
{
    struct dj_internal_man_build* build   = _prose->build;
    const uint32_t                root    =
        d_parse_commonmark_tree_root(_prose->tree);
    uint32_t                      at      = (root != D_PARSE_COMMONMARK_NO_NODE)
                                            ? d_internal_man_cm(_prose,
                                                                root)->first
                                            : D_PARSE_COMMONMARK_NO_NODE;
    uint32_t                      section = _section;
    uint32_t                      open    = _section;
    bool                          refused = false;

    while (at != D_PARSE_COMMONMARK_NO_NODE)
    {
        const struct dj_parse_commonmark_tree_node* node =
            d_internal_man_cm(_prose,
                              at);

        // a heading of level 1 or 2: a section or a subsection
        if ( (node->type == (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING) &&
             (node->level <= 2u) )
        {
            char           title[128];  // filled before it is read
            const uint32_t size = d_internal_man_title(_prose,
                                                       at,
                                                       title,
                                                       (uint32_t)
                                                       sizeof(title));

            // a section, where the prose opens its own
            if ( (node->level == 1u) &&
                 (_section == D_PARSE_MAN_NO_NODE) )
            {
                section = d_internal_man_prose_section(_prose,
                                                       at,
                                                       title,
                                                       size,
                                                       &refused);
                open    = section;
            }
            else if ( (node->level == 2u) &&
                      (section != D_PARSE_MAN_NO_NODE) )
            {
                open = d_internal_man_add_text(
                           build->page,
                           section,
                           (uint8_t)D_PARSE_MAN_NODE_SUBSECTION,
                           title,
                           size,
                           node->span,
                           build->sink);
            }
            else if (node->level == 1u)
            {
                d_internal_man_refuse(_prose,
                                      node->span,
                                      "a section's heading in a section's "
                                      "text");
            }
            else if (!refused)
            {
                d_internal_man_outside(_prose,
                                       node->span);
            }
        }
        else if (node->type == (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING)
        {
            d_internal_man_refuse(_prose,
                                  node->span,
                                  "a heading below level 2");
        }
        else if (open != D_PARSE_MAN_NO_NODE)
        {
            d_internal_man_block(_prose,
                                 at,
                                 open,
                                 0u);
        }
        else if ( (section == D_PARSE_MAN_NO_NODE) &&
                  (!refused) )
        {
            d_internal_man_outside(_prose,
                                   node->span);
        }

        at = node->next;
    }

    return;
}

/**
 * @brief Reads CommonMark into the page: the prose, or a section's text.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _source   the text.
 * @param[in]     _section  the section it belongs to whole; D_PARSE_MAN_NO_NODE
 *                          for the prose.
 * @param[in]     _what     what it is, for a report: "prose", "section".
 * @return true where it was read.
 */
static
bool
d_internal_man_prose(
    struct dj_internal_man_build* _build,
    const struct dj_source*       _source,
    uint32_t                      _section,
    const char*                   _what
)
{
    struct dj_parse_commonmark_reader reader = { 0 };
    struct dj_parse_commonmark_tree   tree   = { 0 };
    struct dj_internal_man_prose      prose  = { 0 };
    bool                              ok     = false;

    // the tree's first storage
    if (!d_parse_commonmark_tree_init_heap(&tree))
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   "the prose's tree",
                                   16u);

        d_internal_man_report(_build->page,
                              _build->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_STORAGE,
                              d_parse_span_unknown(),
                              &fact,
                              1u);

        return false;
    }

    d_parse_commonmark_reader_init(&reader,
                                   _source,
                                   _build->sink,
                                   D_PARSE_COMMONMARK_OPT_NONE);
    ok = d_parse_commonmark_tree_read(&tree,
                                      &reader);

    // the reader stopped: nothing of it is walked
    if (!ok)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   _what,
                                   (uint32_t)strlen(_what));

        d_internal_man_report(_build->page,
                              _build->sink,
                              (int)D_PARSE_SEVERITY_ERROR,
                              (uint16_t)D_PARSE_MAN_DIAG_READER,
                              d_parse_span_unknown(),
                              &fact,
                              1u);
    }
    else
    {
        prose.build = _build;
        prose.tree  = &tree;
        d_internal_man_document(&prose,
                                _section);
    }

    d_parse_commonmark_reader_release(&reader);
    d_parse_commonmark_tree_release(&tree);

    return ok;
}


//==============================================================================
// 3.  THE DESCRIPTION'S PARTS
//==============================================================================

/**
 * @brief A JSON node's span, or none.
 *
 * @param[in] _build  the build.
 * @param[in] _node   the value.
 * @return its span.
 */
static
struct dj_parse_span
d_internal_man_span_of(
    const struct dj_internal_man_build* _build,
    uint32_t                            _node
)
{
    const struct dj_parse_json_node* node = d_internal_man_json(_build->help,
                                                                _node);

    return (node != NULL) ? node->span : d_parse_span_unknown();
}

/**
 * @brief An array's first element, or none.
 *
 * @param[in] _build   the build.
 * @param[in] _object  the object holding the array.
 * @param[in] _name    the array's member.
 * @return its first element, or D_PARSE_JSON_NO_NODE.
 */
static
uint32_t
d_internal_man_first(
    const struct dj_internal_man_build* _build,
    uint32_t                            _object,
    const char*                         _name
)
{
    const struct dj_parse_json_node* array =
        d_internal_man_json(_build->help,
                            d_internal_man_member(_build->help,
                                                  _object,
                                                  _name));

    return ( (array != NULL) &&
             (array->kind == (uint8_t)D_PARSE_JSON_ARRAY) )
           ? array->first
           : D_PARSE_JSON_NO_NODE;
}

/**
 * @brief The element after one.
 *
 * @param[in] _build  the build.
 * @param[in] _node   the element.
 * @return the next, or D_PARSE_JSON_NO_NODE.
 */
static
uint32_t
d_internal_man_next(
    const struct dj_internal_man_build* _build,
    uint32_t                            _node
)
{
    return d_internal_man_json(_build->help,
                               _node)->next;
}

/**
 * @brief Adds an inline with its text and, for a CODE, its kind.
 *
 * @param[in,out] _build   the build.
 * @param[in]     _parent  the parent.
 * @param[in]     _type    enum dj_parse_man_node.
 * @param[in]     _kind    enum dj_parse_man_kind.
 * @param[in]     _text    the text.
 * @param[in]     _size    its bytes.
 * @param[in]     _span    its span.
 */
static
void
d_internal_man_inline(
    struct dj_internal_man_build* _build,
    uint32_t                      _parent,
    uint8_t                       _type,
    uint8_t                       _kind,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const uint32_t node = d_internal_man_add_text(_build->page,
                                                  _parent,
                                                  _type,
                                                  _text,
                                                  _size,
                                                  _span,
                                                  _build->sink);

    // its kind
    if (node != D_PARSE_MAN_NO_NODE)
    {
        _build->page->nodes[node].kind = _kind;
    }

    return;
}

/**
 * @brief Whether a name is a short flag: a dash and one byte.
 *
 * @param[in] _text  the name.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_short(
    const char* _text,
    uint32_t    _size
)
{
    return ( (_text != NULL)    &&
             (_size == 2u)      &&
             (_text[0] == '-')  &&
             (_text[1] != '-') );
}

/**
 * @brief Adds a synopsis line's short flags that take no value, together
 *        as one optional part, as in -abc.
 *
 * @param[in,out] _build     the build.
 * @param[in]     _line      the synopsis line.
 * @param[in]     _command   the command, in the description.
 * @param[in]     _standard  whether the standard options are shown.
 * @param[in]     _span      where the line comes from.
 */
static
void
d_internal_man_syn_flags(
    struct dj_internal_man_build* _build,
    uint32_t                      _line,
    uint32_t                      _command,
    bool                          _standard,
    struct dj_parse_span          _span
)
{
    struct dj_parse_man_page*  page   = _build->page;
    struct dj_parse_diag_sink* sink   = _build->sink;
    char                       flags[64];  // filled before it is read
    uint32_t                   count  = 1u;
    uint32_t                   at     = d_internal_man_first(_build,
                                                             _command,
                                                             "options");
    uint32_t                   option = D_PARSE_MAN_NO_NODE;

    flags[0] = '-';

    // the short flags with no value, together, first
    while (at != D_PARSE_JSON_NO_NODE)
    {
        const uint32_t names = d_internal_man_first(_build,
                                                    at,
                                                    "names");
        uint32_t       nsize = 0u;
        const char*    name  = d_internal_man_string(_build->help,
                                                     names,
                                                     &nsize);

        if ( (d_internal_man_short(name,
                                   nsize))                             &&
             (d_internal_man_member(_build->help,
                                    at,
                                    "value") == D_PARSE_JSON_NO_NODE)  &&
             (!d_internal_man_member_true(_build->help,
                                          at,
                                          "required"))                 &&
             ( (_standard) ||
               (!d_internal_man_member_true(_build->help,
                                            at,
                                            "standard")) )             &&
             (count < (uint32_t)sizeof(flags)) )
        {
            flags[count] = name[1];
            count       += 1u;
        }

        at = d_internal_man_next(_build,
                                 at);
    }

    // the flags, as one part
    if (count > 1u)
    {
        option = d_internal_man_add_text(page,
                                         _line,
                                         (uint8_t)D_PARSE_MAN_NODE_SYN_OPTION,
                                         flags,
                                         count,
                                         _span,
                                         sink);

        if (option != D_PARSE_MAN_NO_NODE)
        {
            page->nodes[option].flags = (uint16_t)D_PARSE_MAN_FLAG_OPTIONAL;
        }
    }

    return;
}

/**
 * @brief Finds the long name among an option's names, for an option whose
 *        value is optional, which only a long name takes, after its =.
 *
 * @param[in]     _build  the build.
 * @param[in]     _names  the option's names, in the description.
 * @param[in,out] _name   the name; the last long one where there is one.
 * @param[in,out] _size   the name's bytes, with it.
 */
static
void
d_internal_man_long_name(
    struct dj_internal_man_build* _build,
    uint32_t                      _names,
    const char**                  _name,
    uint32_t*                     _size
)
{
    uint32_t other = _names;

    while (other != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    osize = 0u;
        const char* oname = d_internal_man_string(_build->help,
                                                  other,
                                                  &osize);

        if ( (oname != NULL)  &&
             (osize > 2u)     &&
             (oname[1] == '-') )
        {
            *_name = oname;
            *_size = osize;
        }

        other = d_internal_man_next(_build,
                                    other);
    }

    return;
}

/**
 * @brief Adds one option to a synopsis line, by its first name, or by its
 *        long one where its value is optional; none for a short flag with
 *        no value, which the flags' part shows, or a standard option
 *        hidden.
 *
 * @param[in,out] _build     the build.
 * @param[in]     _line      the synopsis line.
 * @param[in]     _option    the option, in the description.
 * @param[in]     _standard  whether the standard options are shown.
 */
static
void
d_internal_man_syn_option(
    struct dj_internal_man_build* _build,
    uint32_t                      _line,
    uint32_t                      _option,
    bool                          _standard
)
{
    struct dj_parse_man_page*  page     = _build->page;
    struct dj_parse_diag_sink* sink     = _build->sink;
    const uint32_t             names    = d_internal_man_first(_build,
                                                               _option,
                                                               "names");
    uint32_t                   nsize    = 0u;
    const char*                name     = d_internal_man_string(_build->help,
                                                                names,
                                                                &nsize);
    uint32_t                   vsize    = 0u;
    const char*                value    =
        d_internal_man_member_string(_build->help,
                                     _option,
                                     "value",
                                     &vsize);
    const bool                 optional =
        d_internal_man_member_true(_build->help,
                                   _option,
                                   "optional");
    const bool                 required =
        d_internal_man_member_true(_build->help,
                                   _option,
                                   "required");
    uint32_t                   option   = D_PARSE_MAN_NO_NODE;

    // shown already, hidden as standard, or no name
    if ( (name == NULL)   ||
         ( (d_internal_man_short(name,
                                 nsize))  &&
           (value == NULL)                &&
           (!required) )  ||
         ( (!_standard) &&
           (d_internal_man_member_true(_build->help,
                                       _option,
                                       "standard")) ) )
    {
        return;
    }

    // the long name takes an optional value
    if (optional)
    {
        d_internal_man_long_name(_build,
                                 names,
                                 &name,
                                 &nsize);
    }

    option = d_internal_man_add_text(page,
                                     _line,
                                     (uint8_t)D_PARSE_MAN_NODE_SYN_OPTION,
                                     name,
                                     nsize,
                                     d_internal_man_span_of(_build,
                                                            _option),
                                     sink);
    (void)d_internal_man_info(page,
                              option,
                              value,
                              vsize,
                              sink);

    // bracketed unless required; a long name's value after its =, as
    // the kit's help and the option lists write it, in brackets where
    // optional; a short name's beside it
    if (option != D_PARSE_MAN_NO_NODE)
    {
        const bool long_name = ( (nsize > 2u) &&
                                 (name[1] == '-') );

        page->nodes[option].flags = (uint16_t)
            ( (required ? 0u : D_PARSE_MAN_FLAG_OPTIONAL) |
              (optional ? D_PARSE_MAN_FLAG_OPTIONAL_VALUE : 0u) |
              ( ( (!optional)  &&
                  (long_name)  &&
                  (vsize != 0u) )
                ? D_PARSE_MAN_FLAG_EQUALS
                : 0u ) );
    }

    return;
}

/**
 * @brief Adds one argument to a synopsis line: in brackets unless it is
 *        required, repeated where it takes more than one.
 *
 * @param[in,out] _build     the build.
 * @param[in]     _line      the synopsis line.
 * @param[in]     _argument  the argument, in the description.
 */
static
void
d_internal_man_syn_argument(
    struct dj_internal_man_build* _build,
    uint32_t                      _line,
    uint32_t                      _argument
)
{
    struct dj_parse_man_page*        page     = _build->page;
    struct dj_parse_diag_sink*       sink     = _build->sink;
    uint32_t                         asize    = 0u;
    const char*                      name     =
        d_internal_man_member_string(_build->help,
                                     _argument,
                                     "name",
                                     &asize);
    const struct dj_parse_json_node* max      =
        d_internal_man_json(_build->help,
                            d_internal_man_member(_build->help,
                                                  _argument,
                                                  "max"));
    uint32_t                         msize    = 0u;
    const char*                      maxtext  =
        (max != NULL) ? d_parse_json_tree_text(&_build->help->json,
                                               d_internal_man_member(
                                                   _build->help,
                                                   _argument,
                                                   "max"),
                                               &msize)
                      : NULL;
    const bool                       repeats  =
        ( (max != NULL) &&
          ( (max->kind == (uint8_t)D_PARSE_JSON_NULL) ||
            ( (max->kind == (uint8_t)D_PARSE_JSON_NUMBER) &&
              ( (msize != 1u) ||
                (maxtext[0] != '1') ) ) ) );
    const uint32_t                   argument =
        d_internal_man_add_text(page,
                                _line,
                                (uint8_t)D_PARSE_MAN_NODE_SYN_ARG,
                                name,
                                asize,
                                d_internal_man_span_of(_build,
                                                       _argument),
                                sink);

    // bracketed unless required; repeated where it takes more than one
    if (argument != D_PARSE_MAN_NO_NODE)
    {
        page->nodes[argument].flags = (uint16_t)
            ( ( (d_internal_man_member_true(_build->help,
                                            _argument,
                                            "required"))
                ? 0u
                : D_PARSE_MAN_FLAG_OPTIONAL ) |
              ( (repeats)
                ? D_PARSE_MAN_FLAG_REPEATS
                : 0u ) );
    }

    return;
}

/**
 * @brief Adds a synopsis line for a command: its path, its options (the
 *        kit's standard ones where asked), short flags with no value
 *        together, then its arguments.
 *
 * @param[in,out] _build     the build.
 * @param[in]     _section   the SYNOPSIS.
 * @param[in]     _command   the command.
 * @param[in]     _standard  whether its standard options are shown.
 */
static
void
d_internal_man_synopsis_line(
    struct dj_internal_man_build* _build,
    uint32_t                      _section,
    uint32_t                      _command,
    bool                          _standard
)
{
    struct dj_parse_man_page*  page = _build->page;
    struct dj_parse_diag_sink* sink = _build->sink;
    const struct dj_parse_span span = d_internal_man_span_of(_build,
                                                             _command);
    const uint32_t             line =
        d_internal_man_add(page,
                           _section,
                           (uint8_t)D_PARSE_MAN_NODE_SYNOPSIS,
                           span,
                           sink);
    uint32_t                   size = 0u;
    const char*                path =
        d_internal_man_member_string(_build->help,
                                     _command,
                                     "path",
                                     &size);
    uint32_t                   at   = d_internal_man_first(_build,
                                                           _command,
                                                           "options");

    (void)d_internal_man_add_text(page,
                                  line,
                                  (uint8_t)D_PARSE_MAN_NODE_SYN_NAME,
                                  path,
                                  size,
                                  span,
                                  sink);

    // the short flags with no value, together, first
    d_internal_man_syn_flags(_build,
                             line,
                             _command,
                             _standard,
                             span);

    // each other option, by its first name, or its long one for an optional
    // value
    while (at != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_syn_option(_build,
                                  line,
                                  at,
                                  _standard);
        at = d_internal_man_next(_build,
                                 at);
    }

    at = d_internal_man_first(_build,
                              _command,
                              "arguments");

    // the arguments
    while (at != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_syn_argument(_build,
                                    line,
                                    at);
        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Adds the synopsis lines of every command below one, depth first.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _section  the SYNOPSIS.
 * @param[in]     _command  the command.
 */
static
void
d_internal_man_synopsis_below(
    struct dj_internal_man_build* _build,
    uint32_t                      _section,
    uint32_t                      _command
)
{
    uint32_t at = d_internal_man_first(_build,
                                       _command,
                                       "commands");

    while (at != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_synopsis_line(_build,
                                     _section,
                                     at,
                                     false);
        d_internal_man_synopsis_below(_build,
                                      _section,
                                      at);
        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Adds one of an option's names to its tag's head: a short name with
 *        the option's value beside it, a long one with its value after =,
 *        in brackets where the value is optional.
 *
 * @param[in,out] _build     the build.
 * @param[in]     _head      the tag's head.
 * @param[in]     _name      the name.
 * @param[in]     _nsize     its bytes.
 * @param[in]     _value     the option's value; NULL for none.
 * @param[in]     _vsize     its bytes.
 * @param[in]     _optional  whether the value is optional.
 * @param[in]     _span      where the option comes from.
 */
static
void
d_internal_man_tag_name(
    struct dj_internal_man_build* _build,
    uint32_t                      _head,
    const char*                   _name,
    uint32_t                      _nsize,
    const char*                   _value,
    uint32_t                      _vsize,
    bool                          _optional,
    struct dj_parse_span          _span
)
{
    // a short name with its value beside it
    if ( (_value != NULL) &&
         (d_internal_man_short(_name,
                               _nsize)) )
    {
        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_OPT,
                              _name,
                              _nsize,
                              _span);
        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_TEXT,
                              0u,
                              " ",
                              1u,
                              _span);
        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_ARG,
                              _value,
                              _vsize,
                              _span);
    }
    else if ( (_value != NULL)  &&
              (_name != NULL)   &&
              (_nsize + _vsize + 3u < 128u) )
    {
        char     joined[128];  // filled before it is read
        uint32_t used = _nsize;

        // a long name with its value after =, in brackets where optional
        memcpy(joined,
               _name,
               (size_t)_nsize);

        if (_optional)
        {
            joined[used] = '[';
            used        += 1u;
        }

        joined[used] = '=';
        used        += 1u;
        memcpy(joined + used,
               _value,
               (size_t)_vsize);
        used += _vsize;

        if (_optional)
        {
            joined[used] = ']';
            used        += 1u;
        }

        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_OPT,
                              joined,
                              used,
                              _span);
    }
    else
    {
        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_OPT,
                              _name,
                              _nsize,
                              _span);
    }

    return;
}

/**
 * @brief Adds an option's tag: each of its names, its value after a long one
 *        or beside a short one; and its summary.
 *
 * @param[in,out] _build   the build.
 * @param[in]     _tags    the tagged list.
 * @param[in]     _option  the option.
 */
static
void
d_internal_man_option_tag(
    struct dj_internal_man_build* _build,
    uint32_t                      _tags,
    uint32_t                      _option
)
{
    struct dj_parse_man_page*  page     = _build->page;
    struct dj_parse_diag_sink* sink     = _build->sink;
    const struct dj_parse_span span     = d_internal_man_span_of(_build,
                                                                 _option);
    const uint32_t             tag      = d_internal_man_add(
                                              page,
                                              _tags,
                                              (uint8_t)D_PARSE_MAN_NODE_TAG,
                                              span,
                                              sink);
    const uint32_t             head     = d_internal_man_add(
                                              page,
                                              tag,
                                              (uint8_t)D_PARSE_MAN_NODE_HEAD,
                                              span,
                                              sink);
    uint32_t                   vsize    = 0u;
    const char*                value    = d_internal_man_member_string(
                                              _build->help,
                                              _option,
                                              "value",
                                              &vsize);
    const bool                 optional = d_internal_man_member_true(
                                              _build->help,
                                              _option,
                                              "optional");
    uint32_t                   at       = d_internal_man_first(_build,
                                                               _option,
                                                               "names");
    uint32_t                   ssize    = 0u;
    const char*                summary  = d_internal_man_member_string(
                                              _build->help,
                                              _option,
                                              "summary",
                                              &ssize);
    bool                       first    = true;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    nsize = 0u;
        const char* name  = d_internal_man_string(_build->help,
                                                  at,
                                                  &nsize);

        // a comma between names
        if (!first)
        {
            d_internal_man_inline(_build,
                                  head,
                                  (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                  0u,
                                  ", ",
                                  2u,
                                  span);
        }

        first = false;
        d_internal_man_tag_name(_build,
                                head,
                                name,
                                nsize,
                                value,
                                vsize,
                                optional,
                                span);

        at = d_internal_man_next(_build,
                                 at);
    }

    // its summary
    if (summary != NULL)
    {
        (void)d_internal_man_with_text(_build,
                                       tag,
                                       (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                       summary,
                                       ssize,
                                       span);
    }

    return;
}

/**
 * @brief Adds a command's options but the kit's standard ones, as a tagged
 *        list, after a line saying what follows where asked.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _parent   where the list goes.
 * @param[in]     _command  the command.
 * @param[in]     _lead     the line before it; NULL for none.
 */
static
void
d_internal_man_option_list(
    struct dj_internal_man_build* _build,
    uint32_t                      _parent,
    uint32_t                      _command,
    const char*                   _lead
)
{
    uint32_t at   = d_internal_man_first(_build,
                                         _command,
                                         "options");
    uint32_t tags = D_PARSE_MAN_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        // the standard options are djinterp-cli(7)'s to describe
        if (!d_internal_man_member_true(_build->help,
                                        at,
                                        "standard"))
        {
            // the list, and its lead, with its first entry
            if (tags == D_PARSE_MAN_NO_NODE)
            {
                if (_lead != NULL)
                {
                    (void)d_internal_man_with_text(
                              _build,
                              _parent,
                              (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                              _lead,
                              (uint32_t)strlen(_lead),
                              d_parse_span_unknown());
                }

                tags = d_internal_man_add(_build->page,
                                          _parent,
                                          (uint8_t)D_PARSE_MAN_NODE_TAGS,
                                          d_parse_span_unknown(),
                                          _build->sink);
            }

            d_internal_man_option_tag(_build,
                                      tags,
                                      at);
        }

        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Adds a command's arguments to its tag's head, each in brackets
 *        where it is not required.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _head     the tag's head.
 * @param[in]     _command  the command, in the description.
 * @param[in]     _span     where the command comes from.
 */
static
void
d_internal_man_command_arguments(
    struct dj_internal_man_build* _build,
    uint32_t                      _head,
    uint32_t                      _command,
    struct dj_parse_span          _span
)
{
    uint32_t argument = d_internal_man_first(_build,
                                             _command,
                                             "arguments");

    while (argument != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    asize    = 0u;
        const char* aname    = d_internal_man_member_string(_build->help,
                                                            argument,
                                                            "name",
                                                            &asize);
        const bool  required = d_internal_man_member_true(_build->help,
                                                          argument,
                                                          "required");

        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_TEXT,
                              0u,
                              required ? " " : " [",
                              required ? 1u : 2u,
                              _span);
        d_internal_man_inline(_build,
                              _head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_ARG,
                              aname,
                              asize,
                              _span);

        if (!required)
        {
            d_internal_man_inline(_build,
                                  _head,
                                  (uint8_t)D_PARSE_MAN_NODE_TEXT,
                                  0u,
                                  "]",
                                  1u,
                                  _span);
        }

        argument = d_internal_man_next(_build,
                                       argument);
    }

    return;
}

/**
 * @brief Adds one command to the list of commands: its name and arguments
 *        as the tag's head, its summary, then its own options.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _tags     the list.
 * @param[in]     _command  the command, in the description.
 */
static
void
d_internal_man_command_tag(
    struct dj_internal_man_build* _build,
    uint32_t                      _tags,
    uint32_t                      _command
)
{
    struct dj_parse_man_page*  page    = _build->page;
    const struct dj_parse_span span    = d_internal_man_span_of(_build,
                                                                _command);
    const uint32_t             tag     =
        d_internal_man_add(page,
                           _tags,
                           (uint8_t)D_PARSE_MAN_NODE_TAG,
                           span,
                           _build->sink);
    const uint32_t             head    =
        d_internal_man_add(page,
                           tag,
                           (uint8_t)D_PARSE_MAN_NODE_HEAD,
                           span,
                           _build->sink);
    uint32_t                   nsize   = 0u;
    const char*                name    =
        d_internal_man_member_string(_build->help,
                                     _command,
                                     "name",
                                     &nsize);
    uint32_t                   ssize   = 0u;
    const char*                summary =
        d_internal_man_member_string(_build->help,
                                     _command,
                                     "summary",
                                     &ssize);

    d_internal_man_inline(_build,
                          head,
                          (uint8_t)D_PARSE_MAN_NODE_CODE,
                          (uint8_t)D_PARSE_MAN_KIND_CMD,
                          name,
                          nsize,
                          span);

    // its arguments, bracketed where not required
    d_internal_man_command_arguments(_build,
                                     head,
                                     _command,
                                     span);

    // its summary, then its own options
    if (summary != NULL)
    {
        (void)d_internal_man_with_text(_build,
                                       tag,
                                       (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                       summary,
                                       ssize,
                                       span);
    }

    d_internal_man_option_list(_build,
                               tag,
                               _command,
                               NULL);

    return;
}

/**
 * @brief Adds a command's commands as a tagged list: each one's name and
 *        arguments, its summary and its own options.
 *
 * @param[in,out] _build    the build.
 * @param[in]     _parent   where the list goes.
 * @param[in]     _command  the command.
 */
static
void
d_internal_man_command_list(
    struct dj_internal_man_build* _build,
    uint32_t                      _parent,
    uint32_t                      _command
)
{
    struct dj_parse_man_page* page = _build->page;
    uint32_t                  at   = d_internal_man_first(_build,
                                                          _command,
                                                          "commands");
    uint32_t                  tags = D_PARSE_MAN_NO_NODE;

    // no commands, no list
    if (at == D_PARSE_JSON_NO_NODE)
    {
        return;
    }

    (void)d_internal_man_with_text(_build,
                                   _parent,
                                   (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                   "The commands are as follows:",
                                   28u,
                                   d_parse_span_unknown());
    tags = d_internal_man_add(page,
                              _parent,
                              (uint8_t)D_PARSE_MAN_NODE_TAGS,
                              d_parse_span_unknown(),
                              _build->sink);

    while (at != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_command_tag(_build,
                                   tags,
                                   at);
        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Adds the description's variables to ENVIRONMENT, as a tagged list.
 *
 * @param[in,out] _build  the build.
 */
static
void
d_internal_man_environment(
    struct dj_internal_man_build* _build
)
{
    const struct dj_parse_json_node* variables =
        d_internal_man_json(_build->help,
                            _build->help->variables);
    uint32_t                         at        = (variables != NULL)
                                                 ? variables->first
                                                 : D_PARSE_JSON_NO_NODE;
    uint32_t                         section   = D_PARSE_MAN_NO_NODE;
    uint32_t                         tags      = D_PARSE_MAN_NO_NODE;

    // none to list
    if (at == D_PARSE_JSON_NO_NODE)
    {
        return;
    }

    section = d_internal_man_section(_build,
                                     "ENVIRONMENT",
                                     11u,
                                     NULL,
                                     0u,
                                     d_parse_span_unknown());
    tags    = d_internal_man_add(_build->page,
                                 section,
                                 (uint8_t)D_PARSE_MAN_NODE_TAGS,
                                 d_parse_span_unknown(),
                                 _build->sink);

    while (at != D_PARSE_JSON_NO_NODE)
    {
        const struct dj_parse_span span    = d_internal_man_span_of(_build,
                                                                    at);
        const uint32_t             tag     =
            d_internal_man_add(_build->page,
                               tags,
                               (uint8_t)D_PARSE_MAN_NODE_TAG,
                               span,
                               _build->sink);
        const uint32_t             head    =
            d_internal_man_add(_build->page,
                               tag,
                               (uint8_t)D_PARSE_MAN_NODE_HEAD,
                               span,
                               _build->sink);
        uint32_t                   nsize   = 0u;
        const char*                name    =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "name",
                                         &nsize);
        uint32_t                   ssize   = 0u;
        const char*                summary =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "summary",
                                         &ssize);

        d_internal_man_inline(_build,
                              head,
                              (uint8_t)D_PARSE_MAN_NODE_CODE,
                              (uint8_t)D_PARSE_MAN_KIND_ENV,
                              name,
                              nsize,
                              span);

        // what it does
        if (summary != NULL)
        {
            (void)d_internal_man_with_text(_build,
                                           tag,
                                           (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                           summary,
                                           ssize,
                                           span);
        }

        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Adds EXIT STATUS from the description, where the prose has none.
 *
 * @param[in,out] _build  the build.
 */
static
void
d_internal_man_exit_status(
    struct dj_internal_man_build* _build
)
{
    struct dj_parse_man_page*        page     = _build->page;
    const struct dj_parse_json_node* statuses =
        d_internal_man_json(_build->help,
                            _build->help->exit_statuses);
    uint32_t                         at       = page->nodes[page->root].first;
    uint32_t                         section  = D_PARSE_MAN_NO_NODE;
    uint32_t                         tags     = D_PARSE_MAN_NO_NODE;

    // the prose's says it
    while (at != D_PARSE_MAN_NO_NODE)
    {
        if ( (page->nodes[at].size == 11u) &&
             (memcmp(page->text + page->nodes[at].text,
                     "EXIT STATUS",
                     11u) == 0) )
        {
            return;
        }

        at = page->nodes[at].next;
    }

    // none to list
    if ( (statuses == NULL) ||
         (statuses->first == D_PARSE_JSON_NO_NODE) )
    {
        return;
    }

    section = d_internal_man_section(_build,
                                     "EXIT STATUS",
                                     11u,
                                     NULL,
                                     0u,
                                     d_parse_span_unknown());
    tags    = d_internal_man_add(page,
                                 section,
                                 (uint8_t)D_PARSE_MAN_NODE_TAGS,
                                 d_parse_span_unknown(),
                                 _build->sink);
    at      = statuses->first;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        const struct dj_parse_span span    = d_internal_man_span_of(_build,
                                                                    at);
        const uint32_t             status  =
            d_internal_man_member(_build->help,
                                  at,
                                  "status");
        uint32_t                   ssize   = 0u;
        const char*                number  =
            (status != D_PARSE_JSON_NO_NODE)
            ? d_parse_json_tree_text(&_build->help->json,
                                     status,
                                     &ssize)
            : NULL;
        uint32_t                   msize   = 0u;
        const char*                meaning =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "meaning",
                                         &msize);
        const uint32_t             tag     =
            d_internal_man_add(page,
                               tags,
                               (uint8_t)D_PARSE_MAN_NODE_TAG,
                               span,
                               _build->sink);

        (void)d_internal_man_with_text(_build,
                                       tag,
                                       (uint8_t)D_PARSE_MAN_NODE_HEAD,
                                       number,
                                       ssize,
                                       span);

        // what it means
        if (meaning != NULL)
        {
            (void)d_internal_man_with_text(_build,
                                           tag,
                                           (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                                           meaning,
                                           msize,
                                           span);
        }

        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}

/**
 * @brief Whether a node, or one below it, cross-references a page.
 *
 * @param[in] _page  the page.
 * @param[in] _node  the node.
 * @param[in] _name  the page's name.
 * @return true where one does.
 */
static
bool
d_internal_man_refers(
    const struct dj_parse_man_page* _page,
    uint32_t                        _node,
    const char*                     _name
)
{
    const struct dj_parse_man_page_node* node = &_page->nodes[_node];
    uint32_t                             at   = node->first;

    // this one
    if ( (node->type == (uint8_t)D_PARSE_MAN_NODE_XREF) &&
         (strcmp(_page->text + node->text,
                 _name) == 0) )
    {
        return true;
    }

    // or one below
    while (at != D_PARSE_MAN_NO_NODE)
    {
        if (d_internal_man_refers(_page,
                                  at,
                                  _name))
        {
            return true;
        }

        at = _page->nodes[at].next;
    }

    return false;
}

/**
 * @brief Adds djinterp-cli(7) to SEE ALSO, where the command has the kit's
 *        standard options and the page does not refer to it there already.
 *
 * @param[in,out] _build  the build.
 */
static
void
d_internal_man_see_also(
    struct dj_internal_man_build* _build
)
{
    uint32_t at       = d_internal_man_first(_build,
                                             _build->command,
                                             "options");
    bool     standard = false;
    uint32_t section  = D_PARSE_MAN_NO_NODE;
    uint32_t para     = D_PARSE_MAN_NO_NODE;
    uint32_t xref     = D_PARSE_MAN_NO_NODE;

    // a standard option
    while ( (at != D_PARSE_JSON_NO_NODE) &&
            (!standard) )
    {
        standard = d_internal_man_member_true(_build->help,
                                              at,
                                              "standard");
        at       = d_internal_man_next(_build,
                                       at);
    }

    // none, or the reference there already
    if (!standard)
    {
        return;
    }

    section = d_internal_man_section(_build,
                                     "SEE ALSO",
                                     8u,
                                     NULL,
                                     0u,
                                     d_parse_span_unknown());

    if ( (section == D_PARSE_MAN_NO_NODE) ||
         (d_internal_man_refers(_build->page,
                                section,
                                "djinterp-cli")) )
    {
        return;
    }

    para = d_internal_man_add(_build->page,
                              section,
                              (uint8_t)D_PARSE_MAN_NODE_PARAGRAPH,
                              d_parse_span_unknown(),
                              _build->sink);
    xref = d_internal_man_add_text(_build->page,
                                   para,
                                   (uint8_t)D_PARSE_MAN_NODE_XREF,
                                   "djinterp-cli",
                                   12u,
                                   d_parse_span_unknown(),
                                   _build->sink);
    (void)d_internal_man_info(_build->page,
                              xref,
                              "7",
                              1u,
                              _build->sink);

    return;
}

/**
 * @brief Adds the description's own sections, each after the one it names.
 *
 * @param[in,out] _build  the build.
 */
static
void
d_internal_man_own_sections(
    struct dj_internal_man_build* _build
)
{
    const struct dj_parse_json_node* sections =
        d_internal_man_json(_build->help,
                            _build->help->sections);
    uint32_t                         at       = (sections != NULL)
                                                ? sections->first
                                                : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t         tsize   = 0u;
        const char*      title   =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "title",
                                         &tsize);
        uint32_t         asize   = 0u;
        const char*      after   =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "after",
                                         &asize);
        uint32_t         xsize   = 0u;
        const char*      text    =
            d_internal_man_member_string(_build->help,
                                         at,
                                         "text",
                                         &xsize);
        struct dj_source source  = { 0 };
        uint32_t         section = D_PARSE_MAN_NO_NODE;

        // a section needs its title and its text
        if ( (title == NULL) ||
             (text == NULL) )
        {
            d_internal_man_report(_build->page,
                                  _build->sink,
                                  (int)D_PARSE_SEVERITY_ERROR,
                                  (uint16_t)D_PARSE_MAN_DIAG_SHAPE,
                                  d_internal_man_span_of(_build,
                                                         at),
                                  NULL,
                                  0u);
            at = d_internal_man_next(_build,
                                     at);

            continue;
        }

        section = d_internal_man_section(_build,
                                         title,
                                         tsize,
                                         after,
                                         asize,
                                         d_internal_man_span_of(_build,
                                                                at));
        d_source_init(&source,
                      text,
                      (size_t)xsize,
                      "section");
        (void)d_internal_man_prose(_build,
                                   &source,
                                   section,
                                   "section");
        at = d_internal_man_next(_build,
                                 at);
    }

    return;
}


//==============================================================================
// 4.  THE PAGE
//==============================================================================

/**
 * @brief Sets the page's date, as the options give it, and its operating
 *        system line, as they give it or else the program and its version,
 *        as much of each as fits.
 *
 * @param[in,out] _build  the build.
 */
static
void
d_internal_man_date_os(
    struct dj_internal_man_build* _build
)
{
    struct dj_parse_man_page*          page    = _build->page;
    const struct dj_parse_man_options* options = _build->options;
    char                               os[128];  // filled before it is read
    uint32_t                           osize   = 0u;

    // the date, as given
    if (options->date != NULL)
    {
        page->date_size = (uint32_t)strlen(options->date);
        (void)d_internal_man_copy(page,
                                  options->date,
                                  page->date_size,
                                  _build->sink,
                                  &page->date);
    }

    // the operating system line, as given, or the program and its version
    if (options->os != NULL)
    {
        page->os_size = (uint32_t)strlen(options->os);
        (void)d_internal_man_copy(page,
                                  options->os,
                                  page->os_size,
                                  _build->sink,
                                  &page->os);
    }
    else
    {
        uint32_t    nsize   = 0u;
        const char* program = d_internal_man_string(_build->help,
                                                    _build->help->program,
                                                    &nsize);
        uint32_t    vsize   = 0u;
        const char* version = d_internal_man_string(_build->help,
                                                    _build->help->version,
                                                    &vsize);

        // as much of each as fits
        if ( (program != NULL) &&
             (nsize < (uint32_t)sizeof(os)) )
        {
            memcpy(os,
                   program,
                   (size_t)nsize);
            osize = nsize;

            if ( (version != NULL) &&
                 (osize + 1u + vsize <= (uint32_t)sizeof(os)) )
            {
                os[osize] = ' ';
                memcpy(os + osize + 1u,
                       version,
                       (size_t)vsize);
                osize += 1u + vsize;
            }
        }

        page->os_size = osize;
        (void)d_internal_man_copy(page,
                                  os,
                                  osize,
                                  _build->sink,
                                  &page->os);
    }

    return;
}

/**
 * @brief Sets the page's node: its name, the command's path with a dash for
 *        each space; the line NAME gives it, the command's summary; its
 *        section; and the page's date and operating system line.
 *
 * @param[in,out] _build  the build.
 * @return true where the storage held it.
 */
static
bool
d_internal_man_head(
    struct dj_internal_man_build* _build
)
{
    struct dj_parse_man_page*          page    = _build->page;
    const struct dj_parse_man_options* options = _build->options;
    uint32_t                           psize   = 0u;
    const char*                        path    =
        d_internal_man_member_string(_build->help,
                                     _build->command,
                                     "path",
                                     &psize);
    uint32_t                           ssize   = 0u;
    const char*                        summary =
        d_internal_man_member_string(_build->help,
                                     _build->command,
                                     "summary",
                                     &ssize);
    uint32_t                           i       = 0u;
    const uint32_t                     root    =
        d_internal_man_add(page,
                           D_PARSE_MAN_NO_NODE,
                           (uint8_t)D_PARSE_MAN_NODE_PAGE,
                           d_internal_man_span_of(_build,
                                                  _build->command),
                           _build->sink);

    // no path: the program's name
    if (path == NULL)
    {
        path = d_internal_man_string(_build->help,
                                     _build->help->program,
                                     &psize);
    }

    // the storage is full, or no name at all
    if ( (root == D_PARSE_MAN_NO_NODE)  ||
         (path == NULL)                 ||
         (!d_internal_man_text(page,
                               root,
                               path,
                               psize,
                               _build->sink)) )
    {
        return false;
    }

    // a dash for each space of the path
    for (i = 0u; i < psize; ++i)
    {
        if (page->text[page->nodes[root].text + i] == ' ')
        {
            page->text[page->nodes[root].text + i] = '-';
        }
    }

    (void)d_internal_man_info(page,
                              root,
                              summary,
                              ssize,
                              _build->sink);
    page->nodes[root].start = ( (options->section >= 1u) &&
                                (options->section <= 9u) )
                              ? options->section
                              : 1u;

    // the date and the operating system line
    d_internal_man_date_os(_build);

    return (page->failed == 0u);
}

/*
d_parse_man_page_from_help
  The page's node, then the prose, then the description's parts, then the
sections in their order.
*/
bool
d_parse_man_page_from_help(
    struct dj_parse_man_page*          _page,
    const struct dj_parse_man_help*    _help,
    const struct dj_source*            _prose,
    const struct dj_parse_man_options* _options,
    struct dj_parse_diag_sink*         _sink
)
{
    struct dj_parse_man_options  defaults = { 0 };
    struct dj_internal_man_build build    = { 0 };
    uint32_t                     section  = D_PARSE_MAN_NO_NODE;

    // the defaults, where the run gives none
    if (_options == NULL)
    {
        d_parse_man_options_init(&defaults);
        _options = &defaults;
    }

    build.page    = _page;
    build.help    = _help;
    build.options = _options;
    build.sink    = _sink;
    build.command = _help->command;

    // the page's node first
    if (!d_internal_man_head(&build))
    {
        return false;
    }

    // the prose's sections
    if (_prose != NULL)
    {
        (void)d_internal_man_prose(&build,
                                   _prose,
                                   D_PARSE_MAN_NO_NODE,
                                   "prose");
    }

    // the SYNOPSIS: the command's line, then a line for each below it
    section = d_internal_man_section(&build,
                                     "SYNOPSIS",
                                     8u,
                                     NULL,
                                     0u,
                                     d_parse_span_unknown());
    d_internal_man_synopsis_line(&build,
                                 section,
                                 build.command,
                                 true);
    d_internal_man_synopsis_below(&build,
                                  section,
                                  build.command);

    // after DESCRIPTION's prose, the options and the commands
    section = d_internal_man_section(&build,
                                     "DESCRIPTION",
                                     11u,
                                     NULL,
                                     0u,
                                     d_parse_span_unknown());
    d_internal_man_option_list(&build,
                               section,
                               build.command,
                               "The options are as follows:");
    d_internal_man_command_list(&build,
                                section,
                                build.command);

    // then ENVIRONMENT's, EXIT STATUS, SEE ALSO and the description's own
    d_internal_man_environment(&build);
    d_internal_man_exit_status(&build);
    d_internal_man_see_also(&build);
    d_internal_man_own_sections(&build);
    d_internal_man_order(_page);

    return ( (_page->failed == 0u) &&
             (_page->errors == 0u) );
}


#endif  // D_INTERNAL_PARSE_MAN
