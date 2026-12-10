/*******************************************************************************
* djinterp [cpp][tools]                                                  ops.cpp
*
* Operations on symbols: the arithmetic, the bit flow, and the rewrites.
*   preview_op and apply_op_to share one view of a target: its value before,
* its value after, and what applying makes of its definition. The preview
* describes the rewrite in words; applying performs it. Both read values
* from the resolution taken before the operation, so a target's result never
* depends on another target already having been rewritten.
*
*
* path:      /src/djinterp/tools/bitwisedom/ops.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.10.11
*******************************************************************************/
#include <djinterp/tools/bitwisedom/ops.hpp>  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::find, std::min
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <utility>     // std::move, std::pair


namespace bitwisedom
{

namespace
{

/**
 * @brief Finds the symbols a set of rows stands for: a symbol itself, a group
 *        every symbol in it.
 *
 * @param[in] _sheet    the sheet.
 * @param[in] _targets  the rows' ids.
 * @return their ids, each once, in the order first met.
 *
 * the symbols a set of rows stands for: a symbol itself, a group every symbol
 * in it; each once, in the order first met.
 */
std::vector<int>
collect_symbols(
    const DSheet&           _sheet,
    const std::vector<int>& _targets
)
{
    std::vector<int> ids;

    // add: appends one row's symbols
    std::function<void(const DRow&)> add = [&ids, &add](const DRow& _row)
    {
        // a symbol, once
        if (_row.kind == DRowKind::symbol)
        {
            // not yet collected
            if (std::find(ids.begin(),
                          ids.end(),
                          _row.id) == ids.end())
            {
                ids.push_back(_row.id);
            }

            return;
        }

        // a group's or a range's rows, in turn
        for (const DRow& child : _row.children)
        {
            add(child);
        }

        return;
    };

    // each target
    for (int id : _targets)
    {
        const DRow* found = find_row(_sheet,
                                     id);

        // a row the sheet has
        if (found != nullptr)
        {
            add(*found);
        }
    }

    return ids;
}

/**
 * @brief Whether an operation can act on a resolved row.
 *
 * @param[in] _row  the row; may be `nullptr`.
 * @return `true` for a symbol with a value.
 */
bool
operable(
    const DResolvedRow* _row
)
{
    return ( (_row != nullptr)                &&
             (_row->kind == DRowKind::symbol) &&
             (_row->def != DDefKind::macro)   &&
             (_row->has_value) );
}

/**
 * @brief Writes a value as 0x-prefixed hexadecimal, for messages and
 *        expressions.
 *
 * @param[in] _value  the value.
 * @return the text.
 *
 * a value as 0x-prefixed hexadecimal, for messages and expressions.
 */
std::string
hex(
    const DWide& _value
)
{
    return "0x" + format_hex(_value,
                             0,
                             true);
}

/**
 * @brief Takes an operand as a count, held to the width.
 *
 * @param[in] _operand  the operand.
 * @param[in] _width    the sheet's width.
 * @return the count; the width for one past it, or past any integer.
 *
 * an operand as a count, held to the width: a count past it - or past any
 * integer - is the width.
 */
int
count_of(
    const DWide& _operand,
    int          _width
)
{
    // a count past an integer's width: the whole width
    if (_operand.highest() >= INTEGER_WIDTH)
    {
        return _width;
    }

    return (_operand.low() >= static_cast<DU64>(_width))
               ? _width
               : static_cast<int>(_operand.low());
}

/**
 * @brief Takes an operand as a rotation: its integer, round the width.
 *
 * @param[in] _operand  the operand.
 * @param[in] _width    the sheet's width.
 * @return the count.
 *
 * an operand as a rotation: its integer, round the width.
 */
int
turn_of(
    const DWide& _operand,
    int          _width
)
{
    return (_width <= 0) ? 0
                         : static_cast<int>(_operand.low() %
                                            static_cast<DU64>(_width));
}

/**
 * @brief Writes "bit n" or "bits a..b".
 *
 * @param[in] _lsb    the lowest bit.
 * @param[in] _width  the width.
 * @return the text.
 *
 * "bit n" or "bits a..b".
 */
std::string
span(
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
 * @brief Writes an expression with the operation applied in C.
 *
 * @param[in] _expr     the expression.
 * @param[in] _op       the operation.
 * @param[in] _operand  the operand.
 * @return the expression; empty for an operation C has no operator for.
 *
 * an expression with the operation applied in C, or the empty string for an
 * operation C has no operator for.
 */
std::string
wrapped(
    const std::string& _expr,
    DOpKind            _op,
    const DWide&       _operand
)
{
    const std::string inner = "(" + _expr + ")";
    const std::string count = format_dec(_operand.low());

    // a count or a sum past an integer is nothing C's operators write
    if ( (_operand.highest() >= INTEGER_WIDTH) &&
         (_op != DOpKind::bit_and)             &&
         (_op != DOpKind::bit_or)              &&
         (_op != DOpKind::bit_xor)             &&
         (_op != DOpKind::and_not) )
    {
        return std::string();
    }

    // the operator, around the expression
    switch (_op)
    {
        case DOpKind::shift_left:  return inner + " << " + count;
        case DOpKind::shift_right: return inner + " >> " + count;
        case DOpKind::complement:  return "~" + inner;
        case DOpKind::bit_and:     return inner + " & " + hex(_operand);
        case DOpKind::bit_or:      return inner + " | " + hex(_operand);
        case DOpKind::bit_xor:     return inner + " ^ " + hex(_operand);
        case DOpKind::and_not:     return inner + " & ~" + hex(_operand);
        case DOpKind::add:         return inner + " + " + count;
        case DOpKind::subtract:    return inner + " - " + count;
        case DOpKind::multiply:    return inner + " * " + count;
        case DOpKind::negate:      return "-" + inner;
        case DOpKind::set_bit:
            return inner + " | BIT(" + count + ")";
        case DOpKind::clear_bit:
            return inner + " & ~BIT(" + count + ")";
        case DOpKind::toggle_bit:
            return inner + " ^ BIT(" + count + ")";
        default:
            return std::string();
    }
}

/**
 * @brief Says the bits a resolved field_value's field covers.
 *
 * @param[in] _row  the resolved row.
 * @return the bits.
 *
 * the bits a resolved field_value's field covers.
 */
DWide
field_mask(
    const DResolvedRow& _row
)
{
    return DWide::run(_row.span_lsb,
                      _row.span_width);
}

/**
 * @brief Says in words what applying the operation made of one definition.
 *
 * @param[in] _before    the row as it was.
 * @param[in] _after     the row as the operation left it.
 * @param[in] _resolved  the row resolved.
 * @param[in] _old       its bits before.
 * @param[in] _new       its bits after.
 * @return the words.
 *
 * in words, what applying the operation made of one definition: _before is the
 * row as it was, _after as the operation left it.
 */
std::string
describe_change(
    const DRow&         _before,
    const DRow&         _after,
    const DResolvedRow& _resolved,
    const DWide&        _old,
    const DWide&        _new
)
{
    // no change
    if (_old == _new)
    {
        return "unchanged";
    }

    // a definition that could not keep its kind became a literal
    if (_after.def != _before.def)
    {
        return "becomes the literal " + hex(_after.literal);
    }

    // each kind, said in its own terms
    switch (_after.def)
    {
        case DDefKind::bit:
            return span(_before.bit,
                        1) + " -> " + span(_after.bit,
                                           1);

        case DDefKind::range:
            return span(_before.lsb,
                        _before.width) + " -> " +
                   span(_after.lsb,
                        _after.width);

        case DDefKind::field_value:
            return format_signed(_resolved.number) + " -> " +
                   format_signed(_after.number);

        case DDefKind::literal:
            return hex(_old) + " -> " + hex(_new);

        case DDefKind::expression:
            return (_after.expr == _before.expr)
                       ? std::string("follows its operands")
                       : "becomes " + _after.expr;

        case DDefKind::macro:
            break;
    }

    return "unchanged";
}

/**
 * @brief Turns a symbol into a literal of bits.
 *
 * @param[in,out] _row   the row.
 * @param[in]     _bits  the bits.
 *
 * turns a symbol into a literal of the given bits.
 */
void
to_literal(
    DRow&        _row,
    const DWide& _bits
)
{
    _row.def      = DDefKind::literal;
    _row.literal  = _bits;
    _row.negative = false;

    return;
}

/**
 * @brief Applies the operation to one definition, keeping its kind where the
 *        result still fits it.
 *
 * @param[in,out] _row       the row.
 * @param[in]     _resolved  the row resolved.
 * @param[in]     _op        the operation.
 * @param[in]     _operand   the operand.
 * @param[in]     _after     its bits after the operation.
 *
 * applies the operation to one definition, keeping its kind where the result
 * still fits it.
 */
void
rewrite(
    DRow&               _row,
    const DResolvedRow& _resolved,
    DOpKind             _op,
    const DWide&        _operand,
    const DWide&        _after
)
{
    // each kind, rewritten in its own terms
    switch (_row.def)
    {
        case DDefKind::bit:
            // still one bit
            if (_after.count() == 1)
            {
                _row.bit = _after.lowest();
            }
            else
            {
                to_literal(_row,
                           _after);
            }

            break;

        case DDefKind::range:
        {
            int lsb   = 0;
            int width = 0;

            // still a run: a range
            if (is_run(_after,
                       lsb,
                       width))
            {
                _row.lsb   = lsb;
                _row.width = width;
            }
            else
            {
                to_literal(_row,
                           _after);
            }

            break;
        }

        case DDefKind::field_value:
            // still within the field: a field_value
            if ((_after & complement(field_mask(_resolved),
                                     MAX_WIDTH)) == DWide())
            {
                const DU64 bits = _after.field(_resolved.span_lsb,
                                               _resolved.span_width);

                _row.number = decode(_row.enc,
                                     _resolved.span_width,
                                     _row.bias,
                                     bits);
            }
            else
            {
                to_literal(_row,
                           _after);
            }

            break;

        case DDefKind::literal:
            _row.literal  = _after;
            _row.negative = false;
            break;

        case DDefKind::expression:
        {
            const std::string text = wrapped(_row.expr,
                                             _op,
                                             _operand);

            // an expression that cannot be wrapped: a literal
            if (text.empty())
            {
                to_literal(_row,
                           _after);
            }
            else
            {
                _row.expr = text;
            }

            break;
        }

        case DDefKind::macro:
            break;
    }

    return;
}

/**
 * @brief Counts how many of the sheet's allocations claim each bit, with some
 *        values replaced.
 *
 * @param[in]  _sheet       the sheet.
 * @param[in]  _resolution  the sheet's resolution.
 * @param[in]  _ids         the replaced rows' ids.
 * @param[in]  _values      their bits.
 * @param[out] _usage       receives each bit's count.
 * @param[out] _collisions  receives the bits that collide within an exclusive
 *                          group.
 *
 * how many of the sheet's allocations claim each bit, with some values
 * replaced; and which bits collide within an exclusive group.
 */
void
count_usage(
    const DSheet&             _sheet,
    const DResolution&        _resolution,
    const std::vector<int>&   _ids,
    const std::vector<DWide>& _values,
    std::vector<int>&         _usage,
    DWide&                    _collisions
)
{
    _usage.assign(static_cast<std::size_t>(_sheet.width),
                  0);
    _collisions = DWide();

    std::vector<const DResolvedRow*> allocations;
    std::vector<DWide>               values;

    // each bit or range with a value
    for (const DResolvedRow& each : _resolution.rows)
    {
        // only bits and ranges allocate bits
        if ( (each.kind != DRowKind::symbol) ||
             (!each.has_value)               ||
             ( (each.def != DDefKind::bit) &&
               (each.def != DDefKind::range) ) )
        {
            continue;
        }

        DWide value = each.bits;

        // a target counts with its value after the operation
        for (std::size_t i = 0; i < _ids.size(); ++i)
        {
            // its value after the operation, where it is a target
            if (_ids[i] == each.id)
            {
                value = _values[i];
            }
        }

        // each bit it holds, counted
        for (int b = value.next(0);
             ( (b >= 0) &&
               (b < _sheet.width) );
             b = value.next(b + 1))
        {
            ++_usage[static_cast<std::size_t>(b)];
        }

        allocations.push_back(&each);
        values.push_back(std::move(value));
    }

    // each allocation, against the others of its group
    for (std::size_t i = 0; i < allocations.size(); ++i)
    {
        const DRow* group = find_row(_sheet,
                                     allocations[i]->parent);

        // a group that allows sharing
        if ( (group != nullptr) &&
             (!group->exclusive) )
        {
            continue;
        }

        // each later allocation
        for (std::size_t j = i + 1; j < allocations.size(); ++j)
        {
            // the same group
            if (allocations[j]->parent == allocations[i]->parent)
            {
                const DWide shared = values[i] & values[j];
                // A wholly enclosed range is a legal allocation, even
                // while previewing an edit to the enclosing bit span.
                if ( ( (allocations[i]->def == DDefKind::range) ||
                       (allocations[j]->def == DDefKind::range) ) &&
                     ( (shared == values[i]) ||
                       (shared == values[j]) ) )
                {
                    continue;
                }

                _collisions |= shared;
            }
        }
    }

    return;
}

/**
 * @brief Says the source bits a flow carries anywhere; the rest fall off.
 *
 * @param[in] _flow  for each bit, the source bit it comes from; -1 for none.
 * @return the bits.
 *
 * The source bits a flow carries anywhere; the rest fall off.
 */
DWide
carried_bits(
    const std::vector<int>& _flow
)
{
    DWide carried;

    // each source bit the flow carries
    for (int source : _flow)
    {
        // carried somewhere
        if (source >= 0)
        {
            carried.set(source,
                        true);
        }
    }

    return carried;
}

/**
 * @brief Works out the bits a row loses and gains.
 *
 * @param[in,out] _row      the row.
 * @param[in]     _moves    whether the operation moves bits.
 * @param[in]     _carried  the bits the flow carries.
 * @param[in]     _width    the sheet's width.
 *
 * The bits a row loses and gains. When the operation moves bits, those the flow
 * carries nowhere are lost, and what the row has after beyond what it kept is
 * gained; when it changes them, its bits before and after are compared.
 */
void
lost_and_gained(
    DOpRow&      _row,
    bool         _moves,
    const DWide& _carried,
    int          _width
)
{
    // bits moved: those carried nowhere are lost
    if (_moves)
    {
        _row.lost   = (_row.before &
                       complement(_carried,
                                  _width)).count();
        _row.gained = _row.after.count() -
                      (_row.before.count() - _row.lost);
        _row.gained = (_row.gained > 0) ? _row.gained : 0;
    }
    else
    {
        _row.lost   = (_row.before &
                       complement(_row.after,
                                  _width)).count();
        _row.gained = (_row.after &
                       complement(_row.before,
                                  _width)).count();
    }

    return;
}

/**
 * @brief Describes each previewed row's rewrite, from a rehearsal on a copy of
 *        the sheet.
 *
 * @param[in]     _sheet       the sheet.
 * @param[in]     _resolution  the sheet's resolution.
 * @param[in]     _targets     the targets' ids.
 * @param[in]     _op          the operation.
 * @param[in]     _operand     the operand.
 * @param[in,out] _rows        the previewed rows.
 *
 * Each previewed row's rewrite, described from a rehearsal on a copy of the
 * sheet, so the words say what applying will actually do.
 */
void
rehearse_rewrites(
    const DSheet&           _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _targets,
    DOpKind                 _op,
    const DWide&            _operand,
    std::vector<DOpRow>&    _rows
)
{
    DSheet rehearsal = _sheet;

    (void)apply_op_to(rehearsal,
                      _resolution,
                      _targets,
                      _op,
                      _operand,
                      false);

    // each row, with the rehearsal's rewrite
    for (DOpRow& made : _rows)
    {
        const DRow*         before   = find_row(_sheet,
                                                made.id);
        const DRow*         after    = find_row(rehearsal,
                                                made.id);
        const DResolvedRow* resolved = _resolution.find(made.id);

        made.rewrite = describe_change(*before,
                                       *after,
                                       *resolved,
                                       made.before,
                                       made.after);
    }

    return;
}

/**
 * @brief Rewrites the expressions held back, once the values they may name have
 *        changed.
 *
 * @param[in,out] _sheet     the sheet.
 * @param[in]     _deferred  the expressions held back, and their bits.
 * @param[in]     _op        the operation.
 * @param[in]     _operand   the operand.
 *
 * The expressions held back, once the values they may name have changed. One
 * whose operands moved, and that moved with them, is left as written; else it
 * is wrapped in the operation, if C has an operator for it and the wrapped form
 * comes to its value; failing both, it becomes the literal.
 */
void
rewrite_deferred(
    DSheet&                                   _sheet,
    const std::vector<std::pair<int, DWide>>& _deferred,
    DOpKind                                   _op,
    const DWide&                              _operand
)
{
    const DResolution moved = resolve(_sheet);

    // each expression held back
    for (const std::pair<int, DWide>& each : _deferred)
    {
        DRow*               target = find_row(_sheet,
                                              each.first);
        const DResolvedRow* now    = moved.find(each.first);

        // its operands moved, and it moved with them
        if ( (now != nullptr) &&
             (now->has_value) &&
             (now->bits == each.second) )
        {
            continue;
        }

        const std::string original = target->expr;
        const std::string text     = wrapped(original,
                                             _op,
                                             _operand);

        // the expression can be wrapped
        if (!text.empty())
        {
            target->expr = text;

            const DResolution   check = resolve(_sheet);
            const DResolvedRow* after = check.find(each.first);

            // it already comes to its value
            if ( (after != nullptr) &&
                 (after->has_value) &&
                 (after->bits == each.second) )
            {
                continue;
            }

            target->expr = original;
        }

        to_literal(*target,
                   each.second);
    }

    return;
}

/**
 * @brief Shifts right, keeping the sign: the width's top bit is shifted in.
 *
 * @param[in] _value  the value.
 * @param[in] _count  the count.
 * @param[in] _width  the width.
 * @return the result.
 *
 * A right shift that keeps the sign: the width's top bit is shifted in. A count
 * of the width or more leaves every bit the sign: all ones, or zero.
 */
DWide
shift_arithmetic(
    const DWide& _value,
    int          _count,
    int          _width
)
{
    const bool sign = ( (_width > 0) &&
                        (_value.test(_width - 1)) );

    // every bit shifted out: the sign fills it, or zero
    if (_count >= _width)
    {
        return sign ? DWide::run(0,
                                 _width)
                    : DWide();
    }

    DWide out = shift_right(_value,
                            _count);

    // a negative value: the sign shifted in
    if (sign)
    {
        out |= DWide::run(_width - _count,
                          _count);
    }

    return out;
}

}  // anonymous namespace

/*
describe
  A table: each operation's name, its C spelling, what its operand is called,
and whether it moves bits rather than changing them.
*/
DOpInfo
describe(
    DOpKind _op
)
{
    // each operation's words
    switch (_op)
    {
        case DOpKind::shift_left:   return { "shift left", "<<", "count",
                                             true };
        case DOpKind::shift_right:  return { "shift right", ">>", "count",
                                             true };
        case DOpKind::shift_arith:  return { "arithmetic shift right", "",
                                             "count", true };
        case DOpKind::rotate_left:  return { "rotate left", "", "count", true };
        case DOpKind::rotate_right: return { "rotate right", "", "count",
                                             true };
        case DOpKind::complement:   return { "complement", "~", "", false };
        case DOpKind::bit_and:      return { "and", "&", "value", false };
        case DOpKind::bit_or:       return { "or", "|", "value", false };
        case DOpKind::bit_xor:      return { "xor", "^", "value", false };
        case DOpKind::and_not:      return { "and not", "& ~", "value", false };
        case DOpKind::add:          return { "add", "+", "value", false };
        case DOpKind::subtract:     return { "subtract", "-", "value", false };
        case DOpKind::multiply:     return { "multiply", "*", "value", false };
        case DOpKind::negate:       return { "negate", "-", "", false };
        case DOpKind::swap_bytes:   return { "swap bytes", "", "", true };
        case DOpKind::reverse:      return { "reverse bits", "", "", true };
        case DOpKind::set_bit:      return { "set bit", "| BIT", "bit", false };
        case DOpKind::clear_bit:    return { "clear bit", "& ~BIT", "bit",
                                             false };
        case DOpKind::toggle_bit:   return { "toggle bit", "^ BIT", "bit",
                                             false };
    }

    return {};
}

/*
apply_op
  One value, within the width. Over 64 bits or fewer, it does exactly what
C's unsigned arithmetic does masked to the width; the u64 form below is
this one, so the two cannot disagree.
  Long on purpose: a dispatch over the operations, a case for each.
*/
DWide
apply_op(
    DOpKind      _op,
    const DWide& _value,
    const DWide& _operand,
    int          _width
)
{
    DWide value = _value;

    value.trim(_width);

    const int count = count_of(_operand,
                               _width);
    const int turn  = turn_of(_operand,
                              _width);
    DWide     out;

    // each operation
    switch (_op)
    {
        case DOpKind::shift_left:
            out = (count >= _width) ? DWide()
                                    : shift_left(value,
                                                 count,
                                                 _width);
            break;

        case DOpKind::shift_right:
            out = (count >= _width) ? DWide()
                                    : shift_right(value,
                                                  count);
            break;

        case DOpKind::shift_arith:
            out = shift_arithmetic(value,
                                   count,
                                   _width);
            break;

        case DOpKind::rotate_left:
            out = rotate_left(value,
                              turn,
                              _width);
            break;

        case DOpKind::rotate_right:
            out = rotate_right(value,
                               turn,
                               _width);
            break;

        case DOpKind::complement:
            out = complement(value,
                             _width);
            break;

        case DOpKind::bit_and: out = value & _operand; break;
        case DOpKind::bit_or:  out = value | _operand; break;
        case DOpKind::bit_xor: out = value ^ _operand; break;

        case DOpKind::and_not:
            out = value & complement(_operand,
                                     _width);
            break;

        case DOpKind::add:
            out = add(value,
                      _operand,
                      _width);
            break;

        case DOpKind::subtract:
            out = subtract(value,
                           _operand,
                           _width);
            break;

        case DOpKind::multiply:
            out = multiply(value,
                           _operand.low(),
                           _width);
            break;

        case DOpKind::negate:
            out = negate(value,
                         _width);
            break;

        case DOpKind::swap_bytes:
            out = reverse_bytes(value,
                                _width);
            break;

        case DOpKind::reverse:
            out = reverse_bits(value,
                               _width);
            break;

        case DOpKind::set_bit:
            out = value;

            // the bit is in the width
            if (count < _width)
            {
                out.set(count,
                        true);
            }

            break;

        case DOpKind::clear_bit:
            out = value;

            // the bit is in the width
            if (count < _width)
            {
                out.set(count,
                        false);
            }

            break;

        case DOpKind::toggle_bit:
            out = value;

            // the bit is in the width
            if (count < _width)
            {
                out.set(count,
                        !value.test(count));
            }

            break;
    }

    out.trim(_width);

    return out;
}

/*
apply_op
  The wide operation, on the value and operand as DWide, held to an integer's
width.
*/
DU64
apply_op(
    DOpKind _op,
    DU64    _value,
    DU64    _operand,
    int     _width
)
{
    const int width = std::min(_width,
                               INTEGER_WIDTH);

    return apply_op(_op,
                    DWide(_value),
                    DWide(_operand),
                    width).low();
}

/*
bit_flow
  Only an operation that moves bits has a flow: for each bit of the result, the
bit of the value it comes from, or -1 for one shifted in. The count is held to
the width, and a rotation's turn taken modulo it.
*/
std::vector<int>
bit_flow(
    DOpKind _op,
    DU64    _operand,
    int     _width
)
{
    std::vector<int> flow;

    // an operation that changes bits, or no width: no flow
    if ( (!describe(_op).permutes) ||
         (_width <= 0) )
    {
        return flow;
    }

    const int width = _width;
    const int count = (_operand >= static_cast<DU64>(width))
                          ? width
                          : static_cast<int>(_operand);
    const int turn  = static_cast<int>(_operand % static_cast<DU64>(width));
    const int bytes = (width + 7) / 8;

    flow.assign(static_cast<std::size_t>(width),
                -1);

    // each bit of the result
    for (int i = 0; i < width; ++i)
    {
        int source = -1;

        // where the operation takes it from
        switch (_op)
        {
            case DOpKind::shift_left:
                source = (i >= count) ? (i - count) : -1;
                break;

            case DOpKind::shift_right:
                source = (i + count < width) ? (i + count) : -1;
                break;

            case DOpKind::shift_arith:
                source = (i + count < width) ? (i + count) : (width - 1);
                break;

            case DOpKind::rotate_left:
                source = (i - turn + width) % width;
                break;

            case DOpKind::rotate_right:
                source = (i + turn) % width;
                break;

            case DOpKind::swap_bytes:
                source = (bytes - 1 - i / 8) * 8 + i % 8;
                source = (source < width) ? source : -1;
                break;

            case DOpKind::reverse:
                source = width - 1 - i;
                break;

            default:
                break;
        }

        flow[static_cast<std::size_t>(i)] = source;
    }

    return flow;
}

/*
preview_op
  Each symbol under the targets, operated on: the bits it loses and gains,
counted through the flow for an operation that moves bits, and directly for one
that changes them; the probe too, if asked. The rewrites are described from a
rehearsal on a copy, so the words say what applying will do.
*/
DOpPreview
preview_op(
    const DSheet&           _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _targets,
    DOpKind                 _op,
    const DWide&            _operand,
    bool                    _probe
)
{
    DOpPreview preview;
    preview.op      = _op;
    preview.operand = _operand;
    preview.probe   = _probe;
    preview.flow    = bit_flow(_op,
                               static_cast<DU64>(count_of(_operand,
                                                          _sheet.width)),
                               _sheet.width);

    const DWide        carried = carried_bits(preview.flow);
    const bool         moves   = describe(_op).permutes;
    std::vector<int>   ids;
    std::vector<DWide> afters;

    // each symbol under the targets
    for (int id : collect_symbols(_sheet,
                                  _targets))
    {
        const DResolvedRow* resolved = _resolution.find(id);
        const DRow*         source   = find_row(_sheet,
                                                id);

        // nothing an operation can act on
        if ( (!operable(resolved)) ||
             (source == nullptr) )
        {
            continue;
        }

        DOpRow made;
        made.id     = id;
        made.before = resolved->bits;
        made.after  = apply_op(_op,
                               made.before,
                               _operand,
                               _sheet.width);

        lost_and_gained(made,
                        moves,
                        carried,
                        _sheet.width);
        ids.push_back(id);
        afters.push_back(made.after);
        preview.rows.push_back(made);
    }

    // the probe, operated on too
    if (_probe)
    {
        preview.probe_before = _sheet.probe;
        preview.probe_before.trim(_sheet.width);
        preview.probe_after = apply_op(_op,
                                       preview.probe_before,
                                       _operand,
                                       _sheet.width);
    }

    rehearse_rewrites(_sheet,
                      _resolution,
                      _targets,
                      _op,
                      _operand,
                      preview.rows);

    preview.usage_before      = _resolution.usage;
    preview.collisions_before = _resolution.collisions;

    count_usage(_sheet,
                _resolution,
                ids,
                afters,
                preview.usage_after,
                preview.collisions_after);

    return preview;
}

/*
apply_op_to
  Expressions are rewritten last, after everything they might refer to. An
expression whose operands were moved too may already have the value the
operation was to give it, and is left as written; otherwise it is wrapped in
the operation, if C has an operator for it and the wrapped form evaluates to
that value; failing both, it becomes the literal. Either way every target
ends with exactly the value its preview showed.
*/
int
apply_op_to(
    DSheet&                 _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _targets,
    DOpKind                 _op,
    const DWide&            _operand,
    bool                    _probe
)
{
    std::vector<std::pair<int, DWide>> deferred;
    int                                changed = 0;

    // each symbol under the targets
    for (int id : collect_symbols(_sheet,
                                  _targets))
    {
        const DResolvedRow* resolved = _resolution.find(id);
        DRow*               target   = find_row(_sheet,
                                                id);

        // nothing an operation can act on
        if ( (!operable(resolved)) ||
             (target == nullptr) )
        {
            continue;
        }

        const DWide after = apply_op(_op,
                                     resolved->bits,
                                     _operand,
                                     _sheet.width);

        // a symbol the operation leaves alone is not rewritten
        if (after == resolved->bits)
        {
            continue;
        }

        // an expression: rewritten once the rest are
        if (target->def == DDefKind::expression)
        {
            deferred.emplace_back(id,
                                  after);

            continue;
        }

        rewrite(*target,
                *resolved,
                _op,
                _operand,
                after);
        ++changed;
    }

    // expressions, after the values they may name have changed
    if (!deferred.empty())
    {
        rewrite_deferred(_sheet,
                         deferred,
                         _op,
                         _operand);
        changed += static_cast<int>(deferred.size());
    }

    // the probe, operated on too
    if (_probe)
    {
        DWide before = _sheet.probe;

        before.trim(_sheet.width);

        const DWide after = apply_op(_op,
                                     before,
                                     _operand,
                                     _sheet.width);

        // the probe changed
        if (after != before)
        {
            ++changed;
        }

        _sheet.probe = after;
    }

    return changed;
}

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
