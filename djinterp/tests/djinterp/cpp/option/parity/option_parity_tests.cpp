/*******************************************************************************
* djinterp [option]                                      option_parity_tests.cpp
*
*   C's option sets against C++'s. A C set is cells and bytes, filled while the
* program runs; a C++ set is a type, and what is done to it is worked out while
* it is compiled, with a second half that works on maps at run time. Neither is
* made from the other, and the two are to give the same answers.
*   The first tests make their sets from a number: the same number gives the
* type and the cells the same keys, in the same order, with the same values.
* Every operation both have is run on each pair and the two results are compared
* key for key, order included. The others put the run-time half on random maps.
*   Two of the ready-made policies share a name and are not the same, as each
* side says of itself: C's keep also takes the keys only the delta has, and
* C++'s DOverrideKeep does not. tests_option_parity_keep holds each to what it
* does.
*   In DTest's C face, built at C++17, C++20 and C++23.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/option/parity/option_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::printf
#include <random>       // std::mt19937
#include <tuple>        // std::tuple
#include <type_traits>  // std::integral_constant
#include <utility>      // std::index_sequence, std::make_index_sequence
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/option/option.h"  // C's option
#include "../../../../../inc/djinterp/c/option/option_diff.h"  // C's diff
#include "../../../../../inc/djinterp/c/option/option_override.h"  // C's override
#include "../../../../../inc/djinterp/c/option/option_set.h"  // C's set
#include "../../../../../inc/djinterp/cpp/option/option_diff.hpp"  // C++'s diff
#include "../../../../../inc/djinterp/cpp/option/option_override.hpp"  // C++'s override
#include "../../../../../inc/djinterp/cpp/option/option_set.hpp"  // C++'s set
#include "../../../../../inc/djinterp/cpp/option/option_set_compare.hpp"  // C++'s compare
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TESTING

namespace
{
    // no value: an option that is a key alone
    constexpr int UNARY = -1;

    // the keys a set may have, and the pairs of sets that are made
    constexpr std::size_t KEY_COUNT  = 6;
    constexpr std::size_t PAIR_COUNT = 96;

    // DEntry
    //   struct: an option as both sides are read back: its key and its value.
    struct DEntry
    {
        int key;
        int value;

        bool
        operator==(
            const DEntry& _other
        ) const
        {
            return ( (key == _other.key) && (value == _other.value) );
        }
    };

    using entries = std::vector<DEntry>;
    using keys    = std::vector<int>;

    // mix
    //   function: a number made from two others, at compile time too.
    constexpr unsigned
    mix(
        unsigned _a,
        unsigned _b
    )
    {
        unsigned x = (_a * 2654435761u) ^ (_b * 40503u + 0x9E3779B9u);

        x ^= (x >> 15);
        x *= 2246822519u;
        x ^= (x >> 13);

        return x;
    }

    // DPlan
    //   struct: the options a number stands for: which keys, in which order,
    // with which values.
    struct DPlan
    {
        int         key[KEY_COUNT];
        int         value[KEY_COUNT];
        std::size_t count;
    };

    // plan
    //   function: the plan of one number. About half the keys are in it, some
    // of them with no value, the values from so few that many are equal.
    constexpr DPlan
    plan(
        unsigned _seed
    )
    {
        DPlan out                = {};
        int   order[KEY_COUNT]   = {};

        for (std::size_t i = 0; i < KEY_COUNT; ++i)
        {
            order[i] = static_cast<int>(i);
        }

        for (std::size_t i = KEY_COUNT; i > 1; --i)
        {
            const std::size_t at   = mix(_seed, static_cast<unsigned>(i)) % i;
            const int         held = order[i - 1];

            order[i - 1] = order[at];
            order[at]    = held;
        }

        for (std::size_t i = 0; i < KEY_COUNT; ++i)
        {
            const unsigned what = mix(_seed + 7919u,
                                      static_cast<unsigned>(order[i]));

            if ((what % 5u) < 3u)
            {
                out.key[out.count]   = order[i];
                out.value[out.count] = static_cast<int>((what >> 8) % 4u) - 1;
                ++out.count;
            }
        }

        return out;
    }

    // DValue
    //   type: a value as an option's argument.
    template<int V>
    using DValue = std::integral_constant<int, V>;

    // option_of
    //   trait: the option of one place in a plan.
    template<int  Key,
             int  Value>
    struct option_of
    {
        using type = DOption<Key, DValue<Value> >;
    };

    template<int Key>
    struct option_of<Key, UNARY>
    {
        using type = DOption<Key>;
    };

    // set_of
    //   trait: the set of a number.
    template<unsigned Seed,
             typename Places = std::make_index_sequence<plan(Seed).count> >
    struct set_of;

    template<unsigned       Seed,
             std::size_t... I>
    struct set_of<Seed, std::index_sequence<I...> >
    {
        static constexpr DPlan PLAN = plan(Seed);

        using type = DOptionSet<
            typename option_of<PLAN.key[I], PLAN.value[I]>::type...>;
    };

    // carried
    //   trait: what an option carries, as option_diff.hpp asks for it.
    template<typename Opt>
    struct carried;

    template<auto Key>
    struct carried<DOption<Key> >
    {
        using type = DValueAbsent;

        static constexpr int value = UNARY;
    };

    template<auto Key,
             int  V>
    struct carried<DOption<Key, DValue<V> > >
    {
        using type = DValuePresent<V>;

        static constexpr int value = V;
    };

    // read
    //   function: a C++ set's options, in its order.
    template<typename... Opts>
    entries
    read_tuple(
        std::tuple<Opts...>*
    )
    {
        return entries{ DEntry{ static_cast<int>(Opts::key),
                                carried<Opts>::value }... };
    }

    template<typename Set>
    entries
    read()
    {
        return read_tuple(static_cast<typename Set::flat_options_t*>(nullptr));
    }

    // read_keys
    //   function: a key list's keys, in its order.
    template<auto... Keys>
    keys
    read_keys(
        DKeyList<Keys...>
    )
    {
        return keys{ static_cast<int>(Keys)... };
    }

    // DCSet
    //   class: a C set with storage of its own.
    class DCSet
    {
    public:
        DCSet()
        {
            set = d_option_set_view(m_options,
                                    m_values,
                                    2u * KEY_COUNT,
                                    sizeof(m_values));
        }

        explicit
        DCSet(
            const DPlan& _plan
        )
            : DCSet()
        {
            for (std::size_t i = 0; i < _plan.count; ++i)
            {
                add(_plan.key[i], _plan.value[i]);
            }
        }

        explicit
        DCSet(
            const entries& _entries
        )
            : DCSet()
        {
            for (const DEntry& entry : _entries)
            {
                add(entry.key, entry.value);
            }
        }

        DCSet(const DCSet&) = delete;
        DCSet& operator=(const DCSet&) = delete;

        void
        add(
            int _key,
            int _value
        )
        {
            const re_std::uint64_t key = static_cast<re_std::uint64_t>(_key);

            if (_value == UNARY)
            {
                d_option_set_add_unary(&set, key, KEY_TYPE);

                return;
            }

            d_option_set_add(&set,
                             key,
                             KEY_TYPE,
                             VALUE_TYPE,
                             static_cast<re_std::uint32_t>(sizeof(int)),
                             static_cast<re_std::uint32_t>(alignof(int)));
            d_option_set_set(&set, key, &_value, sizeof(_value));

            return;
        }

        entries
        read() const
        {
            entries out;

            for (re_std::uint32_t i = 0; i < d_option_set_size(&set); ++i)
            {
                const struct dj_option* const option =
                    d_option_set_at_const(&set, i);
                DEntry entry = { static_cast<int>(option->key), UNARY };

                if (!d_option_is_unary(option))
                {
                    d_option_set_get(&set,
                                     option->key,
                                     &entry.value,
                                     sizeof(entry.value));
                }

                out.push_back(entry);
            }

            return out;
        }

        struct dj_option_set set;

    private:
        static constexpr dj_type_info16 KEY_TYPE   = 7;
        static constexpr dj_type_info16 VALUE_TYPE = 9;

        struct dj_option               m_options[2u * KEY_COUNT];
        alignas(8) unsigned char       m_values[2u * KEY_COUNT * 8u];
    };

    // c_keys
    //   function: the keys one of C's key operations writes.
    template<typename Operation>
    keys
    c_keys(
        Operation _operation
    )
    {
        re_std::uint64_t                 out[2u * KEY_COUNT];
        const struct dj_option_result result =
            _operation(out, static_cast<re_std::uint32_t>(2u * KEY_COUNT));
        keys                          read;

        if (!result.is_ok)
        {
            return keys{ -999 };
        }

        for (re_std::uint32_t i = 0; i < result.payload.value; ++i)
        {
            read.push_back(static_cast<int>(out[i]));
        }

        return read;
    }

    // alike
    //   function: whether two results are the same; where not, both are
    // printed.
    void
    print(
        const char*    _side,
        const entries& _entries
    )
    {
        std::printf("    %s:", _side);

        for (const DEntry& entry : _entries)
        {
            std::printf(" %d=%d", entry.key, entry.value);
        }

        std::printf("\n");

        return;
    }

    void
    print(
        const char* _side,
        const keys& _keys
    )
    {
        std::printf("    %s:", _side);

        for (const int key : _keys)
        {
            std::printf(" %d", key);
        }

        std::printf("\n");

        return;
    }

    void
    print(
        const char* _side,
        std::size_t _number
    )
    {
        std::printf("    %s: %lu\n",
                    _side,
                    static_cast<unsigned long>(_number));

        return;
    }

    template<typename Type>
    bool
    alike(
        const char* _what,
        std::size_t _pair,
        const Type& _c,
        const Type& _cpp
    )
    {
        if (_c == _cpp)
        {
            return true;
        }

        std::printf("  pair %lu, %s:\n",
                    static_cast<unsigned long>(_pair), _what);
        print("C  ", _c);
        print("C++", _cpp);

        return false;
    }

    // overridden
    //   function: C's override of two sets under a policy.
    entries
    overridden(
        const DCSet&                   _base,
        const DCSet&                   _delta,
        const struct dj_option_policy& _policy
    )
    {
        DCSet                         out;
        const struct dj_option_result result =
            d_option_set_override(&out.set, &_base.set, &_delta.set, &_policy);

        return (result.is_ok) ? out.read() : entries{ DEntry{ -999, -999 } };
    }

    // merged
    //   function: C's merge of one set into another.
    entries
    merged(
        const DPlan& _base,
        const DCSet& _delta,
        re_std::int32_t _mode
    )
    {
        DCSet                         target(_base);
        const struct dj_option_result result =
            d_option_set_merge(&target.set, &_delta.set, _mode);

        return (result.is_ok) ? target.read() : entries{ DEntry{ -999, -999 } };
    }

    // pair_sets
    //   function: whether the two sides agree on what the sets of a pair are
    // and on whether they are equal.
    template<std::size_t Pair>
    bool
    pair_sets()
    {
        constexpr unsigned base_seed  = static_cast<unsigned>(Pair);
        // every fourth pair is a set and itself, or itself in another order
        constexpr unsigned delta_seed = ((Pair % 4u) == 0u)
                                            ? base_seed
                                            : (base_seed + 5000u);

        using base  = typename set_of<base_seed>::type;
        using delta = typename set_of<delta_seed>::type;

        const DCSet c_base(plan(base_seed));
        const DCSet c_delta(plan(delta_seed));
        bool        ok = true;

        ok = alike("the base", Pair, c_base.read(), read<base>()) && ok;
        ok = alike("the delta", Pair, c_delta.read(), read<delta>()) && ok;
        ok = alike("the size",
                   Pair,
                   static_cast<std::size_t>(d_option_set_size(&c_base.set)),
                   base::size) && ok;
        ok = alike("the same keys",
                   Pair,
                   static_cast<std::size_t>(
                       d_option_set_key_equal(&c_base.set, &c_delta.set)),
                   static_cast<std::size_t>(
                       option_set_key_congruent_v<base, delta>)) && ok;
        ok = alike("the same options",
                   Pair,
                   static_cast<std::size_t>(
                       d_option_set_equal(&c_base.set, &c_delta.set,
                                          D_NULLPTR, D_NULLPTR, D_NULLPTR)),
                   static_cast<std::size_t>(
                       option_set_value_eq_v<base, delta, carried>)) && ok;
        ok = alike("the same options, by type",
                   Pair,
                   static_cast<std::size_t>(
                       d_option_set_equal(&c_base.set, &c_delta.set,
                                          D_NULLPTR, D_NULLPTR, D_NULLPTR)),
                   static_cast<std::size_t>(
                       option_set_type_congruent_v<base, delta>)) && ok;

        return ok;
    }

    // pair_differences
    //   function: whether the two sides agree on how the sets of a pair differ.
    template<std::size_t Pair>
    bool
    pair_differences()
    {
        constexpr unsigned base_seed  = static_cast<unsigned>(Pair);
        constexpr unsigned delta_seed = base_seed + 5000u;

        using base  = typename set_of<base_seed>::type;
        using delta = typename set_of<delta_seed>::type;

        const DCSet c_base(plan(base_seed));
        const DCSet c_delta(plan(delta_seed));
        bool        ok = true;

        ok = alike("the keys added",
                   Pair,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_added_keys(&c_base.set, &c_delta.set,
                                                      _out, _room);
                   }),
                   read_keys(option_set_added_keys_t<base, delta>{})) && ok;
        ok = alike("the keys removed",
                   Pair,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_removed_keys(&c_base.set,
                                                        &c_delta.set,
                                                        _out, _room);
                   }),
                   read_keys(option_set_removed_keys_t<base, delta>{})) && ok;
        ok = alike("the keys in both",
                   Pair,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_key_intersection(&c_base.set,
                                                            &c_delta.set,
                                                            _out, _room);
                   }),
                   read_keys(option_set_common_keys_t<base, delta>{})) && ok;
        ok = alike("the keys changed",
                   Pair,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_changed_keys(&c_base.set,
                                                        &c_delta.set,
                                                        _out, _room,
                                                        D_NULLPTR, D_NULLPTR,
                                                        D_NULLPTR);
                   }),
                   read_keys(option_set_changed_keys_t<base, delta,
                                                       carried>{})) && ok;
        ok = alike("the keys unchanged",
                   Pair,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_unchanged_keys(&c_base.set,
                                                          &c_delta.set,
                                                          _out, _room,
                                                          D_NULLPTR, D_NULLPTR,
                                                          D_NULLPTR);
                   }),
                   read_keys(option_set_unchanged_keys_t<base, delta,
                                                         carried>{})) && ok;

        const struct dj_option_result count =
            d_option_set_diff_count(&c_base.set, &c_delta.set,
                                    D_NULLPTR, D_NULLPTR, D_NULLPTR);

        ok = alike("how many keys differ",
                   Pair,
                   static_cast<std::size_t>(count.payload.value),
                   option_set_diff_count_v<base, delta, carried>) && ok;

        return ok;
    }

    // pair_overrides
    //   function: whether the two sides agree on one set laid over the other.
    template<std::size_t Pair>
    bool
    pair_overrides()
    {
        constexpr unsigned base_seed  = static_cast<unsigned>(Pair);
        constexpr unsigned delta_seed = base_seed + 5000u;

        using base  = typename set_of<base_seed>::type;
        using delta = typename set_of<delta_seed>::type;

        const DCSet c_base(plan(base_seed));
        const DCSet c_delta(plan(delta_seed));
        bool        ok = true;

        ok = alike("override, replace",
                   Pair,
                   overridden(c_base, c_delta, d_option_policy_replace()),
                   read<option_set_override_t<base, delta,
                                              DOverrideReplace> >()) && ok;
        ok = alike("override, subset",
                   Pair,
                   overridden(c_base, c_delta, d_option_policy_subset()),
                   read<option_set_override_t<base, delta,
                                              DOverrideSubset> >()) && ok;
        ok = alike("override, filter",
                   Pair,
                   overridden(c_base, c_delta, d_option_policy_filter()),
                   read<option_set_override_t<base, delta,
                                              DOverrideFilter> >()) && ok;

        // strict refuses an extension: C++ while it compiles, so only where
        // there is none
        if constexpr (option_set_added_keys_t<base, delta>::size == 0)
        {
            ok = alike("override, strict",
                       Pair,
                       overridden(c_base, c_delta, d_option_policy_strict()),
                       read<option_set_override_t<base, delta,
                                                  DOverrideStrict> >()) && ok;
        }
        else
        {
            ok = alike("override, strict, refused",
                       Pair,
                       overridden(c_base, c_delta, d_option_policy_strict()),
                       entries{ DEntry{ -999, -999 } }) && ok;
        }

        ok = alike("merge, overwrite",
                   Pair,
                   merged(plan(base_seed), c_delta, D_OPTION_MERGE_OVERWRITE),
                   read<diff_merge_t<base, delta,
                                     DMergeMode::overwrite> >()) && ok;
        ok = alike("merge, only new",
                   Pair,
                   merged(plan(base_seed), c_delta,
                          D_OPTION_MERGE_ADD_NEW_ONLY),
                   read<diff_merge_t<base, delta,
                                     DMergeMode::add_new_only> >()) && ok;
        ok = alike("merge, keep existing",
                   Pair,
                   merged(plan(base_seed), c_delta,
                          D_OPTION_MERGE_KEEP_EXISTING),
                   read<diff_merge_t<base, delta,
                                     DMergeMode::keep_existing> >()) && ok;

        return ok;
    }

    // all_sets, all_differences, all_overrides
    //   function: one of the functions above on every pair.
    template<std::size_t... I>
    bool
    all_sets(
        std::index_sequence<I...>
    )
    {
        bool ok = true;

        // every pair, whatever the one before it gave
        ((ok = pair_sets<I>() && ok), ...);

        return ok;
    }

    template<std::size_t... I>
    bool
    all_differences(
        std::index_sequence<I...>
    )
    {
        bool ok = true;

        // every pair, whatever the one before it gave
        ((ok = pair_differences<I>() && ok), ...);

        return ok;
    }

    template<std::size_t... I>
    bool
    all_overrides(
        std::index_sequence<I...>
    )
    {
        bool ok = true;

        // every pair, whatever the one before it gave
        ((ok = pair_overrides<I>() && ok), ...);

        return ok;
    }

    // DMap
    //   class: a map with the surface option_diff.hpp's run-time half asks for,
    // its keys in the order they were put in, as C's are.
    class DMap
    {
    public:
        using key_type    = int;
        using mapped_type = int;
        using size_type   = std::size_t;

        struct DPlace
        {
            int key;
            int value;
        };

        using iterator       = std::vector<DPlace>::iterator;
        using const_iterator = std::vector<DPlace>::const_iterator;

        const_iterator begin() const { return m_places.begin(); }
        const_iterator end() const   { return m_places.end(); }

        const_iterator
        find(
            int _key
        ) const
        {
            const_iterator at = m_places.begin();

            while ( (at != m_places.end()) && (at->key != _key) )
            {
                ++at;
            }

            return at;
        }

        bool
        contains(
            int _key
        ) const
        {
            return (find(_key) != end());
        }

        void
        insert(
            int _key,
            int _value
        )
        {
            if (!contains(_key))
            {
                m_places.push_back(DPlace{ _key, _value });
            }

            return;
        }

        void
        insert_or_assign(
            int _key,
            int _value
        )
        {
            for (DPlace& place : m_places)
            {
                if (place.key == _key)
                {
                    place.value = _value;

                    return;
                }
            }

            m_places.push_back(DPlace{ _key, _value });

            return;
        }

        entries
        read() const
        {
            entries out;

            for (const DPlace& place : m_places)
            {
                out.push_back(DEntry{ place.key, place.value });
            }

            return out;
        }

    private:
        std::vector<DPlace> m_places;
    };

    DMap
    map_of(
        const entries& _entries
    )
    {
        DMap out;

        for (const DEntry& entry : _entries)
        {
            out.insert(entry.key, entry.value);
        }

        return out;
    }

    entries
    random_entries(
        std::mt19937& _random
    )
    {
        entries out;

        for (std::size_t i = _random() % (KEY_COUNT + 1u); i > 0; --i)
        {
            const int key = static_cast<int>(_random() % (2u * KEY_COUNT));
            bool      had = false;

            for (const DEntry& entry : out)
            {
                had = had || (entry.key == key);
            }

            if (!had)
            {
                out.push_back(DEntry{ key, static_cast<int>(_random() % 3u) });
            }
        }

        return out;
    }
}

/*
tests_option_parity_sets
  Sets of the same options, as cells and as a type.
  Tests the following:
  - the options, their order and how many there are
  - whether two sets have the same keys, and the same options
*/
static
bool
tests_option_parity_sets()
{
    D_TEST_REQUIRE(all_sets(std::make_index_sequence<PAIR_COUNT>{}));

    return true;
}

