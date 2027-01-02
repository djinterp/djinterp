/*******************************************************************************
* djinterp [test]                                               test_builder.hpp
*
* DTestBuilder, the fluent and functional builder over a DTestTree.
*   test_tree.hpp is the storage and test_object.hpp the node; this header is
* where tests are written: one object that can be chained, which grows a
* rank-checked forest of test objects, binds each leaf's deferred work into a
* DTestCallableTable, and then walks the forest to evaluate it.
*
*   One object, many idioms. Every method that changes the builder returns
* `DTestBuilder&`, so the one surface serves three ways of writing with no API
* apart. Procedural: statements in sequence, each standing alone. Functional:
* one chained expression, with the scoped forms (module and block taking a
* `void(DTestBuilder&)` body) for clean nesting, and add_if, assert_all and
* assert_any driven by predicates. Hybrid: the two mixed freely (HOW TO USE
* below has each).
*
*   A test is a thunk. A leaf passes or fails by the value of a deferred
* `() -> bool` thunk held in the callable table; the node stores only its id.
* assert_, test_fn, assert_all and assert_any compose thunks with boolean
* algebra (a short-circuit and over joined clauses, an or for any), as
* functional/predicate.hpp's combinators do. A leaf with no clause bound stays
* `pending`: a test not yet written, never a failure. test(), module() and
* block() add named nodes evaluated later, at run(); check() and expect() add
* anonymous leaves evaluated at once, folding how they went into the same tree
* (and so the same counts) without a name or a callable row.
*
*   Rank safety. The builder seeds the tree's kind set with three default
* kinds, module above block above test by rank, test a leaf, so DTestTree's
* rank-checked append_child forbids nonsense (a module inside a test) by its
* structure. A caller may register kinds of their own before building, to
* extend the vocabulary.
*
*   Events, the lifecycle's and a user's. The builder owns a DEventDispatcher
* (cpp/event). run() fires test_event.hpp's lifecycle events as it walks: one
* DOnSessionStart, a DOnModuleStart for each interior node, for each leaf the
* whole DOnTestStart, DOnStatusChange, DOnTestPassed (or Failed, Skipped or
* Error) and DOnTestEnd, and a DOnSessionEnd carrying the counts passed and
* failed. Subscribe with on_passed, on_failed, on_skipped and on_error, which
* chain; with the general on<Event>(handler); or with events().bind<Event>()
* to get the DHandlerId back. Fire events of your own (tagged with a value,
* say) in the middle of a chain with fire<Event>(payload...). Handlers are
* plain callables returning void (always a pass) or `verdict`
* (verdict::consume stops the rest of that event's word); a handler that
* throws is caught and reported again as DOnListenerThrew instead of ending
* the run.
*
*   What it does not own: the walk by structure, pairing entry to a subtree
* with leaving it. run() walks the forest flat, in pre-order, so it fires
* DOnModuleStart on entry but leaves the matching DOnModuleEnd to a driver
* that walks by structure; hand it tree() and events() to fire the leaving
* events. Swapping the flat walk for that one is a local change behind the
* same events.
*
*   C++17 or later, as nary_tree.hpp, which this header reaches, is; below it
* this header is empty. Its own needs are C++11's: lambdas, std::function
* through test_callable.hpp, and perfect forwarding.
*
* HOW TO USE
* ----------
*     DTestBuilder<> suite;
*
*     suite.test_module("foo");
*     suite.test_block("flat props");
*     suite.test("is mutable").assert_(cond);
*
*     make_suite()
*         .module("foo", [](DTestBuilder<>& m)
*         {
*             m.block("flat props", [](DTestBuilder<>& b)
*             {
*                 b.test("is mutable").assert_(cond);
*             });
*         })
*         .run();
*
*     suite.test_module("foo")
*          .test_block("")
*              .test("is flat, static, mutable")
*                  .assert_(cond)
*                  .test_fn(&test_flat_static_mutable)
*          .add_if(want_extra, [](DTestBuilder<>& s)
*          {
*              s.test_block("extra");
*          })
*          .run();
*
*   Grow a forest with the chained methods, binding each leaf's work, then run
* it; every method that changes the builder returns it. The three uses above
* are the procedural, the functional and the hybrid.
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_builder.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DEFAULT KINDS
    -----------------
    1.  k_kind_module
        k_kind_block
        k_kind_test
    2.  default_kinds
2.  A RUN'S SUMMARY
    ---------------
    1.  DTestSummary
3.  DETECTING A CALLABLE
    --------------------
    1.  is_nullary_bool_callable
4.  THE BUILDER
    -----------
    1.  DTestBuilder
5.  FACTORIES
    ---------
    1.  make_suite
*/

#ifndef DJINTERP_TEST_BUILDER_HPP
#define DJINTERP_TEST_BUILDER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but
// cpp/container/tree/nary/nary_tree.hpp, which it reaches, needs C++17. Every
// level compiles first; a port down waits until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <string>       // std::string
#include <type_traits>  // std::false_type
#include <utility>      // std::declval, std::forward
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                // framework root
#include "./test_exception.hpp"                     // internal::caught_what
#include "../../../cpp/meta/type_utility.hpp"       // void_t
#include "../../../cpp/event/event_dispatcher.hpp"  // DEventDispatcher
#include "./test_common.hpp"                        // DTestTypeId
#include "./test_object.hpp"                        // DBasicTest
#include "./test_kind.hpp"                          // DTestKind
#include "./test_callable.hpp"                      // DTestCallableTable
#include "./test_event.hpp"                         // the lifecycle tags
#include "./test_tree.hpp"                          // DTestTree


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE DEFAULT KINDS
//==============================================================================
//   the builder's default vocabulary of classifications: three kinds whose
// ranks fall from module to block to test, with test the only leaf. As
// DTestTree's append_child keeps rank monotonic (a child's rank is at most its
// parent's) and refuses children under a leaf, seeding these into the tree's
// kind set enforces the nesting module, block, test by structure, not by
// convention. The ids take a small reserved range; a user's kinds should live
// elsewhere.

