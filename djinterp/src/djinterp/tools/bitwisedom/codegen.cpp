/*******************************************************************************
* djinterp [cpp][tools]                                              codegen.cpp
*
* The C/C++ header generator.
*   The header is built as a list of lines. A first walk over the tree
* numbers the groups the way the style guide numbers a header's structure -
* top-level groups are sections, their groups subsections, theirs items -
* and that numbering serves both the table of contents and the section
* banners, so the two cannot disagree. A second walk writes each group's
* symbols: a brief, the macro, and the macros its templates make for it.
*   A macro is laid out as the style guide lays one out: on one line when
* it fits; otherwise its head alone and its body below, indented, every
* line but the last ending in a backslash at the 80th column. A body
* written over several lines keeps them, and their indentation; a head too
* long for its line spreads its parameters one to a line, aligned after its
* parenthesis.
*
*
* path:      /src/djinterp/tools/bitwisedom/codegen.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.11.25
*******************************************************************************/
#include <djinterp/tools/bitwisedom/codegen.hpp>  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::find, std::max, std::min
#include <cctype>     // std::isalnum, std::isdigit, std::toupper
#include <cstddef>    // std::size_t
#include <utility>    // std::move
// bitwisedom
#include <djinterp/tools/bitwisedom/expr.hpp>  // parse_expression, print_c


namespace bitwisedom
{

namespace
{

// LINE
//   constant: the line length the style guide holds a header to.
const std::size_t LINE = 80;

// RULE_EQUALS / RULE_DASHES
//   constants: a section's and a subsection's delimiter lines.
const std::string RULE_EQUALS = "//" + std::string(78,
                                                   '=');
const std::string RULE_DASHES = "//" + std::string(78,
                                                   '-');

// DHeading
//   struct: one numbered group - its number, its depth and its title.
struct DHeading
{
    int         id    = 0;
    int         depth = 0;
    std::string number;
    std::string title;
    std::string note;
};

// DWriter
//   class: one header being written.
class DWriter
{
public:
    /**
     * @brief Makes a writer of a sheet's header.
     *
     * @param[in]     _sheet       the sheet.
     * @param[in]     _resolution  the sheet's resolution.
     * @param[in]     _date        the date the banner is written with.
     * @param[in,out] _out         the output.
     * @param[in]     _scope       the rows asked for; nullptr for the whole
     *                             sheet.
     *
     * Keeps the sheet, its resolution, the date and the output, and the rows
     * asked for, if not the whole sheet; works out the style, the language, the
     * form and the word once, and notes now what the level cannot give.
     */
    DWriter(
        const DSheet&           _sheet,
        const DResolution&      _resolution,
        const std::string&      _date,
        DGenerated&             _out,
        const std::vector<int>* _scope = nullptr
    )
        : m_sheet(_sheet),
          m_res(_resolution),
          m_gen(_sheet.gen),
          m_date(_date),
          m_out(_out),
          m_scope(_scope)
    {
        m_djinterp  = (m_gen.style == DGenStyle::djinterp);
        m_cpp       = is_cpp(m_gen.level);
        m_constants = ( (m_gen.form == DGenForm::constants) &&
                        (m_cpp) );
        m_wide      = is_wide(m_sheet.width);
        m_word      = word_bits(m_sheet);
        m_bitset    = bitset_prefix(m_sheet);

        // constants are a C++ form; C keeps its macros
        if ( (m_gen.form == DGenForm::constants) &&
             (!m_cpp) )
        {
            m_note("constants are a C++ form; a C header gets macros");
        }

        // C++98 has no 64-bit type of its own
        if ( (m_constants)                     &&
             (m_gen.level == DStandard::cpp98) &&
             (m_sheet.width > 32)              &&
             (!m_wide) )
        {
            m_note("C++98 has no long long; a constant wider than 32 bits is "
                   "a long, which holds it only where long has 64 bits "
                   "(LP64: not Windows, nor a 32-bit target)");
        }
    }

    /**
     * @brief Writes the header.
     *
     * The groups numbered first, for the contents. Then, for the whole sheet,
     * the banner, the contents and the guard; the preamble, the groups and
     * their symbols, the namespace closed; trailing empty lines cut, and the
     * guard's end two lines below the last definition. Rows asked for alone get
     * only their definitions.
     */
    void run()
    {
        const bool whole = (m_scope == nullptr);

        m_number_groups(m_sheet.root,
                        0,
                        std::string());

        // the whole sheet, with a banner
        if ( (whole) &&
             (m_gen.banner) )
        {
            m_write_banner();
        }

        // the whole sheet, its contents, in the djinterp style with sections
        if ( (whole)          &&
             (m_djinterp)     &&
             (m_gen.sections) &&
             (!m_headings.empty()) )
        {
            m_write_contents();
        }

        const std::string guard = m_gen.guard_name.empty()
                                      ? derive_guard(m_gen.file_name)
                                      : m_gen.guard_name;

        // the whole sheet, guarded
        if ( (whole) &&
             (m_gen.guard) )
        {
            // by #pragma once, or by a macro
            if (m_gen.pragma_once)
            {
                m_line("#pragma once");
            }
            else
            {
                m_line("#ifndef " + guard);
                m_line("#define " + guard + " 1");
            }

            m_blank();
        }

        // the whole sheet: its preamble
        if (whole)
        {
            m_write_preamble();
        }

        m_write_group(m_sheet.root,
                      0,
                      whole);

        // the whole sheet's namespace, closed
        if ( (whole)       &&
             (m_constants) &&
             (!m_gen.name_space.empty()) )
        {
            m_blank();
            m_line("}  // namespace " + m_gen.name_space);
        }

        // the file ends two empty lines after its last definition
        while ( (!m_lines.empty()) &&
                (m_lines.back().empty()) )
        {
            m_lines.pop_back();
        }

        // the guard's end, two lines below
        if ( (whole)       &&
             (m_gen.guard) &&
             (!m_gen.pragma_once) )
        {
            m_blank();
            m_blank();
            m_line("#endif  // " + guard);
        }

        // each line, into the text
        for (const std::string& each : m_lines)
        {
            m_out.text += each;
            m_out.text += '\n';
        }

        return;
    }

private:
    // basics

    /**
     * @brief Writes one line, as it is.
     *
     * @param[in] _text  the text.
     *
     * One line, as it is.
     */
    void m_line(
        const std::string& _text
    )
    {
        m_lines.push_back(_text);

        return;
    }

    /**
     * @brief Ends a line with its continuation backslash in the last column.
     *
     * @param[in] _text  the text.
     * @return the line.
     *
     * a line with its continuation backslash in the last column.
     */
    static
    std::string m_continued(
        const std::string& _text
    )
    {
        const std::size_t pad = (_text.size() + 2 <= LINE)
                                    ? (LINE - 1 - _text.size())
                                    : 1;

        return _text + std::string(pad,
                                   ' ') + "\\";
    }

    /**
     * @brief Cuts a macro body, where it is too long for one line, at the
     *        places a reader would break it.
     *
     * @param[in] _body  the macro's body.
     * @param[in] _room  the room on a line.
     * @return the pieces.
     *
     * a macro body cut, where it is too long for one line, at the places a
     * reader would break it: just after an operator between two spaces, or
     * after a comma, inside the body's parentheses or braces. Each piece runs
     * as far as it can; of the places that keep it within the room, the one
     * nearest the outside is taken, so "(A | B | C)" becomes "(A | B |" and "
     * C)", and an initializer breaks between its words.
     *
     * Long on purpose: it is one algorithm, whose finding of the places to
     * break and choice among them share their state.
     */
    static
    std::vector<std::string> m_split_body(
        const std::string& _body,
        std::size_t        _room
    )
    {
        std::vector<std::string> pieces;

        // short enough already
        if (_body.size() <= _room)
        {
            pieces.push_back(_body);

            return pieces;
        }

        // the places a piece may end: just past "op " or ", ", by depth
        std::vector<std::size_t> cuts;
        std::vector<int>         depths;
        int                      depth = 0;

        // each character, for where a piece may end
        for (std::size_t i = 0; i < _body.size(); ++i)
        {
            const char each = _body[i];

            depth += ( (each == '(') ||
                       (each == '{') ) ? 1 : 0;
            depth -= ( (each == ')') ||
                       (each == '}') ) ? 1 : 0;

            const bool op    = ( (each == ' ')          &&
                                 (i + 2 < _body.size()) &&
                                 (_body[i + 2] == ' ')  &&
                                 (std::string("|&^+*").find(_body[i + 1]) !=
                                  std::string::npos) );
            const bool comma = ( (each == ',')          &&
                                 (i + 1 < _body.size()) &&
                                 (_body[i + 1] == ' ') );

            // an operator or a comma inside the brackets
            if ( (depth >= 1) &&
                 ( (op) ||
                   (comma) ) )
            {
                cuts.push_back(op ? (i + 2) : (i + 1));
                depths.push_back(depth);
            }
        }

        std::size_t start = 0;

        // piece by piece, while the rest is too long
        while (_body.size() - start > _room)
        {
            // of the cuts within the room, the shallowest, then the last
            std::size_t best       = 0;
            int         best_depth = 0;

            // each cut
            for (std::size_t c = 0; c < cuts.size(); ++c)
            {
                // behind the start, or past the room
                if ( (cuts[c] <= start) ||
                     (cuts[c] - start > _room) )
                {
                    continue;
                }

                // the first, or one no deeper
                if ( (best == 0) ||
                     (depths[c] <= best_depth) )
                {
                    best       = cuts[c];
                    best_depth = depths[c];
                }
            }

            // no cut within the room: the first past it, if there is one
            if (best == 0)
            {
                // each cut
                for (std::size_t cut : cuts)
                {
                    // the first past the start
                    if (cut > start)
                    {
                        best = cut;

                        break;
                    }
                }
            }

            // no cut at all: the rest as one piece
            if (best == 0)
            {
                break;
            }

            pieces.push_back(_body.substr(start,
                                          best - start));
            start = best + 1;
        }

        pieces.push_back(_body.substr(start));

        return pieces;
    }