/*
tests_option_parity_differences
  How one set differs from another.
  Tests the following:
  - the keys added, removed, shared, changed and unchanged, in order
  - how many differ in all
*/
static
bool
tests_option_parity_differences()
{
    D_TEST_REQUIRE(all_differences(std::make_index_sequence<PAIR_COUNT>{}));

    return true;
}

/*
tests_option_parity_overrides
  One set laid over another.
  Tests the following:
  - the policies replace, subset, filter and strict, and strict's refusal
  - the three merge modes, a key alone taking a value and a value giving way
    to a key alone among them
*/
static
bool
tests_option_parity_overrides()
{
    D_TEST_REQUIRE(all_overrides(std::make_index_sequence<PAIR_COUNT>{}));

    return true;
}

/*
tests_option_parity_keep
  The policy both call keep.
  Tests the following:
  - C's takes what only the delta has, C++'s does not
  - at a key both have, the base's option stays on both
*/
static
bool
tests_option_parity_keep()
{
    using base  = DOptionSet<DOption<1, DValue<10> >, DOption<2, DValue<20> > >;
    using delta = DOptionSet<DOption<2, DValue<21> >, DOption<3, DValue<30> > >;

    const DCSet c_base(entries{ { 1, 10 }, { 2, 20 } });
    const DCSet c_delta(entries{ { 2, 21 }, { 3, 30 } });

    D_TEST_REQUIRE((overridden(c_base, c_delta, d_option_policy_keep()) ==
                    entries{ { 1, 10 }, { 2, 20 }, { 3, 30 } }));

    using kept = option_set_override_t<base, delta, DOverrideKeep>;

    D_TEST_REQUIRE((read<kept>() == entries{ { 1, 10 }, { 2, 20 } }));

    return true;
}

