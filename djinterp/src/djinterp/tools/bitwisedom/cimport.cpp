/*******************************************************************************
* djinterp [tools]                                                   cimport.cpp
*
* C and C++ code read into a sheet.
*   One pass over the tokens, comments included. Directives are read as
* lines, through the same conditionals the define environment follows;
* comments are read as lines too, and classified: a rule, a section's
* heading, a numbered item's marker, or text. Text directly above a
* definition is its note. Groups are made as rules and headings are met,
* and those left empty are taken out at the end, when the untitled ones
* are named.
*   A body keeps its layout: each of its lines is its tokens with the
* spacing between them, and is indented as far past the body's first token
* as it was in the file, tabs counted to the next multiple of four.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/cimport.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/cimport.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::max, std::min, std::find
#include <cctype>       // std::isdigit, std::isspace
#include <cstddef>      // std::size_t
#include <map>          // std::map
#include <set>          // std::set
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <utility>      // std::move
#include <vector>       // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/cenv.hpp"  // DCEnv,
                                                               // DCBranches
#include "../../../../inc/djinterp/tools/bitwisedom/cimport_options.hpp"  // DImportOptions
#include "../../../../inc/djinterp/tools/bitwisedom/clex.hpp"  // lex_c,
                                                               // decode_literal
#include "../../../../inc/djinterp/tools/bitwisedom/codegen.hpp"  // format_literal, derive_guard
#include "../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // resolve


namespace bitwisedom
{

namespace
{

// TAB
//   constant: the tab stops a file's indentation is read with.
const int TAB = 4;

/**
 * @brief Trims the blanks around a text.
 *
 * @param[in] _text  the text.
 * @return the text.
 *
 * a text without the blanks around it.
 */
std::string
trim(
    const std::string& _text
)
{
    const std::size_t first = _text.find_first_not_of(" \t\r\n");

    // nothing but blanks
    if (first == std::string::npos)
    {
        return std::string();
    }

    const std::size_t last = _text.find_last_not_of(" \t\r\n");

    return _text.substr(first,
                        last - first + 1);
}

/**
 * @brief Says where a byte stands in its line, from 0: tabs to the next
 *        multiple of TAB, a UTF-8 character one column.
 *
 * @param[in] _text    the text.
 * @param[in] _offset  the byte's offset.
 * @return the column.
 *
 * where a byte stands in its line, from 0: tabs to the next multiple of TAB,
 * and a UTF-8 character one column whatever its length.
 */
int
visual_column(
    std::string_view _text,
    std::size_t      _offset
)
{
    std::size_t start = 0;

    // not the first byte: the line's start
    if (_offset > 0)
    {
        const std::size_t newline = _text.rfind('\n',
                                                _offset - 1);

        start = (newline == std::string_view::npos) ? 0 : newline + 1;
    }

    int column = 0;

    // each byte before it on its line
    for (std::size_t i = start;
         ( (i < _offset) &&
           (i < _text.size()) );
         ++i)
    {
        const unsigned char each = static_cast<unsigned char>(_text[i]);

        // a tab: to the next stop
        if (each == '\t')
        {
            column = (column / TAB + 1) * TAB;
        }
        else if ((each & 0xC0u) != 0x80u)
        {
            ++column;
        }
    }

    return column;
}

/**
 * @brief Splits a comment into its lines, without its marks.
 *
 * @param[in] _comment  the comment.
 * @return the lines.
 *
 * a comment's lines, without its marks: a line comment's two slashes, a block
 * comment's opening and closing marks, and the star its lines begin with.
 */
std::vector<std::string>
comment_lines(
    const DCToken& _comment
)
{
    std::vector<std::string> out;
    std::string              text = _comment.text;

    // a line comment
    if (text.compare(0,
                     2,
                     "//") == 0)
    {
        out.push_back(text.substr(2));

        return out;
    }

    // a block comment's opening
    if (text.compare(0,
                     2,
                     "/*") == 0)
    {
        text = text.substr(2);
    }

    // and its closing
    if ( (text.size() >= 2) &&
         (text.compare(text.size() - 2,
                       2,
                       "*/") == 0) )
    {
        text = text.substr(0,
                           text.size() - 2);
    }

    std::size_t at = 0;

    // each line
    while (at <= text.size())
    {
        const std::size_t end   = text.find('\n',
                                            at);
        std::string       one   = text.substr(at,
                                              (end == std::string::npos)
                                                  ? std::string::npos
                                                  : end - at);
        const std::size_t first = one.find_first_not_of(" \t");

        // a block comment's lines often begin " * "
        if ( (first != std::string::npos) &&
             (one[first] == '*') )
        {
            one = one.substr(first + 1);
        }

        out.push_back(one);

        // the last line
        if (end == std::string::npos)
        {
            break;
        }

        at = end + 1;
    }

    return out;
}

// DLineKind
//   enum: what one comment line is.
enum class DLineKind
{
    text,
    rule_equals,     // //====...
    rule_dashes,     // //----...
    heading,         // 1.  TITLE
    subheading,      // 1.1    Title
    item             // 1.1.1, alone
};

/**
 * @brief Reads a line's leading section number - "1.", "1.1", "1.1.1".
 *
 * @param[in]  _line  the line.
 * @param[out] _rest  receives what follows it.
 * @param[out] _dot   receives whether it ends in a dot.
 * @return how many parts it has; 0 for none.
 *
 * a line's leading section number - "1.", "1.1", "1.1.1" - its parts counted,
 * and what follows it.
 */
int
numbered(
    const std::string& _line,
    std::string&       _rest,
    bool&              _dot
)
{
    std::size_t at    = 0;
    int         parts = 0;

    _dot = false;

    // each part of the number
    while (at < _line.size())
    {
        const std::size_t start = at;

        // its digits
        while ( (at < _line.size()) &&
                (std::isdigit(static_cast<unsigned char>(_line[at]))) )
        {
            ++at;
        }

        // no digits: the number's end
        if (at == start)
        {
            break;
        }

        ++parts;

        // a dot after it
        if ( (at < _line.size()) &&
             (_line[at] == '.') )
        {
            ++at;
            _dot = true;

            continue;
        }

        _dot = false;

        break;
    }

    _rest = _line.substr(at);

    return parts;
}

/**
 * @brief Says what kind of line a comment's line is.
 *
 * @param[in]  _line   the line.
 * @param[out] _title  receives a heading's title.
 * @return the kind.
 *
 * Rules first, by their characters alone; then a leading number: one part with
 * its dot and a title is a heading, two parts and at least two spaces a
 * subheading, three or more parts alone an item. Anything else is text.
 */
DLineKind
classify_line(
    const std::string& _line,
    std::string&       _title
)
{
    const std::string text = trim(_line);

    _title.clear();

    // a rule of =
    if ( (text.size() >= 8) &&
         (text.find_first_not_of('=') == std::string::npos) )
    {
        return DLineKind::rule_equals;
    }

    // a rule of -
    if ( (text.size() >= 8) &&
         (text.find_first_not_of('-') == std::string::npos) )
    {
        return DLineKind::rule_dashes;
    }

    std::string rest;
    bool        dot   = false;
    const int   parts = numbered(text,
                                 rest,
                                 dot);

    // no number
    if (parts == 0)
    {
        return DLineKind::text;
    }

    const std::string after = trim(rest);

    // 1.  TITLE - one part and its dot, two spaces, a title
    if ( (parts == 1)              &&
         (dot)                     &&
         (rest.size() >= 2)        &&
         (rest.compare(0,
                       1,
                       " ") == 0)  &&
         (!after.empty()) )
    {
        _title = after;

        return DLineKind::heading;
    }

    // 1.1    Title - two parts, no dot, at least two spaces
    if ( (parts == 2)               &&
         (!dot)                     &&
         (rest.compare(0,
                       2,
                       "  ") == 0)  &&
         (!after.empty()) )
    {
        _title = after;

        return DLineKind::subheading;
    }

    // an item: a number of three parts, alone
    if ( (parts >= 3) &&
         (after.empty()) )
    {
        return DLineKind::item;
    }

    return DLineKind::text;
}

