/*******************************************************************************
* djinterp [container]                              linked_list_tests_splice.cpp
*
* linked_list.hpp: DLinkedList's two splice forms, and the intrusive
* lists' push_front_node, push_back_node and erase_node.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_splice.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <vector>  // std::vector
// djinterp
#include "linked_list_tests.hpp"  // D_LL_CHECK, the fixtures
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

/*
tests_linked_list_splice_list
  splice of a whole list.
  Tests the following:
  - into the front, the middle and the end; the source is left empty
  - from an empty list, and into an empty list
  - a list spliced into itself is unchanged
  - the same over the singly-, XOR-linked, circular and fixed shapes
*/
bool
tests_linked_list_splice_list()
{
    DDoublyLinkedList<int> list  = { 1, 5 };
    DDoublyLinkedList<int> front = { 0 };
    DDoublyLinkedList<int> inner = { 2, 3, 4 };
    DDoublyLinkedList<int> back  = { 6 };
    DDoublyLinkedList<int> none;

    list.splice(list.cbegin(),
                front);

    auto at = list.cbegin();

    ++at;
    ++at;

    list.splice(at,
                inner);
    list.splice(list.cend(),
                back);
    list.splice(list.cbegin(),
                none);
    list.splice(list.cbegin(),
                list);

    D_LL_CHECK(ll_is(list,
                     { 0, 1, 2, 3, 4, 5, 6 }));
    D_LL_CHECK( (front.empty())  &&
                (inner.empty())  &&
                (back.empty()) );
    D_LL_CHECK(ll_reversed(list) ==
               std::vector<int>({ 6, 5, 4, 3, 2, 1, 0 }));

    none.splice(none.cend(),
                list);

    D_LL_CHECK(ll_is(none,
                     { 0, 1, 2, 3, 4, 5, 6 }));
    D_LL_CHECK(list.empty());

    DSinglyLinkedList<int> singly = { 1, 4 };
    DSinglyLinkedList<int> pair   = { 2, 3 };

    auto singly_at = singly.cbegin();

    ++singly_at;

    singly.splice(singly_at,
                  pair);

    D_LL_CHECK(ll_is(singly,
                     { 1, 2, 3, 4 }));

    DXorLinkedList<int> xor_list  = { 1, 4 };
    DXorLinkedList<int> xor_inner = { 2, 3 };

    auto xor_at = xor_list.cbegin();

    ++xor_at;

    xor_list.splice(xor_at,
                    xor_inner);

    D_LL_CHECK(ll_is(xor_list,
                     { 1, 2, 3, 4 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 4, 3, 2, 1 }));

    DCircularDoublyLinkedList<int> ring       = { 3 };
    DCircularDoublyLinkedList<int> ring_front = { 1, 2 };
    DCircularDoublyLinkedList<int> ring_back  = { 4 };

    ring.splice(ring.cbegin(),
                ring_front);
    ring.splice(ring.cend(),
                ring_back);

    D_LL_CHECK(ll_is(ring,
                     { 1, 2, 3, 4 }));
    D_LL_CHECK(ll_reversed(ring) == std::vector<int>({ 4, 3, 2, 1 }));

    DFixedDoublyLinkedList<int, 4> fixed       = { 1, 4 };
    DFixedDoublyLinkedList<int, 4> fixed_inner = { 2, 3 };

    auto fixed_at = fixed.cbegin();

    ++fixed_at;

    fixed.splice(fixed_at,
                 fixed_inner);

    D_LL_CHECK(ll_is(fixed,
                     { 1, 2, 3, 4 }));
    D_LL_CHECK(fixed_inner.empty());

    return true;
}