    /**
     * @brief Writes "#define head body" on one line if it fits; otherwise the
     *        head alone, and the body below it.
     *
     * @param[in] _head    the head.
     * @param[in] _body    the macro's body.
     * @param[in] _column  the column values align to.
     *
     * "#define head body" on one line if it fits; otherwise the head alone, and
     * the body below it, indented, over as many lines as it needs, every line
     * but the last ending in a backslash.
     */
    void m_definition(
        const std::string& _head,
        const std::string& _body,
        std::size_t        _column
    )
    {
        m_definition(std::vector<std::string>{ _head },
                     _body,
                     _column);

        return;
    }

    /**
     * @brief Lays a macro body's lines out below its head, indented.
     *
     * @param[in] _body  the macro's body.
     * @return the lines.
     *
     * A macro body's lines below its head, indented: a body over lines of its
     * own keeps them, their trailing blanks and an empty last line dropped; a
     * one-line body is cut by m_split_body, its later pieces aligned after the
     * brace or parenthesis that opens it.
     */
    static
    std::vector<std::string> m_body_pieces(
        const std::string& _body
    )
    {
        std::vector<std::string> pieces;

        // a body over lines of its own: each kept
        if (_body.find('\n') != std::string::npos)
        {
            std::size_t at = 0;

            // each line
            while (at <= _body.size())
            {
                const std::size_t end  = _body.find('\n',
                                                    at);
                const std::size_t stop = (end == std::string::npos)
                                             ? _body.size()
                                             : end;
                std::string       one  = _body.substr(at,
                                                      stop - at);

                // its trailing blanks
                while ( (!one.empty()) &&
                        ( (one.back() == ' ') ||
                          (one.back() == '\t') ) )
                {
                    one.pop_back();
                }

                pieces.push_back("    " + one);

                // the last line
                if (end == std::string::npos)
                {
                    break;
                }

                at = end + 1;
            }

            // an empty last line would end the macro on a backslash
            while ( (pieces.size() > 1) &&
                    (pieces.back() == "    ") )
            {
                pieces.pop_back();
            }
        }
        else
        {
            // an initializer's words align after its brace, an expression's
            // after its parenthesis
            const bool                     braced =
                (_body.compare(0,
                               2,
                               "{ ") == 0);
            const std::string              rest   = braced ? "      "
                                                           : "     ";
            const std::vector<std::string> cut    =
                m_split_body(_body,
                             braced ? (LINE - 8) : (LINE - 6));

            // each piece, the later ones aligned
            for (std::size_t i = 0; i < cut.size(); ++i)
            {
                pieces.push_back(((i == 0) ? "    " : rest) + cut[i]);
            }
        }

        return pieces;
    }

    /**
     * @brief Writes a definition as m_definition does, for a head already laid
     *        out over several lines.
     *
     * @param[in] _head    the head's lines.
     * @param[in] _body    the macro's body.
     * @param[in] _column  the column values align to.
     *
     * the same, for a head already laid out over several lines.
     */
    void m_definition(
        const std::vector<std::string>& _head,
        const std::string&              _body,
        std::size_t                     _column
    )
    {
        const bool lines = (_body.find('\n') != std::string::npos);

        // one line of head and a one-line body
        if ( (_head.size() == 1) &&
             (!lines) )
        {
            const std::string single = _body.empty()
                                           ? _head.front()
                                           : m_padded(_head.front(),
                                                      _column) +
                                                 _body;

            // it fits, aligned
            if (single.size() <= LINE)
            {
                m_line(single);

                return;
            }

            // not aligned, but on one line
            if (_head.front().size() + 1 + _body.size() <= LINE)
            {
                m_line(_head.front() + " " + _body);

                return;
            }
        }

        // the head, then the body below it
        for (std::size_t i = 0; i < _head.size(); ++i)
        {
            // the head's last line, with no body
            if ( (i + 1 == _head.size()) &&
                 (_body.empty()) )
            {
                m_line(_head[i]);

                return;
            }

            m_line(m_continued(_head[i]));
        }

        const std::vector<std::string> pieces = m_body_pieces(_body);

        // each line
        for (std::size_t i = 0; i < pieces.size(); ++i)
        {
            // all but the last: a backslash
            if (i + 1 < pieces.size())
            {
                m_line(m_continued(pieces[i]));
            }
            else
            {
                m_line(pieces[i]);
            }
        }

        return;
    }

    /**
     * @brief Lays out "#define NAME(a, b)" on one line, or its parameters one
     *        to a line.
     *
     * @param[in] _name    the name.
     * @param[in] _params  the parameters, as written.
     * @return the head's lines.
     *
     * "#define NAME(a, b)" on one line, or - when that and its backslash would
     * pass the 80th column - its parameters one to a line, aligned after the
     * parenthesis, as the style guide spreads them.
     */
    static
    std::vector<std::string> m_macro_head(
        const std::string& _name,
        const std::string& _params
    )
    {
        const std::string whole = "#define " + _name + "(" + _params + ")";

        // it fits on one line
        if (whole.size() + 2 <= LINE)
        {
            return { whole };
        }

        std::vector<std::string> params;
        std::size_t              at = 0;

        // each parameter between commas
        while (at <= _params.size())
        {
            const std::size_t comma = _params.find(',',
                                                   at);
            const std::size_t end   = (comma == std::string::npos)
                                          ? _params.size()
                                          : comma;
            std::string       one   = _params.substr(at,
                                                     end - at);
            const std::size_t first = one.find_first_not_of(' ');

            one = (first == std::string::npos) ? std::string()
                                               : one.substr(first);

            // its trailing blanks
            while ( (!one.empty()) &&
                    (one.back() == ' ') )
            {
                one.pop_back();
            }

            params.push_back(one);

            // the last parameter
            if (comma == std::string::npos)
            {
                break;
            }

            at = comma + 1;
        }

        const std::string        open = "#define " + _name + "(";
        const std::string        indent(open.size(),
                                        ' ');
        std::vector<std::string> out;

        // each parameter, the later ones aligned after the parenthesis
        for (std::size_t i = 0; i < params.size(); ++i)
        {
            out.push_back(((i == 0) ? open : indent) + params[i] +
                          ((i + 1 < params.size()) ? "," : ")"));
        }

        return out;
    }

    /**
     * @brief Pads a head to a column, or one space past it.
     *
     * @param[in] _head    the head.
     * @param[in] _column  the column values align to.
     * @return the head padded.
     *
     * _head, then spaces to _column - or one space when it is past it.
     */
    std::string m_padded(
        const std::string& _head,
        std::size_t        _column
    ) const
    {
        const std::size_t pad =
            ( (m_gen.align) &&
              (_head.size() + 1 < _column) ) ? (_column - _head.size())
                                             : 1;

        return _head + std::string(pad,
                                   ' ');
    }

    /**
     * @brief Writes one empty line.
     *
     * One empty line.
     */
    void m_blank()
    {
        m_lines.emplace_back();

        return;
    }

    /**
     * @brief Sets a definition over several lines apart, without briefs,
     *        between empty lines.
     *
     * @param[in] _first  its first line.
     *
     * without briefs, a definition over several lines stands between empty
     * lines, as one stands between briefs: _first is its first line.
     */
    void m_set_apart(
        std::size_t _first
    )
    {
        // a line before it that is no empty line or rule
        if ( (_first > 0)                               &&
             (!m_lines[_first - 1].empty())             &&
             (m_lines[_first - 1].compare(0,
                                          4,
                                          "//==") != 0) &&
             (m_lines[_first - 1].compare(0,
                                          4,
                                          "//--") != 0) )
        {
            m_lines.insert(m_lines.begin() +
                               static_cast<std::ptrdiff_t>(_first),
                           std::string());
        }

        m_blank();

        return;
    }

    /**
     * @brief Keeps a note for the caller, each once, in the order first given.
     *
     * @param[in] _text  the note.
     *
     * Each note once, kept for the caller in the order first given.
     */
    void m_note(
        const std::string& _text
    )
    {
        // each note once
        for (const std::string& each : m_noted)
        {
            // noted already
            if (each == _text)
            {
                return;
            }
        }

        m_noted.push_back(_text);
        m_out.notes.push_back(_text);

        return;
    }

    /**
     * @brief Lays words out over lines of at most LINE characters.
     *
     * @param[in] _text   the text.
     * @param[in] _first  the first line's start.
     * @param[in] _rest   the rest's.
     *
     * words laid out over lines of at most LINE characters: the first line
     * starts with _first, the rest with _rest, each followed by a space before
     * its first word.
     */
    void m_wrap(
        const std::string& _text,
        const std::string& _first,
        const std::string& _rest
    )
    {
        std::string current = _first;
        bool        fresh   = true;
        std::size_t at      = 0;

        // word by word
        while (at < _text.size())
        {
            // the next word, and the blanks before it
            while ( (at < _text.size()) &&
                    (_text[at] == ' ') )
            {
                ++at;
            }

            const std::size_t start = at;

            // to the word's end
            while ( (at < _text.size()) &&
                    (_text[at] != ' ') )
            {
                ++at;
            }

            // no more words
            if (start == at)
            {
                break;
            }

            const std::string word      = _text.substr(start,
                                                       at - start);
            const std::string candidate = current + " " + word;

            // a word that would run past the line starts the next one
            if ( (!fresh) &&
                 (candidate.size() > LINE) )
            {
                m_line(current);
                current = _rest + " " + word;
            }
            else
            {
                current = candidate;
            }

            fresh = false;
        }

        m_line(current);

        return;
    }

    /**
     * @brief Writes the style guide's two-line comment over a definition.
     *
     * @param[in] _name      the name.
     * @param[in] _category  its category.
     * @param[in] _text      the text.
     *
     * the style guide's two-line comment over a definition.
     */
    void m_brief(
        const std::string& _name,
        const std::string& _category,
        const std::string& _text
    )
    {
        // no briefs
        if (!m_gen.comments)
        {
            return;
        }

        // the guide's brief, or plain comment lines
        if (m_djinterp)
        {
            m_line("// " + _name);
            m_wrap(_text,
                   "//   " + _category + ":",
                   "//");
        }
        else if (!_text.empty())
        {
            m_wrap(_text,
                   "//",
                   "//");
        }

        return;
    }

    // literals

    /**
     * @brief Gives the radix the level allows.
     *
     * @param[in] _wanted  what the sheet asks for.
     * @return the radix; hex, with a note, for binary where the level has none.
     *
     * Binary literals are C23's and C++14's; any other level gets hex, with a
     * note.
     */
    DRadix m_level_radix(
        DRadix _wanted
    )
    {
        // binary, at a level with no binary literals
        if ( (_wanted == DRadix::bin) &&
             (!has_binary_literals(m_gen.level)) )
        {
            m_note(std::string("binary literals need C23 or C++14; ") +
                   standard_name(m_gen.level) + " gets hexadecimal");

            return DRadix::hex;
        }

        return _wanted;
    }