// 1.1    k_kind_module, k_kind_block and k_kind_test
//------------------------------------------------------------------------------
// k_kind_module
//   constant: the id of the default module kind (interior, the top rank).
D_STATIC D_CONSTEXPR DTestTypeId k_kind_module =
    static_cast<DTestTypeId>(1000);

// k_kind_block
//   constant: the id of the default block kind (interior, the middle rank).
D_STATIC D_CONSTEXPR DTestTypeId k_kind_block =
    static_cast<DTestTypeId>(1001);

// k_kind_test
//   constant: the id of the default test kind (a leaf, the low rank).
D_STATIC D_CONSTEXPR DTestTypeId k_kind_test =
    static_cast<DTestTypeId>(1002);

// 1.2    default_kinds
//------------------------------------------------------------------------------
/**
 * @brief Gives the three kinds the builder installs by default.
 *
 * @warning Allocates.
 *
 * @return module (rank 30), block (20) and test (10, the only leaf).
 */
D_INLINE
std::vector<DTestKind>
default_kinds()
{
    std::vector<DTestKind> kinds;

    kinds.push_back(make_test_kind(k_kind_module,
                                   "module",
                                   30,
                                   false));
    kinds.push_back(make_test_kind(k_kind_block,
                                   "block",
                                   20,
                                   false));
    kinds.push_back(make_test_kind(k_kind_test,
                                   "test",
                                   10,
                                   true));

    return kinds;
}


//==============================================================================
// 2.  A RUN'S SUMMARY
//==============================================================================

// 2.1    DTestSummary
//------------------------------------------------------------------------------
// DTestSummary
//   struct: the counts run() gives. The counts by structure (modules, blocks)
// come from what the builder added; the counts by status come from the
// evaluated forest. `pending` counts leaves alone: the interior nodes, which
// always stay pending, are taken away, so it counts exactly the tests not yet
// written.
struct DTestSummary
{
    /**
     * @brief Makes a summary with every count at zero.
     */
    D_CONSTEXPR
    DTestSummary() D_NOEXCEPT
        : modules(0),
          blocks(0),
          tests(0),
          inline_checks(0),
          passed(0),
          failed(0),
          skipped(0),
          errored(0),
          pending(0)
    {}

    /**
     * @brief Says whether the run passed.
     *
     * @return `true` when nothing failed, is in error, or was left pending.
     */
    D_CONSTEXPR
    bool all_passed() const D_NOEXCEPT
    {
        return ( (failed  == 0)  &&
                 (errored == 0)  &&
                 (pending == 0) );
    }

    /**
     * @brief Says whether any leaf failed.
     *
     * @return `true` when a leaf failed or is in error.
     */
    D_CONSTEXPR
    bool any_failed() const D_NOEXCEPT
    {
        return ( (failed > 0) ||
                 (errored > 0) );
    }

    std::size_t modules;        // modules added
    std::size_t blocks;         // blocks added
    std::size_t tests;          // named tests added
    std::size_t inline_checks;  // anonymous checks added

    std::size_t passed;   // leaves passed
    std::size_t failed;   // leaves failed
    std::size_t skipped;  // leaves skipped
    std::size_t errored;  // leaves in error
    std::size_t pending;  // leaves not yet written
};


//==============================================================================
// 3.  DETECTING A CALLABLE
//==============================================================================

// 3.1    is_nullary_bool_callable
//------------------------------------------------------------------------------
NS_INTERNAL

    // is_nullary_bool_callable
    //   trait: true when Fn can be called with no arguments and its result
    // converts to bool in context. It tells a deferred predicate (a lambda or
    // a `bool(*)()`) from a plain boolean value, so the builder wraps each
    // into a thunk the right way. The primary template is false.
    template<typename Fn,
             typename = void>
    struct is_nullary_bool_callable : std::false_type
    {};

    // is_nullary_bool_callable specialization (the call is well-formed)
    //   trait: true when `Fn()` is well-formed and converts to bool.
    template<typename Fn>
    struct is_nullary_bool_callable<
        Fn,
        void_t<decltype(static_cast<bool>(std::declval<Fn&>()()))>>
        : std::true_type
    {};

NS_END  // internal


//==============================================================================
// 4.  THE BUILDER
//==============================================================================

