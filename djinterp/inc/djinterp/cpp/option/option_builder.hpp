/*******************************************************************************
* djinterp [option]                                           option_builder.hpp
*
*   The pipeline from a flat schema to an option_set. It takes a flat
* typename pack of key carriers and opaque args, with optional passthroughs
* between chunks of length N, and yields a DOptionSet<...>, in three steps.
* First, partition_wrap_except (meta/dtuple_wrap_partition.hpp) groups the
* flat schema into chunks of exactly N consecutive types that are not
* passthroughs, wrapping each in option_partition_wrap, which takes ::value
* from the first slot as the option's key and keeps the remaining slots as
* its opaque args; passthroughs, the types is_passthrough accepts, sit
* unwrapped at the chunks' boundaries. Then tuple_to_option_set lifts the
* resulting std::tuple<...> into a DOptionSet<...>. Last, DOptionSet's own
* strict contract - is_option_v on every entry of the flattened tuple, after
* expansion through ::expanded_t - validates the result.
*
*   The first slot is a key carrier: by option_partition_wrap's contract,
* the first slot of every chunk exposes a static constexpr ::value member.
* The framework gives key_carrier<auto> (option_factory.hpp) for this; any
* type of the same shape serves as well. The remaining slots are opaque:
* the framework imposes nothing on the args after the key, and stores them
* in the DOption<> as they are. Any meaning - default values, descriptions,
* verifiers - is the schema's owner's, not the option family's.
*
* HOW TO USE
* ----------
*   option_set_from_flat_t<2, key_carrier<k::a>, slot_a, key_carrier<k::b>,
* slot_b> names the set of two options, each its key and one arg.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; below it, the
* header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_builder.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTITION WRAPPING
    ------------------
    1.  Partition wrapping
         1.  has_value_member
         2.  has_value_member<...>
         3.  option_partition_wrap_impl
         4.  option_partition_wrap_impl<...>
         5.  option_partition_wrap
2.  TUPLES TO SETS
    --------------
    1.  Tuples to sets
         1.  tuple_to_option_set
         2.  tuple_to_option_set<...>
              1.  tuple_to_option_set_t
3.  SETS FROM FLAT LISTS
    --------------------
    1.  Sets from flat lists
         1.  option_set_from_flat_t
*/

#ifndef DJINTERP_OPTION_BUILDER_HPP
#define DJINTERP_OPTION_BUILDER_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::void_t, std::true_type, std::false_type
// djinterp
#include "../djinterp.hpp"              // framework root
#include "../meta/tuple_partition.hpp"  // tuple partitioning
//   partition_wrap_except_t lives here, NOT in tuple_partition.hpp above.
// It was missing: the original dtuple_wrap_partition.hpp was lost from the
// tree and the reconstruction that replaced it never got an include here,
// so line 196's use of the engine had no declaration in scope at any tier.
#include "../meta/dtuple_wrap_partition.hpp"  // partition_wrap_except
#include "../meta/passthrough.hpp"            // is_passthrough
#include "./option.hpp"                       // DOption<>
#include "./option_set.hpp"                   // DOptionSet<>

NS_DJINTERP


//==============================================================================
// 1.  PARTITION WRAPPING
//==============================================================================

NS_INTERNAL

// 1.1    Partition wrapping
//------------------------------------------------------------------------------
    // 1.1.1
    // has_value_member
    //   trait: SFINAE probe for a static constexpr ::value
    // member.  Used to validate the first slot of every
    // partition chunk before forwarding to DOption<>.
    template<typename Type,
             typename = void>
    struct has_value_member : std::false_type
    {};

    // 1.1.2
    // has_value_member<...>
    //   trait: the case of a type with a static ::value: true.
    template<typename Type>
    struct has_value_member<Type, std::void_t<decltype(Type::value)>> :
        std::true_type
    {};

    // 1.1.3
    // option_partition_wrap_impl
    //   trait: rebuild as DOption<Key::value, Rest...>.
    // Errors with a clear diagnostic if the first slot does
    // not expose a static constexpr ::value member.  No tag
    // semantics are imposed on Rest...; the engine simply
    // hands them to DOption<> verbatim.
    template<typename... Args>
    struct option_partition_wrap_impl;

    // 1.1.4
    // option_partition_wrap_impl<...>
    //   trait: a chunk: its key carrier's ::value the key, the rest its args.
    template<typename    Key,
             typename... Rest>
    struct option_partition_wrap_impl<Key, Rest...>
    {
        D_STATIC_ASSERT(has_value_member<Key>::value,
                        "option_partition_wrap: the first slot of every "
                        "chunk in a flat schema must be a key carrier - a "
                        "type exposing a static constexpr ::value member.  "
                        "Use `key_carrier<auto>` (option_factory.hpp) or "
                        "any user-defined type with the same shape.");

        using type = DOption<Key::value, Rest...>;
    };

