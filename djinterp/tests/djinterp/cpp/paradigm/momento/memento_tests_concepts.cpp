/*******************************************************************************
* djinterp [paradigm]                                 memento_tests_concepts.cpp
*
*   The concept-constrained interfaces (section 9, C++20+): memento_source,
* memento_target, snapshot_strategy, history_policy, and constrained_checkpoint.
* Every predicate body is guarded on D_MEMENTO_HAS_CONCEPTS and passes vacuously
* on older dialects, so the declarations still link at C++11.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/momento/memento_tests_concepts.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "memento_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_memento_source_concept
  Verifies the memento_source concept.
  Tests the following:
  - satisfied by a save_state/restore_state type (sr_state)
  - satisfied by a merely copy-constructible type (plain_state)
  - not satisfied by a non-copyable type lacking the protocol
*/
bool
tests_memento_source_concept()
{
#if D_MEMENTO_HAS_CONCEPTS
    struct noncopy_noproto
    {
        noncopy_noproto() = default;

        noncopy_noproto(
            const noncopy_noproto& _other
        ) = delete;
    };

    D_STATIC_ASSERT(memento_source<sr_state>,
                    "protocol source");
    D_STATIC_ASSERT(memento_source<plain_state>,
                    "copyable source");
    D_STATIC_ASSERT(!memento_source<noncopy_noproto>,
                    "neither");

    return ( (memento_source<sr_state>)     &&
             (memento_source<plain_state>)  &&
             (!memento_source<noncopy_noproto>) );
#else
    return true;
#endif
}

/*
tests_memento_target_concept
  Verifies the memento_target concept.
  Tests the following:
  - satisfied by a copy-assignable type (int)
  - satisfied by a save_state/restore_state type (sr_state)
*/
bool
tests_memento_target_concept()
{
#if D_MEMENTO_HAS_CONCEPTS
    D_STATIC_ASSERT(memento_target<int>,
                    "assignable target");
    D_STATIC_ASSERT(memento_target<sr_state>,
                    "restorable target");

    return ( memento_target<int> &&
             memento_target<sr_state> );
#else
    return true;
#endif
}

/*
tests_snapshot_strategy_concept
  Verifies the snapshot_strategy concept.
  Tests the following:
  - satisfied by DDeepCopySnapshot for a copyable state
  - satisfied by DCloneSnapshot for a clonable state
*/
bool
tests_snapshot_strategy_concept()
{
#if D_MEMENTO_HAS_CONCEPTS
    D_STATIC_ASSERT((snapshot_strategy<DDeepCopySnapshot, int>),
                    "deep-copy");
    D_STATIC_ASSERT((snapshot_strategy<DCloneSnapshot, clonable_state>),
                    "clone");

    return ( snapshot_strategy<DDeepCopySnapshot, int> &&
             snapshot_strategy<DCloneSnapshot, clonable_state> );
#else
    return true;
#endif
}

/*
tests_history_policy_concept
  Verifies the history_policy concept.
  Tests the following:
  - satisfied by DUnlimitedHistory and DBoundedHistory over a memento container
*/
bool
tests_history_policy_concept()
{
#if D_MEMENTO_HAS_CONCEPTS
    using container = std::vector<DMemento<int> >;

    D_STATIC_ASSERT((history_policy<DUnlimitedHistory, container, int>),
                    "unlimited");
    D_STATIC_ASSERT((history_policy<DBoundedHistory<4>, container, int>),
                    "bounded");

    return ( history_policy<DUnlimitedHistory, container, int> &&
             history_policy<DBoundedHistory<4>, container, int> );
#else
    return true;
#endif
}

/*
tests_constrained_checkpoint
  Verifies constrained_checkpoint produces a memento under its constraints.
  Tests the following:
  - a checkpoint of a copyable state yields a memento holding that state
*/
bool
tests_constrained_checkpoint()
{
#if D_MEMENTO_HAS_CONCEPTS
    auto m = constrained_checkpoint(123);

    return (m.m_state == 123);
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp
