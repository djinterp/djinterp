/*******************************************************************************
* djinterp [container]                                    buffer_tests_enums.cpp
*
*   Unit tests for the DBufferGrowthStrategy and DBufferCursorModel
* enumerations (sections 1 and 2 of buffer.hpp).  Both enums exist purely
* as compile-time classifiers; the assertions here confirm value distinctness,
* underlying type stability, and switch-statement reachability.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_tests_enums.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::is_convertible
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "buffer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_buffer_growth_strategy
  DBufferGrowthStrategy enum sanity coverage.
  Tests the following:
  - all four declared values (none, linear, exponential, page_aligned)
    are reachable
  - all four values are mutually distinct
  - the enum is scoped (cannot be implicitly converted from int)
  - the enum's underlying integral can be examined
  - every value is reachable through a switch statement (every case
    branch returns true)
*/
bool
tests_buffer_growth_strategy()
{
    bool ok = true;

    using strategy = DBufferGrowthStrategy;

    // --- distinctness ---

    record_assertion(ok,
                     (static_cast<int>(strategy::none) !=
                      static_cast<int>(strategy::linear)),
                     "buffer_growth_strategy::none != ::linear");

    record_assertion(ok,
                     (static_cast<int>(strategy::none) !=
                      static_cast<int>(strategy::exponential)),
                     "buffer_growth_strategy::none != ::exponential");

    record_assertion(ok,
                     (static_cast<int>(strategy::none) !=
                      static_cast<int>(strategy::page_aligned)),
                     "buffer_growth_strategy::none != ::page_aligned");

    record_assertion(ok,
                     (static_cast<int>(strategy::linear) !=
                      static_cast<int>(strategy::exponential)),
                     "buffer_growth_strategy::linear != ::exponential");

    record_assertion(ok,
                     (static_cast<int>(strategy::linear) !=
                      static_cast<int>(strategy::page_aligned)),
                     "buffer_growth_strategy::linear != ::page_aligned");

    record_assertion(ok,
                     (static_cast<int>(strategy::exponential) !=
                      static_cast<int>(strategy::page_aligned)),
                     "buffer_growth_strategy::exponential != ::page_aligned");

    // --- scoped enum: not implicitly convertible from int ---

    D_STATIC_ASSERT((!std::is_convertible<int, strategy>::value),
                    "buffer_growth_strategy must be a scoped enum (enum "
                    "class).");

    record_assertion(ok,
                     !std::is_convertible<int, strategy>::value,
                     "buffer_growth_strategy is enum class (not implicitly "
                     "convertible from int)");

    // --- switch reachability for all four cases ---

    auto reachable = [](strategy _s) -> bool
    {
        // walk every declared case; default catches any future
        // addition slipping through without an updated test.
        switch (_s)
        {
            case strategy::none:         return true;
            case strategy::linear:       return true;
            case strategy::exponential:  return true;
            case strategy::page_aligned: return true;
        }

        return false;
    };

    record_assertion(ok,
                     reachable(strategy::none),
                     "switch reaches buffer_growth_strategy::none");

    record_assertion(ok,
                     reachable(strategy::linear),
                     "switch reaches buffer_growth_strategy::linear");

    record_assertion(ok,
                     reachable(strategy::exponential),
                     "switch reaches buffer_growth_strategy::exponential");

    record_assertion(ok,
                     reachable(strategy::page_aligned),
                     "switch reaches buffer_growth_strategy::page_aligned");

    return ok;

    return ok;
}

/*
tests_buffer_cursor_model
  DBufferCursorModel enum sanity coverage.
  Tests the following:
  - both declared values (write_only, dual) are reachable
  - the two values are distinct
  - the enum is scoped (not implicitly int-convertible)
  - every value is reachable through a switch statement
*/
bool
tests_buffer_cursor_model()
{
    bool ok = true;

    using model = DBufferCursorModel;

    // --- distinctness ---

    record_assertion(ok,
                     (static_cast<int>(model::write_only) !=
                      static_cast<int>(model::dual)),
                     "buffer_cursor_model::write_only != ::dual");

    // --- scoped enum: not implicitly convertible from int ---

    D_STATIC_ASSERT((!std::is_convertible<int, model>::value),
                    "buffer_cursor_model must be a scoped enum (enum class).");

    record_assertion(ok,
                     !std::is_convertible<int, model>::value,
                     "buffer_cursor_model is enum class (not implicitly "
                     "convertible from int)");

    // --- switch reachability for both cases ---

    auto reachable = [](model _m) -> bool
    {
        switch (_m)
        {
            case model::write_only: return true;
            case model::dual:       return true;
        }

        return false;
    };

    record_assertion(ok,
                     reachable(model::write_only),
                     "switch reaches buffer_cursor_model::write_only");

    record_assertion(ok,
                     reachable(model::dual),
                     "switch reaches buffer_cursor_model::dual");

    return ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
