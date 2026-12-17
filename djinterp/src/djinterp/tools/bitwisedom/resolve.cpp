/*******************************************************************************
* djinterp [tools]                                                   resolve.cpp
*
* Resolving a sheet: three passes over its rows.
*   The first walks the tree and lays out what the tree alone decides -
* each row's names, depth, visibility, format and colour. The second
* computes values, recursing into what an expression or a field_value
* depends on, with a stack of rows in progress so that a cycle is reported
* as the chain it is. The third, in reverse order, gathers each group's
* union and then checks the sheet as a whole: duplicate names, overlapping
* allocations, and the usage of every bit.
*
*
* path:      /src/djinterp/tools/bitwisedom/resolve.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::find, std::stable_sort
#include <cctype>     // std::isalnum, std::isalpha, std::isupper
#include <cstddef>    // std::size_t
#include <map>        // std::map
#include <memory>     // std::unique_ptr
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/cenv.hpp"  // DCEnv,
                                                               // run_directives
#include "../../../../inc/djinterp/tools/bitwisedom/expr.hpp"  // parse_expression, evaluate


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  RESOLUTION
//==============================================================================

// DCascade
//   struct: what a row inherits from the groups around it.
struct DCascade
{
    std::string prefix;
    std::string suffix;
    DRadix      fmt     = DRadix::hex;
    DIntSuffix  suf     = DIntSuffix::u;
    bool        visible = true;
    int         depth   = 0;
    int         parent  = 0;
};

/**
 * @brief Splits a trim list into its tokens, longest first.
 *
 * @param[in] _list  the list, comma-separated.
 * @return the tokens.
 *
 * Comma-separated exact tokens; ignore whitespace surrounding a token. Match
 * longest first, so an overlapping shorter token cannot hide a longer one.
 * Empty entries are ignored. A match removes the complete token.
 */
std::vector<std::string>
trim_tokens(
    const std::string& _list
)
{
    std::vector<std::string> tokens;
    std::size_t              start = 0;

    // each entry between commas
    while (start <= _list.size())
    {
        const std::size_t comma = _list.find(',',
                                             start);
        const std::size_t end   = (comma == std::string::npos)
                                      ? _list.size() : comma;
        const std::size_t first = _list.find_first_not_of(" \t\r\n",
                                                          start);

        // an entry with something besides blanks
        if ( (first != std::string::npos) &&
             (first < end) )
        {
            const std::size_t last = _list.find_last_not_of(" \t\r\n",
                                                            end - 1);
            tokens.push_back(_list.substr(first,
                                          last - first + 1));
        }

        // the last entry
        if (comma == std::string::npos)
        {
            break;
        }

        start = comma + 1;
    }

    std::stable_sort(tokens.begin(),
                     tokens.end(),
                     [](const std::string& _a, const std::string& _b)
                     {
                         return _a.size() > _b.size();
                     });

    return tokens;
}

/**
 * @brief Strips boundary tokens from one end of a name, repeatedly.
 *
 * @param[in,out] _name    the name.
 * @param[in]     _tokens  the tokens, longest first.
 * @param[in]     _left    whether it is the start.
 *
 * Strip boundary tokens repeatedly, but never characters inside a name.
 */
void
trim_end(
    std::string&                    _name,
    const std::vector<std::string>& _tokens,
    bool                            _left
)
{
    bool again = true;

    // again while a token was taken off
    while (again)
    {
        again = false;

        // each token
        for (const std::string& token : _tokens)
        {
            // longer than the name
            if (token.size() > _name.size())
            {
                continue;
            }

            const bool matches = _left
                ? _name.compare(0,
                                token.size(),
                                token) == 0
                : _name.compare(_name.size() - token.size(),
                                token.size(),
                                token) == 0;

            // the token at that end: taken off, and every token tried again
            if (matches)
            {
                _name.erase(_left ? 0 : _name.size() - token.size(),
                            token.size());
                again = true;
                break;
            }
        }
    }

    return;
}

/**
 * @brief Trims a node's own name by the sheet's rules.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _name   the name, copied.
 * @return the name trimmed.
 *
 * The rules operate on each node's own name before affixes/ancestor names are
 * concatenated. This preserves separators that belong to those affixes.
 */
std::string
trimmed_local(
    const DSheet& _sheet,
    std::string   _name
)
{
    const auto both  = trim_tokens(_sheet.trim_both);
    const auto left  = trim_tokens(_sheet.trim_left);
    const auto right = trim_tokens(_sheet.trim_right);

    trim_end(_name,
             both,
             true);
    trim_end(_name,
             left,
             true);
    trim_end(_name,
             both,
             false);
    trim_end(_name,
             right,
             false);

    return _name;
}

// DEvalState
//   enum: where a row's value computation stands.
enum class DEvalState
{
    pending,
    running,
    done
};

/**
 * @brief Writes "bit n" or "bits a..b", for messages.
 *
 * @param[in] _lsb    the lowest bit.
 * @param[in] _width  the width.
 * @return the text.
 */
std::string
span_text(
    int _lsb,
    int _width
)
{
    // one bit
    if (_width == 1)
    {
        return "bit " + format_dec(static_cast<DU64>(_lsb));
    }

    return "bits " + format_dec(static_cast<DU64>(_lsb)) + ".." +
           format_dec(static_cast<DU64>(_lsb + _width - 1));
}

/**
 * @brief Writes a set of bits for a message.
 *
 * @param[in] _bits   the bits.
 * @param[in] _width  the sheet's width.
 * @return the text: hex in a sheet an integer holds, runs in a wider one.
 *
 * a set of bits for a message: as hex in a sheet an integer holds, and as its
 * runs in a wider one.
 */
std::string
bits_words(
    const DWide& _bits,
    int          _width
)
{
    // a sheet an integer holds: hex
    if (!is_wide(_width))
    {
        return "0x" + format_hex(_bits.low(),
                                 0,
                                 true);
    }

    return runs_text(_bits,
                     4);
}

// DResolver
//   class: one resolution in progress.
class DResolver
{
public:
    /**
     * @brief Makes a resolver.
     *
     * @param[in]     _sheet  the sheet.
     * @param[in]     _look   the look, whose palette, saturation and brightness
     *                        give the automatic colours.
     * @param[in,out] _out    the resolution to fill.
     *
     * Keeps the sheet and the resolution to fill, and the look's palette,
     * saturation and brightness for the automatic colours.
     */
    DResolver(
        const DSheet&          _sheet,
        const DColourSettings& _look,
        DResolution&           _out
    )
        : m_sheet(_sheet),
          m_out(_out),
          m_palette(_look.palette),
          m_saturation(_look.saturation),
          m_value(_look.value)
    {}

    /**
     * @brief Resolves the sheet, pass by pass.
     *
     * The passes in order: rows laid out with their names, the names checked,
     * C's environment built, every row evaluated, groups gathered, then
     * overlaps, twins, usage and the counts of issues. A row's value is worked
     * out once, after whatever it uses.
     */
    void run()
    {
        m_out.width = m_sheet.width;
        m_out.usage.assign(static_cast<std::size_t>(m_sheet.width),
                           0);

        DCascade top;
        top.prefix = m_sheet.prefix;
        top.suffix = m_sheet.suffix;
        top.fmt    = (m_sheet.gen.base == DRadix::inherit) ? DRadix::hex
                                                           : m_sheet.gen.base;
        top.suf    = (m_sheet.gen.suffix == DIntSuffix::inherit)
                         ? DIntSuffix::u
                         : m_sheet.gen.suffix;

        m_lay_out(m_sheet.root,
                  top,
                  top);
        m_name_check();
        m_build_environment();

        m_state.assign(m_out.rows.size(),
                       DEvalState::pending);

        // each row, after whatever it uses
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            m_evaluate(i);
        }

