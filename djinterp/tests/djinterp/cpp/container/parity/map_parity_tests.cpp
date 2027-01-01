/*******************************************************************************
* djinterp [container]                                      map_parity_tests.cpp
*
*   C's enum map and registry against C++'s. C's enum map keeps pointers in an
* array sorted by key, and C++'s DEnumMap lays a map over any container; C's
* registry finds rows by the string each begins with, through a lookup of its
* own, and C++'s DRegistry keeps its records in key order. Each pair is run
* through the same random calls and compared after every one.
*   Aliases, freezing and batches of rows are C's alone. They are run too, held
* to a std::map of what each alias stands for, since they change the lookup
* everything else depends on.
*   In DTest's C face, built at C++17 and C++23.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/map_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <algorithm>    // std::sort
#include <cstddef>      // std::size_t
#include <cstdio>       // std::printf, std::snprintf
#include <map>          // std::map
#include <random>       // std::mt19937
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/map/min_enum_map.h"  // dj_min_enum_map
#include "../../../../../inc/djinterp/c/container/registry/registry.h"  // dj_registry
#include "../../../../../inc/djinterp/cpp/container/map/enum_map.hpp"  // DEnumMap
#include "../../../../../inc/djinterp/cpp/container/registry/registry.hpp"  // DRegistry
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint8_t


NS_DJINTERP
NS_TESTING

namespace
{
    // the keys of the enum maps
    enum class DColour
    {
        red, orange, yellow, green, cyan, blue, violet, brown, black, white
    };

    constexpr int COLOURS = 10;

    // C++'s enum map over a vector, its default, and over a map
    using flat_map = container::map::DEnumMap<DColour, int>;
    using tree_map = container::map::DEnumMap<DColour, int,
                                              std::map<DColour, int> >;
    using pairs    = std::vector<std::pair<int, int> >;

    // the values C's map points at: one for each number
    int VALUES[64];

    // c_pairs
    //   function: what C's map holds, in its order.
    pairs
    c_pairs(
        const struct dj_min_enum_map* _map
    )
    {
        pairs out;

        for (std::size_t i = 0; i < _map->count; ++i)
        {
            out.push_back(std::make_pair(
                _map->entries[i].key,
                *static_cast<const int*>(_map->entries[i].value)));
        }

        return out;
    }

    // cpp_pairs
    //   function: what C++'s holds. Over a vector it is in the order put in, so
    // it is sorted here; over a map it is in C's order by itself.
    template<typename Map>
    pairs
    cpp_pairs(
        const Map& _map
    )
    {
        pairs out;

        for (const auto& entry : _map)
        {
            out.push_back(std::make_pair(static_cast<int>(entry.first),
                                         entry.second));
        }

        if (std::is_same<Map, flat_map>::value)
        {
            std::sort(out.begin(),
                      out.end());
        }

        return out;
    }

    // row
    //   struct: a registry's row: its key, and a value.
    struct row
    {
        const char* key;
        int         value;
    };

    // DLess
    //   struct: the order of keys, their case counted or not.
    struct DLess
    {
        bool case_sensitive;

        // lowered
        //   method: the text with its ASCII capitals made small.
        static
        std::string lowered(
            std::string _text
        )
        {
            for (char& letter : _text)
            {
                if ( (letter >= 'A') &&
                     (letter <= 'Z') )
                {
                    letter = static_cast<char>(letter - 'A' + 'a');
                }
            }

            return _text;
        }

        // operator()
        //   method: the order the C face is given, case counted or not.
        bool operator()(
            const std::string& _a,
            const std::string& _b
        ) const
        {
            return (case_sensitive) ? (_a < _b)
                                    : (lowered(_a) < lowered(_b));
        }
    };

    using records = DRegistry<DKvPair<std::string, int>, DKvKey, DKvValue,
                              DLess, true, true>;

    // names
    //   function: the keys and aliases there are, which outlive every registry.
    // Every third is another's in capitals.
    const std::vector<std::string>&
    names()
    {
        static std::vector<std::string> out;

        if (out.empty())
        {
            for (int i = 0; i < 24; ++i)
            {
                char text[16];  // filled before it is read

                std::snprintf(text,
                              sizeof(text),
                              ((i % 3) == 2) ? "KEY%d" : "key%d",
                              ((i % 3) == 2) ? (i - 1) : i);
                out.push_back(text);
            }
        }

        return out;
    }

    // same_records
    //   function: whether a registry of C's holds what C++'s does and finds
    // each name, key or alias, as C++'s and the aliases' own map say; where
    // not, what differs is printed.
    bool
    same_records(
        const struct dj_registry*                        _c,
        const records&                                   _cpp,
        const std::map<std::string, std::string, DLess>& _aliases,
        const char*                                      _after,
        unsigned                                         _seed,
        unsigned                                         _step
    )
    {
        const char* what = D_NULLPTR;

        if (d_registry_count(_c) != _cpp.size())
        {
            what = "the number of rows";
        }
        else if (d_registry_alias_count(_c) != _aliases.size())
        {
            what = "the number of aliases";
        }

        for (std::size_t i = 0;
             ( (!what) &&
               (i < names().size()) );
             ++i)
        {
            const std::string& name  = names()[i];
            const auto         alias = _aliases.find(name);
            const int* const   value =
                _cpp.try_get((alias == _aliases.end()) ? name : alias->second);
            void*              found = D_NULLPTR;
            const bool         has   =
                (d_container_code(d_registry_get(_c,
                                                 name.c_str(),
                                                 &found)) ==
                 D_CONTAINER_STATUS_OK);

            if ( (has != (value != D_NULLPTR)) ||
                 (has != (d_container_code(d_registry_contains(_c,
                                                               name.c_str())) ==
                          D_CONTAINER_STATUS_OK)) )
            {
                what = "whether a name is there";
            }
            else if ( (has) &&
                      (static_cast<const row*>(found)->value != *value) )
            {
                what = "a row's value";
            }
        }

        // the rows' own keys, put in order, are C++'s
        std::vector<std::string> c_keys;
        std::vector<std::string> cpp_keys;

        for (std::size_t i = 0; i < d_registry_count(_c); ++i)
        {
            void* at = D_NULLPTR;

            d_registry_at(_c,
                          i,
                          &at);
            c_keys.push_back(static_cast<const row*>(at)->key);
        }

        for (const auto& record : _cpp)
        {
            cpp_keys.push_back(record.key);
        }

        std::sort(c_keys.begin(),
                  c_keys.end(),
                  _aliases.key_comp());

        if ( (!what) &&
             (c_keys != cpp_keys) )
        {
            what = "the keys";
        }

        if (what)
        {
            std::printf("  seed %u, step %u, after %s: %s differ\n",
                        _seed,
                        _step,
                        _after,
                        what);
        }

        return (what == D_NULLPTR);
    }

    // registry_script
    //   function: one random script on both registries; whether they agreed
    // throughout.
    bool
    registry_script(
        unsigned _seed,
        bool     _case_sensitive
    )
    {
        const DLess                               less = { _case_sensitive };
        std::map<std::string, std::string, DLess> aliases(less);
        std::mt19937                              random(_seed);
        struct dj_registry*                       c = D_NULLPTR;
        records                                   cpp(DKvKey{},
                                                      DKvValue{},
                                                      less);
        bool                                      frozen = false;
        bool                                      ok     = true;

        if (d_container_code(d_registry_new(sizeof(row),
                                            &c)) != D_CONTAINER_STATUS_OK)
        {
            return false;
        }

        if (!_case_sensitive)
        {
            c->flags = static_cast<uint8_t>(
                           c->flags | D_REGISTRY_FLAG_CASE_INSENSITIVE);
        }

        // canonical
        //   the key a name stands for
        const auto canonical = [&aliases](const std::string& _name)
        {
            const auto at = aliases.find(_name);

            return (at == aliases.end()) ? _name : at->second;
        };

        // forget
        //   a row's aliases go with it
        const auto forget = [&aliases, &less](const std::string& _key)
        {
            auto at = aliases.begin();

            while (at != aliases.end())
            {
                const bool its = ( (!less(at->second,
                                          _key)) &&
                                   (!less(_key,
                                          at->second)) );

                if (its)
                {
                    at = aliases.erase(at);
                }
                else
                {
                    ++at;
                }
            }
        };

        for (unsigned step = 0;
             ( (ok) &&
               (step < 220u) );
             ++step)
        {
            const std::string& name  = names()[random() % names().size()];
            const std::string& other = names()[random() % names().size()];
            const int          value = static_cast<int>(random() % 100u);
            const row          given = { name.c_str(), value };
            const char*        after = "";
            const bool         taken = ( (cpp.contains(name)) ||
                                         (aliases.count(name) != 0u) );
            int                status   = D_CONTAINER_STATUS_OK;
            int                expected = D_CONTAINER_STATUS_OK;

            switch (random() % 16u)
            {
                case 0: case 1: case 2: case 3: case 4:
                    after    = "add";
                    status   = d_container_code(d_registry_add(c,
                                                               &given));
                    expected = (frozen) ? D_CONTAINER_STATUS_FROZEN
                                        : ((taken)
                                               ? D_CONTAINER_STATUS_DUPLICATE
                                               : D_CONTAINER_STATUS_OK);

                    if (expected == D_CONTAINER_STATUS_OK)
                    {
                        cpp.insert(name,
                                   value);
                    }

                    break;
                case 5:
                    after    = "set";
                    status   = d_container_code(d_registry_set(c,
                                                               name.c_str(),
                                                               &given));
                    expected = (frozen) ? D_CONTAINER_STATUS_FROZEN
                                        : ((taken) ? D_CONTAINER_STATUS_OK
                                                   : D_CONTAINER_STATUS_NO);

                    if (expected == D_CONTAINER_STATUS_OK)
                    {
                        cpp.set(canonical(name),
                                value);
                    }

                    break;
                case 6: case 7:
                    // a name that isn't there is told of first, frozen or not
                    after    = "remove";
                    status   =
                        d_container_code(d_registry_remove(c,
                                                           name.c_str()));
                    expected = (!taken) ? D_CONTAINER_STATUS_NO
                                        : ((frozen) ? D_CONTAINER_STATUS_FROZEN
                                                    : D_CONTAINER_STATUS_OK);

                    if (expected == D_CONTAINER_STATUS_OK)
                    {
                        const std::string key = canonical(name);

                        cpp.erase(key);
                        forget(key);
                    }

                    break;
                case 8: case 9: case 10:
                {
                    const bool has = ( (cpp.contains(other)) ||
                                       (aliases.count(other) != 0u) );

                    after    = "add_alias";
                    status   =
                        d_container_code(d_registry_add_alias(c,
                                                              other.c_str(),
                                                              name.c_str()));
                    expected = (frozen)
                                   ? D_CONTAINER_STATUS_FROZEN
                                   : ((!has) ? D_CONTAINER_STATUS_NO
                                             : ((taken)
                                                ? D_CONTAINER_STATUS_DUPLICATE
                                                : D_CONTAINER_STATUS_OK));

                    if (expected == D_CONTAINER_STATUS_OK)
                    {
                        aliases[name] = canonical(other);
                    }

                    break;
                }
                case 11:
                    after    = "remove_alias";
                    status   =
                        d_container_code(d_registry_remove_alias(c,
                                                                 name.c_str()));
                    expected = (frozen)
                                   ? D_CONTAINER_STATUS_FROZEN
                                   : ((!taken)
                                      ? D_CONTAINER_STATUS_NO
                                      : ((aliases.count(name) == 0u)
                                         ? D_CONTAINER_STATUS_INVALID_ARGUMENT
                                         : D_CONTAINER_STATUS_OK));

                    if (expected == D_CONTAINER_STATUS_OK)
                    {
                        aliases.erase(name);
                    }

                    break;
                case 12:
                {
                    const row   batch[2] = { given, { other.c_str(), value } };
                    const bool  all      = ((random() % 2u) == 0u);
                    std::size_t added    = 99u;
                    std::size_t good     = 0u;
                    records     tried    = cpp;

                    after  = (all) ? "a batch, all or nothing"
                                   : "a batch, one at a time";
                    status = d_container_code(d_registry_add_rows_with(
                        c,
                        batch,
                        2u,
                        (all) ? D_CONTAINER_BATCH_ATOMIC
                              : D_CONTAINER_BATCH_PARTIAL,
                        &added));

                    // the rows go in until one is there already
                    while ( (!frozen)                           &&
                            (good < 2u)                         &&
                            (!tried.contains(batch[good].key))  &&
                            (aliases.count(batch[good].key) == 0u) )
                    {
                        tried.insert(std::string(batch[good].key),
                                     value);
                        ++good;
                    }

                    expected = (frozen) ? D_CONTAINER_STATUS_FROZEN
                                        : ((good == 2u)
                                               ? D_CONTAINER_STATUS_OK
                                               : D_CONTAINER_STATUS_DUPLICATE);

                    if ( (all) &&
                         (good != 2u) )
                    {
                        good = 0u;
                    }
                    else
                    {
                        cpp = tried;
                    }

                    if (added != good)
                    {
                        std::printf("  seed %u, step %u: %s added %lu rows, "
                                    "not %lu\n",
                                    _seed,
                                    step,
                                    after,
                                    static_cast<unsigned long>(added),
                                    static_cast<unsigned long>(good));
                        ok = false;
                    }

                    break;
                }
                case 13:
                {
                    struct dj_registry* copy = D_NULLPTR;

                    // frozen if the first was
                    after  = "a copy";
                    status = d_container_code(d_registry_new_copy(c,
                                                                  &copy));
                    d_registry_free(c);
                    c = copy;
                    break;
                }
                case 14:
                    after = "freezing or thawing";

                    // two steps in three are spent thawed
                    if (frozen)
                    {
                        d_registry_thaw(c);
                        frozen = false;
                    }
                    else if ((random() % 2u) == 0u)
                    {
                        d_registry_freeze(c);
                        frozen = true;
                    }

                    break;
                default:
                    if ((random() % 8u) == 0u)
                    {
                        after = "clear";
                        d_registry_clear(c);

                        if (!frozen)
                        {
                            cpp.clear();
                            aliases.clear();
                        }
                    }
                    else if ((random() % 4u) == 0u)
                    {
                        after = "clear_aliases";
                        d_registry_clear_aliases(c);

                        if (!frozen)
                        {
                            aliases.clear();
                        }
                    }
                    else
                    {
                        after = "sorting and shrinking";
                        d_registry_sort_lookup(c);
                        d_registry_shrink_to_fit(c);
                    }

                    break;
            }

            if (status != expected)
            {
                std::printf("  seed %u, step %u: %s gave %d, not %d\n",
                            _seed,
                            step,
                            after,
                            status,
                            expected);
                ok = false;
            }

            ok = same_records(c,
                              cpp,
                              aliases,
                              after,
                              _seed,
                              step) && ok;
        }

        d_registry_free(c);

        return ok;
    }

    // enum_map_script
    //   function: one random script on both enum maps; whether they agreed
    // throughout.
    template<typename Map>
    bool
    enum_map_script(
        unsigned _seed
    )
    {
        std::mt19937            random(_seed);
        struct dj_min_enum_map* c   = D_NULLPTR;
        Map                     cpp;
        bool                    ok  = true;

        if (d_container_code(d_min_enum_map_new(&c)) != D_CONTAINER_STATUS_OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 200u) );
             ++step)
        {
            const int     key   = static_cast<int>(random() % COLOURS);
            const DColour cpp_k = static_cast<DColour>(key);
            const int     value = static_cast<int>(random() % 64u);
            const char*   after = "";

            switch (random() % 8u)
            {
                case 0: case 1: case 2:
                    after = "put";
                    ok    = (d_container_code(
                                 d_min_enum_map_put(c,
                                                    key,
                                                    &VALUES[value])) ==
                             D_CONTAINER_STATUS_OK);
                    cpp.insert_or_assign(cpp_k,
                                         value);
                    break;
                case 3: case 4:
                {
                    const bool had = (d_container_code(
                                          d_min_enum_map_remove(c,
                                                                key)) ==
                                      D_CONTAINER_STATUS_OK);

                    after = "remove";
                    ok    = (had == (cpp.erase(cpp_k) == 1u));
                    break;
                }
                case 5:
                {
                    // the other map's keys, and which wins where both have one
                    const bool              overwrite = ((random() % 2u) == 0u);
                    struct dj_min_enum_map* other     = D_NULLPTR;

                    after = "merge";
                    d_min_enum_map_new(&other);

                    for (unsigned left = random() % 6u; left > 0u; --left)
                    {
                        const int k = static_cast<int>(random() % COLOURS);
                        const int v = static_cast<int>(random() % 64u);

                        d_min_enum_map_put(other,
                                           k,
                                           &VALUES[v]);
                    }

                    for (const auto& entry : c_pairs(other))
                    {
                        const DColour k = static_cast<DColour>(entry.first);

                        if (overwrite)
                        {
                            cpp.insert_or_assign(k,
                                                 entry.second);
                        }
                        else if (!cpp.contains(k))
                        {
                            cpp[k] = entry.second;
                        }
                    }

                    ok = (d_container_code(d_min_enum_map_merge(c,
                                                                other,
                                                                overwrite)) ==
                          D_CONTAINER_STATUS_OK);
                    d_min_enum_map_free(other);
                    break;
                }
                case 6:
                {
                    struct dj_min_enum_map* copy = D_NULLPTR;

                    after = "a copy";
                    ok    = (d_container_code(d_min_enum_map_new_copy(c,
                                                                      &copy)) ==
                             D_CONTAINER_STATUS_OK);
                    d_min_enum_map_free(c);
                    c = copy;
                    break;
                }
                default:
                    if ((random() % 6u) == 0u)
                    {
                        after = "clear";
                        d_min_enum_map_clear(c);
                        cpp.clear();
                    }

                    break;
            }

            if (!ok)
            {
                std::printf("  seed %u, step %u: %s answered otherwise\n",
                            _seed,
                            step,
                            after);
                break;
            }

            // the same keys, in the same order, with the same values
            ok = ( (c_pairs(c) == cpp_pairs(cpp)) &&
                   (d_min_enum_map_count(c) == cpp.size()) );

            for (int k = 0; k < COLOURS; ++k)
            {
                void*      found = D_NULLPTR;
                const bool has   = (d_container_code(
                                        d_min_enum_map_get(c,
                                                           k,
                                                           &found)) ==
                                    D_CONTAINER_STATUS_OK);
                const auto at    = cpp.find(static_cast<DColour>(k));

                ok = ( (ok)                              &&
                       (has == (at != cpp.cend()))       &&
                       (has == (d_container_code(d_min_enum_map_contains(c,
                                                                         k)) ==
                                D_CONTAINER_STATUS_OK))  &&
                       ( (!has) ||
                         (*static_cast<const int*>(found) == at->second) ) );
            }

            if (!ok)
            {
                std::printf("  seed %u, step %u: the maps differ after %s\n",
                            _seed,
                            step,
                            after);
            }
        }

        d_min_enum_map_free(c);

        return ok;
    }
}


//==============================================================================
// 1.  THE ENUM MAPS
//==============================================================================

/*
tests_map_parity_enum_map
  Runs the enum maps through 240 random scripts, half of them with C++'s laid
over a vector and half over a map: putting, removing, merging either way,
copying and clearing.
  Tests the following:
  - the same keys in the same order with the same values after every call
  - the same answers about every key
*/
static
bool
tests_map_parity_enum_map()
{
    for (int i = 0; i < 64; ++i)
    {
        VALUES[i] = i;
    }

    for (unsigned seed = 1; seed <= 120u; ++seed)
    {
        D_TEST_REQUIRE(enum_map_script<flat_map>(seed));
        D_TEST_REQUIRE(enum_map_script<tree_map>(seed));
    }

    return true;
}


