/*******************************************************************************
* djinterp [tools]                                                 sheets_same.c
*
* Two sheets held to each other, a rule by a rule (DS100 A of desc's
* decisions): the one written by hand and the one dsheet makes of sentences.
*   In the made sheet a line "#= MESSAGE" above a rule names the rule of the
* other that it says, by its violation. Each file is read into one tree, both
* sheets are evaluated on it through the engine's own d_property_evaluate, and
* the two rules must report the same places. A made rule with no such line is
* one the other sheet does not have, and is held to nothing.
*   It names each rule that differs, with the first place only one of the two
* reports; each "#=" that names no rule; and each violation of the sheet
* written by hand that no sentence says.
*
*   usage:  sheets_same HAND MADE FILE...
*   exit:   0 when each pair reports the same places in every file, and each
*           violation is said; 1 when not; 2 when a sheet does not parse, no
*           file is read, or memory runs out.
*
*
* requires:  C11
* path:      /tests/dawk/sheets_same.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../inc/djinterp/tools/dawk/ext/check/dext_c.h"  // d_ext_c_build
// djinterp
#include "../../inc/djinterp/tools/dawk/ext/check/dext_cpp.h"  // C++'s dext
// std
#include <stdio.h>   // printf, fread
#include <stdlib.h>  // malloc, free, qsort
#include <string.h>  // strcmp, strncmp
// djinterp
#include "../../inc/djinterp/tools/dawk/dfs.h"        // d_fs_path_normalize
#include "../../inc/djinterp/tools/dawk/dline.h"      // d_line_build_text
#include "../../inc/djinterp/tools/dawk/dmatch.h"     // d_match_rule
#include "../../inc/djinterp/tools/dawk/dproperty.h"  // d_property_evaluate
#include "../../inc/djinterp/tools/dawk/dss.h"        // d_dss_parse
#include "../../inc/djinterp/c/filesys/file_open.h"   // streams
#include "../../inc/djinterp/c/text/text_intern.h"    // dj_text_intern


// D_INTERNAL_SAME_PAIRS
//   constant: the most rules the two sheets are held to each other by.
#define D_INTERNAL_SAME_PAIRS 256

// D_INTERNAL_SAME_PLACES
//   constant: the most places one rule may report in one file.
#define D_INTERNAL_SAME_PLACES 65536

// dj_internal_same_pair
//   struct: a rule of each sheet, by its violation, and what they reported.
struct dj_internal_same_pair
{
    char    hand[256];  // the violation of the sheet written by hand
    char    made[512];  // the made one's
    size_t  found;      // how many places both reported
    size_t  files;      // in how many files they differ
};

// dj_internal_same_places
//   struct: the places one rule reports in a file, a line and a column each,
// the line in the upper half.
struct dj_internal_same_places
{
    uint64_t*  places;
    size_t     count;
    size_t     room;
};

/**
 * @brief Reads a file whole.
 *
 * @param[in]  _path    the file.
 * @param[out] _length  receives the count of bytes read, when it is read.
 * @return the bytes, NUL-terminated, for the caller to free; NULL when the
 *         file does not open or there is no room for it.
 */
static
char*
d_internal_same_read(
    const char* _path,
    size_t*     _length
)
{
    FILE* const handle = d_file_open_stream(_path,
                                            "rb");

    // a file that does not open
    if (!handle)
    {
        return NULL;
    }

    (void)fseek(handle,
                0,
                SEEK_END);

    const long size = ftell(handle);

    (void)fseek(handle,
                0,
                SEEK_SET);

    char* const text = malloc((size_t)((size > 0) ? size : 0) + 1u);

    // room for it: read whole
    if (text)
    {
        *_length       = fread(text,
                               1u,
                               (size_t)((size > 0) ? size : 0),
                               handle);
        text[*_length] = '\0';
    }

    (void)d_file_close_stream(handle);

    return text;
}

/**
 * @brief Orders two places for qsort: by line, then column.
 *
 * @param[in] _a  the first place.
 * @param[in] _b  the second.
 * @return less than, equal to or greater than zero as `_a` comes before, with
 *         or after `_b`.
 */
static
int
d_internal_same_order(
    const void* _a,
    const void* _b
)
{
    const uint64_t a = *(const uint64_t*)_a;
    const uint64_t b = *(const uint64_t*)_b;

    return (a > b) - (a < b);
}

