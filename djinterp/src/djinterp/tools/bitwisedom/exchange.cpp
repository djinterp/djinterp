/*******************************************************************************
* djinterp [tools]                                                  exchange.cpp
*
* A bitfield as JSON for other programs, and from them.
*   Reading a bitfield is two passes. The first makes every row, in order,
* as the file gives them - a group's rows inside it, a range's values after
* it - and keeps, for each value that names its range, the name. The
* second resolves the sheet, so that every row has its macro name, and
* finds each such name as the expressions find theirs.
*   Writing one leaves out what the defaults say, so a file written is a
* file a person could have written: a bit is {"name": "EN", "bit": 0}.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/exchange.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/exchange.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>         // std::min, std::max
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <string_view>       // std::string_view
#include <utility>           // std::move
#include <vector>            // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/json.hpp"  // DJsonValue,
                                                               // parse_json
#include "../../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // sheet_object, read_enum


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  HELPERS
//==============================================================================

/**
 * @brief Whether an object has a member.
 *
 * @param[in] _object  the object.
 * @param[in] _key     the member's key.
 * @return `true` if it has one by that key.
 */
bool
has(
    const DJsonValue&  _object,
    const std::string& _key
)
{
    return (_object.find(_key) != nullptr);
}

/**
 * @brief Reads a member that is a string.
 *
 * @param[in] _object    the object.
 * @param[in] _key       the member's key.
 * @param[in] _fallback  what anything else reads as.
 * @return its text, or the fallback.
 *
 * a member that is a string, or the fallback.
 */
std::string
text_of(
    const DJsonValue&  _object,
    const std::string& _key,
    const std::string& _fallback
)
{
    const DJsonValue* found = _object.find(_key);

    return ( (found != nullptr) &&
             (found->type == DJsonType::string) ) ? found->text
                                                  : _fallback;
}

/**
 * @brief Writes a span as a bitfield writes it: lowest..highest.
 *
 * @param[in] _lsb    the lowest bit.
 * @param[in] _width  the width.
 * @return the text.
 */
std::string
bits_text(
    int _lsb,
    int _width
)
{
    return format_dec(static_cast<DU64>(_lsb)) + ".." +
           format_dec(static_cast<DU64>(_lsb + _width - 1));
}

/**
 * @brief Writes a number as JSON.
 *
 * @param[in] _number  the number.
 * @return the value: past 2^53, which a reader in doubles would round, a string
 *         of its digits, which the readers here take as well.
 *
 * a number as JSON: past 2^53, which a reader in doubles would round, as a
 * string of its digits, which the readers here take as well.
 */
DJsonValue
integer_value(
    DI64 _number
)
{
    const DI64 exact = (DI64(1) << 53);

    // past 2^53: as text
    if ( (_number > exact) ||
         (_number < -exact) )
    {
        return DJsonValue::string(format_signed(_number));
    }

    return DJsonValue::number(_number);
}

/**
 * @brief Names a language level as the command line does: c99, cpp17.
 *
 * @param[in] _level  the level.
 * @return the name.
 */
std::string
level_word(
    DStandard _level
)
{
    std::string name = standard_name(_level);

    // each character, lower-cased, + as p
    for (char& each : name)
    {
        each = (each == '+') ? 'p'
                             : static_cast<char>(each | 0x20);
    }

    return name;
}


//==============================================================================
// 2.  READING
//==============================================================================

// DBitfieldReader
//   class: one bitfield being read into a sheet. Every method that can fail
// sets the error, with the path of what it was reading, and returns false;
// reading stops there.
class DBitfieldReader
{
private:
    // DPending
    //   struct: a value whose range is named, to be found once every row
    // is made.
    struct DPending
    {
        int         id = 0;
        std::string field;
        std::string where;
    };

public:
    /**
     * @brief Makes a reader.
     *
     * @param[in]     _in   the JSON.
     * @param[in,out] _out  the result to fill.
     *
     * Keeps the JSON and the result to fill.
     */
    DBitfieldReader(
        const DJsonValue& _in,
        DJsonRead&        _out
    )
        : m_in(_in),
          m_out(_out)
    {}

    /**
     * @brief Reads the whole bitfield into a sheet, and puts it in the result.
     *
     * @return `true` if it was read; `false` with the error set, and its path.
     *
     * The width first, as the sheet is made at it; then the sheet's own keys,
     * its definition files, its rows, its segments, and last the values that
     * name their ranges, once every row is made. A key a bitfield does not have
     * is noted and passed over.
     */
    bool run()
    {
        const DJsonValue* const width = m_in.find("width");
        DI64                    bits  = 0;

        // no width, or not 1 to the widest
        if ( (width == nullptr)  ||
             (!m_integer(*width,
                         bits))  ||
             (bits < 1)          ||
             (bits > MAX_WIDTH) )
        {
            return m_fail("width",
                          "a bitfield's width is a number of bits, 1 to " +
                            format_dec(static_cast<DU64>(MAX_WIDTH)));
        }

        m_sheet = make_sheet(text_of(m_in,
                                     "title",
                                     "untitled"),
                             static_cast<int>(bits));

        m_unknown_keys(m_in,
                       std::string(),
                       { "format", "version", "title", "width", "prefix",
                         "suffix", "trim_both", "trim_left", "trim_right",
                         "numbering", "msb_left", "byte_order",
                         "probe", "environment", "definitions", "rows",
                         "segments",
                         "generator", "note" });

        m_read_texts();

        // the layout, or the probe, does not read
        if (!m_read_layout())
        {
            return false;
        }

        read_generator(m_in.find("generator"),
                       m_sheet.gen);

        const DJsonValue* const rows = m_in.find("rows");

        // rows that do not read
        if ( (rows != nullptr) &&
             (!m_read_rows(*rows,
                           0,
                           "rows")) )
        {
            return false;
        }

        // segments or values that do not read
        if ( (!m_read_segments()) ||
             (!m_place_values()) )
        {
            return false;
        }

        m_out.result = std::move(m_sheet);
        m_out.ok     = true;

        return true;
    }

private:
    /**
     * @brief Reads the sheet's own texts, and its definition files.
     *
     * The sheet's own texts - its affixes, its trims and its environment - and
     * its definition files, each an object with a path and a text; an entry
     * that is no object is passed over.
     */
    void m_read_texts()
    {
        m_sheet.prefix      = text_of(m_in,
                                      "prefix",
                                      "");
        m_sheet.suffix      = text_of(m_in,
                                      "suffix",
                                      "");
        m_sheet.trim_both   = text_of(m_in,
                                      "trim_both",
                                      "");
        m_sheet.trim_left   = text_of(m_in,
                                      "trim_left",
                                      "");
        m_sheet.trim_right  = text_of(m_in,
                                      "trim_right",
                                      "");
        m_sheet.environment = text_of(m_in,
                                      "environment",
                                      "");

        const DJsonValue* files = m_in.find("definitions");

        // no definition files, or not as an array
        if ( (files == nullptr) ||
             (files->type != DJsonType::array) )
        {
            return;
        }

        // each file
        for (const DJsonValue& entry : files->items)
        {
            // not an object
            if (entry.type != DJsonType::object)
            {
                continue;
            }

            DDefinitionSource source;
            source.path       = text_of(entry,
                                        "path",
                                        "");
            source.text       = text_of(entry,
                                        "text",
                                        "");
            source.show_other = false;
            m_sheet.definitions.push_back(std::move(source));
        }

        return;
    }

    /**
     * @brief Reads how the sheet's bits are laid out, and its probe value.
     *
     * @return `true` if they were read; `false` with the error set, and its
     *         path.
     *
     * The numbering, the byte order and which end is shown first, each if it
     * is there; then the probe, a number of any width.
     */
    bool m_read_layout()
    {
        // numbering, byte order and which end is shown first
        if ( (!m_word(m_in,
                      "numbering",
                      std::string(),
                      m_sheet.bits))   ||
             (!m_word(m_in,
                      "byte_order",
                      std::string(),
                      m_sheet.bytes))  ||
             (!m_flag(m_in,
                      "msb_left",
                      std::string(),
                      m_sheet.msb_left)) )
        {
            return false;
        }

        bool negative = false;

        return ( (!has(m_in,
                       "probe")) ||
                 (m_number(*m_in.find("probe"),
                           "probe",
                           m_sheet.probe,
                           negative)) );
    }