    /**
     * @brief Gives the suffix the level allows.
     *
     * @param[in] _wanted  what the sheet asks for.
     * @return the suffix; ul, with a note, for unsigned long long in C++98.
     *
     * unsigned long long is not C++98's; that level gets ul, with a note that
     * says where it holds 64 bits.
     */
    DIntSuffix m_level_suffix(
        DIntSuffix _wanted
    )
    {
        // ull, at a level with no long long
        if ( (_wanted == DIntSuffix::ull) &&
             (!has_long_long(m_gen.level)) )
        {
            m_note(std::string(standard_name(m_gen.level)) +
                   " has no unsigned long long; ull is written as ul" +
                   ((m_sheet.width > 32)
                      ? ", which holds 64 bits only where long does (LP64: "
                        "not Windows, nor a 32-bit target)"
                      : ""));

            return DIntSuffix::ul;
        }

        return _wanted;
    }

    /**
     * @brief Writes a literal at the sheet's width, with the row's radix and
     *        suffix as the level allows them.
     *
     * @param[in] _value   the value.
     * @param[in] _row     the resolved row.
     * @param[in] _pad     whether it is padded to the width.
     * @param[in] _digits  the least count of digits; 0 for none.
     * @return the literal.
     *
     * format_literal at the sheet's width, with the row's radix and suffix as
     * the level allows them.
     */
    std::string m_literal(
        DU64                _value,
        const DResolvedRow& _row,
        bool                _pad,
        int                 _digits = 0
    )
    {
        return format_literal(_value,
                              m_sheet.width,
                              m_level_radix(_row.fmt),
                              m_level_suffix(_row.suf),
                              m_sheet,
                              _pad,
                              _digits);
    }

    /**
     * @brief Writes (mask << lsb), the shift radix's spelling of a run.
     *
     * @param[in] _mask  the mask.
     * @param[in] _lsb   the shift.
     * @param[in] _row   the resolved row.
     * @return the text.
     *
     * (mask << lsb), the shift radix's spelling of a run.
     */
    std::string m_shifted(
        DU64                _mask,
        int                 _lsb,
        const DResolvedRow& _row
    )
    {
        // a mask of one digit reads as one: (1u << 3), (7u << 4)
        const std::string mask = format_literal(_mask,
                                                m_sheet.width,
                                                (_mask < 10u) ? DRadix::dec
                                                              : DRadix::hex,
                                                m_level_suffix(_row.suf),
                                                m_sheet,
                                                false);

        return "(" + mask + " << " + format_dec(static_cast<DU64>(_lsb)) +
               ")";
    }

    // a wide sheet's C

    /**
     * @brief Says the type of one of a wide sheet's words, as a constant holds
     *        it.
     *
     * @return the type.
     *
     * the C or C++ type of one of a wide sheet's words, as a constant holds it.
     */
    std::string m_word_type() const
    {
        // C++11 on: the fixed-width type
        if ( (m_cpp) &&
             (m_gen.level >= DStandard::cpp11) )
        {
            return "std::uint" + format_dec(static_cast<DU64>(m_word)) +
                   "_t";
        }

        // the word's unsigned type
        switch (m_word)
        {
            case 8:  return "unsigned char";
            case 16: return "unsigned short";
            case 64: return has_long_long(m_gen.level) ? "unsigned long long"
                                                       : "unsigned long";
            default: return "unsigned int";
        }
    }

    /**
     * @brief Says the cast a word is written back through.
     *
     * @return the cast.
     *
     * the cast a word is written back through: the carrier narrowed to the
     * word, which says the narrowing is meant.
     */
    std::string m_word_cast() const
    {
        // a cast for a word narrower than an int
        switch (m_word)
        {
            case 8:  return "(unsigned char)";
            case 16: return "(unsigned short)";
            case 32: return "(unsigned int)";
            default: return std::string();
        }
    }

    /**
     * @brief Says the type a field is moved in, across words: the widest
     *        unsigned type the level has.
     *
     * @return the type.
     *
     * the type a field is moved in, across words: the widest unsigned type the
     * level has.
     */
    std::string m_carrier() const
    {
        return has_long_long(m_gen.level) ? "unsigned long long"
                                          : "unsigned long";
    }

    /**
     * @brief Writes bits as a literal as wide as a width needs.
     *
     * @param[in] _bits   the bits.
     * @param[in] _width  the width.
     * @return the literal.
     *
     * _bits as a literal as wide as _width bits needs: unsigned to 32 bits,
     * unsigned long long past them.
     */
    std::string m_mask_literal(
        DU64 _bits,
        int  _width
    )
    {
        return format_literal(_bits,
                              _width,
                              DRadix::hex,
                              (_width <= 32) ? DIntSuffix::u
                                             : m_level_suffix(DIntSuffix::ull),
                              m_sheet,
                              true,
                              0);
    }

    /**
     * @brief Says how many words a wide sheet's arrays have.
     *
     * @return how many.
     *
     * how many words a wide sheet's arrays have.
     */
    int m_words_of() const
    {
        return (m_sheet.width + m_word - 1) / m_word;
    }

    /**
     * @brief Writes a bit's number, as a wide sheet names a place.
     *
     * @param[in] _bit  the bit.
     * @param[in] _row  the resolved row.
     * @return the text.
     *
     * a bit's number, as a wide sheet names a place: plainly, or in the shift
     * radix as its word and its place in the word.
     */
    std::string m_position(
        int                 _bit,
        const DResolvedRow& _row
    ) const
    {
        // the shift radix: word and place
        if (_row.fmt == DRadix::shift)
        {
            return "(" + format_dec(static_cast<DU64>(_bit / m_word)) + " * " +
                   format_dec(static_cast<DU64>(m_word)) + " + " +
                   format_dec(static_cast<DU64>(_bit % m_word)) + ")";
        }

        return format_dec(static_cast<DU64>(_bit));
    }

    /**
     * @brief Writes a set of bits as the words of an array, lowest first.
     *
     * @param[in] _bits  the bits.
     * @return the initializer.
     *
     * a set of bits as the words of an array, lowest first.
     */
    std::string m_initializer(
        const DWide& _bits
    )
    {
        const int   words = m_words_of();
        std::string out   = "{ ";

        // each word, lowest first
        for (int k = 0; k < words; ++k)
        {
            out += m_mask_literal(_bits.field(k * m_word,
                                              m_word),
                                  m_word);
            out += (k + 1 < words) ? ", " : " }";
        }

        return out;
    }

    /**
     * @brief Whether a symbol of a wide sheet is a set of bits, written as an
     *        array's initializer, rather than a number.
     *
     * @param[in] _row     the symbol, resolved.
     * @param[in] _source  the symbol's row.
     * @return `true` in a wide sheet for an expression, or for a positive
     *         literal wider than any integer.
     */
    bool m_is_array(
        const DResolvedRow& _row,
        const DRow&         _source
    ) const
    {
        return ( (m_wide) &&
                 ( (_source.def == DDefKind::expression) ||
                   ( (_source.def == DDefKind::literal) &&
                     (!_source.negative)                &&
                     (_row.bits.highest() >= INTEGER_WIDTH) ) ) );
    }

    /**
     * @brief Writes the expression that reads a field out of an array.
     *
     * @param[in] _lsb    the field's lowest bit.
     * @param[in] _width  the field's width.
     * @param[in] _array  the array's name.
     * @return the expression.
     *
     * The expression that reads _width bits from _lsb out of the array _array:
     * within one word, the word shifted down and masked; across words, each
     * word widened to the carrier, moved to its place in the field, and the
     * whole masked.
     */
    std::string m_field_get(
        int                _lsb,
        int                _width,
        const std::string& _array
    )
    {
        const int         first = _lsb / m_word;
        const int         last  = (_lsb + _width - 1) / m_word;
        const std::string mask  = m_mask_literal(width_mask(_width),
                                                 _width);

        // word: one word of the array
        auto word = [&_array](int _index)
        {
            return "(" + _array + ")[" +
                   format_dec(static_cast<DU64>(_index)) + "]";
        };

        // within one word
        if (first == last)
        {
            const int shift = _lsb % m_word;

            return "(" +
                   ( (shift == 0) ? word(first)
                                  : "(" + word(first) + " >> " +
                                        format_dec(static_cast<DU64>(shift)) +
                                        ")" ) +
                   " & " + mask + ")";
        }

        std::string parts;

        // each word the field touches
        for (int k = first; k <= last; ++k)
        {
            const int         offset = k * m_word - _lsb;
            const std::string part   = "((" + m_carrier() + ")" + word(k) + ")";

            parts += (parts.empty() ? "" : " | ");
            parts += (offset < 0)  ? "(" + part + " >> " +
                                         format_dec(static_cast<DU64>(
                                             -offset)) + ")"
                   : (offset == 0) ? part
                                   : "(" + part + " << " +
                                         format_dec(static_cast<DU64>(
                                             offset)) + ")";
        }

        return "((" + parts + ") & " + mask + ")";
    }

    /**
     * @brief Writes the expression that writes a value into a field of an
     *        array.
     *
     * @param[in] _lsb    the field's lowest bit.
     * @param[in] _width  the field's width.
     * @param[in] _array  the array's name.
     * @param[in] _value  the value, as written.
     * @return the expression.
     *
     * The expression that writes _value into _width bits from _lsb of the array
     * _array: each word the field touches has its part of the field cleared and
     * the value's bits for it put in, the words written one after another with
     * commas.
     */
    std::string m_field_put(
        int                _lsb,
        int                _width,
        const std::string& _array,
        const std::string& _value
    )
    {
        const int   first = _lsb / m_word;
        const int   last  = (_lsb + _width - 1) / m_word;
        std::string out;

        // each word the field touches
        for (int k = first; k <= last; ++k)
        {
            const int         low   = std::max(_lsb,
                                               k * m_word) - k * m_word;
            const int         high  = std::min(_lsb + _width,
                                               (k + 1) * m_word) -
                                      k * m_word;
            const std::string mask  = m_mask_literal(range_mask(low,
                                                                high - low),
                                                     m_word);
            const int         move  = _lsb - k * m_word;
            const std::string value = "((" + m_carrier() + ")(" + _value + "))";
            const std::string moved =
                (move > 0)  ? "(" + value + " << " +
                                  format_dec(static_cast<DU64>(move)) + ")"
              : (move < 0)  ? "(" + value + " >> " +
                                  format_dec(static_cast<DU64>(-move)) + ")"
                            : value;
            const std::string word  = "(" + _array + ")[" +
                                      format_dec(static_cast<DU64>(k)) + "]";

            out += (out.empty() ? "" : ", ");
            out += word + " = " + m_word_cast() + "((" + word + " & ~" + mask +
                   ") | (" + moved + " & " + mask + "))";
        }

        return "(" + out + ")";
    }

