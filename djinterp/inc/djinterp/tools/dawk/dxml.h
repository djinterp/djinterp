/*******************************************************************************
* djinterp [tools]                                                        dxml.h
*
* XML, read as a stream of tokens.
*   Enough of XML to find elements and read their attributes and text in the
* parts of a package: a scanner over a buffer yields start tags, end tags,
* empty-element tags and text in document order, each with its place in the
* buffer, and nothing is built. A caller that wants a tree keeps its own
* stack; one that wants to change a value edits the buffer at the place the
* token gives, which leaves every other byte of the part as it was.
*   Not done: validation, DTDs, and namespace resolution. A prefixed name is
* read as written, and d_xml_is matches an element by its local name whatever
* its prefix, which is what reading a known format needs.
*   A stand-in, local to dawk: XML belongs to the parse tier, and when that
* tier reads it, this unit gives way to it.
*
* HOW TO USE
* ----------
*   A buffer is scanned token by token; nothing is allocated:
*     struct dj_xml x;
*     struct dj_xml_token t;
*     d_xml_begin(&x, text, length);
*     while (d_xml_next(&x, &t))
*         if (d_xml_is(&t, "sld") && d_xml_attribute(&t, "name", &v, &n))
*             // v and n: the attribute's raw value
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dxml.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Tokens
         1.  dj_xml_kind
         2.  dj_xml_token
    2.  Scanner
         1.  dj_xml
2.  OPERATIONS
    ----------
    1.  Scanning
    2.  Names and attributes
    3.  Text
*/

#ifndef DJINTERP_TOOLS_DAWK_DXML_H
#define DJINTERP_TOOLS_DAWK_DXML_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Tokens
//------------------------------------------------------------------------------
// 1.1.1
// dj_xml_kind
//   enum: what a token is.  A comment, a processing instruction and a
//   declaration are all D_XML_OTHER: a reader of a known format skips them.
enum dj_xml_kind
{
    D_XML_END = 0,   // the buffer is exhausted
    D_XML_START,     // <name ...>
    D_XML_EMPTY,     // <name .../>, which no end tag follows
    D_XML_CLOSE,     // </name>
    D_XML_TEXT,      // character data, or a CDATA section's contents
    D_XML_OTHER,     // <!-- -->, <? ?>, <!DOCTYPE ...>
    D_XML_ERROR      // markup that is not well formed
};

// 1.1.2
// dj_xml_token
//   struct: one token, pointing into the scanned buffer.  `start` and `end`
//   bound the whole token; `name` is the element's for the three tag kinds,
//   `attributes` the raw text between the name and the tag's close, and
//   `text` the raw character data, entities still encoded unless `cdata`.
struct dj_xml_token
{
    enum dj_xml_kind kind;
    size_t           start;
    size_t           end;
    const char*      name;
    size_t           name_length;
    const char*      attributes;
    size_t           attributes_length;
    const char*      text;
    size_t           text_length;
    bool             cdata;
};

// 1.2    Scanner
//------------------------------------------------------------------------------
// 1.2.1
// dj_xml
//   struct: a cursor over a buffer the caller owns and keeps unchanged while
//   it scans.  Fields are the scanner's.
struct dj_xml
{
    const char* text;
    size_t      length;
    size_t      at;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Scanning
//------------------------------------------------------------------------------
// d_xml_next yields the token at the cursor and moves past it; it returns
// false at the end of the buffer and on malformed markup, which the token's
// kind tells apart, and keeps returning it.
/**
 * @brief Starts a scan of a buffer of XML.
 *
 * @param[out] _xml     the scan.
 * @param[in]  _text    the buffer, borrowed: it must stay as it is while it is
 *                      scanned.
 * @param[in]  _length  the length of `_text`, in bytes.
 */
void
d_xml_begin(
    struct dj_xml* _xml,
    const char*    _text,
    size_t         _length
);

/**
 * @brief Yields the token at the cursor and moves past it.
 *
 * @param[in,out] _xml  the XML reader.
 * @param[out]    _out  receives the token; its kind tells the end from
 *                      malformed markup.
 * @return true for a token; false at the end of the buffer and on malformed
 *         markup, and from then on.
 */
bool
d_xml_next(
    struct dj_xml*       _xml,
    struct dj_xml_token* _out
);

// 2.2    Names and attributes
//------------------------------------------------------------------------------
// d_xml_is compares an element's local name: `sld` matches <sld> and <p:sld>.
// d_xml_attribute finds an attribute by its name as written, `r:id`
// included, and gives its value raw, between the quotes, entities encoded.
/**
 * @brief Compares an element's local name: `sld` matches <sld> and <p:sld>.
 *
 * @param[in] _token       the token.
 * @param[in] _local_name  the local name.
 * @return true when the token is an element of that local name; false
 *         otherwise.
 */
bool
d_xml_is(
    const struct dj_xml_token* _token,
    const char*                _local_name
);

/**
 * @brief Finds an attribute by its name as written, `r:id` included.
 *
 * @param[in]  _token       the token.
 * @param[in]  _name        the attribute's name.
 * @param[out] _out_value   receives its value raw, between the quotes, entities
 *                          encoded.
 * @param[out] _out_length  receives the value's length, in bytes.
 * @return true when found; false otherwise.
 */
bool
d_xml_attribute(
    const struct dj_xml_token* _token,
    const char*                _name,
    const char**               _out_value,
    size_t*                    _out_length
);

// 2.3    Text
//------------------------------------------------------------------------------
/**
 * @brief Decodes the five predefined entities and character references.
 *
 * @note A reference that is not one of those is copied as it stands, and a
 *       character reference is written as UTF-8. Decoding never lengthens.
 *
 * @param[in]  _raw     the encoded text; need not be terminated.
 * @param[in]  _length  its length.
 * @param[out] _out     receives the decoded text, unterminated; it must hold
 *                      `_length` bytes.
 * @return the number of bytes written.
 */
size_t
d_xml_decode(
    const char* _raw,
    size_t      _length,
    char*       _out
);


#endif  // DJINTERP_TOOLS_DAWK_DXML_H