// 4.1    DTestBuilder
//------------------------------------------------------------------------------
// DTestBuilder
//   class: the fluent and functional surface for writing tests over a
// DTestTree. It holds the tree, the callable table its leaves bind into, a
// cursor over the structure (the module, block and test open now), and a
// little bookkeeping; every method that changes it returns `*this` to chain.
// The banner has the procedural, functional and hybrid idioms this one
// surface serves.
//
//   Tree is the test container behind it, DTestTree<DBasicTest> by default.
// Its value_type must be DBasicTest, as the builder writes names through
// DTestMetadata and status through DBasicTest's protocol; the tree's backing
// and its rank flag are free to vary.
//
//     DTestBuilder<> suite;
//
//     suite.test_module("foo").test_block("props")
//          .test("is mutable").assert_([]{ return true; });
//
//     const DTestSummary s = suite.run();
template<typename Tree = DTestTree<DBasicTest> >
class DTestBuilder
{
    D_STATIC_ASSERT((std::is_same<typename Tree::value_type,
                                  DBasicTest>::value),
                    "`DTestBuilder` v1 authors DBasicTest nodes; "
                    "`Tree::value_type` must be DBasicTest.");

public:
    using tree_type  = Tree;
    using value_type = DBasicTest;
    using node_type  = typename Tree::node_type;
    using size_type  = std::size_t;
    using thunk_type = DTestCallableTable::thunk_type;
    // a scoped body: the lambda module() and block() hand this builder to, so
    // structure can be defined by a higher-order function
    using body_type  = std::function<void(DTestBuilder&)>;

    // 4.1.1
    // Construction

    /**
     * @brief Makes a builder with the default module, block and test kinds,
     *        so the rank-checked build surface enforces the nesting, and with
     *        nothing open.
     *
     * @warning Allocates.
     */
    DTestBuilder()
        : m_tree(default_kinds()),
          m_callables(),
          m_events(),
          m_module(nullptr),
          m_block(nullptr),
          m_test(nullptr),
          m_modules(0),
          m_blocks(0),
          m_tests(0),
          m_inline(0)
    {}

    /**
     * @brief Makes a builder over a tree already built, which keeps the kinds
     *        it has; the default kinds are not installed, so a caller giving
     *        a tree owns its vocabulary.
     *
     * @param[in] _tree  the tree; moved in.
     */
    explicit
    DTestBuilder(
        tree_type _tree
    )
        : m_tree(static_cast<tree_type&&>(_tree)),
          m_callables(),
          m_events(),
          m_module(nullptr),
          m_block(nullptr),
          m_test(nullptr),
          m_modules(0),
          m_blocks(0),
          m_tests(0),
          m_inline(0)
    {}

    // 4.1.2
    // Structure, flat and chained

    /**
     * @brief Opens a module: an interior node of the top rank under the tree's
     *        conjunctive root.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @return this.
     * @post Nothing below a module is open, so the test_block()s after it nest
     *       under it.
     */
    DTestBuilder& test_module(
        const char* _name
    )
    {
        node_type* node = m_tree.add_root(m_make_node(k_kind_module,
                                                      _name));

        // the tree took it
        if (node != nullptr)
        {
            m_module = node;
            m_block  = nullptr;
            m_test   = nullptr;
            ++m_modules;
        }

        return *this;
    }

    /**
     * @brief Opens a block under the module open now, or, with no module
     *        open, as a top-level root.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @return this.
     * @post No test is open.
     */
    DTestBuilder& test_block(
        const char* _name
    )
    {
        node_type* node = m_attach(m_module,
                                   m_make_node(k_kind_block,
                                               _name));

        // the tree took it
        if (node != nullptr)
        {
            m_block = node;
            m_test  = nullptr;
            ++m_blocks;
        }

        return *this;
    }

    /**
     * @brief Opens a leaf test under the nearest scope open: the block, else
     *        the module, else as a top-level root.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @return this.
     * @post The test is open, with no clause bound: `pending` until an assert_
     *       or a test_fn gives it work.
     */
    DTestBuilder& test(
        const char* _name
    )
    {
        node_type* parent = (m_block != nullptr) ? m_block : m_module;
        node_type* node   = m_attach(parent,
                                     m_make_node(k_kind_test,
                                                 _name));

        // the tree took it
        if (node != nullptr)
        {
            m_test = node;
            ++m_tests;
        }

        return *this;
    }

    // 4.1.3
    // Structure, scoped and functional

    /**
     * @brief Opens a module, runs `_body` on this builder to define its
     *        contents, then puts back the cursor as it was before.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @param[in] _body  the body; an empty one only opens the module.
     * @return this.
     * @post The cursor is as before the call, so the scoped form stands alone
     *       and siblings compose cleanly.
     */
    DTestBuilder& module(
        const char* _name,
        body_type   _body
    )
    {
        return m_scoped(_name,
                        static_cast<body_type&&>(_body),
                        k_kind_module);
    }

    /**
     * @brief Opens a block, runs `_body` on this builder to define its
     *        contents, then puts back the cursor as it was before.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @param[in] _body  the body; an empty one only opens the block.
     * @return this.
     * @post The cursor is as before the call.
     */
    DTestBuilder& block(
        const char* _name,
        body_type   _body
    )
    {
        return m_scoped(_name,
                        static_cast<body_type&&>(_body),
                        k_kind_block);
    }

    // 4.1.4
    // Assertions, joined into the test open now

    /**
     * @brief Joins a clause to the test open now with a short-circuit and.
     *
     * @warning Allocates.
     *
     * @param[in] _cond  a deferred predicate (a lambda or a `bool(*)()`,
     *                   called at run()) or a plain boolean value (taken
     *                   now); the builder tells them apart.
     * @return this; with no test open, it does nothing.
     *
     * The trailing underscore is on purpose: a member named `assert` cannot be
     * used, as <cassert> may define `assert` as a function-like macro that
     * would rewrite the call.
     */
    template<typename Cond>
    DTestBuilder& assert_(
        Cond&& _cond
    )
    {
        return m_bind_clause(m_make_thunk(std::forward<Cond>(_cond)));
    }

