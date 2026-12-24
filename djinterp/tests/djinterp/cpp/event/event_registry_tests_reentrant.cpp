/*******************************************************************************
* djinterp [event]                            event_registry_tests_reentrant.cpp
*
*   Section III (edits during a dispatch) - a handler that edits the registry
* it runs from. Dispatch folds the word in force when the occurrence began,
* as the C core does: a handler bound during an occurrence joins the next one;
* a handler unbound during it still runs, its state alive; the mask is read
* as each handler is reached, and one unbound before its turn keeps the mask it
* had when it was unbound; a clear leaves the running word whole; a nested
* dispatch folds the word in force when it began; and run() lets an edit made
* in one occurrence reach the next. Each handler reads its own state after its
* edit, so a build with AddressSanitizer reports any handler freed while it
* runs.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_registry_tests_reentrant.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.24
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "event_registry_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

namespace
{
    // what a DEditor does to the registry it runs from
    enum
    {
        D_ER_EDIT_BIND    = 1,
        D_ER_EDIT_UNBIND  = 2,
        D_ER_EDIT_DISABLE = 3,
        D_ER_EDIT_CLEAR   = 4,
        D_ER_EDIT_NESTED  = 5,
        D_ER_EDIT_MASK    = 6
    };

    // the state every editor carries, long enough to live on the heap
    const std::string g_er_tag = "an editor's own state, on the heap";

    // DEditor
    //   fixture: a handler for DEvInt that logs its id, then, while it has
    // edits left, edits the registry it runs from - binds a recorder, unbinds
    // or disables a target, clears, unbinds a target and dispatches again, or
    // flips a target's mask and then unbinds it - and last reads its own
    // state, logging -1 if that state is wrong.
    struct DEditor
    {
        DEventRegistry*   reg;
        std::vector<int>* log;
        int               id;
        int               action;
        DHandlerId*       target;  // what it unbinds or disables; or binds
        int               bind_id;  // the id the recorder it binds logs
        int*              left;     // how many edits it has left
        std::string       tag;

        DVerdict operator()(
            int
        ) const
        {
            log->push_back(id);

            // no edit left: it only logs
            if (*left <= 0)
            {
                return DVerdict::pass;
            }

            --*left;

            switch (action)
            {
                case D_ER_EDIT_BIND:
                    *target = reg->bind<DEvInt>(
                        DUnaryRec{log, bind_id, DVerdict::pass});
                    break;

                case D_ER_EDIT_UNBIND:
                    (void)reg->unbind(*target);
                    break;

                case D_ER_EDIT_DISABLE:
                    (void)reg->disable(*target);
                    break;

                case D_ER_EDIT_CLEAR:
                    reg->clear();
                    break;

                case D_ER_EDIT_NESTED:
                    (void)reg->unbind(*target);
                    (void)reg->dispatch<DEvInt>(0);
                    break;

                case D_ER_EDIT_MASK:
                    if (reg->is_enabled(*target))
                    {
                        (void)reg->disable(*target);
                    }
                    else
                    {
                        (void)reg->enable(*target);
                    }

                    (void)reg->unbind(*target);
                    break;

                default:
                    break;
            }

            // its own state, read after the edit
            if (tag != g_er_tag)
            {
                log->push_back(-1);
            }

            return DVerdict::pass;
        }
    };

    // d_er_editor
    //   function: an editor with one edit left, its state the shared tag.
    DEditor d_er_editor(
        DEventRegistry*   _reg,
        std::vector<int>* _log,
        int               _id,
        int               _action,
        DHandlerId*       _target,
        int*              _left
    )
    {
        DEditor editor;

        editor.reg     = _reg;
        editor.log     = _log;
        editor.id      = _id;
        editor.action  = _action;
        editor.target  = _target;
        editor.bind_id = 9;
        editor.left    = _left;
        editor.tag     = g_er_tag;

        return editor;
    }
}

/*
tests_dispatch_bind_during_waits
  Verifies a handler bound during an occurrence joins the next one.
  Tests the following:
  - the first occurrence runs the two handlers bound before it
  - the handler bound during it runs from the second occurrence on
*/
bool tests_dispatch_bind_during_waits()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       made;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_BIND,
                                       &made,
                                       &left));
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});

    // the first occurrence folds the word in force when it began
    DDispatchResult r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 2u) && ok;
    ok = D_ER_CHECK(reg.contains(made)) && ok;

    // the second runs the handler bound during the first
    log.clear();
    r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2, 9}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 3u) && ok;

    return ok;
}

/*
tests_dispatch_unbind_self
  Verifies a handler may unbind itself while it runs.
  Tests the following:
  - its state is still alive after the unbind, and the rest still run
  - it is gone at once from the queries, and from the next occurrence
*/
bool tests_dispatch_unbind_self()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       self;
    int              left = 1;

    self = reg.bind<DEvInt>(d_er_editor(&reg,
                                        &log,
                                        1,
                                        D_ER_EDIT_UNBIND,
                                        &self,
                                        &left));
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});

    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2}) && ok;
    ok = D_ER_CHECK(!reg.contains(self)) && ok;
    ok = D_ER_CHECK(reg.handler_count() == 1u) && ok;

    log.clear();
    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{2}) && ok;

    return ok;
}

