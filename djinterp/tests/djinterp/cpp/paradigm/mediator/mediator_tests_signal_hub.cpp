/*******************************************************************************
* djinterp [paradigm]                              mediator_tests_signal_hub.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_signal_hub.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.10
*                                                            revised: 2027.01.01
*******************************************************************************/
// djinterp [test] : mediator_tests_signal_hub.cpp
//   The named-channel multicast signal hub (section 6): connect (and the
// C++17 string_view overload), connect_typed, disconnect / disconnect_all,
// emit and emit_typed, slot_count / slot_count_for, has_channel, and clear.
// Only the string_view overload test body is dialect-gated.

// std
#include <memory>       // std::make_unique
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "mediator_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../../inc/re_std/cpp/any/any.hpp"  // re_std::any


NS_DJINTERP
NS_TESTING

/*
tests_signal_id_type
  Verifies the DSignalId alias.
  Tests the following:
  - DSignalId is std::string
*/
bool
tests_signal_id_type()
{
    D_STATIC_ASSERT((std::is_same<DSignalId, std::string>::value),
                    "signal_id is std::string");

    return std::is_same<DSignalId, std::string>::value;
}

/*
tests_signal_hub_connect_emit
  Verifies a connected handler fires on its channel with the payload.
  Tests the following:
  - connect registers exactly one slot
  - emit on that channel invokes the handler with the type-erased payload
*/
bool
tests_signal_hub_connect_emit()
{
    DSignalHub hub;
    int        seen = 0;

    hub.connect(DSignalId("chan"),
                [&](const re_std::any& _e)
                {
                    seen = _e.get<int>();
                });

    bool ok = (hub.slot_count() == 1);

    hub.emit("chan",
             re_std::any(42));
    ok = ( (ok) &&
           (seen == 42) );

    return ok;
}

/*
tests_signal_hub_connect_literal
  Verifies connect accepts a bare string literal channel name unambiguously.
  This exercises the const char* overload, without which a literal converts as
  well to const std::string& as to std::string_view from C++17: the module's
  own usage example, hub.connect("name", handler), must compile.
  Tests the following:
  - connect("literal", handler) registers a slot and emit reaches it
*/
bool
tests_signal_hub_connect_literal()
{
    DSignalHub hub;
    int        seen = 0;

    hub.connect("literal",
                [&](const re_std::any& _e)
                {
                    seen = _e.get<int>();
                });

    hub.emit("literal",
             re_std::any(64));

    bool ok = true;

    ok = ( (ok) &&
           (seen == 64) );
    ok = ( (ok) &&
           (hub.slot_count_for("literal") == 1) );

    return ok;
}

/*
tests_signal_hub_multicast
  Verifies every handler on a channel fires.
  Tests the following:
  - two handlers on the same channel both fire on a single emit
*/
bool
tests_signal_hub_multicast()
{
    DSignalHub hub;
    int        a = 0;
    int        b = 0;

    hub.connect(DSignalId("chan"),
                [&](const re_std::any&)
                {
                    ++a;
                });
    hub.connect(DSignalId("chan"),
                [&](const re_std::any&)
                {
                    ++b;
                });

    hub.emit("chan",
             re_std::any(0));

    bool ok = true;

    ok = ( (ok) &&
           (a == 1) );
    ok = ( (ok) &&
           (b == 1) );
    ok = ( (ok) &&
           (hub.slot_count_for("chan") == 2) );

    return ok;
}

/*
tests_signal_hub_channels
  Verifies emit reaches only the addressed channel.
  Tests the following:
  - a handler on "a" does not fire when "b" is emitted
  - slot_count_for is per channel
*/
bool
tests_signal_hub_channels()
{
    DSignalHub hub;
    int        ca = 0;
    int        cb = 0;

    hub.connect(DSignalId("a"),
                [&](const re_std::any&)
                {
                    ++ca;
                });
    hub.connect(DSignalId("b"),
                [&](const re_std::any&)
                {
                    ++cb;
                });

    hub.emit("a",
             re_std::any(0));

    bool ok = true;

    ok = ( (ok) &&
           (ca == 1) );
    ok = ( (ok) &&
           (cb == 0) );
    ok = ( (ok) &&
           (hub.slot_count_for("a") == 1) );
    ok = ( (ok) &&
           (hub.slot_count_for("b") == 1) );
    ok = ( (ok) &&
           (hub.slot_count() == 2) );

    return ok;
}

