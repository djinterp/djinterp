/*******************************************************************************
* djinterp [tools]                                                       ops.hpp
*
* Operations on symbols, and how they move the sheet's bits around.
*   An operation - a shift, a rotation, a logical or arithmetic operation, a
* byte swap or a bit reversal - applies to a set of symbols, or to the probe
* value, within the sheet's width. Before it is applied it is previewed:
* each target's value before and after, how many of its bits fell off the
* end, how its definition would be rewritten, and the distribution of the
* sheet's allocations before and after, with the collisions each makes.
*   Operations that only move bits - shifts, rotations, swaps, reversals -
* also have a flow: for each bit of the result, the bit of the operand it
* came from, which is what the flow view draws.
*   APPLYING keeps a definition's kind where the result still fits it: a bit
* shifted is still a bit, a range rotated without wrapping is still a range,
* a field_value moved within its field is still a field_value, and an
* expression is wrapped in the operation, so the header still spells it.
* Otherwise the symbol becomes a literal of the bits it now has.
*
* HOW TO USE
* ----------
*   Name the operation (DOpKind), its operand and its targets: preview_op gives
* each target before and after, the bits lost and the distribution before and
* after (DOpPreview); apply_op_to makes it the sheet's; bit_flow gives the flow
* a moving operation draws.
*
* OPTIONS
* -------
*   The operation, its operand, and its targets, the symbols named or the probe,
* at each call.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/ops.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  DOpKind
         1.  DOpKind
         2.  OP_COUNT
         3.  DOpInfo
    2.  Applying to a value
2.  PREVIEW AND APPLY
    -----------------
    1.  DOpPreview
         1.  DOpRow
         2.  DOpPreview
    2.  preview_op
        apply_op_to
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_OPS_HPP
#define DJINTERP_TOOLS_BITWISEDOM_OPS_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./resolve.hpp"  // DResolution
#include "./sheet.hpp"    // DSheet


namespace bitwisedom
{


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    DOpKind
//------------------------------------------------------------------------------
// 1.1.1
// DOpKind
//   enum: the operations, in the order the operations panel lists them.
enum class DOpKind : int
{
    shift_left = 0,
    shift_right,
    shift_arith,
    rotate_left,
    rotate_right,
    complement,
    bit_and,
    bit_or,
    bit_xor,
    and_not,
    add,
    subtract,
    multiply,
    negate,
    swap_bytes,
    reverse,
    set_bit,
    clear_bit,
    toggle_bit
};

// 1.1.2
// OP_COUNT
//   constant: how many operations there are.
const int OP_COUNT = 19;

// 1.1.3
// DOpInfo
//   struct: an operation's name, its C spelling where it has one, whether it
// takes an operand - a count, a value or a bit - and whether it only
// moves bits.
struct DOpInfo
{
    const char* name     = "";
    const char* spelling = "";
    const char* operand  = "";
    bool        permutes = false;
};

// 1.2    Applying to a value
//------------------------------------------------------------------------------
/**
 * @brief Describes an operation: its name, its C spelling, what its operand is
 *        called, and whether it moves bits rather than changing them.
 *
 * @param[in] _op  the operation.
 * @return the description.
 */
D_NODISCARD
DOpInfo
describe(
    DOpKind _op
);

/**
 * @brief Applies an operation to one value, within a width.
 *
 * @param[in] _op       the operation.
 * @param[in] _value    the value, in `_width` bits.
 * @param[in] _operand  the operand: a count's or a product's integer, or a
 *                      bitwise operation's, an addition's or a subtraction's
 *                      whole value.
 * @param[in] _width    the width.
 * @return the result, in `_width` bits; over 64 bits or fewer, exactly what C's
 *         unsigned arithmetic gives masked to the width.
 */
D_NODISCARD
DWide
apply_op(
    DOpKind      _op,
    const DWide& _value,
    const DWide& _operand,
    int          _width
);

/**
 * @brief Applies an operation to one value of an integer's width, as the wide
 *        form does.
 *
 * @param[in] _op       the operation.
 * @param[in] _value    the value, in `_width` bits.
 * @param[in] _operand  the operand.
 * @param[in] _width    the width, up to 64.
 * @return the result, in `_width` bits.
 */
D_NODISCARD
DU64
apply_op(
    DOpKind _op,
    DU64    _value,
    DU64    _operand,
    int     _width
);

/**
 * @brief Where each bit of an operation's result comes from.
 *
 * @param[in] _op       the operation; one that only moves bits.
 * @param[in] _operand  its count, for the shifts and rotations.
 * @param[in] _width    the sheet's width.
 * @return for each result bit, the operand bit it copies, or -1 where a
 *         zero fills in. Empty for an operation that does more than move.
 */
D_NODISCARD
std::vector<int>
bit_flow(
    DOpKind _op,
    DU64    _operand,
    int     _width
);


//==============================================================================
// 2.  PREVIEW AND APPLY
//==============================================================================

// 2.1    DOpPreview
//------------------------------------------------------------------------------
// 2.1.1
// DOpRow
//   struct: one target's part of a preview.
struct DOpRow
{
    int         id     = 0;
    DWide       before;
    DWide       after;
    int         lost   = 0;  // set bits that fell off the end, or cleared
    int         gained = 0;  // set bits that were not set before
    std::string rewrite;     // how applying rewrites its definition
};

// 2.1.2
// DOpPreview
//   struct: what an operation would do, before it does it.
struct DOpPreview
{
    DOpKind             op    = DOpKind::shift_left;
    DWide               operand;
    std::vector<DOpRow> rows;
    bool                probe = false;
    DWide               probe_before;
    DWide               probe_after;
    std::vector<int>    usage_before;
    std::vector<int>    usage_after;
    DWide               collisions_before;
    DWide               collisions_after;
    std::vector<int>    flow;
};

// 2.2    preview_op, apply_op_to
//------------------------------------------------------------------------------
/**
 * @brief Previews an operation over a set of rows.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _resolution  its resolution.
 * @param[in] _targets     the rows; a group stands for every symbol in it.
 *                         Symbols with no value are passed over.
 * @param[in] _op          the operation.
 * @param[in] _operand     its operand.
 * @param[in] _probe       whether the probe value is a target too.
 * @return each target before and after, and the distribution before and
 *         after.
 */
D_NODISCARD
DOpPreview
preview_op(
    const DSheet&           _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _targets,
    DOpKind                 _op,
    const DWide&            _operand,
    bool                    _probe
);

/**
 * @brief Applies an operation, rewriting each target's definition.
 *
 * @param[in,out] _sheet       the sheet.
 * @param[in]     _resolution  its resolution, from before the operation.
 * @param[in]     _targets     as for preview_op.
 * @param[in]     _op          the operation.
 * @param[in]     _operand     its operand.
 * @param[in]     _probe       whether the probe value is a target too.
 * @post   _resolution no longer describes _sheet.
 * @return how many rows, and the probe, were changed.
 */
int
apply_op_to(
    DSheet&                 _sheet,
    const DResolution&      _resolution,
    const std::vector<int>& _targets,
    DOpKind                 _op,
    const DWide&            _operand,
    bool                    _probe
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_OPS_HPP