    /**
     * @brief Says the macro name a name in an expression or a body stands for.
     *
     * @param[in] _name  the name.
     * @param[in] _from  the id of the row it is named from.
     * @return the macro name.
     *
     * the macro name a name in an expression or a body stands for.
     */
    std::string m_full_name_of(
        const std::string& _name,
        int                _from
    )
    {
        std::string error;
        const int   id = find_name(m_res,
                                   _name,
                                   _from,
                                   error);

        // no such symbol
        if (id == 0)
        {
            m_note("'" + _name + "' names no symbol; written as it is");

            return _name;
        }

        return m_res.find(id)->full;
    }

    /**
     * @brief Writes a row's expression as C.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the text.
     *
     * print_c over the parsed expression: names as their macro names, numbers
     * as the row's literals, values looked up for folding.
     */
    std::string m_expression_text(
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        const DExpression parsed = parse_expression(_source.expr);

        return print_c(parsed,
                       [this, &_row](const std::string& _name)
                       {
                           return m_full_name_of(_name,
                                                 _row.id);
                       },
                       [this, &_row](DU64 _value)
                       {
                           return m_literal(_value,
                                            _row,
                                            false);
                       },
                       [this, &_row](const std::string& _name,
                                     DU64&              _value,
                                     std::string&       _error)
                       {
                           const int id = find_name(m_res,
                                                    _name,
                                                    _row.id,
                                                    _error);

                           // no such symbol
                           if (id == 0)
                           {
                               return false;
                           }

                           _value = m_res.find(id)->value;

                           return true;
                       });
    }

    /**
     * @brief Writes a symbol's value.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the text.
     *
     * A wide sheet's symbols are places and numbers, and sets of bits as
     * initializers; a macro is written elsewhere. A narrow sheet's bits, ranges
     * and values are literals or shifts by the row's radix; a negative literal
     * is the number it is, in parentheses; an expression is printed as C.
     *
     * Long on purpose: a dispatch over the row's kind, each case one C
     * spelling.
     */
    std::string m_value_text(
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        const bool shift = (_row.fmt == DRadix::shift);

        // a wide sheet's symbols are places and numbers, and sets of bits
        if (m_wide)
        {
            // each kind, in a wide sheet
            switch (_source.def)
            {
                case DDefKind::bit:
                case DDefKind::range:
                    return m_position(_row.span_lsb,
                                      _row);

                // the bits its field holds, as the field's _GET reads them
                case DDefKind::field_value:
                    return format_literal(_row.bits.field(_row.span_lsb,
                                                          _row.span_width),
                                          _row.span_width,
                                          m_level_radix(_row.fmt),
                                          m_level_suffix(_row.suf),
                                          m_sheet,
                                          m_gen.pad);

                case DDefKind::literal:
                    // a negative literal: the number
                    if (_source.negative)
                    {
                        return "(" + format_signed(static_cast<DI64>(
                                         _source.literal.low())) + ")";
                    }

                    return m_is_array(_row,
                                      _source)
                               ? m_initializer(_row.bits)
                               : m_literal(_row.value,
                                           _row,
                                           false,
                                           _source.digits);

                case DDefKind::expression:
                    return m_initializer(_row.bits);

                case DDefKind::macro:
                    break;
            }

            return std::string();
        }

        // each kind, in a narrow sheet
        switch (_source.def)
        {
            case DDefKind::bit:
                return shift ? m_shifted(1u,
                                         _row.span_lsb,
                                         _row)
                             : m_literal(_row.value,
                                         _row,
                                         m_gen.pad);

            case DDefKind::range:
                return shift ? m_shifted(width_mask(_row.span_width),
                                         _row.span_lsb,
                                         _row)
                             : m_literal(_row.value,
                                         _row,
                                         m_gen.pad);

            case DDefKind::field_value:
                return shift ? m_shifted(_row.value >> _row.span_lsb,
                                         _row.span_lsb,
                                         _row)
                             : m_literal(_row.value,
                                         _row,
                                         m_gen.pad);

            case DDefKind::literal:
            {
                const DI64 number = sign_extend(_row.value,
                                                m_sheet.width);
                int        lsb    = 0;
                int        width  = 0;

                // a negative literal is written as the number it is
                if ( (_source.negative) &&
                     (number < 0) )
                {
                    return "(" + format_signed(number) + ")";
                }

                // the shift radix, and a run of bits
                if ( (shift) &&
                     (is_run(_row.value,
                             lsb,
                             width)) )
                {
                    return m_shifted(width_mask(width),
                                     lsb,
                                     _row);
                }

                return m_literal(_row.value,
                                 _row,
                                 m_gen.pad,
                                 _source.digits);
            }

            case DDefKind::expression:
                return m_expression_text(_row,
                                         _source);

            case DDefKind::macro:
                break;
        }

        return std::string();
    }

    // templates

    /**
     * @brief Whether a template is written beside a symbol.
     *
     * @param[in] _made    the template.
     * @param[in] _source  the symbol's row.
     * @return `true` for a template that is on, made for the symbol's kind, and
     *         for the sheet's - a wide sheet's for a sheet wider than an
     *         integer, the others for the rest.
     */
    bool m_applies(
        const DMacroTemplate& _made,
        const DRow&           _source
    ) const
    {
        return ( (_made.enabled)        &&
                 (_made.wide == m_wide) &&
                 ((_made.applies & applies_bit(_source.def)) != 0) );
    }

    /**
     * @brief Whether a template's name, parameters or body has a placeholder.
     *
     * @param[in] _made  the template.
     * @param[in] _key   the placeholder, with its braces.
     * @return `true` if any of the three holds it.
     */
    static
    bool m_uses(
        const DMacroTemplate& _made,
        const std::string&    _key
    )
    {
        return ( (_made.name.find(_key) != std::string::npos)   ||
                 (_made.params.find(_key) != std::string::npos) ||
                 (_made.body.find(_key) != std::string::npos) );
    }

    /**
     * @brief Says what {MASK} is for a row.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the text.
     *
     * What {MASK} is for a row: its own macro name; a value's, its field's
     * name, or its bits when it has no field - in a wide sheet, its bits in the
     * word it begins in.
     */
    std::string m_value_mask(
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        // not a value: its own name
        if (_source.def != DDefKind::field_value)
        {
            return _row.full;
        }

        const DResolvedRow* field = m_res.find(_row.field);
        const int           shift = ( (m_wide) &&
                                      (_row.span_lsb >= 0) )
                                        ? (_row.span_lsb % m_word)
                                        : 0;

        return (field != nullptr)
                   ? field->full
               : m_wide
                   ? m_mask_literal(range_mask(shift,
                                               std::min(_row.span_width,
                                                        m_word - shift)),
                                    m_word)
                   : m_literal(range_mask(_row.span_lsb,
                                          _row.span_width),
                               _row,
                               false);
    }

    /**
     * @brief Adds a wide sheet's placeholders for a row.
     *
     * @param[in]     _row    the resolved row.
     * @param[in,out] _table  the placeholders.
     *
     * A wide sheet's placeholders for a row: the word a span begins in and
     * where in it, its bits there, and a field read and written, where an
     * integer carries the field; and the array macros' prefix.
     */
    void m_wide_placeholders(
        const DResolvedRow&                               _row,
        std::vector<std::pair<const char*, std::string>>& _table
    )
    {
        // a span to place
        if (_row.span_lsb >= 0)
        {
            const int           lsb   = _row.span_lsb;
            const int           shift = lsb % m_word;
            const int           here  = std::min(_row.span_width,
                                                 m_word - shift);
            const DResolvedRow* field = m_res.find(_row.field);

            _table.push_back({ "{FIELD}", (field != nullptr) ? field->full
                                                             : _row.full });
            _table.push_back({ "{WORD}",
                               format_dec(static_cast<DU64>(lsb / m_word)) });
            _table.push_back({ "{WORD_SHIFT}",
                               format_dec(static_cast<DU64>(shift)) });
            _table.push_back({ "{WORD_MASK}",
                               m_mask_literal(range_mask(shift,
                                                         here),
                                              m_word) });
            _table.push_back({ "{WORD_BITS}",
                               format_dec(static_cast<DU64>(m_word)) });

            // a field an integer carries
            if (_row.span_width <= INTEGER_WIDTH)
            {
                _table.push_back({ "{GET}",
                                   m_field_get(lsb,
                                               _row.span_width,
                                               "a") });
                _table.push_back({ "{PUT}",
                                   m_field_put(lsb,
                                               _row.span_width,
                                               "a",
                                               "v") });
            }
        }

        _table.push_back({ "{BITSET}", m_bitset });

        return;
    }

    /**
     * @brief Replaces every placeholder in a template's text for a row.
     *
     * @param[in] _text    the text.
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the text.
     *
     * A table of every placeholder's text for the row, a wide sheet's too, each
     * replaced wherever it is; text that has none is passed over.
     */
    std::string m_substitute(
        const std::string&  _text,
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        std::vector<std::pair<const char*, std::string>> table = {
            { "{NAME}",   _row.full },
            { "{LOCAL}",  _row.local },
            { "{VALUE}",  m_value_text(_row,
                                       _source) },
            { "{MASK}",   m_value_mask(_row,
                                       _source) },
            { "{SHIFT}",  format_signed(_row.span_lsb) },
            { "{WIDTH}",  format_signed(_row.span_width) },
            { "{BIT}",    format_signed(_row.span_lsb) },
            { "{PREFIX}", _row.prefix },
            { "{SUFFIX}", _row.suffix } };

        std::string out = _text;

        // a wide sheet's own
        if (m_wide)
        {
            m_wide_placeholders(_row,
                                table);
        }

        // each placeholder
        for (const std::pair<const char*, std::string>& each : table)
        {
            const std::string key = each.first;

            // not in the text
            if (out.find(key) == std::string::npos)
            {
                continue;
            }

            // each place it is
            for (std::size_t at = out.find(key);
                 at != std::string::npos;
                 at = out.find(key,
                               at + each.second.size()))
            {
                out.replace(at,
                            key.size(),
                            each.second);
            }
        }

        return out;
    }