    /**
     * @brief Joins a test function to the test open now: assert_'s mechanism,
     *        named for binding a standalone `bool()` routine
     *        (`&test_flat_static_mutable`, say).
     *
     * @warning Allocates.
     *
     * @param[in] _fn  the function.
     * @return this.
     */
    template<typename Fn>
    DTestBuilder& test_fn(
        Fn&& _fn
    )
    {
        return m_bind_clause(m_make_thunk(std::forward<Fn>(_fn)));
    }

    /**
     * @brief Joins the and of every clause given to the test open now: the
     *        test passes only when all of them do, as
     *        functional/predicate.hpp's all_of.
     *
     * @warning Allocates.
     *
     * @param[in] _conds  the clauses, each a predicate or a value.
     * @return this.
     */
    template<typename... Conds>
    DTestBuilder& assert_all(
        Conds&&... _conds
    )
    {
        std::vector<thunk_type> clauses =
            { m_make_thunk(std::forward<Conds>(_conds))... };

        thunk_type all =
            [clauses]() -> bool
            {
                // the first clause that fails decides
                for (std::size_t i = 0; i < clauses.size(); ++i)
                {
                    if (!clauses[i]())
                    {
                        return false;
                    }
                }

                return true;
            };

        return m_bind_clause(static_cast<thunk_type&&>(all));
    }

    /**
     * @brief Joins the or of every clause given to the test open now: the
     *        clause passes when any of them does, as
     *        functional/predicate.hpp's any_of.
     *
     * @warning Allocates.
     *
     * @param[in] _conds  the clauses, each a predicate or a value.
     * @return this.
     */
    template<typename... Conds>
    DTestBuilder& assert_any(
        Conds&&... _conds
    )
    {
        std::vector<thunk_type> clauses =
            { m_make_thunk(std::forward<Conds>(_conds))... };

        thunk_type any =
            [clauses]() -> bool
            {
                // the first clause that passes decides
                for (std::size_t i = 0; i < clauses.size(); ++i)
                {
                    if (clauses[i]())
                    {
                        return true;
                    }
                }

                return false;
            };

        return m_bind_clause(static_cast<thunk_type&&>(any));
    }

    // 4.1.5
    // The test open now

    /**
     * @brief Marks the test open now skipped, on purpose: run() will not
     *        evaluate it.
     *
     * @return this; with no test open, it does nothing.
     */
    DTestBuilder& skip()
    {
        // a test to skip
        if (m_test != nullptr)
        {
            m_test->data().skip();
        }

        return *this;
    }

    /**
     * @brief Writes a key and value onto the metadata of the test open now (a
     *        category, an owner, a ticket).
     *
     * @warning Allocates.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     * @return this; with no test open, it does nothing.
     */
    DTestBuilder& tag(
        const char* _key,
        const char* _value
    )
    {
        // a test to tag
        if (m_test != nullptr)
        {
            m_test->data().metadata().set(_key,
                                          _value);
        }

        return *this;
    }

    // 4.1.6
    // Anonymous tests, evaluated at once

    /**
     * @brief Adds an anonymous leaf under the nearest scope open and evaluates
     *        it now from `_cond`.
     *
     * @warning Allocates.
     *
     * @param[in] _cond  a predicate, called now, or a plain boolean value.
     * @return this.
     * @post Its result counts in the tree, but it has no name and no callable
     *       row, and it is not the test open now.
     */
    template<typename Cond>
    DTestBuilder& check(
        Cond&& _cond
    )
    {
        return m_inline_eval("(check)",
                             m_make_thunk(std::forward<Cond>(_cond)));
    }

    /**
     * @brief check(), with the outcome recorded under `_name`, to read better
     *        in the forest.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name.
     * @param[in] _cond  a predicate, called now, or a plain boolean value.
     * @return this.
     */
    template<typename Cond>
    DTestBuilder& expect(
        const char* _name,
        Cond&&      _cond
    )
    {
        return m_inline_eval(_name,
                             m_make_thunk(std::forward<Cond>(_cond)));
    }

    // 4.1.7
    // Composing structure

    /**
     * @brief Runs `_body` on this builder: the way to splice a reusable
     *        writing function into a chain.
     *
     * @param[in] _body  the body; an empty one does nothing.
     * @return this.
     * @post The cursor is not saved or put back: `_body` sees the live cursor
     *       and leaves it as it likes.
     */
    DTestBuilder& add(
        body_type _body
    )
    {
        // a body to run
        if (_body)
        {
            _body(*this);
        }

        return *this;
    }

    /**
     * @brief Runs `_body` on this builder only when `_cond` holds: structure
     *        chosen by a predicate, the functional spelling of "include these
     *        tests when X".
     *
     * @param[in] _cond  a predicate, called now, or a plain boolean value.
     * @param[in] _body  the body.
     * @return this.
     */
    template<typename Cond>
    DTestBuilder& add_if(
        Cond&&    _cond,
        body_type _body
    )
    {
        // the condition, through the assertions' wrapper, so a value and a
        // predicate both work
        if ( (m_make_thunk(std::forward<Cond>(_cond))()) &&
             (_body) )
        {
            _body(*this);
        }

        return *this;
    }

    // 4.1.8
    // Events: subscribing

    /**
     * @brief Gives the dispatcher, for full control: bind() giving a
     *        DHandlerId, unbind, enable and disable, queue and process for
     *        later delivery, merge, and the staging compile().
     *
     * @return the dispatcher.
     */
    DEventDispatcher& events() D_NOEXCEPT
    {
        return m_events;
    }

    /**
     * @brief Gives the dispatcher, read-only.
     *
     * @return the dispatcher.
     */
    const DEventDispatcher& events() const D_NOEXCEPT
    {
        return m_events;
    }

