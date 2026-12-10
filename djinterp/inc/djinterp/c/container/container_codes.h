/*******************************************************************************
* djinterp [c][container]                                      container_codes.h
*
*   The C containers' outcome: every container function that can fail returns
* a dj_container_status_t, a signed code.
*     0         OK: the call did what it says.
*     positive  a failure: nothing changed (but for a batch run one at a
*               time, D_CONTAINER_BATCH_PARTIAL, which keeps what it added
*               before its first failure), and an out-parameter is NULL (or
*               0), never left as it was.
*     negative  a success that carries information: D_CONTAINER_STATUS_NO,
*               a predicate's "no" and a find's "not found", or a note such
*               as D_CONTAINER_STATUS_OVERWRITTEN.
*   A predicate answers OK for yes, D_CONTAINER_STATUS_NO for no, and a
* failure when it was asked wrongly (a NULL container), so that misuse is
* reported rather than guessed. An object or a found value comes back through
* a trailing out-parameter.
*   Read a code through the three checks, never with `!`: an OK is 0, so
* `if (!d_vector_push_back(v, &x))` would read success as failure.
*     d_container_failed(s)   s > 0: the call failed;
*     d_container_ok(s)       s <= 0: the call succeeded, with or without a
*                             note;
*     d_container_yes(s)      s == 0: a predicate's yes, a find's "found".
* d_container_code(s) gives the code itself, to compare with one code or to
* switch on.
*
* HOW TO USE
* ----------
*     struct dj_vector* v = NULL;
*
*     if (d_container_failed(d_vector_new(16, &v)))
*     {
*         return;
*     }
*
*     if (d_container_yes(d_vector_is_empty(v))) { ... }
*
*   A caller that logs a code finds it in the log's table for the module
* "container" (section 4 holds its rows): d_log_code_find("container", 9u,
* (int32_t)d_container_code(s)).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_STRICT_STATUS (cfg_container.h, default 0): when 1,
* dj_container_status_t is a one-member struct instead of the enum, so that a
* status read without the checks (`!f()`, `if (f())`, `f() == 0`) does not
* compile. It is for a CI build that guards every caller; a release build
* keeps the enum. Both have the same size and the same codes.
*   D_CFG_CONTAINER_BATCH_ATOMIC (cfg_container.h, default 1): a batch that
* fails partway, a registry's add_rows or add_aliases, changes nothing; at 0
* it keeps what it added. A registry's flags, and a call's mode (enum
* dj_container_batch, container.h), choose for themselves.
*
*
* path:      /inc/djinterp/c/container/container_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CODES
    ---------
    1.  dj_container_status
2.  THE STATUS TYPE
    ---------------
    1.  dj_container_status_t
    2.  dj_container_status_t
    3.  d_container_status_of
    4.  d_container_code
3.  THE CHECKS
    ----------
    1.  d_container_failed
    2.  d_container_ok
    3.  d_container_yes
4.  THE LOG'S ROWS
    --------------
    1.  The D_CONTAINER_LOG_CODES
         1.  D_CONTAINER_LOG_CODES
*/

#ifndef DJINTERP_C_CONTAINER_CODES_H
#define DJINTERP_C_CONTAINER_CODES_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../djinterp.h"                             // framework root
#include "../../config/c/container/cfg_container.h"  // D_CFG_CONTAINER_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CODES
//==============================================================================


// 1.1
// dj_container_status
//   enum: the codes. Each value is its number in the container module's code
// table, sign and all. 0 has no row there, nor has D_CONTAINER_STATUS_NO: a
// predicate's "no" is an answer, not an event.
enum dj_container_status
{
    // notes: a success that carries information
    D_CONTAINER_STATUS_TRUNCATED        = -4,  // fewer elements than asked
                                               // for were there; all of them
                                               // were taken
    D_CONTAINER_STATUS_CLAMPED          = -3,  // a count or an index was
                                               // brought into range
    D_CONTAINER_STATUS_OVERWRITTEN      = -2,  // a bounded container dropped
                                               // an element to make room
                                               // (its oldest, or, pushed at
                                               // the front, its newest)
    D_CONTAINER_STATUS_NO               = -1,  // a predicate's "no"; a find's
                                               // "not found"; removing what
                                               // is not there

    D_CONTAINER_STATUS_OK               = 0,

    // failures: nothing changed
    D_CONTAINER_STATUS_NULL_ARGUMENT    = 1,   // a required pointer was NULL
    D_CONTAINER_STATUS_INVALID_ARGUMENT = 2,   // an argument outside its
                                               // domain (a zero element size)
    D_CONTAINER_STATUS_INDEX_RANGE      = 3,   // an index or a range past the
                                               // end
    D_CONTAINER_STATUS_EMPTY            = 4,   // no element to give back: an
                                               // empty pop, peek or take, or
                                               // an iterator at its end
    D_CONTAINER_STATUS_FULL             = 5,   // no room, and the capacity is
                                               // fixed
    D_CONTAINER_STATUS_NO_MEMORY        = 6,   // an allocation was refused
    D_CONTAINER_STATUS_OVERFLOW         = 7,   // a size computed from a count
                                               // does not fit
    D_CONTAINER_STATUS_DUPLICATE        = 8,   // the key or alias is already
                                               // there, and keys are unique
    D_CONTAINER_STATUS_FROZEN           = 9,   // the container is frozen
    D_CONTAINER_STATUS_DEPTH            = 10,  // a path or a tree too deep
    D_CONTAINER_STATUS_LOCK             = 11,  // a lock could not be taken
    D_CONTAINER_STATUS_IO               = 12,  // the file system refused an
                                               // operation (a directory that
                                               // is there but cannot be read)
    D_CONTAINER_STATUS_CYCLE            = 13   // a cycle forbids it: the graph
                                               // has one, or the edge would
                                               // close one
};


//==============================================================================
// 2.  THE STATUS TYPE
//==============================================================================


#if D_CFG_CONTAINER_STRICT_STATUS

// 2.1
// dj_container_status_t
//   type: in the strict build, a one-member struct, so that only the checks
// below read it.
typedef struct dj_container_status_strict
{
    enum dj_container_status code;
} dj_container_status_t;

#else

// 2.2
// dj_container_status_t
//   type: what every container function that can fail returns: the enum.
typedef enum dj_container_status dj_container_status_t;

#endif  // D_CFG_CONTAINER_STRICT_STATUS

// 2.3
/**
 * @brief The status that carries _code.
 *
 * @note A container returns its codes through this, so that its sources compile
 *       in the strict build too.
 *
 * @param[in] _code  the code.
 * @return the status.
 */
D_INLINE
dj_container_status_t
d_container_status_of(
    enum dj_container_status _code
)
{
#if D_CFG_CONTAINER_STRICT_STATUS
    dj_container_status_t status = { _code };

    return status;
#else
    return _code;
#endif
}

// 2.4
/**
 * @brief The code a status carries, to compare with one code or to switch on.
 *
 * @param[in] _status  the status.
 * @return the code.
 */
D_INLINE
enum dj_container_status
d_container_code(
    dj_container_status_t _status
)
{
#if D_CFG_CONTAINER_STRICT_STATUS
    return _status.code;
#else
    return _status;
#endif
}


//==============================================================================
// 3.  THE CHECKS
//==============================================================================


// 3.1
/**
 * @brief Whether the call failed: a positive code.
 *
 * @param[in] _status  the status.
 * @return `true` if the code is positive.
 */
D_INLINE
bool
d_container_failed(
    dj_container_status_t _status
)
{
    return (d_container_code(_status) > 0);
}

// 3.2
/**
 * @brief Whether the call succeeded, with or without a note: 0 or a negative
 *        code.
 *
 * @param[in] _status  the status.
 * @return `true` if the code is 0 or negative.
 */
D_INLINE
bool
d_container_ok(
    dj_container_status_t _status
)
{
    return (d_container_code(_status) <= 0);
}

// 3.3
/**
 * @brief Whether a predicate said yes, or a find found: exactly 0.
 *
 * @param[in] _status  the status.
 * @return `true` if the code is D_CONTAINER_STATUS_OK.
 */
