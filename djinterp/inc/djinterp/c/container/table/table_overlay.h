/*******************************************************************************
* djinterp [container]                                           table_overlay.h
*
*   The restriction bundle a table wears - the finite vocabulary
* containers.tex fixes (mu, gamma, delta, sigma, eta) and its composition
* law, in one struct rather than one container type per combination.
*
*   PORTABILITY:
*   C99 / C++11, the framework floors.
*
* HOW TO USE
* ----------
*   Include table_overlay.h for the restrictions a table wears:
* d_table_overlay_wears tests one, d_table_overlay_key names it, and
* d_table_overlay_meet combines two.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/table/table_overlay.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.02
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLE OVERLAY
    -------------
    1.  The overlay: a table as a restriction bundle
         1.  D_TABLE_RESTRICTION_MULTIPLICITY
         2.  D_TABLE_RESTRICTION_CAPACITY
         3.  D_TABLE_RESTRICTION_DOMAIN
         4.  D_TABLE_RESTRICTION_SORTED
         5.  D_TABLE_RESTRICTION_KEYED
         6.  d_table_compare_fn
         7.  dj_table_overlay
         8.  dj_table_overlay
         9.  d_table_overlay_wears
         10. d_table_overlay_capacity_of
         11. d_table_overlay_in_domain
         12. d_table_overlay_key
    2.  Operations (cont.)
         1.  d_table_overlay_admits_row
         2.  d_table_overlay_holds
         3.  d_table_overlay_meet
         4.  d_table_overlay_stronger_than
         5.  d_table_overlay_push_row
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_OVERLAY_H
#define DJINTERP_C_CONTAINER_TABLE_OVERLAY_H 1

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./table_layout.h"  // d_table_region_make, d_table_region_make2
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLE OVERLAY
//==============================================================================

// 1.1    The overlay: a table as a restriction bundle
//------------------------------------------------------------------------------
//   containers.tex, "Overlays: containers as restriction bundles", fixes a
// FINITE vocabulary of restrictions and a composition law over them, so the
// bundle is core and not one container type per combination:
//
//     mu_m^E     bounded multiplicity (bag)   #_E(c,x) <= m for every x
//     gamma_k    capacity             (bag)   |c| <= kappa
//     delta_I    domain               (bag)   every value lies in <I>
//     sigma      sorted           (sequence)  comp(e_i, e_i+1) in {-1, 0}
//     eta        keyed              (static)  the value is a Key x Val pair
//
//   Overlays compose by UNION of their restrictions, the extension being the
// intersection: O1 /\ O2 = R1 u R2.  The empty overlay is worn by everything,
// and adding a restriction can only shrink the extension - which is why
// d_table_overlay_meet is a bitwise-or of the present sets and nothing more
// clever.
//
//   ONE STRUCT, NOT THREE CONTAINERS.  constrained_table wears
// {gamma_kappa, delta_I}, sorted_table wears {sigma}, keyed_table wears
// {eta, mu_1}.  In C they are the same carrier plus this bundle; the C++ face
// spells each as a type because C++ can, which is notation, not semantics.
//
//   TYPE ERASURE NEEDS COMPARATORS.  The carrier is bytes, so delta_I, sigma
// and mu_m cannot compare cells themselves; the bundle carries comp_tau and,
// under eta, the key projection.  A restriction whose comparator is absent
// simply is not checked - the same discipline header_extent uses.
//
//   WHY NOT fn_comparator.  djinterp.h's fn_comparator is
// `int (*)(const void*, const void*)` - no context pointer, so it cannot carry
// a locale, an epsilon, or a key table without global mutable state.  The hooks
// below take a context and are otherwise the same idea.

// 1.1.1
// D_TABLE_RESTRICTION_MULTIPLICITY
//   constant: the bit of the multiplicity restriction (mu_m^E). A bundle is the
// set of restrictions it declares, so its `present` mask is that set and
// nothing else.
#define D_TABLE_RESTRICTION_MULTIPLICITY    0x01u

// 1.1.2
// D_TABLE_RESTRICTION_CAPACITY
//   constant: the bit of the capacity restriction (gamma_kappa).
#define D_TABLE_RESTRICTION_CAPACITY        0x02u

// 1.1.3
// D_TABLE_RESTRICTION_DOMAIN
//   constant: the bit of the domain restriction (delta_I).
#define D_TABLE_RESTRICTION_DOMAIN          0x04u

// 1.1.4
// D_TABLE_RESTRICTION_SORTED
//   constant: the bit of the sorted restriction (sigma).
#define D_TABLE_RESTRICTION_SORTED          0x08u

// 1.1.5
// D_TABLE_RESTRICTION_KEYED
//   constant: the bit of the keyed restriction (eta).
#define D_TABLE_RESTRICTION_KEYED           0x10u

// 1.1.6
// d_table_compare_fn
//   type: comp_tau over two cells, returning negative, zero or positive. The
// context is the caller's and is passed through untouched. (A function-pointer
// member, not an enum or a bool, so the struct's layout is the same in both
// dialects.)

// 1.1.7
// dj_table_overlay
//   struct: the restriction bundle a table wears. Every field is inert unless
// its bit is set in `present`, so the empty bundle is a zeroed struct and is
// worn by everything.
struct dj_table_overlay
{
    uint32_t                present;        // the set of declared restrictions
    D_INTERNAL_TABLE_EXTENT capacity;       // kappa, when CAPACITY is present
    D_INTERNAL_TABLE_EXTENT multiplicity;   // m, when MULTIPLICITY is present
    const void*             domain_low;     // <I> lower, when DOMAIN is present
    const void*             domain_high;    // <I> upper, when DOMAIN is present
    int  (*compare)(const void* _a,         // comp_tau, which delta_I and
                    const void* _b,         // sigma need
                    void*       _context);
    const void* (*key_of)(const void* _cell,
                          void*       _context);  // eta's projection, KEYED
    void*                   context;        // passed to both hooks untouched
};

// 1.1.8
/**
 * @brief The empty overlay - the top of the strength order, worn by every
 *        table.
 *
 * @note A zeroed bundle, so a caller may also just memset one.
 *
 * @return the overlay.
 */