    /**
     * @brief Sets the error, with the path it was found at.
     *
     * @param[in] _where  the path; empty at the top.
     * @param[in] _what   what is wrong.
     * @return `false`, always, for the caller to return.
     */
    bool m_fail(
        const std::string& _where,
        const std::string& _what
    )
    {
        m_out.error = _where.empty() ? _what
                                     : _where + ": " + _what;

        return false;
    }

    /**
     * @brief Notes each member a thing does not have.
     *
     * @param[in] _object  the object.
     * @param[in] _where   the thing's path.
     * @param[in] _known   the members it has.
     *
     * a note for each member a thing does not have.
     */
    void m_unknown_keys(
        const DJsonValue&                  _object,
        const std::string&                 _where,
        std::initializer_list<const char*> _known
    )
    {
        // each member
        for (const DJsonMember& each : _object.members)
        {
            bool known = false;

            // each key it may have
            for (const char* name : _known)
            {
                known = ( (known) ||
                          (each.key == name) );
            }

            // not one of them
            if (!known)
            {
                m_out.notes.push_back(
                    (_where.empty() ? std::string() : _where + ": ") + "\"" +
                    each.key + "\" is not a key " +
                    (_where.empty() ? "a bitfield" : "it") +
                    " has, and was passed over");
            }
        }

        return;
    }

    /**
     * @brief Reads an integer: a JSON number, or a string C would read as one.
     *
     * @param[in]  _value  the value.
     * @param[out] _out    the integer.
     * @return `true` if it is one; `false` for a number with a fraction or an
     *         exponent, or anything else. Sets no error.
     */
    static
    bool m_integer(
        const DJsonValue& _value,
        DI64&             _out
    )
    {
        // a JSON number
        if (_value.type == DJsonType::number)
        {
            // an integer, not 1.5 or 1e3
            if (_value.text.find_first_of(".eE") != std::string::npos)
            {
                return false;
            }

            const DParsedInteger parsed = parse_integer(_value.text);

            _out = static_cast<DI64>(parsed.value);

            return parsed.ok;
        }

        // a string
        if (_value.type == DJsonType::string)
        {
            const DParsedInteger parsed = parse_integer(_value.text);

            _out = static_cast<DI64>(parsed.value);

            return parsed.ok;
        }

        return false;
    }

    /**
     * @brief Reads a value of any width: a JSON integer, or a string in any
     *        base.
     *
     * @param[in]  _value     the value.
     * @param[in]  _where     its path.
     * @param[out] _out       its bits.
     * @param[out] _negative  whether it was negative.
     * @return `true` if it was read; `false` with the error set, and its path.
     */
    bool m_number(
        const DJsonValue&  _value,
        const std::string& _where,
        DWide&             _out,
        bool&              _negative
    )
    {
        std::string text = _value.text;

        // neither a number nor a string
        if ( (_value.type != DJsonType::number) &&
             (_value.type != DJsonType::string) )
        {
            return m_fail(_where,
                          "a number, or a string such as \"0x1F\"");
        }

        // a number with a fraction or an exponent
        if ( (_value.type == DJsonType::number) &&
             (text.find_first_of(".eE") != std::string::npos) )
        {
            return m_fail(_where,
                          text + " is not an integer");
        }

        const DParsedWide parsed = parse_wide(text);

        // not a number
        if (!parsed.ok)
        {
            return m_fail(_where,
                          "\"" + text + "\" is not a number: " +
                            parsed.error);
        }

        _out      = parsed.value;
        _negative = parsed.negative;

        return true;
    }

    /**
     * @brief Reads a member that is a count or a position, if there.
     *
     * @param[in]  _object  the object.
     * @param[in]  _key     the member's key.
     * @param[in]  _where   the object's path.
     * @param[out] _out     the number, when the member is there.
     * @return `true` if it is not there, or is a number from 0 to the widest
     *         sheet; `false` with the error set, and its path.
     */
    bool m_small(
        const DJsonValue&  _object,
        const char*        _key,
        const std::string& _where,
        int&               _out
    )
    {
        const DJsonValue* const found = _object.find(_key);
        DI64                    value = 0;

        // not there
        if (found == nullptr)
        {
            return true;
        }

        // not a number, or outside 0 to the widest
        if ( (!m_integer(*found,
                         value))  ||
             (value < 0)          ||
             (value > MAX_WIDTH) )
        {
            return m_fail(_where,
                          std::string("\"") + _key + "\" is a "
                          "number from 0 to " +
                          format_dec(static_cast<DU64>(MAX_WIDTH)));
        }

        _out = static_cast<int>(value);

        return true;
    }

    /**
     * @brief Reads a member that is true or false, if there.
     *
     * @param[in]  _object  the object.
     * @param[in]  _key     the member's key.
     * @param[in]  _where   the object's path.
     * @param[out] _out     the flag, when the member is there.
     * @return `true` if it is not there, or is a boolean; `false` with the
     *         error set, and its path.
     */
    bool m_flag(
        const DJsonValue&  _object,
        const char*        _key,
        const std::string& _where,
        bool&              _out
    )
    {
        const DJsonValue* found = _object.find(_key);

        // not there
        if (found == nullptr)
        {
            return true;
        }

        // not a boolean
        if (found->type != DJsonType::boolean)
        {
            return m_fail(_where,
                          std::string("\"") + _key +
                            "\" is true or false");
        }

        _out = found->flag;

        return true;
    }

    /**
     * @brief Reads a member that is one of an enumeration's words, if there.
     *
     * @param[in]  _object  the object.
     * @param[in]  _key     the member's key.
     * @param[in]  _where   the object's path.
     * @param[out] _out     the enumerator, when the member is there.
     * @return `true` if it is not there, or is one of the words; `false` with
     *         the error set, and its path.
     */
    template<typename Enum>
    bool m_word(
        const DJsonValue&  _object,
        const char*        _key,
        const std::string& _where,
        Enum&              _out
    )
    {
        const DJsonValue* found = _object.find(_key);

        // not there
        if (found == nullptr)
        {
            return true;
        }

        // not one of its words
        if ( (found->type != DJsonType::string) ||
             (!read_enum(found->text,
                         _out)) )
        {
            return m_fail(_where,
                          std::string("\"") + _key + "\" is not one "
                          "of its words: \"" + found->text + "\"");
        }

        return true;
    }

    /**
     * @brief Reads "bits": "4..6", "4", or [4, 6], either way round, as a
     *        lowest bit and a width.
     *
     * @param[in]  _value  the member's value.
     * @param[in]  _where  its path.
     * @param[out] _lsb    the lowest bit.
     * @param[out] _width  the width.
     * @return `true` if it was read, its bits within the widest sheet; `false`
     *         with the error set, and its path.
     */
    bool m_span(
        const DJsonValue&  _value,
        const std::string& _where,
        int&               _lsb,
        int&               _width
    )
    {
        DI64 first = 0;
        DI64 last  = 0;

        // [low, high], or [high, low]
        if ( (_value.type == DJsonType::array)  &&
             (_value.items.size() == 2)         &&
             (m_integer(_value.items[0],
                        first))                 &&
             (m_integer(_value.items[1],
                        last)) )
        {
            // [low, high], or [high, low]
        }
        else if (_value.type == DJsonType::string)
        {
            const std::size_t dots = _value.text.find("..");
            const std::string low  = _value.text.substr(0,
                                                        dots);
            const std::string high = (dots == std::string::npos)
                                         ? low
                                         : _value.text.substr(dots + 2);

            // a part that is no number
            if ( (!m_integer(DJsonValue::string(low),
                             first)) ||
                 (!m_integer(DJsonValue::string(high),
                             last)) )
            {
                return m_fail(_where,
                              "\"bits\" is \"lowest..highest\", "
                              "such as \"4..6\": not \"" + _value.text + "\"");
            }
        }
        else
        {
            return m_fail(_where,
                          "\"bits\" is \"lowest..highest\", such as "
                          "\"4..6\", or [4, 6]");
        }

        // a bit outside the widest sheet
        if ( (first < 0)           ||
             (last < 0)            ||
             (first >= MAX_WIDTH)  ||
             (last >= MAX_WIDTH) )
        {
            return m_fail(_where,
                          "\"bits\" are from 0 to " +
                          format_dec(static_cast<DU64>(MAX_WIDTH - 1)));
        }

        _lsb   = static_cast<int>(std::min(first,
                                           last));
        _width = static_cast<int>(std::max(first,
                                           last) -
                                  std::min(first,
                                           last) + 1);

        return true;
    }

