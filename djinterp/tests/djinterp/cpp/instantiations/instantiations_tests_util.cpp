/*******************************************************************************
* djinterp [instantiations]                        instantiations_tests_util.cpp
*
*   57 class templates of text, util, option, memory, sync and desc, each made
* whole for one set of arguments, so that every member of it is compiled, and
* linked, whether or not another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_util.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/cpp/text/css/css_printer.hpp"
#include "../../../../inc/djinterp/cpp/text/css/sass/sass_printer.hpp"
#include "../../../../inc/djinterp/cpp/text/font.hpp"
#include "../../../../inc/djinterp/cpp/text/html/html_dialect.hpp"
#include "../../../../inc/djinterp/cpp/text/markup_string_template.hpp"
#include "../../../../inc/djinterp/cpp/text/text_template.hpp"
#include "../../../../inc/djinterp/cpp/text/writer.hpp"
#include "../../../../inc/djinterp/cpp/text/xml/xml_dialect.hpp"
#include "../../../../inc/djinterp/cpp/util/color/color_convert.hpp"
#include "../../../../inc/djinterp/cpp/util/counter/atomic_counter.hpp"
#include "../../../../inc/djinterp/cpp/util/counter/counter.hpp"
#include "../../../../inc/djinterp/cpp/util/counter/counter_event.hpp"
#include "../../../../inc/djinterp/cpp/util/counter/mutex_counter.hpp"
#include "../../../../inc/djinterp/cpp/util/document/document.hpp"
#include "../../../../inc/djinterp/cpp/util/document/layout/layout_build.hpp"
#include "../../../../inc/djinterp/cpp/util/document/layout/layout_parse.hpp"
#include "../../../../inc/djinterp/cpp/util/document/layout/layout_spec.hpp"
#include "../../../../inc/djinterp/cpp/util/document/templates/markup_document_renderer.hpp"
#include "../../../../inc/djinterp/cpp/util/git.hpp"
#include "../../../../inc/djinterp/cpp/util/output/output_stream.hpp"
#include "../../../../inc/djinterp/cpp/util/sort/sort_monoid.hpp"
#include "../../../../inc/djinterp/cpp/util/table_index.hpp"
#include "../../../../inc/djinterp/cpp/util/timer/atomic_timer.hpp"
#include "../../../../inc/djinterp/cpp/util/timer/mutex_timer.hpp"
#include "../../../../inc/djinterp/cpp/util/timer/timer.hpp"
#include "../../../../inc/djinterp/cpp/option/option_env.hpp"
#include "../../../../inc/djinterp/cpp/option/option_generator.hpp"
#include "../../../../inc/djinterp/cpp/memory/memory_strategy.hpp"
#include "../../../../inc/djinterp/cpp/memory/pool.hpp"
#include "../../../../inc/djinterp/cpp/memory/pool_allocator.hpp"
#include "../../../../inc/djinterp/cpp/sync/atomic.hpp"
#include "../../../../inc/djinterp/cpp/sync/condvar.hpp"
#include "../../../../inc/djinterp/cpp/sync/cow.hpp"
#include "../../../../inc/djinterp/cpp/sync/hazard_pointer.hpp"
#include "../../../../inc/djinterp/cpp/sync/lock_guard.hpp"
#include "../../../../inc/djinterp/cpp/sync/rcu.hpp"
#include "../../../../inc/djinterp/cpp/sync/reclamation_common.hpp"
#include "../../../../inc/djinterp/cpp/sync/sync_common.hpp"
#include "../../../../inc/djinterp/cpp/desc/desc_style.hpp"


// djinterp/cpp/text/css/css_printer.hpp
template class djinterp::css::DCssPrinter<int>;

// djinterp/cpp/text/css/sass/sass_printer.hpp
template class djinterp::sass::DSassPrinter<int>;

// djinterp/cpp/text/font.hpp
template struct djinterp::DFont<>;

// djinterp/cpp/text/html/html_dialect.hpp
template class djinterp::html::DHtmlDialect<
    static_cast<djinterp::html::DHtmlVersion>(1)>;

// djinterp/cpp/text/markup_string_template.hpp
template class djinterp::DMarkupStringTemplateContext<int>;

// djinterp/cpp/text/text_template.hpp
template class djinterp::DTextTemplate<>;

// djinterp/cpp/text/writer.hpp
template class djinterp::DPrinter<std::function<int(int)>>;
template class djinterp::DStringWriter<>;
template class djinterp::DWriter<int>;

// djinterp/cpp/text/xml/xml_dialect.hpp
template class djinterp::DXmlDialect<
    static_cast<djinterp::DXmlDialectFlag>(1)>;

// djinterp/cpp/util/color/color_convert.hpp
template struct djinterp::color_convert<int, int>;

// djinterp/cpp/util/counter/atomic_counter.hpp
template class djinterp::DAtomicCounter<>;

// djinterp/cpp/util/counter/counter.hpp
template class djinterp::DCounter<>;

// djinterp/cpp/util/counter/counter_event.hpp
template class djinterp::DCounterHandler<std::string>;

// djinterp/cpp/util/counter/mutex_counter.hpp
template class djinterp::DMutexCounter<>;
template class djinterp::DMutexCounter<int>;

// djinterp/cpp/util/document/document.hpp
template class djinterp::DDocument<>;

// djinterp/cpp/util/document/layout/layout_build.hpp
template class djinterp::DLayoutCursor<int>;

// djinterp/cpp/util/document/layout/layout_parse.hpp
template struct djinterp::DLayoutGrammar<int>;

// djinterp/cpp/util/document/layout/layout_spec.hpp
template struct djinterp::DSpecNode<int>;

// djinterp/cpp/util/document/templates/markup_document_renderer.hpp
template struct djinterp::DMarkupProfileFor<int>;

// djinterp/cpp/util/git.hpp
template class djinterp::git::DResult<int>;

// djinterp/cpp/util/output/output_stream.hpp
template class djinterp::DBufferedOutputStream<>;

// djinterp/cpp/util/sort/sort_monoid.hpp
template class djinterp::DSortedRun<int>;

// djinterp/cpp/util/table_index.hpp
template struct djinterp::index_entry<int>;

// djinterp/cpp/util/timer/atomic_timer.hpp
template class djinterp::DAtomicTimer<>;

// djinterp/cpp/util/timer/mutex_timer.hpp
template class djinterp::DMutexTimer<>;

// djinterp/cpp/util/timer/timer.hpp
template class djinterp::DTimer<>;

// djinterp/cpp/option/option_env.hpp
template class djinterp::DOptionEnv<4>;

// djinterp/cpp/option/option_generator.hpp
template struct djinterp::DOptionGenerator<4>;

// djinterp/cpp/memory/memory_strategy.hpp
template class djinterp::DAllocatorMemoryStrategy<std::allocator<int>>;
template class djinterp::DArenaMemoryStrategy<>;
template class djinterp::DBufferMemoryStrategy<int, 4>;

// djinterp/cpp/memory/pool.hpp
template class djinterp::DPool<int>;
template struct djinterp::DPoolHandle<int>;

// djinterp/cpp/memory/pool_allocator.hpp
template class djinterp::DArenaAllocator<int>;
template class djinterp::DPoolAllocator<int>;

// djinterp/cpp/sync/atomic.hpp
template class djinterp::DAtomicStampedPtr<int>;

// djinterp/cpp/sync/condvar.hpp
template class djinterp::DPortableCondvar<djinterp::DDefaultLockPolicy>;

// djinterp/cpp/sync/cow.hpp
template class djinterp::DCowPtr<int>;
template class djinterp::DCowState<int>;
template class djinterp::DImmutableSnapshot<int>;

// djinterp/cpp/sync/hazard_pointer.hpp
template class djinterp::DMultiHazardDomain<>;
template class djinterp::DRetiredList<int>;
template class djinterp::DScopedMultiHazard<4>;
template class djinterp::DTypedHazardPtr<int>;

// djinterp/cpp/sync/lock_guard.hpp
template class djinterp::DScopedReadLock<djinterp::DDefaultLockPolicy>;
template class djinterp::DScopedWriteLock<djinterp::DDefaultLockPolicy>;
template class djinterp::DScopedTryLock<djinterp::DDefaultLockPolicy>;
template class djinterp::DScopedTimedLock<djinterp::DDefaultLockPolicy>;
template class djinterp::DUpgradeLock<djinterp::DDefaultLockPolicy>;

// djinterp/cpp/sync/rcu.hpp
template class djinterp::DDeferredReclaimer<int>;
template class djinterp::DRcuProtected<int>;

// djinterp/cpp/sync/reclamation_common.hpp
template class djinterp::DPublishedPtr<int>;
template class djinterp::DReclaimList<int>;

// djinterp/cpp/sync/sync_common.hpp
template class djinterp::DScopeGuard<std::function<void()>>;

// djinterp/cpp/desc/desc_style.hpp
template class djinterp::desc::DPreferences<int>;