    /**
     * @brief Writes a macro row's body, its {name} placeholders as macro names.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the body.
     *
     * a macro row's body with {name} placeholders as macro names.
     */
    std::string m_body_text(
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        std::vector<std::string> unknown;
        const std::string        out = macro_body(m_res,
                                                  _source,
                                                  &unknown);

        // each name that is no symbol
        for (const std::string& each : unknown)
        {
            m_note("{" + each + "} in " + _row.full + " names no symbol; "
                   "written as it is");
        }

        return out;
    }

    // definitions

    /**
     * @brief Says the C++ type of a constant of a width.
     *
     * @param[in] _bits    the width.
     * @param[in] _signed  whether it is signed.
     * @return the type.
     *
     * the C++ type of a constant _bits wide: the fixed-width type that holds
     * it - or, in C++98, which has no long long, a long, as wide as it gets.
     */
    std::string m_type_of(
        int  _bits,
        bool _signed
    ) const
    {
        const int bits = (_bits <= 8)  ? 8
                       : (_bits <= 16) ? 16
                       : (_bits <= 32) ? 32
                                       : 64;

        // C++98: no fixed-width types
        if (m_gen.level == DStandard::cpp98)
        {
            return _signed ? "long" : "unsigned long";
        }

        return std::string("std::") + (_signed ? "int" : "uint") +
               format_dec(static_cast<DU64>(bits)) + "_t";
    }

    /**
     * @brief Says the C++ type of a constant at the sheet's width.
     *
     * @param[in] _signed  whether it is signed.
     * @return the type.
     *
     * m_type_of at the sheet's width.
     */
    std::string m_type_for(
        bool _signed
    ) const
    {
        return m_type_of(m_sheet.width,
                         _signed);
    }

    /**
     * @brief Says the C++ type of a symbol's constant.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the type.
     *
     * the C++ type of a symbol's constant: a narrow sheet's are as wide as the
     * sheet; a wide sheet's places are ints, its values as wide as their
     * fields, and its arrays arrays of its words.
     */
    std::string m_constant_type(
        const DResolvedRow& _row,
        const DRow&         _source
    ) const
    {
        const bool negative = ( (_source.def == DDefKind::literal) &&
                                (_source.negative) );

        // a narrow sheet: the sheet's width
        if (!m_wide)
        {
            return m_type_for(negative);
        }

        // each kind, in a wide sheet
        switch (_source.def)
        {
            case DDefKind::bit:
            case DDefKind::range:
                return "int";

            case DDefKind::field_value:
                return m_type_of(_row.span_width,
                                 false);

            case DDefKind::literal:
                // a set of bits: the words' type
                if (m_is_array(_row,
                               _source))
                {
                    return m_word_type();
                }

                return negative ? m_type_of(INTEGER_WIDTH,
                                            true)
                                : m_type_of(std::max(1,
                                                     _row.bits.highest() + 1),
                                            false);

            case DDefKind::expression:
                return m_word_type();

            case DDefKind::macro:
                break;
        }

        return m_type_for(false);
    }

    /**
     * @brief Writes one object-like definition: a macro, or a constant of a
     *        type.
     *
     * @param[in] _name    the name.
     * @param[in] _value   its value, as written.
     * @param[in] _type    its type, in the C++ constants form.
     * @param[in] _column  the column values align to.
     * @param[in] _array   whether it is an array of the sheet's words.
     *
     * one object-like definition: a macro, or in the C++ constants form a
     * constant of _type - an array of the sheet's words when _array says so.
     */
    void m_define(
        const std::string& _name,
        const std::string& _value,
        const std::string& _type,
        std::size_t        _column,
        bool               _array = false
    )
    {
        // C++ constants, not macros
        if (m_constants)
        {
            const char* qualifier =
                (m_gen.level >= DStandard::cpp17) ? "inline constexpr "
              : (m_gen.level >= DStandard::cpp11) ? "constexpr "
                                                 : "const ";

            const std::string declarator = _array ? _name + "[" + m_bitset +
                                                        "WORDS]"
                                                  : _name;
            const std::string head = std::string(qualifier) + _type + " " +
                                     declarator + " =";
            const std::string whole = head + " " + _value + ";";

            // a long constant breaks after its equals sign
            if (whole.size() <= LINE)
            {
                m_line(whole);
            }
            else if (!_array)
            {
                m_line(head);
                m_line("    " + _value + ";");
            }
            else
            {
                // and a long initializer between its words, aligned
                const std::vector<std::string> cut =
                    m_split_body(_value + ";",
                                 LINE - 6);

                m_line(head);

                // each piece, the later ones aligned
                for (std::size_t i = 0; i < cut.size(); ++i)
                {
                    m_line(((i == 0) ? "    " : "      ") + cut[i]);
                }
            }

            return;
        }

        m_definition("#define " + _name,
                     _value,
                     _column);

        return;
    }

    /**
     * @brief Writes one function-like macro.
     *
     * @param[in] _name    the name.
     * @param[in] _params  the parameters, as written.
     * @param[in] _body    the macro's body.
     * @param[in] _column  the column values align to.
     *
     * one function-like macro.
     */
    void m_function_macro(
        const std::string& _name,
        const std::string& _params,
        const std::string& _body,
        std::size_t        _column
    )
    {
        m_definition(m_macro_head(_name,
                                  _params),
                     _body,
                     _column);

        return;
    }

    /**
     * @brief Describes a row for its brief.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @return the text.
     *
     * The row's own note, ended with a full stop; else what it is, by kind: its
     * bits, a value with its field and encoding, a literal's number, an
     * expression's text. A wide sheet's places, numbers and arrays say so.
     */
    std::string m_describe(
        const DResolvedRow& _row,
        const DRow&         _source
    )
    {
        // the row's own note
        if (!_source.note.empty())
        {
            std::string text = _source.note;

            // with no full stop
            if (text.back() != '.')
            {
                text += '.';
            }

            return text;
        }

        const std::string span =
            (_row.span_width == 1)
                ? "bit " + format_signed(_row.span_lsb)
                : "bits " + format_signed(_row.span_lsb) + ".." +
                      format_signed(_row.span_lsb + _row.span_width - 1);

        // a wide sheet's symbols are places, numbers and arrays
        if (m_wide)
        {
            // each kind, in a wide sheet
            switch (_source.def)
            {
                case DDefKind::bit:
                    return span + ", by its number.";

                case DDefKind::range:
                    return span + ", by its lowest bit's number.";

                case DDefKind::literal:
                    // a set of bits
                    if (m_is_array(_row,
                                   _source))
                    {
                        return runs_text(_row.bits,
                                         4) + ", as an array's "
                               "initializer.";
                    }

                    break;

                case DDefKind::expression:
                    return _source.expr + ", as an array's initializer.";

                default:
                    break;
            }
        }

        // each kind
        switch (_source.def)
        {
            case DDefKind::bit:
                return span + ".";

            case DDefKind::range:
                return span + ", as a mask.";

            case DDefKind::field_value:
            {
                const DResolvedRow* field = m_res.find(_row.field);
                const std::string   owner =
                    (field != nullptr) ? field->local : std::string("field");

                return owner + " = " + format_signed(_row.number) + " (" +
                       encoding_name(_source.enc) + ", " + span + ")" +
                       (m_wide ? ", as its field holds it." : ".");
            }

            case DDefKind::literal:
                return "the value " +
                       (_source.negative
                            ? format_signed(sign_extend(_row.value,
                                                        m_sheet.width))
                            : format_dec(_row.value)) + ".";

            case DDefKind::expression:
                return _source.expr + ".";

            case DDefKind::macro:
                break;
        }

        return std::string();
    }

    /**
     * @brief Says the column a group's values align to: past its longest name.
     *
     * @param[in] _group  the group.
     * @return the column.
     *
     * the column a group's values align to: past its longest name.
     */
    std::size_t m_column_for(
        const DRow& _group
    ) const
    {
        std::size_t longest = 0;

        // each row of the group
        for (const DRow& child : _group.children)
        {
            const DResolvedRow* each = m_res.find(child.id);

            // not a resolved symbol
            if ( (each == nullptr) ||
                 (child.kind != DRowKind::symbol) )
            {
                continue;
            }

            // a macro's head is its name and its parameters; one whose
            // body takes lines of its own aligns with nothing
            if (child.def == DDefKind::macro)
            {
                // a body on one line
                if (child.body.find('\n') == std::string::npos)
                {
                    longest = std::max(longest,
                                       each->full.size() +
                                           (function_like(child)
                                                ? child.params.size() + 2
                                                : 0));
                }

                continue;
            }

            longest = std::max(longest,
                               each->full.size());

            // a range's templates are longer than its name
            for (const DMacroTemplate& made : m_gen.templates)
            {
                // each template it has
                if (m_applies(made,
                              child))
                {
                    longest = std::max(longest,
                                       each->full.size() + made.name.size() +
                                           made.params.size());
                }
            }
        }

        return std::min<std::size_t>(std::string("#define ").size() +
                                         longest + 2,
                                     48);
    }

    /**
     * @brief Writes a macro row as it is, object-like or function-like.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @param[in] _column  the column values align to.
     *
     * A macro row as it is, object-like or function-like. Without briefs, one
     * over several lines is set apart.
     */
    void m_write_macro(
        const DResolvedRow& _row,
        const DRow&         _source,
        std::size_t         _column
    )
    {
        m_brief(_row.full,
                "macro",
                m_describe(_row,
                           _source));

        const std::size_t before = m_lines.size();

        // object-like, or function-like
        if (!function_like(_source))
        {
            m_definition("#define " + _row.full,
                         m_body_text(_row,
                                     _source),
                         _column);
        }
        else
        {
            m_function_macro(_row.full,
                             _source.params,
                             m_body_text(_row,
                                         _source),
                             _column);
        }

        ++m_out.macros;

        // with briefs: an empty line after it
        if (m_gen.comments)
        {
            m_blank();
        }
        else if (m_lines.size() > before + 1)
        {
            m_set_apart(before);
        }

        return;
    }