        m_gather_groups();
        m_check_overlaps();
        m_check_twins();
        m_count_usage();
        m_count_issues();

        return;
    }

private:
    /**
     * @brief Lists an issue; an error is also the row's.
     *
     * @param[in] _level    its severity.
     * @param[in] _index    the row's index.
     * @param[in] _message  the message.
     *
     * Every issue is listed; an error is also the row's, the first one the one
     * it shows, and leaves the row with no value.
     */
    void m_report(
        DSeverity          _level,
        std::size_t        _index,
        const std::string& _message
    )
    {
        DResolvedRow& target = m_out.rows[_index];

        m_out.issues.push_back(DIssue{ _level, target.id, _message });

        // an error is the row's, and the first one is the one it shows
        if ( (_level == DSeverity::error) &&
             (target.error.empty()) )
        {
            target.error     = _message;
            target.has_value = false;
        }

        return;
    }

    /**
     * @brief Lays out a group's rows: the first pass.
     *
     * @param[in] _group      the group.
     * @param[in] _inherited  what its rows inherit.
     * @param[in] _outer      what the group's own group gave.
     *
     * the first pass: names, depth, visibility, format and colour.
     */
    void m_lay_out(
        const DRow&     _group,
        const DCascade& _inherited,
        const DCascade& _outer
    )
    {
        // each row of the group
        for (const DRow& child : _group.children)
        {
            DResolvedRow made;
            made.id       = child.id;
            made.parent   = _group.id;
            made.depth    = _inherited.depth;
            made.kind     = child.kind;
            made.def      = child.def;
            made.local    = child.name;
            made.visible  = _inherited.visible;
            made.children = static_cast<int>(child.children.size());
            made.fmt      = (child.fmt == DRadix::inherit) ? _inherited.fmt
                                                           : child.fmt;
            made.suf      = (child.suf == DIntSuffix::inherit)
                                ? _inherited.suf
                                : child.suf;
            made.prefix   = _inherited.prefix + child.prefix;
            made.suffix   = child.suffix + _inherited.suffix;
            const std::string local_name = trimmed_local(m_sheet,
                                                         child.name);
            made.full = made.prefix + local_name + made.suffix;

            const bool group = (child.kind == DRowKind::group);

            // an automatic colour comes from the palette, groups and symbols
            // counted apart so a new group does not shift every symbol's
            if (child.transparent)
            {
                made.colour = 0;
            }
            else if (child.colour != 0)
            {
                made.colour = child.colour;
            }
            else
            {
                made.colour =
                    palette_colour(m_palette,
                                   group ? (m_groups * 3 + 1) : m_symbols,
                                   m_saturation,
                                   m_value);
            }

            // groups and symbols counted apart
            if (group)
            {
                ++m_groups;
            }
            else
            {
                ++m_symbols;
            }

            m_out.index[made.id] = m_out.rows.size();
            m_out.rows.push_back(std::move(made));
            m_source.push_back(&child);

            // a symbol with no rows
            if (!can_contain(child))
            {
                continue;
            }

            // an isolated group starts again from the sheet's own affixes
            const DCascade& base = child.isolate ? _outer : _inherited;
            DCascade        inner;
            inner.prefix  = base.prefix + child.prefix +
                (child.name_children ? local_name : std::string());
            inner.suffix  = child.suffix + base.suffix;
            inner.fmt     = (child.fmt == DRadix::inherit) ? _inherited.fmt
                                                           : child.fmt;
            inner.suf     = (child.suf == DIntSuffix::inherit)
                                ? _inherited.suf
                                : child.suf;
            inner.visible = ( (_inherited.visible) &&
                              (!child.collapsed) );
            inner.depth   = _inherited.depth + 1;
            inner.parent  = child.id;

            m_lay_out(child,
                      inner,
                      _outer);
        }

        return;
    }

    /**
     * @brief Checks the symbols' names.
     *
     * a symbol needs a C identifier for a name, not a reserved one, and not one
     * another symbol already has.
     */
    void m_name_check()
    {
        // each row
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            const DResolvedRow& each = m_out.rows[i];

            // a group: no macro name
            if (each.kind == DRowKind::group)
            {
                continue;
            }

            // no name, once trimmed
            if (trimmed_local(m_sheet,
                              each.local).empty())
            {
                m_report(DSeverity::error,
                         i,
                         "the symbol has no name");

                continue;
            }

            // not a C identifier
            if (!is_identifier(each.full))
            {
                m_report(DSeverity::error,
                         i,
                         "'" + each.full + "' is not a C identifier");

                continue;
            }

            // a name reserved to the implementation
            if (is_reserved(each.full))
            {
                m_report(DSeverity::warning,
                         i,
                         "'" + each.full + "' is reserved to the "
                         "implementation (a leading underscore and a capital, "
                         "or a double underscore)");
            }

            const auto found = m_out.by_full.find(each.full);

            // another symbol has it
            if (found != m_out.by_full.end())
            {
                const std::string message =
                    each.full + " is defined twice";

                m_report(DSeverity::error,
                         i,
                         message);
                m_report(DSeverity::error,
                         m_out.index[found->second],
                         message);

                continue;
            }

            m_out.by_full[each.full] = each.id;
        }

        return;
    }

    /**
     * @brief Evaluates one row, after whatever it uses: the second pass.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * the second pass, for one row: its value, after whatever it uses.
     */
    void m_evaluate(
        std::size_t _index
    )
    {
        // evaluated already
        if (m_state[_index] == DEvalState::done)
        {
            return;
        }

        m_state[_index] = DEvalState::running;
        m_stack.push_back(_index);

        DResolvedRow& target = m_out.rows[_index];
        const DRow&   source = *m_source[_index];

        // a symbol already in error is not evaluated over it
        if ( (target.kind == DRowKind::symbol) &&
             (target.error.empty()) )
        {
            // each kind's evaluation
            switch (source.def)
            {
                case DDefKind::bit:         m_evaluate_bit(_index);    break;
                case DDefKind::range:       m_evaluate_range(_index);  break;
                case DDefKind::field_value: m_evaluate_value(_index);  break;
                case DDefKind::literal:     m_evaluate_literal(_index); break;
                case DDefKind::expression:  m_evaluate_expr(_index);   break;
                case DDefKind::macro:       m_evaluate_macro(_index);  break;
            }
        }

        m_stack.pop_back();
        m_state[_index] = DEvalState::done;

        return;
    }

    /**
     * @brief Evaluates a bit.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * One bit, which must be inside the sheet's width.
     */
    void m_evaluate_bit(
        std::size_t _index
    )
    {
        const DRow&   source = *m_source[_index];
        DResolvedRow& target = m_out.rows[_index];

        // outside the width
        if ( (source.bit < 0) ||
             (source.bit >= m_sheet.width) )
        {
            m_report(DSeverity::error,
                     _index,
                     "bit " + format_signed(source.bit) + " is outside the " +
                       format_dec(static_cast<DU64>(m_sheet.width)) +
                       "-bit width");

            return;
        }

        m_settle(target,
                 DWide::bit(source.bit));
        target.span_lsb   = source.bit;
        target.span_width = 1;

        return;
    }

    /**
     * @brief Settles a row's bits, within the sheet's width, and its value as
     *        an integer from them.
     *
     * @param[in,out] _target  the row.
     * @param[in]     _bits    the bits.
     */
    void m_settle(
        DResolvedRow& _target,
        DWide         _bits
    ) const
    {
        _bits.trim(m_sheet.width);

        _target.has_value = true;
        _target.value     = _bits.low();
        _target.bits      = std::move(_bits);

        return;
    }

    /**
     * @brief Whether a run of bits lies within the sheet, an error on the row
     *        if not.
     *
     * @param[in] _index  the row's place in the resolution.
     * @param[in] _lsb    the run's lowest bit.
     * @param[in] _width  its width.
     * @return `true` if the run is at least one bit wide, starts at 0 or above,
     *         and ends within the sheet's width.
     */
    bool m_span_fits(
        std::size_t _index,
        int         _lsb,
        int         _width
    )
    {
        // no width, a negative lowest bit, or past the width
        if ( (_lsb < 0)    ||
             (_width < 1)  ||
             (_lsb + _width > m_sheet.width) )
        {
            m_report(DSeverity::error,
                     _index,
                     ( (_width < 1) ||
                       (_lsb < 0) )
                       ? std::string("a range needs a width of at least 1 "
                                     "and a lowest bit of at least 0")
                       : span_text(_lsb,
                                   _width) + " run past the " +
                             format_dec(static_cast<DU64>(m_sheet.width)) +
                             "-bit width");

            return false;
        }

        return true;
    }

    /**
     * @brief Evaluates a range.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * Its bits from its lowest bit and width, which must fit the sheet.
     */
    void m_evaluate_range(
        std::size_t _index
    )
    {
        const DRow&   source = *m_source[_index];
        DResolvedRow& target = m_out.rows[_index];

        // outside the sheet
        if (!m_span_fits(_index,
                         source.lsb,
                         source.width))
        {
            return;
        }

        m_settle(target,
                 DWide::run(source.lsb,
                            source.width));
        target.span_lsb   = source.lsb;
        target.span_width = source.width;

        return;
    }

    /**
     * @brief Evaluates a value.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * A field_value placed in a range row takes that row's bits; one with no
     * field takes its own. A number the encoding cannot hold is a warning, not
     * an error: it still has bits - the ones it wraps to - and they are shown.
     */
    void m_evaluate_value(
        std::size_t _index
    )
    {
        const DRow& source = *m_source[_index];
        int         lsb    = source.lsb;
        int         width  = source.width;

        // placed in a range: the range's bits
        if (source.field != 0)
        {
            const auto found = m_out.index.find(source.field);

            // no such row, or not a range
            if ( (found == m_out.index.end())                          ||
                 (m_out.rows[found->second].kind != DRowKind::symbol)  ||
                 (m_source[found->second]->def != DDefKind::range) )
            {
                m_report(DSeverity::error,
                         _index,
                         "its field is not a range symbol");

                return;
            }

            m_evaluate(found->second);

            const DResolvedRow& field = m_out.rows[found->second];

            // the range has no value
            if (!field.has_value)
            {
                m_report(DSeverity::error,
                         _index,
                         "its field, " + field.local + ", has no value");

                return;
            }

            lsb   = field.span_lsb;
            width = field.span_width;
        }
        else if (!m_span_fits(_index,
                              lsb,
                              width))
        {
            return;
        }

        // a number is an integer, and its field no wider than one
        if (width > INTEGER_WIDTH)
        {
            m_report(DSeverity::error,
                     _index,
                     "a value's field is at most 64 bits wide; this one "
                     "spans " + format_dec(static_cast<DU64>(width)));

            return;
        }

        DU64       bits = 0;
        const bool fits = encode(source.enc,
                                 width,
                                 source.bias,
                                 source.number,
                                 bits);

        DResolvedRow& target = m_out.rows[_index];
        m_settle(target,
                 shift_left(DWide(bits),
                            lsb,
                            m_sheet.width));
        target.number     = decode(source.enc,
                                   width,
                                   source.bias,
                                   bits);
        target.negative   = (source.number < 0);
        target.span_lsb   = lsb;
        target.span_width = width;
        target.field      = source.field;

        // a number the encoding does not hold
        if (!fits)
        {
            const DValueRange range = range_of(source.enc,
                                               width,
                                               source.bias);

            m_report(DSeverity::warning,
                     _index,
                     format_signed(source.number) + " does not fit " +
                       encoding_name(source.enc) + " in " +
                       format_dec(static_cast<DU64>(width)) + " bits (" +
                       format_signed(range.low) + ".." +
                       format_signed(range.high) + "); it wraps to " +
                       format_signed(target.number));
        }

        return;
    }

    /**
     * @brief Evaluates a literal.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * Its number as bits. A negative number is its two's complement in the
     * sheet's width: within 64 bits, the low bits of its 64-bit pattern; past
     * them, that pattern with its sign carried up. A positive number wider than
     * the sheet loses its top bits, with a warning.
     */
    void m_evaluate_literal(
        std::size_t _index
    )
    {
        const DRow&   source = *m_source[_index];
        DResolvedRow& target = m_out.rows[_index];

        // a negative number is its two's complement in the sheet's width:
        // within 64 bits, the low bits of its 64-bit pattern; past them,
        // that pattern with its sign carried up
        if ( (source.negative) &&
             (is_wide(m_sheet.width)) )
        {
            m_settle(target,
                     widen_signed(static_cast<DI64>(source.literal.low()),
                                  m_sheet.width));
        }
        else
        {
            m_settle(target,
                     source.literal);
        }

        target.negative = source.negative;

        // a positive number wider than the sheet loses its top bits
        if ( (!source.negative) &&
             (!source.literal.fits(m_sheet.width)) )
        {
            m_report(DSeverity::warning,
                     _index,
                     "0x" + format_hex(source.literal,
                                       0,
                                       true) +
                       " has bits above the " +
                       format_dec(static_cast<DU64>(m_sheet.width)) +
                       "-bit width; they are dropped");
        }

        return;
    }

    /**
     * @brief Evaluates an expression.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * Parsed, then evaluated over names looked up through m_look_up: over sets
     * of bits in a wide sheet, else over 64-bit numbers held to the width.
     */
    void m_evaluate_expr(
        std::size_t _index
    )
    {
        const DRow&       source = *m_source[_index];
        const DExpression parsed = parse_expression(source.expr);

        // it does not parse
        if (!parsed.ok())
        {
            m_report(DSeverity::error,
                     _index,
                     parsed.error + " (at " +
                       format_dec(static_cast<DU64>(parsed.error_at)) + ")");

            return;
        }

        // a wide sheet's expressions are over sets of bits
        if (is_wide(m_sheet.width))
        {
            m_evaluate_wide(_index,
                            parsed);

            return;
        }

        m_evaluate_narrow(_index,
                          parsed);

        return;
    }

    /**
     * @brief Evaluates a wide sheet's expression, over sets of bits.
     *
     * @param[in] _index   the row's index in the resolution.
     * @param[in] _parsed  its expression, parsed.
     *
     * A wide sheet's expression, over sets of bits: a name's value is its row's
     * bits, once m_look_up has found it has one. A shift past the width gives
     * 0, and is a warning.
     */
    void m_evaluate_wide(
        std::size_t        _index,
        const DExpression& _parsed
    )
    {
        const int self   = m_out.rows[_index].id;
        bool      cycled = false;

        const DWideEvaluation result = bitwisedom::evaluate_wide(
            _parsed,
            [this, self, &cycled](const std::string& _name,
                                  DWide&             _value,
                                  std::string&       _error)
            {
                DU64 low = 0;

                // no such symbol, or no value
                if (!m_look_up(self,
                               _name,
                               low,
                               _error,
                               cycled))
                {
                    return false;
                }

                _value = m_out.rows[m_out.index[find_name(m_out,
                                                          _name,
                                                          self,
                                                          _error)]].bits;

                return true;
            },
            m_sheet.width);

        // it does not evaluate
        if (!result.ok)
        {
            m_report(DSeverity::error,
                     _index,
                     result.error);

            return;
        }

        m_settle(m_out.rows[_index],
                 result.value);

        // a shift past the width
        if (result.overshift)
        {
            m_report(DSeverity::warning,
                     _index,
                     "a shift past the " +
                       format_dec(static_cast<DU64>(m_sheet.width)) +
                       "-bit width gives 0");
        }

        return;
    }

    /**
     * @brief Evaluates an expression over 64-bit numbers, held to the sheet's
     *        width.
     *
     * @param[in] _index   the row's index in the resolution.
     * @param[in] _parsed  its expression, parsed.
     *
     * An expression over 64-bit numbers, held to the sheet's width. A shift by
     * 64 or more is a warning, as it is undefined in C, and so are bits a
     * positive number has above the width, which are dropped.
     */
    void m_evaluate_narrow(
        std::size_t        _index,
        const DExpression& _parsed
    )
    {
        const int self   = m_out.rows[_index].id;
        bool      cycled = false;

        const DEvaluation result = bitwisedom::evaluate(
            _parsed,
            [this, self, &cycled](const std::string& _name,
                                  DU64&              _value,
                                  std::string&       _error)
            {
                return m_look_up(self,
                                 _name,
                                 _value,
                                 _error,
                                 cycled);
            });

        // it does not evaluate
        if (!result.ok)
        {
            m_report(DSeverity::error,
                     _index,
                     result.error);

            return;
        }

        const DU64    mask   = width_mask(m_sheet.width);
        DResolvedRow& target = m_out.rows[_index];

        m_settle(target,
                 DWide(result.value & mask));
        target.negative = ((result.value >> 63) != 0);

        // a shift by 64 or more
        if (result.overshift)
        {
            m_report(DSeverity::warning,
                     _index,
                     "a shift by 64 or more gives 0 here, and is undefined "
                     "in C");
        }

        // a positive number with bits above the width
        if ( (!target.negative) &&
             ((result.value & ~mask) != 0) )
        {
            m_report(DSeverity::warning,
                     _index,
                     "the value has bits above the " +
                       format_dec(static_cast<DU64>(m_sheet.width)) +
                       "-bit width; they are dropped");
        }

        return;
    }

    /**
     * @brief Looks up a name an expression uses, evaluating its row first.
     *
     * @param[in]  _self    the id of the row whose expression it is.
     * @param[in]  _name    the name, a macro name or a row's own name.
     * @param[out] _value   its value.
     * @param[out] _error   why it has none.
     * @param[out] _cycled  set to true when the name's row is still being
     *                      evaluated.
     * @return `true` if the name is a symbol with a value; `false` for an
     *         unknown or ambiguous name, a group, a function-like macro, a row
     *         with no value, or a cycle.
     *
     * A row still running is a cycle, reported as the chain from it to here.
     */
    bool m_look_up(
        int                _self,
        const std::string& _name,
        DU64&              _value,
        std::string&       _error,
        bool&              _cycled
    )
    {
        const int id = find_name(m_out,
                                 _name,
                                 _self,
                                 _error);

        // no such name
        if (id == 0)
        {
            return false;
        }

        const std::size_t index = m_out.index[id];

        // still being evaluated: a cycle
        if (m_state[index] == DEvalState::running)
        {
            std::string chain;
            bool        inside = false;

            // each row being evaluated, from the first
            for (std::size_t each : m_stack)
            {
                inside = ( (inside) ||
                           (each == index) );

                // from the one that cycles back, on
                if (inside)
                {
                    chain += m_out.rows[each].local + " -> ";
                }
            }

            _error  = "cycle: " + chain + m_out.rows[index].local;
            _cycled = true;

            return false;
        }

        m_evaluate(index);

        const DResolvedRow& found = m_out.rows[index];

        // a macro has a value when it is object-like and evaluates
        if ( (found.kind != DRowKind::symbol) ||
             ( (found.def == DDefKind::macro) &&
               (function_like(*m_source[index])) ) )
        {
            _error = "'" + _name + "' is not a symbol with a value";

            return false;
        }

        // no value
        if (!found.has_value)
        {
            _error = "'" + _name + "' has no value: " +
                     (found.error.empty() ? std::string("see its row")
                                          : found.error);

            return false;
        }

        _value = found.value;

        return true;
    }

    // the C side

    /**
     * @brief Builds C's environment.
     *
     * The standard headers' macros, then the sheet's environment text, then
     * every macro row in error-free standing, defined under its macro name. A
     * macro row C would refuse - `#` before a non-parameter, `##` at an end -
     * is in error, and stays out of the header.
     */
    void m_build_environment()
    {
        m_settings.level = m_sheet.gen.level;
        m_settings.model = m_sheet.gen.model;
        m_env            = std::make_unique<DCEnv>(m_settings);

        // an environment of the sheet's own
        if (!m_sheet.environment.empty())
        {
            std::vector<std::string> notes;

            (void)run_directives(*m_env,
                                 m_sheet.environment,
                                 notes);

            // each note on it
            for (const std::string& each : notes)
            {
                m_out.issues.push_back(DIssue{ DSeverity::warning, 0,
                                               "environment, " + each });
            }
        }

        // the imported headers' macros, in the order they were imported
        for (const DDefinitionSource& source : m_sheet.definitions)
        {
            std::vector<std::string> notes;
            (void)run_directives(*m_env,
                                 source.text,
                                 notes);
            // each note on the file
            for (const std::string& each : notes)
            {
                m_out.issues.push_back(DIssue{ DSeverity::warning, 0,
                                               source.path + ", " + each });
            }

            // kept by file, for the file's own view to mark its lines
            m_out.definition_notes.push_back(std::move(notes));
        }

        // each row
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            const DResolvedRow& each = m_out.rows[i];

            // a symbol: its macro name
            if (each.kind == DRowKind::symbol)
            {
                m_names.push_back(each.full);
            }
        }

        // each row
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            const DResolvedRow& each   = m_out.rows[i];
            const DRow&         source = *m_source[i];

            // not a macro, or in error
            if ( (each.kind != DRowKind::symbol)  ||
                 (source.def != DDefKind::macro)  ||
                 (!each.error.empty()) )
            {
                continue;
            }

            DCMacro     made;
            std::string error;

            made.name   = each.full;
            made.origin = each.local;

            // parameters that do not read
            if ( (function_like(source)) &&
                 (!read_params(source.params,
                               made,
                               error)) )
            {
                m_report(DSeverity::error,
                         i,
                         "its parameters: " + error);

                continue;
            }

            made.body = macro_body(m_out,
                                   source,
                                   nullptr);

            // C refuses it
            if (!m_env->define(made,
                               error))
            {
                m_report(DSeverity::error,
                         i,
                         error);
            }
        }

        return;
    }

    /**
     * @brief Makes the scope a macro's evaluation may look up.
     *
     * @param[in] _self  the macro row's index.
     * @return the scope.
     *
     * what a macro's evaluation may look up: the sheet's other symbols, by
     * macro name, each evaluated as it is asked for.
     */
    DCScope m_scope_for(
        int _self
    )
    {
        DCScope scope;
        scope.names  = m_names;
        scope.lookup = [this, _self](const std::string& _name,
                                     DCValue&           _value,
                                     std::string&       _error)
        {
            const auto found = m_out.by_full.find(_name);

            // not a macro name
            if (found == m_out.by_full.end())
            {
                return false;
            }

            const std::size_t   index  = m_out.index[found->second];
            const DResolvedRow& target = m_out.rows[index];
            const DRow&         source = *m_source[index];

            // a macro is expanded, not looked up: one that reaches here is
            // function-like, or blocked by its own expansion
            if ( (target.kind != DRowKind::symbol) ||
                 (source.def == DDefKind::macro) )
            {
                return false;
            }

            bool        cycled = false;
            DU64        value  = 0;
            std::string error;

            // no value
            if (!m_look_up(_self,
                           _name,
                           value,
                           error,
                           cycled))
            {
                _error = error;

                return false;
            }

            // in a wide sheet a symbol is in C what its header makes it:
            // a place in the arrays, or a number
            if (is_wide(m_sheet.width))
            {
                const DCConstant known = wide_constant(m_out.rows[index]);

                // no C integer holds it
                if (!known.ok)
                {
                    _error = _name + " is " + known.error;

                    return false;
                }

                _value = constant_value(known.value,
                                        known.negative,
                                        true,
                                        target.suf,
                                        m_settings);

                return true;
            }

            const bool negative = ( (source.def == DDefKind::literal)  &&
                                    (source.negative)                  &&
                                    (target.negative) );
            const DU64 bits     = negative
                                     ? static_cast<DU64>(
                                           sign_extend(value,
                                                       m_sheet.width))
                                     : value;

            _value = constant_value(bits,
                                    negative,
                                    ( (target.fmt == DRadix::dec) ||
                                      (negative) ),
                                    target.suf,
                                    m_settings);

            return true;
        };

        return scope;
    }

    /**
     * @brief Whether a macro's body is an expression at all, rather than
     *        statements or declarations, which a macro may well be and which
     *        have no value.
     *
     * @param[in] _tokens  the body's tokens.
     * @return `false` if it has a semicolon or a brace, or a keyword that
     *         begins a statement or a declaration.
     */
    static
    bool m_speaks_c(
        const std::vector<DCToken>& _tokens
    )
    {
        static const char* const words[] = {
            "do", "while", "for", "if", "else", "return", "switch", "case",
            "goto", "break", "continue", "typedef", "struct", "union",
            "enum", "static", "extern", "inline", "void" };

        // each token
        for (const DCToken& each : _tokens)
        {
            // a statement's or a block's
            if ( (each.is(";"))  ||
                 (each.is("{"))  ||
                 (each.is("}")) )
            {
                return false;
            }

            // not a word
            if (each.kind != DCClass::identifier)
            {
                continue;
            }

            // each keyword
            for (const char* word : words)
            {
                // one that begins a statement or a declaration
                if (each.text == word)
                {
                    return false;
                }
            }
        }

        return true;
    }

    /**
     * @brief Says what an evaluation's diagnostic is on a row.
     *
     * @param[in] _diagnostic  the diagnostic.
     * @return the severity.
     *
     * what an evaluation's diagnostic is on a row: a value-less macro is not an
     * error - it is written as it is either way - so the worst is a warning,
     * and a body that is simply not an integer is a note.
     */
    static
    DSeverity m_severity_of(
        const DCDiagnostic& _diagnostic
    )
    {
        // a body that is not an integer
        if (_diagnostic.problem == DCProblem::not_integer)
        {
            return DSeverity::note;
        }

        return (_diagnostic.level == DCLevel::note) ? DSeverity::note
                                                    : DSeverity::warning;
    }

    /**
     * @brief Puts one of an evaluation's diagnostics on the row it belongs to.
     *
     * @param[in] _diagnostic  the diagnostic.
     * @param[in] _index       the index of the row evaluated.
     *
     * one of an evaluation's diagnostics, on the row it belongs to: a remark
     * about a definition the evaluation went through goes on that definition's
     * row, once; the rest go on the row evaluated, without the row's own name
     * at the head of the chain.
     */
    void m_tell(
        const DCDiagnostic& _diagnostic,
        std::size_t         _index
    )
    {
        DCDiagnostic       shown = _diagnostic;
        const std::string& self  = m_out.rows[_index].full;

        // the row's own name at the chain's head
        if ( (!shown.chain.empty()) &&
             (shown.chain.back() == self) )
        {
            shown.chain.pop_back();
        }

        std::size_t owner = _index;

        // a remark about a definition gone through
        if ( (shown.problem == DCProblem::style) &&
             (!shown.chain.empty()) )
        {
            const std::string& inner = shown.chain.front();
            const std::string  name  = inner.substr(0,
                                                    inner.find('('));
            const auto         found = m_out.by_full.find(name);

            // the definition is a row's
            if (found != m_out.by_full.end())
            {
                owner = m_out.index[found->second];
                shown.chain.clear();
            }
        }

        std::string text = shown.text();

        // a local name where its macro name belongs
        if (shown.problem == DCProblem::undefined_name)
        {
            const std::string name = shown.message.substr(
                                                       0,
                                                       shown.message.find(' '));

            // each row
            for (const DResolvedRow& each : m_out.rows)
            {
                // a symbol whose own name it is
                if ( (each.kind == DRowKind::symbol)  &&
                     (each.local == name)             &&
                     (each.full != name) )
                {
                    text += " (" + name + " is " + each.full + "'s own name; "
                            "write {" + name + "} for its macro name)";

                    break;
                }
            }
        }

        // undefined behaviour
        if (_diagnostic.problem == DCProblem::undefined)
        {
            text = "undefined behaviour: " + text;
        }

        // each once on its row
        for (const DIssue& each : m_out.issues)
        {
            // each issue already on the row
            if ( (each.row == m_out.rows[owner].id) &&
                 (each.message == text) )
            {
                return;
            }
        }

        m_report(m_severity_of(_diagnostic),
                 owner,
                 text);

        return;
    }

    /**
     * @brief Evaluates a macro.
     *
     * @param[in] _index  the row's index in the resolution.
     *
     * A function-like macro has no value; its body is checked, as every macro's
     * is. An object-like one is evaluated by name, and keeps its value, its
     * type and its expansion.
     */
    void m_evaluate_macro(
        std::size_t _index
    )
    {
        const std::string name = m_out.rows[_index].full;
        const DCMacro*    made = m_env ? m_env->find(name) : nullptr;
        const int         self = m_out.rows[_index].id;

        // not defined
        if (made == nullptr)
        {
            return;
        }

        const DCScope scope = m_scope_for(self);

        // each of the lint's diagnostics
        for (const DCDiagnostic& each : m_env->lint(*made,
                                                    scope))
        {
            // an object-like macro's names are checked by evaluating it
            if ( (!made->function_like) &&
                 (each.problem == DCProblem::undefined_name) )
            {
                continue;
            }

            m_tell(each,
                   _index);
        }

        // function-like, empty, or no expression
        if ( (made->function_like)   ||
             (made->tokens.empty())  ||
             (!m_speaks_c(made->tokens)) )
        {
            return;
        }

        const DCResult result = m_env->evaluate(name,
                                                scope);

        m_out.rows[_index].expansion = result.expansion;

        // each of the evaluation's diagnostics
        for (const DCDiagnostic& each : result.diagnostics)
        {
            m_tell(each,
                   _index);
        }

        // it does not evaluate
        if (!result.ok)
        {
            return;
        }

        const DU64    mask   = width_mask(m_sheet.width);
        DResolvedRow& target = m_out.rows[_index];

        m_settle(target,
                 DWide(result.value.bits & mask));
        target.value    = result.value.bits & mask;
        target.negative = result.value.negative();
        target.ctype    = result.value.type.name;

        // a positive value with bits above the width
        if ( (!target.negative) &&
             ((result.value.bits & ~mask) != 0) )
        {
            m_report(DSeverity::note,
                     _index,
                     "its value, 0x" + format_hex(result.value.bits,
                                                  0,
                                                  true) +
                       ", has bits above the " +
                       format_dec(static_cast<DU64>(m_sheet.width)) +
                       "-bit width; the grid shows the bits within it");
        }

        return;
    }

    /**
     * @brief Notes twins: two literals or valued macros in one group with the
     *        same value.
     *
     * Two literals or valued macros in one group with the same value are
     * noted - codes that should differ often do not, when a flag is ORed into
     * bits the code already has. One that is the other's alias, its body the
     * other's name alone, is not.
     */
    void m_check_twins()
    {
        // each row
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            // not a literal or valued macro
            if (!m_is_constant(i))
            {
                continue;
            }

            // each before it
            for (std::size_t j = 0; j < i; ++j)
            {
                // not a twin: another kind, another group, another value, or an
                // alias
                if ( (!m_is_constant(j))                             ||
                     (m_out.rows[j].parent != m_out.rows[i].parent)  ||
                     (m_out.rows[j].bits != m_out.rows[i].bits)      ||
                     (m_is_alias(i,
                                 j))                                 ||
                     (m_is_alias(j,
                                 i)) )
                {
                    continue;
                }

                m_report(DSeverity::note,
                         i,
                         "has the value of " + m_out.rows[j].full + ", " +
                           bits_words(m_out.rows[i].bits,
                                      m_sheet.width));

                break;
            }
        }

        return;
    }

    /**
     * @brief Whether a row is a literal or a macro with a value.
     *
     * @param[in] _index  the row's place in the resolution.
     * @return `true` for a symbol that is a literal or a macro, and has a
     *         value.
     */
    bool m_is_constant(
        std::size_t _index
    ) const
    {
        const DResolvedRow& each = m_out.rows[_index];

        return ( (each.kind == DRowKind::symbol)  &&
                 (each.has_value)                 &&
                 ( (each.def == DDefKind::literal) ||
                   (each.def == DDefKind::macro) ) );
    }

    /**
     * @brief Whether one row's body is another's name and nothing else.
     *
     * @param[in] _a  the place of the row that may be the alias.
     * @param[in] _b  the place of the row it may name.
     * @return `true` if `_a` is a macro whose body, its spaces and outer
     *         parentheses aside, is `_b`'s macro name or its own name in
     *         braces.
     */
    bool m_is_alias(
        std::size_t _a,
        std::size_t _b
    ) const
    {
        const DRow& source = *m_source[_a];

        // not a macro
        if (source.def != DDefKind::macro)
        {
            return false;
        }

        std::string body = source.body;

        // blanks and parentheses in front
        while ( (!body.empty()) &&
                ( (body.front() == ' ') ||
                  (body.front() == '(') ) )
        {
            body.erase(0,
                       1);
        }

        // blanks and parentheses behind
        while ( (!body.empty()) &&
                ( (body.back() == ' ') ||
                  (body.back() == ')') ) )
        {
            body.pop_back();
        }

        return ( (body == m_out.rows[_b].full) ||
                 (body == "{" + m_out.rows[_b].local + "}") );
    }

    /**
     * @brief Gathers each group's value: the union of everything in it.
     */
    void m_gather_groups()
    {
        // each row, the last first, so a group's own groups are gathered before
        // it
        for (std::size_t i = m_out.rows.size(); i-- > 0; )
        {
            const DResolvedRow& each = m_out.rows[i];

            // no value, or the sheet's own
            if ( (!each.has_value) ||
                 (each.parent == 0) )
            {
                continue;
            }

            DResolvedRow& parent = m_out.rows[m_out.index[each.parent]];
            // a range is its own span, not the union of what is in it
            if (parent.kind != DRowKind::group)
            {
                continue;
            }

            parent.has_value = true;
            parent.bits     |= each.bits;
            parent.value     = parent.bits.low();
        }

        return;
    }

    /**
     * @brief Checks overlaps.
     *
     * Nested bits and ranges must fit within the range around them. A range
     * wholly inside another, its ends included, is allowed; a partial overlap,
     * and two bits on one, are not. Within an exclusive group no two bits or
     * ranges may share a bit. A shared bit is a warning on both, and a
     * collision in the grid.
     */
    void m_check_overlaps()
    {
        // each bit or range
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            // not one
            if (!m_is_allocation(i))
            {
                continue;
            }

            const DResolvedRow& child  = m_out.rows[i];
            const DResolvedRow* parent = m_out.find(child.parent);
            // a group between two ranges does not lift the outer range's
            // bounds: every range around the row is checked
            while (parent != nullptr)
            {
                // a range around it that does not hold it
                if ( (parent->kind == DRowKind::symbol)  &&
                     (parent->def == DDefKind::range)    &&
                     (parent->has_value)                 &&
                     ((child.bits & parent->bits) != child.bits) )
                {
                    m_report(DSeverity::error,
                             i,
                             "allocation extends outside parent range " +
                             parent->full);
                }

                parent = m_out.find(parent->parent);
            }
        }
        // each bit or range
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            // not one
            if (!m_is_allocation(i))
            {
                continue;
            }

            const DResolvedRow& first = m_out.rows[i];
            const DRow*         group = find_row(m_sheet,
                                                 first.parent);

            // a group that is not exclusive
            if ( (group != nullptr) &&
                 (!group->exclusive) )
            {
                continue;
            }

            // each after it
            for (std::size_t j = i + 1; j < m_out.rows.size(); ++j)
            {
                // not one, or in another group
                if ( (!m_is_allocation(j)) ||
                     (m_out.rows[j].parent != first.parent) )
                {
                    continue;
                }

                const DWide shared = first.bits & m_out.rows[j].bits;

                // no bit shared
                if (!shared.any())
                {
                    continue;
                }

                // a range wholly inside another is a part of it on purpose,
                // not a clash
                if ( ( (first.def == DDefKind::range) ||
                       (m_out.rows[j].def == DDefKind::range) ) &&
                     ( (shared == first.bits) ||
                       (shared == m_out.rows[j].bits) ) )
                {
                    continue;
                }

                m_out.rows[i].overlap |= shared;
                m_out.rows[j].overlap |= shared;
                m_out.collisions      |= shared;

                const std::string bits = bits_words(shared,
                                                    m_sheet.width);

                m_report(DSeverity::warning,
                         i,
                         "shares bits " + bits + " with " +
                           m_out.rows[j].local);
                m_report(DSeverity::warning,
                         j,
                         "shares bits " + bits + " with " + first.local);
            }
        }

        return;
    }

    /**
     * @brief Whether a row holds bits of the sheet.
     *
     * @param[in] _index  the row's place in the resolution.
     * @return `true` for a bit or a range with a value.
     */
    bool m_is_allocation(
        std::size_t _index
    ) const
    {
        const DResolvedRow& each = m_out.rows[_index];

        return ( (each.kind == DRowKind::symbol)  &&
                 (each.has_value)                 &&
                 ( (each.def == DDefKind::bit) ||
                   (each.def == DDefKind::range) ) );
    }

    /**
     * @brief Counts the bits' usage.
     *
     * Each bit or range's bits added to the allocation, and each bit's count of
     * the rows that hold it.
     */
    void m_count_usage()
    {
        // each row
        for (std::size_t i = 0; i < m_out.rows.size(); ++i)
        {
            // not a bit or a range
            if (!m_is_allocation(i))
            {
                continue;
            }

            const DWide& bits = m_out.rows[i].bits;
            m_out.allocated |= bits;

            // each bit it holds, within the width
            for (int b = bits.next(0);
                 ( (b >= 0) &&
                   (b < m_sheet.width) );
                 b = bits.next(b + 1))
            {
                ++m_out.usage[static_cast<std::size_t>(b)];
            }
        }

        return;
    }

    /**
     * @brief Counts the errors and the warnings; notes are not.
     *
     * The errors and the warnings counted; notes are not.
     */
    void m_count_issues()
    {
        // each issue
        for (const DIssue& each : m_out.issues)
        {
            // an error, or a warning
            if (each.level == DSeverity::error)
            {
                ++m_out.errors;
            }
            else if (each.level == DSeverity::warning)
            {
                ++m_out.warnings;
            }
        }

        return;
    }

    const DSheet&            m_sheet;
    DResolution&             m_out;
    std::vector<const DRow*> m_source;
    std::vector<DEvalState>  m_state;
    std::vector<std::size_t> m_stack;
    int                      m_symbols    = 0;
    int                      m_groups     = 0;
    DCSettings               m_settings;
    std::unique_ptr<DCEnv>   m_env;
    std::vector<std::string> m_names;           // every symbol's macro name
    int                      m_palette    = 0;  // automatic colours'
    float                    m_saturation = 0.62f;
    float                    m_value      = 0.92f;
};

}  // anonymous namespace

/*
resolve
  With the look a window first opens with: the dark theme's first scheme.
*/
DResolution
resolve(
    const DSheet& _sheet
)
{
    // the dark theme's first scheme, as a window opens with
    return resolve(_sheet,
                   make_look(_sheet,
                             0,
                             0).colours);
}

/*
resolve
  A DResolver over the sheet, run once.
*/
DResolution
resolve(
    const DSheet&          _sheet,
    const DColourSettings& _look
)
{
    DResolution out;
    DResolver   pass(_sheet,
                     _look,
                     out);

    pass.run();

    return out;
}

/*
wide_constant
  A bit or range is its lowest bit, the place a wide header's macros use; a
value is the bits its field holds, as the field's _GET reads them; a literal or
a macro its own value, if an integer holds it. An expression in a wide sheet is
a set of bits, which no C integer holds.
*/
DCConstant
wide_constant(
    const DResolvedRow& _row
)
{
    DCConstant out;

    // not a symbol with a value
    if ( (_row.kind != DRowKind::symbol) ||
         (!_row.has_value) )
    {
        out.error = "not a symbol with a value";

        return out;
    }

    // each kind's value in C
    switch (_row.def)
    {
        case DDefKind::bit:
        case DDefKind::range:
            out.ok    = true;
            out.value = static_cast<DU64>(_row.span_lsb);
            break;

        // the bits its field holds, as the field's _GET reads them: a
        // negative number in two's complement, say, is its field's pattern
        case DDefKind::field_value:
            out.ok    = true;
            out.value = _row.bits.field(_row.span_lsb,
                                        _row.span_width);
            break;

        case DDefKind::literal:
            // a positive number wider than any integer
            if ( (!_row.negative) &&
                 (_row.bits.highest() >= INTEGER_WIDTH) )
            {
                out.error = "wider than any integer";
            }
            else
            {
                out.ok       = true;
                out.value    = _row.bits.low();
                out.negative = _row.negative;
            }

            break;

        case DDefKind::macro:
            out.ok       = true;
            out.value    = _row.value;
            out.negative = _row.negative;
            break;

        case DDefKind::expression:
            out.error = "a set of bits, which no C integer holds";
            break;
    }

    return out;
}