/**
 * @brief Keeps a place a rule reports.
 *
 * @param[in,out] _places  the rule's places.
 * @param[in]     _place   the place.
 * @return true, or false for no room.
 */
static
bool
d_internal_same_keep(
    struct dj_internal_same_places* _places,
    uint64_t                        _place
)
{
    // no room left: twice as much, to the most there may be
    if (_places->count == _places->room)
    {
        const size_t    room  = _places->room ? 2u * _places->room : 64u;
        uint64_t* const grown = (room <= D_INTERNAL_SAME_PLACES)
            ? realloc(_places->places,
                      room * sizeof(*grown))
            : NULL;

        // none to be had
        if (!grown)
        {
            return false;
        }

        _places->places = grown;
        _places->room   = room;
    }

    _places->places[_places->count++] = _place;

    return true;
}

/**
 * @brief Puts a rule's places in order, each once.
 *
 * @param[in,out] _places  the rule's places.
 */
static
void
d_internal_same_once(
    struct dj_internal_same_places* _places
)
{
    size_t kept = 0u;

    // none to order
    if (_places->count == 0u)
    {
        return;
    }

    qsort(_places->places,
          _places->count,
          sizeof(*_places->places),
          d_internal_same_order);

    // each that is not the one before it
    for (size_t at = 0u; at < _places->count; ++at)
    {
        if ( (kept == 0u) ||
             (_places->places[kept - 1u] != _places->places[at]) )
        {
            _places->places[kept++] = _places->places[at];
        }
    }

    _places->count = kept;

    return;
}

/**
 * @brief Reads a sheet, and binds it to the symbols the trees are made with.
 *
 * @param[in]     _path     the sheet.
 * @param[in,out] _symbols  the symbols.
 * @param[out]    _text     its text, which the caller frees after it.
 * @return the sheet, or NULL, said, for one that does not parse.
 */
static
struct dj_dss_sheet*
d_internal_same_sheet(
    const char*            _path,
    struct dj_text_intern* _symbols,
    char**                 _text
)
{
    size_t               length   = 0u;
    struct dj_dss_error  error    = {0};
    uint32_t             bad_line = 0u;
    const char*          bad_name = NULL;
    const char*          bad_why  = NULL;

    *_text = d_internal_same_read(_path,
                                  &length);

    struct dj_dss_sheet* const sheet = *_text ? d_dss_parse(*_text,
                                                            length,
                                                            &error)
                                              : NULL;

    // one that does not parse, or says a property nobody registered
    if ( (!sheet)                     ||
         (!d_dss_bind(sheet,
                      _symbols))      ||
         (!d_schema_validate(d_property_schema(),
                             sheet,
                             &bad_line,
                             &bad_name,
                             &bad_why)) )
    {
        (void)fprintf(stderr,
                      "sheets_same: %s did not parse\n",
                      _path);
        d_dss_free(sheet);

        return NULL;
    }

    return sheet;
}

/**
 * @brief A quoted text's own characters: a backslash before a quote or a
 *        backslash is none of them.
 *
 * @param[in]  _from      the text, after its first quote.
 * @param[out] _out       its characters, to its last quote.
 * @param[in]  _capacity  _out's size in bytes.
 */
static
void
d_internal_same_unquoted(
    const char* _from,
    char*       _out,
    size_t      _capacity
)
{
    size_t size = 0u;

    // each character, to the quote that ends it
    while ( (*_from != '"')  &&
            (*_from != '\0') &&
            (size + 1u < _capacity) )
    {
        _from        += ( (*_from == '\\') &&
                          (_from[1] != '\0') );
        _out[size++]  = *_from++;
    }

    _out[size] = '\0';

    return;
}

/**
 * @brief The pairs a made sheet names: each "#= MESSAGE", and the violation of
 *        the rule after it.
 *
 * @param[in]  _text   the made sheet's text.
 * @param[out] _pairs  the pairs, D_INTERNAL_SAME_PAIRS of them.
 * @return how many.
 */