    /**
     * @brief Writes the templates that apply to a symbol, after its constant.
     *
     * @param[in] _row     the resolved row.
     * @param[in] _source  the row's source in the sheet.
     * @param[in] _column  the column values align to.
     *
     * Each template that applies to a symbol, after its constant: one that
     * needs a field no integer carries is left out, with a note. A template is
     * a macro even beside C++ constants, as it may name the symbol it is
     * written for.
     */
    void m_write_templates(
        const DResolvedRow& _row,
        const DRow&         _source,
        std::size_t         _column
    )
    {
        // each template
        for (const DMacroTemplate& made : m_gen.templates)
        {
            // not for this symbol
            if (!m_applies(made,
                           _source))
            {
                continue;
            }

            // no integer carries a range wider than one
            if ( (_row.span_width > INTEGER_WIDTH) &&
                 ( (m_uses(made,
                           "{GET}")) ||
                   (m_uses(made,
                           "{PUT}")) ) )
            {
                m_note(m_substitute(made.name,
                                    _row,
                                    _source) + " is left out: " +
                       _row.full + " spans " +
                       format_dec(static_cast<DU64>(_row.span_width)) +
                       " bits, more than any integer holds");

                continue;
            }

            const std::string name = m_substitute(made.name,
                                                  _row,
                                                  _source);
            const std::string body = m_substitute(made.body,
                                                  _row,
                                                  _source);

            // a brief, set apart
            if ( (m_djinterp) &&
                 (m_gen.comments) )
            {
                m_blank();
            }

            m_brief(name,
                    made.params.empty() ? "constant" : "macro",
                    m_substitute(made.note,
                                 _row,
                                 _source) + ".");

            // a constant, or a function-like template
            if (made.params.empty())
            {
                m_definition("#define " + name,
                             body,
                             _column);
            }
            else
            {
                m_function_macro(name,
                                 made.params,
                                 body,
                                 _column);
            }

            ++m_out.macros;
        }

        return;
    }

    /**
     * @brief Writes a symbol.
     *
     * @param[in] _source  the row.
     * @param[in] _column  the column values align to.
     *
     * A symbol in error is left out, and the notes say why. A macro is written
     * as it is; anything else as a constant, then its templates.
     */
    void m_write_symbol(
        const DRow& _source,
        std::size_t _column
    )
    {
        const DResolvedRow* found = m_res.find(_source.id);

        // not resolved
        if (found == nullptr)
        {
            return;
        }

        const DResolvedRow& each = *found;

        // a symbol in error stays out, and the notes say why
        if (!each.error.empty())
        {
            ++m_out.skipped;
            m_note("left out " + each.full + ": " + each.error);

            return;
        }

        // a macro, as it is
        if (_source.def == DDefKind::macro)
        {
            m_write_macro(each,
                          _source,
                          _column);

            return;
        }

        m_brief(each.full,
                "constant",
                m_describe(each,
                           _source));
        m_define(each.full,
                 m_value_text(each,
                              _source),
                 m_constant_type(each,
                                 _source),
                 _column,
                 m_is_array(each,
                            _source));
        ++m_out.macros;
        m_write_templates(each,
                          _source,
                          _column);

        // with briefs, an empty line after; without, a group's definitions
        // sit together
        if (m_gen.comments)
        {
            m_blank();
        }

        return;
    }

    // structure

    /**
     * @brief Numbers every group that will be written: the first walk.
     *
     * @param[in] _group   the group.
     * @param[in] _depth   the group's depth.
     * @param[in] _prefix  its parent's number.
     *
     * the first walk: every group that will be written, numbered.
     */
    void m_number_groups(
        const DRow&        _group,
        int                _depth,
        const std::string& _prefix
    )
    {
        int ordinal = 0;

        // symbols straight under the sheet open a section of their own
        if ( (_depth == 0)           &&
             (m_has_symbols(_group)) &&
             (m_has_groups(_group)) )
        {
            ++ordinal;

            DHeading made;
            made.id     = 0;
            made.depth  = 0;
            made.number = "1";
            made.title  = m_upper(m_sheet.title.empty() ? "symbols"
                                                        : m_sheet.title);
            m_headings.push_back(made);
        }

        // each row of the group
        for (const DRow& child : _group.children)
        {
            // not a group, or not written
            if ( (child.kind != DRowKind::group) ||
                 (!child.emit) )
            {
                continue;
            }

            ++ordinal;

            DHeading made;
            made.id     = child.id;
            made.depth  = _depth;
            made.number = _prefix + format_dec(static_cast<DU64>(ordinal));
            made.title  = (_depth == 0) ? m_upper(m_display(child))
                                        : m_display(child);
            made.note   = child.note;
            m_headings.push_back(made);

            // the guide numbers three levels; deeper groups are comments
            if (_depth < 2)
            {
                m_number_groups(child,
                                _depth + 1,
                                made.number + ".");
            }
        }

        return;
    }

