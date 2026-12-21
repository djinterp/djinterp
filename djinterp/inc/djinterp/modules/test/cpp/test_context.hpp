/*******************************************************************************
* djinterp [test]                                               test_context.hpp
*
* The focus type for DTest's document layer.
*   DTestContext is the _Ctx that binding_env<DTestContext> and
* section<DTestContext> are made against. Its four parts (run, module, unit and
* check) name the four depths of a test report; each may be null. A projection
* in the baseline env reads the deepest part it needs and gives the empty
* fragment when that part is null, as binding_env does for a missing key and
* DTextTemplate for a missing source.
*
*   Scope by focus, with no scope mechanism. Keys live in one flat namespace;
* whether a key is run-level (a title) or module-level (a module_name) is only
* which part of the focus its projection reads. Iteration (per_module,
* per_unit_in_module and per_check_in_unit, in test_document.hpp) belongs to
* the skeleton: the env never changes, only the focus does. A projection given
* a focus without its part reads null and gives the empty fragment, so a
* check-level skeleton handed a module-level focus draws blank check fields
* instead of failing.
*
*   Indices, 1-based for display. The three indices ride beside the pointers
* so that "Module 3 of 5" or "Check 1" read straight off the focus.
* test_document's standard sections set them when they refocus, installing
* (i + 1) for iteration i; outside iteration they are 0.
*
*   DTest-agnostic above this line. binding_env and section stay generic at
* the core layer, where _Ctx is opaque; DTest's shape lives here, and nothing
* in binding_env, section, template or document names a DTestReport.
*
*   C++17 or later, as the document stack from binding_env up is (the
* DTestReport this points into is C++11); below it this header is empty, as
* binding_env is.
*
* HOW TO USE
* ----------
*     DTestContext focus = at_module(&report,
*                                    &report.modules[0],
*                                    1);
*
*   The document layer makes binding_env and section against DTestContext,
* and a projection reads the part it needs; a caller builds a focus only to
* address one node without iterating.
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
* path:      /inc/djinterp/modules/test/cpp/test_context.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CONTEXT
    -----------
    1.  DTestContext
2.  FOCUS BUILDERS
    --------------
    1.  at_run
    2.  at_module
    3.  at_unit
    4.  at_check
*/

#ifndef DJINTERP_TEST_CONTEXT_HPP
#define DJINTERP_TEST_CONTEXT_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*
#include "./output/test_report.hpp"   // the report the focus points into

// C++17 and later: the document stack this serves is C++17
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE CONTEXT
//==============================================================================

// 1.1    DTestContext
//------------------------------------------------------------------------------
// DTestContext
//   struct: the focus DTest's document layer reads from. Four pointers, each
// may be null, name the four depths of a test report; three indices carry the
// position while a section walks the focus. A projection that needs a deeper
// part than the focus carries reads null and gives the empty fragment.
//
//   `module_` takes a trailing underscore to stay clear of C++20's module,
// which is context-sensitive but trips some tools; the test layer spells the
// field so everywhere.
struct DTestContext
{
    const DTestReport*   run          = nullptr;  // the whole run
    const DReportModule* module_      = nullptr;  // one module of it
    const DReportUnit*   unit         = nullptr;  // one unit of the module
    const DReportCheck*  check        = nullptr;  // one check of the unit

    // 1-based; 0 outside iteration
    std::size_t          module_index = 0;
    std::size_t          unit_index   = 0;
    std::size_t          check_index  = 0;
};


//==============================================================================
// 2.  FOCUS BUILDERS
//==============================================================================
//   builders for the common focus shapes. The standard sections in
// test_document refocus by hand, so they can install the indices; a caller
// who wants one node without iterating uses one of these.

// 2.1    at_run
//------------------------------------------------------------------------------

/**
 * @brief Makes a focus carrying only a run: the outermost focus, from which
 *        per_module refocuses to each module.
 *
 * @param[in] _run  the run; may be null.
 * @return the focus.
 */
D_NODISCARD inline
DTestContext
at_run(
    const DTestReport* _run
)
{
    DTestContext focus{};

    focus.run = _run;

    return focus;
}

// 2.2    at_module
//------------------------------------------------------------------------------

/**
 * @brief Makes a focus carrying a run and one module of it, with the module's
 *        index; per_module in test_document refocuses to this shape on each
 *        iteration.
 *
 * @param[in] _run     the run; may be null.
 * @param[in] _module  the module; may be null.
 * @param[in] _index   the module's 1-based index, or 0 when not known.
 * @return the focus.
 */
D_NODISCARD inline
DTestContext
at_module(
    const DTestReport*   _run,
    const DReportModule* _module,
    std::size_t          _index = 0
)
{
    DTestContext focus{};

    focus.run          = _run;
    focus.module_      = _module;
    focus.module_index = _index;

    return focus;
}

// 2.3    at_unit
//------------------------------------------------------------------------------

/**
 * @brief Makes a focus carrying a run, a module and one unit of it, with the
 *        unit's index and its module's.
 *
 * @param[in] _run           the run; may be null.
 * @param[in] _module        the module; may be null.
 * @param[in] _unit          the unit; may be null.
 * @param[in] _module_index  the module's 1-based index, or 0 when not known.
 * @param[in] _unit_index    the unit's 1-based index, or 0 when not known.
 * @return the focus.
 */
D_NODISCARD inline
DTestContext
at_unit(
    const DTestReport*   _run,
    const DReportModule* _module,
    const DReportUnit*   _unit,
    std::size_t          _module_index = 0,
    std::size_t          _unit_index   = 0
)
{
    DTestContext focus{};

    focus.run          = _run;
    focus.module_      = _module;
    focus.unit         = _unit;
    focus.module_index = _module_index;
    focus.unit_index   = _unit_index;

    return focus;
}

// 2.4    at_check
//------------------------------------------------------------------------------

/**
 * @brief Makes a focus carrying every part, to address one check.
 *
 * @param[in] _run           the run; may be null.
 * @param[in] _module        the module; may be null.
 * @param[in] _unit          the unit; may be null.
 * @param[in] _check         the check; may be null.
 * @param[in] _module_index  the module's 1-based index, or 0 when not known.
 * @param[in] _unit_index    the unit's 1-based index, or 0 when not known.
 * @param[in] _check_index   the check's 1-based index, or 0 when not known.
 * @return the focus.
 */
D_NODISCARD inline
DTestContext
at_check(
    const DTestReport*   _run,
    const DReportModule* _module,
    const DReportUnit*   _unit,
    const DReportCheck*  _check,
    std::size_t          _module_index = 0,
    std::size_t          _unit_index   = 0,
    std::size_t          _check_index  = 0
)
{
    DTestContext focus{};

    focus.run          = _run;
    focus.module_      = _module;
    focus.unit         = _unit;
    focus.check        = _check;
    focus.module_index = _module_index;
    focus.unit_index   = _unit_index;
    focus.check_index  = _check_index;

    return focus;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_CONTEXT_HPP