D_NODISCARD D_INLINE
struct dj_table_overlay
d_table_overlay_none(void)
{
    struct dj_table_overlay result = {
        0,     // present
        0,     // capacity
        0,     // multiplicity
        NULL,  // domain_low
        NULL,  // domain_high
        NULL,  // compare
        NULL,  // key_of
        NULL   // context
    };

    return result;
}

// 1.1.9
/**
 * @brief Whether the bundle declares a given restriction.
 *
 * @param[in] _overlay      the restriction bundle to interrogate.
 * @param[in] _restriction  one D_TABLE_RESTRICTION_* bit.
 * @return Nonzero when the bundle declares that restriction, 0 when it does
 *         not.
 */
int
d_table_overlay_wears(
    const struct dj_table_overlay* _overlay,
    uint32_t                       _restriction
);

// 1.1.10
/**
 * @brief The bundle's capacity, kappa, or the largest representable extent
 *        when it declares none: an undeclared ceiling does not bind.
 *
 * @param[in] _overlay  the restriction bundle to interrogate.
 * @return The declared capacity, or the largest representable extent when the
 *         bundle declares none - an undeclared ceiling does not bind.
 */
size_t
d_table_overlay_capacity_of(
    const struct dj_table_overlay* _overlay
);

// 1.1.11
/**
 * @brief Whether a cell lies in <I> - delta_I applied to one value. Vacuously
 *        true when the restriction is absent, and also when the bundle carries
 *        no comparator, since an unreadable restriction is not a failed one.
 *
 * @param[in] _overlay  the restriction bundle to consult.
 * @param[in] _cell     the candidate cell value.
 * @return Nonzero when the value is admissible. An undeclared or uncheckable
 *         restriction admits every value.
 */
int
d_table_overlay_in_domain(
    const struct dj_table_overlay* _overlay,
    const void*                    _cell
);

// 1.1.12
/**
 * @brief The projection eta gives a cell, or the cell itself when the bundle
 *        is not keyed - an unkeyed duplicate-equivalence is over whole
 *        values.
 *
 * @param[in] _overlay  the restriction bundle to consult.
 * @param[in] _cell     the cell to take the key of.
 * @return The cell's key under the bundle's key function, or the cell itself
 *         when the bundle declares no keying.
 */
const void*
d_table_overlay_key(
    const struct dj_table_overlay* _overlay,
    const void*                    _cell
);