NS_END  // internal

// 1.1.5
// option_partition_wrap
//   type: typename-only wrapper for `partition_wrap_except`.
// Treats its first parameter as a key carrier (must expose
// ::value), the rest as opaque option args, and yields
// DOption<Key::value, Rest...>.
//
//   This is the wrapper passed to partition_wrap_except's
// Wrap slot, NOT a tag-detection facility.  The framework
// never inspects what's stored in Rest...
template<typename... Args>
using option_partition_wrap =
    typename internal::option_partition_wrap_impl<Args...>::type;


//==============================================================================
// 2.  TUPLES TO SETS
//==============================================================================

// 2.1    Tuples to sets
//------------------------------------------------------------------------------
// 2.1.1
// tuple_to_option_set
//   trait: lift std::tuple<Entries...> into
// DOptionSet<Entries...>.
//
//   The tuple may contain a mix of DOption<>s and passthrough
// markers; DOptionSet itself runs the strict-option contract
// after expanding every entry through ::expanded_t (so
// passthroughs with `using expanded_t = std::tuple<>` flatten
// to nothing and pass the contract trivially).
template<typename Tuple>
struct tuple_to_option_set;

// 2.1.2
// tuple_to_option_set<...>
//   trait: a std::tuple's entries as an option_set.
template<typename... Entries>
struct tuple_to_option_set<std::tuple<Entries...>>
{
    using type = DOptionSet<Entries...>;
};

// 2.1.2.1
// tuple_to_option_set_t
//   type: tuple_to_option_set's result.
template<typename Tuple>
using tuple_to_option_set_t =
    typename tuple_to_option_set<Tuple>::type;


//==============================================================================
// 3.  SETS FROM FLAT LISTS
//==============================================================================

// 3.1    Sets from flat lists
//------------------------------------------------------------------------------
// 3.1.1
// option_set_from_flat_t
//   type: end-to-end pipeline.  Partitions Schema... into
// chunks of exactly N consecutive non-passthrough types,
// wraps each chunk in a DOption<>, leaves passthroughs at
// their original positions, and lifts the result into an
// option_set.
//
//   Schema can be a flat typename pack OR a std::tuple<...>
// (the underlying partition trait accepts both via partial
// specialization).
//
//   Slot semantics are entirely the schema author's domain.
// The framework guarantees only that:
//     - chunks of length N become DOption<> instantiations,
//       with the first slot's ::value used as the key NTTP;
//     - passthroughs survive the partition unchanged;
//     - the resulting DOptionSet's contract (is_option_v on
//       every flattened entry) is enforced.
//
// Example (N = 3 in the schema author's project; the slots
// after the key carry user-defined semantics):
//
//   using my_options = option_set_from_flat_t<3,
//       key_carrier<my_enum::a>, slot_def<5>,    desc<"A">,
//       key_carrier<my_enum::b>, slot_def<true>, desc<"B">>;
//
//   // == DOptionSet<
//   //        DOption<my_enum::a, slot_def<5>,    desc<"A">>,
//   //        DOption<my_enum::b, slot_def<true>, desc<"B">>>
//
//   `slot_def<>` and `desc<>` here are USER-DEFINED in the
// schema's owning project; the framework treats them as
// opaque storage and never looks at them.
template<std::size_t N,
         typename... Schema>
using option_set_from_flat_t =
    tuple_to_option_set_t<
        partition_wrap_except_t<
            option_partition_wrap,
            N,
            is_passthrough,
            Schema...
        >
    >;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_BUILDER_HPP