D_INLINE
bool
d_container_yes(
    dj_container_status_t _status
)
{
    return (d_container_code(_status) == D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 4.  THE LOG'S ROWS
//==============================================================================


// 4.1    The D_CONTAINER_LOG_CODES
//------------------------------------------------------------------------------
// 4.1.1
// D_CONTAINER_LOG_CODES
//   table: the module "container", a row a code, numbered as the enum
// numbers it (log.h, 2.4). The containers are below the log and never log
// (the log's decision 67): this is only the rows, which include nothing of
// the log's; the log declares and registers the table itself
// (log_codes.h). OK and
// D_CONTAINER_STATUS_NO have no row: a success and an answer are not events.
//   Grades: a note for a success that says more; soft for an empty pop, peek
// or take, an expected miss; rejected for a call refused before it changed
// anything; failed for one that tried and could not.
#define D_CONTAINER_LOG_CODES(X, m)                                            \
    X(m, -4, truncated, QUANTITY_COUNT, NOTE,                                  \
      "{?operation}{operation}: {/}fewer elements were there than asked "      \
      "for; all of them were taken", (operation))                              \
    X(m, -3, clamped, POSITION_RANGE, NOTE,                                    \
      "{?operation}{operation}: {/}a count or an index was brought into "      \
      "range", (operation))                                                    \
    X(m, -2, overwritten, RESOURCE_BUDGET, NOTE,                               \
      "{?operation}{operation}: {/}an element was dropped to make room",       \
      (operation))                                                             \
    X(m, 1, null_argument, ARGUMENT_NULL, REJECTED,                            \
      "{?operation}{operation}: {/}a required pointer is null", (operation))   \
    X(m, 2, invalid_argument, ARGUMENT_INVALID, REJECTED,                      \
      "{?operation}{operation}: {/}an argument is outside its domain",         \
      (operation))                                                             \
    X(m, 3, index_range, POSITION_RANGE, REJECTED,                             \
      "{?operation}{operation}: {/}an index or a range is past the end",       \
      (operation))                                                             \
    X(m, 4, empty, SPAN_EMPTY, SOFT,                                           \
      "{?operation}{operation}: {/}there is no element to give back",          \
      (operation))                                                             \
    X(m, 5, full, RESOURCE_BUDGET, REJECTED,                                   \
      "{?operation}{operation}: {/}there is no room, and the capacity is "     \
      "fixed", (operation))                                                    \
    X(m, 6, no_memory, RESOURCE_MEMORY, FAILED,                                \
      "{?operation}{operation}: {/}an allocation was refused", (operation))    \
    X(m, 7, overflow, QUANTITY_SIZE, REJECTED,                                 \
      "{?operation}{operation}: {/}a size computed from a count does not "     \
      "fit", (operation))                                                      \
    X(m, 8, duplicate, CONSTRAINT_VIOLATED, REJECTED,                          \
      "{?operation}{operation}: {/}the key or alias is already there",         \
      (operation))                                                             \
    X(m, 9, frozen, LIFECYCLE_FROZEN, REJECTED,                                \
      "{?operation}{operation}: {/}the container is frozen", (operation))      \
    X(m, 10, depth, QUANTITY_DEPTH, REJECTED,                                  \
      "{?operation}{operation}: {/}a path or a tree is too deep",              \
      (operation))                                                             \
    X(m, 11, lock, SYNC_BUSY, FAILED,                                          \
      "{?operation}{operation}: {/}a lock could not be taken", (operation))    \
    X(m, 12, io, IO_FAILED, FAILED,                                            \
      "{?operation}{operation}: {/}the file system refused an operation",      \
      (operation))                                                             \
    X(m, 13, cycle, CONSTRAINT_VIOLATED, REJECTED,                             \
      "{?operation}{operation}: {/}a cycle forbids it: the graph has one, "    \
      "or the edge would close one", (operation))

D_EXTERN_C_END

#endif  // DJINTERP_C_CONTAINER_CODES_H
