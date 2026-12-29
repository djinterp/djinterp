/*******************************************************************************
* djinterp [container]                                            table_common.h
*
*   The table module's PREAMBLE: what every part needs before any structure is
* declared - the configuration knobs and the outcome vocabulary.
*
*   It is a preamble and NOT an aggregate, and that separation is load-bearing.
* A header that both carried the preamble and included the parts would be
* circular: a part including it back would find the later parts declared against
* structures whose own header had not finished executing. So the parts include
* this, and the FACES aggregate: table.h for C, table.hpp for C++.
*
*   The parts, in dependency order:
*     table_domain.h    the index space - the multi-index, I_T, the order they
*                       share, and the refinement an atomic split needs.
*     table_carrier.h   the CELL-HOMOGENEOUS table: cells, storage strategy,
*                       cell access, and structural mutation.
*     table_layout.h    Gamma: regions, the owner function, anchors,
*                       layout-aware access, merge and split.
*     table_overlay.h   the restriction bundle a table wears.
*
*   Each part carries the layout assertions for the structures it declares, so
* drift is caught beside the declaration rather than in a distant block.
*
*   WHERE A FUNCTION STANDS. The cell arithmetic keeps its body in the headers,
* D_INLINE: a swept read through an out-of-line cell accessor measured 4.2 times
* slower. Everything colder is an ordinary external function, in the source of
* the part that declares it. Its definition does not say inline: Microsoft's C
* compiler keeps an inline definition to the unit that calls it, whatever the
* header declares, and a call from any other unit would not link.
*
* HOW TO USE
* ----------
*   Included by every table header: the status codes (d_table_status_name names
* one), the extent type and the limits the rest of the table needs before any
* structure is defined.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_EXTENT_64 (cfg_table.h, default off) stores extents in 64 bits
* rather than 32; D_CFG_TABLE_MAX_RANK (default 4) caps a table's rank;
* D_CFG_TABLE_STDLIB_ALLOC (default 1) offers the realloc-backed strategy.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/table/table_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.01
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLE COMMON
    ------------
    1.  D_TABLE_MAX_RANK
    2.  D_TABLE_RANK_TABLE
    3.  D_TABLE_EXTENT_FITS
    4.  dj_table_status
    5.  D_TABLE_STATUS_MECHANICAL_FLOOR
    6.  D_TABLE_STATUS_IS_FORMAL
    7.  D_TABLE_STATUS_IS_MECHANICAL
    8.  d_table_status_name
    9.  d_table_status_message
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_COMMON_H
#define DJINTERP_C_CONTAINER_TABLE_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"                               // framework root
#include "../../../config/c/container/table/cfg_table.h"  // D_CFG_TABLE_*,
                                                          // the extent type
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t,
                                                   // UINT32_MAX, UINT64_MAX


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLE COMMON
//==============================================================================
// The table knobs - D_CFG_TABLE_EXTENT_64, D_CFG_TABLE_MAX_RANK,
// D_CFG_TABLE_STDLIB_ALLOC - and the stored-extent type they resolve to,
// D_INTERNAL_TABLE_EXTENT, live in config/c/container/table/cfg_table.h,
// included above: a module reads its configuration, it does not derive it
// (the config README's localization rule, which container.h follows too).

// 1.1
// D_TABLE_MAX_RANK
//   constant: the resolved cap. A rank beyond it is refused with
// D_TABLE_STATUS_RANK rather than truncated.
#define D_TABLE_MAX_RANK            D_CFG_TABLE_MAX_RANK

// 1.2
// D_TABLE_RANK_TABLE
//   constant: the rank of the row-and-column table, k = 2. Named because the
// leading case is worth naming, not because the module is limited to it.
#define D_TABLE_RANK_TABLE          2

// 1.3
// D_TABLE_EXTENT_FITS
//   macro: whether a size_t quantity may be stored as an extent without loss.
// The guard at every point where an index or a count becomes a stored field.
#define D_TABLE_EXTENT_FITS(_value)                                            \
    ((size_t)(_value) <= (size_t)D_INTERNAL_TABLE_EXTENT_MAX)

// 1.4
// dj_table_status
//   enum: the outcome of a table operation. The FORMAL failures (a domain
// violation, a rectangularity violation) and the MECHANICAL ones (out of room,
// allocation refused, null argument) are distinct codes because they are
// distinct things: "this index is not in I_T" is a claim the tex makes, and
// "the buffer is full" is a fact about a machine. Reporting them identically
// is a conformance bug that reads as correct behaviour. THE SPLIT IS A NUMERIC
// RANGE, not a comment, so that it is a predicate a caller can branch on and a
// test can assert (D_TABLE_STATUS_IS_FORMAL, D_TABLE_STATUS_IS_MECHANICAL).
enum dj_table_status
{
    // - success ------------------------------------------------------------
    D_TABLE_STATUS_OK                = 0,

    // - formal: the operation is not defined --------------------------------
    D_TABLE_STATUS_DOMAIN            = 0x001,  // index outside I_T
    D_TABLE_STATUS_SHAPE             = 0x002,  // would break rectangularity
    D_TABLE_STATUS_RANK              = 0x003,  // ranks disagree, or exceed the
                                               // build's cap
    D_TABLE_STATUS_COVER             = 0x004,  // the cells do not partition I_T

    // - mechanical: the operation is defined, the machinery ran short -------
    // A null pointer is MECHANICAL, not formal: containers.tex models a table
    // as (T_, I_T, Gamma) and has no notion of a pointer at all, so "you
    // passed me nothing" is a fact about a machine and never a claim the tex
    // makes.
    D_TABLE_STATUS_INVALID_ARGUMENT  = 0x100,  // a required argument was null
    D_TABLE_STATUS_CAPACITY          = 0x101,  // no room, and no allocator
    D_TABLE_STATUS_NO_MEMORY         = 0x102,  // the strategy refused
    D_TABLE_STATUS_OVERFLOW          = 0x103   // extent or byte count overflow
};

// 1.5
// D_TABLE_STATUS_MECHANICAL_FLOOR
//   constant: the first mechanical status. A status at or above this value
// describes the machinery; below it, the request itself. The split is a
// NUMERIC RANGE rather than a comment so that "was this a formal failure?" is
// a predicate a caller can branch on and a test can assert.
#define D_TABLE_STATUS_MECHANICAL_FLOOR 0x100

// 1.6
// D_TABLE_STATUS_IS_FORMAL
//   macro: whether the status says the request itself was not defined - a
// claim containers.tex makes, which no amount of memory would change.
#define D_TABLE_STATUS_IS_FORMAL(_s)                                           \
    ( ((int)(_s) != D_TABLE_STATUS_OK) &&                                      \
      ((int)(_s) <  D_TABLE_STATUS_MECHANICAL_FLOOR) )

// 1.7
// D_TABLE_STATUS_IS_MECHANICAL
//   macro: whether the status says the machine ran short - the same request
// may succeed later, or with more room.
#define D_TABLE_STATUS_IS_MECHANICAL(_s)                                       \
    ( (int)(_s) >= D_TABLE_STATUS_MECHANICAL_FLOOR )

// 1.8
/**
 * @brief Names a status in a short, stable form. Reporting only: a caller
 *        switches on the enum, never on this text. The formal and the
 *        mechanical codes are named distinctly so that a log does not blur a
 *        claim containers.tex makes with a fact about a machine.
 *
 * @param[in] _status  the status to name.
 * @return A pointer to a static, null-terminated string; never null.
 */
const char*
d_table_status_name(
    enum dj_table_status _status
);

// 1.9
/**
 * @brief Describes a status in a sentence, for a diagnostic a person will read.
 *
 * @param[in] _status  the status to describe.
 * @return A pointer to a static, null-terminated string; never null.
 */
const char*
d_table_status_message(
    enum dj_table_status _status
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_COMMON_H