/*
tests_linked_list_splice_element
  splice of one element.
  Tests the following:
  - from another list, which loses it
  - within one list, to the front and to the end
  - onto its own place, or the place after it, nothing moves
  - the same over the singly- and XOR-linked and fixed shapes
*/
bool
tests_linked_list_splice_element()
{
    DDoublyLinkedList<int> list  = { 1, 3 };
    DDoublyLinkedList<int> other = { 2, 9 };

    auto at = list.cbegin();

    ++at;

    list.splice(at,
                other,
                other.cbegin());

    D_LL_CHECK(ll_is(list,
                     { 1, 2, 3 }));
    D_LL_CHECK(ll_is(other,
                     { 9 }));

    auto last = list.cend();

    --last;

    list.splice(list.cbegin(),
                list,
                last);

    D_LL_CHECK(ll_is(list,
                     { 3, 1, 2 }));

    list.splice(list.cend(),
                list,
                list.cbegin());

    D_LL_CHECK(ll_is(list,
                     { 1, 2, 3 }));

    auto second = list.cbegin();

    ++second;

    list.splice(second,
                list,
                second);

    auto next = second;

    ++next;

    list.splice(next,
                list,
                second);

    D_LL_CHECK(ll_is(list,
                     { 1, 2, 3 }));

    DSinglyLinkedList<int> singly = { 1, 2, 3 };

    auto singly_last = singly.cbegin();

    ++singly_last;
    ++singly_last;

    singly.splice(singly.cbegin(),
                  singly,
                  singly_last);

    D_LL_CHECK(ll_is(singly,
                     { 3, 1, 2 }));

    DXorLinkedList<int> xor_list  = { 1, 2, 3 };
    DXorLinkedList<int> xor_other = { 4 };

    xor_list.splice(xor_list.cbegin(),
                    xor_other,
                    xor_other.cbegin());

    auto xor_mid = xor_list.cbegin();

    ++xor_mid;
    ++xor_mid;

    xor_list.splice(xor_list.cend(),
                    xor_list,
                    xor_mid);

    D_LL_CHECK(ll_is(xor_list,
                     { 4, 1, 3, 2 }));
    D_LL_CHECK(ll_reversed(xor_list) == std::vector<int>({ 2, 3, 1, 4 }));
    D_LL_CHECK(xor_other.empty());

    DFixedDoublyLinkedList<int, 3> fixed = { 1, 2, 3 };

    auto fixed_last = fixed.cend();

    --fixed_last;

    fixed.splice(fixed.cbegin(),
                 fixed,
                 fixed_last);

    D_LL_CHECK(ll_is(fixed,
                     { 3, 1, 2 }));

    return true;
}

/*
tests_linked_list_intrusive
  The intrusive entry points.
  Tests the following:
  - push_front_node and push_back_node link their user's nodes in order
  - erase_node unlinks a node and clears its links
  - erase and clear leave the nodes to their owner, unlinked
  - a singly-linked intrusive list erases a node in the middle
*/
bool
tests_linked_list_intrusive()
{
    using list_type = DIntrusiveDoublyLinkedList<int>;

    list_type::node_type a(1);
    list_type::node_type b(2);
    list_type::node_type c(3);
    list_type            list;

    list.push_back_node(&b);
    list.push_front_node(&a);
    list.push_back_node(&c);

    D_LL_CHECK(ll_is(list,
                     { 1, 2, 3 }));
    D_LL_CHECK(list.head() == &a);
    D_LL_CHECK(list.tail() == &c);

    list.erase_node(&b);

    D_LL_CHECK(ll_is(list,
                     { 1, 3 }));
    D_LL_CHECK( (b.next == nullptr) &&
                (b.prev == nullptr) );

    list.erase(list.cbegin());

    D_LL_CHECK(a.next == nullptr);
    D_LL_CHECK(ll_is(list,
                     { 3 }));

    list.clear();

    D_LL_CHECK(list.empty());
    D_LL_CHECK(c.prev == nullptr);

    using singly_type = DIntrusiveSinglyLinkedList<int>;

    singly_type::node_type x(1);
    singly_type::node_type y(2);
    singly_type::node_type z(3);
    singly_type            singly;

    singly.push_front_node(&z);
    singly.push_front_node(&y);
    singly.push_front_node(&x);
    singly.erase_node(&y);

    D_LL_CHECK(ll_is(singly,
                     { 1, 3 }));
    D_LL_CHECK(y.next == nullptr);

    return true;
}

NS_END  // testing
NS_END  // djinterp
