/*******************************************************************************
* djinterp [container]                              linked_list_tests_shapes.cpp
*
* linked_list.hpp: one scenario over every shape the named aliases give -
* linear, circular and sentinel, singly-, doubly- and XOR-linked, dynamic
* and fixed - and the members the non-iterable and immutable lists leave
* out.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_shapes.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::false_type
#include <utility>      // std::declval, std::move
#include <vector>       // std::vector
// djinterp
#include "linked_list_tests.hpp"  // D_LL_CHECK, the fixtures
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{

// ll_has_push_back / ll_has_begin / ll_has_rbegin / ll_has_sort
//   trait: whether a list type offers push_back, begin, rbegin and sort,
// which its options decide.
template<typename List,
         typename = void>
struct ll_has_push_back : std::false_type
{};

template<typename List>
struct ll_has_push_back<List,
                        std::void_t<decltype(
                            std::declval<List&>().push_back(0))>>
    : std::true_type
{};

template<typename List,
         typename = void>
struct ll_has_begin : std::false_type
{};

template<typename List>
struct ll_has_begin<List,
                    std::void_t<decltype(std::declval<List&>().begin())>>
    : std::true_type
{};

template<typename List,
         typename = void>
struct ll_has_rbegin : std::false_type
{};

template<typename List>
struct ll_has_rbegin<List,
                     std::void_t<decltype(std::declval<List&>().rbegin())>>
    : std::true_type
{};

template<typename List,
         typename = void>
struct ll_has_sort : std::false_type
{};

template<typename List>
struct ll_has_sort<List,
                   std::void_t<decltype(std::declval<List&>().sort())>>
    : std::true_type
{};

// ll_scenario
//   function: one run of the members every iterable, writable shape has,
// read back through the iterators after each step.
template<typename List>
bool
ll_scenario()
{
    List list;

    list.push_front(2);
    list.push_front(1);

    D_LL_CHECK(ll_is(list,
                     { 1, 2 }));

    auto at = list.insert(list.cbegin(),
                          0);

    D_LL_CHECK(*at == 0);

    list.insert(list.cend(),
                4);

    auto third = list.cbegin();

    ++third;
    ++third;
    ++third;

    list.insert(third,
                3);

    D_LL_CHECK(ll_is(list,
                     { 0, 1, 2, 3, 4 }));

    auto second = list.cbegin();

    ++second;

    D_LL_CHECK(*list.erase(second) == 2);

    list.pop_front();

    D_LL_CHECK(ll_is(list,
                     { 2, 3, 4 }));

    List copy(list);
    List moved(std::move(copy));

    D_LL_CHECK(ll_is(moved,
                     { 2, 3, 4 }));
    D_LL_CHECK(copy.empty());

    List other = { 8, 9 };

    moved.splice(moved.cbegin(),
                 other);
    moved.splice(moved.cend(),
                 moved,
                 moved.cbegin());

    D_LL_CHECK(ll_is(moved,
                     { 9, 2, 3, 4, 8 }));

    moved.erase(moved.cbegin(),
                moved.cend());

    D_LL_CHECK(moved.empty());

    return true;
}

}   // namespace

/*
tests_linked_list_shapes_linear
  The scenario over the linear shapes.
  Tests the following:
  - singly-linked, head only and with a tail
  - doubly- and XOR-linked
  - the fixed singly- and doubly-linked lists
*/
bool
tests_linked_list_shapes_linear()
{
    D_LL_CHECK(ll_scenario<DSinglyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<DSinglyLinkedListWithTail<int>>());
    D_LL_CHECK(ll_scenario<DDoublyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<DXorLinkedList<int>>());
    D_LL_CHECK((ll_scenario<DFixedSinglyLinkedList<int, 8>>()));
    D_LL_CHECK((ll_scenario<DFixedDoublyLinkedList<int, 8>>()));

    return true;
}

