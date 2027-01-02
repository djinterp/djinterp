/*******************************************************************************
* djinterp [test]                                                   test_event.c
*
*   Implementation of the DTest event module: the observation record and the
* dispatch kernel. Compiled by both languages from this one source.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_event.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.31
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_event.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_common.h"  // d_test_status_or_error
#include "../../../../../inc/djinterp/modules/test/c/test_event_names.h"  // D_TEST_EVENT_NAMES
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OBSERVATION RECORD
//==============================================================================
//   one constructor, and it is the whole of the record's arithmetic. It was
// D_STATIC_INLINE in the header while this module did not exist; the header
// said so and said it would move here when the module was done. It is done.
//
//   The coercion rule (an out-of-range status is stored as `error`) is stated
// in the header at 8.1 and applied through d_test_status_or_error, in
// test_common.h, which every module that stores a status calls.

/*
d_test_event_make
  The status goes through d_test_status_or_error rather than an open-coded
check, so this record and every other DTest module agree about what an
out-of-range status means.
*/
struct dj_test_event
d_test_event_make(
    dj_test_event_id _event,
    int32_t          _status,
    const char*      _message,
    const void*      _context
)
{
    struct dj_test_event event = D_TEST_EVENT_INIT;

    event.event   = _event;
    event.status  = d_test_status_or_error(_status);
    event.message = _message;
    event.context = _context;

    return event;
}


//==============================================================================
// 2.  THE SIGNATURE TABLE
//==============================================================================
//   one row per built-in summand. This is the single place the alphabet's
// shape is written down; d_test_event_kind_name and d_test_event_arity are
// both reads of it, and the static assertions below tie it to the macro half.
//
//   The table is indexed by kind, so the row order is the enumerator order,
// and a renumbering that forgot the table would shift every name. The
// assertions at the end of this section catch that.
//
//   The domain column is gone with the slots it described. `arity` stays
// because the C++ face asserts each tag's std::tuple_size against the
// matching D_TEST_EVENT_ARITY_ macro, and this is the runtime half of that
// same claim: the one pair of mechanisms the payload change did not cost.

// dj_test_event_signature
//   struct: one row of the signature table: a summand's name and its arity.
struct dj_test_event_signature
{
    const char* name;
    int         arity;
};