/*
find_name
  A macro name first. Then a row's own name: one row with it is the one; of
several, the one in the same group as _from, if there is one; else it is
ambiguous.
*/
int
find_name(
    const DResolution& _resolution,
    const std::string& _name,
    int                _from,
    std::string&       _error
)
{
    const auto exact = _resolution.by_full.find(_name);

    // a macro name
    if (exact != _resolution.by_full.end())
    {
        return exact->second;
    }

    const DResolvedRow* from    = _resolution.find(_from);
    const int           parent  = (from != nullptr) ? from->parent : 0;
    int                 single  = 0;
    int                 sibling = 0;
    int                 count   = 0;

    // each row
    for (const DResolvedRow& each : _resolution.rows)
    {
        // not a symbol of that name
        if ( (each.kind != DRowKind::symbol) ||
             (each.local != _name) )
        {
            continue;
        }

        ++count;
        single = each.id;

        // in the same group
        if (each.parent == parent)
        {
            sibling = each.id;
        }
    }

    // one: the one
    if (count == 1)
    {
        return single;
    }

    // several
    if (count > 1)
    {
        // one in the same group
        if (sibling != 0)
        {
            return sibling;
        }

        _error = "'" + _name + "' is ambiguous: " +
                 format_dec(static_cast<DU64>(count)) +
                 " symbols have that name; use the macro name";

        return 0;
    }

    _error = "unknown name '" + _name + "'";

    return 0;
}

/*
macro_body
  Each {NAME} that is not a parameter and names a symbol is replaced by its
macro name; anything else in braces - C's own braces, or a name that is no
symbol - is left as it is, the names among it listed in _unknown.
*/
std::string
macro_body(
    const DResolution&        _resolution,
    const DRow&               _macro,
    std::vector<std::string>* _unknown
)
{
    const std::string& body = _macro.body;
    std::string        out;
    std::size_t        at   = 0;
    DCMacro            shape;
    std::string        ignored;

    (void)read_params(_macro.params,
                      shape,
                      ignored);

    // each {...} in turn
    while (at < body.size())
    {
        const std::size_t open  = body.find('{',
                                            at);
        const std::size_t close = (open == std::string::npos)
                                      ? std::string::npos
                                      : body.find('}',
                                                  open);

        // no more braces
        if (close == std::string::npos)
        {
            out += body.substr(at);

            break;
        }

        const std::string inside = body.substr(open + 1,
                                               close - open - 1);

        out += body.substr(at,
                           open - at);
        at = close + 1;

        // {NAME} around a name that is not a parameter
        const bool  param = (std::find(shape.params.begin(),
                                       shape.params.end(),
                                       inside) != shape.params.end());
        std::string error;
        const int   id    = ( (!param) &&
                              (is_identifier(inside)) )
                                ? find_name(_resolution,
                                            inside,
                                            _macro.id,
                                            error)
                                : 0;

        // a symbol's name: its macro name
        if (id != 0)
        {
            out += _resolution.find(id)->full;

            continue;
        }

        // a name that is no symbol, when they are wanted
        if ( (_unknown != nullptr)  &&
             (!param)               &&
             (is_identifier(inside)) )
        {
            _unknown->push_back(inside);
        }

        // C's own braces, or a name that is no symbol: as written
        out += body.substr(open,
                           close - open + 1);
    }

    return out;
}

