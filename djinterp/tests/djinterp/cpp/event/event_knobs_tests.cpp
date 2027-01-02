/*******************************************************************************
* djinterp [event]                                         event_knobs_tests.cpp
*
*   What event's knobs leave out of its C++ face, or refuse there:
* D_CFG_EVENT_HANDLER_ALLOW_VOID, D_CFG_EVENT_USE_CONCEPTS and
* D_CFG_EVENT_TRAIT_DETECTORS. One source, built once as the knobs stand and
* once with each at 0, and in each build the face still binds and fires.
*   A name a knob leaves out is shown to be out by declaring it here: were the
* header to declare it too, the build would stop.
*   In DTest's C face, built at C++20, where event has its concepts.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/event/event_knobs_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <tuple>  // std::tuple
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/cpp/event/event.hpp"          // under test
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP

#if (D_INTERNAL_EVENT_USE_CONCEPTS == 0)
    // the concepts' names, free for a program to take
    struct named_event_type      {};
    struct handler_for           {};
#endif  // D_INTERNAL_EVENT_USE_CONCEPTS == 0

#if ( (D_INTERNAL_EVENT_USE_CONCEPTS == 0) ||                                 \
      (D_INTERNAL_EVENT_TRAIT_DETECTORS == 0) )
    // and those that rest on the detectors
    struct event_table_type      {};
    struct event_dispatcher_type {};
#endif  // !D_INTERNAL_EVENT_USE_CONCEPTS || !D_INTERNAL_EVENT_TRAIT_DETECTORS

#if (D_INTERNAL_EVENT_TRAIT_DETECTORS == 0)
    // the detectors' own
    struct event_table_traits      {};
    struct event_dispatcher_traits {};
#endif  // D_INTERNAL_EVENT_TRAIT_DETECTORS == 0

NS_TESTING

namespace
{
    // the event the suite's handlers take
    D_EVENT(DOnNumber, "knobs.number", int);

    // how many handlers ran
    int calls = 0;

    // DAnswers
    //   struct: a handler that states its verdict.
    struct DAnswers
    {
        DVerdict
        operator()(
            int _value
        ) const
        {
            calls += _value;

            return DVerdict::pass;
        }
    };

    // DSilent
    //   struct: a handler that returns nothing.
    struct DSilent
    {
        void
        operator()(
            int _value
        ) const
        {
            calls += _value;

            return;
        }
    };

    // DCounts
    //   struct: a callable whose result is no verdict.
    struct DCounts
    {
        int
        operator()(
            int _value
        ) const
        {
            return _value;
        }
    };
}

/*
tests_event_knobs_handlers
  D_CFG_EVENT_HANDLER_ALLOW_VOID.
  Tests the following:
  - a handler that states its verdict is one at either setting, and one that
    returns neither a verdict nor nothing is one at neither
  - a handler that returns nothing is one only at 1
  - what is bound is called
*/
static
bool
tests_event_knobs_handlers()
{
    constexpr bool allowed = (D_INTERNAL_EVENT_HANDLER_ALLOW_VOID == 1);

    D_STATIC_ASSERT((handler_traits<DAnswers, DOnNumber>::is_compatible),
                    "a verdict is always taken");
    D_STATIC_ASSERT((!handler_traits<DCounts, DOnNumber>::is_compatible),
                    "a number is never a verdict");
    D_STATIC_ASSERT((handler_traits<DSilent, DOnNumber>::is_compatible ==
                     allowed),
                    "nothing is a pass where the knob says so");
    D_STATIC_ASSERT((handler_traits<DSilent, DOnNumber>::returns_void),
                    "what it returns is told at either setting");

    DEventDispatcher events;

    calls = 0;
    (void)events.bind<DOnNumber>(DAnswers{});
#if (D_INTERNAL_EVENT_HANDLER_ALLOW_VOID == 1)
    (void)events.bind<DOnNumber>(DSilent{});
#endif  // D_INTERNAL_EVENT_HANDLER_ALLOW_VOID == 1
    (void)events.fire<DOnNumber>(3);

    D_TEST_REQUIRE(calls == (allowed ? 6 : 3));

    return true;
}

/*
tests_event_knobs_notation
  D_CFG_EVENT_USE_CONCEPTS and D_CFG_EVENT_TRAIT_DETECTORS.
  Tests the following:
  - at 1, each concept and each detector knows event's own types
  - at 0, their names are the program's (declared at the head of this file)
*/
static
bool
tests_event_knobs_notation()
{
#if (D_INTERNAL_EVENT_USE_CONCEPTS == 1)
    D_STATIC_ASSERT((named_event_type<DOnNumber>),
                    "an event declared with its name");
    D_STATIC_ASSERT((handler_for<DAnswers, DOnNumber>),
                    "a handler that states its verdict");
    D_STATIC_ASSERT((!handler_for<DCounts, DOnNumber>),
                    "a callable that is no handler");
#endif  // D_INTERNAL_EVENT_USE_CONCEPTS == 1
#if (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1)
    D_STATIC_ASSERT((event_table_traits<DEventTable>::is_event_table),
                    "event's own table");
    D_STATIC_ASSERT((event_dispatcher_traits<
                         DEventDispatcher>::is_event_dispatcher),
                    "event's own dispatcher");
#endif  // D_INTERNAL_EVENT_TRAIT_DETECTORS == 1
#if ( (D_INTERNAL_EVENT_USE_CONCEPTS == 1) &&                                 \
      (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1) )
    D_STATIC_ASSERT((event_table_type<DEventTable>),
                    "event's own table, as a concept");
    D_STATIC_ASSERT((event_dispatcher_type<DEventDispatcher>),
                    "event's own dispatcher, as a concept");
#endif  // D_INTERNAL_EVENT_USE_CONCEPTS && D_INTERNAL_EVENT_TRAIT_DETECTORS

    // the queue too works in every build
    DEventDispatcher events;

    calls = 0;
    (void)events.bind<DOnNumber>(DAnswers{});
    events.queue<DOnNumber>(4);
    D_TEST_REQUIRE(calls == 0);
    (void)events.process_all();
    D_TEST_REQUIRE(calls == 4);

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_event_knobs_handlers,
                    "a handler that states no verdict"),
        D_TEST_CASE(tests_event_knobs_notation,
                    "the concepts and the detectors")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "knobs",
          "what each leaves out, or refuses",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "event",
        "event's knobs in C++",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "event knobs",
                              modules,
                              1);
}