    /**
     * @brief Subscribes `_handler` to Event: the chained spelling, to
     *        subscribe and forget.
     *
     * @warning Allocates.
     *
     * @param[in] _handler  a callable taking Event's payload and returning
     *                      void (always a pass) or `verdict`, which the
     *                      dispatcher's bind() checks.
     * @return this; events().bind<Event>() gives the DHandlerId instead.
     */
    template<typename Event,
             typename Callable>
    DTestBuilder& on(
        Callable&& _handler
    )
    {
        m_events.bind<Event>(std::forward<Callable>(_handler));

        return *this;
    }

    /**
     * @brief Binds `_handler` to DOnTestPassed: it runs once for each leaf
     *        that passes, given the leaf.
     *
     * @warning Allocates.
     *
     * @param[in] _handler  the handler, taking a `const DBasicTest*`.
     * @return this.
     */
    template<typename Callable>
    DTestBuilder& on_passed(
        Callable&& _handler
    )
    {
        m_events.bind<DOnTestPassed>(
            std::forward<Callable>(_handler));

        return *this;
    }

    /**
     * @brief Binds `_handler` to DOnTestFailed: it runs once for each leaf
     *        that fails, given the leaf; the right way to do something when a
     *        test fails.
     *
     * @warning Allocates.
     *
     * @param[in] _handler  the handler, taking a `const DBasicTest*`.
     * @return this.
     */
    template<typename Callable>
    DTestBuilder& on_failed(
        Callable&& _handler
    )
    {
        m_events.bind<DOnTestFailed>(
            std::forward<Callable>(_handler));

        return *this;
    }

    /**
     * @brief Binds `_handler` to DOnTestSkipped: it runs once for each leaf
     *        skipped, given the leaf.
     *
     * @warning Allocates.
     *
     * @param[in] _handler  the handler, taking a `const DBasicTest*`.
     * @return this.
     */
    template<typename Callable>
    DTestBuilder& on_skipped(
        Callable&& _handler
    )
    {
        m_events.bind<DOnTestSkipped>(
            std::forward<Callable>(_handler));

        return *this;
    }

    /**
     * @brief Binds `_handler` to DOnTestError: it runs once for each leaf in
     *        error, given the leaf and the diagnostic.
     *
     * @warning Allocates.
     *
     * @param[in] _handler  the handler, taking a `const DBasicTest*` and a
     *                      `const char*`.
     * @return this.
     */
    template<typename Callable>
    DTestBuilder& on_error(
        Callable&& _handler
    )
    {
        m_events.bind<DOnTestError>(
            std::forward<Callable>(_handler));

        return *this;
    }

    // 4.1.9
    // Events: firing

    /**
     * @brief Dispatches Event at once, so an event of your own (tagged with a
     *        value, say) can be fired in the middle of a chain.
     *
     * @param[in] _args  the payload; forwarded.
     * @return this; the DDispatchResult (a count and a verdict) is dropped,
     *         and events().fire<Event>(...) gives it.
     *
     * run() fires the lifecycle events itself; this is for your own.
     */
    template<typename Event,
             typename... Args>
    DTestBuilder& fire(
        Args&&... _args
    )
    {
        m_events.fire<Event>(std::forward<Args>(_args)...);

        return *this;
    }

    // 4.1.10
    // Combinators over the tree

    /**
     * @brief Applies `_fn` to every node in the forest, in walk order.
     *
     * @param[in] _fn  a visitor taking a `value_type&`; it may change the node.
     * @return this.
     */
    template<typename Fn>
    DTestBuilder& each(
        Fn _fn
    )
    {
        // every node
        for (auto it = m_tree.begin(); it != m_tree.end(); ++it)
        {
            _fn(*it);
        }

        return *this;
    }

    /**
     * @brief Counts the nodes `_pred` holds for.
     *
     * @param[in] _pred  the predicate, taking a node.
     * @return the count.
     */
    template<typename Pred>
    size_type count_if(
        Pred _pred
    ) const
    {
        size_type n = 0;

        // every node, counted when the predicate holds
        for (auto it = m_tree.begin(); it != m_tree.end(); ++it)
        {
            if (_pred(*it))
            {
                ++n;
            }
        }

        return n;
    }

    /**
     * @brief Folds `_fn` from the left over every node, carrying an
     *        accumulator from `_init`: the tree's form of
     *        functional/reduce.hpp's fold_left.
     *
     * @param[in] _init  the accumulator's start.
     * @param[in] _fn    takes the accumulator and a node, and gives the next
     *                   accumulator.
     * @return the accumulator at the end.
     */
    template<typename Acc,
             typename Fn>
    Acc fold(
        Acc _init,
        Fn  _fn
    ) const
    {
        // every node, in walk order
        for (auto it = m_tree.begin(); it != m_tree.end(); ++it)
        {
            _init = _fn(_init,
                        *it);
        }

        return _init;
    }

    // 4.1.11
    // Running

