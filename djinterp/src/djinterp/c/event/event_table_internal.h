/*******************************************************************************
* djinterp [event]                                        event_table_internal.h
*
* Private to the event core's sources: how the registry brackets a dispatch.
*   Dispatch folds the word in force when the occurrence began, so a letter a
* handler unbinds mid-dispatch must still be folded - and its state must not
* be released before it is. While a table is dispatching, unbind therefore
* leaves the letter in its chain as a zombie: gone from every query and count,
* still linked, state intact. The outermost dispatch reaps the zombies when it
* ends, running their state_free hooks then. The markers live in bits the
* public header leaves unassigned (the high bits of the table's flags and of
* an entry's mask byte) and exist only while a dispatch is running.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/event/event_table_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_C_EVENT_EVENT_TABLE_INTERNAL_H
#define DJINTERP_C_EVENT_EVENT_TABLE_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../inc/djinterp/c/event/event_table_common.h"  // the table
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// D_INTERNAL_EVENT_TABLE_FLAG_DISPATCHING
//   constant: set on a table while at least one dispatch over it is running.
#define D_INTERNAL_EVENT_TABLE_FLAG_DISPATCHING ((uint32_t)0x80000000u)

// D_INTERNAL_EVENT_TABLE_FLAG_ZOMBIES
//   constant: set when a dispatch left zombies for the outermost one to reap.
#define D_INTERNAL_EVENT_TABLE_FLAG_ZOMBIES     ((uint32_t)0x40000000u)

// D_INTERNAL_EVENT_TABLE_FLAG_DISPOSE
//   constant: set when a handler disposed the table it was dispatched from;
// the outermost dispatch disposes it on the way out.
#define D_INTERNAL_EVENT_TABLE_FLAG_DISPOSE     ((uint32_t)0x20000000u)

// D_INTERNAL_EVENT_ENTRY_ON
//   constant: the mask bit of an entry's `enabled` byte.
#define D_INTERNAL_EVENT_ENTRY_ON               ((uint8_t)0x01u)

// D_INTERNAL_EVENT_ENTRY_ZOMBIE
//   constant: marks an entry unbound during a dispatch and not yet reaped.
#define D_INTERNAL_EVENT_ENTRY_ZOMBIE           ((uint8_t)0x80u)

// D_INTERNAL_EVENT_SERIAL_MAX
//   constant: the highest serial an entry's three spare bytes can hold.
#define D_INTERNAL_EVENT_SERIAL_MAX             ((uint32_t)0x00FFFFFFu)

/**
 * @brief Marks the table as dispatching, and gives the dispatch its serial.
 *
 * @note The serial is 0 for the outermost dispatch, the one that must end it,
 *       and for those inside it the number begun so far. While a dispatch runs
 *       the table's `reserved` holds the last serial given; it is 0 again when
 *       the outermost one ends.
 *
 * @param[in,out] _table  the table.
 * @return the dispatch's serial.
 */
uint32_t
d_internal_event_table_dispatch_begin(
    struct dj_event_table* _table
);

/**
 * @brief Whether an entry belongs to the word a dispatch began with: it is
 *        bound, or was unbound only after that dispatch had begun.
 *
 * @param[in] _entry   the entry.
 * @param[in] _serial  the dispatch's serial.
 * @return true when the dispatch is to call it, its mask allowing.
 */
bool
d_internal_event_entry_in_word(
    const struct dj_event_entry* _entry,
    uint32_t                     _serial
);

/**
 * @brief When `_outermost`, clears the mark, reaps the zombies (running their
 *        state_free hooks) and performs a disposal a handler requested.
 *
 * @param[in,out] _table      the table.
 * @param[in]     _outermost  true for a dispatch no other encloses.
 */
void
d_internal_event_table_dispatch_end(
    struct dj_event_table* _table,
    bool                   _outermost
);


#endif  // DJINTERP_C_EVENT_EVENT_TABLE_INTERNAL_H