// D_INTERNAL_TEST_EVENT_ROW
//   macro: one row of dj_internal_event_signatures, from test_event_names.h's
// list, the table the C++ tags read too, so a row's name is its tag's name().
// The list is in kind order; the parity test checks every row against its
// enumerator.
#define D_INTERNAL_TEST_EVENT_ROW(_kind, _name)                               \
    { _name, D_TEST_EVENT_ARITY_##_kind },

static const struct dj_test_event_signature
dj_internal_event_signatures[D_TEST_EVENT_KIND_COUNT] =
{
    D_TEST_EVENT_NAMES(D_INTERNAL_TEST_EVENT_ROW)
};

#undef D_INTERNAL_TEST_EVENT_ROW

D_STATIC_ASSERT(D_TEST_EVENT_CHECK_FAILED + 1 == D_TEST_EVENT_KIND_COUNT,
                "test_event: the alphabet is not dense");
D_STATIC_ASSERT(D_TEST_EVENT_ARITY_STATUS_CHANGE == 3,
                "test_event: status_change's arity has drifted");


//==============================================================================
// 3.  THE ALPHABET
//==============================================================================

/*
d_test_event_kind_name
  A user tag's printable name lives with the user tag. Returning a constant
rather than null keeps every caller's format string total; a caller that
needs the real name asks the face that declared it.
*/
const char*
d_test_event_kind_name(
    enum dj_test_event_kind _kind
)
{
    if (!d_test_event_kind_is_builtin((int32_t)_kind))
    {
        return "custom";
    }

    return dj_internal_event_signatures[(int)_kind].name;
}

/*
d_test_event_arity
  A read of the signature table, which section 2 ties to the macro half.
*/
int
d_test_event_arity(
    enum dj_test_event_kind _kind
)
{
    if (!d_test_event_kind_is_builtin((int32_t)_kind))
    {
        return -1;
    }

    return dj_internal_event_signatures[(int)_kind].arity;
}

/*
d_test_event_kind_is_builtin
  Takes the kind as a payload carries it, int32_t, so a user kind or a
negative one can be asked about without a conversion to the enum first.
*/
int
d_test_event_kind_is_builtin(
    int32_t _kind
)
{
    return ( (_kind >= 0) &&
             (_kind < D_TEST_EVENT_KIND_COUNT) ) ? 1 : 0;
}


//==============================================================================
// 4.  CONSTRUCTION
//==============================================================================
//   one function where there were six plus a validator. A payload is a kind
// and a borrowed pointer, so there is nothing to stamp and nothing to check;
// the receiver knows the shape from the kind. See test_event.h's section 4
// for what that traded away, and its section 3 for where the shapes are
// written down.
//
//   d_test_event_status_change is not here either. It returned one of the
// four argument structs and went with them; the coercion it applied is
// d_test_status_or_error in test_common.h, which d_test_event_make above
// calls rather than open-coding.

/*
d_test_event_payload_make
  Copies the pointer, never what it points at: fire is synchronous, so the
caller's arguments outlive every listener's look at them.
*/
struct dj_test_event_payload
d_test_event_payload_make(
    enum dj_test_event_kind _kind,
    const void*             _context
)
{
    struct dj_test_event_payload payload = { 0, NULL };

    payload.kind    = (int32_t)_kind;
    payload.context = _context;

    return payload;
}


//==============================================================================
// 5.  DISPATCH
//==============================================================================

/*
d_test_dispatch_init
  Sets each member as D_TEST_DISPATCH_INIT spells it, so the two ways of
saying "empty" agree; the parity body compares them.
*/
enum dj_test_dispatch_result
d_test_dispatch_init(
    struct dj_test_dispatch* _dispatch
)
{
    if (_dispatch == NULL)
    {
        return D_TEST_DISPATCH_INVALID;
    }

    _dispatch->listeners  = NULL;
    _dispatch->count      = 0;
    _dispatch->capacity   = 0;
    _dispatch->fired      = 0;
    _dispatch->delivered  = 0;
    _dispatch->rejected   = 0;
    _dispatch->consumed   = 0;
    _dispatch->last_kind  = -1;
    _dispatch->next_order = 0;

    return D_TEST_DISPATCH_OK;
}

/*
d_test_dispatch_bind_listeners
  Rebinding drops the bindings but keeps the totals and the bind counter, so
an order issued before the rebind is never issued again.
*/
enum dj_test_dispatch_result
d_test_dispatch_bind_listeners(
    struct dj_test_dispatch* _dispatch,
    struct dj_test_listener* _storage,
    size_t                   _capacity
)
{
    if ( (_dispatch == NULL) ||
         ( (_storage == NULL) &&
           (_capacity != 0) ) )
    {
        return D_TEST_DISPATCH_INVALID;
    }

    _dispatch->listeners = _storage;
    _dispatch->capacity  = _capacity;
    _dispatch->count     = 0;

    return D_TEST_DISPATCH_OK;
}

/*
d_test_dispatch_on
  Appends only, and issues `order` from the same counter, so ascending index
is bind order; a full table refuses rather than growing borrowed storage.
*/
enum dj_test_dispatch_result
d_test_dispatch_on(
    struct dj_test_dispatch* _dispatch,
    enum dj_test_event_kind  _kind,
    dj_test_listener_fn      _notify,
    void*                    _context
)
{
    if ( (_dispatch == NULL)  ||
         (_notify == NULL)    ||
         ((int32_t)_kind < 0) )
    {
        return D_TEST_DISPATCH_INVALID;
    }

    if (_dispatch->count >= _dispatch->capacity)
    {
        return D_TEST_DISPATCH_FULL;
    }

    struct dj_test_listener* const slot =
        &_dispatch->listeners[_dispatch->count];

    slot->notify  = _notify;
    slot->context = _context;
    slot->kind    = (int32_t)_kind;
    slot->order   = _dispatch->next_order;

    _dispatch->count      += 1;
    _dispatch->next_order += 1;

    return D_TEST_DISPATCH_OK;
}

/*
d_test_dispatch_fire
  Nothing validates the context, and there is no knob that pretends to. An
opaque pointer has no shape to check against the alphabet; the old branch
here compared a payload's slots to a signature table, and both went with the
slots.
  Ascending index is bind order: d_test_dispatch_on only ever appends, and
`order` is issued from the same counter, so the two agree by construction.
The field is carried anyway because a later table that compacts or reorders
would break that agreement silently, and the parity body records both, so
the day it stops holding is a diff.
  The fold: verdicts combine under D_TEST_VERDICT_COMBINE with `consume` as
the left zero, so the first listener to consume halts the rest, and the
accumulator can never return to `pass` afterwards, which is what "left zero"
means and what a plain boolean flag would have got wrong the first time
someone reordered the loop.
  A refused payload counts in `rejected`. That total once counted payloads
the signature check refused, and kept its name and place when the check went,
so for a while nothing could move it; it counts what the table still refuses.
*/
enum dj_test_dispatch_result
d_test_dispatch_fire(
    struct dj_test_dispatch*            _dispatch,
    const struct dj_test_event_payload* _payload
)
{
    if (_dispatch == NULL)
    {
        return D_TEST_DISPATCH_INVALID;
    }

    // a payload the table cannot fire is refused, and counted as refused
    if ( (_payload == NULL) ||
         (_payload->kind < 0) )
    {
        _dispatch->rejected += 1;

        return D_TEST_DISPATCH_INVALID;
    }

    int verdict = (int)D_TEST_VERDICT_PASS;

    for (size_t i = 0; i < _dispatch->count; ++i)
    {
        const struct dj_test_listener* const listener =
            &_dispatch->listeners[i];

        if (listener->kind != _payload->kind)
        {
            continue;
        }

        if (D_TEST_VERDICT_CONSUMED(verdict))
        {
            break;
        }

        verdict = D_TEST_VERDICT_COMBINE(verdict,
                                         listener->notify(listener->context,
                                                          _payload));

        _dispatch->delivered += 1;
    }

    if (D_TEST_VERDICT_CONSUMED(verdict))
    {
        _dispatch->consumed += 1;
    }

    _dispatch->fired     += 1;
    _dispatch->last_kind  = _payload->kind;

    return D_TEST_DISPATCH_OK;
}

/*
d_test_dispatch_count_for
  A scan, since the table is small and unsorted: bind order is its only
order.
*/
size_t
d_test_dispatch_count_for(
    const struct dj_test_dispatch* _dispatch,
    enum dj_test_event_kind        _kind
)
{
    if (_dispatch == NULL)
    {
        return 0;
    }

    size_t count = 0;

    for (size_t i = 0; i < _dispatch->count; ++i)
    {
        if (_dispatch->listeners[i].kind == (int32_t)_kind)
        {
            count += 1;
        }
    }

    return count;
}

/*
d_test_dispatch_result_name
  A parity record carries the name, never the integer.
*/
const char*
d_test_dispatch_result_name(
    enum dj_test_dispatch_result _r
)
{
    switch (_r)
    {
        case D_TEST_DISPATCH_OK:
            return "ok";

        case D_TEST_DISPATCH_FULL:
            return "full";

        case D_TEST_DISPATCH_INVALID:
            return "invalid";

        default:
            break;
    }

    return "unknown";
}

D_EXTERN_C_END
