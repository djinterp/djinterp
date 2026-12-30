/*******************************************************************************
* djinterp [option]                                                 cfg_option.h
*
* Configuration knobs for the option subframework.
*
*   There is no knob for the value's type, and there should not be one. It
* is the obvious thing to ask for and the one thing this design cannot have.
* option_common.h states the governing identity: an option is the column
* descriptor, and the point is that ten options in one set have ten
* different value types over one block. A build-wide D_CFG_OPTION_VALUE_TYPE
* would collapse the set into a homogeneous map - a different container -
* and delete the `_value_size` and `_value_align` parameters
* d_option_set_add needs to do its job. The value's type stays per cell, in
* `value_type`, where the design put it.
*
*   What is configurable is the addressing width: how wide a key the cell
* carries, how large a value block it can point into, and how large one
* slot may be. Those are three separate questions with three separate
* answers, and they are the three knobs below.
*
*   Narrowing them is not free, in a way the fields do not show. Each knob
* names its own cost at its own definition; the one worth reading before
* any of them is that dj_option's layout assertions weaken when a knob moves
* off its default. option_common.h asserts sizeof == 24 and six exact
* offsets today; under three knobs those become expressions, and an
* assertion that computes both sides from the same arithmetic checks
* nothing. So its section 8 is to keep the exact assertions for the default
* build, guarded on D_INTERNAL_OPTION_LAYOUT_IS_DEFAULT below, and to give a
* narrowed build a derived set that checks the relations still expressible -
* the key leads, and the struct is exactly the sum of its members. That is
* weaker, and weaker only where the strong form has stopped being
* expressible.
*
*   NOTHING READS THESE KNOBS YET: c/option/option_common.h does not include
* this file, and a cell is 24 bytes whatever a build sets here.
*
*   targets:  c/option/option_common.h, which is to read
*             D_CFG_OPTION_KEY_TYPE, _OFFSET_TYPE, _SIZE_TYPE and
*             D_INTERNAL_OPTION_LAYOUT_IS_DEFAULT
*   requires: cfg_common.h (user overrides); re_std's cstdint/dstdint.h
*             (the fixed-width types the widths name)
*
* HOW TO USE
* ----------
*   A build sets a knob by defining it before the first include, or on the
* command line; each knob left undefined takes the default shown here.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_OPTION_KEY_TYPE, D_CFG_OPTION_OFFSET_TYPE and
* D_CFG_OPTION_SIZE_TYPE, each described where it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/option/cfg_option.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.06
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
2.  NORMALIZATION
    -------------
*/

#ifndef DJINTERP_CONFIG_CPP_OPTION_CFG_OPTION_H
#define DJINTERP_CONFIG_CPP_OPTION_CFG_OPTION_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_* helpers, djinterp's switches to re_std
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


//==============================================================================
// 1.  KNOBS
//==============================================================================

// D_CFG_OPTION_KEY_TYPE
//   knob: type of the option key carrier. Must be an UNSIGNED integral type of
// 1, 2, 4 or 8 bytes. Default uint64_t - what the field was before it was
// configurable.
//
//   NARROWING THIS NARROWS THE INTERNING NAMESPACE, which is the cost the
// field does not show. An integral or enumeration key stores its own value and
// needs only to fit; a class-type NTTP key has no integral value and is stored
// as an INTERNED HANDLE (D_OPTION_FLAG_INTERNED_KEY). At uint16_t a build gets
// 65,535 distinct class-type keys for its whole lifetime, which is generous
// for a configuration surface and wrong for anything content-derived.
//   Whether handles are session-local or content-derived is still open, so a
// build that narrows this is betting on the answer to a question the framework
// has not settled.
#ifndef D_CFG_OPTION_KEY_TYPE
#   define D_CFG_OPTION_KEY_TYPE        uint64_t
#endif  // D_CFG_OPTION_KEY_TYPE

// D_CFG_OPTION_OFFSET_TYPE
//   knob: type of dj_option's value_offset, and of the set's value_used and
// value_capacity. UNSIGNED, 2 or 4 bytes. Default uint32_t.
//
//   THIS BOUNDS THE VALUE BLOCK, NOT A VALUE. uint16_t caps a set's whole
// block at 64 KiB, a bound a configuration surface with a hundred small
// options fits inside comfortably.
//   ALONE IT SAVES NOTHING. A 64-bit key aligns the cell to 8 bytes, so with a
// 16-bit offset, and a 16-bit size too, a cell is 24 bytes still. With a key of
// 32 bits or less and both at 16 it is 16, and the saving is per-cell.
#ifndef D_CFG_OPTION_OFFSET_TYPE
#   define D_CFG_OPTION_OFFSET_TYPE     uint32_t
#endif  // D_CFG_OPTION_OFFSET_TYPE

// D_CFG_OPTION_SIZE_TYPE
//   knob: type of dj_option's value_size. UNSIGNED, 1, 2 or 4 bytes. Default
// uint32_t.
//
//   THIS BOUNDS ONE SLOT, and it is separate from the offset knob because they
// bound different things: a build that wants a 64 KiB block does not thereby
// want 64 KiB slots, and a build that stores nothing wider than a pointer can
// have a one-byte width field without capping the block at 255 bytes.
//
//   MIXING WIDTHS REINTRODUCES PADDING. Narrowing the offset to uint16_t while
// the size stays uint32_t puts two bytes of alignment filler back between
// them, and the saving the narrowing was for is spent on padding. The derived
// assertion that the struct is the sum of its members is what is to catch that;
// it earns its place purely from these knobs existing.
#ifndef D_CFG_OPTION_SIZE_TYPE
#   define D_CFG_OPTION_SIZE_TYPE       uint32_t
#endif  // D_CFG_OPTION_SIZE_TYPE


//==============================================================================
// 2.  NORMALIZATION
//==============================================================================

// D_INTERNAL_OPTION_LAYOUT_IS_DEFAULT
//   macro: whether all three knobs sit at their defaults, which is the
// condition under which option_common.h's exact layout assertions still mean
// something.
//   THE TEST IS ON WIDTHS, NOT ON TOKENS. A build that sets
// D_CFG_OPTION_KEY_TYPE to `unsigned long long` has not changed the layout on
// any target where that is eight bytes, and a token comparison would report it
// as a narrowed build and silently drop the strong assertions it still
// deserves.
//
//   WHICH IS WHY THIS IS NOT USABLE IN #if, AND MUST NOT BECOME SO. `sizeof`
// is a compile-time operator and the preprocessor cannot evaluate it, so
// `#if D_INTERNAL_OPTION_LAYOUT_IS_DEFAULT` is a hard error - "missing binary
// operator before token '('". The guard belongs INSIDE the static assertion,
// as `(!IS_DEFAULT) || (the strong claim)`, for option_common.h's section 8
// to spell. Rewriting this in terms the preprocessor can read
// would mean comparing tokens, and that is the imprecision the paragraph above
// exists to reject.
#define D_INTERNAL_OPTION_LAYOUT_IS_DEFAULT                                    \
    ( (sizeof(D_CFG_OPTION_KEY_TYPE)    == 8u)  &&                             \
      (sizeof(D_CFG_OPTION_OFFSET_TYPE) == 4u)  &&                             \
      (sizeof(D_CFG_OPTION_SIZE_TYPE)   == 4u) )


#endif  // DJINTERP_CONFIG_CPP_OPTION_CFG_OPTION_H