static
size_t
d_internal_same_pairs(
    const char*                   _text,
    struct dj_internal_same_pair* _pairs
)
{
    static const char says[]  = "violation: \"";
    size_t            count   = 0u;
    bool              waiting = false;

    // each line
    while ( (_text) &&
            (*_text != '\0') )
    {
        const char* const end  = strchr(_text,
                                        '\n');
        const char* const at   = strstr(_text,
                                        says);
        const size_t      size = end ? (size_t)(end - _text)
                                     : strlen(_text);

        // a rule of the other sheet, named
        if ( (strncmp(_text,
                      "#= ",
                      3u) == 0) &&
             (count < D_INTERNAL_SAME_PAIRS) )
        {
            memset(&_pairs[count],
                   0,
                   sizeof(*_pairs));
            (void)snprintf(_pairs[count].hand,
                           sizeof(_pairs[count].hand),
                           "%.*s",
                           (int)(size - 3u),
                           _text + 3);
            waiting = true;
        }

        // the violation of the rule that says it
        if ( (waiting) &&
             (at)      &&
             (at < _text + size) )
        {
            d_internal_same_unquoted(at + sizeof(says) - 1u,
                                     _pairs[count].made,
                                     sizeof(_pairs[count].made));
            ++count;
            waiting = false;
        }

        _text = end ? end + 1 : NULL;
    }

    return count;
}

/**
 * @brief The pair a violation is of.
 *
 * @param[in] _pairs    the pairs.
 * @param[in] _count    how many.
 * @param[in] _message  the violation.
 * @param[in] _made     whether it is the made sheet's.
 * @return its index, or _count for one of none.
 */
static
size_t
d_internal_same_pair_of(
    const struct dj_internal_same_pair* _pairs,
    size_t                              _count,
    const char*                         _message,
    bool                                _made
)
{
    size_t at = 0u;

    // each before it
    while ( (at < _count) &&
            (strcmp(_made ? _pairs[at].made : _pairs[at].hand,
                    _message) != 0) )
    {
        ++at;
    }

    return at;
}

/**
 * @brief A rule's violation: its text, where the rule declares one.
 *
 * @param[in]  _sheet  the sheet.
 * @param[in]  _rule   the rule.
 * @param[out] _which  the declaration.
 * @return the text, or NULL for a rule with none.
 */
static
const char*
d_internal_same_violation(
    const struct dj_dss_sheet*        _sheet,
    const struct dj_dss_rule*         _rule,
    const struct dj_dss_declaration** _which
)
{
    // each of its declarations
    for (uint32_t at = 0u; at < _rule->declaration_count; ++at)
    {
        const struct dj_dss_declaration* const declaration =
            d_dss_declaration_at(_sheet,
                                 _rule->first_declaration + at);
        const struct dj_dss_value* const       value       =
            d_dss_value_at(_sheet,
                           declaration->first_value);

        // the violation, a text
        if ( (strcmp(d_dss_text(_sheet,
                                declaration->property),
                     "violation") == 0) &&
             (value)                    &&
             (value->text != D_DSS_NO_INDEX) )
        {
            *_which = declaration;

            return d_dss_text(_sheet,
                              value->text);
        }
    }

    return NULL;
}

/**
 * @brief The places each pair's rule of a sheet reports in a tree.
 *
 * @param[in]     _sheet   the sheet.
 * @param[in]     _tree    the tree.
 * @param[in]     _pairs   the pairs.
 * @param[in]     _count   how many.
 * @param[in]     _made    whether the sheet is the made one.
 * @param[in,out] _places  each pair's places, none yet.
 * @return true, or false where there was no room for one.
 */
static
bool
d_internal_same_places_in(
    const struct dj_dss_sheet*          _sheet,
    struct dj_node_tree*                _tree,
    const struct dj_internal_same_pair* _pairs,
    size_t                              _count,
    bool                                _made,
    struct dj_internal_same_places*     _places
)
{
    const uint32_t nodes = (uint32_t)d_node_count(_tree);
    const size_t   rules = d_dss_rule_count(_sheet);
    bool           kept  = true;

    // each rule with a violation of a pair's
    for (size_t at = 0u; at < rules; ++at)
    {
        const struct dj_dss_rule* const   rule        =
            d_dss_rule_at(_sheet,
                          (uint32_t)at);
        const struct dj_dss_declaration*  declaration = NULL;
        const char* const                 message     =
            d_internal_same_violation(_sheet,
                                      rule,
                                      &declaration);
        const size_t                      pair        =
            message ? d_internal_same_pair_of(_pairs,
                                              _count,
                                              message,
                                              _made)
                    : _count;

        // each node it matches, and fails
        for (uint32_t node = 0u;
             ( (pair < _count) &&
               (node < nodes) );
             ++node)
        {
            bool evaluated = false;

            // not one of its findings
            if ( (!d_match_rule(_sheet,
                                _tree,
                                node,
                                rule))                 ||
                 (d_property_evaluate(_sheet,
                                      _tree,
                                      node,
                                      declaration,
                                      &evaluated))     ||
                 (!evaluated) )
            {
                continue;
            }

            const struct dj_node* const found = d_node_at(_tree,
                                                          node);

            kept &= d_internal_same_keep(&_places[pair],
                                         ((uint64_t)found->line << 32) |
                                             found->start_column);
        }
    }

    // in order, each once
    for (size_t pair = 0u; pair < _count; ++pair)
    {
        d_internal_same_once(&_places[pair]);
    }

    return kept;
}