/*
is_identifier
  The first character checked alone; then every character, the first again among
them, for a letter, a digit or an underscore.
*/
bool
is_identifier(
    const std::string& _name
)
{
    // empty, or not beginning with a letter or an underscore
    if ( (_name.empty()) ||
         ( (!std::isalpha(static_cast<unsigned char>(_name[0]))) &&
           (_name[0] != '_') ) )
    {
        return false;
    }

    // each character
    for (char each : _name)
    {
        // not a letter, a digit or an underscore
        if ( (!std::isalnum(static_cast<unsigned char>(each))) &&
             (each != '_') )
        {
            return false;
        }
    }

    return true;
}

/*
is_reserved
  C's two reservations: an underscore and a capital to begin, or two underscores
anywhere.
*/
bool
is_reserved(
    const std::string& _name
)
{
    const bool capital =
        ( (_name.size() >= 2)  &&
          (_name[0] == '_')    &&
          (std::isupper(static_cast<unsigned char>(_name[1]))) );

    return ( (capital) ||
             (_name.find("__") != std::string::npos) );
}


//==============================================================================
// 2.  ORDER
//==============================================================================

namespace
{

/**
 * @brief Compares texts without regard to case, then with it.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return -1, 0 or 1.
 *
 * a text compared without regard to case, then with it: -1, 0 or 1.
 */
int
folded(
    const std::string& _a,
    const std::string& _b
)
{
    const std::size_t count = std::min(_a.size(),
                                       _b.size());

    // each character both have
    for (std::size_t i = 0; i < count; ++i)
    {
        const int a = std::tolower(static_cast<unsigned char>(_a[i]));
        const int b = std::tolower(static_cast<unsigned char>(_b[i]));

        // the first that differs, case folded
        if (a != b)
        {
            return (a < b) ? -1 : 1;
        }
    }

    // the same but for the length: the shorter first
    if (_a.size() != _b.size())
    {
        return (_a.size() < _b.size()) ? -1 : 1;
    }

    return (_a == _b) ? 0 : ( (_a < _b) ? -1 : 1 );
}

/**
 * @brief Compares sets of bits as the numbers they are.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return -1, 0 or 1.
 *
 * two sets of bits compared as the numbers they are: -1, 0 or 1.
 */
int
numeric(
    const DWide& _a,
    const DWide& _b
)
{
    const int top = std::max(_a.words(),
                             _b.words());

    // each word, from the top
    for (int w = top - 1; w >= 0; --w)
    {
        const DU64 a = (w < _a.words()) ? _a.word(w) : 0u;
        const DU64 b = (w < _b.words()) ? _b.word(w) : 0u;

        // the first that differs
        if (a != b)
        {
            return (a < b) ? -1 : 1;
        }
    }

    return 0;
}

/**
 * @brief Compares two rows of a group by a key.
 *
 * @param[in] _key         the key.
 * @param[in] _a           one row, resolved.
 * @param[in] _a_row       its source.
 * @param[in] _b           the other, resolved.
 * @param[in] _b_row       its source.
 * @param[in] _descending  whether the order is descending.
 * @return -1, 0 or 1; 0 leaves them in the sheet's order.
 *
 * A row the key says nothing of comes after one it does, whichever way the
 * rows are sorted.
 *
 * Long on purpose: a dispatch over the sort keys, a case for each.
 */
int
ordered(
    DSortKey            _key,
    const DResolvedRow& _a,
    const DRow*         _a_row,
    const DResolvedRow& _b,
    const DRow*         _b_row,
    bool                _descending
)
{
    const bool group_a = (_a.kind == DRowKind::group);
    const bool group_b = (_b.kind == DRowKind::group);

    // groups first
    if (group_a != group_b)
    {
        return group_a ? -1 : 1;
    }

    const int flip = _descending ? -1 : 1;

    // a text a row may lack: those with one first
    auto texts = [flip](const std::string& _x,
                        const std::string& _y)
    {
        // one text empty
        if (_x.empty() != _y.empty())
        {
            return _x.empty() ? 1 : -1;
        }

        return flip * folded(_x,
                             _y);
    };

    // groups: by name where the key is a name
    if (group_a)
    {
        // each key, for groups
        switch (_key)
        {
            case DSortKey::symbol:
            case DSortKey::name:
            case DSortKey::short_name:
                return flip * folded(_a.local,
                                     _b.local);

            case DSortKey::note:
                return texts((_a_row != nullptr) ? _a_row->note
                                                 : std::string(),
                             (_b_row != nullptr) ? _b_row->note
                                                 : std::string());

            default:
                return 0;
        }
    }

    // each key, for the rest
    switch (_key)
    {
        case DSortKey::sheet:
            return 0;

        case DSortKey::symbol:
            return flip * folded(_a.full,
                                 _b.full);

        case DSortKey::name:
            return flip * folded(_a.local,
                                 _b.local);

        case DSortKey::short_name:
        {
            // a row with no short name goes by its name
            const std::string a = ( (_a_row != nullptr) &&
                                    (!_a_row->short_name.empty()) )
                                      ? _a_row->short_name
                                      : _a.local;
            const std::string b = ( (_b_row != nullptr) &&
                                    (!_b_row->short_name.empty()) )
                                      ? _b_row->short_name
                                      : _b.local;

            return flip * folded(a,
                                 b);
        }

        case DSortKey::value:
            // one has a value
            if (_a.has_value != _b.has_value)
            {
                return _a.has_value ? -1 : 1;
            }

            return flip * numeric(_a.bits,
                                  _b.bits);

        case DSortKey::lowest:
        case DSortKey::width:
        {
            const int  a = (_key == DSortKey::lowest)
                               ? ( (_a.span_width > 0) ? _a.span_lsb
                                                       : _a.bits.lowest() )
                               : ( (_a.span_width > 0) ? _a.span_width
                                                       : _a.bits.count() );
            const int  b = (_key == DSortKey::lowest)
                               ? ( (_b.span_width > 0) ? _b.span_lsb
                                                       : _b.bits.lowest() )
                               : ( (_b.span_width > 0) ? _b.span_width
                                                       : _b.bits.count() );
            const bool knows_a = ( (a >= 0) &&
                                   ( (_key != DSortKey::width) ||
                                     (a > 0) ) );
            const bool knows_b = ( (b >= 0) &&
                                   ( (_key != DSortKey::width) ||
                                     (b > 0) ) );

            // the key says something of only one
            if (knows_a != knows_b)
            {
                return knows_a ? -1 : 1;
            }

            return (a == b) ? 0 : flip * ( (a < b) ? -1 : 1 );
        }

        case DSortKey::kind:
        {
            const int a = static_cast<int>(_a.def);
            const int b = static_cast<int>(_b.def);

            return (a == b) ? 0 : flip * ( (a < b) ? -1 : 1 );
        }

        case DSortKey::note:
            return texts((_a_row != nullptr) ? _a_row->note
                                             : std::string(),
                         (_b_row != nullptr) ? _b_row->note
                                             : std::string());
    }

    return 0;
}

}  // anonymous namespace