/*
tests_signal_hub_disconnect
  Verifies disconnect removes exactly the slot for a token.
  Tests the following:
  - the removed handler no longer fires
  - a sibling on the same channel continues to fire
  - slot_count drops by one
*/
bool
tests_signal_hub_disconnect()
{
    DSignalHub hub;
    int        a = 0;
    int        b = 0;

    DSubscriptionId tok = hub.connect(DSignalId("chan"),
                                      [&](const re_std::any&)
                                      {
                                          ++a;
                                      });
    hub.connect(DSignalId("chan"),
                [&](const re_std::any&)
                {
                    ++b;
                });

    hub.disconnect(tok);

    bool ok = (hub.slot_count() == 1);

    hub.emit("chan",
             re_std::any(0));
    ok = ( (ok) &&
           (a == 0) );
    ok = ( (ok) &&
           (b == 1) );

    return ok;
}

/*
tests_signal_hub_disconnect_all
  Verifies disconnect_all clears a whole channel while sparing others.
  Tests the following:
  - every slot on the named channel is removed
  - slots on other channels survive
*/
bool
tests_signal_hub_disconnect_all()
{
    DSignalHub hub;
    int        a = 0;
    int        other = 0;

    hub.connect(DSignalId("chan"),
                [&](const re_std::any&)
                {
                    ++a;
                });
    hub.connect(DSignalId("chan"),
                [&](const re_std::any&)
                {
                    ++a;
                });
    hub.connect(DSignalId("keep"),
                [&](const re_std::any&)
                {
                    ++other;
                });

    hub.disconnect_all("chan");

    bool ok = true;

    ok = ( (ok) &&
           (hub.slot_count_for("chan") == 0) );
    ok = ( (ok) &&
           (hub.slot_count_for("keep") == 1) );

    hub.emit("chan",
             re_std::any(0));
    ok = ( (ok) &&
           (a == 0) );

    hub.emit("keep",
             re_std::any(0));
    ok = ( (ok) &&
           (other == 1) );

    return ok;
}

/*
tests_signal_hub_connect_typed
  Verifies connect_typed extracts the typed event from the any wrapper.
  Tests the following:
  - a typed handler fires with the unwrapped payload for a matching any
  - the same handler is skipped for an any holding a different type
  - a handler connected for the const type hears the type's events too
*/
bool
tests_signal_hub_connect_typed()
{
    DSignalHub hub;
    int        seen = 0;

    hub.connect_typed<ping>("chan",
                            [&](const ping& _e)
                            {
                                seen += _e.m_n;
                            });

    hub.emit("chan",
             re_std::any(ping{ 6 }));  // match
    bool ok = (seen == 6);

    hub.emit("chan",
             re_std::any(pong{ 99 }));  // non-match: skipped
    ok = ( (ok) &&
           (seen == 6) );

    hub.connect_typed<const ping>("held",
                                  [&](const ping& _e)
                                  {
                                      seen += _e.m_n;
                                  });
    hub.emit_typed("held",
                   ping{ 10 });
    ok = ( (ok) &&
           (seen == 16) );

    return ok;
}