    /**
     * @brief Walks the forest once, evaluating the deferred leaves and firing
     *        the lifecycle events, and gives the summary.
     *
     * @return the run's summary.
     *
     * One DOnSessionStart first; a DOnModuleStart on entering each interior
     * node (module or block); for each leaf test DOnTestStart, then its
     * evaluation, a DOnStatusChange when its status changed, its status's
     * event (DOnTestPassed, DOnTestFailed, DOnTestSkipped or DOnTestError) and
     * DOnTestEnd; and a DOnSessionEnd with the counts passed and failed. A
     * leaf with a bound thunk is evaluated here (a throw makes it `error`,
     * the diagnostic kept for DOnTestError); inline and pending leaves keep
     * the status they have. It may be called again after more tests are
     * added. The walk is flat, in pre-order, so DOnModuleStart fires on entry
     * but the matching DOnModuleEnd is left to a driver that walks by
     * structure (hand it tree() and events()). The conjunctive root and nodes
     * of unknown kinds are skipped.
     */
    DTestSummary run()
    {
        std::size_t passed = 0;
        std::size_t failed = 0;

        m_safe_fire<DOnSessionStart>();

        // every node, in pre-order
        for (auto it = m_tree.begin(); it != m_tree.end(); ++it)
        {
            value_type& node = *it;

            // an interior node starts a module; a leaf runs its lifecycle
            if (m_is_interior_node(node))
            {
                m_safe_fire<DOnModuleStart>(&node);
            }
            else if (m_is_test_node(node))
            {
                m_fire_test_lifecycle(node,
                                      passed,
                                      failed);
            }
        }

        m_safe_fire<DOnSessionEnd>(passed,
                                   failed);

        return m_summarize();
    }

    // 4.1.12
    // Access

    /**
     * @brief Gives the backing tree (to hand to a driver that walks by
     *        structure, or to register more kinds).
     *
     * @return the tree.
     */
    tree_type& tree() D_NOEXCEPT
    {
        return m_tree;
    }

    /**
     * @brief Gives the backing tree, read-only.
     *
     * @return the tree.
     */
    const tree_type& tree() const D_NOEXCEPT
    {
        return m_tree;
    }

    /**
     * @brief Gives the table the leaves' work is bound in.
     *
     * @return the table.
     */
    DTestCallableTable& callables() D_NOEXCEPT
    {
        return m_callables;
    }

    /**
     * @brief Gives the table the leaves' work is bound in, read-only.
     *
     * @return the table.
     */
    const DTestCallableTable& callables() const D_NOEXCEPT
    {
        return m_callables;
    }

    /**
     * @brief Drops the forest, the bound thunks and the cursor, then installs
     *        the default kinds again.
     *
     * @warning Allocates.
     *
     * @return this.
     * @post The event subscriptions are kept, on purpose, so reporting wired
     *       before a rebuild survives it; events().clear() as well resets
     *       everything.
     */
    DTestBuilder& clear()
    {
        m_tree.clear();
        m_tree.kinds() = default_kinds();
        m_callables.clear();

        m_module  = nullptr;
        m_block   = nullptr;
        m_test    = nullptr;
        m_modules = 0;
        m_blocks  = 0;
        m_tests   = 0;
        m_inline  = 0;

        return *this;
    }

private:
    // 4.1.13
    // Making nodes

    /**
     * @brief Makes a pending node of kind `_type_id`, named `_name` under its
     *        "name" key.
     *
     * @warning Allocates when named.
     *
     * @param[in] _type_id  its kind.
     * @param[in] _name     its name; nullptr for none.
     * @return the node, pending; evaluation (or an inline check) sets its
     *         status later.
     */
    static
    value_type m_make_node(
        DTestTypeId _type_id,
        const char* _name
    )
    {
        value_type node(_type_id);

        node.set_status(value_type::status_pending);

        // a name, when there is one
        if (_name != nullptr)
        {
            node.metadata().set("name",
                                _name);
        }

        return node;
    }

    /**
     * @brief Inserts `_child` under `_parent`, rank-checked, or as a top-level
     *        root when `_parent` is null.
     *
     * @warning Allocates.
     *
     * @param[in] _parent  the parent; may be null.
     * @param[in] _child   the child; moved in.
     * @return the new node, or nullptr when the tree refused it.
     */
    node_type* m_attach(
        node_type* _parent,
        value_type _child
    )
    {
        // no parent: a root
        if (_parent == nullptr)
        {
            return m_tree.add_root(static_cast<value_type&&>(_child));
        }

        return m_tree.append_child(_parent,
                                   static_cast<value_type&&>(_child));
    }

    // 4.1.14
    // Making thunks, from a value or a predicate

    /**
     * @brief Wraps `_cond` into a thunk, as a deferred predicate when it can
     *        be called with no arguments for a bool, or as a plain value.
     *
     * @param[in] _cond  the predicate or the value.
     * @return the thunk.
     */
    template<typename Cond>
    static
    thunk_type m_make_thunk(
        Cond&& _cond
    )
    {
        using clean_cond = typename std::decay<Cond>::type;

        return m_make_thunk_dispatch(
            std::forward<Cond>(_cond),
            std::integral_constant<bool,
                internal::is_nullary_bool_callable<clean_cond>::value>{});
    }

    /**
     * @brief m_make_thunk, for a predicate: it is stored by value and called
     *        later.
     *
     * @param[in] _cond      the predicate.
     * @param[in] _callable  the overload's tag.
     * @return the thunk.
     */
    template<typename Cond>
    static
    thunk_type m_make_thunk_dispatch(
        Cond&&         _cond,
        std::true_type _callable
    )
    {
        static_cast<void>(_callable);

        typename std::decay<Cond>::type pred =
            std::forward<Cond>(_cond);

        return thunk_type(
            [pred]() -> bool
            {
                return static_cast<bool>(pred());
            });
    }

