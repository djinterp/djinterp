/*******************************************************************************
* djinterp [instantiations]                  instantiations_tests_containers.cpp
*
*   79 class templates of container, each made whole for one set of arguments,
* so that every member of it is compiled, and linked, whether or not another
* suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_containers.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/cpp/container/arena/tree/arena_tree.hpp"
#include "../../../../inc/djinterp/cpp/container/array/array_iterator.hpp"
#include "../../../../inc/djinterp/cpp/container/buffer/buffer.hpp"
#include "../../../../inc/djinterp/cpp/container/buffer/byte_buffer.hpp"
#include "../../../../inc/djinterp/cpp/container/buffer/text_buffer.hpp"
#include "../../../../inc/djinterp/cpp/container/container_metadata.hpp"
#include "../../../../inc/djinterp/cpp/container/container_overlay.hpp"
#include "../../../../inc/djinterp/cpp/container/container_path.hpp"
#include "../../../../inc/djinterp/cpp/container/graph/graph.hpp"
#include "../../../../inc/djinterp/cpp/container/graph/graph_path.hpp"
#include "../../../../inc/djinterp/cpp/container/iterator/constexpr_iterator.hpp"
#include "../../../../inc/djinterp/cpp/container/iterator/flat_iterator.hpp"
#include "../../../../inc/djinterp/cpp/container/iterator/hierarchical_iterator.hpp"
#include "../../../../inc/djinterp/cpp/container/list/linked/linked_list.hpp"
#include "../../../../inc/djinterp/cpp/container/list/linked/linked_list_iterator.hpp"
#include "../../../../inc/djinterp/cpp/container/map/enum_map.hpp"
#include "../../../../inc/djinterp/cpp/container/node/linked_node.hpp"
#include "../../../../inc/djinterp/cpp/container/node/node_common.hpp"
#include "../../../../inc/djinterp/cpp/container/node/poly_tree.hpp"
#include "../../../../inc/djinterp/cpp/container/node_container.hpp"
#include "../../../../inc/djinterp/cpp/container/read_only_container.hpp"
#include "../../../../inc/djinterp/cpp/container/read_write_container.hpp"
#include "../../../../inc/djinterp/cpp/container/registry/hierarchical_registry.hpp"
#include "../../../../inc/djinterp/cpp/container/set/set.hpp"
#include "../../../../inc/djinterp/cpp/container/table/constrained_table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/fixed_table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/keyed_table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/sorted_table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/static_table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/table.hpp"
#include "../../../../inc/djinterp/cpp/container/table/table_metadata.hpp"
#include "../../../../inc/djinterp/cpp/container/table/table_model.hpp"
#include "../../../../inc/djinterp/cpp/container/threadsafe_container.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/file/file_tree_filter.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/file/file_tree_path.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/nary/nary_tree.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/nary/nary_tree_node.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/radix/binary_radix_tree.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/radix/radix_tree_common.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/radix/text_radix_tree.hpp"
#include "../../../../inc/djinterp/cpp/container/tree/tree_container.hpp"
#include "../../../../inc/djinterp/cpp/container/write_only_container.hpp"


// djinterp/cpp/container/arena/tree/arena_tree.hpp
template class djinterp::DArenaTree<int>;

// djinterp/cpp/container/array/array_iterator.hpp
template class djinterp::DChunkIterator<int*>;
template struct djinterp::DChunkRef<int>;
template class djinterp::DCircularIterator<int>;
template class djinterp::DWindowIterator<int*>;

// djinterp/cpp/container/buffer/buffer.hpp
template struct djinterp::DLinearGrowthPolicy<>;
template struct djinterp::DPageGrowthPolicy<>;

// djinterp/cpp/container/buffer/byte_buffer.hpp
template class djinterp::DByteBuffer<>;

// djinterp/cpp/container/buffer/text_buffer.hpp
template class djinterp::container::DTextBuffer<>;

// djinterp/cpp/container/container_metadata.hpp
template class djinterp::DContainerMetadata<>;
template class djinterp::DMetadataCarrier<int>;

// djinterp/cpp/container/container_overlay.hpp
template class djinterp::DOverlayBase<std::vector<int>>;

// djinterp/cpp/container/container_path.hpp
template struct djinterp::DPathAddress<int>;

// djinterp/cpp/container/graph/graph.hpp
template class djinterp::DGraph<>;
template class djinterp::DGraphHandle<int>;
template class djinterp::DGraphRange<int*>;
template class djinterp::DGraph<int, int>;
template class djinterp::DGraph<std::string>;
template class djinterp::DGraphVertexIterator<djinterp::DGraph<int, int>>;
template class djinterp::DGraphEdgeIterator<djinterp::DGraph<int, int>>;
template class djinterp::DGraphIncidentIterator<djinterp::DGraph<int, int>>;
template class djinterp::DGraphChildIterator<djinterp::DGraph<int, int>>;

// djinterp/cpp/container/graph/graph_path.hpp
template class djinterp::DGraphPaths<int>;

// djinterp/cpp/container/iterator/constexpr_iterator.hpp
template class djinterp::DConstexprIterator<int>;
template class djinterp::DConstexprRange<int>;

// djinterp/cpp/container/iterator/flat_iterator.hpp
template class djinterp::DFlatIterator<int>;

// djinterp/cpp/container/iterator/hierarchical_iterator.hpp
template class djinterp::DHierarchicalIterator<
    std::vector<std::vector<int>>::iterator>;
template class djinterp::DHierarchicalView<std::vector<std::vector<int>>>;

// djinterp/cpp/container/list/linked/linked_list.hpp
template struct djinterp::DDoublyLinkedListNode<int>;
template class djinterp::DLinkedList<int>;
template struct djinterp::DLinkedListNodeBase<int>;
template struct djinterp::DSinglyLinkedListNode<int>;
template struct djinterp::DXorLinkedListNode<int>;
template class djinterp::DLinkedList<std::string>;

// djinterp/cpp/container/list/linked/linked_list_iterator.hpp
template class djinterp::DLinkedListReverseView<
    djinterp::DDoublyLinkedList<int>>;

// djinterp/cpp/container/map/enum_map.hpp
template class djinterp::container::map::DEnumMap<
    djinterp::testing::sample_enum,
    int>;

// djinterp/cpp/container/node/linked_node.hpp
template class djinterp::DLinkedNode<int, 4>;

// djinterp/cpp/container/node/node_common.hpp
template class djinterp::DDynamicNode<int>;
template class djinterp::DLeafNode<int>;
template class djinterp::DTupleNode<int, int>;

// djinterp/cpp/container/node/poly_tree.hpp
template class djinterp::DPolyTree<int, int>;

// djinterp/cpp/container/node_container.hpp
template class djinterp::DNodeContainer<int, int>;

// djinterp/cpp/container/read_only_container.hpp
template class djinterp::DReadOnlyContainer<std::vector<int>>;

// djinterp/cpp/container/read_write_container.hpp
template class djinterp::DReadWriteContainer<std::vector<int>>;

// djinterp/cpp/container/registry/hierarchical_registry.hpp
template class djinterp::DHierarchicalRegistry<int, int>;

// djinterp/cpp/container/set/set.hpp
template class djinterp::DMultiset<int>;
template class djinterp::DSet<int>;
template class djinterp::DUnorderedMultiset<int>;
template class djinterp::DUnorderedSet<int>;

// djinterp/cpp/container/table/constrained_table.hpp
template class djinterp::DConstrainedTable<int, 4>;

// djinterp/cpp/container/table/fixed_table.hpp
template class djinterp::DFixedTable<int, 4, 4>;

// djinterp/cpp/container/table/keyed_table.hpp
template class djinterp::DKeyedTable<int, std::hash<int>>;

// djinterp/cpp/container/table/sorted_table.hpp
template class djinterp::DSortedTable<int>;

// djinterp/cpp/container/table/static_table.hpp
template class djinterp::DStaticTable<int, 4, 4>;

// djinterp/cpp/container/table/table.hpp
template class djinterp::DTable<int>;

// djinterp/cpp/container/table/table_metadata.hpp
template struct djinterp::DHeaderCell<int>;
template class djinterp::DTableMetadata<>;

// djinterp/cpp/container/table/table_model.hpp
template class djinterp::DTableModelValue<>;

// djinterp/cpp/container/threadsafe_container.hpp
template class djinterp::DThreadsafeContainerBase<int>;

// djinterp/cpp/container/tree/file/file_tree_filter.hpp
template class djinterp::DFileTreeQuery<>;

// djinterp/cpp/container/tree/file/file_tree_path.hpp
template class djinterp::DFileTreePath<>;
template class djinterp::DFileTreePathPolicy<int>;

// djinterp/cpp/container/tree/nary/nary_tree.hpp
template class djinterp::DNaryTree<int>;
template class djinterp::DSiblingRange<std::string>;
template class djinterp::DNaryTree<std::string>;
template class djinterp::DNaryPreOrderIterator<
    djinterp::DNaryTree<int>::node_type>;
template class djinterp::DNaryPostOrderIterator<
    djinterp::DNaryTree<int>::node_type>;
template class djinterp::DNaryLeafIterator<djinterp::DNaryTree<int>::node_type>;
template class djinterp::DNaryLevelOrderIterator<
    djinterp::DNaryTree<int>::node_type>;
template class djinterp::DNaryTreeCursor<djinterp::DNaryTree<int>::node_type>;

// djinterp/cpp/container/tree/nary/nary_tree_node.hpp
template class djinterp::DNaryTreeNode<int>;

// djinterp/cpp/container/tree/radix/binary_radix_tree.hpp
template struct djinterp::DBinaryRadixNode<int, int>;

// djinterp/cpp/container/tree/radix/radix_tree_common.hpp
template struct djinterp::DRadixNodeBase<int>;
template struct djinterp::DRadixTerminal<int>;
template struct djinterp::DRadixTraversalFrame<int>;

// djinterp/cpp/container/tree/radix/text_radix_tree.hpp
template struct djinterp::DRadixChildMap<int>;
template struct djinterp::DTextRadixNode<int>;

// djinterp/cpp/container/tree/tree_container.hpp
template class djinterp::DTreeContainer<int, int>;

// djinterp/cpp/container/write_only_container.hpp
template class djinterp::DWriteOnlyContainer<std::vector<int>>;