/**
 * @brief Holds each pair's two rules to the same places in a file, and names
 *        those that differ.
 *
 * @param[in]     _path   the file.
 * @param[in,out] _pairs  the pairs: what they found is counted.
 * @param[in]     _count  how many.
 * @param[in]     _hand   the places of the sheet written by hand, by pair.
 * @param[in]     _made   the made sheet's.
 */
static
void
d_internal_same_compare(
    const char*                           _path,
    struct dj_internal_same_pair*         _pairs,
    size_t                                _count,
    const struct dj_internal_same_places* _hand,
    const struct dj_internal_same_places* _made
)
{
    // each pair
    for (size_t pair = 0u; pair < _count; ++pair)
    {
        const struct dj_internal_same_places* const hand = &_hand[pair];
        const struct dj_internal_same_places* const made = &_made[pair];
        size_t                                      at   = 0u;

        // the first place where they part
        while ( (at < hand->count) &&
                (at < made->count) &&
                (hand->places[at] == made->places[at]) )
        {
            ++at;
        }

        _pairs[pair].found += at;

        // none: the same
        if ( (at == hand->count) &&
             (at == made->count) )
        {
            continue;
        }

        const bool     mine  = ( (at < hand->count) &&
                                 ( (at == made->count) ||
                                   (hand->places[at] < made->places[at]) ) );
        const uint64_t place = mine ? hand->places[at] : made->places[at];

        ++_pairs[pair].files;
        (void)printf("%s:%u:%u: only the %s sheet: %s\n",
                     _path,
                     (unsigned)(place >> 32),
                     (unsigned)(place & 0xFFFFFFFFu),
                     mine ? "hand-written" : "made",
                     mine ? _pairs[pair].hand : _pairs[pair].made);
    }

    return;
}

/**
 * @brief A file read into a tree, and both sheets' rules held to each other
 *        over it.
 *
 * @param[in]     _path     the file.
 * @param[in,out] _symbols  the symbols the sheets are bound to.
 * @param[in]     _hand     the sheet written by hand.
 * @param[in]     _made     the made one.
 * @param[in,out] _pairs    the pairs.
 * @param[in]     _count    how many.
 * @return true, or false for a file that is not read, or no memory.
 */
static
bool
d_internal_same_file(
    const char*                   _path,
    struct dj_text_intern*        _symbols,
    const struct dj_dss_sheet*    _hand,
    const struct dj_dss_sheet*    _made,
    struct dj_internal_same_pair* _pairs,
    size_t                        _count
)
{
    static struct dj_internal_same_places places[2][D_INTERNAL_SAME_PAIRS];
    size_t                                length = 0u;
    char* const                           text   = d_internal_same_read(
        _path,
        &length);

    // a file that does not open
    if (!text)
    {
        return false;
    }

    struct dj_source source = {0};

    d_source_init(&source,
                  text,
                  length,
                  _path);
    (void)d_source_skip_bom(&source);

    struct dj_token_node_input input = { &source, NULL };
    struct dj_node_tree* const tree = d_node_tree_new_shared(_symbols);
    const uint32_t             file = d_ext_cpp_accepts(_path)
        ? d_ext_cpp_build(tree,
                          D_DSS_NO_INDEX,
                          0,
                          &input,
                          NULL)
        : d_ext_c_build(tree,
                        D_DSS_NO_INDEX,
                        0,
                        &input,
                        NULL);

    // the text layer hangs from the same file node as the source tree
    if (file != D_DSS_NO_INDEX)
    {
        (void)d_line_build_text(tree,
                                file,
                                text,
                                length);
    }

    // each pair's places, none yet
    for (size_t pair = 0u; pair < _count; ++pair)
    {
        places[0][pair].count = 0u;
        places[1][pair].count = 0u;
    }

    const bool kept = ( (d_internal_same_places_in(_hand,
                                                   tree,
                                                   _pairs,
                                                   _count,
                                                   false,
                                                   places[0]))  &&
                        (d_internal_same_places_in(_made,
                                                   tree,
                                                   _pairs,
                                                   _count,
                                                   true,
                                                   places[1])) );

    d_internal_same_compare(_path,
                            _pairs,
                            _count,
                            places[0],
                            places[1]);
    d_node_tree_free(tree);
    free(text);

    return kept;
}

