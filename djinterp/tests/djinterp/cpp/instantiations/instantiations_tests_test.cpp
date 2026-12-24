/*******************************************************************************
* djinterp [instantiations]                        instantiations_tests_test.cpp
*
*   13 class templates of the test and render modules, each made whole for one
* set of arguments, so that every member of it is compiled, and linked,
* whether or not another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_test.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/modules/test/cpp/sync/test_invariant.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/sync/test_race.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/sync/test_sync.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/test_builder.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/test_object.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/util/counter/test_counter.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/util/counter/test_counter_event.hpp"
#include "../../../../inc/djinterp/modules/test/cpp/util/timer/test_timer.hpp"
#include "../../../../inc/djinterp/modules/render/cpp/camera.hpp"
#include "../../../../inc/djinterp/modules/render/cpp/mesh.hpp"


// djinterp/modules/test/cpp/sync/test_invariant.hpp
template class djinterp::test::DBoundedGuard<>;
template class djinterp::test::DMonotonicGuard<>;

// djinterp/modules/test/cpp/sync/test_race.hpp
template class djinterp::test::DAtomicityObserver<int>;

// djinterp/modules/test/cpp/sync/test_sync.hpp
template class djinterp::test::DTestRendezvous<>;

// djinterp/modules/test/cpp/test_builder.hpp
template class djinterp::test::DTestBuilder<>;

// djinterp/modules/test/cpp/test_object.hpp
template struct djinterp::test::DTestObject<>;

// djinterp/modules/test/cpp/util/counter/test_counter.hpp
template class djinterp::test::DTestCounter<>;
template class djinterp::test::DTestTally<>;

// djinterp/modules/test/cpp/util/counter/test_counter_event.hpp
template class djinterp::test::DTallyHandler<int, int>;

// djinterp/modules/test/cpp/util/timer/test_timer.hpp
template class djinterp::test::DTestTimer<>;

// djinterp/modules/render/cpp/camera.hpp
template struct djinterp::render3d::camera<>;
template struct djinterp::render3d::viewport<>;

// djinterp/modules/render/cpp/mesh.hpp
template struct djinterp::render3d::mesh<>;