/*
tests_signal_hub_emit_typed
  Verifies emit_typed wraps a typed event and delivers it on the channel.
  Tests the following:
  - emit_typed<ping> reaches a plain any handler as a wrapped ping
  - it reaches a connect_typed<ping> handler as an unwrapped ping
*/
bool
tests_signal_hub_emit_typed()
{
    DSignalHub hub;
    bool       raw_holds_ping = false;
    int        typed_seen = 0;

    hub.connect(DSignalId("chan"),
                [&](const re_std::any& _e)
                {
                    raw_holds_ping = _e.holds<ping>();
                });
    hub.connect_typed<ping>("chan",
                            [&](const ping& _e)
                            {
                                typed_seen = _e.m_n;
                            });

    hub.emit_typed<ping>("chan",
                         ping{ 8 });

    bool ok = true;

    ok = ( (ok) &&
           (raw_holds_ping) );
    ok = ( (ok) &&
           (typed_seen == 8) );

    return ok;
}

/*
tests_signal_hub_string_view_connect
  Verifies the C++17 std::string_view connect overload.
  Tests the following:
  - connecting via a string_view channel name and emitting by the equivalent
    std::string reaches the handler
*/
bool
tests_signal_hub_string_view_connect()
{
#if D_MEDIATOR_HAS_STRING_VIEW
    DSignalHub hub;
    int        seen = 0;

    hub.connect(std::string_view("sv_chan"),
                [&](const re_std::any& _e)
                {
                    seen = _e.get<int>();
                });

    hub.emit("sv_chan",
             re_std::any(15));

    bool ok = true;

    ok = ( (ok) &&
           (seen == 15) );
    ok = ( (ok) &&
           (hub.slot_count_for("sv_chan") == 1) );

    return ok;
#else
    return true;
#endif
}

/*
tests_signal_hub_has_channel
  Verifies has_channel reports channel occupancy.
  Tests the following:
  - true for a channel with a connected slot
  - false for an unknown channel
  - false again after the channel's slots are removed
*/
bool
tests_signal_hub_has_channel()
{
    DSignalHub hub;

    DSubscriptionId tok = hub.connect(DSignalId("live"),
                                      [](const re_std::any&)
                                      {});

    bool ok = true;

    ok = ( (ok) &&
           ( hub.has_channel("live")) );
    ok = ( (ok) &&
           (!hub.has_channel("absent")) );

    hub.disconnect(tok);
    ok = ( (ok) &&
           (!hub.has_channel("live")) );

    return ok;
}

/*
tests_signal_hub_clear
  Verifies clear removes every slot on every channel.
  Tests the following:
  - slot_count is zero after clear
  - emit after clear invokes nothing
*/
bool
tests_signal_hub_clear()
{
    DSignalHub hub;
    int        seen = 0;

    hub.connect(DSignalId("a"),
                [&](const re_std::any&)
                {
                    ++seen;
                });
    hub.connect(DSignalId("b"),
                [&](const re_std::any&)
                {
                    ++seen;
                });

    hub.clear();

    bool ok = (hub.slot_count() == 0);

    hub.emit("a",
             re_std::any(0));
    hub.emit("b",
             re_std::any(0));
    ok = ( (ok) &&
           (seen == 0) );

    return ok;
}

/*
tests_signal_hub_own_state
  Verifies a slot keeps its own state from one emit to the next.
  Tests the following:
  - a mutable handler's count goes on, connected plain or typed
  - a typed handler that moves but does not copy may be connected
*/
bool
tests_signal_hub_own_state()
{
    DSignalHub       hub;
    std::vector<int> plain;
    std::vector<int> typed;
    int              owned = 0;

    hub.connect("x",
                [count = 0, &plain](const re_std::any&) mutable
                {
                    plain.push_back(++count);
                });
    hub.connect_typed<int>("x",
                           [count = 0, &typed](const int&) mutable
                           {
                               typed.push_back(++count);
                           });
    hub.connect_typed<int>("x",
                           [held = std::make_unique<int>(3),
                            &owned](const int& _value)
                           {
                               owned += (*held * _value);
                           });

    hub.emit("x",
             re_std::any(1));
    hub.emit("x",
             re_std::any(2));

    bool ok = true;

    ok = ( (ok) &&
           (plain == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (typed == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (owned == 9) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