/**
 * @brief Each violation of the sheet written by hand that no pair names, and
 *        each pair that names none, said.
 *
 * @param[in] _hand   the sheet written by hand.
 * @param[in] _pairs  the pairs.
 * @param[in] _count  how many.
 * @return how many there are.
 */
static
size_t
d_internal_same_unsaid(
    const struct dj_dss_sheet*          _hand,
    const struct dj_internal_same_pair* _pairs,
    size_t                              _count
)
{
    bool   named[D_INTERNAL_SAME_PAIRS] = { false };
    size_t unsaid                       = 0u;

    // each rule with a violation
    for (size_t at = 0u; at < d_dss_rule_count(_hand); ++at)
    {
        const struct dj_dss_declaration* declaration = NULL;
        const char* const                message     =
            d_internal_same_violation(_hand,
                                      d_dss_rule_at(_hand,
                                                    (uint32_t)at),
                                      &declaration);
        const size_t                     pair        =
            message ? d_internal_same_pair_of(_pairs,
                                              _count,
                                              message,
                                              false)
                    : _count;

        // one a pair names
        if (pair < _count)
        {
            named[pair] = true;
        }
        else if (message)
        {
            ++unsaid;
            (void)printf("no sentence says: %s\n",
                         message);
        }
    }

    // each pair of no rule
    for (size_t pair = 0u; pair < _count; ++pair)
    {
        if (!named[pair])
        {
            ++unsaid;
            (void)printf("no rule is: %s\n",
                         _pairs[pair].hand);
        }
    }

    return unsaid;
}

/*
main
  Reads both sheets, holds them to each other over each file, and says how many
rules agree and how many places they report.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    static struct dj_internal_same_pair pairs[D_INTERNAL_SAME_PAIRS];

    // the two sheets, and a file at least
    if (_argc < 4)
    {
        (void)fprintf(stderr,
                      "usage: sheets_same HAND MADE FILE...\n");

        return 2;
    }

    // a path is read with `/` between its parts, however it was typed: a
    // selector on a file's path is written so
    for (int arg = 1; arg < _argc; ++arg)
    {
        d_fs_path_normalize(_argv[arg]);
    }

    struct dj_text_intern* const symbols   = d_text_intern_new();
    char*                        text[2]   = { NULL, NULL };
    struct dj_dss_sheet* const   hand      = d_internal_same_sheet(_argv[1],
                                                                   symbols,
                                                                   &text[0]);
    struct dj_dss_sheet* const   made      = d_internal_same_sheet(_argv[2],
                                                                   symbols,
                                                                   &text[1]);

    // a sheet that does not parse
    if ( (!hand) ||
         (!made) )
    {
        return 2;
    }

    const size_t count  = d_internal_same_pairs(text[1],
                                                pairs);
    const size_t unsaid = d_internal_same_unsaid(hand,
                                                 pairs,
                                                 count);
    size_t       unread = 0u;
    size_t       differ = 0u;
    size_t       found  = 0u;

    // each file
    for (int arg = 3; arg < _argc; ++arg)
    {
        unread += !d_internal_same_file(_argv[arg],
                                        symbols,
                                        hand,
                                        made,
                                        pairs,
                                        count);
    }

    // each pair that differs in a file
    for (size_t pair = 0u; pair < count; ++pair)
    {
        differ += (pairs[pair].files != 0u);
        found  += pairs[pair].found;
    }

    (void)printf("%u rules, %u the same over %d files, %u places; %u unsaid, "
                 "%u files not read\n",
                 (unsigned)count,
                 (unsigned)(count - differ),
                 _argc - 3,
                 (unsigned)found,
                 (unsigned)unsaid,
                 (unsigned)unread);
    d_dss_free(hand);
    d_dss_free(made);
    d_text_intern_free(symbols);
    free(text[0]);
    free(text[1]);

    return (unread != 0u) ? 2
           : ( (count == 0u)   ||
               (unsaid != 0u)  ||
               (differ != 0u) ) ? 1 : 0;
}
