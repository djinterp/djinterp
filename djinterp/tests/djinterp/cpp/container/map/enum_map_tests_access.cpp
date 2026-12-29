/*******************************************************************************
* djinterp [container]                                 enum_map_tests_access.cpp
*
* enum_map.hpp: building a DEnumMap and reading it - the constructors,
* insert(entry) and insert(key, value), operator[], and the lookups.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/map/enum_map_tests_access.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <vector>  // std::vector
// djinterp
#include "enum_map_tests.hpp"  // D_EM_CHECK, the declarations
#include <djinterp/cpp/container/map/enum_map.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{

namespace dm = ::djinterp::container::map;

// em_map
//   alias: the map under test, over its default backing.
using em_map = dm::DEnumMap<em_colour, int>;

}   // namespace

/*
tests_enum_map_construction
  The constructors and make_enum_map build the entries given.
  Tests the following:
  - a default-constructed map is empty
  - a list builds one entry per distinct key, the first value of a key kept
  - a range of entries builds the same map as the list
  - a copy compares equal to its source
  - make_enum_map builds the same map as the constructor
*/
bool
tests_enum_map_construction()
{
    em_map empty;

    D_EM_CHECK(empty.empty());
    D_EM_CHECK(empty.size() == 0);

    em_map listed{ { em_colour::red,   1 },
                   { em_colour::green, 2 },
                   { em_colour::red,   9 } };

    D_EM_CHECK(listed.size() == 2);
    D_EM_CHECK(listed.at(em_colour::red) == 1);
    D_EM_CHECK(listed.at(em_colour::green) == 2);

    std::vector<dm::DEnumEntry<em_colour, int>> entries{
        { em_colour::red,   1 },
        { em_colour::green, 2 } };
    em_map ranged(entries.begin(),
                  entries.end());

    D_EM_CHECK(ranged == listed);

    em_map copied(listed);

    D_EM_CHECK(copied == listed);

    auto made = dm::make_enum_map<em_colour, int>({ { em_colour::red,   1 },
                                                    { em_colour::green, 2 } });

    D_EM_CHECK(made == listed);

    return true;
}

/*
tests_enum_map_insert
  insert in both forms adds a new key and refuses a present one.
  Tests the following:
  - insert(entry) of a new key reports an insertion and points at the entry
  - insert(entry) of a present key reports none and keeps the old value
  - insert(key, value) of a new key reports an insertion
  - insert(key, value) of a present key reports none and keeps the value
*/
bool
tests_enum_map_insert()
{
    em_map m;

    auto first = m.insert(dm::DEnumEntry<em_colour, int>(em_colour::blue,
                                                         3));

    D_EM_CHECK(first.m_inserted);
    D_EM_CHECK(first.m_iterator->first == em_colour::blue);
    D_EM_CHECK(first.m_iterator->second == 3);

    auto again = m.insert(dm::DEnumEntry<em_colour, int>(em_colour::blue,
                                                         7));

    D_EM_CHECK(!again.m_inserted);
    D_EM_CHECK(m.at(em_colour::blue) == 3);

    auto pair_form = m.insert(em_colour::cyan,
                              4);

    D_EM_CHECK(pair_form.m_inserted);
    D_EM_CHECK(m.at(em_colour::cyan) == 4);

    auto pair_again = m.insert(em_colour::cyan,
                               8);

    D_EM_CHECK(!pair_again.m_inserted);
    D_EM_CHECK(m.at(em_colour::cyan) == 4);
    D_EM_CHECK(m.size() == 2);

    return true;
}

/*
tests_enum_map_index_operator
  operator[] reads a present key and default-inserts an absent one.
  Tests the following:
  - on an absent key it inserts a value-initialized value and returns it
  - the returned reference writes the stored value
  - on a present key it returns that key's value and inserts nothing
*/
bool
tests_enum_map_index_operator()
{
    em_map m;

    D_EM_CHECK(m[em_colour::green] == 0);
    D_EM_CHECK(m.size() == 1);

    m[em_colour::green] = 12;

    D_EM_CHECK(m.at(em_colour::green) == 12);
    D_EM_CHECK(m[em_colour::green] == 12);
    D_EM_CHECK(m.size() == 1);

    return true;
}

/*
tests_enum_map_lookup
  find, contains, count and at read the entries by key.
  Tests the following:
  - find of a present key reaches its entry; of an absent key, end()
  - contains and count agree with find
  - at returns the value, and writes it through the non-const form
*/
bool
tests_enum_map_lookup()
{
    em_map m{ { em_colour::red,  1 },
              { em_colour::blue, 3 } };
    const em_map& view = m;

    D_EM_CHECK(m.find(em_colour::blue) != m.end());
    D_EM_CHECK(m.find(em_colour::blue)->second == 3);
    D_EM_CHECK(m.find(em_colour::cyan) == m.end());
    D_EM_CHECK(view.find(em_colour::red) != view.end());

    D_EM_CHECK(m.contains(em_colour::red));
    D_EM_CHECK(!m.contains(em_colour::cyan));
    D_EM_CHECK(m.count(em_colour::red) == 1);
    D_EM_CHECK(m.count(em_colour::cyan) == 0);

    m.at(em_colour::red) = 10;

    D_EM_CHECK(view.at(em_colour::red) == 10);

    return true;
}

NS_END  // testing
NS_END  // djinterp