    /**
     * @brief m_make_thunk, for a value: its truth is taken now and given back
     *        on demand.
     *
     * @param[in] _cond      the value.
     * @param[in] _callable  the overload's tag.
     * @return the thunk.
     */
    template<typename Cond>
    static
    thunk_type m_make_thunk_dispatch(
        Cond&&          _cond,
        std::false_type _callable
    )
    {
        static_cast<void>(_callable);

        const bool value = static_cast<bool>(_cond);

        return thunk_type(
            [value]() -> bool
            {
                return value;
            });
    }

    // 4.1.15
    // Binding clauses

    /**
     * @brief Joins `_clause` to the callable row of the test open now with a
     *        short-circuit and, making the row on first use.
     *
     * @warning Allocates.
     *
     * @param[in] _clause  the clause; moved in.
     * @return this; with no test open, it does nothing.
     */
    DTestBuilder& m_bind_clause(
        thunk_type _clause
    )
    {
        // no test open
        if (m_test == nullptr)
        {
            return *this;
        }

        value_type&     node = m_test->data();
        DTestCallableId id   = node.callable_id();

        // the first clause makes the row; later ones join it
        if (id == k_no_callable)
        {
            id = m_callables.add(static_cast<thunk_type&&>(_clause));
            node.set_callable_id(id);
        }
        else
        {
            m_callables.compose_and(id,
                                    static_cast<thunk_type&&>(_clause));
        }

        return *this;
    }

    // 4.1.16
    // Evaluating in line

    /**
     * @brief Adds an anonymous leaf under the nearest scope open, runs
     *        `_thunk` now, writes how it went onto the leaf, and counts it.
     *
     * @warning Allocates.
     *
     * @param[in] _name   the leaf's name.
     * @param[in] _thunk  the work; a throw records `error`.
     * @return this.
     * @post The leaf has no callable row, so run() keeps its status.
     */
    DTestBuilder& m_inline_eval(
        const char* _name,
        thunk_type  _thunk
    )
    {
        node_type* parent = (m_block != nullptr) ? m_block : m_module;
        value_type leaf   = m_make_node(k_kind_test,
                                        _name);

        // evaluate now; an inline thunk that throws records error
        D_TRY
        {
            leaf.evaluate(_thunk());
        }
        D_CATCH_ALL
        {
            leaf.set_status(value_type::status_error);
        }

        node_type* node = m_attach(parent,
                                   static_cast<value_type&&>(leaf));

        // the tree took it
        if (node != nullptr)
        {
            ++m_inline;
        }

        return *this;
    }

    // 4.1.17
    // Writing in a scope

    /**
     * @brief Opens a node of kind `_kind` named `_name`, runs `_body` on this
     *        builder, then puts back the cursor as it was before.
     *
     * @warning Allocates.
     *
     * @param[in] _name  its name; nullptr for none.
     * @param[in] _body  the body; an empty one only opens the node.
     * @param[in] _kind  k_kind_module for a module; a block otherwise.
     * @return this.
     * @post The cursor is as before the call, so the scope stands alone and
     *       siblings compose.
     */
    DTestBuilder& m_scoped(
        const char* _name,
        body_type   _body,
        DTestTypeId _kind
    )
    {
        node_type* saved_module = m_module;
        node_type* saved_block  = m_block;
        node_type* saved_test   = m_test;

        // open the scope asked for, through the flat form
        if (_kind == k_kind_module)
        {
            test_module(_name);
        }
        else
        {
            test_block(_name);
        }

        // write its contents
        if (_body)
        {
            _body(*this);
        }

        // put back the cursor as it was
        m_module = saved_module;
        m_block  = saved_block;
        m_test   = saved_test;

        return *this;
    }

    // 4.1.18
    // Firing the lifecycle

    /**
     * @brief Says whether `_node` is an interior node (a module or a block),
     *        for which run() fires DOnModuleStart.
     *
     * @param[in] _node  the node.
     * @return `true` when it is.
     */
    static
    bool m_is_interior_node(
        const value_type& _node
    )
    {
        return ( (_node.type_id() == k_kind_module) ||
                 (_node.type_id() == k_kind_block) );
    }

    /**
     * @brief Says whether `_node` is a leaf test, which run() takes through
     *        the whole sequence of a test's events.
     *
     * @param[in] _node  the node.
     * @return `true` when it is.
     */
    static
    bool m_is_test_node(
        const value_type& _node
    )
    {
        return (_node.type_id() == k_kind_test);
    }

    /**
     * @brief Fires a leaf's whole sequence of events, evaluating it first when
     *        it has a bound thunk.
     *
     * @param[in,out] _node    the leaf.
     * @param[in,out] _passed  the count passed so far, for DOnSessionEnd.
     * @param[in,out] _failed  the count failed so far, for DOnSessionEnd.
     */
    void m_fire_test_lifecycle(
        value_type&  _node,
        std::size_t& _passed,
        std::size_t& _failed
    )
    {
        m_safe_fire<DOnTestStart>(&_node);

        const DTestStatus before = static_cast<DTestStatus>(_node.status());

        // a deferred leaf is evaluated now; inline and pending leaves keep
        // the status they have
        if (_node.has_callable())
        {
            m_evaluate_node(_node);
        }

        const DTestStatus after = static_cast<DTestStatus>(_node.status());

        // the status changed
        if (after != before)
        {
            m_safe_fire<DOnStatusChange>(&_node,
                                         before,
                                         after);
        }

        m_dispatch_status_event(_node,
                                after,
                                _passed,
                                _failed);

        m_safe_fire<DOnTestEnd>(&_node);

        return;
    }

