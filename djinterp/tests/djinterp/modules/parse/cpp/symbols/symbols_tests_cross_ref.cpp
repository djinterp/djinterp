/*******************************************************************************
* djinterp [parse]                                   symbols_tests_cross_ref.cpp
*
*   The cross_ref block: which nodes stand for an entity, over domains and
* arenas, and back.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/symbols/symbols_tests_cross_ref.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./symbols_tests.hpp"  // the headers under test, D_TEST_REQUIRE

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <vector>  // std::vector


NS_DJINTERP
NS_TESTING

// sy_nodes
//   function: whether _entity's nodes in _index are _expected's, in order.
static
bool
sy_nodes(
    const DCrossRef&                   _index,
    re_std::uint64_t                   _entity,
    const std::vector<DCrossRefEntry>& _expected
)
{
    const std::vector<DCrossRefEntry>* const nodes = _index.find(_entity);

    return ( (nodes != nullptr) &&
             (*nodes == _expected) );
}

/*
tests_symbols_cross_ref_bind
  Verifies binding and both lookups.
  Tests the following:
  - an empty index knows no entity and no node,
  - an entity's nodes are found in the order they were bound,
  - each node gives its entity back,
  - a pair bound twice is there once,
  - size counts entities, not nodes.
*/
bool
tests_symbols_cross_ref_bind()
{
    DCrossRef index;

    D_TEST_REQUIRE(index.size() == 0u);
    D_TEST_REQUIRE(index.find(7u) == nullptr);
    D_TEST_REQUIRE(index.find_in_domain(7u, domain::symbol) == null_node);
    D_TEST_REQUIRE(index.stable_id_of(domain::symbol, 1u) == 0u);
    D_TEST_REQUIRE(!index.is_bound(domain::symbol, 1u));

    index.bind(7u, domain::symbol, 3u);
    index.bind(7u, domain::symbol, 1u);
    index.bind(7u, domain::symbol, 3u);
    index.bind(8u, domain::symbol, 2u);

    D_TEST_REQUIRE(index.size() == 2u);
    D_TEST_REQUIRE(sy_nodes(index,
                            7u,
                            { DCrossRefEntry(domain::symbol, 3u),
                              DCrossRefEntry(domain::symbol, 1u) }));
    D_TEST_REQUIRE(index.find_in_domain(7u, domain::symbol) == 3u);
    D_TEST_REQUIRE(index.stable_id_of(domain::symbol, 1u) == 7u);
    D_TEST_REQUIRE(index.stable_id_of(domain::symbol, 2u) == 8u);
    D_TEST_REQUIRE(index.is_bound(domain::symbol, 3u));

    index.clear();

    D_TEST_REQUIRE(index.size() == 0u);
    D_TEST_REQUIRE(!index.is_bound(domain::symbol, 3u));

    return true;
}

/*
tests_symbols_cross_ref_rebind
  Verifies that a node stands for one entity at a time.
  Tests the following:
  - bound to another entity, it is no longer among the first's nodes,
  - an entity left with none is no longer known,
  - the node gives its new entity back.
*/
bool
tests_symbols_cross_ref_rebind()
{
    DCrossRef index;

    index.bind(7u, domain::symbol, 1u);
    index.bind(7u, domain::symbol, 2u);
    index.bind(8u, domain::symbol, 1u);

    D_TEST_REQUIRE(sy_nodes(index,
                            7u,
                            { DCrossRefEntry(domain::symbol, 2u) }));
    D_TEST_REQUIRE(sy_nodes(index,
                            8u,
                            { DCrossRefEntry(domain::symbol, 1u) }));
    D_TEST_REQUIRE(index.stable_id_of(domain::symbol, 1u) == 8u);

    index.bind(8u, domain::symbol, 2u);

    D_TEST_REQUIRE(index.find(7u) == nullptr);
    D_TEST_REQUIRE(index.size() == 1u);

    return true;
}

