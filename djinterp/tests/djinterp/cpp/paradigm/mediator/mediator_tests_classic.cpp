/*******************************************************************************
* djinterp [paradigm]                                 mediator_tests_classic.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_classic.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.10
*                                                            revised: 2026.12.30
*******************************************************************************/
// djinterp [test] : mediator_tests_classic.cpp
//   The classic, virtual-dispatch layer (section 3): DColleagueId, the
// abstract DMediatorBase / DColleagueBase, and the dynamic DConcreteMediator.
// A single concrete colleague fixture records what it receives and exposes the
// protected send()/mediator() accessors so the routing can be observed.

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "mediator_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../../inc/re_std/cpp/any/any.hpp"  // re_std::any


NS_DJINTERP
NS_TESTING

namespace
{
    // test_colleague : a concrete DColleagueBase that logs deliveries and
    // surfaces the protected members for inspection.
    struct test_colleague : DColleagueBase
    {
        std::vector<int> m_received;        // payload of every delivered event
        DColleagueId     m_last_sender = static_cast<DColleagueId>(-1);

        // on_event
        //   method: keeps the sender and the int it was sent.
        void on_event(
            DColleagueId       _sender,
            const re_std::any& _event
        ) override
        {
            m_last_sender = _sender;
            m_received.push_back(_event.get<int>());

            return;
        }

        // do_send
        //   method: drives the protected send() with an int payload.
        void do_send(
            int _value
        )
        {
            this->send(re_std::any(_value));

            return;
        }

        // bound_mediator
        //   method: surfaces the protected mediator() accessor.
        DMediatorBase* bound_mediator() const
        {
            return this->mediator();
        }
    };
}

/*
tests_colleague_id_type
  Verifies the DColleagueId alias.
  Tests the following:
  - DColleagueId is std::size_t
*/
bool
tests_colleague_id_type()
{
    D_STATIC_ASSERT((std::is_same<DColleagueId, std::size_t>::value),
                    "colleague_id is std::size_t");

    return std::is_same<DColleagueId, std::size_t>::value;
}

/*
tests_colleague_base_defaults
  Verifies the default-constructed DColleagueBase state and set_mediator.
  Tests the following:
  - a fresh colleague reports id() == 0 and a null bound mediator
  - set_mediator(m, id) records both the pointer and the id
*/
bool
tests_colleague_base_defaults()
{
    DConcreteMediator med;
    test_colleague    c;

    bool ok = true;

    ok = ( (ok) &&
           (c.id() == 0) );
    ok = ( (ok) &&
           (c.bound_mediator() == nullptr) );

    c.set_mediator(&med,
                   7);
    ok = ( (ok) &&
           (c.id() == 7) );
    ok = ( (ok) &&
           (c.bound_mediator() == &med) );

    return ok;
}

/*
tests_concrete_mediator_add
  Verifies add_colleague id assignment, mediator binding, and the count.
  Tests the following:
  - ids are handed out sequentially from zero
  - each colleague is bound to the registering mediator
  - colleague_count reflects the number added
*/
bool
tests_concrete_mediator_add()
{
    DConcreteMediator med;
    test_colleague    a, b, c;

    DColleagueId ida = med.add_colleague(&a);
    DColleagueId idb = med.add_colleague(&b);
    DColleagueId idc = med.add_colleague(&c);

    bool ok = true;

    ok = ( (ok) &&
           ( (ida == 0)  &&
             (idb == 1)  &&
             (idc == 2) ) );
    ok = ( (ok) &&
           ( (a.id() == 0)  &&
             (b.id() == 1)  &&
             (c.id() == 2) ) );
    ok = ( (ok) &&
           (a.bound_mediator() == &med) );
    ok = ( (ok) &&
           (b.bound_mediator() == &med) );
    ok = ( (ok) &&
           (med.colleague_count() == 3) );

    return ok;
}

/*
tests_concrete_mediator_broadcast
  Verifies receive() broadcasts to every colleague except the sender.
  Tests the following:
  - a colleague's send() routes through the mediator to the others
  - the originating colleague does not receive its own event
  - recipients observe the correct payload and the sender's id
*/
bool
tests_concrete_mediator_broadcast()
{
    DConcreteMediator med;
    test_colleague    a, b, c;

    DColleagueId ida = med.add_colleague(&a);
    med.add_colleague(&b);
    med.add_colleague(&c);

    a.do_send(42);

    bool ok = true;

    ok = ( (ok) &&
           (a.m_received.empty()) );
    ok = ( (ok) &&
           ( (b.m_received.size() == 1) &&
             (b.m_received[0] == 42) ) );
    ok = ( (ok) &&
           ( (c.m_received.size() == 1) &&
             (c.m_received[0] == 42) ) );
    ok = ( (ok) &&
           (b.m_last_sender == ida) );
    ok = ( (ok) &&
           (c.m_last_sender == ida) );

    return ok;
}

/*
tests_concrete_mediator_remove
  Verifies remove_colleague drops a participant and stops its delivery.
  Tests the following:
  - the count decreases after removal
  - a removed colleague no longer receives broadcasts
  - the remaining colleagues still receive
*/
bool
tests_concrete_mediator_remove()
{
    DConcreteMediator med;
    test_colleague    a, b, c;

    med.add_colleague(&a);
    DColleagueId idb = med.add_colleague(&b);
    med.add_colleague(&c);

    med.remove_colleague(idb);

    bool ok = (med.colleague_count() == 2);

    a.do_send(9);
    ok = ( (ok) &&
           (b.m_received.empty()) );
    ok = ( (ok) &&
           ( (c.m_received.size() == 1) &&
             (c.m_received[0] == 9) ) );

    return ok;
}

/*
tests_colleague_send_no_mediator
  Verifies send() is a safe no-op when the colleague is unbound.
  Tests the following:
  - an unbound colleague reports a null mediator
  - send() neither routes anywhere nor throws
*/
bool
tests_colleague_send_no_mediator()
{
    test_colleague solo;

    bool ok = (solo.bound_mediator() == nullptr);

    solo.do_send(123);        // must be a no-op, not a crash
    ok = ( (ok) &&
           (solo.m_received.empty()) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
