/*******************************************************************************
* djinterp [option]                                         option_generator.hpp
*
*   The one-statement authoring front end for DOptionSet: a flat,
* interleaved stream of keys and values, non-type template arguments, is
* parsed once, at compile time, and emitted as a DOptionSet instance with
* its values in place. It is a construction layer on the engine, beside
* option_builder and option_compose, and adds no core machinery: the result
* is an ordinary DOptionSet carrying field<T> slots.
*
*   It detects a unary key by the stream's structure. Keys are values of
* the one key enum; everything else is a value, told apart by its type,
* decltype(arg) == KeyType. A key followed by something other than a key is
* valued; a key followed by another key, or by the stream's end, is unary.
* No predicate of "which keys are flags" is kept: the absence of a value
* after it is the signal.
*
*   The emitted DOptionSet is the value-carrying face (option_set.hpp):
* field<T> options become typed run-time slots, and unary keys unit slots,
* for contains<> only. key_type is inferred from each option's key. Keys
* must be told from values by their type, as in the usual case, a value
* never of the key enum's type; where a value can itself be a key enum's
* value, its position is ambiguous and the flat form does not apply - spell
* the DOption<> out there.
*
* HOW TO USE
* ----------
*     using namespace djinterp;
*     auto cfg = make_option_set<
*         setting::width,  1024,
*         setting::height, 768,
*         setting::visible,                       // presence only, unary
*         setting::name,   DFixedString("box") >();
*     cfg.set<setting::width>(1280);              // mutable, exact-typed
*
*   decltype(cfg) is DOptionSet<DOption<setting::width, field<int>>,
* DOption<setting::height, field<int>>, DUnaryOption<setting::visible>,
* DOption<setting::name, field<DFixedString<4>>>>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++20 - the pack of
* auto non-type parameters, the partial specializations told apart by
* requires-clauses, and the class-type non-type parameters a string value is
* written with; below it, the header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_generator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SPEC CARRIERS
    -------------
    1.  Spec carriers
         1.  DKvSpec
         2.  DKSpec
         3.  first_arg_type
2.  STREAM PARSE
    ------------
    1.  Stream parse
         1.  parse_stream
         2.  parse_stream<KeyType, std::tuple<Specs...>>
         3.  parse_stream<KeyType, std::tuple<Specs...>, Key>
         4.  parse_stream<..., Key, Value, Rest...>
         5.  parse_stream<..., Key, Next, Rest...>
3.  EMITTER
    -------
    1.  Emitter
         1.  emit_set
         2.  emit_set<...>
4.  PUBLIC FRONT-END
    ----------------
    1.  Public front-end
         1.  DOptionGenerator
         2.  option_set_t
         3.  make_option_set
*/

#ifndef DJINTERP_OPTION_GENERATOR_HPP
#define DJINTERP_OPTION_GENERATOR_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // kept for includers
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same_v, std::remove_cvref_t
#include <utility>      // kept for includers
// djinterp
#include "../djinterp.hpp"   // framework root
#include "./option.hpp"      // DOption<>
#include "./option_set.hpp"  // DOptionSet<>, field<>, DUnit, DUnaryOption<>

#if D_ENV_LANG_IS_CPP20_OR_HIGHER


NS_DJINTERP

NS_INTERNAL


//==============================================================================
// 1.  SPEC CARRIERS
//==============================================================================
// One spec per parsed token.  Each yields the DOption<> it becomes and
// the runtime value to seed its slot, so the emitter is a trivial pack-map
// and the parse is the only place that reasons about key/value structure.

// 1.1    Spec carriers
//------------------------------------------------------------------------------
    // 1.1.1
    // DKvSpec
    //   struct: a key bound to a value.  DOption<key, field<decltype V> >,
    // seeded with V.
    template<auto Key,
             auto Value>
    struct DKvSpec
    {
        using option_t =
            DOption<Key, field<std::remove_cvref_t<decltype(Value)> > >;

        /**
         * @brief The slot's seed: the spec's value.
         *
         * @return Value.
         */
        static D_CONSTEXPR
        auto initial()
        {
            return Value;
        }
    };

    // 1.1.2
    // DKSpec
    //   struct: a presence-only key.  DUnaryOption<key> (a unit slot), seeded
    // with DUnit{}.
    template<auto Key>
    struct DKSpec
    {
        using option_t = DUnaryOption<Key>;

        /**
         * @brief The slot's seed: DUnit, the key being presence-only.
         *
         * @return DUnit{}.
         */
        static D_CONSTEXPR
        DUnit initial()
        {
            return DUnit{};
        }
    };

    // 1.1.3
    // first_arg_type
    //   trait: the (decayed) type of the first NTTP - the inferred key type.
    template<auto    First,
             auto... Rest>
    struct first_arg_type
    {
        using type = std::remove_cvref_t<decltype(First)>;
    };


//==============================================================================
// 2.  STREAM PARSE
//==============================================================================
// Accumulate specs into a std::tuple.  Three productions, made mutually
// exclusive by requires-clauses: (key, value), (key, key) -> unary, and a
// trailing lone key -> unary.  A key whose type is not KeyType matches no
// production (a hard error), which enforces key uniformity.