/*
tests_dispatch_unbind_later_still_runs
  Verifies a handler unbound during an occurrence, before its turn, still
  runs in it, as the C core's does.
  Tests the following:
  - the occurrence runs all three handlers, the unbound one included
  - the next occurrence runs without it
*/
bool tests_dispatch_unbind_later_still_runs()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       second;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_UNBIND,
                                       &second,
                                       &left));
    second = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});

    DDispatchResult r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2, 3}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 3u) && ok;
    ok = D_ER_CHECK(!reg.contains(second)) && ok;

    log.clear();
    r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 3}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 2u) && ok;

    return ok;
}

/*
tests_dispatch_disable_later_masked
  Verifies the mask is read as each handler is reached.
  Tests the following:
  - a handler disabled during an occurrence, before its turn, is skipped
  - it stays disabled in the next occurrence
*/
bool tests_dispatch_disable_later_masked()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       second;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_DISABLE,
                                       &second,
                                       &left));
    second = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});

    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 3}) && ok;
    ok = D_ER_CHECK(!reg.is_enabled(second)) && ok;

    log.clear();
    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 3}) && ok;

    return ok;
}

/*
tests_dispatch_disable_then_unbind_masked
  Verifies a handler disabled and then unbound before its turn keeps the mask
  it had when it was unbound, as the C core's zombie does.
  Tests the following:
  - it is passed over, though the occurrence began with it enabled
  - the handler after it still runs, and the count leaves it out
  - it is gone once the occurrence ends
*/
bool tests_dispatch_disable_then_unbind_masked()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       second;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_MASK,
                                       &second,
                                       &left));
    second = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});

    DDispatchResult r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 3}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 2u) && ok;
    ok = D_ER_CHECK(!reg.contains(second)) && ok;

    return ok;
}

/*
tests_dispatch_enable_then_unbind_runs
  Verifies a handler enabled and then unbound before its turn keeps the mask
  it had when it was unbound, the other way round.
  Tests the following:
  - it runs, though the occurrence began with it disabled
  - the next occurrence runs neither it nor anything for it
*/
bool tests_dispatch_enable_then_unbind_runs()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       second;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_MASK,
                                       &second,
                                       &left));
    second = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});
    (void)reg.disable(second);

    DDispatchResult r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2, 3}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 3u) && ok;

    log.clear();
    r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 3}) && ok;
    ok = D_ER_CHECK(r.m_invoked == 2u) && ok;

    return ok;
}

/*
tests_dispatch_clear_during
  Verifies a clear during an occurrence leaves the running word whole.
  Tests the following:
  - the handler that clears, and the one after it, both run
  - the registry is empty at once, and the next occurrence runs nothing
*/
bool tests_dispatch_clear_during()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       none;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_CLEAR,
                                       &none,
                                       &left));
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});

    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 2}) && ok;
    ok = D_ER_CHECK(reg.handler_count() == 0u) && ok;

    log.clear();
    DDispatchResult r = reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log.empty()) && ok;
    ok = D_ER_CHECK(r.m_invoked == 0u) && ok;

    return ok;
}

/*
tests_dispatch_nested_snapshots
  Verifies each dispatch, nested or not, folds the word in force when it
  began.
  Tests the following:
  - a handler unbound before a nested dispatch began is not in it
  - the outer dispatch, which began before the unbind, still runs it
*/
bool tests_dispatch_nested_snapshots()
{
    bool             ok   = true;
    DEventRegistry   reg;
    std::vector<int> log;
    DHandlerId       second;
    int              left = 1;

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_NESTED,
                                       &second,
                                       &left));
    second = reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 3, DVerdict::pass});

    // outer: 1, then nested (1, 3), then the outer's 2 and 3
    (void)reg.dispatch<DEvInt>(0);

    ok = D_ER_CHECK(log == std::vector<int>{1, 1, 3, 2, 3}) && ok;

    return ok;
}

/*
tests_run_bind_reaches_next_occurrence
  Verifies run() folds each occurrence's own word, so an edit made in one
  occurrence reaches the next.
  Tests the following:
  - a handler bound in the first occurrence runs in the second and third
*/
bool tests_run_bind_reaches_next_occurrence()
{
    bool                          ok   = true;
    DEventRegistry                reg;
    std::vector<int>              log;
    DHandlerId                    made;
    int                           left = 1;
    std::vector<std::tuple<int> > trace(3,
                                        std::tuple<int>(0));

    (void)reg.bind<DEvInt>(d_er_editor(&reg,
                                       &log,
                                       1,
                                       D_ER_EDIT_BIND,
                                       &made,
                                       &left));
    (void)reg.bind<DEvInt>(DUnaryRec{&log, 2, DVerdict::pass});

    DRunResult r = reg.run<DEvInt>(trace.begin(),
                                   trace.end());

    ok = D_ER_CHECK(log == std::vector<int>{1, 2, 1, 2, 9, 1, 2, 9}) && ok;
    ok = D_ER_CHECK(r.m_handlers_invoked == 8u) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
