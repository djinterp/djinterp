/*******************************************************************************
* djinterp [text]                                           xml_tests_escape.cpp
*
*   The groups for xml/xml_escape.hpp, by the two that take a text and give it
* back written for XML: printer.hpp's DXmlPrintPolicy, for an element's text and
* for an attribute's value, and markup_string_template.hpp's DXmlEscapePolicy,
* for either.
*
*
* requires:  C++11
* path:      /tests/djinterp/cpp/text/xml_tests_escape.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./xml_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t, NULL
#include <sstream>  // std::ostringstream
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/cpp/text/markup_string_template.hpp"  // DXmlEscapePolicy
#include "../../../../inc/djinterp/cpp/text/printer.hpp"  // DXmlPrintPolicy

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


// D_TESTS_XML_FFFD
//   constant: U+FFFD as UTF-8.
#define D_TESTS_XML_FFFD  "\xEF\xBF\xBD"

/*
d_tests_xml_text
  A text as an element's.

*/
static
std::string
d_tests_xml_text(
    const std::string& _in
)
{
    return djinterp::DXmlPrintPolicy::escape_text(_in);
}

/*
d_tests_xml_value
  A text as an attribute's value.

*/
static
std::string
d_tests_xml_value(
    const std::string& _in
)
{
    return djinterp::DXmlPrintPolicy::escape_attribute(_in);
}

/*
d_tests_xml_either
  A text that may go to either.

*/
static
std::string
d_tests_xml_either(
    const std::string& _in
)
{
    std::ostringstream out;

    djinterp::DXmlEscapePolicy::escape(out,
                                       _in);

    return out.str();
}

/*
d_tests_xml_replaced
  Whether U+FFFD stands for each of a text's parts, and for nothing beside
them, in all three places: _in is written after an "a" and before a "b".

*/
static
bool
d_tests_xml_replaced(
    const std::string& _in,
    std::size_t        _times
)
{
    const std::string text = "a" + _in + "b";
    std::string       want = "a";

    for (std::size_t at = 0; at < _times; ++at)
    {
        want += D_TESTS_XML_FFFD;
    }

    want += "b";

    return ( (d_tests_xml_text(text) == want)   &&
             (d_tests_xml_value(text) == want)  &&
             (d_tests_xml_either(text) == want) );
}

/*
d_tests_xml_escape_marks
  Tests the following:
  - &, < and > are entities everywhere
  - " is one in a value and ' where the value may stand in single quotes, and
    neither in an element's text
  - text without any of them, and the empty text, are written as they are

*/
void
d_tests_xml_escape_marks(void)
{
    const std::string all   = "a&b<c>d\"e'f";
    const std::string plain = "plain text, 100% \xC3\xA9";

    D_TESTS_TEXT_CHECK(d_tests_xml_text(all) == "a&amp;b&lt;c&gt;d\"e'f");
    D_TESTS_TEXT_CHECK(d_tests_xml_value(all) == "a&amp;b&lt;c&gt;d&quot;e'f");
    D_TESTS_TEXT_CHECK(d_tests_xml_either(all) ==
                       "a&amp;b&lt;c&gt;d&quot;e&apos;f");

    D_TESTS_TEXT_CHECK(d_tests_xml_text(plain) == plain);
    D_TESTS_TEXT_CHECK(d_tests_xml_value(plain) == plain);
    D_TESTS_TEXT_CHECK(d_tests_xml_either(plain) == plain);

    D_TESTS_TEXT_CHECK(d_tests_xml_text("").empty());
    D_TESTS_TEXT_CHECK(d_tests_xml_value("").empty());
    D_TESTS_TEXT_CHECK(d_tests_xml_either("").empty());

    return;
}

