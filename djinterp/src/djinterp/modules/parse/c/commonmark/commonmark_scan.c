/*******************************************************************************
* djinterp [parse.commonmark]                                  commonmark_scan.c
*
* The CommonMark reader's scanners: what stands at the start of a text, and
* how many bytes it takes, for the forms the specification defines by their
* characters alone.
*   LINKS. A label, a destination (in angle brackets, or bare with its
* parentheses balanced), a title (in double or single quotes, or in
* parentheses), and the space between them.
*   AUTOLINKS AND RAW HTML. An absolute URI or an email address between angle
* brackets; an open or a closing tag, a comment, a processing instruction, a
* declaration or a CDATA section.
*   HTML BLOCKS. The seven start conditions, at a line's first character that
* is not a space, and the five end conditions a line may meet.
* Every scanner reads only the bytes it is given; none reads a NUL as an end.
*
*
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark_scan.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "./commonmark_internal.h"  // corresponding header
// std
#include <string.h>  // memchr, strlen


//==============================================================================
// 1.  CHARACTER CLASSES
//==============================================================================

/**
 * @brief Whether a byte is an ASCII letter.
 *
 * @param[in] _c  the byte.
 * @return true for A to Z and a to z.
 */
static
bool
d_internal_cm_is_alpha(
    int _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') ) ||
             ( (_c >= 'A') &&
               (_c <= 'Z') ) );
}

/**
 * @brief Whether a byte is an ASCII letter or digit.
 *
 * @param[in] _c  the byte.
 * @return true for A to Z, a to z and 0 to 9.
 */
static
bool
d_internal_cm_is_alnum(
    int _c
)
{
    return ( (d_internal_cm_is_alpha(_c)) ||
             ( (_c >= '0') &&
               (_c <= '9') ) );
}

/**
 * @brief Whether a byte is space as the scanners read it: a space, a tab, a
 *        line ending, a vertical tab or a form feed.
 *
 * @param[in] _c  the byte.
 * @return true where it is.
 */
static
bool
d_internal_cm_is_spacechar(
    int _c
)
{
    return ( (_c == ' ')     ||
             (_c == '\t')    ||
             (_c == '\n')    ||
             (_c == '\r')    ||
             (_c == '\v')    ||
             (_c == '\f') );
}

/**
 * @brief Whether a text begins with a word, ignoring the case of its letters.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _word  the word, in lower case.
 * @return true where it does.
 */