/**
 * @brief Reads a comment block above a definition as a note.
 *
 * @param[in] _lines  the block's lines.
 * @param[in] _name   the definition's name.
 * @return the note.
 *
 * a comment block above a definition, as a note. A djinterp brief - the name,
 * then " category: text" - is read as one; numbered markers and doxygen's tags
 * are dropped.
 */
std::string
brief_text(
    const std::vector<std::string>& _lines,
    const std::string&              _name
)
{
    std::string out;

    // each line
    for (std::size_t i = 0; i < _lines.size(); ++i)
    {
        std::string line = trim(_lines[i]);
        std::string title;

        // empty, or an item's number
        if ( (line.empty()) ||
             (classify_line(line,
                            title) == DLineKind::item) )
        {
            continue;
        }

        // the brief's first line is the name it is about
        if ( (i == 0)                        &&
             ( (line == _name) ||
               (line.compare(0,
                             _name.size(),
                             _name) == 0) )  &&
             (_lines.size() > 1) )
        {
            continue;
        }

        // "category: text"
        const std::size_t colon = line.find(':');

        // the first line's category, before its colon
        if ( (out.empty())                 &&
             (colon != std::string::npos)  &&
             (colon < 12)                  &&
             ( (line.find(' ') == std::string::npos) ||
               (line.find(' ') > colon) ) )
        {
            line = trim(line.substr(colon + 1));
        }

        // a doxygen brief: its text
        if (line.compare(0,
                         6,
                         "@brief") == 0)
        {
            line = trim(line.substr(6));
        }
        else if ( (!line.empty()) &&
                  (line[0] == '@') )
        {
            continue;
        }

        // nothing left
        if (line.empty())
        {
            continue;
        }

        out += (out.empty() ? "" : " ") + line;
    }

    // the generator adds the full stop a brief ends with
    while ( (!out.empty()) &&
            (out.back() == '.') )
    {
        out.pop_back();
    }

    return out;
}

/**
 * @brief Takes a text's blanks out, to compare spellings by.
 *
 * @param[in] _text  the text.
 * @return the text.
 *
 * a text without its blanks, to compare spellings by.
 */
std::string
squeezed(
    const std::string& _text
)
{
    std::string out;

    // each character
    for (char each : _text)
    {
        // not a blank
        if (!std::isspace(static_cast<unsigned char>(each)))
        {
            out += each;
        }
    }

    return out;
}

// DImporter
//   class: one import in progress.
class DImporter
{
private:
    // DReading
    //   enum: how far a run of comments has read into a section's heading.
    enum class DReading
    {
        nothing,
        opened,      // a rule of =, which may open a heading
        titled,      // its heading, which a rule of = closes
        closed,      // the heading closed: its description may follow
        subtitled    // a subsection's heading, which a rule of - closes
    };

public:
    /**
     * @brief Makes an importer.
     *
     * @param[in]     _text     the code.
     * @param[in]     _options  the options.
     * @param[in,out] _out      the import.
     *
     * Keeps the text, the options and the output; the environment and its
     * branches at the options' level and data model.
     */
    DImporter(
        std::string_view      _text,
        const DImportOptions& _options,
        DImported&            _out
    )
        : m_text(_text),
          m_options(_options),
          m_out(_out),
          m_env(m_settings_of(_options)),
          m_branches(m_env)
    {}

    /**
     * @brief Imports the code.
     *
     * A new sheet, 64 bits wide until the end, written as the code was: its
     * level, language and data model, its file name, no padding, banner or
     * guard until they are found, and no templates, which would write macros
     * the code never had. Then the code lexed and read in passes: its literals'
     * case, its guard, its banner, then each line in turn.
     */
    void run()
    {
        const std::string title = m_options.title.empty()
                                      ? std::string("imported")
                                      : m_options.title;

        m_out.result = make_sheet(title,
                                  64);

        DSheet& made = m_out.result;
        made.gen.level     = m_options.level;
        made.gen.lang      = cpp_level(m_options.level) ? DLanguage::cpp
                                                        : DLanguage::c;
        made.gen.model     = m_options.model;
        made.gen.file_name = m_options.file_name.empty()
                                 ? title + ".h"
                                 : m_options.file_name;
        made.gen.pad       = false;
        made.gen.banner    = false;
        made.gen.guard     = false;

        // the templates would write macros the code never had
        for (DMacroTemplate& each : made.gen.templates)
        {
            each.enabled = false;
        }

        const DCLexed scanned = lex_c(m_text,
                                      m_options.level,
                                      true);

        // each lexing error
        for (const std::string& error : scanned.errors)
        {
            m_out.notes.push_back("line " + error);
        }

        m_tokens = &scanned.tokens;

        m_read_case();
        m_read_guard();
        m_read_banner();
        m_walk();
        m_finish();

        return;
    }

private:
    /**
     * @brief Says the environment's settings: the options' level and data
     *        model.
     *
     * @param[in] _options  the options.
     * @return the settings.
     */
    static
    DCSettings m_settings_of(
        const DImportOptions& _options
    )
    {
        DCSettings made;
        made.level = _options.level;
        made.model = _options.model;

        return made;
    }

    /**
     * @brief Adds a note, with the line it is about.
     *
     * @param[in] _line  the line.
     * @param[in] _text  the note.
     */
    void m_note(
        int                _line,
        const std::string& _text
    )
    {
        m_out.notes.push_back("line " + std::to_string(_line) + ": " + _text);

        return;
    }

    /**
     * @brief Reads the case of the file's hex digits and suffixes.
     *
     * the case of the file's hex digits and suffixes, from the first literal
     * that shows each: the generator writes one case for a sheet.
     */
    void m_read_case()
    {
        bool hex_seen    = false;
        bool suffix_seen = false;

        // each token
        for (const DCToken& each : *m_tokens)
        {
            // not a number
            if (each.kind != DCClass::number)
            {
                continue;
            }

            const DCLiteral literal = decode_literal(each,
                                                     m_options.level,
                                                     m_options.model);

            // not an integer
            if ( (!literal.ok) ||
                 (!literal.integer) )
            {
                continue;
            }

            // the first with hex letters
            if ( (!hex_seen) &&
                 ( (literal.upper_hex) ||
                   (literal.lower_hex) ) )
            {
                hex_seen                   = true;
                m_out.result.gen.upper_hex = literal.upper_hex;
            }

            // the first with a suffix
            if ( (!suffix_seen) &&
                 ( (literal.is_unsigned) ||
                   (literal.longs > 0) ) )
            {
                suffix_seen                   = true;
                m_out.result.gen.upper_suffix = literal.upper_suffix;
            }
        }

        return;
    }

    /**
     * @brief Reads an include guard.
     *
     * An include guard: the first directive #ifndef G, the second #define G
     * with nothing or 1 for a body, and the last #endif, with nothing but
     * comments after it.
     */
    void m_read_guard()
    {
        const auto lines = directive_lines(*m_tokens);

        // fewer than three directives
        if (lines.size() < 3)
        {
            return;
        }

        std::vector<DCToken> first;
        std::vector<DCToken> second;
        std::vector<DCToken> last;

        // the first directive's words
        for (const DCToken& each : lines.front().second)
        {
            // not a comment
            if (each.kind != DCClass::comment)
            {
                first.push_back(each);
            }
        }

        // the second's
        for (const DCToken& each : lines[1].second)
        {
            // not a comment
            if (each.kind != DCClass::comment)
            {
                second.push_back(each);
            }
        }

        // the last's
        for (const DCToken& each : lines.back().second)
        {
            // not a comment
            if (each.kind != DCClass::comment)
            {
                last.push_back(each);
            }
        }

        const bool opens  = ( (first.size() == 2) &&
                              (first[0].text == "ifndef") );
        const bool names  = ( (second.size() >= 2)               &&
                              (second.size() <= 3)               &&
                              (second[0].text == "define")       &&
                              (opens)                            &&
                              (second[1].text == first[1].text)  &&
                              ( (second.size() == 2) ||
                                (second[2].text == "1") ) );
        const bool closes = ( (!last.empty()) &&
                              (last[0].text == "endif") );

        // not a guard
        if ( (!names) ||
             (!closes) )
        {
            return;
        }

        // nothing but comments after the #endif
        const int end_line = lines.back().first;

        // each token
        for (const DCToken& each : *m_tokens)
        {
            // code after the #endif
            if ( (each.line > end_line) &&
                 (each.kind != DCClass::comment) )
            {
                return;
            }
        }

        m_guard = first[1].text;

        DSheet& made = m_out.result;
        made.gen.guard      = true;
        made.gen.guard_name = (m_guard == derive_guard(made.gen.file_name))
                                  ? std::string()
                                  : m_guard;

        return;
    }

    /**
     * @brief Reads a djinterp banner, and the author it names.
     *
     * a djinterp banner - a block comment of stars before anything else - and
     * the author it names.
     */
    void m_read_banner()
    {
        // no banner first
        if ( (m_tokens->empty())                           ||
             (m_tokens->front().kind != DCClass::comment)  ||
             (m_tokens->front().text.compare(0,
                                             22,
                                             "/*********************") != 0) )
        {
            return;
        }

        DSheet& made = m_out.result;
        made.gen.banner = true;

        // each line of the banner
        for (const std::string& line : comment_lines(m_tokens->front()))
        {
            const std::size_t at = line.find("author(s):");

            // not the author's line
            if (at == std::string::npos)
            {
                continue;
            }

            std::string       author  = line.substr(at + 10);
            const std::size_t created = author.find("created:");

            // the date beside it
            if (created != std::string::npos)
            {
                author = author.substr(0,
                                       created);
            }

            author = trim(author);

            // an author named
            if (!author.empty())
            {
                made.gen.author = author;
            }
        }

        return;
    }

    // the walk

    /**
     * @brief Walks the code, token by token.
     *
     * Token by token: a directive's whole line to m_directive; a comment, in a
     * branch taken and past the banner, to m_comment; anything else is code,
     * which ends a comment block and is counted as left out. An #if still open
     * at the end is noted.
     */
    void m_walk()
    {
        const std::vector<DCToken>& tokens = *m_tokens;
        bool                        banner = m_out.result.gen.banner;

        // each token
        for (std::size_t i = 0; i < tokens.size(); )
        {
            const DCToken& each = tokens[i];

            // a directive
            if ( (each.is("#"))            &&
                 (each.has(C_LINE_START))  &&
                 (each.has(C_IN_DIRECTIVE)) )
            {
                std::vector<DCToken> line;
                std::size_t          j = i + 1;

                // its tokens, to the line's end
                for (; j < tokens.size(); ++j)
                {
                    // out of the directive, or another directive
                    if ( (!tokens[j].has(C_IN_DIRECTIVE)) ||
                         ( (tokens[j].is("#")) &&
                           (tokens[j].has(C_LINE_START)) ) )
                    {
                        break;
                    }

                    line.push_back(tokens[j]);
                }

                m_directive(each.line,
                            line);
                i = j;

                continue;
            }

            // a comment
            if (each.kind == DCClass::comment)
            {
                // the banner is the generator's to write
                if ( (!banner) &&
                     (m_branches.live()) )
                {
                    m_comment(each);
                }

                banner = false;
                ++i;

                continue;
            }

            // code in a branch taken
            if (m_branches.live())
            {
                m_code.insert(each.line);
                m_block.clear();
                m_reading = DReading::nothing;
            }

            banner = false;
            ++i;
        }

        // an #if left open
        if (m_branches.depth() > 0)
        {
            m_out.notes.push_back(format_dec(static_cast<DU64>(
                                      m_branches.depth())) +
                                  " #if without its #endif at the end");
        }

        return;
    }

    // comments

    /**
     * @brief Reads a comment.
     *
     * @param[in] _comment  the comment.
     *
     * A table of contents is passed over. A blank line ends a block, and a
     * section's description. Each line by its kind: a rule of = opens a section
     * or closes its heading, a heading names it, a subheading opens a
     * subsection, an item's title is the next line, and text is kept for the
     * definition below, or describes the section above.
     *
     * Long on purpose: a parser over a comment's lines, a case for each kind of
     * line.
     */
    void m_comment(
        const DCToken& _comment
    )
    {
        const std::vector<std::string> lines = comment_lines(_comment);

        // a table of contents is the generator's to write
        for (const std::string& line : lines)
        {
            // a table of contents
            if (trim(line) == "TABLE OF CONTENTS")
            {
                return;
            }
        }

        // a blank line ends a block, and a section's description
        if (_comment.line > m_last_line + 1)
        {
            m_block.clear();

            // a description, ended
            if (m_reading == DReading::closed)
            {
                m_reading = DReading::nothing;
            }
        }

        // each line of the comment
        for (std::size_t k = 0; k < lines.size(); ++k)
        {
            std::string     title;
            const DLineKind kind = classify_line(lines[k],
                                                 title);

            // each kind of line
            switch (kind)
            {
                case DLineKind::rule_equals:
                    // a heading open: closed
                    if (m_reading == DReading::titled)
                    {
                        m_reading = DReading::closed;
                    }
                    else
                    {
                        m_open_section(std::string());
                        m_reading = DReading::opened;
                    }

                    m_block.clear();
                    break;

                case DLineKind::rule_dashes:
                    m_reading = (m_reading == DReading::subtitled)
                                    ? DReading::closed
                                    : DReading::nothing;
                    m_block.clear();
                    break;

                case DLineKind::heading:
                    // a rule just read: the section's name
                    if (m_reading == DReading::opened)
                    {
                        m_name_section(title);
                        m_reading = DReading::titled;
                    }
                    else
                    {
                        m_block.push_back(lines[k]);
                    }

                    break;

                case DLineKind::subheading:
                    m_open_subsection(title);
                    m_reading = DReading::subtitled;
                    m_block.clear();
                    break;

                case DLineKind::item:
                    // its title is the next line
                    m_item_next = true;
                    m_block.clear();
                    break;

                case DLineKind::text:
                    // an item's title
                    if ( (m_item_next) &&
                         (!trim(lines[k]).empty()) )
                    {
                        m_item_title = trim(lines[k]);
                        m_item_next  = false;
                        m_reading    = DReading::nothing;
                    }
                    else if ( (m_reading == DReading::closed) &&
                              (!trim(lines[k]).empty()) )
                    {
                        m_describe(trim(lines[k]));
                    }
                    else if ( (m_reading == DReading::opened) ||
                              (m_reading == DReading::titled) )
                    {
                        // a rule's companion line that is not a heading
                        m_reading = DReading::nothing;
                        m_block.push_back(lines[k]);
                    }
                    else
                    {
                        m_reading = DReading::nothing;
                        m_block.push_back(lines[k]);
                    }

                    break;
            }
        }

        m_last_line = _comment.end_line;
        m_block_end = _comment.end_line;

        // a line comment ends where it starts
        if (_comment.text.compare(0,
                                  2,
                                  "//") == 0)
        {
            m_last_line = _comment.line;
            m_block_end = _comment.line;
        }

        return;
    }

    /**
     * @brief Opens a section: a group at the sheet's top.
     *
     * @param[in] _title  its title; empty until its heading names it.
     *
     * A group at the sheet's top, after the others; untitled until its heading
     * names it. A new section has no subsection or item yet.
     */
    void m_open_section(
        const std::string& _title
    )
    {
        DRow group;
        group.kind      = DRowKind::group;
        group.name      = _title;
        group.exclusive = false;

        m_top  = insert_row(m_out.result,
                            0,
                            -1,
                            group);
        m_sub  = 0;
        m_item = 0;
        m_item_title.clear();

        // untitled until named
        if (_title.empty())
        {
            m_untitled.push_back(m_top);
        }

        return;
    }

    /**
     * @brief Names the section just opened.
     *
     * @param[in] _title  the title.
     *
     * The section just opened, named; one there is not opens a section of the
     * name.
     */
    void m_name_section(
        const std::string& _title
    )
    {
        DRow* group = find_row(m_out.result,
                               m_top);

        // no section open
        if (group == nullptr)
        {
            m_open_section(_title);

            return;
        }

        group->name = _title;
        m_untitled.erase(std::remove(m_untitled.begin(),
                                     m_untitled.end(),
                                     m_top),
                         m_untitled.end());

        return;
    }

    /**
     * @brief Opens a subsection: a group inside the section.
     *
     * @param[in] _title  the title.
     *
     * A group inside the section; a new subsection has no item yet.
     */
    void m_open_subsection(
        const std::string& _title
    )
    {
        DRow group;
        group.kind      = DRowKind::group;
        group.name      = _title;
        group.exclusive = false;

        m_sub  = insert_row(m_out.result,
                            m_top,
                            -1,
                            group);
        m_item = 0;
        m_item_title.clear();

        return;
    }

    /**
     * @brief Opens a numbered item that names a run of definitions: a group
     *        inside the subsection.
     *
     * @param[in] _title  the title.
     *
     * a numbered item that names a run of definitions, not one of them: a group
     * inside the subsection.
     */
    void m_open_item(
        const std::string& _title
    )
    {
        DRow group;
        group.kind      = DRowKind::group;
        group.name      = _title;
        group.exclusive = false;

        m_item = insert_row(m_out.result,
                            (m_sub != 0) ? m_sub : m_top,
                            -1,
                            group);

        return;
    }

    /**
     * @brief Adds to the note of the innermost item, subsection or section
     *        open.
     *
     * @param[in] _text  the text.
     *
     * Onto the note of the item, the subsection or the section, the innermost
     * open.
     */
    void m_describe(
        const std::string& _text
    )
    {
        const int at    = (m_item != 0) ? m_item
                        : (m_sub != 0)  ? m_sub
                                        : m_top;
        DRow*     group = find_row(m_out.result,
                                   at);

        // the group there
        if (group != nullptr)
        {
            group->note += (group->note.empty() ? "" : " ") + _text;
        }

        return;
    }

    // directives

    /**
     * @brief Reads a directive.
     *
     * @param[in] _number  the directive's line.
     * @param[in] _line    the directive's tokens, after the `#`.
     *
     * Comments dropped. A conditional goes to the branches; in a branch not
     * taken a #define is counted and passed over. Otherwise #define, #undef,
     * #include, #pragma once, #error and #warning each by its kind; anything
     * else is passed over. Every directive ends a comment block.
     */
    void m_directive(
        int                         _number,
        const std::vector<DCToken>& _line
    )
    {
        std::vector<DCToken> words;

        // each token
        for (const DCToken& each : _line)
        {
            // not a comment
            if (each.kind != DCClass::comment)
            {
                words.push_back(each);
            }
        }

        m_reading = DReading::nothing;

        // a # alone
        if (words.empty())
        {
            m_block.clear();

            return;
        }

        // a conditional
        if (m_branches.feed(words,
                            _number,
                            m_out.notes))
        {
            m_block.clear();

            return;
        }

        const std::string& kind = words[0].text;

        // in a branch not taken
        if (!m_branches.live())
        {
            m_unread += (kind == "define") ? 1 : 0;
            m_block.clear();

            return;
        }

        // each directive by its kind
        if (kind == "define")
        {
            m_define(_number,
                     _line,
                     words);
        }
        else if (kind == "undef")
        {
            // a name to undefine
            if (words.size() > 1)
            {
                (void)m_env.undefine(words[1].text);

                // one a row has
                if (m_rows.count(words[1].text) != 0)
                {
                    m_note(_number,
                           words[1].text + " is #undef'd here; its "
                           "row stays");
                }
            }
        }
        else if (kind == "include")
        {
            m_include(_number,
                      words);
        }
        else if ( (kind == "pragma")  &&
                  (words.size() > 1)  &&
                  (words[1].text == "once") )
        {
            m_out.result.gen.guard       = true;
            m_out.result.gen.pragma_once = true;
        }
        else if ( (kind == "error") ||
                  (kind == "warning") )
        {
            m_note(_number,
                   "#" + kind + " in a branch taken: " +
                     spelled(std::vector<DCToken>(words.begin() + 1,
                                                  words.end())));
        }

        m_block.clear();

        return;
    }

    /**
     * @brief Reads an #include.
     *
     * @param[in] _number  the directive's line.
     * @param[in] _words   the directive's words.
     *
     * The standard headers whose names the code may use are passed over; any
     * other include is noted, as what it defines is not known here.
     */
    void m_include(
        int                         _number,
        const std::vector<DCToken>& _words
    )
    {
        static const char* const known[] = {
            "<stdint.h>", "<cstdint>", "<limits.h>", "<climits>",
            "<stdbool.h>", "<stddef.h>", "<cstddef>", "<inttypes.h>",
            "<cinttypes>" };

        const std::string target =
            spelled(std::vector<DCToken>(_words.begin() + 1,
                                         _words.end()));

        // each standard header
        for (const char* each : known)
        {
            // this one
            if (squeezed(target) == each)
            {
                return;
            }
        }

        m_note(_number,
               "#include " + target + " is not followed: what it "
               "defines is not known here, and can go in the sheet's "
               "environment");

        return;
    }

    /**
     * @brief Lays a body's text out as it was written.
     *
     * @param[in] _words  the definition's words.
     * @param[in] _from   where the body's tokens begin.
     * @return the text.
     *
     * A body's text with its layout: each line its tokens and the spacing
     * between them, indented as far past the body's first token as it was. A
     * comment inside the body is left out.
     */
    std::string m_layout(
        const std::vector<DCToken>& _words,
        std::size_t                 _from
    ) const
    {
        // nothing from there
        if (_from >= _words.size())
        {
            return std::string();
        }

        const int   base = visual_column(m_text,
                                         _words[_from].offset);
        std::string out;
        int         line = -1;
        std::size_t end  = 0;

        // each token
        for (std::size_t i = _from; i < _words.size(); ++i)
        {
            const DCToken& each = _words[i];

            // the first on a line: indented as it was
            if (each.line != line)
            {
                // not the first line
                if (line != -1)
                {
                    out += '\n';
                }

                const int column = visual_column(m_text,
                                                 each.offset);

                out += std::string(static_cast<std::size_t>(
                                       std::max(0,
                                                column - base)),
                                   ' ');
                line = each.line;
            }
            else
            {
                const std::string_view gap   = m_text.substr(end,
                                                             each.offset - end);
                const bool             plain =
                    (gap.find_first_not_of(" \t") == std::string_view::npos);

                // blanks between them: as wide as they were
                if (plain)
                {
                    const int width = visual_column(m_text,
                                                    each.offset) -
                                      visual_column(m_text,
                                                    end);

                    out += std::string(static_cast<std::size_t>(
                                           std::max(1,
                                                    width)),
                                       ' ');
                }
                else
                {
                    out += ' ';
                }

                // tokens that touched in the file still touch
                if ( (plain) &&
                     (gap.empty()) )
                {
                    out.pop_back();
                }
            }

            out += each.text;
            end = each.offset + each.length;
        }

        return out;
    }

    /**
     * @brief Whether the generator writes a row's value back as it was written.
     *
     * @param[in] _written    the body as the code has it.
     * @param[in] _generated  what the generator would write.
     * @return `true` if the two are the same, blanks aside.
     */
    bool m_fits_written(
        const std::string& _written,
        const std::string& _generated
    ) const
    {
        return (squeezed(_written) == squeezed(_generated));
    }

    /**
     * @brief Takes a definition as the row it can be.
     *
     * @param[in] _macro  the macro read.
     * @param[in] _words  the definition's words.
     * @param[in] _from   where the body's tokens begin.
     * @param[in] _body   the body's text.
     * @return the row.
     *
     * A definition as the row it can be: a literal, bit or range row when the
     * generator would write it back as it was written, a macro row otherwise.
     */
    DRow m_classify(
        const DCMacro&              _macro,
        const std::vector<DCToken>& _words,
        std::size_t                 _from,
        const std::string&          _body
    ) const
    {
        DRow made;
        made.def      = DDefKind::macro;
        made.body     = _body;
        made.params   = _macro.function_like ? params_text(_macro)
                                             : std::string();
        made.callable = ( (_macro.function_like) &&
                          (made.params.empty()) );

        // function-like, or with no body
        if ( (_macro.function_like) ||
             (_from >= _words.size()) )
        {
            return made;
        }

        const std::vector<DCToken> body(_words.begin() +
                                            static_cast<std::ptrdiff_t>(_from),
                                        _words.end());

        // literal  |  ( - literal )  |  ( literal << literal )
        if ( (!m_as_literal(body,
                            made)) &&
             (!m_as_negative(body,
                             made)) )
        {
            (void)m_as_shift(body,
                             _body,
                             made);
        }

        return made;
    }

    /**
     * @brief Takes a body that is one literal as a literal row.
     *
     * @param[in]     _body  the body's tokens.
     * @param[in,out] _made  the row, made a literal when the body is one.
     * @return `true` if it was taken: an integer a row holds, written as the
     *         generator writes it.
     */
    bool m_as_literal(
        const std::vector<DCToken>& _body,
        DRow&                       _made
    ) const
    {
        // not one number
        if ( (_body.size() != 1) ||
             (_body[0].kind != DCClass::number) )
        {
            return false;
        }

        const DCLiteral literal = decode_literal(_body[0],
                                                 m_options.level,
                                                 m_options.model);
        DIntSuffix      suffix  = DIntSuffix::none;
        DRadix          base    = DRadix::hex;

        // not an integer a row holds
        if ( (!m_integer_literal(literal,
                                 suffix,
                                 base)) )
        {
            return false;
        }

        const int digits = (base == DRadix::dec) ? 0 : literal.digits;

        // not written as the generator would
        if (!m_fits_written(_body[0].text,
                            format_literal(literal.value,
                                           64,
                                           base,
                                           suffix,
                                           m_out.result,
                                           false,
                                           digits)))
        {
            return false;
        }

        _made.def     = DDefKind::literal;
        _made.literal = literal.value;
        _made.fmt     = base;
        _made.suf     = suffix;
        _made.digits  = digits;

        return true;
    }

    /**
     * @brief Takes a body that is ( - literal ) as a negative literal row.
     *
     * @param[in]     _body  the body's tokens.
     * @param[in,out] _made  the row, made a literal when the body is one.
     * @return `true` if it was taken: a decimal integer with no suffix, from
     *         1 to the most negative 64-bit number's magnitude.
     */
    bool m_as_negative(
        const std::vector<DCToken>& _body,
        DRow&                       _made
    ) const
    {
        // not ( - number )
        if ( (_body.size() != 4)                 ||
             (!_body[0].is("("))                 ||
             (!_body[1].is("-"))                 ||
             (_body[2].kind != DCClass::number)  ||
             (!_body[3].is(")")) )
        {
            return false;
        }

        const DCLiteral literal = decode_literal(_body[2],
                                                 m_options.level,
                                                 m_options.model);
        DIntSuffix      suffix  = DIntSuffix::none;
        DRadix          base    = DRadix::dec;

        // not a decimal integer with no suffix, or zero, or past the most
        // negative 64-bit number
        if ( (!m_integer_literal(literal,
                                 suffix,
                                 base))    ||
             (base != DRadix::dec)         ||
             (suffix != DIntSuffix::none)  ||
             (literal.value == 0)          ||
             (literal.value > (DU64(1) << 63)) )
        {
            return false;
        }

        _made.def      = DDefKind::literal;
        _made.literal  = DU64(0) - literal.value;
        _made.negative = true;
        _made.fmt      = DRadix::dec;
        _made.suf      = DIntSuffix::none;

        return true;
    }

    /**
     * @brief Takes a body that is ( literal << literal ) as a bit or range row.
     *
     * @param[in]     _body  the body's tokens.
     * @param[in]     _text  the body as the code has it.
     * @param[in,out] _made  the row, made a bit or a range when the body is
     *                       one.
     * @return `true` if it was taken: a run of bits from bit 0 shifted by a
     *         decimal count, within 64 bits, written as the generator writes
     *         it.
     */
    bool m_as_shift(
        const std::vector<DCToken>& _body,
        const std::string&          _text,
        DRow&                       _made
    ) const
    {
        // not ( number << number )
        if ( (_body.size() != 5)                 ||
             (!_body[0].is("("))                 ||
             (_body[1].kind != DCClass::number)  ||
             (!_body[2].is("<<"))                ||
             (_body[3].kind != DCClass::number)  ||
             (!_body[4].is(")")) )
        {
            return false;
        }

        const DCLiteral mask   = decode_literal(_body[1],
                                                m_options.level,
                                                m_options.model);
        const DCLiteral shift  = decode_literal(_body[3],
                                                m_options.level,
                                                m_options.model);
        DIntSuffix      suffix = DIntSuffix::none;
        DRadix          base   = DRadix::hex;
        int             lsb    = 0;
        int             width  = 0;

        // not a run from bit 0, by a decimal count, within 64 bits
        if ( (!m_integer_literal(mask,
                                 suffix,
                                 base))  ||
             (!shift.ok)                 ||
             (!shift.integer)            ||
             (shift.base != 10)          ||
             (shift.value >= 64)         ||
             (!is_run(mask.value,
                      lsb,
                      width))            ||
             (lsb != 0)                  ||
             (static_cast<int>(shift.value) + width > 64) )
        {
            return false;
        }

        const std::string written =
            "(" + format_literal(mask.value,
                                 64,
                                 (mask.value < 10u) ? DRadix::dec
                                                    : DRadix::hex,
                                 suffix,
                                 m_out.result,
                                 false) +
            " << " + format_dec(shift.value) + ")";

        // not written as the generator would
        if (!m_fits_written(_text,
                            written))
        {
            return false;
        }

        _made.fmt = DRadix::shift;
        _made.suf = suffix;

        // one bit, or a range
        if (width == 1)
        {
            _made.def = DDefKind::bit;
            _made.bit = static_cast<int>(shift.value);
        }
        else
        {
            _made.def   = DDefKind::range;
            _made.lsb   = static_cast<int>(shift.value);
            _made.width = width;
        }

        return true;
    }

    /**
     * @brief Whether a literal is an integer a row can hold.
     *
     * @param[in]  _literal  the literal, decoded.
     * @param[out] _suffix   its suffix, as a row writes it.
     * @param[out] _radix    its radix, as a row writes it.
     * @return `true` for an integer with no suffix, u, ul or ull, in a radix
     *         the generator writes at this level.
     */
    bool m_integer_literal(
        const DCLiteral& _literal,
        DIntSuffix&      _suffix,
        DRadix&          _radix
    ) const
    {
        // not an integer, or with a suffix a row has no word for
        if ( (!_literal.ok)          ||
             (!_literal.integer)     ||
             (_literal.overflow)     ||
             (_literal.user_suffix)  ||
             (_literal.size)         ||
             (_literal.bit_precise)  ||
             ( (_literal.longs > 0) &&
               (!_literal.is_unsigned) ) )
        {
            return false;
        }

        _suffix = !_literal.is_unsigned    ? DIntSuffix::none
                : (_literal.longs == 2)    ? DIntSuffix::ull
                : (_literal.longs == 1)    ? DIntSuffix::ul
                                           : DIntSuffix::u;

        // the radix
        switch (_literal.base)
        {
            case 16: _radix = DRadix::hex; break;
            case 10: _radix = DRadix::dec; break;
            case 8:  _radix = DRadix::oct; break;
            case 2:  _radix = DRadix::bin; break;
            default: return false;
        }

        return ( (_radix != DRadix::bin) ||
                 (has_binary_literals(m_options.level)) );
    }

    /**
     * @brief Finds a definition's note.
     *
     * @param[in] _number  the directive's line.
     * @param[in] _line    the directive's tokens, after the `#`.
     * @param[in] _name    the name.
     * @return the note.
     *
     * A definition's note: the comment block just above it, or else a comment
     * on the definition's own line; each read for the name it documents.
     */
    std::string m_note_text(
        int                         _number,
        const std::vector<DCToken>& _line,
        const std::string&          _name
    ) const
    {
        // a block just above it
        if ( (!m_block.empty()) &&
             (m_block_end == _number - 1) )
        {
            const std::string above = brief_text(m_block,
                                                 _name);

            // the block says something of it
            if (!above.empty())
            {
                return above;
            }
        }

        std::vector<std::string> trailing;

        // each token of the line
        for (const DCToken& each : _line)
        {
            // not a comment
            if (each.kind != DCClass::comment)
            {
                continue;
            }

            // each of its lines
            for (const std::string& one : comment_lines(each))
            {
                trailing.push_back(one);
            }
        }

        return brief_text(trailing,
                          _name);
    }

    /**
     * @brief Reads a #define.
     *
     * @param[in] _number  the directive's line.
     * @param[in] _line    the directive's tokens, after the `#`.
     * @param[in] _words   the directive's words.
     *
     * read_define, and the environment told. The include guard's own definition
     * is the generator's. A pending item title that is not this name opens a
     * group. The note is m_note_text's. The row is classified, then placed.
     */
    void m_define(
        int                         _number,
        const std::vector<DCToken>& _line,
        const std::vector<DCToken>& _words
    )
    {
        DCMacro     macro;
        std::size_t from = 0;
        std::string error;

        // it does not read
        if (!read_define(_words,
                         macro,
                         from,
                         error))
        {
            m_note(_number,
                   error);

            return;
        }

        // the include guard's own definition is the generator's
        if ( (!m_guard.empty())  &&
             (!m_guard_read)     &&
             (macro.name == m_guard) )
        {
            m_guard_read = true;
            (void)m_env.define(macro,
                               error);

            return;
        }

        // C refuses it
        if (!m_env.define(macro,
                          error))
        {
            m_note(_number,
                   error);
        }

        // an item titled with another name than this one's is a group
        if (!m_item_title.empty())
        {
            // a title other than this name: a group
            if (m_item_title != macro.name)
            {
                m_open_item(m_item_title);
            }

            m_item_title.clear();
        }

        const std::string text = m_note_text(_number,
                                             _line,
                                             macro.name);

        m_block.clear();

        DRow made = m_classify(macro,
                               _words,
                               from,
                               m_layout(_words,
                                        from));

        made.name = macro.name;
        made.note = text;
        m_noted   = ( (m_noted) ||
                      (!text.empty()) );

        m_place(_number,
                std::move(made));

        return;
    }

    /**
     * @brief Places a row.
     *
     * @param[in]     _number  the directive's line.
     * @param[in,out] _made    the row, moved.
     *
     * A name already placed is replaced in its row, its id kept and its note
     * kept when the new one has none, with a note if the definitions differ. A
     * new name goes into the innermost group open.
     */
    void m_place(
        int    _number,
        DRow&& _made
    )
    {
        ++m_out.definitions;

        const auto existing = m_rows.find(_made.name);

        // defined before
        if (existing != m_rows.end())
        {
            DRow* earlier = find_row(m_out.result,
                                     existing->second);

            // its row
            if (earlier != nullptr)
            {
                // defined otherwise
                if ( (earlier->body != _made.body)      ||
                     (earlier->params != _made.params)  ||
                     (earlier->def != _made.def)        ||
                     (earlier->literal != _made.literal) )
                {
                    m_note(_number,
                           _made.name + " is defined again; the "
                           "later definition is kept");
                }

                const std::string kept = earlier->note;
                const int         id   = earlier->id;

                *earlier    = std::move(_made);
                earlier->id = id;

                // the new one has no note
                if (earlier->note.empty())
                {
                    earlier->note = kept;
                }
            }

            return;
        }

        const int parent = (m_item != 0) ? m_item
                         : (m_sub != 0)  ? m_sub
                                         : m_top;
        const int id     = insert_row(m_out.result,
                                      parent,
                                      -1,
                                      _made);

        m_rows[_made.name] = id;

        return;
    }

    // the end

    /**
     * @brief Finishes the sheet.
     *
     * Untitled groups named, groups with no symbol dropped, the rows counted;
     * briefs are on if any definition had a note, and sections if there are
     * groups. The width is 32 bits, or 64 when a value needs more.
     */
    void m_finish()
    {
        DSheet& made = m_out.result;

        m_name_untitled();
        (void)m_drop_empty(made.root);

        int groups = 0;

        m_walk_rows(made.root,
                    groups);
        m_out.groups = groups;

        made.gen.comments = m_noted;
        made.gen.sections = (groups > 0);

        // code left out
        if (!m_code.empty())
        {
            m_out.skipped = static_cast<int>(m_code.size());
            m_out.notes.push_back(
                format_dec(m_code.size()) + " line(s) of declarations or "
                "code, from line " + std::to_string(*m_code.begin()) +
                ", are not definitions, and were left out");
        }

        // definitions in branches not taken
        if (m_unread > 0)
        {
            m_out.notes.push_back(format_dec(static_cast<DU64>(m_unread)) +
                                  " #define(s) in branches not taken were "
                                  "left out");
        }

        // the width: 32 bits, unless a value needs more
        const DResolution resolved = resolve(made);
        int               highest  = 0;

        // each row
        for (const DResolvedRow& each : resolved.rows)
        {
            // a positive value
            if ( (each.kind == DRowKind::symbol)  &&
                 (each.has_value)                 &&
                 (!each.negative) )
            {
                highest = std::max(highest,
                                   highest_set(each.value) + 1);
            }
        }

        made.width = (highest > 32) ? 64 : 32;
        m_reset_segments(made);

        m_out.ok = (m_out.definitions > 0);

        return;
    }

    /**
     * @brief Clears the sheet's segments: the code says nothing of them.
     *
     * @param[in,out] _sheet  the sheet.
     *
     * No segments: the code says nothing of them.
     */
    void m_reset_segments(
        DSheet& _sheet
    ) const
    {
        _sheet.segments.clear();

        return;
    }

    /**
     * @brief Counts a group's groups, and every symbol by its kind.
     *
     * @param[in]     _group   the group.
     * @param[in,out] _groups  the groups counted.
     *
     * Every group counted, and every symbol by its kind.
     */
    void m_walk_rows(
        const DRow& _group,
        int&        _groups
    )
    {
        // each row
        for (const DRow& child : _group.children)
        {
            // a group: counted, and walked
            if (child.kind == DRowKind::group)
            {
                ++_groups;
                m_walk_rows(child,
                            _groups);

                continue;
            }

            // each kind
            switch (child.def)
            {
                case DDefKind::literal:
                    ++m_out.literals;
                    break;

                case DDefKind::bit:
                case DDefKind::range:
                    ++m_out.allocations;
                    break;

                default:
                    ++m_out.macros;
                    break;
            }
        }

        return;
    }

    /**
     * @brief Takes out the groups below a group that hold no symbol.
     *
     * @param[in,out] _group  the group, its own groups taken out of it.
     * @return `true` if the group holds a symbol at any depth.
     *
     * From the last row back, so erasing one does not move those still to be
     * visited.
     */
    static
    bool m_drop_empty(
        DRow& _group
    )
    {
        bool any = false;

        // each row, the last first
        for (std::size_t i = _group.children.size(); i-- > 0; )
        {
            DRow& child = _group.children[i];

            // a symbol
            if (child.kind == DRowKind::symbol)
            {
                any = true;

                continue;
            }

            // a group holding one
            if (m_drop_empty(child))
            {
                any = true;
            }
            else
            {
                _group.children.erase(_group.children.begin() +
                                      static_cast<std::ptrdiff_t>(i));
            }
        }

        return any;
    }

    /**
     * @brief Lists a group's symbols' names, depth first.
     *
     * @param[in]     _group  the group.
     * @param[in,out] _names  the names, added to.
     *
     * Depth first, each symbol's name in order.
     */
    static
    void m_names_in(
        const DRow&               _group,
        std::vector<std::string>& _names
    )
    {
        // each row
        for (const DRow& child : _group.children)
        {
            // a group, or a symbol
            if (child.kind == DRowKind::group)
            {
                m_names_in(child,
                           _names);
            }
            else
            {
                _names.push_back(child.name);
            }
        }

        return;
    }

    /**
     * @brief Splits a name into its words: the runs between underscores.
     *
     * @param[in] _name  the name.
     * @return the words.
     *
     * The runs between underscores; empty runs are none.
     */
    static
    std::vector<std::string> m_words_of(
        const std::string& _name
    )
    {
        std::vector<std::string> out;
        std::string              current;

        // each character
        for (char each : _name)
        {
            // an underscore: a word's end
            if (each == '_')
            {
                // a word before it
                if (!current.empty())
                {
                    out.push_back(current);
                }

                current.clear();

                continue;
            }

            current += each;
        }

        // the last word
        if (!current.empty())
        {
            out.push_back(current);
        }

        return out;
    }

    /**
     * @brief Names the groups no heading named.
     *
     * A group no heading named takes the words its names begin with, past those
     * every name in the file begins with - INTERVAL for D_INTERVAL_A_MEETS_B
     * and its kin - or, when they share none, the words most of them begin
     * with, or else its place.
     */
    void m_name_untitled()
    {
        std::vector<std::string> all;

        m_names_in(m_out.result.root,
                   all);

        // the words every name begins with
        std::size_t common = all.empty() ? 0 : m_words_of(all.front()).size();

        // each name
        for (const std::string& name : all)
        {
            const std::vector<std::string> words = m_words_of(name);
            const std::vector<std::string> first = m_words_of(all.front());
            std::size_t                    same  = 0;

            // the words it shares with the first
            while ( (same < common)        &&
                    (same < words.size())  &&
                    (same < first.size())  &&
                    (words[same] == first[same]) )
            {
                ++same;
            }

            common = same;
        }

        int ordinal = 0;

        // each section
        for (const DRow& child : m_out.result.root.children)
        {
            // not a group
            if (child.kind != DRowKind::group)
            {
                continue;
            }

            ++ordinal;

            // named by a heading
            if (std::find(m_untitled.begin(),
                          m_untitled.end(),
                          child.id) == m_untitled.end())
            {
                continue;
            }

            std::vector<std::string> names;
            m_names_in(child,
                       names);

            const std::string title = m_shared_words(names,
                                                     common);
            DRow*             group = find_row(m_out.result,
                                               child.id);

            // the group, named
            if (group != nullptr)
            {
                group->name = title.empty()
                                  ? "section " + std::to_string(ordinal)
                                  : title;
            }
        }

        return;
    }

    /**
     * @brief Finds the longest run of words that more than half of the names
     *        begin with.
     *
     * @param[in] _names  the names.
     * @param[in] _skip   how many words are passed over first.
     * @return the words.
     *
     * the longest run of words, past the first _skip, that more than half of
     * the names begin with.
     */
    static
    std::string m_shared_words(
        const std::vector<std::string>& _names,
        std::size_t                     _skip
    )
    {
        // no names
        if (_names.empty())
        {
            return std::string();
        }

        std::map<std::string, int> counts;

        // each name
        for (const std::string& name : _names)
        {
            const std::vector<std::string> words = m_words_of(name);
            std::string                    run;

            // every prefix of the name's words, past the skipped ones
            for (std::size_t i = _skip;
                 ( (i < words.size()) &&
                   // a name's last word is its own, not its group's,
                   // unless the group is that name alone
                   ( (i + 1 < words.size()) ||
                     (_names.size() == 1) ) );
                 ++i)
            {
                run += (run.empty() ? "" : "_") + words[i];
                ++counts[run];
            }
        }

        const int   all = static_cast<int>(_names.size());
        std::string every;
        std::string most;

        // each run, counted
        for (const auto& each : counts)
        {
            // every name's, and longer
            if ( (each.second == all) &&
                 (each.first.size() > every.size()) )
            {
                every = each.first;
            }

            // most names', and longer
            if ( (each.second * 2 > all) &&
                 (each.first.size() > most.size()) )
            {
                most = each.first;
            }
        }

        return every.empty() ? most : every;
    }

    std::string_view            m_text;
    const DImportOptions&       m_options;
    DImported&                  m_out;
    DCEnv                       m_env;
    DCBranches                  m_branches;
    const std::vector<DCToken>* m_tokens = nullptr;

    // groups: the current section, its current subsection and item
    int              m_top       = 0;
    int              m_sub       = 0;
    int              m_item      = 0;
    std::string      m_item_title;
    bool             m_item_next = false;
    std::vector<int> m_untitled;

    std::vector<std::string> m_block;
    int                      m_block_end = -10;
    DReading                 m_reading   = DReading::nothing;
    int                      m_last_line = -10;

    // definitions
    std::map<std::string, int> m_rows;
    std::string                m_guard;
    bool                       m_guard_read = false;
    int                        m_unread     = 0;
    std::set<int>              m_code;
    bool                       m_noted      = false;
};

/**
 * @brief Finds the prefix and suffix the names directly inside a group take.
 *
 * @param[in]  _sheet       the sheet.
 * @param[in]  _resolution  the sheet's resolution.
 * @param[in]  _group       the group's id.
 * @param[out] _prefix      receives the prefix.
 * @param[out] _suffix      receives the suffix.
 */
void
affixes_inside(
    const DSheet&      _sheet,
    const DResolution& _resolution,
    int                _group,
    std::string&       _prefix,
    std::string&       _suffix
)
{
    const DRow*         group    = find_row(_sheet,
                                            _group);
    const DResolvedRow* resolved = _resolution.find(_group);

    // the sheet's top, or a group it does not have
    if ( (_group == 0)       ||
         (group == nullptr)  ||
         (resolved == nullptr) )
    {
        _prefix = _sheet.prefix;
        _suffix = _sheet.suffix;

        return;
    }

    // an isolated group: the sheet's affixes and its own
    if (group->isolate)
    {
        _prefix = _sheet.prefix + group->prefix;
        _suffix = group->suffix + _sheet.suffix;

        return;
    }

    _prefix = resolved->prefix;
    _suffix = resolved->suffix;

    return;
}

/**
 * @brief Gives one row's definition to another: everything that says what the
 *        symbol is, not where it is or what it is called.
 *
 * @param[in,out] _row   the row given it.
 * @param[in]     _from  the row it comes from.
 */
void
take_definition(
    DRow&       _row,
    const DRow& _from
)
{
    _row.def      = _from.def;
    _row.bit      = _from.bit;
    _row.lsb      = _from.lsb;
    _row.width    = _from.width;
    _row.literal  = _from.literal;
    _row.negative = _from.negative;
    _row.digits   = _from.digits;
    _row.expr     = _from.expr;
    _row.params   = _from.params;
    _row.body     = _from.body;
    _row.callable = _from.callable;
    _row.fmt      = _from.fmt;
    _row.suf      = _from.suf;

    // a note to take
    if (!_from.note.empty())
    {
        _row.note = _from.note;
    }

    return;
}

/**
 * @brief Finds or makes the group a merged group's rows go into.
 *
 * @param[in,out] _into    the sheet.
 * @param[in]     _parent  the target group's id.
 * @param[in,out] _index   where a new one goes; moved on.
 * @param[in]     _group   the merged group.
 * @return its id.
 *
 * The group a merged group's rows go into: the last of the same name directly
 * in the target, or a new one, empty, inserted at the index, which then moves
 * on.
 */
int
group_for(
    DSheet&     _into,
    int         _parent,
    int&        _index,
    const DRow& _group
)
{
    const DRow* parent = find_row(_into,
                                  _parent);
    int         found  = 0;

    // the target holds rows
    if (parent != nullptr)
    {
        // each of its rows: the last group of the same name
        for (const DRow& each : parent->children)
        {
            // a group of the same name
            if ( (each.kind == DRowKind::group) &&
                 (each.name == _group.name) )
            {
                found = each.id;
            }
        }
    }

    // one there
    if (found != 0)
    {
        return found;
    }

    DRow made = _group;

    made.children.clear();

    const int id = insert_row(_into,
                              _parent,
                              _index,
                              made);

    // at an index: the next after it
    if (_index >= 0)
    {
        ++_index;
    }

    return id;
}

/**
 * @brief Makes a merged symbol with its name local to where it lands, so that
 *        its macro name stays what it was.
 *
 * @param[in]     _into    the sheet merged into.
 * @param[in]     _before  the resolution of the sheet before the merge.
 * @param[in]     _parent  the id of the group they land in.
 * @param[in]     _symbol  the symbol.
 * @param[in,out] _out     what the merge says it did.
 * @return the row.
 *
 * A merged symbol with its name made local to where it lands, so that its macro
 * name stays what it was; one without the affixes of where it goes keeps its
 * name, and a note says what its macro name becomes.
 */
DRow
local_row(
    const DSheet&      _into,
    const DResolution& _before,
    int                _parent,
    const DRow&        _symbol,
    DMerged&           _out
)
{
    std::string prefix;
    std::string suffix;
    DRow        made = _symbol;

    affixes_inside(_into,
                   _before,
                   _parent,
                   prefix,
                   suffix);

    // the name made local, so the macro name stays what it was
    if ( (made.name.size() > prefix.size() + suffix.size())  &&
         (made.name.compare(0,
                            prefix.size(),
                            prefix) == 0)                    &&
         (made.name.compare(made.name.size() - suffix.size(),
                            suffix.size(),
                            suffix) == 0) )
    {
        made.name = made.name.substr(prefix.size(),
                                     made.name.size() - prefix.size() -
                                         suffix.size());
    }
    else if ( (!prefix.empty()) ||
              (!suffix.empty()) )
    {
        _out.notes.push_back(_symbol.name + " does not have the affixes of "
                             "where it goes; its macro name becomes " +
                             prefix + _symbol.name + suffix);
    }

    return made;
}

/**
 * @brief Merges a group's rows into a sheet.
 *
 * @param[in,out] _into    the sheet merged into.
 * @param[in]     _before  the resolution of the sheet before the merge.
 * @param[in]     _parent  the id of the group they land in.
 * @param[in]     _index   the index they go in at.
 * @param[in]     _from    the group merged.
 * @param[in,out] _out     what the merge says it did.
 *
 * A group's rows go into a group of the same name, or a new one. A symbol whose
 * name the sheet resolved before takes the new definition in place; a new one
 * goes in at the index, its name made local to where it lands.
 */
void
merge_into(
    DSheet&            _into,
    const DResolution& _before,
    int                _parent,
    int                _index,
    const DRow&        _from,
    DMerged&           _out
)
{
    // each row
    for (const DRow& child : _from.children)
    {
        // a group: its rows, merged into the group for it
        if (child.kind == DRowKind::group)
        {
            merge_into(_into,
                       _before,
                       group_for(_into,
                                 _parent,
                                 _index,
                                 child),
                       -1,
                       child,
                       _out);

            continue;
        }

        const auto existing = _before.by_full.find(child.name);
        DRow*      earlier  = (existing != _before.by_full.end())
                                  ? find_row(_into,
                                             existing->second)
                                  : nullptr;

        // a name the sheet has, in its row: the new definition
        if (earlier != nullptr)
        {
            take_definition(*earlier,
                            child);
            ++_out.updated;
            _out.ids.push_back(earlier->id);

            continue;
        }

        const int id = insert_row(_into,
                                  _parent,
                                  _index,
                                  local_row(_into,
                                            _before,
                                            _parent,
                                            child,
                                            _out));

        // at an index: the next after it
        if (_index >= 0)
        {
            ++_index;
        }

        ++_out.added;
        _out.ids.push_back(id);
    }

    return;
}

}  // anonymous namespace

/*
import_code
  A DImporter over the text, run once.
*/
DImported
import_code(
    std::string_view      _text,
    const DImportOptions& _options
)
{
    DImported out;
    DImporter pass(_text,
                   _options,
                   out);

    pass.run();

    return out;
}

/*
looks_like_sheet
  A byte-order mark and blanks passed over; a sheet's file is a JSON object.
*/
bool
looks_like_sheet(
    std::string_view _text
)
{
    std::size_t at = 0;

    // a byte-order mark first
    if ( (_text.size() >= 3)                              &&
         (static_cast<unsigned char>(_text[0]) == 0xEFu)  &&
         (static_cast<unsigned char>(_text[1]) == 0xBBu)  &&
         (static_cast<unsigned char>(_text[2]) == 0xBFu) )
    {
        at = 3;
    }

    // blanks
    while ( (at < _text.size()) &&
            (std::isspace(static_cast<unsigned char>(_text[at]))) )
    {
        ++at;
    }

    return ( (at < _text.size()) &&
             (_text[at] == '{') );
}

/*
merge_rows
  Resolved before, so names already in the sheet are found by their macro names.
A symbol as the target puts the rows beside it, in its group; an id the sheet
does not have, at its top.
*/
DMerged
merge_rows(
    DSheet&       _into,
    int           _parent,
    const DSheet& _from
)
{
    DMerged           out;
    const DResolution before = resolve(_into);
    const DRow*       target = find_row(_into,
                                        _parent);
    int               parent = _parent;
    int               index  = -1;

    // a symbol: beside it, in its group
    if ( (target != nullptr) &&
         (target->kind == DRowKind::symbol) )
    {
        const DRow* holder = parent_of(_into,
                                       _parent);

        parent = (holder != nullptr) ? holder->id : 0;

        // in a group
        if (holder != nullptr)
        {
            // each of its rows
            for (std::size_t i = 0; i < holder->children.size(); ++i)
            {
                // the symbol
                if (holder->children[i].id == _parent)
                {
                    index = static_cast<int>(i) + 1;
                }
            }
        }
    }
    else if (target == nullptr)
    {
        parent = 0;
    }

    merge_into(_into,
               before,
               parent,
               index,
               _from.root,
               out);

    return out;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