/*
tests_option_parity_maps
  The run-time half, on maps, against C's sets.
  Tests the following:
  - every key operation, the count and equality
  - each merge mode, what the target holds after it and its order
*/
static
bool
tests_option_parity_maps()
{
    static const struct
    {
        DMergeMode   cpp;
        re_std::int32_t c;
    } MODES[] =
    {
        { DMergeMode::overwrite,     D_OPTION_MERGE_OVERWRITE },
        { DMergeMode::add_new_only,  D_OPTION_MERGE_ADD_NEW_ONLY },
        { DMergeMode::keep_existing, D_OPTION_MERGE_KEEP_EXISTING }
    };
    std::mt19937 random(11u);

    for (std::size_t round = 0; round < 3000u; ++round)
    {
        const entries base_entries  = random_entries(random);
        const entries delta_entries = ((round % 5u) == 0u)
                                          ? base_entries
                                          : random_entries(random);
        const DCSet   c_base(base_entries);
        const DCSet   c_delta(delta_entries);
        const DMap    base  = map_of(base_entries);
        const DMap    delta = map_of(delta_entries);
        bool          ok    = true;

        ok = alike("a map's keys", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_keys(&c_base.set, _out, _room);
                   }),
                   option_keys_in(base)) && ok;
        ok = alike("a map's keys added", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_added_keys(&c_base.set, &c_delta.set,
                                                      _out, _room);
                   }),
                   option_added_keys(base, delta)) && ok;
        ok = alike("a map's keys removed", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_removed_keys(&c_base.set,
                                                        &c_delta.set,
                                                        _out, _room);
                   }),
                   option_removed_keys(base, delta)) && ok;
        ok = alike("the keys two maps share", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_key_intersection(&c_base.set,
                                                            &c_delta.set,
                                                            _out, _room);
                   }),
                   option_common_keys(base, delta)) && ok;
        ok = alike("a map's keys changed", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_changed_keys(&c_base.set,
                                                        &c_delta.set,
                                                        _out, _room,
                                                        D_NULLPTR, D_NULLPTR,
                                                        D_NULLPTR);
                   }),
                   option_changed_keys(base, delta)) && ok;
        ok = alike("a map's keys unchanged", round,
                   c_keys([&](re_std::uint64_t* _out, re_std::uint32_t _room)
                   {
                       return d_option_set_unchanged_keys(&c_base.set,
                                                          &c_delta.set,
                                                          _out, _room,
                                                          D_NULLPTR, D_NULLPTR,
                                                          D_NULLPTR);
                   }),
                   option_unchanged_keys(base, delta)) && ok;
        ok = alike("how many keys of two maps differ", round,
                   static_cast<std::size_t>(
                       d_option_set_diff_count(&c_base.set, &c_delta.set,
                                               D_NULLPTR, D_NULLPTR,
                                               D_NULLPTR).payload.value),
                   option_diff_count(base, delta)) && ok;
        ok = alike("two maps equal", round,
                   static_cast<std::size_t>(
                       d_option_set_equal(&c_base.set, &c_delta.set,
                                          D_NULLPTR, D_NULLPTR, D_NULLPTR)),
                   static_cast<std::size_t>(
                       option_sets_equal(base, delta))) && ok;

        for (const auto& mode : MODES)
        {
            DCSet c_target(base_entries);
            DMap  target = base;

            const struct dj_option_result touched =
                d_option_set_merge(&c_target.set, &c_delta.set, mode.c);

            ok = alike("how many a merge put in or changed", round,
                       static_cast<std::size_t>(touched.payload.value),
                       option_merge(target, delta, mode.cpp)) && ok;
            ok = alike("a map merged into another", round,
                       c_target.read(),
                       target.read()) && ok;
        }

        D_TEST_REQUIRE(ok);
    }

    return true;
}

/*
tests_option_parity_widths
  C's own two ways to lay one set over another, on values of every width: the
engine, which writes a new set, and the merge, which works in place.
  Tests the following:
  - a merge that overwrites gives what the engine gives under replace: the same
    options, in the same order, of the same types and widths
  - it does so where a value takes the place of a narrower one, of a wider one
    and of none
*/
static
bool
tests_option_parity_widths()
{
    constexpr re_std::uint32_t   ROOM = 8u;
    constexpr re_std::uint32_t   BYTES = 512u;
    static const re_std::uint32_t WIDTHS[] = { 0u, 1u, 2u, 4u, 8u, 24u };
    std::mt19937              random(5u);

    for (std::size_t round = 0; round < 4000u; ++round)
    {
        struct dj_option         cells[3][2u * ROOM];
        alignas(8) unsigned char values[3][BYTES];
        struct dj_option_set     sets[3];

        for (int i = 0; i < 3; ++i)
        {
            sets[i] = d_option_set_view(cells[i], values[i], 2u * ROOM, BYTES);
        }

        // two sets of random keys, widths and bytes
        for (int i = 0; i < 2; ++i)
        {
            for (std::size_t n = random() % ROOM; n > 0; --n)
            {
                const re_std::uint64_t key   = random() % ROOM;
                const re_std::uint32_t width = WIDTHS[random() % 6u];
                unsigned char       bytes[24];

                for (unsigned char& byte : bytes)
                {
                    byte = static_cast<unsigned char>(random() % 256u);
                }

                if (width == 0u)
                {
                    d_option_set_add_unary(&sets[i], key, 7);

                    continue;
                }

                // a type for each width; a value for most
                if (d_option_set_add(&sets[i], key, 7,
                                     static_cast<dj_type_info16>(width),
                                     width,
                                     (width > 8u) ? 8u : width).is_ok)
                {
                    if ((random() % 6u) != 0u)
                    {
                        d_option_set_set(&sets[i], key, bytes, width);
                    }
                }
            }
        }

        const struct dj_option_policy replace = d_option_policy_replace();

        D_TEST_REQUIRE(d_option_set_override(&sets[2], &sets[0], &sets[1],
                                             &replace).is_ok);
        D_TEST_REQUIRE(d_option_set_merge(&sets[0], &sets[1],
                                          D_OPTION_MERGE_OVERWRITE).is_ok);
        D_TEST_REQUIRE(d_option_set_is_valid(&sets[0]));
        D_TEST_REQUIRE(d_option_set_size(&sets[0]) ==
                       d_option_set_size(&sets[2]));

        for (re_std::uint32_t i = 0; i < d_option_set_size(&sets[0]); ++i)
        {
            const struct dj_option* const a = d_option_set_at_const(&sets[0],
                                                                    i);
            const struct dj_option* const b = d_option_set_at_const(&sets[2],
                                                                    i);

            D_TEST_REQUIRE(a->key == b->key);
            D_TEST_REQUIRE(a->value_type == b->value_type);
            D_TEST_REQUIRE(a->value_size == b->value_size);
            D_TEST_REQUIRE(d_option_is_unary(a) == d_option_is_unary(b));
        }

        D_TEST_REQUIRE(d_option_set_equal(&sets[0], &sets[2],
                                          D_NULLPTR, D_NULLPTR, D_NULLPTR));

        // the bytes given up are got back, and nothing else changes
        D_TEST_REQUIRE(d_option_set_compact(&sets[0]).is_ok);
        D_TEST_REQUIRE(d_option_set_equal(&sets[0], &sets[2],
                                          D_NULLPTR, D_NULLPTR, D_NULLPTR));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_option_parity_sets,
                    "the same options as cells and as a type"),
        D_TEST_CASE(tests_option_parity_differences,
                    "how one set differs from another"),
        D_TEST_CASE(tests_option_parity_overrides,
                    "one set laid over another"),
        D_TEST_CASE(tests_option_parity_keep,
                    "the policy both call keep"),
        D_TEST_CASE(tests_option_parity_maps,
                    "the run-time half, on maps"),
        D_TEST_CASE(tests_option_parity_widths,
                    "C's merge in place against its engine, on every width")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "sets",
          "a dj_option_set, a DOptionSet and a map, operation by operation",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "option",
        "C's option sets against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "option parity",
                              modules,
                              1);
}