static
bool
d_internal_cm_starts(
    const char* _text,
    uint32_t    _size,
    const char* _word
)
{
    uint32_t n = (uint32_t)strlen(_word);
    int      c = 0;

    // a text shorter than the word
    if (_size < n)
    {
        return false;
    }

    // each letter in either case, everything else as it is
    for (uint32_t i = 0u; i < n; ++i)
    {
        c = (unsigned char)_text[i];

        // an ASCII capital as its small letter
        if ( (c >= 'A') &&
             (c <= 'Z') )
        {
            c += 'a' - 'A';
        }

        // a letter that differs
        if (c != (unsigned char)_word[i])
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Whether a text holds a string, ignoring the case of its letters.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _word  the string, in lower case.
 * @return true where it does.
 */
static
bool
d_internal_cm_contains(
    const char* _text,
    uint32_t    _size,
    const char* _word
)
{
    uint32_t n = (uint32_t)strlen(_word);

    // at each place it could begin
    for (uint32_t i = 0u; i + n <= _size; ++i)
    {
        // the word here
        if (d_internal_cm_starts(_text + i,
                                 _size - i,
                                 _word))
        {
            return true;
        }
    }

    return false;
}


//==============================================================================
// 2.  LINKS
//==============================================================================

/*
d_internal_cm_scan_label
  A label: [, at most 999 characters with no unescaped bracket, ].
*/
uint32_t
d_internal_cm_scan_label(
    const char*                 _text,
    uint32_t                    _size,
    struct dj_internal_cm_text* _label
)
{
    uint32_t i     = 1u;
    uint32_t count = 0u;
    int      c     = 0;

    // no opening bracket
    if ( (_size == 0u) ||
         (_text[0] != '[') )
    {
        return 0u;
    }

    // to the first unescaped bracket
    while (i < _size)
    {
        c = (unsigned char)_text[i];

        // an unescaped bracket ends the label, or makes it none
        if ( (c == '[') ||
             (c == ']') )
        {
            break;
        }

        // an escape takes the character after it
        if ( (c == '\\')      &&
             (i + 1u < _size) &&
             (d_internal_cm_is_ascii_punct((unsigned char)_text[i + 1u])) )
        {
            i     += 1u;
            count += 1u;
        }

        // a character counts at its lead byte
        if (((unsigned char)_text[i] & 0xC0u) != 0x80u)
        {
            count += 1u;
        }

        i += 1u;

        // a label longer than the specification allows
        if (count > D_INTERNAL_CM_LABEL_MAX)
        {
            return 0u;
        }
    }

    // no closing bracket
    if ( (i >= _size) ||
         (_text[i] != ']') )
    {
        return 0u;
    }

    // the label trimmed of its space
    uint32_t begin = 1u;
    uint32_t end   = i;

    // the label's leading whitespace left out
    while ( (begin < end) &&
            (d_internal_cm_is_spacechar((unsigned char)_text[begin])) )
    {
        begin += 1u;
    }

    // and its trailing whitespace
    while ( (end > begin) &&
            (d_internal_cm_is_spacechar((unsigned char)_text[end - 1u])) )
    {
        end -= 1u;
    }

    _label->data = _text + begin;
    _label->size = end - begin;

    return i + 1u;
}

/**
 * @brief A bare destination: no space or control character, its parentheses
 *        balanced, at most 32 deep.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its bytes.
 * @param[out] _url   the destination.
 * @return its bytes; -1 for none.
 */
static
int32_t
d_internal_cm_scan_bare_url(
    const char*                 _text,
    uint32_t                    _size,
    struct dj_internal_cm_text* _url
)
{
    uint32_t i      = 0u;
    uint32_t parens = 0u;
    int      c      = 0;

    // to whitespace, a control, or an unbalanced parenthesis
    while (i < _size)
    {
        c = (unsigned char)_text[i];

        // an escape takes the character after it
        if ( (c == '\\')      &&
             (i + 1u < _size) &&
             (d_internal_cm_is_ascii_punct((unsigned char)_text[i + 1u])) )
        {
            i += 2u;
        }
        else if (c == '(')
        {
            parens += 1u;
            i      += 1u;

            // parentheses nested deeper than the specification allows
            if (parens > D_INTERNAL_CM_PARENS_MAX)
            {
                return -1;
            }
        }
        else if (c == ')')
        {
            // an unbalanced parenthesis ends the destination
            if (parens == 0u)
            {
                break;
            }

            parens -= 1u;
            i      += 1u;
        }
        else if ( (d_internal_cm_is_spacechar(c)) ||
                  (c < 0x20)                      ||
                  (c == 0x7F) )
        {
            // a destination begins with something other than space
            if (i == 0u)
            {
                return -1;
            }

            break;
        }
        else
        {
            i += 1u;
        }
    }

    // a destination the text ends inside, or left unbalanced
    if ( (i >= _size) ||
         (parens != 0u) )
    {
        return -1;
    }

    _url->data = _text;
    _url->size = i;

    return (int32_t)i;
}

/*
d_internal_cm_scan_url
  A destination: <...> with no line ending or unescaped angle bracket, or a
bare one.
*/
int32_t
d_internal_cm_scan_url(
    const char*                 _text,
    uint32_t                    _size,
    struct dj_internal_cm_text* _url
)
{
    uint32_t i = 1u;
    int      c = 0;

    // no opening angle bracket
    if ( (_size == 0u) ||
         (_text[0] != '<') )
    {
        return d_internal_cm_scan_bare_url(_text,
                                           _size,
                                           _url);
    }

    // to the first unescaped >
    while (i < _size)
    {
        c = (unsigned char)_text[i];

        // the closing angle bracket
        if (c == '>')
        {
            _url->data = _text + 1;
            _url->size = i - 1u;

            return (int32_t)(i + 1u);
        }

        // a line ending or an opening angle bracket ends it as none
        if ( (c == '\n') ||
             (c == '\r') ||
             (c == '<') )
        {
            return -1;
        }

        // an escape takes the character after it
        if ( (c == '\\')      &&
             (i + 1u < _size) &&
             (d_internal_cm_is_ascii_punct((unsigned char)_text[i + 1u])) )
        {
            i += 1u;
        }

        i += 1u;
    }

    return -1;
}

/*
d_internal_cm_scan_title
  A title: "...", '...' or (...), an escape standing for its character.
*/
uint32_t
d_internal_cm_scan_title(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i     = 1u;
    int      close = 0;
    int      c     = 0;

    // no text for a title
    if (_size == 0u)
    {
        return 0u;
    }

    // its delimiters
    switch (_text[0])
    {
        case '"':  close = '"';  break;
        case '\'': close = '\''; break;
        case '(':  close = ')';  break;
        default:   return 0u;
    }

    // to the closing quote or parenthesis
    while (i < _size)
    {
        c = (unsigned char)_text[i];

        // the closing character
        if (c == close)
        {
            return i + 1u;
        }

        // a parenthesized title holds no unescaped (
        if ( (close == ')') &&
             (c == '(') )
        {
            return 0u;
        }

        // an escape takes the character after it
        if ( (c == '\\')      &&
             (i + 1u < _size) &&
             (d_internal_cm_is_ascii_punct((unsigned char)_text[i + 1u])) )
        {
            i += 1u;
        }

        i += 1u;
    }

    return 0u;
}

/*
d_internal_cm_scan_spacechars
  Spaces, tabs and line endings.
*/
uint32_t
d_internal_cm_scan_spacechars(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 0u;

    // spaces, tabs and at most one line ending
    while ( (i < _size) &&
            (d_internal_cm_is_spacechar((unsigned char)_text[i])) )
    {
        i += 1u;
    }

    return i;
}


//==============================================================================
// 3.  AUTOLINKS AND RAW HTML
//==============================================================================

/*
d_internal_cm_scan_uri
  A scheme of 2 to 32 characters, :, then no space, control or angle
bracket, then >.
*/
uint32_t
d_internal_cm_scan_uri(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 1u;
    int      c = 0;

    // a scheme begins with a letter
    if ( (_size == 0u) ||
         (!d_internal_cm_is_alpha((unsigned char)_text[0])) )
    {
        return 0u;
    }

    // the scheme
    while ( (i < _size) &&
            ( (d_internal_cm_is_alnum((unsigned char)_text[i])) ||
              (_text[i] == '+')                                 ||
              (_text[i] == '.')                                 ||
              (_text[i] == '-') ) )
    {
        i += 1u;
    }

    // a scheme of 2 to 32 characters, followed by a colon
    if ( (i < 2u)     ||
         (i > 32u)    ||
         (i >= _size) ||
         (_text[i] != ':') )
    {
        return 0u;
    }

    // the rest, to the >
    for (i += 1u; i < _size; ++i)
    {
        c = (unsigned char)_text[i];

        // the closing angle bracket
        if (c == '>')
        {
            return i + 1u;
        }

        // a space, a control or an angle bracket ends it as none
        if ( (c <= 0x20) ||
             (c == '<')  ||
             (c == 0x7F) )
        {
            return 0u;
        }
    }

    return 0u;
}

/**
 * @brief One label of an email address's domain: a letter or digit, then up
 *        to 62 more of them and hyphens, the last not a hyphen.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_domain_label(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 0u;

    // letters, digits, and hyphens not at the start, 63 at most
    while ( (i < _size) &&
            (i < 63u)   &&
            ( (d_internal_cm_is_alnum((unsigned char)_text[i])) ||
              ( (_text[i] == '-') &&
                (i > 0u) ) ) )
    {
        i += 1u;
    }

    // it may not end with a hyphen
    while ( (i > 0u) &&
            (_text[i - 1u] == '-') )
    {
        i -= 1u;
    }

    return i;
}

/*
d_internal_cm_scan_email
  HTML's valid email address, then >.
*/
uint32_t
d_internal_cm_scan_email(
    const char* _text,
    uint32_t    _size
)
{
    static const char dj_internal_cm_email_chars[] =
        ".!#$%&'*+/=?^_`{|}~-";
    uint32_t          i = 0u;
    uint32_t          n = 0u;

    // the local part
    while ( (i < _size) &&
            ( (d_internal_cm_is_alnum((unsigned char)_text[i])) ||
              ( (_text[i] != '\0') &&
                (strchr(dj_internal_cm_email_chars,
                        _text[i]) != NULL) ) ) )
    {
        i += 1u;
    }

    // no local part, or no @ after it
    if ( (i == 0u)    ||
         (i >= _size) ||
         (_text[i] != '@') )
    {
        return 0u;
    }

    // the domain, its labels between dots
    i += 1u;

    // each label of the domain
    for (;;)
    {
        n = d_internal_cm_scan_domain_label(_text + i,
                                            _size - i);

        // an empty label
        if (n == 0u)
        {
            return 0u;
        }

        i += n;

        // the closing angle bracket
        if ( (i < _size) &&
             (_text[i] == '>') )
        {
            return i + 1u;
        }

        // anything but a dot between labels
        if ( (i >= _size) ||
             (_text[i] != '.') )
        {
            return 0u;
        }

        i += 1u;
    }
}

/**
 * @brief A tag's name: an ASCII letter, then letters, digits and hyphens.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_tag_name(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 1u;

    // a tag name begins with a letter
    if ( (_size == 0u) ||
         (!d_internal_cm_is_alpha((unsigned char)_text[0])) )
    {
        return 0u;
    }

    // letters, digits and hyphens
    while ( (i < _size) &&
            ( (d_internal_cm_is_alnum((unsigned char)_text[i])) ||
              (_text[i] == '-') ) )
    {
        i += 1u;
    }

    return i;
}

/**
 * @brief An attribute's value after its =: unquoted, or in single or double
 *        quotes.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_attr_value(
    const char* _text,
    uint32_t    _size
)
{
    const char* end = NULL;
    uint32_t    i   = 0u;

    // no text for a value
    if (_size == 0u)
    {
        return 0u;
    }

    // quoted: to the same quote
    if ( (_text[0] == '"') ||
         (_text[0] == '\'') )
    {
        end = (const char*)memchr(_text + 1,
                                  _text[0],
                                  (size_t)(_size - 1u));

        return (end != NULL) ? (uint32_t)(end - _text) + 1u : 0u;
    }

    // unquoted: no space, no quote, no =, <, > or `
    while ( (i < _size)                                            &&
            (!d_internal_cm_is_spacechar((unsigned char)_text[i])) &&
            (strchr("\"'=<>`",
                    _text[i]) == NULL) )
    {
        i += 1u;
    }

    return i;
}

/**
 * @brief An attribute, after the space before it: its name, and its value
 *        with the = and the space around it, if it has one.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_attribute(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 1u;

    const int c = (_size > 0u) ? (unsigned char)_text[0] : 0;

    // an attribute's name begins with a letter, _ or :
    if ( (!d_internal_cm_is_alpha(c)) &&
         (c != '_')                   &&
         (c != ':') )
    {
        return 0u;
    }

    // letters, digits, and _ . : -
    while ( (i < _size)                                          &&
            ( (d_internal_cm_is_alnum((unsigned char)_text[i])) ||
              (strchr("_.:-",
                      _text[i]) != NULL) )                       &&
            (_text[i] != '\0') )
    {
        i += 1u;
    }

    // a value is optional: space, =, space, then the value
    uint32_t j = i + d_internal_cm_scan_spacechars(_text + i,
                                                   _size - i);

    // no value: the name alone
    if ( (j >= _size) ||
         (_text[j] != '=') )
    {
        return i;
    }

    j += 1u;
    j += d_internal_cm_scan_spacechars(_text + j,
                                       _size - j);
    const uint32_t n = d_internal_cm_scan_attr_value(_text + j,
                                                     _size - j);

    return (n == 0u) ? i : (j + n);
}

/**
 * @brief An open tag after its <: its name, its attributes, space, an
 *        optional /, and >.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_open_tag(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i     = d_internal_cm_scan_tag_name(_text,
                                                 _size);
    uint32_t space = 0u;
    uint32_t n     = 0u;

    // no tag name
    if (i == 0u)
    {
        return 0u;
    }

    // each attribute follows space
    for (;;)
    {
        space = d_internal_cm_scan_spacechars(_text + i,
                                              _size - i);

        // an attribute must follow whitespace
        if (space == 0u)
        {
            break;
        }

        n = d_internal_cm_scan_attribute(_text + i + space,
                                         _size - i - space);

        // no more attributes
        if (n == 0u)
        {
            break;
        }

        i += space + n;
    }

    i += d_internal_cm_scan_spacechars(_text + i,
                                       _size - i);

    // a self-closing tag
    if ( (i < _size) &&
         (_text[i] == '/') )
    {
        i += 1u;
    }

    return ( (i < _size) &&
             (_text[i] == '>') ) ? (i + 1u) : 0u;
}

/**
 * @brief A closing tag after its <: /, its name, space, and >.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_close_tag(
    const char* _text,
    uint32_t    _size
)
{
    // a closing tag begins with a slash
    if ( (_size == 0u) ||
         (_text[0] != '/') )
    {
        return 0u;
    }

    const uint32_t n = d_internal_cm_scan_tag_name(_text + 1,
                                                   _size - 1u);

    // no tag name
    if (n == 0u)
    {
        return 0u;
    }

    uint32_t i = 1u + n;
    i += d_internal_cm_scan_spacechars(_text + i,
                                       _size - i);

    return ( (i < _size) &&
             (_text[i] == '>') ) ? (i + 1u) : 0u;
}

/**
 * @brief Where a string first ends in a text, after a given start.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _from  where to look from.
 * @param[in] _end   the string.
 * @return the bytes through the string's last; 0 where it never stands.
 */
static
uint32_t
d_internal_cm_scan_to(
    const char* _text,
    uint32_t    _size,
    uint32_t    _from,
    const char* _end
)
{
    uint32_t n = (uint32_t)strlen(_end);

    // each place the end could begin
    for (uint32_t i = _from; i + n <= _size; ++i)
    {
        // the end here
        if (memcmp(_text + i,
                   _end,
                   (size_t)n) == 0)
        {
            return i + n;
        }
    }

    return 0u;
}

/**
 * @brief A comment, a processing instruction, a declaration or a CDATA
 *        section, after its <.
 *
 * @param[in] _text  the text after the <.
 * @param[in] _size  its bytes.
 * @return its bytes; 0 for none.
 */
static
uint32_t
d_internal_cm_scan_special(
    const char* _text,
    uint32_t    _size
)
{
    // a comment: <!-->, <!--->, or <!-- to the first -->
    if (d_internal_cm_starts(_text,
                             _size,
                             "!--"))
    {
        // <!-->
        if ( (_size > 3u) &&
             (_text[3] == '>') )
        {
            return 4u;
        }

        // <!--->
        if ( (_size > 4u)      &&
             (_text[3] == '-') &&
             (_text[4] == '>') )
        {
            return 5u;
        }

        return d_internal_cm_scan_to(_text,
                                     _size,
                                     3u,
                                     "-->");
    }

    // a processing instruction: <? to ?>
    if ( (_size > 0u) &&
         (_text[0] == '?') )
    {
        return d_internal_cm_scan_to(_text,
                                     _size,
                                     1u,
                                     "?>");
    }

    // a CDATA section: <![CDATA[ to ]]>
    if ( (_size >= 8u) &&
         (memcmp(_text,
                 "![CDATA[",
                 8u) == 0) )
    {
        return d_internal_cm_scan_to(_text,
                                     _size,
                                     8u,
                                     "]]>");
    }

    // a declaration: <! and a letter, to >
    if ( (_size > 1u)      &&
         (_text[0] == '!') &&
         (d_internal_cm_is_alpha((unsigned char)_text[1])) )
    {
        return d_internal_cm_scan_to(_text,
                                     _size,
                                     2u,
                                     ">");
    }

    return 0u;
}

/*
d_internal_cm_scan_html
  Raw HTML, after its <.
*/
uint32_t
d_internal_cm_scan_html(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t n = d_internal_cm_scan_open_tag(_text,
                                             _size);

    // a closing tag, where it is no opening one
    if (n == 0u)
    {
        n = d_internal_cm_scan_close_tag(_text,
                                         _size);
    }

    // a comment, a processing instruction, a declaration or CDATA
    if (n == 0u)
    {
        n = d_internal_cm_scan_special(_text,
                                       _size);
    }

    return n;
}


//==============================================================================
// 4.  HTML BLOCKS
//==============================================================================

/**
 * @brief Whether a tag's name is one of the sixth start condition's.
 *
 * @param[in] _text  the name.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_cm_is_block_tag(
    const char* _text,
    uint32_t    _size
)
{
    // dj_internal_cm_block_tags
    //   constant: the sixth start condition's names, in lower case.
    static const char* const dj_internal_cm_block_tags[] =
    {
        "address", "article", "aside", "base", "basefont", "blockquote",
        "body", "caption", "center", "col", "colgroup", "dd", "details",
        "dialog", "dir", "div", "dl", "dt", "fieldset", "figcaption",
        "figure", "footer", "form", "frame", "frameset", "h1", "h2", "h3",
        "h4", "h5", "h6", "head", "header", "hr", "html", "iframe", "legend",
        "li", "link", "main", "menu", "menuitem", "nav", "noframes", "ol",
        "optgroup", "option", "p", "param", "search", "section", "summary",
        "table", "tbody", "td", "tfoot", "th", "thead", "title", "tr",
        "track", "ul"
    };

    // each of the specification's block tag names
    for (uint32_t k = 0u;
         k < (uint32_t)(sizeof(dj_internal_cm_block_tags) /
                        sizeof(dj_internal_cm_block_tags[0]));
         ++k)
    {
        // this one, whole
        if ( (strlen(dj_internal_cm_block_tags[k]) == (size_t)_size) &&
             (d_internal_cm_starts(_text,
                                   _size,
                                   dj_internal_cm_block_tags[k])) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a line's rest is only spaces and tabs.
 *
 * @param[in] _text  the rest.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_cm_rest_blank(
    const char* _text,
    uint32_t    _size
)
{
    // each character after the tag
    for (uint32_t i = 0u; i < _size; ++i)
    {
        // anything but a space or a tab
        if ( (_text[i] != ' ') &&
             (_text[i] != '\t') )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief The first start condition: <script, <pre, <style or <textarea, then
 *        space, > or the line's end.
 *
 * @param[in] _text  the line after the <.
 * @param[in] _size  its bytes.
 * @return true where it is met.
 */
static
bool
d_internal_cm_html_start_1(
    const char* _text,
    uint32_t    _size
)
{
    static const char* const dj_internal_cm_raw_tags[] =
    {
        "script", "pre", "style", "textarea"
    };
    uint32_t                 n = 0u;
    int                      c = 0;

    // each of the four raw tags
    for (uint32_t k = 0u; k < 4u; ++k)
    {
        n = (uint32_t)strlen(dj_internal_cm_raw_tags[k]);

        // not this one
        if (!d_internal_cm_starts(_text,
                                  _size,
                                  dj_internal_cm_raw_tags[k]))
        {
            continue;
        }

        c = (n < _size) ? (unsigned char)_text[n] : '\n';

        // the name ends here
        if ( (c == ' ')  ||
             (c == '\t') ||
             (c == '>')  ||
             (c == '\n') ||
             (c == '\r') )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief The sixth start condition: < or </, a block tag's name, then space,
 *        the line's end, > or />.
 *
 * @param[in] _text  the line after the <.
 * @param[in] _size  its bytes.
 * @return true where it is met.
 */
static
bool
d_internal_cm_html_start_6(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = ( (_size > 0u) &&
                   (_text[0] == '/') ) ? 1u : 0u;
    uint32_t n = 0u;

    // the tag name's letters and digits
    while ( (i + n < _size) &&
            (d_internal_cm_is_alnum((unsigned char)_text[i + n])) )
    {
        n += 1u;
    }

    // no name, or none of the block tags
    if ( (n == 0u) ||
         (!d_internal_cm_is_block_tag(_text + i,
                                      n)) )
    {
        return false;
    }

    i += n;
    const int c = (i < _size) ? (unsigned char)_text[i] : '\n';

    return ( (c == ' ')                    ||
             (c == '\t')                   ||
             (c == '\n')                   ||
             (c == '\r')                   ||
             (c == '>')                    ||
             ( (c == '/') &&
               (i + 1u < _size) &&
               (_text[i + 1u] == '>') ) );
}

/*
d_internal_cm_scan_html_start
  The start condition a line meets, 1 to 7, the seventh only where it
cannot interrupt a paragraph.
*/
uint32_t
d_internal_cm_scan_html_start(
    const char* _text,
    uint32_t    _size,
    bool        _paragraph
)
{
    // a start is a < and at least one character
    if ( (_size < 2u) ||
         (_text[0] != '<') )
    {
        return 0u;
    }

    // the first: a raw tag
    if (d_internal_cm_html_start_1(_text + 1,
                                   _size - 1u))
    {
        return 1u;
    }

    // the second: a comment
    if (d_internal_cm_starts(_text,
                             _size,
                             "<!--"))
    {
        return 2u;
    }

    // the third: a processing instruction
    if (_text[1] == '?')
    {
        return 3u;
    }

    // the fifth: CDATA
    if (d_internal_cm_starts(_text,
                             _size,
                             "<![cdata["))
    {
        return ( (_size >= 9u) &&
                 (memcmp(_text,
                         "<![CDATA[",
                         9u) == 0) )
               ? 5u : 0u;
    }

    // the fourth: a declaration
    if ( (_text[1] == '!') &&
         (_size > 2u)      &&
         (d_internal_cm_is_alpha((unsigned char)_text[2])) )
    {
        return 4u;
    }

    // the sixth: a block tag
    if (d_internal_cm_html_start_6(_text + 1,
                                   _size - 1u))
    {
        return 6u;
    }

    // the seventh: one whole tag alone on its line, not interrupting
    if (_paragraph)
    {
        return 0u;
    }

    uint32_t n = d_internal_cm_scan_open_tag(_text + 1,
                                             _size - 1u);

    // a raw tag is the first condition's, not the seventh's
    if ( (n != 0u) &&
         (d_internal_cm_html_start_1(_text + 1,
                                     _size - 1u)) )
    {
        n = 0u;
    }

    // a closing tag, where it is no opening one
    if (n == 0u)
    {
        n = d_internal_cm_scan_close_tag(_text + 1,
                                         _size - 1u);
    }

    return ( (n != 0u) &&
             (d_internal_cm_rest_blank(_text + 1u + n,
                                       _size - 1u - n)) ) ? 7u : 0u;
}

/*
d_internal_cm_scan_html_end
  Whether a line meets the end condition of its block's start.
*/
bool
d_internal_cm_scan_html_end(
    const char* _text,
    uint32_t    _size,
    uint32_t    _type
)
{
    // each start condition has its own end
    switch (_type)
    {
        case 1u:
            return ( (d_internal_cm_contains(_text,
                                             _size,
                                             "</script>"))      ||
                     (d_internal_cm_contains(_text,
                                             _size,
                                             "</pre>"))         ||
                     (d_internal_cm_contains(_text,
                                             _size,
                                             "</style>"))       ||
                     (d_internal_cm_contains(_text,
                                             _size,
                                             "</textarea>")) );
        case 2u:
            return d_internal_cm_contains(_text,
                                          _size,
                                          "-->");
        case 3u:
            return d_internal_cm_contains(_text,
                                          _size,
                                          "?>");
        case 4u:
            return (memchr(_text,
                           '>',
                           (size_t)_size) != NULL);
        case 5u:
            return d_internal_cm_contains(_text,
                                          _size,
                                          "]]>");
        default:
            return false;
    }
}
