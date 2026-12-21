/*******************************************************************************
* djinterp [tools]                                                      json.cpp
*
* A small JSON value, reader and writer.
*   The reader is recursive descent with a depth limit, so a hostile file
* cannot exhaust the stack. The writer indents by four spaces and puts an
* array of scalars on one line, and any other array or object on one line
* where its line has room - a bitfield's row is `{ "name": "EN", "bit": 0 }`
* - which keeps a sheet's settings readable, and a bitfield of a thousand
* rows a thousand lines long.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/json.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/json.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::snprintf
#include <cstdlib>      // std::strtod
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <utility>      // std::move
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


namespace bitwisedom
{

namespace
{

// MAX_NESTING
//   constant: how deeply a file may nest arrays and objects.
const int MAX_NESTING = 128;

// DReader
//   class: one parse.
class DReader
{
public:
    /**
     * @brief Makes a reader of a text, from its start.
     *
     * @param[in] _text  the text.
     *
     * A parse of a text, from its start.
     */
    explicit
    DReader(
        std::string_view _text
    )
        : m_text(_text)
    {}

    /**
     * @brief Reads the text as one JSON value, blanks around it allowed.
     *
     * @param[out] _value  the value.
     * @param[out] _error  what is wrong, with its line and column.
     * @return `true` if the text was one value, and nothing else after it.
     */
    bool run(
        DJsonValue&  _value,
        std::string& _error
    )
    {
        m_skip();

        // no value
        if (!m_value(_value,
                     0))
        {
            _error = m_where() + ": " + m_error;

            return false;
        }

        m_skip();

        // something after the value
        if (m_at != m_text.size())
        {
            _error = m_where() + ": unexpected text after the value";

            return false;
        }

        return true;
    }

private:
    /**
     * @brief Says where the parse stands, as `line L, column C`, from 1.
     *
     * @return the text.
     */
    std::string m_where() const
    {
        std::size_t line   = 1;
        std::size_t column = 1;

        // each character before where the parse stands
        for (std::size_t i = 0;
             ( (i < m_at) &&
               (i < m_text.size()) );
             ++i)
        {
            // a newline: the next line, from its first column
            if (m_text[i] == '\n')
            {
                ++line;
                column = 1;
            }
            else
            {
                ++column;
            }
        }

        return "line " + format_dec(line) + ", column " + format_dec(column);
    }

    /**
     * @brief Keeps why the parse failed.
     *
     * @param[in] _message  why.
     * @return `false`, so that a reader returns it.
     */
    bool m_fail(
        const std::string& _message
    )
    {
        m_error = _message;

        return false;
    }

    /**
     * @brief Passes over blanks: spaces, tabs, newlines and carriage returns.
     */
    void m_skip()
    {
        // a blank
        while ( (m_at < m_text.size()) &&
                ( (m_text[m_at] == ' ')   ||
                  (m_text[m_at] == '\t')  ||
                  (m_text[m_at] == '\n')  ||
                  (m_text[m_at] == '\r') ) )
        {
            ++m_at;
        }

        return;
    }

    /**
     * @brief Reads a literal word: true, false or null.
     *
     * @param[in] _word  the word.
     * @return `true` if the text has the word where the parse stands.
     */
    bool m_literal_word(
        const char* _word
    )
    {
        const std::string_view word(_word);

        // not the word
        if (m_text.substr(m_at,
                          word.size()) != word)
        {
            return m_fail("expected '" + std::string(word) + "'");
        }

        m_at += word.size();

        return true;
    }

    /**
     * @brief Reads one value of any kind, by its first character.
     *
     * @param[out] _out    the value.
     * @param[in]  _depth  the depth of nesting it is read at; past MAX_NESTING
     *                     is an error.
     * @return `true` if a value was read.
     */
    bool m_value(
        DJsonValue& _out,
        int         _depth
    )
    {
        // too deep
        if (_depth > MAX_NESTING)
        {
            return m_fail("the file nests too deeply");
        }

        // nothing left
        if (m_at >= m_text.size())
        {
            return m_fail("the file ends where a value should be");
        }

        const char first = m_text[m_at];

        // the value's kind, by its first character
        switch (first)
        {
            case '{': return m_object(_out,
                                      _depth);
            case '[': return m_array(_out,
                                     _depth);
            case '"':
                _out.type = DJsonType::string;

                return m_string(_out.text);
            case 't':
                _out = DJsonValue::boolean(true);

                return m_literal_word("true");
            case 'f':
                _out = DJsonValue::boolean(false);

                return m_literal_word("false");
            case 'n':
                _out = DJsonValue{};

                return m_literal_word("null");
            default:
                return m_number(_out);
        }
    }

    /**
     * @brief Reads a number, kept as it is spelled.
     *
     * @param[out] _out  the number.
     * @return `true` if any number's characters stood there.
     */
    bool m_number(
        DJsonValue& _out
    )
    {
        const std::size_t start = m_at;

        // a number's characters
        while ( (m_at < m_text.size()) &&
                ( ( (m_text[m_at] >= '0') &&
                    (m_text[m_at] <= '9') )  ||
                  (m_text[m_at] == '-')      ||
                  (m_text[m_at] == '+')      ||
                  (m_text[m_at] == '.')      ||
                  (m_text[m_at] == 'e')      ||
                  (m_text[m_at] == 'E') ) )
        {
            ++m_at;
        }

        // none
        if (start == m_at)
        {
            return m_fail(std::string("unexpected character '") +
                          m_text[m_at] + "'");
        }

        _out.type = DJsonType::number;
        _out.text = std::string(m_text.substr(start,
                                              m_at - start));

        return true;
    }

    /**
     * @brief Appends a code point as UTF-8: one byte to four.
     *
     * @param[in,out] _out   the text.
     * @param[in]     _code  the code point.
     */
    static
    void m_append_utf8(
        std::string&     _out,
        re_std::uint32_t _code
    )
    {
        // one byte
        if (_code < 0x80u)
        {
            _out += static_cast<char>(_code);
        }
        else if (_code < 0x800u)
        {
            _out += static_cast<char>(0xC0u | (_code >> 6));
            _out += static_cast<char>(0x80u | (_code & 0x3Fu));
        }
        else
        {
            _out += static_cast<char>(0xE0u | (_code >> 12));
            _out += static_cast<char>(0x80u | ((_code >> 6) & 0x3Fu));
            _out += static_cast<char>(0x80u | (_code & 0x3Fu));
        }

        return;
    }

    /**
     * @brief Reads a string, from its opening quote, its escapes read.
     *
     * @param[out] _out  the string's characters.
     * @return `true` if the string was closed; a bad escape or a text that ends
     *         inside it is an error.
     */
    bool m_string(
        std::string& _out
    )
    {
        ++m_at;  // the opening quote
        _out.clear();

        // each character, to the closing quote
        while (m_at < m_text.size())
        {
            const char each = m_text[m_at++];

            // the closing quote
            if (each == '"')
            {
                return true;
            }

            // not an escape: as it is
            if (each != '\\')
            {
                _out += each;

                continue;
            }

            // a backslash at the end
            if (m_at >= m_text.size())
            {
                break;
            }

            const char escaped = m_text[m_at++];

            // each escape
            switch (escaped)
            {
                case '"':  _out += '"';  break;
                case '\\': _out += '\\'; break;
                case '/':  _out += '/';  break;
                case 'b':  _out += '\b'; break;
                case 'f':  _out += '\f'; break;
                case 'n':  _out += '\n'; break;
                case 'r':  _out += '\r'; break;
                case 't':  _out += '\t'; break;
                case 'u':
                {
                    // four hexadecimal digits: one code unit
                    if (m_at + 4 > m_text.size())
                    {
                        return m_fail("a \\u escape needs four digits");
                    }

                    const DParsedInteger code =
                        parse_integer("0x" + std::string(m_text.substr(m_at,
                                                                       4)));

                    // not four hexadecimal digits
                    if (!code.ok)
                    {
                        return m_fail("a bad \\u escape");
                    }

                    m_append_utf8(_out,
                                  static_cast<re_std::uint32_t>(code.value));
                    m_at += 4;
                    break;
                }
                default:
                    return m_fail(std::string("unknown escape '\\") +
                                  escaped + "'");
            }
        }

        return m_fail("a string is not closed");
    }

    /**
     * @brief Reads an array, from its `[`.
     *
     * @param[out] _out    the array.
     * @param[in]  _depth  the depth of nesting it is read at; past MAX_NESTING
     *                     is an error.
     * @return `true` if the array was closed, its items separated by commas.
     */
    bool m_array(
        DJsonValue& _out,
        int         _depth
    )
    {
        _out = DJsonValue::array();
        ++m_at;  // [
        m_skip();

        // an empty array
        if ( (m_at < m_text.size()) &&
             (m_text[m_at] == ']') )
        {
            ++m_at;

            return true;
        }

        // each item
        while (true)
        {
            DJsonValue item;

            m_skip();

            // an item that does not read
            if (!m_value(item,
                         _depth + 1))
            {
                return false;
            }

            _out.items.push_back(std::move(item));
            m_skip();

            // the text ends
            if (m_at >= m_text.size())
            {
                return m_fail("an array is not closed");
            }

            // another item
            if (m_text[m_at] == ',')
            {
                ++m_at;

                continue;
            }

            // the end of the array
            if (m_text[m_at] == ']')
            {
                ++m_at;

                return true;
            }

            return m_fail("expected ',' or ']'");
        }
    }

    /**
     * @brief Reads an object, from its `{`.
     *
     * @param[out] _out    the object, its members in the order the text has
     *                     them.
     * @param[in]  _depth  the depth of nesting it is read at; past MAX_NESTING
     *                     is an error.
     * @return `true` if the object was closed, its members separated by commas.
     */
    bool m_object(
        DJsonValue& _out,
        int         _depth
    )
    {
        _out = DJsonValue::object();
        ++m_at;  // {
        m_skip();

        // an empty object
        if ( (m_at < m_text.size()) &&
             (m_text[m_at] == '}') )
        {
            ++m_at;

            return true;
        }

        // each member
        while (true)
        {
            m_skip();

            // no member name
            if ( (m_at >= m_text.size()) ||
                 (m_text[m_at] != '"') )
            {
                return m_fail("expected a member name");
            }

            std::string key;

            // a name that does not read
            if (!m_string(key))
            {
                return false;
            }

            m_skip();

            // no `:` after the name
            if ( (m_at >= m_text.size()) ||
                 (m_text[m_at] != ':') )
            {
                return m_fail("expected ':'");
            }

            ++m_at;
            m_skip();

            DJsonValue member;

            // a value that does not read
            if (!m_value(member,
                         _depth + 1))
            {
                return false;
            }

            _out.members.push_back(DJsonMember{ std::move(key),
                                                std::move(member) });
            m_skip();

            // the text ends
            if (m_at >= m_text.size())
            {
                return m_fail("an object is not closed");
            }

            // another member
            if (m_text[m_at] == ',')
            {
                ++m_at;

                continue;
            }

            // the end of the object
            if (m_text[m_at] == '}')
            {
                ++m_at;

                return true;
            }

            return m_fail("expected ',' or '}'");
        }
    }

    std::string_view m_text;
    std::size_t      m_at = 0;
    std::string      m_error;
};

/**
 * @brief Writes a string as a JSON string literal.
 *
 * @param[in] _text  the string.
 * @return the literal.
 */
std::string
quoted(
    const std::string& _text
)
{
    std::string out = "\"";

    // each character, escaped where JSON must
    for (char each : _text)
    {
        // the characters JSON escapes by name
        switch (each)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                // a control character: its six-character escape
                if (static_cast<unsigned char>(each) < 0x20u)
                {
                    out += "\\u00" +
                           format_hex(static_cast<unsigned char>(each),
                                      2,
                                      false);
                }
                else
                {
                    out += each;
                }

                break;
        }
    }

    return out + "\"";
}

// LINE
//   constant: the columns a line of the writer's fills, past which an array
// or an object is laid out an item or a member to a line. JSON is not code:
// a bitfield's row reads best on its line, note and all, and a hundred
// columns hold most.
const std::size_t LINE = 100;

/**
 * @brief Whether a value prints on one line.
 *
 * @param[in] _value  the value.
 * @return `true` for anything but an array or an object.
 */
bool
scalar(
    const DJsonValue& _value
)
{
    return ( (_value.type != DJsonType::array) &&
             (_value.type != DJsonType::object) );
}

/**
 * @brief Whether a value is an array of scalars, which prints on one line
 *        however long it is.
 *
 * @param[in] _value  the value.
 * @return `true` for such an array.
 */
bool
flat_array(
    const DJsonValue& _value
)
{
    // not an array
    if (_value.type != DJsonType::array)
    {
        return false;
    }

    // each item
    for (const DJsonValue& item : _value.items)
    {
        // one that is not a scalar
        if (!scalar(item))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Appends a value, written on one line.
 *
 * @param[in]     _value  the value.
 * @param[in]     _room   how long the line may grow.
 * @param[in,out] _out    in,out: the line, the value added.
 * @return `true` if it fit; `false`, the line left part-written, once it is
 *         longer than `_room`, which stops early in a value a thousand lines
 *         long.
 */
bool
one_line(
    const DJsonValue& _value,
    std::size_t       _room,
    std::string&      _out
)
{
    // each kind, on the line
    switch (_value.type)
    {
        case DJsonType::null:    _out += "null";                       break;
        case DJsonType::boolean: _out += _value.flag ? "true" : "false"; break;
        case DJsonType::number:  _out += _value.text;                  break;
        case DJsonType::string:  _out += quoted(_value.text);          break;

        case DJsonType::array:
        {
            _out += "[";

            // each item, after a comma
            for (std::size_t i = 0; i < _value.items.size(); ++i)
            {
                _out += (i == 0) ? "" : ", ";

                // past the room
                if (!one_line(_value.items[i],
                              _room,
                              _out))
                {
                    return false;
                }
            }

            _out += "]";

            break;
        }

        case DJsonType::object:
        {
            // an empty object
            if (_value.members.empty())
            {
                _out += "{}";

                break;
            }

            _out += "{ ";

            // each member, after a comma
            for (std::size_t i = 0; i < _value.members.size(); ++i)
            {
                _out += (i == 0) ? "" : ", ";
                _out += quoted(_value.members[i].key) + ": ";

                // past the room
                if (!one_line(_value.members[i].value,
                              _room,
                              _out))
                {
                    return false;
                }
            }

            _out += " }";

            break;
        }
    }

    return (_out.size() <= _room);
}

/**
 * @brief Writes a value at an indent, starting in a column.
 *
 * @param[in]     _value   the value.
 * @param[in]     _indent  its indent.
 * @param[in]     _column  the column it starts in.
 * @param[in,out] _out     the text, added to.
 *
 * _value, at _indent, starting in _column: a scalar, or an array of scalars, on
 * one line; any other array or object on one line where the line has room for
 * it, with the comma that may follow; and where not, an item or a member to a
 * line.
 */
void
write_value(
    const DJsonValue& _value,
    int               _indent,
    std::size_t       _column,
    std::string&      _out
)
{
    const std::string pad(static_cast<std::size_t>(_indent) * 4u,
                          ' ');
    const std::string inner(static_cast<std::size_t>(_indent + 1) * 4u,
                            ' ');

    // a scalar, or an array of them: one line, however long
    if ( (scalar(_value)) ||
         (flat_array(_value)) )
    {
        (void)one_line(_value,
                       static_cast<std::size_t>(-1),
                       _out);

        return;
    }

    // the line, and the comma that may follow it
    std::string line;

    // room on the line: the value on it
    if ( (_column + 1u < LINE) &&
         (one_line(_value,
                   LINE - _column - 1u,
                   line)) )
    {
        _out += line;

        return;
    }

    // an array: an item to a line
    if (_value.type == DJsonType::array)
    {
        _out += "[\n";

        // each item, indented
        for (std::size_t i = 0; i < _value.items.size(); ++i)
        {
            _out += inner;
            write_value(_value.items[i],
                        _indent + 1,
                        inner.size(),
                        _out);
            _out += (i + 1 < _value.items.size()) ? ",\n" : "\n";
        }

        _out += pad + "]";

        return;
    }

    _out += "{\n";

    // each member, indented
    for (std::size_t i = 0; i < _value.members.size(); ++i)
    {
        const std::string key = quoted(_value.members[i].key) + ": ";

        _out += inner + key;
        write_value(_value.members[i].value,
                    _indent + 1,
                    inner.size() + key.size(),
                    _out);
        _out += (i + 1 < _value.members.size()) ? ",\n" : "\n";
    }

    _out += pad + "}";

    return;
}

}  // anonymous namespace

/*
DJsonValue::boolean
  A value of nothing, its type and flag then set.
*/
DJsonValue DJsonValue::boolean(
    bool _flag
)
{
    DJsonValue made;
    made.type = DJsonType::boolean;
    made.flag = _flag;

    return made;
}

/*
DJsonValue::number
  format_signed's digits, kept as the text the number is written as.
*/
DJsonValue DJsonValue::number(
    DI64 _number
)
{
    DJsonValue made;
    made.type = DJsonType::number;
    made.text = format_signed(_number);

    return made;
}

/*
DJsonValue::real
  snprintf's %.6g, kept as the text the number is written as.
*/
DJsonValue DJsonValue::real(
    double _number
)
{
    // filled before it is read
    char buffer[64];

    std::snprintf(buffer,
                  sizeof(buffer),
                  "%.6g",
                  _number);

    DJsonValue made;
    made.type = DJsonType::number;
    made.text = buffer;

    return made;
}

/*
DJsonValue::string
  A value of nothing, its type and text then set.
*/
DJsonValue DJsonValue::string(
    const std::string& _text
)
{
    DJsonValue made;
    made.type = DJsonType::string;
    made.text = _text;

    return made;
}

/*
DJsonValue::array
  A value of nothing, its type then set: it has no items.
*/
DJsonValue DJsonValue::array()
{
    DJsonValue made;
    made.type = DJsonType::array;

    return made;
}

/*
DJsonValue::object
  A value of nothing, its type then set: it has no members.
*/
DJsonValue DJsonValue::object()
{
    DJsonValue made;
    made.type = DJsonType::object;

    return made;
}

/*
DJsonValue::find
  A walk over the members; an object has few.
*/
const DJsonValue* DJsonValue::find(
    const std::string& _key
) const
{
    // not an object
    if (type != DJsonType::object)
    {
        return nullptr;
    }

    // each member
    for (const DJsonMember& each : members)
    {
        // the key
        if (each.key == _key)
        {
            return &each.value;
        }
    }

    return nullptr;
}

/*
DJsonValue::set
  The value is made an object first; then a linear search of the members by key,
a hit overwritten in place and a miss appended.
*/
void DJsonValue::set(
    const std::string& _key,
    DJsonValue         _value
)
{
    type = DJsonType::object;

    // each member
    for (DJsonMember& each : members)
    {
        // the key, put again
        if (each.key == _key)
        {
            each.value = std::move(_value);

            return;
        }
    }

    members.push_back(DJsonMember{ _key, std::move(_value) });

    return;
}

/*
DJsonValue::push
  The item goes last.
*/
void DJsonValue::push(
    DJsonValue _value
)
{
    type = DJsonType::array;
    items.push_back(std::move(_value));

    return;
}

/*
DJsonValue::as_bool
  A boolean's flag, or the fallback.
*/
bool DJsonValue::as_bool(
    bool _fallback
) const
{
    return (type == DJsonType::boolean) ? flag
                                        : _fallback;
}

/*
DJsonValue::as_int
  A number's text read as an integer, or the fallback for anything else, or a
number that is no integer.
*/
DI64 DJsonValue::as_int(
    DI64 _fallback
) const
{
    // not a number
    if (type != DJsonType::number)
    {
        return _fallback;
    }

    const DParsedInteger parsed = parse_integer(text);

    return parsed.ok ? static_cast<DI64>(parsed.value)
                     : _fallback;
}

/*
DJsonValue::as_real
  A number's text read with strtod, or the fallback.
*/
double DJsonValue::as_real(
    double _fallback
) const
{
    // not a number
    if (type != DJsonType::number)
    {
        return _fallback;
    }

    char*        end    = nullptr;
    const double parsed = std::strtod(text.c_str(),
                                      &end);

    return (end != text.c_str()) ? parsed
                                 : _fallback;
}

/*
DJsonValue::as_string
  A string's text, or the fallback.
*/
std::string DJsonValue::as_string(
    const std::string& _fallback
) const
{
    return (type == DJsonType::string) ? text
                                       : _fallback;
}

/*
parse_json
  One DReader over the text.
*/
bool
parse_json(
    std::string_view _text,
    DJsonValue&      _value,
    std::string&     _error
)
{
    DReader parse(_text);

    return parse.run(_value,
                     _error);
}

/*
write_json
  write_value from the left margin, then a newline.
*/
std::string
write_json(
    const DJsonValue& _value
)
{
    std::string out;

    write_value(_value,
                0,
                0,
                out);
    out += '\n';

    return out;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