//==============================================================================
// 2.  THE REGISTRIES
//==============================================================================

/*
tests_map_parity_registry
  Runs the registries through 160 random scripts, half of them with keys whose
case counts: adding, setting, removing by key or alias, aliases added and
removed, batches of rows both ways, copying, freezing, sorting and clearing.
  Tests the following:
  - the status of every call
  - the same rows after every one
  - every name finding the same row, by key or by alias
*/
static
bool
tests_map_parity_registry()
{
    for (unsigned seed = 1; seed <= 80u; ++seed)
    {
        D_TEST_REQUIRE(registry_script(seed,
                                       true));
        D_TEST_REQUIRE(registry_script(seed,
                                       false));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ENUM_MAPS[] =
    {
        D_TEST_CASE(tests_map_parity_enum_map,
                    "random scripts of puts, removals and merges")
    };
    static const struct dj_test_case_spec REGISTRIES[] =
    {
        D_TEST_CASE(tests_map_parity_registry,
                    "random scripts of rows, aliases and batches")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "enum map",
          "a dj_min_enum_map and a DEnumMap, step by step",
          ENUM_MAPS,
          sizeof(ENUM_MAPS) / sizeof(ENUM_MAPS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "registry",
          "a dj_registry and a DRegistry, step by step",
          REGISTRIES,
          sizeof(REGISTRIES) / sizeof(REGISTRIES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "map",
        "C's enum map and registry against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "map parity",
                              modules,
                              1);
}