// 1.2    Operations (cont.)
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Asks whether appending _row would leave the table still wearing
 *        _overlay - the PRESERVATION question, asked before the mutation rather
 *        than after it. This is what distinguishes an overlay from an
 *        assertion: the restriction is kept, not merely tested.
 *
 * @note Only the restrictions an append can break are consulted. Capacity can
 *       be broken by a row; the domain can be broken by a cell; sortedness can
 *       be broken at the seam between the last row and the new one;
 *       multiplicity can be broken by a repeated key. A restriction whose
 *       comparator is absent is not checked.
 *
 * @param[in] _table    the table the row would join.
 * @param[in] _overlay  the bundle it must continue to wear.
 * @param[in] _row      the cells of the candidate row.
 * @param[in] _width    the number of cells in _row.
 * @retval D_TABLE_STATUS_OK                the row may be admitted.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  a required argument was null.
 * @retval D_TABLE_STATUS_SHAPE             the row's width disagrees with the
 *                                          table's.
 * @retval D_TABLE_STATUS_CAPACITY          the row would pass kappa.
 * @retval D_TABLE_STATUS_DOMAIN            a cell lies outside <I>, or the row
 *                                          would break sortedness or the
 *                                          multiplicity bound.
 */
enum dj_table_status
d_table_overlay_admits_row(
    const struct dj_table*         _table,
    const struct dj_table_overlay* _overlay,
    const void*                    _row,
    size_t                         _width
);

// 1.2.2
/**
 * @brief Asks whether a table already wears a bundle - the membership question,
 *        over a container that exists. Where admits_row looks at one seam, this
 *        walks the whole container, so it is the predicate a test asserts and
 *        not one an append calls.
 *
 * @param[in] _table    the table to inspect.
 * @param[in] _overlay  the bundle to check it against.
 * @retval D_TABLE_STATUS_OK                the table wears the bundle.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  a required argument was null.
 * @retval D_TABLE_STATUS_CAPACITY          |c| exceeds kappa.
 * @retval D_TABLE_STATUS_DOMAIN            a cell leaves <I>, or the rows are
 *                                          out of order, or a key recurs more
 *                                          often than the bound allows.
 */
enum dj_table_status
d_table_overlay_holds(
    const struct dj_table*         _table,
    const struct dj_table_overlay* _overlay
);

// 1.2.3
/**
 * @brief Composes two bundles: O1 /\ O2 = R1 u R2, the union of their
 *        restrictions. Where both declare the same restriction the STRONGER
 *        parameter wins, since the extension of a meet is the intersection and
 *        a meet may only shrink it - the smaller capacity, the smaller
 *        multiplicity, and the tighter interval.
 *
 * @note The comparator and the projection are taken from whichever bundle
 *       supplies one; two bundles that disagree about comp_tau are comparing
 *       different things and their meet is not meaningful, which is the
 *       caller's error to avoid.
 *
 * @param[in] _a  one bundle; may be null, read as the empty overlay.
 * @param[in] _b  the other bundle; may be null, read as the empty overlay.
 * @return The composed bundle.
 */
struct dj_table_overlay
d_table_overlay_meet(
    const struct dj_table_overlay* _a,
    const struct dj_table_overlay* _b
);

// 1.2.4
/**
 * @brief Compares two bundles under the strength order: O1 <= O2 exactly when
 *        O1 admits no more containers than O2. A bundle is at least as strong
 *        as another when it declares every restriction the other does, with a
 *        parameter no weaker.
 *
 * @note Only the parameters the framework can compare without a value
 *       comparator are read; a domain interval is treated as no-weaker when the
 *       restriction is present, since deciding otherwise would need comp_tau
 *       and a caller that cares can call d_table_overlay_meet and compare the
 *       result.
 *
 * @param[in] _a  the candidate stronger bundle.
 * @param[in] _b  the candidate weaker bundle.
 * @return `1` if _a is at least as strong as _b, `0` otherwise.
 */
int
d_table_overlay_stronger_than(
    const struct dj_table_overlay* _a,
    const struct dj_table_overlay* _b
);

// 1.2.5
/**
 * @brief Appends a row only when doing so preserves the bundle. The overlay is
 *        KEPT, not merely tested: a row that would break a restriction is
 *        refused and the container is left exactly as it was.
 *
 * @param[in,out] _table    the table to append to.
 * @param[in]     _overlay  the bundle it must continue to wear.
 * @param[in]     _row      the cells of the new row.
 * @param[in]     _width    the number of cells in _row.
 * @param[in]     _alloc    the caller's storage strategy.
 * @return A dj_table_status value: the refusal from d_table_overlay_admits_row
 *         when the bundle would break, otherwise the result of
 *         d_table_push_row.
 */
enum dj_table_status
d_table_overlay_push_row(
    struct dj_table*               _table,
    const struct dj_table_overlay* _overlay,
    const void*                    _row,
    size_t                         _width,
    const struct dj_table_alloc*   _alloc
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_OVERLAY_H