// 2.1    Stream parse
//------------------------------------------------------------------------------
    // 2.1.1
    // parse_stream
    //   trait: the stream's specs, as a std::tuple, accumulated in Acc.
    template<typename KeyType,
             typename Acc,
             auto...  Args>
    struct parse_stream;

    // 2.1.2
    // parse_stream<KeyType, std::tuple<Specs...>>
    //   trait: the stream exhausted.
    template<typename    KeyType,
             typename... Specs>
    struct parse_stream<KeyType, std::tuple<Specs...> >
    {
        using type = std::tuple<Specs...>;
    };

    // 2.1.3
    // parse_stream<KeyType, std::tuple<Specs...>, Key>
    //   trait: a trailing lone key, unary.
    template<typename    KeyType,
             typename... Specs,
             auto        Key>
    struct parse_stream<KeyType, std::tuple<Specs...>, Key>
    {
        using type = std::tuple<Specs..., DKSpec<Key> >;
    };

    // 2.1.4
    // parse_stream<..., Key, Value, Rest...>
    //   trait: a key followed by a value that is not a key, valued.
    template<typename    KeyType,
             typename... Specs,
             auto        Key,
             auto        Value,
             auto...     Rest>
        requires ( (std::is_same_v<std::remove_cvref_t<decltype(Key)>,
                                   KeyType>) &&
                   (!std::is_same_v<std::remove_cvref_t<decltype(Value)>,
                                    KeyType>) )
    struct parse_stream<KeyType, std::tuple<Specs...>, Key, Value, Rest...>
    {
        using type = typename parse_stream<
            KeyType, std::tuple<Specs..., DKvSpec<Key, Value> >, Rest...>::type;
    };

    // 2.1.5
    // parse_stream<..., Key, Next, Rest...>
    //   trait: a key followed by another key, the first unary.
    template<typename    KeyType,
             typename... Specs,
             auto        Key,
             auto        Next,
             auto...     Rest>
        requires ( (std::is_same_v<std::remove_cvref_t<decltype(Key)>,
                                   KeyType>) &&
                   (std::is_same_v<std::remove_cvref_t<decltype(Next)>,
                                   KeyType>) )
    struct parse_stream<KeyType, std::tuple<Specs...>, Key, Next, Rest...>
    {
        using type = typename parse_stream<
            KeyType, std::tuple<Specs..., DKSpec<Key> >, Next, Rest...>::type;
    };


//==============================================================================
// 3.  EMITTER
//==============================================================================

// 3.1    Emitter
//------------------------------------------------------------------------------
    // 3.1.1
    // emit_set
    //   trait: specs -> DOptionSet< each spec's option_t > plus make(), which
    // constructs the set from the specs' initial values (in slot order,
    // matching DOptionSet's values-constructor).
    template<typename Specs>
    struct emit_set;

    // 3.1.2
    // emit_set<...>
    //   trait: the specs emitted as a populated option_set.
    template<typename... Specs>
    struct emit_set<std::tuple<Specs...> >
    {
        using type = DOptionSet<typename Specs::option_t...>;

        /**
         * @brief Builds the DOptionSet, each slot seeded by its spec.
         *
         * @return the set.
         */
        static D_CONSTEXPR
        type make()
        {
            return type(Specs::initial()...);
        }
    };

NS_END  // internal


//==============================================================================
// 4.  PUBLIC FRONT-END
//==============================================================================

// 4.1    Public front-end
//------------------------------------------------------------------------------
// 4.1.1
// DOptionGenerator
//   class: parse a flat key/value NTTP stream once and expose the resulting
// DOptionSet type and a constructed instance.  Args is the interleaved stream
// (key, value, key, value, unary_key, ...).
template<auto... Args>
struct DOptionGenerator
{
    D_STATIC_ASSERT(
        sizeof...(Args) > 0,
        "option_generator: the stream needs at least one key so the key type "
        "can be inferred from the first argument.");

    using key_type =
        typename internal::first_arg_type<Args...>::type;

    using specs =
        typename internal::parse_stream<key_type, std::tuple<>, Args...>::type;

    // type: the populated DOptionSet's TYPE - DOptionSet< DOption<key,
    // field<T>>..., DUnaryOption<unary_key>... >.
    using type = typename internal::emit_set<specs>::type;

    /**
     * @brief Builds the populated DOptionSet the stream describes.
     *
     * @return the set.
     */
    static D_CONSTEXPR
    type make()
    {
        return internal::emit_set<specs>::make();
    }
};

// 4.1.2
// option_set_t
//   type: the DOptionSet a flat stream produces (the type face).
template<auto... Args>
using option_set_t = typename DOptionGenerator<Args...>::type;

// 4.1.3
/**
 * @brief Build the DOptionSet instance, seeded with the stream's values.
 *
 * @return the DOptionSet, its slots seeded with the stream's values.
 */
template<auto... Args>
D_NODISCARD D_CONSTEXPR
auto
make_option_set()
{
    return DOptionGenerator<Args...>::make();
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_GENERATOR_HPP