/*
display_order
  The sheet's own order, or each group's rows sorted by the key, stably, so rows
the key cannot tell apart stay as the sheet has them; then the tree walked depth
first, each group's sorted rows in turn.
*/
std::vector<std::size_t>
display_order(
    const DSheet&      _sheet,
    const DResolution& _resolution
)
{
    const std::vector<DResolvedRow>& rows = _resolution.rows;
    const DSortKey                   key  = _sheet.grid.sort_by;
    std::vector<std::size_t>         out;

    out.reserve(rows.size());

    // the sheet's own order
    if (key == DSortKey::sheet)
    {
        // each row, as it is
        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            out.push_back(i);
        }

        return out;
    }

    // each group's rows, in the sheet's order; and each row by its id
    std::map<int, std::vector<std::size_t>> held;
    std::map<int, const DRow*>              own;

    // each row, under its group
    for (std::size_t i = 0; i < rows.size(); ++i)
    {
        held[rows[i].parent].push_back(i);
    }

    walk(_sheet,
         [&own](const DRow& _row, const DRow&, int)
         {
             own[_row.id] = &_row;
         });

    // the row an id names, or nullptr
    auto source = [&own](int _id) -> const DRow*
    {
        const auto found = own.find(_id);

        return (found == own.end()) ? nullptr : found->second;
    };

    // each group's rows
    for (auto& each : held)
    {
        std::stable_sort(each.second.begin(),
                         each.second.end(),
                         [&](std::size_t _a,
                             std::size_t _b)
                         {
                             return (ordered(key,
                                             rows[_a],
                                             source(rows[_a].id),
                                             rows[_b],
                                             source(rows[_b].id),
                                             _sheet.grid.sort_descending) <
                                     0);
                         });
    }

    // depth-first, from the sheet's root: each group on the path, and how
    // many of its rows are out
    std::vector<std::pair<int, std::size_t>> path;

    path.emplace_back(_sheet.root.id,
                      0);

    // down the tree
    while (!path.empty())
    {
        auto&      top   = path.back();
        const auto found = held.find(top.first);

        // a group with no rows left: back up
        if ( (found == held.end()) ||
             (top.second >= found->second.size()) )
        {
            path.pop_back();

            continue;
        }

        const std::size_t index = found->second[top.second++];

        out.push_back(index);
        path.emplace_back(rows[index].id,
                          0);
    }

    return out;
}

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