/*
tests_symbols_cross_ref_unbind
  Verifies taking nodes away.
  Tests the following:
  - the others keep their order,
  - the last node takes its entity with it,
  - a node bound to nothing is let be,
  - an entity whose stable id is 0 is told from none by is_bound.
*/
bool
tests_symbols_cross_ref_unbind()
{
    DCrossRef index;

    index.bind(7u, domain::symbol, 1u);
    index.bind(7u, domain::symbol, 2u);
    index.bind(7u, domain::symbol, 3u);
    index.unbind(domain::symbol, 2u);
    index.unbind(domain::symbol, 9u);

    D_TEST_REQUIRE(sy_nodes(index,
                            7u,
                            { DCrossRefEntry(domain::symbol, 1u),
                              DCrossRefEntry(domain::symbol, 3u) }));
    D_TEST_REQUIRE(!index.is_bound(domain::symbol, 2u));

    index.unbind(domain::symbol, 1u);
    index.unbind(domain::symbol, 3u);

    D_TEST_REQUIRE(index.find(7u) == nullptr);
    D_TEST_REQUIRE(index.size() == 0u);

    index.bind(0u, domain::symbol, 4u);

    D_TEST_REQUIRE(index.stable_id_of(domain::symbol, 4u) == 0u);
    D_TEST_REQUIRE(index.is_bound(domain::symbol, 4u));
    D_TEST_REQUIRE(!index.is_bound(domain::symbol, 5u));

    return true;
}

/*
tests_symbols_cross_ref_domains
  Verifies that domains are apart.
  Tests the following:
  - one id in two domains is two nodes, of one entity or of two,
  - find_in_domain gives the domain's own,
  - unbind_domain takes every node of one domain and none of another's,
  - the largest domain and node ids are kept whole.
*/
bool
tests_symbols_cross_ref_domains()
{
    DCrossRef       index;
    const DDomainId last = 0xFFFFu;
    const DNodeId   high = 0xFFFFFFFEu;

    index.bind(7u, domain::symbol, 1u);
    index.bind(7u, domain::wiki, 1u);
    index.bind(8u, domain::wiki, 2u);
    index.bind(9u, last, high);

    D_TEST_REQUIRE(index.find_in_domain(7u, domain::wiki) == 1u);
    D_TEST_REQUIRE(index.find_in_domain(8u, domain::symbol) == null_node);
    D_TEST_REQUIRE(index.stable_id_of(last, high) == 9u);

    index.unbind_domain(domain::wiki);

    D_TEST_REQUIRE(sy_nodes(index,
                            7u,
                            { DCrossRefEntry(domain::symbol, 1u) }));
    D_TEST_REQUIRE(index.find(8u) == nullptr);
    D_TEST_REQUIRE(index.find_in_domain(9u, last) == high);
    D_TEST_REQUIRE(index.size() == 2u);

    return true;
}

/*
tests_symbols_cross_ref_arena
  Verifies binding an arena whole.
  Tests the following:
  - each live node is bound to its own stable id,
  - a freed node is not, and the live ones past it still are,
  - two nodes of one stable id are both its entity's.
*/
bool
tests_symbols_cross_ref_arena()
{
    parse::DParseContext<>   context;
    const parse::DSymbolSink sink(context);
    const parse::DSymbolData data;

    const DNodeId root  = sink.emit(50u, data, null_node);
    const DNodeId gone  = sink.emit(51u, data, null_node);
    const DNodeId left  = sink.emit(52u, data, root);
    const DNodeId right = sink.emit(52u, data, root);

    context.symbols().deallocate(gone);

    DCrossRef index;

    index.bind_arena(domain::symbol,
                     context.symbols());

    D_TEST_REQUIRE(index.size() == 2u);
    D_TEST_REQUIRE(index.find_in_domain(50u, domain::symbol) == root);
    D_TEST_REQUIRE(index.find(51u) == nullptr);
    D_TEST_REQUIRE(sy_nodes(index,
                            52u,
                            { DCrossRefEntry(domain::symbol, left),
                              DCrossRefEntry(domain::symbol, right) }));

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor
