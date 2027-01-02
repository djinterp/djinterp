/*******************************************************************************
* djinterp [container]                                  static_member_probes.cpp
*
* Every container trait that looks for a static member, over the four shapes a
* member of that name can take: a static constant and an enumerator, which are
* the class's own, and a field and a member function, which are an object's.
* The first two must read true and the last two false.
*   The member function is the shape that goes wrong by compiler: decltype of
* its qualified name alone is an error in standard C++ and is taken where
* Microsoft's extensions are on, as in every GCC for Windows, so a container
* with a capacity() or an extent() would read as one of fixed size there.
*   Compile-only: every check is a static assertion, so compiling this unit at
* a level runs the test there, and the ladder compiles it at every level.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/container/traits/static_member_probes.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <array>        // std::array
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/cpp/meta/type_traits.hpp"  // is_detected_v
#include "../../../../../inc/djinterp/cpp/container/arena/arena_traits.hpp"  // the link policies
#include "../../../../../inc/djinterp/cpp/container/array/array_traits.hpp"  // the array's markers
#include "../../../../../inc/djinterp/cpp/container/map/enum_map_traits.hpp"  // enum_info, the sentinels
#include "../../../../../inc/djinterp/cpp/container/map/map_traits.hpp"  // the overlay
#include "../../../../../inc/djinterp/cpp/container/node/node_common.hpp"  // the link counts
#include "../../../../../inc/djinterp/cpp/container/threadsafe_container.hpp"  // is_seqlock_container
#include "../../../../../inc/djinterp/cpp/container/traits/container_copy_merge_traits.hpp"  // the extent
#include "../../../../../inc/djinterp/cpp/container/traits/container_memory_strategy.hpp"  // the extent
#include "../../../../../inc/djinterp/cpp/container/traits/container_multiplicity_traits.hpp"  // the bound
#include "../../../../../inc/djinterp/cpp/container/traits/node_container_traits.hpp"  // entry_owns
#include "../../../../../inc/djinterp/cpp/container/traits/threadsafe_container_traits.hpp"  // the lock policies
#include "../../../../../inc/djinterp/cpp/container/tree/radix/radix_tree_common.hpp"  // the option flags


NS_DJINTERP
NS_TESTING

// map_traits
//   namespace: where the map's traits and the enum map's live.
namespace map_traits = ::djinterp::container::traits;

// D_INTERNAL_PROBE_SHAPES
//   macro (internal): the four types with a member MEMBER, one a shape.
#define D_INTERNAL_PROBE_SHAPES(MEMBER)                                       \
    struct MEMBER##_constant                                                  \
    {                                                                         \
        static constexpr int MEMBER = 1;                                      \
    };                                                                        \
                                                                              \
    struct MEMBER##_enumerator                                                \
    {                                                                         \
        enum { MEMBER = 1 };                                                  \
    };                                                                        \
                                                                              \
    struct MEMBER##_field                                                     \
    {                                                                         \
        int MEMBER;                                                           \
    };                                                                        \
                                                                              \
    struct MEMBER##_function                                                  \
    {                                                                         \
        int MEMBER() const;                                                   \
    };

// D_INTERNAL_PROBE_CHECK
//   macro (internal): TRAIT's value, over the four shapes of MEMBER.
#define D_INTERNAL_PROBE_CHECK(TRAIT, MEMBER)                                 \
    D_STATIC_ASSERT((TRAIT<MEMBER##_constant>::value),                        \
                    #TRAIT ": a static constant " #MEMBER);                   \
    D_STATIC_ASSERT((TRAIT<MEMBER##_enumerator>::value),                      \
                    #TRAIT ": an enumerator " #MEMBER);                       \
    D_STATIC_ASSERT((!TRAIT<MEMBER##_field>::value),                          \
                    #TRAIT ": a field " #MEMBER);                             \
    D_STATIC_ASSERT((!TRAIT<MEMBER##_function>::value),                       \
                    #TRAIT ": a member function " #MEMBER)

// the shapes of every name that a trait of container looks for
D_INTERNAL_PROBE_SHAPES(_count)
D_INTERNAL_PROBE_SHAPES(_first)
D_INTERNAL_PROBE_SHAPES(_last)
D_INTERNAL_PROBE_SHAPES(chunk_size)
D_INTERNAL_PROBE_SHAPES(count)
D_INTERNAL_PROBE_SHAPES(edge_groups)
D_INTERNAL_PROBE_SHAPES(extent)
D_INTERNAL_PROBE_SHAPES(first)
D_INTERNAL_PROBE_SHAPES(flags)
D_INTERNAL_PROBE_SHAPES(growth_factor)
D_INTERNAL_PROBE_SHAPES(inline_capacity)
D_INTERNAL_PROBE_SHAPES(is_threadsafe)
D_INTERNAL_PROBE_SHAPES(last)
D_INTERNAL_PROBE_SHAPES(level)
D_INTERNAL_PROBE_SHAPES(lifetime)
D_INTERNAL_PROBE_SHAPES(multiplicity)
D_INTERNAL_PROBE_SHAPES(num_links)
D_INTERNAL_PROBE_SHAPES(option_flags)
D_INTERNAL_PROBE_SHAPES(overlay_strategy)
D_INTERNAL_PROBE_SHAPES(supports_shared)
D_INTERNAL_PROBE_SHAPES(supports_timed)

// has_link_count / has_edge_group_count
//   traits: node_link_count and node_edge_group_count as questions: whether
// either found a count.
template<typename Type>
struct has_link_count
    : std::integral_constant<bool,
          (node_link_count<Type>::value != dynamic_link_extent)>
{};

template<typename Type>
struct has_edge_group_count
    : std::integral_constant<bool, (node_edge_group_count<Type>::value != 0)>
{};

// has_policy_flags / has_policy_links
//   traits: the same of link_policy_flags and link_policy_num_links.
template<typename Type>
struct has_policy_flags
    : std::integral_constant<bool, (link_policy_flags<Type>::value != 0)>
{};

template<typename Type>
struct has_policy_links
    : std::integral_constant<bool, (link_policy_num_links<Type>::value != 0)>
{};

// has_overlay_strategy
//   trait: whether the map traits' overlay detector can be formed.
template<typename Type>
struct has_overlay_strategy
    : std::integral_constant<bool,
          is_detected_v<map_traits::map_overlay_strategy_expr_t, Type>>
{};

// has_multiplicity_bound
//   trait: whether the multiplicity traits' helper found a bound.
template<typename Type>
struct has_multiplicity_bound
    : std::integral_constant<bool,
          internal::DMultiplicityMemberHelper<Type>::present>
{};

// 1. the array's
D_INTERNAL_PROBE_CHECK(is_small_buffer_optimized, inline_capacity);
D_INTERNAL_PROBE_CHECK(has_chunk_size_field, chunk_size);
D_INTERNAL_PROBE_CHECK(has_growth_factor_field, growth_factor);
D_INTERNAL_PROBE_CHECK(internal::has_lifetime_marker, lifetime);

// 2. the map's, and the enum map's
D_INTERNAL_PROBE_CHECK(has_overlay_strategy, overlay_strategy);
D_INTERNAL_PROBE_CHECK(map_traits::internal::enum_info_names_count, count);
D_INTERNAL_PROBE_CHECK(map_traits::internal::enum_info_names_first, first);
D_INTERNAL_PROBE_CHECK(map_traits::internal::enum_info_names_last, last);
D_INTERNAL_PROBE_CHECK(map_traits::has_enum_sentinel_count, _count);
D_INTERNAL_PROBE_CHECK(map_traits::has_enum_sentinel_count_alt, count);
D_INTERNAL_PROBE_CHECK(map_traits::has_enum_sentinel_first, _first);
D_INTERNAL_PROBE_CHECK(map_traits::has_enum_sentinel_last, _last);

// 3. the nodes' and the arena's
D_INTERNAL_PROBE_CHECK(has_link_count, num_links);
D_INTERNAL_PROBE_CHECK(has_edge_group_count, edge_groups);
D_INTERNAL_PROBE_CHECK(has_policy_flags, flags);
D_INTERNAL_PROBE_CHECK(has_policy_links, num_links);
D_INTERNAL_PROBE_CHECK(has_option_flags, option_flags);

// 4. the container traits'
D_INTERNAL_PROBE_CHECK(internal::has_extent_helper, extent);
D_INTERNAL_PROBE_CHECK(internal::cms_has_extent, extent);
D_INTERNAL_PROBE_CHECK(has_multiplicity_bound, multiplicity);
D_INTERNAL_PROBE_CHECK(internal::policy_has_is_threadsafe, is_threadsafe);
D_INTERNAL_PROBE_CHECK(internal::policy_has_level, level);
D_INTERNAL_PROBE_CHECK(internal::policy_has_supports_shared, supports_shared);
D_INTERNAL_PROBE_CHECK(internal::policy_has_supports_timed, supports_timed);

// 5. those that ask for the member's type besides, or for more than one

// entry_owns_constant / entry_owns_field
//   types: an entry_owns of the class, and one of each object.
struct entry_owns_constant
{
    static constexpr bool entry_owns = true;
};

struct entry_owns_field
{
    const bool entry_owns;
};

D_STATIC_ASSERT((has_entry_owns_constant<entry_owns_constant>::value),
                "has_entry_owns_constant: a static constant");
D_STATIC_ASSERT((!has_entry_owns_constant<entry_owns_field>::value),
                "has_entry_owns_constant: a field");

// policy_static / policy_fields
//   types: a link policy, and a class whose objects count links.
struct policy_static
{
    static constexpr std::size_t num_links = 2;
    static constexpr unsigned    flags     = 1;
};

struct policy_fields
{
    std::size_t num_links;
    unsigned    flags;
};

D_STATIC_ASSERT((is_link_policy<policy_static>::value),
                "is_link_policy: both members static");
D_STATIC_ASSERT((!is_link_policy<policy_fields>::value),
                "is_link_policy: both members fields");

// seqlock_field
//   type: what the seqlock copies, but for an extent that each object has: it
// is no container of fixed size, and asking must not be an error.
struct seqlock_field
{
    using value_type = int;

    std::size_t extent;

    int* data();
};

D_STATIC_ASSERT((!is_seqlock_container<seqlock_field>::value),
                "is_seqlock_container: an extent that is a field");

#undef D_INTERNAL_PROBE_CHECK
#undef D_INTERNAL_PROBE_SHAPES

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
