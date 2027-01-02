/*******************************************************************************
* djinterp [container]                                  enum_map_tests_erase.cpp
*
* enum_map.hpp: the stored type and erasure. The default backing stores
* DEnumStored, std::pair<E, V>, whose key is not const, so the vector's erase
* can assign the entries after a gap down into it.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/map/enum_map_tests_erase.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <type_traits>  // std::is_same, std::is_copy_assignable
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "enum_map_tests.hpp"  // D_EM_CHECK, the declarations
#include <djinterp/cpp/container/map/enum_map.hpp>       // under test


NS_DJINTERP
NS_TESTING

namespace
{

namespace dm = ::djinterp::container::map;

// em_map
//   alias: the map under test, over its default backing.
using em_map = dm::DEnumMap<em_colour, int>;

// em_filled
//   function: a map of four entries, red 1, green 2, blue 3 and cyan 4.
em_map
em_filled()
{
    return em_map{ { em_colour::red,   1 },
                   { em_colour::green, 2 },
                   { em_colour::blue,  3 },
                   { em_colour::cyan,  4 } };
}

}   // namespace

/*
tests_enum_map_stored_type
  The default backing stores an assignable pair.
  Tests the following:
  - DEnumStored<E, V> is std::pair<E, V>, its key not const
  - the default backing is a vector of DEnumStored
  - the stored type can be copy- and move-assigned, as erase needs
  - value_type stays DEnumEntry, std::pair<const E, V>, for insert
*/
bool
tests_enum_map_stored_type()
{
    using stored = dm::DEnumStored<em_colour, int>;

    D_STATIC_ASSERT((std::is_same<stored, std::pair<em_colour, int>>::value),
                    "DEnumStored is std::pair<E, V>");
    D_STATIC_ASSERT((std::is_same<em_map::backing_container_type,
                                  std::vector<stored>>::value),
                    "the default backing is a vector of DEnumStored");
    D_STATIC_ASSERT(std::is_copy_assignable<stored>::value,
                    "the stored type can be copy-assigned");
    D_STATIC_ASSERT(std::is_move_assignable<stored>::value,
                    "the stored type can be move-assigned");
    D_STATIC_ASSERT((std::is_same<em_map::value_type,
                                  std::pair<const em_colour, int>>::value),
                    "value_type stays DEnumEntry");

    D_EM_CHECK((std::is_same<em_map::reference, stored&>::value));
    D_EM_CHECK((std::is_same<em_map::const_reference, const stored&>::value));

    return true;
}

/*
tests_enum_map_erase_by_key
  erase(key) removes a present key and leaves the rest.
  Tests the following:
  - erasing a key in the middle returns 1 and the size drops by one
  - the erased key is gone; the others keep their values
  - erasing an absent key, or the same key twice, returns 0
  - erasing the first and the last keys leaves the middle ones
*/
bool
tests_enum_map_erase_by_key()
{
    em_map m = em_filled();

    D_EM_CHECK(m.erase(em_colour::green) == 1);
    D_EM_CHECK(m.size() == 3);
    D_EM_CHECK(!m.contains(em_colour::green));
    D_EM_CHECK(m.at(em_colour::red) == 1);
    D_EM_CHECK(m.at(em_colour::blue) == 3);
    D_EM_CHECK(m.at(em_colour::cyan) == 4);

    D_EM_CHECK(m.erase(em_colour::green) == 0);
    D_EM_CHECK(m.erase(em_colour::black) == 0);
    D_EM_CHECK(m.size() == 3);

    D_EM_CHECK(m.erase(em_colour::red) == 1);
    D_EM_CHECK(m.erase(em_colour::cyan) == 1);
    D_EM_CHECK(m.size() == 1);
    D_EM_CHECK(m.at(em_colour::blue) == 3);

    return true;
}

/*
tests_enum_map_erase_by_position
  erase(position) removes the entry there.
  Tests the following:
  - erasing at find(key) removes that key and returns the next position
  - erasing at begin() removes the first entry
  - erasing every entry from begin() empties the map, ending at end()
*/
bool
tests_enum_map_erase_by_position()
{
    em_map m = em_filled();

    auto next = m.erase(em_map::const_iterator(m.find(em_colour::green)));

    D_EM_CHECK(next != m.end());
    D_EM_CHECK(next->first == em_colour::blue);
    D_EM_CHECK(!m.contains(em_colour::green));
    D_EM_CHECK(m.size() == 3);

    auto first_key = m.begin()->first;

    m.erase(m.cbegin());

    D_EM_CHECK(!m.contains(first_key));
    D_EM_CHECK(m.size() == 2);

    auto it = m.erase(m.cbegin());

    it = m.erase(em_map::const_iterator(it));

    D_EM_CHECK(it == m.end());
    D_EM_CHECK(m.empty());

    return true;
}

/*
tests_enum_map_erase_then_reuse
  An emptied map takes the same keys again.
  Tests the following:
  - after every key is erased, inserting them again gives the new values
  - after clear(), operator[] default-inserts again
  - erasing between inserts keeps each key once
*/
bool
tests_enum_map_erase_then_reuse()
{
    em_map m = em_filled();

    for (auto key : { em_colour::red,
                      em_colour::green,
                      em_colour::blue,
                      em_colour::cyan })
    {
        D_EM_CHECK(m.erase(key) == 1);
    }

    D_EM_CHECK(m.empty());

    m.insert(em_colour::blue,
             30);
    m.insert(em_colour::red,
             10);

    D_EM_CHECK(m.size() == 2);
    D_EM_CHECK(m.at(em_colour::blue) == 30);
    D_EM_CHECK(m.at(em_colour::red) == 10);

    m.clear();

    D_EM_CHECK(m[em_colour::black] == 0);
    D_EM_CHECK(m.size() == 1);

    m.erase(em_colour::black);
    m[em_colour::black] = 5;
    m.erase(em_colour::black);
    m[em_colour::black] = 6;

    D_EM_CHECK(m.size() == 1);
    D_EM_CHECK(m.at(em_colour::black) == 6);

    return true;
}

NS_END  // testing
NS_END  // djinterp