    /**
     * @brief Reads the keys every row may have.
     *
     * @param[in]     _object  the row's object.
     * @param[in]     _where   its path.
     * @param[in,out] _row     the row they are read into.
     * @return `true` if they were read; `false` with the error set, and its
     *         path.
     */
    bool m_common(
        const DJsonValue&  _object,
        const std::string& _where,
        DRow&              _row
    )
    {
        _row.note       = text_of(_object,
                                  "note",
                                  "");
        _row.short_name = text_of(_object,
                                  "short",
                                  "");
        _row.prefix     = text_of(_object,
                                  "prefix",
                                  "");
        _row.suffix     = text_of(_object,
                                  "suffix",
                                  "");

        const std::string colour = text_of(_object,
                                           "colour",
                                           "");

        // a colour that does not read
        if ( (!colour.empty()) &&
             (!parse_rgba(colour,
                          _row.colour)) )
        {
            return m_fail(_where,
                          "\"colour\" is \"#RRGGBB\" or "
                          "\"#RRGGBBAA\": not \"" + colour + "\"");
        }

        return ( (m_flag(_object,
                         "transparent",
                         _where,
                         _row.transparent))  &&
                 (m_flag(_object,
                         "emit",
                         _where,
                         _row.emit))         &&
                 (m_word(_object,
                         "radix",
                         _where,
                         _row.fmt))          &&
                 (m_word(_object,
                         "int_suffix",
                         _where,
                         _row.suf))          &&
                 (m_small(_object,
                          "digits",
                          _where,
                          _row.digits)) );
    }

    /**
     * @brief Reads an array of rows into a group.
     *
     * @param[in] _rows    the array.
     * @param[in] _parent  the id of the group or range they go into.
     * @param[in] _where   the array's path.
     * @return `true` if every row was read; `false` with the error set, and its
     *         path.
     */
    bool m_read_rows(
        const DJsonValue&  _rows,
        int                _parent,
        const std::string& _where
    )
    {
        // not an array
        if (_rows.type != DJsonType::array)
        {
            return m_fail(_where,
                          "\"rows\" is an array of rows");
        }

        // each row
        for (std::size_t i = 0; i < _rows.items.size(); ++i)
        {
            const std::string where = _where + "[" + format_dec(i) + "]";

            // one that does not read
            if (!m_read_row(_rows.items[i],
                            _parent,
                            where))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Reads one row: a group if it has "group", else a symbol.
     *
     * @param[in] _entry   the row's object.
     * @param[in] _parent  the id of the group or range it goes into.
     * @param[in] _where   its path.
     * @return `true` if it was read; `false` with the error set, and its path.
     */
    bool m_read_row(
        const DJsonValue&  _entry,
        int                _parent,
        const std::string& _where
    )
    {
        // not an object
        if (_entry.type != DJsonType::object)
        {
            return m_fail(_where,
                          "a row is an object: {\"name\": ...} or "
                          "{\"group\": ...}");
        }

        // a group
        if (has(_entry,
                "group"))
        {
            return m_read_group(_entry,
                                _parent,
                                _where);
        }

        return m_read_symbol(_entry,
                             _parent,
                             _where);
    }

    /**
     * @brief Reads a group, and its rows.
     *
     * @param[in] _entry   the group's object.
     * @param[in] _parent  the id of the group or range it goes into.
     * @param[in] _where   its path.
     * @return `true` if it and its rows were read; `false` with the error set,
     *         and its path.
     */
    bool m_read_group(
        const DJsonValue&  _entry,
        int                _parent,
        const std::string& _where
    )
    {
        DRow made;
        made.kind = DRowKind::group;
        made.name = text_of(_entry,
                            "group",
                            "");

        const std::string where = _where + " (" + made.name + ")";

        m_unknown_keys(_entry,
                       where,
                       { "group", "note", "short", "prefix", "suffix",
                         "colour", "emit", "radix", "int_suffix", "digits",
                         "exclusive", "isolate", "name_children",
                         "collapsed", "rows", "transparent" });

        // its keys and flags
        if ( (!m_common(_entry,
                        where,
                        made))              ||
             (!m_flag(_entry,
                      "exclusive",
                      where,
                      made.exclusive))      ||
             (!m_flag(_entry,
                      "isolate",
                      where,
                      made.isolate))        ||
             (!m_flag(_entry,
                      "name_children",
                      where,
                      made.name_children))  ||
             (!m_flag(_entry,
                      "collapsed",
                      where,
                      made.collapsed)) )
        {
            return false;
        }

        const int               id   = insert_row(m_sheet,
                                                  _parent,
                                                  -1,
                                                  made);
        const DJsonValue* const rows = _entry.find("rows");

        return ( (rows == nullptr) ||
                 (m_read_rows(*rows,
                              id,
                              _where + ".rows")) );
    }

    /**
     * @brief Reads a symbol, and the values and rows it holds.
     *
     * @param[in] _entry   the symbol's object.
     * @param[in] _parent  the id of the group or range it goes into.
     * @param[in] _where   its path.
     * @return `true` if it was read; `false` with the error set, and its path.
     *
     * A row has one definition: bit, bits or lsb, number, value, expr, or body.
     * A value that names its range is placed once every row is made.
     */
    bool m_read_symbol(
        const DJsonValue&  _entry,
        int                _parent,
        const std::string& _where
    )
    {
        DRow made;
        made.kind = DRowKind::symbol;
        made.name = text_of(_entry,
                            "name",
                            "");

        // no name
        if (made.name.empty())
        {
            return m_fail(_where,
                          "a symbol has a \"name\"; a group, "
                          "\"group\"");
        }

        const std::string where = _where + " (" + made.name + ")";

        m_unknown_keys(_entry,
                       where,
                       { "name", "note", "short", "prefix", "suffix",
                         "colour", "emit", "radix", "int_suffix", "digits",
                         "bit", "bits", "lsb", "width", "values", "field",
                         "number", "encoding", "bias", "value", "expr",
                         "body", "params", "callable", "rows",
                         "exclusive", "isolate", "name_children",
                         "collapsed", "transparent" });

        // its keys
        if (!m_common(_entry,
                      where,
                      made))
        {
            return false;
        }

        std::string kind;

        // not one definition, or it does not read
        if ( (!m_one_definition(_entry,
                                where,
                                kind)) ||
             (!m_read_definition(_entry,
                                 where,
                                 kind,
                                 made)) )
        {
            return false;
        }

        const int id = insert_row(m_sheet,
                                  _parent,
                                  -1,
                                  made);

        // rows in a row that cannot hold them
        if ( (has(_entry,
                  "rows")) &&
             (made.def != DDefKind::range) )
        {
            return m_fail(where,
                          "nested rows require a range or group");
        }

        // a value that names its range: placed later
        if ( (made.def == DDefKind::field_value) &&
             (has(_entry,
                  "field")) )
        {
            m_pending.push_back({ id, text_of(_entry,
                                              "field",
                                              ""), where });
        }

        const DJsonValue* const values = _entry.find("values");

        // its values do not read
        if ( (values != nullptr) &&
             (!m_read_values(*values,
                             _parent,
                             id,
                             where + ".values")) )
        {
            return false;
        }

        const DJsonValue* const children = _entry.find("rows");

        return ( (children == nullptr) ||
                 (m_read_rows(*children,
                              id,
                              where + ".rows")) );
    }

    /**
     * @brief Finds the one definition a symbol has.
     *
     * @param[in]  _entry  the symbol's object.
     * @param[in]  _where  its path.
     * @param[out] _kind   the key that defines it: bit, bits, lsb, number,
     *                     value, expr or body.
     * @return `true` if it has one; `false` with the error set, and its path,
     *         if it has none, or two, or values that no range holds.
     *
     * A number makes a value in a range; bits, or lsb, without one, a range.
     */
    bool m_one_definition(
        const DJsonValue&  _entry,
        const std::string& _where,
        std::string&       _kind
    )
    {
        // one definition: a value's span is its own, not a range's
        const bool               number  = has(_entry,
                                               "number");
        const bool               spanned = ( (has(_entry,
                                                  "bits")) ||
                                             (has(_entry,
                                                  "lsb")) );
        std::vector<std::string> kinds;

        // each kind of definition
        for (const char* key : { "bit", "value", "expr", "body" })
        {
            // given
            if (has(_entry,
                    key))
            {
                kinds.emplace_back(key);
            }
        }

        // a number: a value; else bits, a range
        if (number)
        {
            kinds.emplace_back("number");
        }
        else if (spanned)
        {
            kinds.emplace_back(has(_entry,
                                   "bits") ? "bits" : "lsb");
        }

        // no definition
        if (kinds.empty())
        {
            return m_fail(_where,
                          "no definition: give it \"bit\", \"bits\", "
                          "\"number\" (a value in a range), \"value\" (a "
                          "literal), \"expr\" or \"body\" (a macro)");
        }

        // two
        if (kinds.size() > 1)
        {
            return m_fail(_where,
                          "two definitions, \"" + kinds[0] +
                          "\" and \"" + kinds[1] + "\": a row has one");
        }

        // values on a row that is not a range
        if ( (has(_entry,
                  "values")) &&
             ( (number) ||
               (!spanned) ) )
        {
            return m_fail(_where,
                          "\"values\" belong to a range: a row with "
                          "\"bits\", or \"lsb\" and \"width\"");
        }

        _kind = kinds.front();

        return true;
    }

    /**
     * @brief Reads a symbol's definition, by the key that gives it, and a
     *        range's flags.
     *
     * @param[in]     _entry  the symbol's object.
     * @param[in]     _where  its path.
     * @param[in]     _kind   the key that defines it, as m_one_definition
     *                        found it.
     * @param[in,out] _made   the row, given its definition.
     * @return `true` if it was read; `false` with the error set, and its path.
     */
    bool m_read_definition(
        const DJsonValue&  _entry,
        const std::string& _where,
        const std::string& _kind,
        DRow&              _made
    )
    {
        // each definition by its kind
        if (_kind == "bit")
        {
            _made.def = DDefKind::bit;

            // the bit does not read
            if (!m_small(_entry,
                         "bit",
                         _where,
                         _made.bit))
            {
                return false;
            }
        }
        else if ( (_kind == "bits")  ||
                  (_kind == "lsb")   ||
                  (_kind == "number") )
        {
            const bool number = (_kind == "number");

            _made.def = number ? DDefKind::field_value : DDefKind::range;

            // its bits do not read
            if (!m_read_span(_entry,
                             _where,
                             number,
                             _made))
            {
                return false;
            }
        }
        else if (_kind == "value")
        {
            _made.def = DDefKind::literal;

            // its value does not read
            if (!m_number_literal(_entry,
                                  _where,
                                  _made))
            {
                return false;
            }
        }
        else if (_kind == "expr")
        {
            _made.def  = DDefKind::expression;
            _made.expr = text_of(_entry,
                                 "expr",
                                 "");
        }
        else
        {
            _made.def    = DDefKind::macro;
            _made.body   = text_of(_entry,
                                   "body",
                                   "");
            _made.params = text_of(_entry,
                                   "params",
                                   "");

            // callable does not read
            if (!m_flag(_entry,
                        "callable",
                        _where,
                        _made.callable))
            {
                return false;
            }
        }

        // a range's flags
        if ( (_made.def == DDefKind::range) &&
             ( (!m_flag(_entry,
                        "name_children",
                        _where,
                        _made.name_children))  ||
               (!m_flag(_entry,
                        "exclusive",
                        _where,
                        _made.exclusive))      ||
               (!m_flag(_entry,
                        "isolate",
                        _where,
                        _made.isolate))        ||
               (!m_flag(_entry,
                        "collapsed",
                        _where,
                        _made.collapsed)) ) )
        {
            return false;
        }

        return true;
    }

    /**
     * @brief Reads a range's bits, or a value's: its range by name, or its own
     *        bits; and a value's number, encoding and bias.
     *
     * @param[in]     _entry  the row's object.
     * @param[in]     _where  its path.
     * @param[in]     _value  whether the row is a value, not a range.
     * @param[in,out] _row    the row they are read into.
     * @return `true` if they were read; `false` with the error set, and its
     *         path.
     */
    bool m_read_span(
        const DJsonValue&  _entry,
        const std::string& _where,
        bool               _value,
        DRow&              _row
    )
    {
        // a value with its range named and its own bits
        if ( (_value)        &&
             (has(_entry,
                  "field"))  &&
             ( (has(_entry,
                    "bits")) ||
               (has(_entry,
                    "lsb")) ) )
        {
            return m_fail(_where,
                          "a value names its range (\"field\") or "
                          "gives its own bits, not both");
        }

        // a value with neither
        if ( (_value)         &&
             (!has(_entry,
                   "field"))  &&
             (!has(_entry,
                   "bits"))   &&
             (!has(_entry,
                   "lsb")) )
        {
            return m_fail(_where,
                          "a value names its range (\"field\") or "
                          "gives its own bits (\"bits\")");
        }

        // "bits"
        if (has(_entry,
                "bits"))
        {
            // with "lsb" or "width" too
            if ( (has(_entry,
                      "lsb")) ||
                 (has(_entry,
                      "width")) )
            {
                return m_fail(_where,
                              "\"bits\", or \"lsb\" and \"width\": "
                              "not both");
            }

            // they do not read
            if (!m_span(*_entry.find("bits"),
                        _where,
                        _row.lsb,
                        _row.width))
            {
                return false;
            }
        }
        else if (has(_entry,
                     "lsb"))
        {
            _row.width = 1;

            // "lsb" and "width" do not read
            if ( (!m_small(_entry,
                           "lsb",
                           _where,
                           _row.lsb)) ||
                 (!m_small(_entry,
                           "width",
                           _where,
                           _row.width)) )
            {
                return false;
            }
        }

        // a range: no number
        if (!_value)
        {
            return true;
        }

        return m_read_number(_entry,
                             _where,
                             _row);
    }

    /**
     * @brief Reads a value's number, its encoding and its bias.
     *
     * @param[in]     _entry  the value's object.
     * @param[in]     _where  its path.
     * @param[in,out] _row    the row they are read into.
     * @return `true` if they were read; `false` with the error set, and its
     *         path.
     */
    bool m_read_number(
        const DJsonValue&  _entry,
        const std::string& _where,
        DRow&              _row
    )
    {
        DI64 value = 0;

        // not an integer
        if (!m_integer(*_entry.find("number"),
                       value))
        {
            return m_fail(_where,
                          "\"number\" is an integer, or a string "
                          "such as \"-0x10\"");
        }

        _row.number = value;

        // the encoding does not read
        if (!m_word(_entry,
                    "encoding",
                    _where,
                    _row.enc))
        {
            return false;
        }

        const DJsonValue* const bias = _entry.find("bias");

        // a bias that is not an integer
        if ( (bias != nullptr) &&
             (!m_integer(*bias,
                         _row.bias)) )
        {
            return m_fail(_where,
                          "\"bias\" is an integer");
        }

        return true;
    }

    /**
     * @brief Reads a literal's value: a number, which may be negative, of any
     *        width.
     *
     * @param[in]     _entry  the literal's object.
     * @param[in]     _where  its path.
     * @param[in,out] _row    the row it is read into.
     * @return `true` if it was read; `false` with the error set, and its path.
     */
    bool m_number_literal(
        const DJsonValue&  _entry,
        const std::string& _where,
        DRow&              _row
    )
    {
        bool negative = false;

        // the value does not read
        if (!m_number(*_entry.find("value"),
                      _where,
                      _row.literal,
                      negative))
        {
            return false;
        }

        _row.negative = negative;

        return true;
    }

    /**
     * @brief Reads a range's named values, each a row after it: a number, or an
     *        object with its number and the rest.
     *
     * @param[in] _values  the "values" object.
     * @param[in] _parent  the id of the group the range is in.
     * @param[in] _field   the range's id.
     * @param[in] _where   the object's path.
     * @return `true` if every value was read; `false` with the error set, and
     *         its path.
     */
    bool m_read_values(
        const DJsonValue&  _values,
        int                _parent,
        int                _field,
        const std::string& _where
    )
    {
        // not an object
        if (_values.type != DJsonType::object)
        {
            return m_fail(_where,
                          "\"values\" is an object: {\"NAME\": 2}");
        }

        // each value
        for (const DJsonMember& each : _values.members)
        {
            const std::string where = _where + "." + each.key;
            DRow              made;

            made.kind  = DRowKind::symbol;
            made.def   = DDefKind::field_value;
            made.name  = each.key;
            made.field = _field;

            // an object: its number and the rest
            if (each.value.type == DJsonType::object)
            {
                m_unknown_keys(each.value,
                               where,
                               { "number", "encoding", "bias", "note",
                                 "short", "prefix", "suffix", "colour",
                                 "emit", "radix", "int_suffix", "digits",
                                 "transparent" });

                // no number
                if (!has(each.value,
                         "number"))
                {
                    return m_fail(where,
                                  "a value's object has its "
                                  "\"number\"");
                }

                // its keys, or its number, do not read
                if ( (!m_common(each.value,
                                where,
                                made)) ||
                     (!m_read_number(each.value,
                                     where,
                                     made)) )
                {
                    return false;
                }
            }
            else if (!m_integer(each.value,
                                made.number))
            {
                return m_fail(where,
                              "a value is a number, or an object "
                              "with its \"number\"");
            }

            (void)insert_row(m_sheet,
                             _parent,
                             -1,
                             made);
        }

        return true;
    }

    /**
     * @brief Reads the sheet's segments, if it has any; those given are the
     *        sheet's own, not made every so many bits.
     *
     * @return `true` if they were read; `false` with the error set, and its
     *         path.
     */
    bool m_read_segments()
    {
        const DJsonValue* segments = m_in.find("segments");

        // none
        if (segments == nullptr)
        {
            return true;
        }

        // not an array
        if (segments->type != DJsonType::array)
        {
            return m_fail("segments",
                          "an array of {\"name\", \"bits\"}");
        }

        // each segment
        for (std::size_t i = 0; i < segments->items.size(); ++i)
        {
            const DJsonValue& each  = segments->items[i];
            const std::string where = "segments[" + format_dec(i) + "]";
            DColumnSegment    made;
            int               lsb   = 0;
            int               width = 1;

            // not an object with bits
            if ( (each.type != DJsonType::object) ||
                 (!has(each,
                       "bits")) )
            {
                return m_fail(where,
                              "a segment is {\"name\": ..., "
                              "\"bits\": \"lowest..highest\"}");
            }

            m_unknown_keys(each,
                           where,
                           { "name", "bits", "collapsed",
                             "colour" });

            // its bits or its flag do not read
            if ( (!m_span(*each.find("bits"),
                          where,
                          lsb,
                          width)) ||
                 (!m_flag(each,
                          "collapsed",
                          where,
                          made.collapsed)) )
            {
                return false;
            }

            const std::string colour = text_of(each,
                                               "colour",
                                               "");

            // a colour that does not read
            if ( (!colour.empty()) &&
                 (!parse_rgba(colour,
                              made.colour)) )
            {
                return m_fail(where,
                              "\"colour\" is \"#RRGGBBAA\"");
            }

            made.name = text_of(each,
                                "name",
                                "");
            made.lsb  = lsb;
            made.msb  = lsb + width - 1;
            m_sheet.segments.push_back(std::move(made));
        }

        // segments given are the sheet's own, not made every n bits
        m_sheet.grid.auto_segments = 0;

        return true;
    }

    /**
     * @brief The second pass: each value that names its range finds it, as an
     *        expression finds a name.
     *
     * @return `true` if each range was found, and is a bit or a range; `false`
     *         with the error set, and its path.
     */
    bool m_place_values()
    {
        // no value names its range
        if (m_pending.empty())
        {
            return true;
        }

        const DResolution resolved = resolve(m_sheet);

        // each value that names one
        for (const DPending& each : m_pending)
        {
            std::string error;
            const int   found = find_name(resolved,
                                          each.field,
                                          each.id,
                                          error);
            const DRow* field = find_row(m_sheet,
                                         found);

            // no row by that name
            if ( (found == 0) ||
                 (field == nullptr) )
            {
                return m_fail(each.where,
                              "its \"field\", " + each.field +
                              ", names no row: " + error);
            }

            // not a bit or a range
            if ( (field->kind != DRowKind::symbol) ||
                 ( (field->def != DDefKind::range) &&
                   (field->def != DDefKind::bit) ) )
            {
                return m_fail(each.where,
                              "its \"field\", " + each.field +
                              ", is not a range");
            }

            find_row(m_sheet,
                     each.id)->field = found;
        }

        return true;
    }

    const DJsonValue&     m_in;
    DJsonRead&            m_out;
    DSheet                m_sheet;
    std::vector<DPending> m_pending;
};


//==============================================================================
// 3.  WRITING
//==============================================================================

/**
 * @brief Finds the members of an object that a default one does not have the
 *        same.
 *
 * @param[in] _object   the object.
 * @param[in] _default  the default one.
 * @return those members.
 */
DJsonValue
differences(
    const DJsonValue& _object,
    const DJsonValue& _default
)
{
    DJsonValue out = DJsonValue::object();

    // each member
    for (const DJsonMember& each : _object.members)
    {
        const DJsonValue* const was = _default.find(each.key);

        // the default lacks it, or has it otherwise
        if ( (was == nullptr) ||
             (write_json(*was) != write_json(each.value)) )
        {
            out.set(each.key,
                    each.value);
        }
    }

    return out;
}

// DBitfieldWriter
//   class: a sheet as a bitfield: each row in as few keys as say what it is. A
// range takes the values that follow it in its group as its "values"; a value
// anywhere else names its range by its macro name.
class DBitfieldWriter
{
public:
    /**
     * @brief Makes a writer, resolving the sheet once, for the macro names
     *        values name their ranges by.
     *
     * @param[in] _sheet  the sheet.
     *
     * Keeps the sheet, and resolves it once, for the macro names values name
     * their ranges by.
     */
    explicit
    DBitfieldWriter(
        const DSheet& _sheet
    )
        : m_sheet(_sheet),
          m_res(resolve(_sheet))
    {}

    /**
     * @brief Writes the bitfield.
     *
     * @return the JSON's text.
     *
     * The format, version, title and width; then only what differs from a new
     * sheet of that title and width: its affixes and trims, numbering, probe,
     * environment and definition files; its rows, its segments, and the
     * generator's settings.
     */
    std::string run()
    {
        DJsonValue out   = DJsonValue::object();
        DSheet     fresh = make_sheet(m_sheet.title,
                                      m_sheet.width);

        out.set("format",
                DJsonValue::string(BITFIELD_FORMAT));
        out.set("version",
                DJsonValue::number(BITFIELD_VERSION));
        out.set("title",
                DJsonValue::string(m_sheet.title));
        out.set("width",
                DJsonValue::number(m_sheet.width));

        m_write_keys(out,
                     fresh);

        out.set("rows",
                m_rows(m_sheet.root));

        // segments
        if (!m_sheet.segments.empty())
        {
            out.set("segments",
                    m_segments());
        }

        const DJsonValue generator = differences(generator_object(m_sheet.gen),
                                                 generator_object(fresh.gen));

        // generator settings a new sheet does not have
        if (!generator.members.empty())
        {
            out.set("generator",
                    generator);
        }

        return write_json(out);
    }

private:
    /**
     * @brief Writes the sheet's own keys, each only when it differs from a new
     *        sheet's.
     *
     * @param[in,out] _out    the object.
     * @param[in]     _fresh  a new sheet of the title and width.
     *
     * The sheet's own keys, each only when it differs from a new sheet's: its
     * affixes and trims, numbering, which end is shown first, byte order,
     * probe, environment and definition files.
     */
    void m_write_keys(
        DJsonValue&   _out,
        const DSheet& _fresh
    ) const
    {
        m_maybe(_out,
                "prefix",
                m_sheet.prefix);
        m_maybe(_out,
                "suffix",
                m_sheet.suffix);
        m_maybe(_out,
                "trim_both",
                m_sheet.trim_both);
        m_maybe(_out,
                "trim_left",
                m_sheet.trim_left);
        m_maybe(_out,
                "trim_right",
                m_sheet.trim_right);

        // numbering, if not the default
        if (m_sheet.bits != _fresh.bits)
        {
            _out.set("numbering",
                     DJsonValue::string(enum_word(m_sheet.bits)));
        }

        // which end is shown first, if not the default
        if (m_sheet.msb_left != _fresh.msb_left)
        {
            _out.set("msb_left",
                     DJsonValue::boolean(m_sheet.msb_left));
        }

        // byte order, if not the default
        if (m_sheet.bytes != _fresh.bytes)
        {
            _out.set("byte_order",
                     DJsonValue::string(enum_word(m_sheet.bytes)));
        }

        // a probe value
        if (m_sheet.probe.any())
        {
            _out.set("probe",
                     DJsonValue::string(
                         "0x" + format_hex(m_sheet.probe,
                                           0,
                                           true)));
        }

        m_maybe(_out,
                "environment",
                m_sheet.environment);

        // no definition files
        if (m_sheet.definitions.empty())
        {
            return;
        }

        DJsonValue files = DJsonValue::array();

        // each file
        for (const DDefinitionSource& source : m_sheet.definitions)
        {
            DJsonValue entry = DJsonValue::object();
            entry.set("path",
                      DJsonValue::string(source.path));
            entry.set("text",
                      DJsonValue::string(source.text));
            files.items.push_back(std::move(entry));
        }

        _out.set("definitions",
                 std::move(files));

        return;
    }

    /**
     * @brief Writes the sheet's column segments.
     *
     * @return the array.
     *
     * The sheet's column segments: each its name and bits, and whether it is
     * collapsed and its colour when they are not a new segment's.
     */
    DJsonValue m_segments() const
    {
        DJsonValue segments = DJsonValue::array();

        // each segment
        for (const DColumnSegment& each : m_sheet.segments)
        {
            DJsonValue made = DJsonValue::object();

            made.set("name",
                     DJsonValue::string(each.name));
            made.set("bits",
                     DJsonValue::string(
                         bits_text(each.lsb,
                                   each.msb - each.lsb + 1)));

            // collapsed
            if (each.collapsed)
            {
                made.set("collapsed",
                         DJsonValue::boolean(true));
            }

            // its own colour
            if (each.colour != 0)
            {
                made.set("colour",
                         DJsonValue::string(rgba_text(each.colour)));
            }

            segments.push(std::move(made));
        }

        return segments;
    }

    /**
     * @brief Writes a string member, when it is not empty.
     *
     * @param[in,out] _object  the object written.
     * @param[in]     _key     the member's key.
     * @param[in]     _text    the text.
     */
    static
    void m_maybe(
        DJsonValue&        _object,
        const char*        _key,
        const std::string& _text
    )
    {
        // not empty
        if (!_text.empty())
        {
            _object.set(_key,
                        DJsonValue::string(_text));
        }

        return;
    }

    /**
     * @brief Writes the keys every row may have, where they are not the
     *        defaults.
     *
     * @param[in,out] _object  the object written.
     * @param[in]     _row     the row.
     */
    static
    void m_common(
        DJsonValue& _object,
        const DRow& _row
    )
    {
        m_maybe(_object,
                "note",
                _row.note);
        m_maybe(_object,
                "short",
                _row.short_name);
        m_maybe(_object,
                "prefix",
                _row.prefix);
        m_maybe(_object,
                "suffix",
                _row.suffix);

        // its own colour
        if (_row.colour != 0)
        {
            _object.set("colour",
                        DJsonValue::string(rgba_text(_row.colour)));
        }

        // transparent
        if (_row.transparent)
        {
            _object.set("transparent",
                        DJsonValue::boolean(true));
        }

        // not written to the header
        if (!_row.emit)
        {
            _object.set("emit",
                        DJsonValue::boolean(false));
        }

        // its own radix
        if (_row.fmt != DRadix::inherit)
        {
            _object.set("radix",
                        DJsonValue::string(enum_word(_row.fmt)));
        }

        // its own suffix
        if (_row.suf != DIntSuffix::inherit)
        {
            _object.set("int_suffix",
                        DJsonValue::string(enum_word(_row.suf)));
        }

        // its own digits
        if (_row.digits != 0)
        {
            _object.set("digits",
                        DJsonValue::number(_row.digits));
        }

        return;
    }

    /**
     * @brief Writes a value as its range's "values" hold it.
     *
     * @param[in] _row  the row.
     * @return the entry: its number alone, where nothing else is said of it.
     *
     * a value as its range's "values" hold it: its number alone, where nothing
     * else is said of it.
     */
    static
    DJsonValue m_value_entry(
        const DRow& _row
    )
    {
        DJsonValue out = DJsonValue::object();

        out.set("number",
                integer_value(_row.number));

        // not unsigned binary
        if (_row.enc != DEncoding::unsigned_binary)
        {
            out.set("encoding",
                    DJsonValue::string(enum_word(_row.enc)));
        }

        // a bias
        if (_row.bias != 0)
        {
            out.set("bias",
                    DJsonValue::number(_row.bias));
        }

        m_common(out,
                 _row);

        return (out.members.size() == 1) ? integer_value(_row.number)
                                         : out;
    }

    /**
     * @brief Writes the flags a row that holds rows has that a new one does
     *        not.
     *
     * @param[in,out] _made  the row's object.
     * @param[in]     _row   the row.
     *
     * A row that holds rows - a group, or a range - and the flags it has that a
     * new one does not: not exclusive, naming its rows, isolated, collapsed.
     */
    static
    void m_container_flags(
        DJsonValue& _made,
        const DRow& _row
    )
    {
        // not exclusive
        if (!_row.exclusive)
        {
            _made.set("exclusive",
                      DJsonValue::boolean(false));
        }

        // naming its rows
        if (_row.name_children)
        {
            _made.set("name_children",
                      DJsonValue::boolean(true));
        }

        // isolated
        if (_row.isolate)
        {
            _made.set("isolate",
                      DJsonValue::boolean(true));
        }

        // collapsed
        if (_row.collapsed)
        {
            _made.set("collapsed",
                      DJsonValue::boolean(true));
        }

        return;
    }

    /**
     * @brief Writes a symbol's definition, by its kind.
     *
     * @param[in,out] _made  the row's object.
     * @param[in]     _row   the row.
     *
     * A symbol's definition, by its kind: a bit; a range's bits; a value's
     * range - by name when it is a row - its number, encoding and bias; a
     * literal, negative as a number and else in hexadecimal; an expression; or
     * a macro's parameters and body.
     */
    void m_definition_keys(
        DJsonValue& _made,
        const DRow& _row
    ) const
    {
        // _row kind's definition
        switch (_row.def)
        {
            case DDefKind::bit:
                _made.set("bit",
                          DJsonValue::number(_row.bit));
                break;

            case DDefKind::range:
                _made.set("bits",
                          DJsonValue::string(
                              bits_text(_row.lsb,
                                        _row.width)));
                break;

            case DDefKind::field_value:
            {
                const DResolvedRow* field = m_res.find(_row.field);

                // a value whose range is a row: by its name
                if (field != nullptr)
                {
                    _made.set("field",
                              DJsonValue::string(field->full));
                }
                else
                {
                    _made.set("bits",
                              DJsonValue::string(
                                  bits_text(_row.lsb,
                                            _row.width)));
                }

                _made.set("number",
                          integer_value(_row.number));

                // not unsigned binary
                if (_row.enc != DEncoding::unsigned_binary)
                {
                    _made.set("encoding",
                              DJsonValue::string(enum_word(_row.enc)));
                }

                // a bias
                if (_row.bias != 0)
                {
                    _made.set("bias",
                              DJsonValue::number(_row.bias));
                }

                break;
            }

            case DDefKind::literal:
                _made.set("value",
                          _row.negative
                              ? integer_value(static_cast<DI64>(
                                    _row.literal.low()))
                              : DJsonValue::string(
                                    "0x" + format_hex(_row.literal,
                                                      0,
                                                      true)));
                break;

            case DDefKind::expression:
                _made.set("expr",
                          DJsonValue::string(_row.expr));
                break;

            case DDefKind::macro:
                m_maybe(_made,
                        "params",
                        _row.params);
                _made.set("body",
                          DJsonValue::string(_row.body));

                // callable with no parameters
                if (_row.callable)
                {
                    _made.set("callable",
                              DJsonValue::boolean(true));
                }

                break;
        }

        return;
    }

    /**
     * @brief Writes each row of a group, in order.
     *
     * @param[in] _group  the group.
     * @return the array.
     *
     * Each row of the group, in order: a group with its flags and its rows; a
     * symbol by its kind, then the keys every row may have, the rows a range
     * holds, and the values right after a range gathered as its "values".
     */
    DJsonValue m_rows(
        const DRow& _group
    )
    {
        DJsonValue  out      = DJsonValue::array();
        const auto& children = _group.children;

        // each row
        for (std::size_t i = 0; i < children.size(); ++i)
        {
            const DRow& each = children[i];

            // a group
            if (each.kind == DRowKind::group)
            {
                DJsonValue made = DJsonValue::object();

                made.set("group",
                         DJsonValue::string(each.name));
                m_common(made,
                         each);

                m_container_flags(made,
                                  each);

                made.set("rows",
                         m_rows(each));
                out.push(std::move(made));

                continue;
            }

            DJsonValue made = DJsonValue::object();

            made.set("name",
                     DJsonValue::string(each.name));

            m_definition_keys(made,
                              each);

            m_common(made,
                     each);

            // a range can hold rows too, nested to any depth
            if (can_contain(each))
            {
                m_container_flags(made,
                                  each);

                // rows of its own
                if (!each.children.empty())
                {
                    made.set("rows",
                             m_rows(each));
                }
            }

            // a range takes the values that follow it as its own
            if (each.def == DDefKind::range)
            {
                DJsonValue values = DJsonValue::object();

                // each value right after it that names it, once
                while ( (i + 1 < children.size())                       &&
                        (children[i + 1].kind == DRowKind::symbol)      &&
                        (children[i + 1].def == DDefKind::field_value)  &&
                        (children[i + 1].field == each.id)              &&
                        (values.find(children[i + 1].name) == nullptr) )
                {
                    ++i;
                    values.set(children[i].name,
                               m_value_entry(children[i]));
                }

                // values gathered
                if (!values.members.empty())
                {
                    made.set("values",
                             std::move(values));
                }
            }

            out.push(std::move(made));
        }

        return out;
    }

    const DSheet&     m_sheet;
    const DResolution m_res;
};


//==============================================================================
// 4.  EXPORT
//==============================================================================

/**
 * @brief Writes a row's value: its bits as runs and in hexadecimal, and the
 *        integer C knows it by.
 *
 * @param[in,out] _out    the row's object.
 * @param[in]     _sheet  the sheet.
 * @param[in]     _row    the resolved row.
 *
 * A row's value: its bits as runs and in hexadecimal, and the integer C knows
 * it by - in a wide sheet only when an integer holds it.
 */
void
value_keys(
    DJsonValue&         _out,
    const DSheet&       _sheet,
    const DResolvedRow& _row
)
{
    _out.set("bits",
             DJsonValue::string(runs_text(_row.bits,
                                          1000000)));
    _out.set("value",
             DJsonValue::string(
                 "0x" + format_hex(_row.bits,
                                   0,
                                   true)));

    // the integer C knows it by
    if (is_wide(_sheet.width))
    {
        const DCConstant known = wide_constant(_row);

        // an integer holds it
        if (known.ok)
        {
            _out.set("integer",
                     DJsonValue::string(
                         known.negative
                             ? format_signed(static_cast<DI64>(
                                   known.value))
                             : format_dec(known.value)));
        }
    }
    else
    {
        _out.set("integer",
                 DJsonValue::string(
                     _row.negative
                         ? format_signed(sign_extend(_row.value,
                                                     _sheet.width))
                         : format_dec(_row.value)));
    }

    return;
}

/**
 * @brief Writes what a row's kind has of its own.
 *
 * @param[in,out] _out     the row's object.
 * @param[in]     _row     the resolved row.
 * @param[in]     _source  the row's source in the sheet.
 *
 * What a row's kind has of its own: a value's number, encoding and bias; a
 * literal's sign; an expression; a macro's parameters, body, the type C gives
 * it and what it expands to.
 */
void
definition_keys(
    DJsonValue&         _out,
    const DResolvedRow& _row,
    const DRow&         _source
)
{
    // each kind's own
    switch (_row.def)
    {
        case DDefKind::field_value:
            _out.set("number",
                     integer_value(_row.number));
            _out.set("encoding",
                     DJsonValue::string(enum_word(_source.enc)));

            // a bias
            if (_source.bias != 0)
            {
                _out.set("bias",
                         DJsonValue::number(_source.bias));
            }

            break;

        case DDefKind::literal:
            // negative
            if (_source.negative)
            {
                _out.set("negative",
                         DJsonValue::boolean(true));
            }

            break;

        case DDefKind::expression:
            _out.set("expr",
                     DJsonValue::string(_source.expr));
            break;

        case DDefKind::macro:
            // parameters
            if (!_source.params.empty())
            {
                _out.set("params",
                         DJsonValue::string(_source.params));
            }

            _out.set("body",
                     DJsonValue::string(_source.body));

            // the type C gives it
            if (!_row.ctype.empty())
            {
                _out.set("ctype",
                         DJsonValue::string(_row.ctype));
            }

            // what it expands to
            if (!_row.expansion.empty())
            {
                _out.set("expansion",
                         DJsonValue::string(_row.expansion));
            }

            break;

        default:
            break;
    }

    return;
}

/**
 * @brief Writes one row as it resolves.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _row     the resolved row.
 * @param[in] _source  the row's source in the sheet.
 * @param[in] _path    the names of the groups and ranges it is in.
 * @return the object.
 *
 * One row as it resolves: what it is, where it sits, its bits and value, the
 * integer C knows it by, and what is wrong with it.
 */
DJsonValue
symbol_object(
    const DSheet&                   _sheet,
    const DResolvedRow&             _row,
    const DRow&                     _source,
    const std::vector<std::string>& _path
)
{
    DJsonValue out  = DJsonValue::object();
    DJsonValue path = DJsonValue::array();

    // each group it is in
    for (const std::string& each : _path)
    {
        path.push(DJsonValue::string(each));
    }

    out.set("id",
            DJsonValue::number(_row.id));

    // a group
    if (_row.kind == DRowKind::group)
    {
        out.set("kind",
                DJsonValue::string("group"));
        out.set("name",
                DJsonValue::string(_source.name));
        out.set("path",
                std::move(path));

        // a note
        if (!_source.note.empty())
        {
            out.set("note",
                    DJsonValue::string(_source.note));
        }

        out.set("bits",
                DJsonValue::string(runs_text(_row.bits,
                                             1000000)));

        return out;
    }

    const char* const kinds[] = { "bit", "range", "value", "literal",
                                  "expression", "macro" };

    out.set("kind",
            DJsonValue::string(kinds[static_cast<int>(_row.def)]));
    out.set("name",
            DJsonValue::string(_source.name));
    out.set("macro",
            DJsonValue::string(_row.full));
    out.set("path",
            std::move(path));

    // a note
    if (!_source.note.empty())
    {
        out.set("note",
                DJsonValue::string(_source.note));
    }

    // not written to the header
    if (!_source.emit)
    {
        out.set("emit",
                DJsonValue::boolean(false));
    }

    // a span
    if (_row.span_lsb >= 0)
    {
        out.set("lsb",
                DJsonValue::number(_row.span_lsb));
        out.set("msb",
                DJsonValue::number(_row.span_lsb + _row.span_width -
                                   1));
        out.set("width",
                DJsonValue::number(_row.span_width));
    }

    // a value
    if (_row.has_value)
    {
        value_keys(out,
                   _sheet,
                   _row);
    }

    definition_keys(out,
                    _row,
                    _source);

    // an error
    if (!_row.error.empty())
    {
        out.set("error",
                DJsonValue::string(_row.error));
    }

    return out;
}

/**
 * @brief Writes how a sheet's bits are counted, and a wide sheet's words.
 *
 * @param[in] _sheet  the sheet.
 * @return the object.
 *
 * How a sheet's bits are counted - its width, numbering, which end is shown
 * first and byte order - and a wide sheet's words: their bits, how many, and
 * the prefix of the macros that reach them.
 */
DJsonValue
layout_object(
    const DSheet& _sheet
)
{
    DJsonValue layout = DJsonValue::object();

    layout.set("width",
               DJsonValue::number(_sheet.width));
    layout.set("numbering",
               DJsonValue::string(enum_word(_sheet.bits)));
    layout.set("msb_left",
               DJsonValue::boolean(_sheet.msb_left));
    layout.set("byte_order",
               DJsonValue::string(enum_word(_sheet.bytes)));

    // a wide sheet: its words
    if (is_wide(_sheet.width))
    {
        DJsonValue words = DJsonValue::object();
        const int  word  = word_bits(_sheet);

        words.set("bits",
                  DJsonValue::number(word));
        words.set("count",
                  DJsonValue::number((_sheet.width + word - 1) /
                                     word));
        words.set("macros",
                  DJsonValue::string(bitset_prefix(_sheet)));
        layout.set("words",
                   std::move(words));
    }

    return layout;
}

/**
 * @brief Writes every row that resolves, in the tree's order.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _resolution  the sheet's resolution.
 * @return the array.
 *
 * Every row that resolves, in the tree's order, each with the names of the
 * groups and ranges it is in.
 */
DJsonValue
symbols_array(
    const DSheet&      _sheet,
    const DResolution& _resolution
)
{
    DJsonValue               symbols = DJsonValue::array();
    std::vector<std::string> path;

    walk(_sheet,
         [&](const DRow& _row, const DRow&, int _depth)
         {
             const DResolvedRow* const resolved = _resolution.find(_row.id);

             path.resize(static_cast<std::size_t>(_depth));

             // resolved
             if (resolved != nullptr)
             {
                 symbols.push(symbol_object(_sheet,
                                            *resolved,
                                            _row,
                                            path));
             }

             // a group or range: its rows are in it
             if (can_contain(_row))
             {
                 path.push_back(_row.name);
             }
         });

    return symbols;
}

/**
 * @brief Writes each issue the resolution found.
 *
 * @param[in] _resolution  the sheet's resolution.
 * @return the array.
 *
 * Each issue the resolution found: its level, the symbol it is about, if any,
 * and its message.
 */
DJsonValue
issues_array(
    const DResolution& _resolution
)
{
    DJsonValue issues = DJsonValue::array();

    // each issue
    for (const DIssue& each : _resolution.issues)
    {
        const DResolvedRow* where = _resolution.find(each.row);
        DJsonValue          made  = DJsonValue::object();

        made.set("level",
                 DJsonValue::string(
                     (each.level == DSeverity::error)   ? "error"
                   : (each.level == DSeverity::warning) ? "warning"
                                                       : "note"));
        made.set("symbol",
                 (where != nullptr)
                     ? DJsonValue::string(where->full)
                     : DJsonValue());
        made.set("message",
                 DJsonValue::string(each.message));
        issues.push(std::move(made));
    }

    return issues;
}

/**
 * @brief Writes the generated header's object.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _header  the header.
 * @return the object.
 *
 * The generated header: its file name, level and form, how many macros it has
 * and how many rows it skipped, its notes and its text.
 */
DJsonValue
header_object(
    const DSheet&     _sheet,
    const DGenerated& _header
)
{
    DJsonValue header = DJsonValue::object();
    DJsonValue notes  = DJsonValue::array();

    // each note
    for (const std::string& each : _header.notes)
    {
        notes.push(DJsonValue::string(each));
    }

    header.set("file_name",
               DJsonValue::string(_sheet.gen.file_name));
    header.set("level",
               DJsonValue::string(level_word(_sheet.gen.level)));
    header.set("form",
               DJsonValue::string(
                   (_sheet.gen.form == DGenForm::constants)
                       ? "constants" : "macros"));
    header.set("macros",
               DJsonValue::number(_header.macros));
    header.set("skipped",
               DJsonValue::number(_header.skipped));
    header.set("notes",
               std::move(notes));
    header.set("text",
               DJsonValue::string(_header.text));

    return header;
}

}  // anonymous namespace


//==============================================================================
// 5.  ENTRY POINTS
//==============================================================================

/*
read_json_sheet
  Parsed, then told apart by "format": a sheet's own file, an export, which
holds one, or a bitfield, the format that may be left out. A version newer than
this build reads is refused.
*/
DJsonRead
read_json_sheet(
    std::string_view _text
)
{
    DJsonRead  out;
    DJsonValue in;

    // not JSON
    if (!parse_json(_text,
                    in,
                    out.error))
    {
        return out;
    }

    // not an object
    if (in.type != DJsonType::object)
    {
        out.error = "the JSON is not an object: a sheet, a bitfield or an "
                    "export is one";

        return out;
    }

    const std::string format  = text_of(in,
                                        "format",
                                        "");
    const DJsonValue* version = in.find("version");
    const DI64        newest  = (format == EXPORT_FORMAT) ? EXPORT_VERSION
                                                          : BITFIELD_VERSION;

    // a sheet's own file
    if (format == SHEET_FORMAT)
    {
        out.shape = DJsonShape::sheet;
        out.ok    = sheet_from_object(in,
                                      out.result,
                                      out.error);

        return out;
    }

    // a format it does not read
    if ( (!format.empty())          &&
         (format != EXPORT_FORMAT)  &&
         (format != BITFIELD_FORMAT) )
    {
        out.error = "\"" + format + "\" is not a format this reads: a "
                    "sheet, a bitfield or an export";

        return out;
    }

    // a version newer than this build reads
    if ( (version != nullptr) &&
         (version->as_int(0) > newest) )
    {
        out.error = format + " version " +
                    format_signed(version->as_int(0)) + ": this build reads "
                    "up to version " + format_signed(newest);

        return out;
    }

    // an export: the sheet it holds
    if (format == EXPORT_FORMAT)
    {
        const DJsonValue* const held = in.find("sheet");

        out.shape = DJsonShape::everything;

        // no sheet
        if (held == nullptr)
        {
            out.error = "an export with no \"sheet\"";

            return out;
        }

        out.ok = sheet_from_object(*held,
                                   out.result,
                                   out.error);

        return out;
    }

    out.shape = DJsonShape::bitfield;

    DBitfieldReader reader(in,
                           out);

    (void)reader.run();

    return out;
}

/*
write_bitfield
  A DBitfieldWriter over the sheet, run once.
*/
std::string
write_bitfield(
    const DSheet& _sheet
)
{
    DBitfieldWriter writer(_sheet);

    return writer.run();
}

/*
write_export
  The format and version, the title, the layout, every row with the groups it
is in, the issues, the header with its notes and text, and the sheet itself.
*/
std::string
write_export(
    const DSheet&      _sheet,
    const DResolution& _resolution,
    const DGenerated&  _header
)
{
    DJsonValue out = DJsonValue::object();

    out.set("format",
            DJsonValue::string(EXPORT_FORMAT));
    out.set("version",
            DJsonValue::number(EXPORT_VERSION));
    out.set("title",
            DJsonValue::string(_sheet.title));
    out.set("layout",
            layout_object(_sheet));
    out.set("symbols",
            symbols_array(_sheet,
                          _resolution));
    out.set("issues",
            issues_array(_resolution));
    out.set("header",
            header_object(_sheet,
                          _header));
    out.set("sheet",
            sheet_object(_sheet));

    return write_json(out);
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