/*
tests_linked_list_shapes_circular
  The scenario over the circular shapes, and their rings.
  Tests the following:
  - the circular singly-, doubly- and XOR-linked lists
  - the last node links on to the first
  - the iterators end on coming back to the first node
*/
bool
tests_linked_list_shapes_circular()
{
    using xor_ring = DLinkedList<int,
                                 ( DLinkedListOption::xor_linked     |
                                   DLinkedListOption::head_and_tail  |
                                   DLinkedListOption::circular )>;

    D_LL_CHECK(ll_scenario<DCircularSinglyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<DCircularDoublyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<xor_ring>());

    DCircularDoublyLinkedList<int> ring = { 1, 2, 3 };

    D_LL_CHECK(ring.tail()->next == ring.head());
    D_LL_CHECK(ring.head()->prev == ring.tail());
    D_LL_CHECK(ll_is(ring,
                     { 1, 2, 3 }));

    ring.push_front(0);
    ring.push_back(4);

    D_LL_CHECK(ll_is(ring,
                     { 0, 1, 2, 3, 4 }));
    D_LL_CHECK(ll_reversed(ring) == std::vector<int>({ 4, 3, 2, 1, 0 }));

    DCircularSinglyLinkedList<int> singly_ring = { 1, 2 };

    D_LL_CHECK(singly_ring.head()->next->next == singly_ring.head());

    return true;
}

/*
tests_linked_list_shapes_sentinel
  The scenario over the sentinel shapes, and their sentinels.
  Tests the following:
  - the sentinel singly-, doubly- and XOR-linked lists
  - the traits' sentinel constants read true
  - a doubly-linked list's end stands at its tail sentinel, which links
    back to the last element
*/
bool
tests_linked_list_shapes_sentinel()
{
    using xor_sentinel = DLinkedList<int,
                                     ( DLinkedListOption::xor_linked     |
                                       DLinkedListOption::head_and_tail  |
                                       DLinkedListOption::both_sentinels )>;

    D_LL_CHECK(ll_scenario<DSentinelSinglyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<DSentinelDoublyLinkedList<int>>());
    D_LL_CHECK(ll_scenario<xor_sentinel>());

    D_LL_CHECK(DSentinelSinglyLinkedList<int>::has_head_sentinel);
    D_LL_CHECK(DSentinelDoublyLinkedList<int>::has_tail_sentinel);

    DSentinelDoublyLinkedList<int> list = { 1, 2 };

    D_LL_CHECK(list.end().node()->m_is_sentinel);
    D_LL_CHECK(list.end().node()->prev == list.tail());
    D_LL_CHECK(list.head()->prev->m_is_sentinel);

    return true;
}

/*
tests_linked_list_shapes_restricted
  The non-iterable and immutable lists.
  Tests the following:
  - a non-iterable list has no begin, and pushes, pops and reads its ends
  - an immutable list has no push_back and no sort, and is built and read
  - a singly-linked list has no rbegin; a doubly-linked one has
*/
bool
tests_linked_list_shapes_restricted()
{
    using hidden_type = DNonIterableDoublyLinkedList<int>;
    using frozen_type = DImmutableDoublyLinkedList<int>;

    D_LL_CHECK(!ll_has_begin<hidden_type>::value);
    D_LL_CHECK(ll_has_push_back<hidden_type>::value);
    D_LL_CHECK(!ll_has_push_back<frozen_type>::value);
    D_LL_CHECK(!ll_has_sort<frozen_type>::value);
    D_LL_CHECK(ll_has_sort<hidden_type>::value);
    D_LL_CHECK(ll_has_begin<frozen_type>::value);
    D_LL_CHECK(!ll_has_rbegin<DSinglyLinkedList<int>>::value);
    D_LL_CHECK(ll_has_rbegin<DDoublyLinkedList<int>>::value);

    hidden_type hidden;

    hidden.push_back(2);
    hidden.push_front(1);

    D_LL_CHECK(hidden.front() == 1);
    D_LL_CHECK(hidden.back() == 2);

    hidden_type hidden_copy(hidden);

    hidden_copy.pop_back();

    D_LL_CHECK(hidden_copy.size() == 1u);
    D_LL_CHECK(hidden.size() == 2u);

    frozen_type frozen = { 1, 2, 3 };

    D_LL_CHECK(ll_is(frozen,
                     { 1, 2, 3 }));
    D_LL_CHECK(frozen.back() == 3);

    return true;
}

NS_END  // testing
NS_END  // djinterp
