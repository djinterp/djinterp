/*******************************************************************************
* djinterp [test]                                    test_event_tests_dispatch.c
*
* test_event.h's suite, block "dispatch": the listener table over storage the
* caller owns, its bindings, a fire's order and fold, and its totals.
*   The listeners here record each call in a shared log, so a test reads back
* who was called, in what order and with what, rather than inferring it from
* side effects.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_event_tests_dispatch.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_event_tests.h"  // corresponding header

// std
#include <string.h>  // strcmp, memset


// D_INTERNAL_TESTS_DISPATCH_LOG
//   constant: the most calls one test's log holds.
#define D_INTERNAL_TESTS_DISPATCH_LOG 16

// dj_internal_tests_dispatch_log
//   struct: what the listeners saw: each call's listener and kind, and the
// last payload's context.
struct dj_internal_tests_dispatch_log
{
    int         who[D_INTERNAL_TESTS_DISPATCH_LOG];
    int32_t     kind[D_INTERNAL_TESTS_DISPATCH_LOG];
    size_t      calls;
    const void* context;
};

// dj_internal_tests_dispatch_listener
//   struct: one listener's own state: its number, the verdict it returns,
// and the log it writes to.
struct dj_internal_tests_dispatch_listener
{
    int                                    who;
    int                                    verdict;
    struct dj_internal_tests_dispatch_log* log;
};

/*
d_internal_tests_dispatch_note
  The one listener every test binds: it logs its number and the kind, and
returns its own verdict.
*/
static int
d_internal_tests_dispatch_note(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    struct dj_internal_tests_dispatch_listener* const self =
        (struct dj_internal_tests_dispatch_listener*)_context;
    struct dj_internal_tests_dispatch_log* const log = self->log;

    if (log->calls < D_INTERNAL_TESTS_DISPATCH_LOG)
    {
        log->who[log->calls]  = self->who;
        log->kind[log->calls] = _payload->kind;
    }

    log->calls   += 1;
    log->context  = _payload->context;

    return self->verdict;
}

/*
d_internal_tests_dispatch_ready
  An initialised table over `_storage`, and a clean log.
*/
static bool
d_internal_tests_dispatch_ready(
    struct dj_test_dispatch*               _dispatch,
    struct dj_test_listener*               _storage,
    size_t                                 _capacity,
    struct dj_internal_tests_dispatch_log* _log
)
{
    memset(_log, 0, sizeof(*_log));

    return ( (d_test_dispatch_init(_dispatch) == D_TEST_DISPATCH_OK) &&
             (d_test_dispatch_bind_listeners(_dispatch,
                                             _storage,
                                             _capacity) ==
                  D_TEST_DISPATCH_OK) );
}