    /**
     * @brief Fires the one event of `_status`, and counts it when it passed or
     *        failed; `pending`, a test not yet written, has no event. An
     *        xpass and a flaky leaf fire and count as passed, and an xfail, a
     *        quarantined and an unresolved one fire as skipped.
     *
     * @param[in,out] _node    the leaf.
     * @param[in]     _status  its status.
     * @param[in,out] _passed  the count passed so far.
     * @param[in,out] _failed  the count failed so far.
     */
    void m_dispatch_status_event(
        value_type&  _node,
        DTestStatus  _status,
        std::size_t& _passed,
        std::size_t& _failed
    )
    {
        switch (_status)
        {
            case DTestStatus::passed:
            case DTestStatus::xpass:
            case DTestStatus::flaky:
                m_safe_fire<DOnTestPassed>(&_node);
                ++_passed;
                break;

            case DTestStatus::failed:
                m_safe_fire<DOnTestFailed>(&_node);
                ++_failed;
                break;

            case DTestStatus::skipped:
            case DTestStatus::xfail:
            case DTestStatus::quarantined:
            case DTestStatus::unresolved:
                m_safe_fire<DOnTestSkipped>(&_node);
                break;

            case DTestStatus::error:
            {
                // the diagnostic lives across the synchronous fire, so the
                // const char* payload cannot dangle in a handler
                const std::string message = _node.metadata().get("error");

                m_safe_fire<DOnTestError>(
                    &_node,
                    message.empty() ? nullptr : message.c_str());
                break;
            }

            case DTestStatus::pending:
            default:
                break;
        }

        return;
    }

    /**
     * @brief Dispatches Event at once, holding a handler that throws: the
     *        exception is caught and reported again as DOnListenerThrew
     *        (named by Event::name()) instead of ending the walk.
     *
     * @param[in] _args  the payload; forwarded.
     */
    template<typename Event,
             typename... Args>
    void m_safe_fire(
        Args&&... _args
    )
    {
        D_TRY
        {
            m_events.fire<Event>(std::forward<Args>(_args)...);
        }
        D_CATCH_ALL
        {
            m_guarded_listener_threw(Event::name(),
                                     internal::caught_what().c_str());
        }

        return;
    }

    /**
     * @brief Fires DOnListenerThrew, swallowing any exception after it.
     *
     * @param[in] _event_name  the name of the event whose listener threw.
     * @param[in] _what        the exception's what().
     *
     * A handler for DOnListenerThrew must not throw, and one that does cannot
     * be let take the run down with it.
     */
    void m_guarded_listener_threw(
        const char* _event_name,
        const char* _what
    )
    {
        D_TRY
        {
            m_events.fire<DOnListenerThrew>(_event_name,
                                            _what);
        }
        D_CATCH_ALL
        {
            // ignored, on purpose
        }

        return;
    }

    // 4.1.19
    // Evaluating and counting

    /**
     * @brief Calls the node's bound thunk and writes pass or fail back.
     *
     * @param[in,out] _node  the node.
     * @post A throw records `error`, with the diagnostic kept under the "error"
     *       metadata key, where m_dispatch_status_event reads it for
     *       DOnTestError's payload.
     */
    void m_evaluate_node(
        value_type& _node
    )
    {
        D_TRY
        {
            const bool result = m_callables.invoke(_node.callable_id());

            _node.evaluate(result);
        }
        D_CATCH_ALL
        {
            _node.set_status(value_type::status_error);
            _node.metadata().set("error",
                                 internal::caught_what().c_str());
        }

        return;
    }

    /**
     * @brief Reads the evaluated forest into a summary.
     *
     * @return the summary; its pending counts leaves alone.
     *
     * The interior nodes (the modules, the blocks and the one conjunctive
     * root) always stay pending, so they are taken from the count pending.
     */
    DTestSummary m_summarize() const
    {
        DTestSummary s;

        s.modules       = m_modules;
        s.blocks        = m_blocks;
        s.tests         = m_tests;
        s.inline_checks = m_inline;

        s.passed  = m_tree.count_passed();
        s.failed  = m_tree.count_failed();
        s.skipped = m_tree.count_skipped();
        s.errored = m_tree.count_by_status(DTestStatus::error);

        // the interior nodes are always pending; taken away, `pending` counts
        // only the tests not yet written
        const size_type structural =
            ( m_modules +
              m_blocks +
              ((m_tree.root() != nullptr) ? 1u : 0u) );
        const size_type pending_all = m_tree.count_pending();

        s.pending = (pending_all > structural)
                    ? (pending_all - structural)
                    : 0;

        return s;
    }

    tree_type          m_tree;       // the forest
    DTestCallableTable m_callables;  // the leaves' work
    DEventDispatcher   m_events;     // the lifecycle's listeners

    // the cursor: the nearest module, block and test open
    node_type* m_module;
    node_type* m_block;
    node_type* m_test;

    // the bookkeeping behind the summary's counts by structure
    size_type m_modules;
    size_type m_blocks;
    size_type m_tests;
    size_type m_inline;
};


//==============================================================================
// 5.  FACTORIES
//==============================================================================

// 5.1    make_suite
//------------------------------------------------------------------------------
/**
 * @brief Makes a builder with the default backing, for a chain that would
 *        rather start from a free function than a named local.
 *
 * @warning Allocates.
 *
 * @return the builder.
 *
 *     make_suite().test_module("foo")
 *                 .test("smoke").assert_([]{ return true; })
 *                 .run();
 */
D_INLINE
DTestBuilder<>
make_suite()
{
    return DTestBuilder<>();
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_BUILDER_HPP