/*
d_tests_xml_escape_space
  Tests the following:
  - a carriage return is written by its number everywhere: a parser would give
    a newline for it
  - a tab and a newline are written by theirs in a value, where it would give a
    space for either, and as they are in an element's text
  - two carriage returns and a newline are three characters, and stay three

*/
void
d_tests_xml_escape_space(void)
{
    D_TESTS_TEXT_CHECK(d_tests_xml_text("a\tb\r\nc\rd\ne") ==
                       "a\tb&#13;\nc&#13;d\ne");
    D_TESTS_TEXT_CHECK(d_tests_xml_value("a\tb\r\nc\rd\ne") ==
                       "a&#9;b&#13;&#10;c&#13;d&#10;e");
    D_TESTS_TEXT_CHECK(d_tests_xml_either("a\tb\r\nc\rd\ne") ==
                       "a&#9;b&#13;&#10;c&#13;d&#10;e");
    D_TESTS_TEXT_CHECK(d_tests_xml_text("\r\r\n") == "&#13;&#13;\n");
    D_TESTS_TEXT_CHECK(d_tests_xml_value("\r\r\n") == "&#13;&#13;&#10;");

    return;
}

/*
d_tests_xml_escape_missing
  Tests the following:
  - U+FFFD stands for each control character but the three, the zero byte
    among them, and for U+FFFE and U+FFFF
  - U+007F to U+009F are characters of XML's, and so are the first and the last
    of each length, U+FFFD itself, and the last two of the second plane

*/
void
d_tests_xml_escape_missing(void)
{
    static const char* const held[] =
    {
        "\x7F", "\xC2\x80", "\xC2\x9F", "\xDF\xBF", "\xE0\xA0\x80",
        "\xED\x9F\xBF", "\xEE\x80\x80", "\xEF\xBE\xBF", "\xEF\xBF\xBC",
        D_TESTS_XML_FFFD, "\xF0\x90\x80\x80", "\xF0\x9F\xBF\xBE",
        "\xF0\x9F\xBF\xBF", "\xF4\x8F\xBF\xBF"
    };
    std::size_t missing = 0;
    std::size_t kept    = 0;

    for (char c = 0; c < 0x20; ++c)
    {
        missing += d_tests_xml_replaced(std::string(1, c),
                                        1) ? 1 : 0;
    }

    // 32, less the tab, the newline and the carriage return
    D_TESTS_TEXT_CHECK(missing == 29);
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xEF\xBF\xBE",
                                            1));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xEF\xBF\xBF",
                                            1));

    for (const char* const text : held)
    {
        kept += ( (d_tests_xml_text(text) == text)   &&
                  (d_tests_xml_value(text) == text)  &&
                  (d_tests_xml_either(text) == text) ) ? 1 : 0;
    }

    D_TESTS_TEXT_CHECK(kept == (sizeof(held) / sizeof(held[0])));

    return;
}

/*
d_tests_xml_escape_utf8
  Tests the following:
  - a byte that begins nothing is one U+FFFD, and so is each byte of a form
    longer than it need be, of a surrogate and of a number past U+10FFFF
  - the start of a character, cut short by the text's end or by another
    character, is one, whatever its length
  - what follows is read again: a mark after a character cut short is still
    an entity

*/
void
d_tests_xml_escape_utf8(void)
{
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xE9",
                                            1));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\x80\xBF",
                                            2));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xC0\xAF",
                                            2));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xE0\x9F\xBF",
                                            3));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xF0\x8F\xBF\xBF",
                                            4));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xED\xA0\x80",
                                            3));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xF4\x90\x80\x80",
                                            4));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xF5\xFF",
                                            2));

    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xC3",
                                            1));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xE2\x82",
                                            1));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xF0\x9F\x98",
                                            1));
    D_TESTS_TEXT_CHECK(d_tests_xml_replaced("\xE2\x82\xF0\x9F\x98",
                                            2));
    D_TESTS_TEXT_CHECK(d_tests_xml_text("a\xF0\x9F\x98") ==
                       "a" D_TESTS_XML_FFFD);
    D_TESTS_TEXT_CHECK(d_tests_xml_text("a\xE2\x82") == "a" D_TESTS_XML_FFFD);
    D_TESTS_TEXT_CHECK(d_tests_xml_text("a\xC3") == "a" D_TESTS_XML_FFFD);

    D_TESTS_TEXT_CHECK(d_tests_xml_text("\xE2\x82&\xC3<") ==
                       D_TESTS_XML_FFFD "&amp;" D_TESTS_XML_FFFD "&lt;");
    D_TESTS_TEXT_CHECK(d_tests_xml_value("\xE2\"\xF0\x9F\r") ==
                       D_TESTS_XML_FFFD "&quot;" D_TESTS_XML_FFFD "&#13;");

    return;
}


#endif  // C++11