    /**
     * @brief Whether a group holds a symbol of its own.
     *
     * @param[in] _group  the group.
     * @return `true` if one of its rows is a symbol.
     */
    bool m_has_symbols(
        const DRow& _group
    ) const
    {
        // each row
        for (const DRow& child : _group.children)
        {
            // a symbol
            if (child.kind == DRowKind::symbol)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Whether a group holds a group.
     *
     * @param[in] _group  the group.
     * @return `true` if one of its rows is a group.
     */
    bool m_has_groups(
        const DRow& _group
    ) const
    {
        // each row
        for (const DRow& child : _group.children)
        {
            // a group
            if (child.kind == DRowKind::group)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Upper-cases each character.
     *
     * @param[in] _text  the text.
     * @return the text.
     *
     * Each character upper-cased.
     */
    static
    std::string m_upper(
        const std::string& _text
    )
    {
        std::string out = _text;

        // each character
        for (char& each : out)
        {
            each = static_cast<char>(
                std::toupper(static_cast<unsigned char>(each)));
        }

        return out;
    }

    /**
     * @brief Says a group's name for a heading.
     *
     * @param[in] _group  the group.
     * @return its name, or "group" for one with none.
     *
     * Its name, or "group" for one with none.
     */
    static
    std::string m_display(
        const DRow& _group
    )
    {
        return _group.name.empty() ? std::string("group")
                                   : _group.name;
    }

    /**
     * @brief The heading numbered for a group.
     *
     * @param[in] _id  the group's id.
     * @return the heading, or `nullptr` for a group with none.
     */
    const DHeading* m_heading_for(
        int _id
    ) const
    {
        // each heading
        for (const DHeading& each : m_headings)
        {
            // the group's
            if (each.id == _id)
            {
                return &each;
            }
        }

        return nullptr;
    }

    /**
     * @brief Writes a heading at its level.
     *
     * @param[in] _heading  the heading.
     *
     * The guide's three levels: a section between = rules, two empty lines
     * before and after; a subsection's number padded to seven columns over a -
     * rule; an item's number, and its title on the line below. A note follows
     * its heading.
     */
    void m_write_heading(
        const DHeading& _heading
    )
    {
        // a section
        if (_heading.depth == 0)
        {
            // two empty lines before a section, however the last ended
            if (!m_lines.empty())
            {
                // empty lines past two, cut
                while ( (m_lines.size() >= 2)    &&
                        (m_lines.back().empty()) &&
                        (m_lines[m_lines.size() - 2].empty()) )
                {
                    m_lines.pop_back();
                }

                // two empty lines
                while ( (m_lines.size() < 2)      ||
                        (!m_lines.back().empty()) ||
                        (!m_lines[m_lines.size() - 2].empty()) )
                {
                    m_blank();
                }
            }

            m_line(RULE_EQUALS);
            m_line("// " + _heading.number + ".  " + _heading.title);
            m_line(RULE_EQUALS);

            // with a note
            if (!_heading.note.empty())
            {
                m_wrap(_heading.note,
                       "//",
                       "//");
            }

            m_blank();
            m_blank();

            return;
        }

        // a subsection
        if (_heading.depth == 1)
        {
            std::string number = _heading.number;
            number.resize(std::max<std::size_t>(number.size() + 1,
                                                7),
                          ' ');

            m_line("// " + number + _heading.title);
            m_line(RULE_DASHES);

            // with a note
            if (!_heading.note.empty())
            {
                m_wrap(_heading.note,
                       "//",
                       "//");
            }

            return;
        }

        m_line("// " + _heading.number);
        m_line("// " + _heading.title);

        // with a note
        if (!_heading.note.empty())
        {
            m_wrap(_heading.note,
                   "//",
                   "//");
        }

        return;
    }

    /**
     * @brief Whether a row is one of those asked for.
     *
     * @param[in] _id  the row's id.
     * @return `true` if it is, or if the whole sheet is being written.
     */
    bool m_chosen(
        int _id
    ) const
    {
        return ( (m_scope == nullptr) ||
                 (std::find(m_scope->begin(),
                            m_scope->end(),
                            _id) !=
                  m_scope->end()) );
    }

    /**
     * @brief Whether anything in a group is to be written.
     *
     * @param[in] _group   the group.
     * @param[in] _inside  whether the group itself was asked for, and so all of
     *                     it.
     * @return `true` if a symbol it holds, at any depth, is written.
     */
    bool m_holds_chosen(
        const DRow& _group,
        bool        _inside
    ) const
    {
        // each row
        for (const DRow& child : _group.children)
        {
            // not written
            if (!child.emit)
            {
                continue;
            }

            const bool in = ( (_inside) ||
                              (m_chosen(child.id)) );

            // a symbol to be written
            if ( (child.kind == DRowKind::symbol) &&
                 (in) )
            {
                return true;
            }

            // a group or range holding one
            if ( (can_contain(child)) &&
                 (m_holds_chosen(child,
                                 in)) )
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Writes a group's symbols, then its groups: the second walk.
     *
     * @param[in] _group   the group.
     * @param[in] _depth   the group's depth.
     * @param[in] _inside  whether the group is one of those asked for, and so
     *                     is all of it.
     *
     * the second walk: a group's symbols, then its groups. _inside says the
     * group is one of those asked for, and so is all of it.
     */
    void m_write_group(
        const DRow& _group,
        int         _depth,
        bool        _inside
    )
    {
        const bool        numbered = ( (m_djinterp)     &&
                                       (m_gen.sections) &&
                                       (m_scope == nullptr) );
        const std::size_t column   = m_column_for(_group);

        // the sheet's own symbols, under their section when there is one
        if ( (_depth == 0)           &&
             (numbered)              &&
             (m_has_symbols(_group)) &&
             (m_has_groups(_group)) )
        {
            m_write_heading(m_headings.front());
        }

        // each row: the symbols first
        for (const DRow& child : _group.children)
        {
            // a symbol to be written
            if ( (child.kind == DRowKind::symbol) &&
                 (child.emit)                     &&
                 ( (_inside) ||
                   (m_chosen(child.id)) ) )
            {
                m_write_symbol(child,
                               column);
            }
        }

        // each row: then the groups and ranges
        for (const DRow& child : _group.children)
        {
            const bool in = ( (_inside) ||
                              (m_chosen(child.id)) );

            // nothing in it to be written
            if ( (!can_contain(child)) ||
                 (!child.emit)         ||
                 (!m_holds_chosen(child,
                                  in)) )
            {
                continue;
            }

            // a range's own definition is written above: what it holds
            // follows, with no heading of its own
            if (child.kind == DRowKind::symbol)
            {
                m_write_group(child,
                              _depth + 1,
                              in);
                continue;
            }

            const DHeading* found = m_heading_for(child.id);

            // numbered: its heading
            if ( (numbered) &&
                 (found != nullptr) )
            {
                m_write_heading(*found);
            }
            else
            {
                // an empty line before the comment
                if ( (!m_lines.empty()) &&
                     (!m_lines.back().empty()) )
                {
                    m_blank();
                }

                m_line("// " + m_display(child));

                // the plain style's note
                if ( (!child.note.empty()) &&
                     (!m_djinterp) )
                {
                    m_wrap(child.note,
                           "//",
                           "//");
                }

                // a group's heading stands apart from its first brief
                if (m_gen.comments)
                {
                    m_blank();
                }
            }

            m_write_group(child,
                          _depth + 1,
                          in);
        }

        return;
    }

    // framing

    /**
     * @brief Writes the banner.
     *
     * The plain style's one comment; else the guide's banner: the tag and the
     * file's name, a summary, the path, the author and the dates, each field at
     * its column.
     */
    void m_write_banner()
    {
        // the plain style: one line
        if (!m_djinterp)
        {
            m_line("/* " + m_gen.file_name + " - generated by "
                   "bitwis(e)dom from the sheet \"" + m_sheet.title
                   + "\". Do not edit. */");
            m_blank();

            return;
        }

        const std::string tag   = "* bitwisedom [generated]";
        const std::string name  = m_gen.file_name;
        const std::size_t room  = (tag.size() + 1 + name.size() <= LINE)
                                      ? LINE - tag.size() - name.size()
                                      : 1;
        int               count = 0;

        // each symbol, counted
        for (const DResolvedRow& each : m_res.rows)
        {
            count += (each.kind == DRowKind::symbol) ? 1 : 0;
        }

        const std::string created = "created: " + m_date;
        const std::string author  = "* author(s): " + m_gen.author;
        const std::size_t gap     =
            (author.size() + created.size() < LINE)
                ? LINE - author.size() - created.size()
                : 1;

        m_line("/" + std::string(79,
                                 '*'));
        m_line(tag + std::string(room,
                                 ' ') + name);
        m_line("*");
        m_wrap(m_sheet.title + ": " + format_dec(static_cast<DU64>(count)) +
                 " symbols in " +
                 format_dec(static_cast<DU64>(m_sheet.width)) +
                 " bits, written by bitwis(e)dom.",
               "*",
               "*");
        m_line("*   Generated: edit the sheet, not this file. Writing it again "
               "replaces");
        m_line("* every line.");
        m_line("*");
        m_line("* path:      /" + name);
        m_line("* link(s):   TBA");
        m_line(author + std::string(gap,
                                    ' ') + created);
        m_line("*" + std::string(60,
                                 ' ') + "revised: " + m_date);
        m_line(std::string(79,
                           '*') + "/");
        m_blank();

        return;
    }

    /**
     * @brief Writes the table of contents.
     *
     * Each heading at its depth's indent, by its own number only: the guide's
     * table, sections underlined.
     */
    void m_write_contents()
    {
        m_line("/*");
        m_line("TABLE OF CONTENTS");
        m_line("=================");

        // each heading
        for (const DHeading& each : m_headings)
        {
            const std::size_t dot     = each.number.rfind('.');
            const std::string ordinal =
                (dot == std::string::npos) ? each.number
                                           : each.number.substr(dot + 1);
            const std::string label   =
                (ordinal.size() == 1) ? ordinal + ".  " : ordinal + ". ";

            // a section, a subsection or an item
            if (each.depth == 0)
            {
                m_line(label + each.title);
                m_line(std::string(label.size(),
                                   ' ') +
                       std::string(each.title.size(),
                                   '-'));
            }
            else if (each.depth == 1)
            {
                m_line("    " + label + each.title);
            }
            else
            {
                m_line("         " + label + each.title);
            }
        }

        m_line("*/");
        m_blank();

        return;
    }

    /**
     * @brief Writes the preamble.
     *
     * <cstdint> for C++ constants, the wide sheet's arrays, and the namespace
     * opened.
     */
    void m_write_preamble()
    {
        // C++11 constants: the fixed-width types
        if ( (m_constants) &&
             (m_gen.level >= DStandard::cpp11) )
        {
            // the djinterp style's group comment
            if (m_djinterp)
            {
                m_line("// std");
            }

            m_line("#include <cstdint>  // the fixed-width integer types");
            m_blank();
        }

        // a wide sheet: its arrays
        if (m_wide)
        {
            m_write_arrays();
        }

        // C++ constants in a namespace
        if ( (m_constants) &&
             (!m_gen.name_space.empty()) )
        {
            m_line("namespace " + m_gen.name_space);
            m_line("{");
            m_blank();
        }

        return;
    }

    /**
     * @brief Writes a wide sheet's array macros, ahead of its symbols.
     *
     * A wide sheet's array macros, ahead of its symbols: how many bits a word
     * holds and how many words hold the sheet, and a bit's word, its mask
     * there, and its test, set and clear, by its number. A word narrower than
     * an int is written back through a cast, which says the narrowing is meant.
     *
     * Long on purpose: the array macros written in the order the header lays
     * them out, one after another.
     */
    void m_write_arrays()
    {
        const std::string p       = m_bitset;
        const std::string bits    = format_dec(static_cast<DU64>(m_word));
        const std::string words   = format_dec(static_cast<DU64>(m_words_of()));
        const std::string one     =
            format_literal(1u,
                           m_word,
                           DRadix::dec,
                           (m_word > 32) ? m_level_suffix(DIntSuffix::ull)
                                         : DIntSuffix::u,
                           m_sheet,
                           false);
        const std::string word    = "(a)[" + p + "WORD(n)]";
        const std::string cast    = (m_word < 32) ? m_word_cast()
                                                  : std::string();
        const std::string names[] = { p + "WORD_BITS", p + "WORDS",
                                      p + "WORD", p + "MASK", p + "TEST",
                                      p + "SET", p + "CLEAR" };

        // a symbol of the same name would be defined twice
        for (const DResolvedRow& each : m_res.rows)
        {
            // each array macro's name
            for (const std::string& name : names)
            {
                // a symbol of that name
                if ( (each.kind == DRowKind::symbol) &&
                     (each.full == name) )
                {
                    m_note(name + " is both a symbol and one of the array "
                           "macros; a prefix for the sheet, or another name, "
                           "keeps them apart");
                }
            }
        }

        m_line("// " + m_sheet.title + "'s arrays");
        m_wrap("The sheet's " + format_dec(static_cast<DU64>(m_sheet.width)) +
                 " bits are held in an array of " + words + " words of " +
                 bits + " bits, lowest first: bit n is bit n % " + bits +
                 " of word n / " + bits + ".",
               m_djinterp ? "//  " : "//",
               "//");

        // with briefs: an empty line after the description
        if (m_gen.comments)
        {
            m_blank();
        }

        const std::size_t column =
            std::string("#define ").size() + p.size() + 13;

        // define_one: one of the array macros, with its brief
        auto define_one = [&](const std::string& _name,
                              const std::string& _params,
                              const std::string& _body,
                              const std::string& _text)
        {
            m_brief(_name,
                    _params.empty() ? "constant" : "macro",
                    _text);

            // a constant, or a function-like macro
            if (_params.empty())
            {
                m_definition("#define " + _name,
                             _body,
                             column);
            }
            else
            {
                m_function_macro(_name,
                                 _params,
                                 _body,
                                 column);
            }

            ++m_out.macros;

            // with briefs: an empty line after each
            if (m_gen.comments)
            {
                m_blank();
            }

            return;
        };

        define_one(p + "WORD_BITS",
                   "",
                   bits,
                   "how many bits a word holds.");
        define_one(p + "WORDS",
                   "",
                   words,
                   "how many words hold the sheet's bits.");
        define_one(p + "WORD",
                   "n",
                   "((n) / " + p + "WORD_BITS)",
                   "the word bit n is in.");
        define_one(p + "MASK",
                   "n",
                   "(" + one + " << ((n) % " + p + "WORD_BITS))",
                   "bit n's mask in its word.");
        define_one(p + "TEST",
                   "a, n",
                   "((" + word + " & " + p + "MASK(n)) != 0)",
                   "whether bit n is set in the array a.");
        define_one(p + "SET",
                   "a, n",
                   cast.empty()
                       ? "(" + word + " |= " + p + "MASK(n))"
                       : "(" + word + " = " + cast + "(" + word + " | " + p +
                             "MASK(n)))",
                   "sets bit n in the array a.");
        define_one(p + "CLEAR",
                   "a, n",
                   cast.empty()
                       ? "(" + word + " &= ~" + p + "MASK(n))"
                       : "(" + word + " = " + cast + "(" + word + " & ~" +
                             p + "MASK(n)))",
                   "clears bit n in the array a.");

        // without briefs: one empty line after them all
        if (!m_gen.comments)
        {
            m_blank();
        }

        return;
    }

    const DSheet&            m_sheet;
    const DResolution&       m_res;
    const DGenSettings&      m_gen;
    std::string              m_date;
    DGenerated&              m_out;
    const std::vector<int>*  m_scope     = nullptr;
    bool                     m_djinterp  = true;
    bool                     m_cpp       = false;
    bool                     m_constants = false;
    bool                     m_wide      = false;  // wider than an integer
    int                      m_word      = 32;     // its arrays' words
    std::string              m_bitset;             // its array macros'
                                                   // prefix
    std::vector<DHeading>    m_headings;
    std::vector<std::string> m_lines;
    std::vector<std::string> m_noted;
};

}  // anonymous namespace

/*
standard_name
  Each level's name.
*/
const char*
standard_name(
    DStandard _level
)
{
    // each level's name
    switch (_level)
    {
        case DStandard::c99:   return "C99";
        case DStandard::c11:   return "C11";
        case DStandard::c17:   return "C17";
        case DStandard::c23:   return "C23";
        case DStandard::cpp98: return "C++98";
        case DStandard::cpp11: return "C++11";
        case DStandard::cpp14: return "C++14";
        case DStandard::cpp17: return "C++17";
        case DStandard::cpp20: return "C++20";
        case DStandard::cpp23: return "C++23";
    }

    return "C99";
}

/*
is_cpp
  The C++ levels follow the C ones.
*/
bool
is_cpp(
    DStandard _level
)
{
    return (_level >= DStandard::cpp98);
}

/*
has_binary_literals
  C23, and C++14 on.
*/
bool
has_binary_literals(
    DStandard _level
)
{
    return ( (_level == DStandard::c23) ||
             (_level >= DStandard::cpp14) );
}

/*
has_long_long
  Every level but C++98.
*/
bool
has_long_long(
    DStandard _level
)
{
    return (_level != DStandard::cpp98);
}

/*
format_literal
  The suffix, in the case the sheet asks; then the digits by radix. Octal is a 0
before at least as many digits as asked, 0 itself only the 0; binary pads to the
width, or to the digits asked, at most 64; hex pads to the width's digits when
asked, or to the count given.
*/
std::string
format_literal(
    DU64          _value,
    int           _width,
    DRadix        _radix,
    DIntSuffix    _suffix,
    const DSheet& _sheet,
    bool          _pad,
    int           _digits
)
{
    std::string suffix;

    // the suffix's letters
    switch (_suffix)
    {
        case DIntSuffix::u:   suffix = "u";   break;
        case DIntSuffix::ul:  suffix = "ul";  break;
        case DIntSuffix::ull: suffix = "ull"; break;
        default:                              break;
    }

    // upper-case, as the sheet asks
    if (_sheet.gen.upper_suffix)
    {
        // each letter
        for (char& each : suffix)
        {
            each = static_cast<char>(
                std::toupper(static_cast<unsigned char>(each)));
        }
    }

    // each radix's digits
    switch (_radix)
    {
        case DRadix::dec:
            return format_dec(_value) + suffix;

        case DRadix::oct:
        {
            std::string digits = (_value == 0) ? std::string()
                                               : format_oct(_value);

            // zeros in front, to the digits asked
            while (static_cast<int>(digits.size()) < _digits)
            {
                digits.insert(digits.begin(),
                              '0');
            }

            return "0" + digits + suffix;
        }

        case DRadix::bin:
        {
            const int width = std::max(_pad ? _width
                                            : std::max(1,
                                                       highest_set(_value) + 1),
                                       std::min(_digits,
                                                64));

            return "0b" + format_bin(_value,
                                     width,
                                     0,
                                     '\0') + suffix;
        }

        default:
            return "0x" +
                   format_hex(_value,
                              std::max(_pad ? (_width + 3) / 4 : 0,
                                       _digits),
                              _sheet.gen.upper_hex) +
                   suffix;
    }
}

/*
derive_guard
  Letters and digits upper-cased, every other run one underscore, none at the
end; one that would start with a digit, or be empty, is put after BITWISEDOM_.
*/
std::string
derive_guard(
    const std::string& _file_name
)
{
    std::string guard;

    // letters and digits upper-cased, every other run one underscore
    for (char each : _file_name)
    {
        // a letter or a digit
        if (std::isalnum(static_cast<unsigned char>(each)))
        {
            guard += static_cast<char>(
                std::toupper(static_cast<unsigned char>(each)));
        }
        else if ( (!guard.empty()) &&
                  (guard.back() != '_') )
        {
            guard += '_';
        }
    }

    // underscores at the end
    while ( (!guard.empty()) &&
            (guard.back() == '_') )
    {
        guard.pop_back();
    }

    // empty, or starting with a digit
    if ( (guard.empty()) ||
         (std::isdigit(static_cast<unsigned char>(guard[0]))) )
    {
        guard = "BITWISEDOM_" + guard;
    }

    return guard;
}

/*
bitset_prefix
  The sheet's prefix, or a guard made from its title; an underscore after it if
it has none.
*/
std::string
bitset_prefix(
    const DSheet& _sheet
)
{
    std::string prefix = _sheet.prefix.empty() ? derive_guard(_sheet.title)
                                               : _sheet.prefix;

    // a prefix with no underscore after it
    if ( (!prefix.empty()) &&
         (prefix.back() != '_') )
    {
        prefix += '_';
    }

    return prefix;
}

/*
generate
  A DWriter over the whole sheet, run once.
*/
DGenerated
generate(
    const DSheet&      _sheet,
    const DResolution& _resolution,
    const std::string& _date
)
{
    DGenerated out;
    DWriter    pass(_sheet,
                    _resolution,
                    _date,
                    out);

    pass.run();

    return out;
}

/*
generate_code
  A DWriter over the rows given, run once: their definitions, with no banner,
guard or contents.
*/
DGenerated
generate_code(
    const DSheet&           _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _rows
)
{
    DGenerated out;
    DWriter    pass(_sheet,
                    _resolution,
                    std::string(),
                    out,
                    &_rows);

    pass.run();

    return out;
}

namespace
{

/**
 * @brief Says what a symbol is defined as in the simple export.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _res     the sheet's resolution.
 * @param[in] _item    the resolved row.
 * @param[in] _source  the row's source in the sheet.
 * @return the text; empty for an expression that does not parse, and for a row
 *         with no value.
 *
 * What a symbol is defined as in the simple export: an expression printed as C,
 * its names as the symbols they are; a macro's body as it is; else its value,
 * in hex. Empty for an expression that does not parse, and for a row with no
 * value.
 */
std::string
simple_value(
    const DSheet&       _sheet,
    const DResolution&  _res,
    const DResolvedRow& _item,
    const DRow&         _source
)
{
    // literal: a value in hex, with no suffix
    auto literal = [&_sheet](DU64 _value)
    {
        return format_literal(_value,
                              _sheet.width,
                              DRadix::hex,
                              DIntSuffix::none,
                              _sheet,
                              false);
    };

    // a macro: its body
    if (_source.def == DDefKind::macro)
    {
        return _source.body;
    }

    // an expression: printed as C, when it parses
    if ( (_source.def == DDefKind::expression) &&
         (!_source.expr.empty()) )
    {
        const DExpression parsed = parse_expression(_source.expr);

        // it does not parse
        if (!parsed.ok())
        {
            return std::string();
        }

        return print_c(parsed,
                       [&_res, &_item](const std::string& _name)
                       {
                           std::string         error;
                           const int           id  = find_name(_res,
                                                               _name,
                                                               _item.id,
                                                               error);
                           const DResolvedRow* ref = _res.find(id);

                           return (ref != nullptr) ? ref->full : _name;
                       },
                       literal,
                       [&_res, &_item](const std::string& _name,
                                       DU64&              _number,
                                       std::string&       _error)
                       {
                           const int           id  = find_name(_res,
                                                               _name,
                                                               _item.id,
                                                               _error);
                           const DResolvedRow* ref = _res.find(id);

                           // a name with no value of its own
                           if ( (ref == nullptr) ||
                                (!ref->has_value) )
                           {
                               return false;
                           }

                           _number = ref->value;

                           return true;
                       });
    }

    // no value
    if (!_item.has_value)
    {
        return std::string();
    }

    return is_wide(_sheet.width) ? "0x" + format_hex(_item.bits,
                                                     0,
                                                     true)
                                 : literal(_item.value);
}

/**
 * @brief Puts a macro's text on one line.
 *
 * @param[in] _text  the text, copied.
 * @return the text.
 *
 * A macro's text on one line: C's line splices first, each a space, then every
 * other line break and tab a space.
 */
std::string
one_line(
    std::string _text
)
{
    // each kind of splice
    for (const std::string& splice : { std::string("\\\r\n"),
                                       std::string("\\\n") })
    {
        // each place it is
        for (std::size_t at = _text.find(splice);
             at != std::string::npos;
             at = _text.find(splice,
                             at + 1))
        {
            _text.replace(at,
                          splice.size(),
                          " ");
        }
    }

    // each character
    for (char& c : _text)
    {
        // a line break or a tab
        if ( (c == '\n') ||
             (c == '\r') ||
             (c == '\t') )
        {
            c = ' ';
        }
    }

    return _text;
}

}  // anonymous namespace

/*
generate_simple_defines
  One #define a symbol the sheet writes, on one line; a function-like macro
with its parameters. A symbol in error, and one with nothing to define it
as, is passed over.
*/
std::string
generate_simple_defines(
    const DSheet&      _sheet,
    const DResolution& _res
)
{
    std::string output;

    // each symbol the sheet emits, as one #define
    for (const DResolvedRow& item : _res.rows)
    {
        // a row that is not a symbol, has no name, or did not resolve
        if ( (item.kind != DRowKind::symbol) ||
             (item.full.empty())             ||
             (!item.error.empty()) )
        {
            continue;
        }

        const DRow* source = find_row(_sheet,
                                      item.id);

        // a row the sheet does not emit
        if ( (source == nullptr) ||
             (!source->emit) )
        {
            continue;
        }

        const std::string value = one_line(simple_value(_sheet,
                                                        _res,
                                                        item,
                                                        *source));

        // nothing to define it as
        if (value.empty())
        {
            continue;
        }

        output += "#define " + item.full;

        // a function-like macro: its parameters
        if ( (source->def == DDefKind::macro) &&
             (function_like(*source)) )
        {
            output += "(" + source->params + ")";
        }

        output += " " + value + "\n";
    }

    return output;
}

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
