/*******************************************************************************
* djinterp [instantiations]                  instantiations_tests_functional.cpp
*
*   96 class templates of functional, paradigm and meta, each made whole for
* one set of arguments, so that every member of it is compiled, and linked,
* whether or not another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_functional.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/cpp/functional/accumulator.hpp"
#include "../../../../inc/djinterp/cpp/functional/cofree.hpp"
#include "../../../../inc/djinterp/cpp/functional/filter.hpp"
#include "../../../../inc/djinterp/cpp/functional/fn_builder.hpp"
#include "../../../../inc/djinterp/cpp/functional/free.hpp"
#include "../../../../inc/djinterp/cpp/functional/functional_face.hpp"
#include "../../../../inc/djinterp/cpp/functional/interpolate.hpp"
#include "../../../../inc/djinterp/cpp/functional/maybe.hpp"
#include "../../../../inc/djinterp/cpp/functional/monoid.hpp"
#include "../../../../inc/djinterp/cpp/functional/pipeline.hpp"
#include "../../../../inc/djinterp/cpp/functional/polynomial.hpp"
#include "../../../../inc/djinterp/cpp/functional/producer.hpp"
#include "../../../../inc/djinterp/cpp/functional/profunctor.hpp"
#include "../../../../inc/djinterp/cpp/functional/recursion.hpp"
#include "../../../../inc/djinterp/cpp/functional/result.hpp"
#include "../../../../inc/djinterp/cpp/functional/transducer.hpp"
#include "../../../../inc/djinterp/cpp/functional/view.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/adapter/adapter.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/match/match.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/mediator/mediator.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/momento/memento.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/pattern/pattern.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/publisher/publisher.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/sequence/sequence.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/template/template.hpp"
#include "../../../../inc/djinterp/cpp/paradigm/visitor/visitor.hpp"
#include "../../../../inc/djinterp/cpp/meta/fixed_string.hpp"
#include "../../../../inc/djinterp/cpp/meta/kv_pair.hpp"
#include "../../../../inc/djinterp/cpp/meta/lookup.hpp"
#include "../../../../inc/djinterp/cpp/meta/value_list.hpp"


// djinterp/cpp/functional/accumulator.hpp
template class djinterp::DBoxedAccumulator<int, int>;

// djinterp/cpp/functional/cofree.hpp
template class djinterp::DCofree<djinterp::testing::sample_list, int>;

// djinterp/cpp/functional/filter.hpp
template class djinterp::DFilterBuilder<int>;
template class djinterp::DFilterChain<int>;
template class djinterp::DFilterIterator<int>;
template class djinterp::DFilterResult<int>;
template class djinterp::DTypedFilter<int>;

// djinterp/cpp/functional/fn_builder.hpp
template class djinterp::DBoxedFnBuilder<int, int>;
template class djinterp::DFnBuilder<int>;

// djinterp/cpp/functional/free.hpp
template class djinterp::DFree<djinterp::testing::sample_list, int>;

// djinterp/cpp/functional/functional_face.hpp
template class djinterp::face::DMaybe<int>;
template class djinterp::face::DResult<int, int>;

// djinterp/cpp/functional/interpolate.hpp
template class djinterp::DBraceScanner<>;
template class djinterp::DChainResolver<int, int>;
template struct djinterp::DEmptyResolver<>;
template class djinterp::DInterpStringSink<>;
template class djinterp::DInterpolation<>;
template class djinterp::DMapResolver<>;
template struct djinterp::DPiece<>;
template class djinterp::DReplayScanner<char>;
template struct djinterp::DResolution<int>;
template class djinterp::DSigilScanner<>;
template class djinterp::DWhenResolver<std::function<int(int)>, int>;

// djinterp/cpp/functional/maybe.hpp
template class djinterp::DMaybe<int>;

// djinterp/cpp/functional/monoid.hpp
template struct djinterp::DMax<int>;
template struct djinterp::DMin<int>;
template struct djinterp::DProduct<int>;
template struct djinterp::DSum<int>;

// djinterp/cpp/functional/pipeline.hpp
template class djinterp::DFunctionPipeline<int>;

// djinterp/cpp/functional/polynomial.hpp
template struct djinterp::DPolyConst<int, int>;
template struct djinterp::DPolyProduct<std::string, std::string>;
template struct djinterp::DPolySum<std::string, std::string>;
template struct djinterp::DPolyUnit<int>;
template struct djinterp::DPolyVar<int>;

// djinterp/cpp/functional/producer.hpp
template class djinterp::DFromContainerProducer<std::vector<int>>;
template struct djinterp::DProducerStep<int>;

// djinterp/cpp/functional/profunctor.hpp
template struct djinterp::DProfn<std::function<int(int)>>;

// djinterp/cpp/functional/recursion.hpp
template class djinterp::DMu<djinterp::testing::sample_list>;

// djinterp/cpp/functional/result.hpp
template class djinterp::DResult<int, int>;

// djinterp/cpp/functional/transducer.hpp
template class djinterp::DReduced<int>;
template class djinterp::DReducingState<int>;

// djinterp/cpp/functional/view.hpp
template class djinterp::DChunkView<std::string>;
template class djinterp::DConcatView<std::string, std::string>;
template class djinterp::DDropView<std::string>;
template class djinterp::DDropWhileView<std::string, std::function<int(int)>>;
template class djinterp::DEmptyView<int>;
template class djinterp::DEnumerateView<std::string>;
template class djinterp::DFilterView<std::string, std::function<int(int)>>;
template class djinterp::DIotaView<int>;
template class djinterp::DIteratorPairView<int*>;
template class djinterp::DOwningView<std::vector<int>>;
template class djinterp::DRefView<std::vector<int>>;
template class djinterp::DRepeatView<int>;
template class djinterp::DReverseView<std::string>;
template class djinterp::DSingleView<int>;
template class djinterp::DStrideView<std::string>;
template class djinterp::DTakeView<std::string>;
template class djinterp::DTakeWhileView<std::string, std::function<int(int)>>;
template class djinterp::DTransformView<std::string, std::function<int(int)>>;
template class djinterp::DZipView<std::string, std::string>;
template class djinterp::DGenerateView<std::function<int()>>;

// djinterp/cpp/paradigm/adapter/adapter.hpp
template class djinterp::DAdaptedConstRef<int, int>;
template class djinterp::DAdaptedRef<int, int>;
template class djinterp::DAdaptedView<
    std::vector<int>,
    std::function<int(int)>>;
template class djinterp::DArgumentAdapter<std::function<int(int)>, int>;
template class djinterp::DClassAdapter<
    std::vector<int>,
    std::function<int(int)>,
    int>;
template class djinterp::DComposeAdapter<int, int>;
template class djinterp::DFunctionAdapter<std::function<int(int)>>;
template class djinterp::DInterfaceAdapter<int, int>;
template class djinterp::DObjectAdapter<int, int>;
template class djinterp::DResultAdapter<std::function<int(int)>, int>;

// djinterp/cpp/paradigm/match/match.hpp
template class djinterp::DMatcher<int, int>;

// djinterp/cpp/paradigm/mediator/mediator.hpp
template class djinterp::DStaticColleague<int, int>;
template class djinterp::DStaticMediator<int, int>;
template class djinterp::DVariantEventBus<int>;

// djinterp/cpp/paradigm/momento/memento.hpp
template class djinterp::DAnyMementoCaretaker<>;
template struct djinterp::DMemento<int>;
template class djinterp::DMementoCaretaker<int>;
template class djinterp::DUndoRedoStack<int>;

// djinterp/cpp/paradigm/pattern/pattern.hpp
template struct djinterp::DPatternCapture<int, int>;
template class djinterp::DPatternCaptureMap<int, int>;
template struct djinterp::DPatternMatchResult<int, int>;

// djinterp/cpp/paradigm/publisher/publisher.hpp
template class djinterp::DBus<int, int>;
template struct djinterp::DPubsubMessage<int, int>;
template class djinterp::DSubscriberRegistry<int, std::function<int(int)>>;

// djinterp/cpp/paradigm/sequence/sequence.hpp
template class djinterp::DSequence<int>;

// djinterp/cpp/paradigm/template/template.hpp
template class djinterp::DParseOutcome<int, int, int>;

// djinterp/cpp/paradigm/visitor/visitor.hpp
template class djinterp::DAcyclicVisitable<>;
template class djinterp::DVisitableBase<>;
template class djinterp::DVisitorBase<>;
template class djinterp::DVisitorOf<int>;

// djinterp/cpp/meta/fixed_string.hpp
template struct djinterp::DFixedString<4>;

// djinterp/cpp/meta/kv_pair.hpp
template struct djinterp::DKvPair<int, int>;

// djinterp/cpp/meta/lookup.hpp
template struct djinterp::DLookupResult<int>;
template struct djinterp::DNaturalLess<int>;

// djinterp/cpp/meta/value_list.hpp
template struct djinterp::DValueList<4>;