/*
d_tests_test_event_dispatch_init
  d_test_dispatch_init and D_TEST_DISPATCH_INIT are two spellings of an empty
table, and must agree.
  Tests the following:
  - a table dirtied in every member is emptied, member for member as the
    macro spells it: no storage, no listeners, no totals, last kind -1
  - a NULL table is refused
*/
bool
d_tests_test_event_dispatch_init(void)
{
    const struct dj_test_dispatch empty = D_TEST_DISPATCH_INIT;
    struct dj_test_listener       storage[2];
    struct dj_test_dispatch       dispatch;

    memset(&dispatch, 0x5a, sizeof(dispatch));
    dispatch.listeners = storage;

    D_TEST_REQUIRE(d_test_dispatch_init(&dispatch) == D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(dispatch.listeners == empty.listeners);
    D_TEST_REQUIRE(dispatch.count == empty.count);
    D_TEST_REQUIRE(dispatch.capacity == empty.capacity);
    D_TEST_REQUIRE(dispatch.fired == empty.fired);
    D_TEST_REQUIRE(dispatch.delivered == empty.delivered);
    D_TEST_REQUIRE(dispatch.rejected == empty.rejected);
    D_TEST_REQUIRE(dispatch.consumed == empty.consumed);
    D_TEST_REQUIRE(dispatch.last_kind == empty.last_kind);
    D_TEST_REQUIRE(dispatch.next_order == empty.next_order);

    D_TEST_REQUIRE(empty.listeners == NULL);
    D_TEST_REQUIRE(empty.count == 0u);
    D_TEST_REQUIRE(empty.last_kind == -1);
    D_TEST_REQUIRE(empty.next_order == 0);

    D_TEST_REQUIRE(d_test_dispatch_init(NULL) == D_TEST_DISPATCH_INVALID);

    return true;
}

/*
d_tests_test_event_dispatch_bind
  Storage is the caller's, bound and never grown.
  Tests the following:
  - binding sets the storage and capacity and leaves no listener bound
  - NULL storage with no capacity is allowed; with a capacity it is refused,
    as is a NULL table
  - rebinding drops the bindings but keeps the totals and the bind counter,
    so an order already issued is never issued again
*/
bool
d_tests_test_event_dispatch_bind(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one = { 1, 0, &log };
    struct dj_test_listener                    first[2];
    struct dj_test_listener                    second[3];
    struct dj_test_dispatch                    dispatch;
    struct dj_test_event_payload               payload;

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, first, 2, &log));
    D_TEST_REQUIRE(dispatch.listeners == first);
    D_TEST_REQUIRE(dispatch.capacity == 2u);
    D_TEST_REQUIRE(dispatch.count == 0u);

    D_TEST_REQUIRE(d_test_dispatch_bind_listeners(&dispatch, NULL, 0) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_bind_listeners(&dispatch, NULL, 1) ==
                   D_TEST_DISPATCH_INVALID);
    D_TEST_REQUIRE(d_test_dispatch_bind_listeners(NULL, first, 2) ==
                   D_TEST_DISPATCH_INVALID);

    // two bindings and a fire, then a rebind
    D_TEST_REQUIRE(d_test_dispatch_bind_listeners(&dispatch, first, 2) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_END,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);

    payload = d_test_event_payload_make(D_TEST_EVENT_TEST_START, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(d_test_dispatch_bind_listeners(&dispatch, second, 3) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(dispatch.listeners == second);
    D_TEST_REQUIRE(dispatch.capacity == 3u);
    D_TEST_REQUIRE(dispatch.count == 0u);
    D_TEST_REQUIRE(dispatch.fired == 1u);
    D_TEST_REQUIRE(dispatch.delivered == 1u);
    D_TEST_REQUIRE(dispatch.next_order == 2);

    // the next binding takes the next order, not 0
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(second[0].order == 2);

    return true;
}

/*
d_tests_test_event_dispatch_on
  A binding appends, takes the next order, and is refused when it cannot
fit or makes no sense.
  Tests the following:
  - each binding keeps its listener, context and kind, and takes order 0, 1,
    2 in turn
  - a user kind past the alphabet is allowed
  - a full table returns full and binds nothing
  - a NULL table, a NULL listener and a negative kind are refused
*/
bool
d_tests_test_event_dispatch_on(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one = { 1, 0, &log };
    struct dj_internal_tests_dispatch_listener two = { 2, 0, &log };
    struct dj_test_listener                    storage[3];
    struct dj_test_dispatch                    dispatch;
    const enum dj_test_event_kind              user =
        (enum dj_test_event_kind)(D_TEST_EVENT_KIND_COUNT + 2);

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 3,
                                                   &log));

    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_FAILED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      user,
                                      d_internal_tests_dispatch_note,
                                      &two) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_FAILED,
                                      d_internal_tests_dispatch_note,
                                      NULL) == D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(dispatch.count == 3u);
    D_TEST_REQUIRE(storage[0].notify == d_internal_tests_dispatch_note);
    D_TEST_REQUIRE(storage[0].context == &one);
    D_TEST_REQUIRE(storage[0].kind == D_TEST_EVENT_TEST_FAILED);
    D_TEST_REQUIRE(storage[1].kind == (int32_t)user);
    D_TEST_REQUIRE(storage[2].context == NULL);

    for (int i = 0; i < 3; i++)
    {
        D_TEST_REQUIRE(storage[i].order == i);
    }

    // full
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_PASSED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_FULL);
    D_TEST_REQUIRE(dispatch.count == 3u);
    D_TEST_REQUIRE(dispatch.next_order == 3);

    // refused
    D_TEST_REQUIRE(d_test_dispatch_on(NULL,
                                      D_TEST_EVENT_TEST_PASSED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_INVALID);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      D_TEST_EVENT_TEST_PASSED,
                                      NULL,
                                      &one) == D_TEST_DISPATCH_INVALID);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch,
                                      (enum dj_test_event_kind)-1,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_INVALID);

    return true;
}

/*
d_tests_test_event_dispatch_fire_order
  A fire calls the listeners bound to its kind, in bind order, each with its
own context and the payload as fired.
  Tests the following:
  - three listeners of one kind, bound among others, are called 1, 2, 3
  - the listeners of other kinds are not called
  - each sees the fired kind and the payload's context
  - a kind nothing listens for calls nothing
*/
bool
d_tests_test_event_dispatch_fire_order(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one   = { 1, 0, &log };
    struct dj_internal_tests_dispatch_listener two   = { 2, 0, &log };
    struct dj_internal_tests_dispatch_listener three = { 3, 0, &log };
    struct dj_internal_tests_dispatch_listener other = { 9, 0, &log };
    struct dj_test_listener                    storage[5];
    struct dj_test_dispatch                    dispatch;
    struct dj_test_event_payload               payload;
    int                                        node = 0;

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 5,
                                                   &log));
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_END,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &other) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_END,
                                      d_internal_tests_dispatch_note,
                                      &two) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_MODULE_END,
                                      d_internal_tests_dispatch_note,
                                      &other) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_END,
                                      d_internal_tests_dispatch_note,
                                      &three) == D_TEST_DISPATCH_OK);

    payload = d_test_event_payload_make(D_TEST_EVENT_TEST_END, &node);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(log.calls == 3u);

    for (size_t i = 0; i < 3; i++)
    {
        D_TEST_REQUIRE(log.who[i] == (int)(i + 1));
        D_TEST_REQUIRE(log.kind[i] == D_TEST_EVENT_TEST_END);
    }

    D_TEST_REQUIRE(log.context == &node);

    // nothing listens for session_end
    payload = d_test_event_payload_make(D_TEST_EVENT_SESSION_END, &node);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(log.calls == 3u);

    return true;
}

/*
d_tests_test_event_dispatch_fire_consume
  `consume` is the fold's left zero: the first listener to return it halts
that fire, and the next fire starts from `pass` again.
  Tests the following:
  - listeners 1 (pass), 2 (consume), 3 (pass): 1 and 2 are called, 3 is not
  - the fire counts as consumed
  - a second fire calls 1 and 2 again: a consume does not outlive its fire
*/
bool
d_tests_test_event_dispatch_fire_consume(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one   =
        { 1, D_TEST_VERDICT_PASS, &log };
    struct dj_internal_tests_dispatch_listener two   =
        { 2, D_TEST_VERDICT_CONSUME, &log };
    struct dj_internal_tests_dispatch_listener three =
        { 3, D_TEST_VERDICT_PASS, &log };
    struct dj_test_listener                    storage[3];
    struct dj_test_dispatch                    dispatch;
    struct dj_test_event_payload               payload;

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 3,
                                                   &log));
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_FAILED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_FAILED,
                                      d_internal_tests_dispatch_note,
                                      &two) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_FAILED,
                                      d_internal_tests_dispatch_note,
                                      &three) == D_TEST_DISPATCH_OK);

    payload = d_test_event_payload_make(D_TEST_EVENT_TEST_FAILED, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(log.calls == 2u);
    D_TEST_REQUIRE(log.who[0] == 1);
    D_TEST_REQUIRE(log.who[1] == 2);
    D_TEST_REQUIRE(dispatch.consumed == 1u);
    D_TEST_REQUIRE(dispatch.delivered == 2u);

    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(log.calls == 4u);
    D_TEST_REQUIRE(log.who[2] == 1);
    D_TEST_REQUIRE(log.who[3] == 2);
    D_TEST_REQUIRE(dispatch.consumed == 2u);

    // the law, as the macros state it
    D_TEST_REQUIRE(D_TEST_VERDICT_COMBINE(D_TEST_VERDICT_CONSUME,
                                          D_TEST_VERDICT_PASS) ==
                   D_TEST_VERDICT_CONSUME);
    D_TEST_REQUIRE(D_TEST_VERDICT_COMBINE(D_TEST_VERDICT_PASS,
                                          D_TEST_VERDICT_CONSUME) ==
                   D_TEST_VERDICT_CONSUME);
    D_TEST_REQUIRE(D_TEST_VERDICT_COMBINE(D_TEST_VERDICT_PASS,
                                          D_TEST_VERDICT_PASS) ==
                   D_TEST_VERDICT_PASS);
    D_TEST_REQUIRE(D_TEST_VERDICT_CONSUMED(D_TEST_VERDICT_CONSUME));
    D_TEST_REQUIRE(!D_TEST_VERDICT_CONSUMED(D_TEST_VERDICT_PASS));

    return true;
}

/*
d_tests_test_event_dispatch_fire_totals
  The totals a parity body reads count what each fire did.
  Tests the following:
  - a fire with no listener counts as fired and delivers nothing
  - a fire to two listeners delivers twice
  - the last kind is the last fire's, a user kind's too
  - nothing is consumed when every listener passes
*/
bool
d_tests_test_event_dispatch_fire_totals(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one = { 1, 0, &log };
    struct dj_test_listener                    storage[3];
    struct dj_test_dispatch                    dispatch;
    struct dj_test_event_payload               payload;
    const enum dj_test_event_kind              user =
        (enum dj_test_event_kind)(D_TEST_EVENT_KIND_COUNT + 1);

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 3,
                                                   &log));
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_PASSED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_PASSED,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, user,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);

    // nobody listens
    payload = d_test_event_payload_make(D_TEST_EVENT_SESSION_START, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(dispatch.fired == 1u);
    D_TEST_REQUIRE(dispatch.delivered == 0u);
    D_TEST_REQUIRE(dispatch.last_kind == D_TEST_EVENT_SESSION_START);

    // two listen
    payload = d_test_event_payload_make(D_TEST_EVENT_TEST_PASSED, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(dispatch.fired == 2u);
    D_TEST_REQUIRE(dispatch.delivered == 2u);
    D_TEST_REQUIRE(dispatch.last_kind == D_TEST_EVENT_TEST_PASSED);

    // a user kind
    payload = d_test_event_payload_make(user, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(dispatch.fired == 3u);
    D_TEST_REQUIRE(dispatch.delivered == 3u);
    D_TEST_REQUIRE(dispatch.last_kind == (int32_t)user);
    D_TEST_REQUIRE(dispatch.consumed == 0u);
    D_TEST_REQUIRE(dispatch.rejected == 0u);
    D_TEST_REQUIRE(log.calls == 3u);

    return true;
}

/*
d_tests_test_event_dispatch_fire_invalid
  A fire that cannot be one is refused, calls nobody, and is counted as
refused where there is a table to count it.
  Tests the following:
  - a NULL table is refused
  - a NULL payload and a negative kind are refused, each counted in
    `rejected`, and neither counts as fired or moves the last kind
*/
bool
d_tests_test_event_dispatch_fire_invalid(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one = { 1, 0, &log };
    struct dj_test_listener                    storage[1];
    struct dj_test_dispatch                    dispatch;
    struct dj_test_event_payload               payload;

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 1,
                                                   &log));
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);

    payload = d_test_event_payload_make(D_TEST_EVENT_TEST_START, NULL);
    D_TEST_REQUIRE(d_test_dispatch_fire(NULL, &payload) ==
                   D_TEST_DISPATCH_INVALID);

    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, NULL) ==
                   D_TEST_DISPATCH_INVALID);
    D_TEST_REQUIRE(dispatch.rejected == 1u);

    payload.kind = -1;
    D_TEST_REQUIRE(d_test_dispatch_fire(&dispatch, &payload) ==
                   D_TEST_DISPATCH_INVALID);
    D_TEST_REQUIRE(dispatch.rejected == 2u);

    D_TEST_REQUIRE(dispatch.fired == 0u);
    D_TEST_REQUIRE(dispatch.delivered == 0u);
    D_TEST_REQUIRE(dispatch.last_kind == -1);
    D_TEST_REQUIRE(log.calls == 0u);

    return true;
}

/*
d_tests_test_event_dispatch_count_for
  The listeners bound to a kind, by a scan of the table.
  Tests the following:
  - two of one kind and one of another count 2 and 1
  - a kind nothing listens for counts 0
  - a NULL table counts 0
*/
bool
d_tests_test_event_dispatch_count_for(void)
{
    struct dj_internal_tests_dispatch_log      log;
    struct dj_internal_tests_dispatch_listener one = { 1, 0, &log };
    struct dj_test_listener                    storage[3];
    struct dj_test_dispatch                    dispatch;

    D_TEST_REQUIRE(d_internal_tests_dispatch_ready(&dispatch, storage, 3,
                                                   &log));
    D_TEST_REQUIRE(d_test_dispatch_count_for(&dispatch,
                                             D_TEST_EVENT_TEST_START) == 0u);

    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_END,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);
    D_TEST_REQUIRE(d_test_dispatch_on(&dispatch, D_TEST_EVENT_TEST_START,
                                      d_internal_tests_dispatch_note,
                                      &one) == D_TEST_DISPATCH_OK);

    D_TEST_REQUIRE(d_test_dispatch_count_for(&dispatch,
                                             D_TEST_EVENT_TEST_START) == 2u);
    D_TEST_REQUIRE(d_test_dispatch_count_for(&dispatch,
                                             D_TEST_EVENT_TEST_END) == 1u);
    D_TEST_REQUIRE(d_test_dispatch_count_for(&dispatch,
                                             D_TEST_EVENT_CHECK_FAILED) == 0u);
    D_TEST_REQUIRE(d_test_dispatch_count_for(NULL,
                                             D_TEST_EVENT_TEST_START) == 0u);

    return true;
}

/*
d_tests_test_event_dispatch_result_names
  A parity record carries a result's name, never its number.
  Tests the following:
  - ok, full and invalid have their names
  - D_TEST_DISPATCH_RESULT_COUNT and -1 are "unknown"
*/
bool
d_tests_test_event_dispatch_result_names(void)
{
    D_TEST_REQUIRE(strcmp(d_test_dispatch_result_name(D_TEST_DISPATCH_OK),
                          "ok") == 0);
    D_TEST_REQUIRE(strcmp(d_test_dispatch_result_name(D_TEST_DISPATCH_FULL),
                          "full") == 0);
    D_TEST_REQUIRE(strcmp(d_test_dispatch_result_name(
                              D_TEST_DISPATCH_INVALID),
                          "invalid") == 0);
    D_TEST_REQUIRE(strcmp(d_test_dispatch_result_name(
                              (enum dj_test_dispatch_result)
                                  D_TEST_DISPATCH_RESULT_COUNT),
                          "unknown") == 0);
    D_TEST_REQUIRE(strcmp(d_test_dispatch_result_name(
                              (enum dj_test_dispatch_result)-1),
                          "unknown") == 0);

    return true;
}
