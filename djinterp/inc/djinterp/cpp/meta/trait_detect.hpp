/*******************************************************************************
* djinterp [meta]                                               trait_detect.hpp
*
* The detection-trait macros the framework builds its traits with.
*   The detection-trait macro toolkit, factored out of type_traits.hpp so the
* whole framework draws its SFINAE / detection-idiom machinery from one place.
* Previously this lived as section 1 of type_traits.hpp and was partially
* duplicated by member_traits.hpp (which carried its own nested-typedef detector
* macro). Both are now expressed here, once.
*   What this header owns:
*     - D_VOID_T                       portable void_t selector.
*     - D_TYPE_TRAIT_VALUE_BOOL        emit the `_v` companion of a unary trait.
*     - D_TYPE_TRAIT_TYPE_ALIAS        emit the `_t` companion of a unary trait.
*     - D_TYPE_TRAIT_TRUE(_AS/_FROM)   the SFINAE bool-trait engine.
*     - D_TYPE_TRAIT_EXPR_*            decltype-expression builders (the things
*                                      you feed to the engine as
*                                      DETECTION_EXPR).
*     - D_TYPE_TRAIT_HAS_*             purpose-named sugar (type / method / op /
*                                      static-member / bool-constant detection).
*     - D_TYPE_TRAIT_OPT_IN            read an opt-in bool constant, or false.
*     - D_TYPE_TRAIT_HAS_METHOD_WITH   a method probe whose argument types are
*                                      given at the use, as std::is_invocable's
*                                      are (TRAIT<Type, Args...>).
*     - D_TYPE_TRAIT_IS_SPECIALIZATION_OF(_AS)
*                                      the partial-specialization "is this a
*                                      foo<...>?" family (a different mechanism
*                                      from the SFINAE engine).
*     - D_TYPE_TRAIT_MEMBER_TYPE_OR    extract a nested typedef or fall back.
*   No aliases. Every macro here resolves to something the others do not. Where
* two spellings used to mean the same thing they have been collapsed to one:
*     - D_TRAIT_IS_DETECTED        -> D_TYPE_TRAIT_TRUE
*     - D_TRAIT_IS_DETECTED_AS     -> D_TYPE_TRAIT_TRUE_AS
*     - D_TRAIT_IS_DETECTED_FROM   -> D_TYPE_TRAIT_TRUE_FROM
*     - D_TRAIT_DETECT_*           -> D_TYPE_TRAIT_EXPR_*
*     - D_TRAIT_HAS_* / D_TRAIT_TYPE_ALIAS / D_TRAIT_VALUE_BOOL
*                                  -> D_TYPE_TRAIT_HAS_* / _TYPE_ALIAS /
*                                     _VALUE_BOOL
*     - member_traits' D_DEFINE_HAS_MEMBER_TYPE(NAME) is gone: it was
*       D_TYPE_TRAIT_HAS_TYPE with the trait name auto-derived, so callers now
*       say D_TYPE_TRAIT_HAS_TYPE(has_NAME, name) directly.
*     - member_traits' D_DEFINE_MEMBER_TYPE_OR -> D_TYPE_TRAIT_MEMBER_TYPE_OR.
*   The generic engine stays generic; the per-purpose meaning lives in the HAS_*
* sugar. The sugar bakes a concrete DETECTION_EXPR into the engine, which is a
* real resolution difference, not a rename.
*   Portability. Two engines, one meaning (decision 4.8). From C++11 every macro
* here is the void_t engine above. At C++98 the purpose-named shapes whose
* argument is a name or an operator - D_TYPE_TRAIT_HAS_TYPE, _HAS_STATIC_MEMBER,
* _HAS_METHOD, _HAS_BINARY_OP, _HAS_UNARY_OP - are emitted by a sizeof engine
* instead: each probe expression sits inside sizeof, so a failed substitution
* removes an overload (expression SFINAE, which GCC and Clang apply in C++98
* mode). Their traits have the same `::value` for the same type at every level;
* tests/djinterp/cpp/meta/trait_detect_parity.cpp checks that at every rung.
* What takes a type expression (the engine, the decltype builders, the variadic
* shapes, D_TYPE_TRAIT_HAS_METHOD_WITH) needs decltype and is absent below
* C++11, as are D_TYPE_TRAIT_IS_SPECIALIZATION_OF (variadic templates) and
* D_TYPE_TRAIT_MEMBER_TYPE_OR (an alias template).
* D_TYPE_TRAIT_HAS_BOOL_CONSTANT and D_TYPE_TRAIT_OPT_IN take a name but are
* absent below C++11 too: there a bool template argument accepts any integral
* constant (C++98 has no narrowing rule), so a C++98 trait could not reject the
* constant 2 that the C++11 one rejects, and the two would disagree.
*   The `_v` companion degrades with the language: an inline variable template
* on C++17+, a (non-inline) variable template on C++14, and nothing below (where
* variable templates do not exist) - the `::value` member is always present,
* only the `_v` shorthand is conditional.
*   Invocation scope. These macros are defined at file scope and are
* namespace-agnostic: the trait they emit lands in whatever namespace the macro
* is invoked in. Macros that open an `internal` namespace
* (D_TYPE_TRAIT_MEMBER_TYPE_OR, and D_TYPE_TRAIT_HAS_METHOD_WITH's void_t form)
* and macros that mention `clean_t` unqualified must be invoked inside the
* djinterp namespace so those names resolve and `internal` nests correctly.
*
* HOW TO USE
* ----------
*   Include it and emit a trait inside the djinterp namespace:
* D_TYPE_TRAIT_HAS_TYPE(has_x, x), D_TYPE_TRAIT_HAS_METHOD, D_TYPE_TRAIT_TRUE
* with a D_TYPE_TRAIT_EXPR_* builder, and the rest the description lists.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. From C++11 every macro is the void_t
* engine; at C++98 the name-taking shapes use the sizeof engine and the rest are
* absent.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/meta/trait_detect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE C++98 SIZEOF ENGINE
    -----------------------
2.  void_t SELECTOR
    ---------------
3.  COMPANION EMITTERS  (_v / _t)
    -----------------------------
4.  THE SFINAE BOOL-TRAIT ENGINE
    ----------------------------
5.  DECLTYPE-EXPRESSION BUILDERS  (feed these to the engine)
    --------------------------------------------------------
6.  PURPOSE-NAMED SUGAR
    -------------------
7.  "IS A SPECIALIZATION OF X" FAMILY  (partial specialization, not SFINAE)
    -----------------------------------------------------------------------
8.  MEMBER-TYPEDEF EXTRACTION  (extract or fall back)
    -------------------------------------------------
9.  THE C++20 REQUIRES ENGINE, AND THE ENGINE SELECTION
    ---------------------------------------------------
*/

#ifndef DJINTERP_META_TRAIT_DETECT_HPP
#define DJINTERP_META_TRAIT_DETECT_HPP 1

// djinterp
#include "../djinterp.hpp"     // framework root
#include "./type_utility.hpp"  // void_t, clean, clean_t
// std
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <type_traits>  // std::true_type, std::false_type, std::is_enum
    #include <utility>      // std::declval
#endif


//==============================================================================
// 1.  THE C++98 SIZEOF ENGINE
//==============================================================================
//   Below C++11 there is no decltype, so a probe is an EXPRESSION inside sizeof
// rather than a type. Defined at every level, so the parity test can set it
// beside the other engines; the public names select it below C++11: a trait's
// two overloads of m_probe differ in whether their parameter type can be
// formed, and sizeof of the chosen overload's result says which one won.

NS_DJINTERP
NS_INTERNAL

    // trait_detect_yes / DTraitDetectNo
    //   type: the two result sizes the engine tells apart.
    typedef char trait_detect_yes[1];
    typedef char DTraitDetectNo[2];

    // trait_detect_sink
    //   trait: turns a constant (a sizeof of a probe expression) into a type,
    // so a probe that cannot be formed removes its overload.
    template<int N>
    struct trait_detect_sink
    {
        typedef int type;
    };

    // trait_detect_type_sink
    //   trait: the same for a type, any type, references included.
    template<typename Type>
    struct trait_detect_type_sink
    {
        typedef int type;
    };

    // DTraitDetectBool
    //   trait: the C++98 trait's base: a `value` usable in a constant
    // expression, as std::integral_constant's is.
    template<bool Value>
    struct DTraitDetectBool
    {
        typedef bool value_type;

        static const bool value = Value;
    };

    // trait_detect_constant_sink
    //   trait: the sink for a constant probed beside another probe: its type
    // ranks below trait_detect_sink's, so an overload set may hold both.
    template<int N>
    struct trait_detect_constant_sink
    {
        typedef long type;
    };

    // trait_detect_static_address
    //   function: takes the address of a static member, data or function;
    // declared, never defined. A non-static member's address is a pointer to
    // member, which it does not take.
    template<typename Member>
    trait_detect_yes&
    trait_detect_static_address(
        Member* _address
    );

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // trait_detect_static_member
    //   trait: `::type` exists iff Address, the type of a member's address, is
    // a static member's: a plain pointer, and not a pointer to member.
    template<typename Address>
    struct trait_detect_static_member
    {};

    template<typename Member>
    struct trait_detect_static_member<Member*>
    {
        typedef void type;
    };

    // trait_detect_enumerator
    //   trait: `::type` exists iff Named, the type and value category of a
    // member's name (decltype of the name in parentheses), is an enumerator's:
    // an enumeration, and not a reference to one, as it is for any object.
    template<typename Named,
             bool     IsEnumerator = std::is_enum<Named>::value>
    struct trait_detect_enumerator
    {};

    template<typename Named>
    struct trait_detect_enumerator<Named, true>
    {
        typedef void type;
    };

    // trait_detect_pack_sink
    //   trait: the type sink for a pack: `::type` exists iff every type in
    // Types can be formed, the requires engine's spelling of void_t<Types...>
    // as one type-requirement. C++11 and up, for the variadic template.
    template<typename... Types>
    struct trait_detect_pack_sink
    {
        typedef int type;
    };
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // trait_detect_lval / trait_detect_rval
    //   function: an lvalue / a prvalue of any type, for unevaluated operands
    // only; declared, never defined (C++98's std::declval<T&>() and
    // std::declval<T>()).
    template<typename Type>
    Type&
    trait_detect_lval();

    template<typename Type>
    Type
    trait_detect_rval();

NS_END  // internal
NS_END  // djinterp

// D_INTERNAL_TYPE_TRAIT_98
//   macro (internal): emits TRAIT_NAME<Type>, whose value is true iff the
// parameter type PROBE (which names the overload's own parameter, Probe) can
// be formed for Probe = Type.
#define D_INTERNAL_TYPE_TRAIT_98(TRAIT_NAME, PROBE)                          \
    template<typename Type>                                                  \
    struct TRAIT_NAME                                                        \
    {                                                                        \
    private:                                                                 \
        template<typename Probe>                                             \
        static ::djinterp::internal::trait_detect_yes& m_probe(PROBE);       \
        template<typename Probe>                                             \
        static ::djinterp::internal::DTraitDetectNo&  m_probe(...);         \
                                                                             \
    public:                                                                  \
        typedef bool value_type;                                             \
                                                                             \
        static const bool value =                                            \
            ( sizeof(m_probe<Type>(0)) ==                                    \
              sizeof(::djinterp::internal::trait_detect_yes) );              \
    };

// D_INTERNAL_TYPE_TRAIT_98_EITHER
//   macro (internal): D_INTERNAL_TYPE_TRAIT_98 for two probes, either of which
// is enough. PROBE's parameter type is int and OTHER's is long, so that where
// both can be formed the call is PROBE's, and not ambiguous.
#define D_INTERNAL_TYPE_TRAIT_98_EITHER(TRAIT_NAME, PROBE, OTHER)             \
    template<typename Type>                                                   \
    struct TRAIT_NAME                                                         \
    {                                                                         \
    private:                                                                  \
        template<typename Probe>                                              \
        static ::djinterp::internal::trait_detect_yes& m_probe(PROBE);        \
        template<typename Probe>                                              \
        static ::djinterp::internal::trait_detect_yes& m_probe(OTHER);        \
        template<typename Probe>                                              \
        static ::djinterp::internal::DTraitDetectNo&  m_probe(...);           \
                                                                              \
    public:                                                                   \
        typedef bool value_type;                                              \
                                                                              \
        static const bool value =                                             \
            ( sizeof(m_probe<Type>(0)) ==                                     \
              sizeof(::djinterp::internal::trait_detect_yes) );               \
    };

// D_INTERNAL_TYPE_TRAIT_98_EXPR
//   macro (internal): the parameter type that exists iff EXPR (which may
// mention Probe) is well-formed.
#define D_INTERNAL_TYPE_TRAIT_98_EXPR(EXPR)                                  \
    typename ::djinterp::internal::trait_detect_sink<sizeof((EXPR), 0)>::type

// D_INTERNAL_TYPE_TRAIT_98_LVALUE / D_INTERNAL_TYPE_TRAIT_98_CONST_LVALUE
//   macro (internal): an lvalue (a const lvalue) of Probe with any reference
// removed: what std::declval<Probe&>() (<const Probe&>) names once
// references collapse. Two macros, not one with an empty argument: ISO C++98
// has no empty macro arguments.
#define D_INTERNAL_TYPE_TRAIT_98_LVALUE                                      \
    ::djinterp::internal::trait_detect_lval<typename                         \
        ::djinterp::internal::clean_remove_reference<Probe>::type>()
#define D_INTERNAL_TYPE_TRAIT_98_CONST_LVALUE                                \
    ::djinterp::internal::trait_detect_lval<const typename                   \
        ::djinterp::internal::clean_remove_reference<Probe>::type>()

// D_INTERNAL_TYPE_TRAIT_98_HAS_TYPE
//   macro (internal): the C++98 engine's D_TYPE_TRAIT_HAS_TYPE: as above, from
// the sizeof engine: true iff clean<Type>::type has a nested type TYPE_NAME.
#define D_INTERNAL_TYPE_TRAIT_98_HAS_TYPE(TRAIT_NAME, TYPE_NAME)               \
    D_INTERNAL_TYPE_TRAIT_98(TRAIT_NAME,                                     \
        typename ::djinterp::internal::trait_detect_type_sink<               \
            typename ::djinterp::clean<Probe>::type::TYPE_NAME>::type)

// D_INTERNAL_TYPE_TRAIT_98_HAS_STATIC_MEMBER
//   macro (internal): the C++98 engine's D_TYPE_TRAIT_HAS_STATIC_MEMBER: true
// iff `Type::MEMBER_NAME` names a static member, data or function, by its
// address, or an enumerator, by its value.
#define D_INTERNAL_TYPE_TRAIT_98_HAS_STATIC_MEMBER(TRAIT_NAME, MEMBER_NAME)   \
    D_INTERNAL_TYPE_TRAIT_98_EITHER(TRAIT_NAME,                               \
        D_INTERNAL_TYPE_TRAIT_98_EXPR(                                        \
            ::djinterp::internal::trait_detect_static_address(                \
                &Probe::MEMBER_NAME)),                                        \
        typename ::djinterp::internal::trait_detect_constant_sink<            \
            static_cast<int>(Probe::MEMBER_NAME)>::type)

// D_INTERNAL_TYPE_TRAIT_98_HAS_METHOD
//   macro (internal): the C++98 engine's D_TYPE_TRAIT_HAS_METHOD: true iff an
// lvalue of Type can call METHOD_NAME with a prvalue Type::value_type.
#define D_INTERNAL_TYPE_TRAIT_98_HAS_METHOD(TRAIT_NAME, METHOD_NAME)           \
    D_INTERNAL_TYPE_TRAIT_98(TRAIT_NAME,                                     \
        D_INTERNAL_TYPE_TRAIT_98_EXPR(                                       \
            ::djinterp::internal::trait_detect_lval<Probe>().METHOD_NAME(    \
                ::djinterp::internal::trait_detect_rval<                     \
                    typename Probe::value_type>())))

// D_INTERNAL_TYPE_TRAIT_98_HAS_BINARY_OP
//   macro (internal): the C++98 engine's D_TYPE_TRAIT_HAS_BINARY_OP: true iff
// two const lvalues of Type support binary OP.
#define D_INTERNAL_TYPE_TRAIT_98_HAS_BINARY_OP(TRAIT_NAME, OP)                 \
    D_INTERNAL_TYPE_TRAIT_98(TRAIT_NAME,                                     \
        D_INTERNAL_TYPE_TRAIT_98_EXPR(D_INTERNAL_TYPE_TRAIT_98_CONST_LVALUE \
                                      OP                                     \
                                      D_INTERNAL_TYPE_TRAIT_98_CONST_LVALUE))

// D_INTERNAL_TYPE_TRAIT_98_HAS_UNARY_OP
//   macro (internal): the C++98 engine's D_TYPE_TRAIT_HAS_UNARY_OP: true iff an
// lvalue of Type supports prefix OP.
#define D_INTERNAL_TYPE_TRAIT_98_HAS_UNARY_OP(TRAIT_NAME, OP)                  \
    D_INTERNAL_TYPE_TRAIT_98(TRAIT_NAME,                                     \
        D_INTERNAL_TYPE_TRAIT_98_EXPR(OP D_INTERNAL_TYPE_TRAIT_98_LVALUE))

// everything from here to the engine selection needs decltype: C++11 and up
#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  void_t SELECTOR
//==============================================================================

// D_VOID_T
//   macro: portable void_t for SFINAE sinks.  Resolves to std::void_t in
// C++17+, djinterp::void_t otherwise.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_VOID_T  std::void_t
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_VOID_T  djinterp::void_t
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 3.  COMPANION EMITTERS  (_v / _t)
//==============================================================================

// D_TYPE_TRAIT_VALUE_BOOL
//   macro: emit the `TRAIT_NAME##_v` companion of a unary trait exposing
// `::value`.  Inline variable template on C++17+, plain variable template on
// C++14, and a no-op on C++11 (no variable templates).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)                               \
        template<typename Type>                                             \
        inline constexpr bool TRAIT_NAME##_v = TRAIT_NAME<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    #define D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)                               \
        template<typename Type>                                             \
        constexpr bool TRAIT_NAME##_v = TRAIT_NAME<Type>::value;
#else
    #define D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)  /* no variable templates */
#endif

// D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS
//   macro (internal): the `_v` companion of a trait taking argument types
// after Type (TRAIT_NAME<Type, Args...>), degrading as D_TYPE_TRAIT_VALUE_BOOL
// does.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS(TRAIT_NAME)                \
        template<typename    Type,                                           \
                 typename... Args>                                           \
        inline constexpr bool TRAIT_NAME##_v =                               \
            TRAIT_NAME<Type, Args...>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    #define D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS(TRAIT_NAME)                \
        template<typename    Type,                                           \
                 typename... Args>                                           \
        constexpr bool TRAIT_NAME##_v = TRAIT_NAME<Type, Args...>::value;
#else
    #define D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS(TRAIT_NAME)  /* none */
#endif

// D_TYPE_TRAIT_TYPE_ALIAS
//   macro: emit the `TRAIT_NAME##_t` companion of a unary trait exposing
// `::type`.  The `_t` counterpart to D_TYPE_TRAIT_VALUE_BOOL.
#define D_TYPE_TRAIT_TYPE_ALIAS(TRAIT_NAME)                                   \
    template<typename Type>                                                 \
    using TRAIT_NAME##_t = typename TRAIT_NAME<Type>::type;


//==============================================================================
// 4.  THE SFINAE BOOL-TRAIT ENGINE
//==============================================================================

// D_TYPE_TRAIT_TRUE_AS
//   macro: parameterized core of the detection family.  Emits the primary
// template (std::false_type) plus the well-formed partial specialization
// whose base is INHERIT_EXPR (an arbitrary type expression that may mention
// `Type`).  Does NOT emit the `_v` companion - the caller, or one of the
// shorthands below, adds it via D_TYPE_TRAIT_VALUE_BOOL.
// (Was D_TRAIT_IS_DETECTED_AS.)
//   The public name is selected with the engines, at the end of this file:
// this void_t form below C++20, D_INTERNAL_TYPE_TRAIT_20_TRUE_AS from C++20
// with concepts.
// D_INTERNAL_TYPE_TRAIT_11_TRUE_AS
//   macro (internal): the void_t engine's D_TYPE_TRAIT_TRUE_AS.
#define D_INTERNAL_TYPE_TRAIT_11_TRUE_AS(TRAIT_NAME,                          \
                                         DETECTION_EXPR,                      \
                                         INHERIT_EXPR)                        \
    template<typename Type,                                                 \
             typename = void>                                                \
    struct TRAIT_NAME : std::false_type                                      \
    {};                                                                      \
                                                                             \
    template<typename Type>                                                 \
    struct TRAIT_NAME<Type, D_VOID_T<DETECTION_EXPR>> : INHERIT_EXPR        \
    {};

D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_TYPE_TRAIT_TRUE
//   macro: the bread-and-butter SFINAE trait.  Emits `TRAIT_NAME<Type>`,
// std::true_type when every detection expression in `...` is well-formed for
// Type and std::false_type otherwise, plus the `_v` companion.  Variadic:
// pass one expression for a simple check, or several to require all of them
// (the AND-shape of the void_t idiom).
// (Was D_TRAIT_IS_DETECTED; documented in containers_howto as the canonical
// SFINAE-bool-trait macro.)
//   The public name is selected with the engines, at the end of this file:
// this void_t form below C++20, D_INTERNAL_TYPE_TRAIT_20_TRUE from C++20 with
// concepts, both with the same `::value` for the same type (the parity test).
// D_INTERNAL_TYPE_TRAIT_11_TRUE
//   macro (internal): the void_t engine's D_TYPE_TRAIT_TRUE.
#define D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME, ...)                        \
    template<typename Type,                                                 \
             typename = void>                                                \
    struct TRAIT_NAME : std::false_type                                      \
    {};                                                                      \
                                                                             \
    template<typename Type>                                                 \
    struct TRAIT_NAME<Type, D_VOID_T<__VA_ARGS__>> : std::true_type         \
    {};                                                                      \
                                                                             \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

// D_TYPE_TRAIT_TRUE_FROM
//   macro: like D_TYPE_TRAIT_TRUE, but on success inherits from
// `BASE_TRAIT<Type>` instead of std::true_type, so the trait can delegate
// further checks to another unary trait.
// (Was D_TRAIT_IS_DETECTED_FROM.)
#define D_TYPE_TRAIT_TRUE_FROM(TRAIT_NAME, DETECTION_EXPR, BASE_TRAIT)        \
    D_TYPE_TRAIT_TRUE_AS(TRAIT_NAME, DETECTION_EXPR, BASE_TRAIT<Type>)       \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)


//==============================================================================
// 5.  DECLTYPE-EXPRESSION BUILDERS  (feed these to the engine)
//==============================================================================

// D_TYPE_TRAIT_EXPR_METHOD
//   macro: a decltype-expression detecting a call to
// `Type::METHOD_NAME(Type::value_type{})`.  Pass as the DETECTION_EXPR
// argument of a D_TYPE_TRAIT_TRUE* macro.
// (Was D_TRAIT_DETECT_METHOD.)
#define D_TYPE_TRAIT_EXPR_METHOD(METHOD_NAME)                                 \
    decltype(std::declval<Type&>().METHOD_NAME(                             \
        std::declval<typename Type::value_type>()))

// D_TYPE_TRAIT_EXPR_METHOD_ARGS
//   macro: a decltype-expression detecting a call to `Type::METHOD_NAME(...)`
// with arguments of the variadic types supplied.
// (Was D_TRAIT_DETECT_METHOD_ARGS.)
#define D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, ...)                       \
    decltype(std::declval<Type&>().METHOD_NAME(                             \
        std::declval<__VA_ARGS__>()))

// D_TYPE_TRAIT_EXPR_BINARY_OP
//   macro: a decltype-expression detecting `Type OP Type`.  Operands are
// `const Type&` so the probe accepts immutable operands and is not defeated
// by const-qualified types.
// (Was D_TRAIT_DETECT_BINARY_OP.)
#define D_TYPE_TRAIT_EXPR_BINARY_OP(OP)                                       \
    decltype(std::declval<const Type&>() OP std::declval<const Type&>())

// D_TYPE_TRAIT_EXPR_UNARY_OP
//   macro: a decltype-expression detecting prefix `OP Type` (`-x`, `*x`,
// `!x`, `++x`, ...).
// (Was D_TRAIT_DETECT_UNARY_OP.)
#define D_TYPE_TRAIT_EXPR_UNARY_OP(OP)                                        \
    decltype(OP std::declval<Type&>())


//==============================================================================
// 6.  PURPOSE-NAMED SUGAR
//==============================================================================
//   Each macro bakes a concrete DETECTION_EXPR (or success-base) into the
// engine.  That baked content is the resolution difference that earns the
// macro its place - none of these is a rename of the engine.

// D_TYPE_TRAIT_DETECTED
//   macro: the general detector, the trait and its _v companion, from a full
// type or expression rather than a member's bare name, which is what
// D_TYPE_TRAIT_HAS_TYPE takes. It is D_TYPE_TRAIT_TRUE by its old spelling.
#define D_TYPE_TRAIT_DETECTED(TRAIT_NAME, ...)                                \
    D_TYPE_TRAIT_TRUE(TRAIT_NAME, __VA_ARGS__)

// D_TYPE_TRAIT_HAS_TYPE
//   macro: trait true iff `Type` exposes a nested typedef `TYPE_NAME`.  The
// probe strips cv-ref via `clean_t` first, so `has_X<const T&>` agrees with
// `has_X<T>` - this is the behavior the old member_traits detector had, now
// the single canonical one.  (Subsumes member_traits' D_DEFINE_HAS_MEMBER_TYPE
// and the cv-naive D_TRAIT_HAS_TYPE.)
// D_INTERNAL_TYPE_TRAIT_11_HAS_TYPE
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_TYPE(TRAIT_NAME, TYPE_NAME)               \
    D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME, typename clean_t<Type>::TYPE_NAME)

// D_TYPE_TRAIT_HAS_STATIC_MEMBER
//   macro: trait true iff `Type::MEMBER_NAME` is a static member, data or
// function, or an enumerator.  Does NOT constrain the member's type; combine
// it with a trait over that type where the type matters.
// (Was D_TRAIT_HAS_STATIC_MEMBER.)
//   A static member is named by its address, &Type::MEMBER_NAME: a non-static
// one, field or function, gives a pointer to member there, and is refused.
// decltype(Type::MEMBER_NAME) would take a field at every level, and a member
// function too where a compiler has Microsoft's extensions on.  An enumerator
// has no address, and is known by its name's being an enumeration's value.
// D_INTERNAL_TYPE_TRAIT_11_HAS_STATIC_MEMBER
//   macro (internal): the same, from decltype: a specialization for the
// address and one for the enumerator, and no member has both.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_STATIC_MEMBER(TRAIT_NAME, MEMBER_NAME)   \
    template<typename Type,                                                   \
             typename = void>                                                 \
    struct TRAIT_NAME : std::false_type                                       \
    {};                                                                       \
                                                                              \
    template<typename Type>                                                   \
    struct TRAIT_NAME<Type,                                                   \
        typename ::djinterp::internal::trait_detect_static_member<            \
            decltype(&Type::MEMBER_NAME)>::type> : std::true_type             \
    {};                                                                       \
                                                                              \
    template<typename Type>                                                   \
    struct TRAIT_NAME<Type,                                                   \
        typename ::djinterp::internal::trait_detect_enumerator<               \
            decltype((Type::MEMBER_NAME))>::type> : std::true_type            \
    {};                                                                       \
                                                                              \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

// D_TYPE_TRAIT_HAS_METHOD
//   macro: trait true iff `Type` has `METHOD_NAME` callable with a single
// `Type::value_type` argument.
// (Was D_TRAIT_HAS_METHOD.)
// D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD(TRAIT_NAME, METHOD_NAME)           \
    D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME,                                \
        D_TYPE_TRAIT_EXPR_METHOD(METHOD_NAME))

// D_TYPE_TRAIT_HAS_METHOD_ARGS
//   macro: trait true iff `Type` has `METHOD_NAME` callable with arguments
// of the variadic types supplied.
// (Was D_TRAIT_HAS_METHOD_ARGS.)
#define D_TYPE_TRAIT_HAS_METHOD_ARGS(TRAIT_NAME, METHOD_NAME, ...)            \
    D_TYPE_TRAIT_TRUE(TRAIT_NAME,                                            \
        D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, __VA_ARGS__))

// D_TYPE_TRAIT_HAS_METHOD_TYPED
//   macro: trait true iff `Type` has `METHOD_NAME` callable with the given
// argument types AND whose return type is exactly RETURN_TYPE.  Inherits from
// std::is_same in the success case.
// (Was D_TRAIT_HAS_METHOD_TYPED.)
#define D_TYPE_TRAIT_HAS_METHOD_TYPED(TRAIT_NAME,                            \
                                      METHOD_NAME,                           \
                                      RETURN_TYPE,                           \
                                      ...)                                   \
    D_TYPE_TRAIT_TRUE_AS(TRAIT_NAME,                                          \
        D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, __VA_ARGS__),             \
        std::is_same<D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, __VA_ARGS__), \
                     RETURN_TYPE>)                                           \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

// D_TYPE_TRAIT_HAS_METHOD_CONVERTIBLE
//   macro: like D_TYPE_TRAIT_HAS_METHOD_TYPED, but the call's return type need
// only be CONVERTIBLE to RETURN_TYPE (e.g. a `size()` returning `unsigned`
// where you want `size_t`).
// (Was D_TRAIT_HAS_METHOD_CONVERTIBLE.)
#define D_TYPE_TRAIT_HAS_METHOD_CONVERTIBLE(TRAIT_NAME,                       \
                                            METHOD_NAME,                     \
                                            RETURN_TYPE,                     \
                                            ...)                             \
    D_TYPE_TRAIT_TRUE_AS(TRAIT_NAME,                                          \
        D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, __VA_ARGS__),             \
        std::is_convertible<                                                 \
            D_TYPE_TRAIT_EXPR_METHOD_ARGS(METHOD_NAME, __VA_ARGS__),         \
            RETURN_TYPE>)                                                    \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

// D_TYPE_TRAIT_HAS_BINARY_OP
//   macro: trait true iff `Type` supports binary `OP` between two instances
// of itself.
// (Was D_TRAIT_HAS_BINARY_OP.)
// D_INTERNAL_TYPE_TRAIT_11_HAS_BINARY_OP
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_BINARY_OP(TRAIT_NAME, OP)                 \
    D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME, D_TYPE_TRAIT_EXPR_BINARY_OP(OP))

// D_TYPE_TRAIT_HAS_UNARY_OP
//   macro: trait true iff `Type` supports prefix unary `OP`.
// (Was D_TRAIT_HAS_UNARY_OP.)
// D_INTERNAL_TYPE_TRAIT_11_HAS_UNARY_OP
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_UNARY_OP(TRAIT_NAME, OP)                  \
    D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME, D_TYPE_TRAIT_EXPR_UNARY_OP(OP))

// D_TYPE_TRAIT_HAS_BOOL_CONSTANT
//   macro: trait true iff `clean_t<Type>::MEMBER_NAME` is a constant usable as
// a bool template argument: a bool constant, an integral or enumeration
// constant of value 0 or 1, or a constexpr object with a constexpr conversion
// to bool. A static member function, a non-static data member, a type, an
// integral constant outside 0 and 1 (a narrowing conversion) and an absent
// name are not. MEMBER_NAME may be qualified (`capability::can_read`). Every
// failure is in substitution's immediate context, so none is a hard error.
// C++11 and up (see Portability, in the banner).
// D_INTERNAL_TYPE_TRAIT_11_HAS_BOOL_CONSTANT
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_BOOL_CONSTANT(TRAIT_NAME, MEMBER_NAME)  \
    D_INTERNAL_TYPE_TRAIT_11_TRUE(TRAIT_NAME,                                \
        std::integral_constant<bool,                                         \
                               ::djinterp::clean_t<Type>::MEMBER_NAME>)

// D_TYPE_TRAIT_OPT_IN
//   macro: the opt-in reading. TRAIT_NAME<Type>::value is the constant
// `clean_t<Type>::MEMBER_NAME` where D_TYPE_TRAIT_HAS_BOOL_CONSTANT holds and
// false otherwise, so a type opts into a property by declaring
// `static constexpr bool MEMBER_NAME = true;`, and a name that is no such
// constant opts into nothing. (Read by decltype and a cast to bool, as the
// probes did until 2026.11.11, a static member function of that name read as
// true - it decays to a pointer that is never null - and a non-static data
// member was a hard error.) A std::integral_constant, plus the _v companion.
// C++11 and up (see Portability, in the banner).
// D_INTERNAL_TYPE_TRAIT_11_OPT_IN
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_OPT_IN(TRAIT_NAME, MEMBER_NAME)             \
    template<typename Type,                                                  \
             typename = void>                                                \
    struct TRAIT_NAME : std::false_type                                      \
    {};                                                                      \
                                                                             \
    template<typename Type>                                                  \
    struct TRAIT_NAME<Type,                                                  \
        D_VOID_T<std::integral_constant<bool,                                \
                     ::djinterp::clean_t<Type>::MEMBER_NAME>>>               \
        : std::integral_constant<bool,                                       \
                                 ::djinterp::clean_t<Type>::MEMBER_NAME>     \
    {};                                                                      \
                                                                             \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

// D_TYPE_TRAIT_HAS_METHOD_WITH
//   macro: a method probe whose argument types are given at the use.
// TRAIT_NAME<Type, Args...> is true iff
// `std::declval<Type&>().METHOD_NAME(std::declval<Args>()...)` is well-formed:
// the call of METHOD_NAME on an lvalue Type with arguments of those types,
// as std::is_invocable takes a callable's. Type is taken as given, not
// cleaned, so TRAIT_NAME<const T, A> asks for the call on a const T. One
// trait so serves every signature a method name has: is_root(node_id) on an
// arena tree is has_is_root_method<const T, node_id>, and is_root() on an
// n-ary one has_is_root_method<const T>. The _v companion takes the same
// arguments.
//   Invoke inside the djinterp namespace: the void_t form keeps its detector
// in `internal`, as TRAIT_NAME##_helper (see Invocation scope, in the banner).
// C++11 and up.
// D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD_WITH
//   macro (internal): the same, from the void_t engine.
#define D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD_WITH(TRAIT_NAME, METHOD_NAME)    \
    NS_INTERNAL                                                              \
                                                                             \
        template<typename    Void,                                           \
                 typename    Type,                                           \
                 typename... Args>                                           \
        struct TRAIT_NAME##_helper : std::false_type                         \
        {};                                                                  \
                                                                             \
        template<typename    Type,                                           \
                 typename... Args>                                           \
        struct TRAIT_NAME##_helper<                                          \
            D_VOID_T<decltype(std::declval<Type&>().METHOD_NAME(             \
                std::declval<Args>()...))>,                                  \
            Type,                                                            \
            Args...> : std::true_type                                        \
        {};                                                                  \
                                                                             \
    NS_END                                                                   \
                                                                             \
    template<typename    Type,                                               \
             typename... Args>                                               \
    struct TRAIT_NAME                                                        \
        : internal::TRAIT_NAME##_helper<void, Type, Args...>                 \
    {};                                                                      \
                                                                             \
    D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS(TRAIT_NAME)


//==============================================================================
// 7.  "IS A SPECIALIZATION OF X" FAMILY  (partial specialization, not SFINAE)
//==============================================================================
//   A DIFFERENT mechanism from the engine above: it dispatches via partial
// specialization on a known class template rather than by substituting an
// expression.  Useful for "is this a foo<...>?" where there is no expression
// to probe.

// D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS
//   macro: core for the "is_X<Y>" partial-specialization pattern.  Emits the
// primary template (std::false_type) and a specialization on
// `TEMPLATE_NAME<Types...>` whose base is INHERIT_EXPR (may reference the
// deduced pack `Types...`).
//
//   Limitation: TEMPLATE_NAME must be a class template whose parameters are
// all typename-kind.  Templates with non-type or template-template parameters
// (e.g. std::array<T, N>) cannot be matched.
// (Was D_TRAIT_IS_SPECIALIZATION_OF_AS.)
#define D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS(TRAIT_NAME,                      \
                                             TEMPLATE_NAME,                  \
                                             INHERIT_EXPR)                   \
    template<typename Type>                                                 \
    struct TRAIT_NAME : std::false_type                                      \
    {};                                                                      \
                                                                             \
    template<typename... Types>                                             \
    struct TRAIT_NAME<TEMPLATE_NAME<Types...>> : INHERIT_EXPR               \
    {};

// D_TYPE_TRAIT_IS_SPECIALIZATION_OF
//   macro: one-line "is this a TEMPLATE_NAME<...>?" trait - std::true_type in
// the matching specialization, plus the `_v` companion.
// (Was D_TRAIT_IS_SPECIALIZATION_OF.)
#define D_TYPE_TRAIT_IS_SPECIALIZATION_OF(TRAIT_NAME, TEMPLATE_NAME)          \
    D_TYPE_TRAIT_IS_SPECIALIZATION_OF_AS(TRAIT_NAME,                          \
                                         TEMPLATE_NAME,                      \
                                         std::true_type)                    \
    D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)


//==============================================================================
// 8.  MEMBER-TYPEDEF EXTRACTION  (extract or fall back)
//==============================================================================

// D_TYPE_TRAIT_MEMBER_TYPE_OR
//   macro: define a SFINAE-safe extractor `TRAIT` yielding
// `clean_t<Type>::MEMBER` when present and FALLBACK otherwise, plus its
// `TRAIT##_t` alias.  Pass `void` for FALLBACK to reproduce the historical
// "produce void on absence" behavior.
//
//   Must be invoked inside the djinterp namespace: it opens an adjacent
// `internal` namespace for its helper.
// (Was member_traits' D_DEFINE_MEMBER_TYPE_OR.)
#define D_TYPE_TRAIT_MEMBER_TYPE_OR(TRAIT, MEMBER, FALLBACK)                  \
    NS_INTERNAL                                                              \
                                                                             \
        /* TRAIT##_helper                                                 */ \
        /*   trait: primary template (produces the fallback type).        */ \
        template<typename Type,                                             \
                 typename = void>                                            \
        struct TRAIT##_helper                                                \
        {                                                                    \
            using type = FALLBACK;                                           \
        };                                                                   \
                                                                             \
        /* TRAIT##_helper (success case)                                  */ \
        /*   trait: extracts clean_t<Type>::MEMBER when available.       */ \
        template<typename Type>                                             \
        struct TRAIT##_helper<Type,                                         \
            D_VOID_T<typename clean_t<Type>::MEMBER>>                       \
        {                                                                    \
            using type = typename clean_t<Type>::MEMBER;                    \
        };                                                                   \
                                                                             \
    NS_END  /* internal */                                                   \
                                                                             \
    /* TRAIT                                                              */ \
    /*   trait: SFINAE-safe extraction of MEMBER (or fallback).           */ \
    template<typename Type>                                                 \
    struct TRAIT : internal::TRAIT##_helper<Type>                           \
    {};                                                                      \
                                                                             \
    /* TRAIT##_t                                                          */ \
    /*   type: convenience alias for TRAIT<Type>::type.                  */ \
    template<typename Type>                                                 \
    using TRAIT##_t = typename TRAIT<Type>::type;


//==============================================================================
// 9.  THE C++20 REQUIRES ENGINE, AND THE ENGINE SELECTION
//==============================================================================

// D_INTERNAL_TYPE_TRAIT_20
//   macro (internal): emits TRAIT_NAME<Type> (the same two-parameter shape
// as the void_t engine's), false, and its partial specialization for
// <Type, void>, true where a requires-expression over REQUIREMENTS holds,
// plus the `_v` companion: the trait defined from the constraint, as decision
// 4.8 has it. C++20 with concepts.
//   Every form of this engine puts its requires-expression in a constraint
// on a partial specialization, never in a base-specifier: MSVC treats a
// private member as accessible in a requires-expression that is a base's
// template argument, so the probes there admitted private members on MSVC
// alone.
#if ( (D_ENV_LANG_IS_CPP20_OR_HIGHER) &&                                     \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS) )
    #define D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME, REQUIREMENTS)                \
        template<typename Type,                                             \
                 typename = void>                                            \
        struct TRAIT_NAME : std::false_type                                  \
        {};                                                                  \
                                                                             \
        template<typename Type>                                             \
            requires requires { REQUIREMENTS }                               \
        struct TRAIT_NAME<Type, void> : std::true_type                      \
        {};                                                                  \
                                                                             \
        D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

    // D_INTERNAL_TYPE_TRAIT_20_HAS_TYPE
    // D_INTERNAL_TYPE_TRAIT_20_HAS_STATIC_MEMBER
    // D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD
    // D_INTERNAL_TYPE_TRAIT_20_HAS_BINARY_OP
    // D_INTERNAL_TYPE_TRAIT_20_HAS_UNARY_OP
    //   macros (internal): the five named shapes, as requirements.
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_TYPE(TRAIT_NAME, TYPE_NAME)          \
        D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME,                                 \
            typename ::djinterp::clean_t<Type>::TYPE_NAME;)
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_STATIC_MEMBER(TRAIT_NAME,            \
                                                       MEMBER_NAME)           \
        D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME,                                  \
            requires ( (requires                                              \
                {                                                             \
                    typename ::djinterp::internal::                           \
                        trait_detect_static_member<                           \
                            decltype(&Type::MEMBER_NAME)>::type;              \
                }) ||                                                         \
                       (requires                                              \
                {                                                             \
                    typename ::djinterp::internal::                           \
                        trait_detect_enumerator<                              \
                            decltype((Type::MEMBER_NAME))>::type;             \
                }) );)
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD(TRAIT_NAME, METHOD_NAME)      \
        D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME,                                 \
            std::declval<Type&>().METHOD_NAME(                              \
                std::declval<typename Type::value_type>());)
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_BINARY_OP(TRAIT_NAME, OP)           \
        D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME,                                 \
            std::declval<const Type&>() OP std::declval<const Type&>();)
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_UNARY_OP(TRAIT_NAME, OP)            \
        D_INTERNAL_TYPE_TRAIT_20(TRAIT_NAME,                                 \
            OP std::declval<Type&>();)

    // D_INTERNAL_TYPE_TRAIT_20_HAS_BOOL_CONSTANT / _OPT_IN
    //   macro (internal): the bool-constant shape and the opt-in reading, as
    // documented above, from the requires engine: the constant is a
    // type-requirement on std::integral_constant<bool, ...>, in a constraint
    // on the partial specialization, so a name that cannot be one fails the
    // requirement rather than the build.
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_BOOL_CONSTANT(TRAIT_NAME,           \
                                                       MEMBER_NAME)          \
        template<typename Type,                                              \
                 typename = void>                                            \
        struct TRAIT_NAME : std::false_type                                  \
        {};                                                                  \
                                                                             \
        template<typename Type>                                              \
            requires requires {                                              \
                typename std::integral_constant<bool,                        \
                    ::djinterp::clean_t<Type>::MEMBER_NAME>;                 \
            }                                                                \
        struct TRAIT_NAME<Type, void> : std::true_type                       \
        {};                                                                  \
                                                                             \
        D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)
    #define D_INTERNAL_TYPE_TRAIT_20_OPT_IN(TRAIT_NAME, MEMBER_NAME)         \
        template<typename Type,                                              \
                 typename = void>                                            \
        struct TRAIT_NAME : std::false_type                                  \
        {};                                                                  \
                                                                             \
        template<typename Type>                                              \
            requires requires {                                              \
                typename std::integral_constant<bool,                        \
                    ::djinterp::clean_t<Type>::MEMBER_NAME>;                 \
            }                                                                \
        struct TRAIT_NAME<Type, void>                                        \
            : std::integral_constant<bool,                                   \
                                     ::djinterp::clean_t<Type>::MEMBER_NAME> \
        {};                                                                  \
                                                                             \
        D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

    // D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD_WITH
    //   macro (internal): D_TYPE_TRAIT_HAS_METHOD_WITH from the requires
    // engine: the void_t engine's helper, internal::TRAIT_NAME##_helper,
    // with the call as a simple requirement on its partial specialization.
    #define D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD_WITH(TRAIT_NAME,             \
                                                     METHOD_NAME)            \
        NS_INTERNAL                                                          \
                                                                             \
            template<typename    Void,                                       \
                     typename    Type,                                       \
                     typename... Args>                                       \
            struct TRAIT_NAME##_helper : std::false_type                     \
            {};                                                              \
                                                                             \
            template<typename    Type,                                       \
                     typename... Args>                                       \
                requires requires {                                          \
                    std::declval<Type&>().METHOD_NAME(                       \
                        std::declval<Args>()...);                            \
                }                                                            \
            struct TRAIT_NAME##_helper<void, Type, Args...>                  \
                : std::true_type                                             \
            {};                                                              \
                                                                             \
        NS_END                                                               \
                                                                             \
        template<typename    Type,                                           \
                 typename... Args>                                           \
        struct TRAIT_NAME                                                    \
            : internal::TRAIT_NAME##_helper<void, Type, Args...>             \
        {};                                                                  \
                                                                             \
        D_INTERNAL_TYPE_TRAIT_VALUE_BOOL_ARGS(TRAIT_NAME)

    // D_INTERNAL_TYPE_TRAIT_20_TRUE
    //   macro (internal): the requires engine's D_TYPE_TRAIT_TRUE: the same
    // two-parameter shape, false, and its partial specialization for
    // <Type, void>, constrained by a requires-expression whose one
    // type-requirement is that every type in `...` can be formed (void_t's
    // condition, as trait_detect_pack_sink spells it), plus the `_v`
    // companion. A requirement that cannot be formed for Type leaves the
    // constraint unsatisfied, as a failed substitution makes the void_t
    // engine's partial specialization not match.
    #define D_INTERNAL_TYPE_TRAIT_20_TRUE(TRAIT_NAME, ...)                    \
        template<typename Type,                                             \
                 typename = void>                                            \
        struct TRAIT_NAME : std::false_type                                  \
        {};                                                                  \
                                                                             \
        template<typename Type>                                             \
            requires requires {                                              \
                typename ::djinterp::internal::trait_detect_pack_sink<       \
                    __VA_ARGS__>::type;                                      \
            }                                                                \
        struct TRAIT_NAME<Type, void> : std::true_type                      \
        {};                                                                  \
                                                                             \
        D_TYPE_TRAIT_VALUE_BOOL(TRAIT_NAME)

    // D_INTERNAL_TYPE_TRAIT_20_TRUE_AS
    //   macro (internal): the requires engine's D_TYPE_TRAIT_TRUE_AS: the
    // primary template (std::false_type) and a partial specialization,
    // constrained by the requires-expression, whose base is INHERIT_EXPR.
    // INHERIT_EXPR may be formed only where the detection holds (it often
    // names the detected type), so it stays a specialization's base, chosen
    // by the constraint, rather than one arm of a std::conditional.
    #define D_INTERNAL_TYPE_TRAIT_20_TRUE_AS(TRAIT_NAME,                      \
                                             DETECTION_EXPR,                  \
                                             INHERIT_EXPR)                    \
        template<typename Type,                                             \
                 typename = void>                                            \
        struct TRAIT_NAME : std::false_type                                  \
        {};                                                                  \
                                                                             \
        template<typename Type>                                             \
            requires requires {                                              \
                typename ::djinterp::internal::trait_detect_type_sink<       \
                    DETECTION_EXPR>::type;                                   \
            }                                                                \
        struct TRAIT_NAME<Type, void> : INHERIT_EXPR                        \
        {};

    // D_TYPE_TRAIT_TRUE / D_TYPE_TRAIT_TRUE_AS
    //   macro: the engine and its parameterized core, as documented above,
    // from the requires engine at C++20.
    #define D_TYPE_TRAIT_TRUE                  D_INTERNAL_TYPE_TRAIT_20_TRUE
    #define D_TYPE_TRAIT_TRUE_AS               D_INTERNAL_TYPE_TRAIT_20_TRUE_AS

    // D_TYPE_TRAIT_HAS_TYPE / _HAS_STATIC_MEMBER / _HAS_METHOD /
    // _HAS_BINARY_OP / _HAS_UNARY_OP
    //   macro: the named shapes, as documented above, from the requires
    // engine at C++20.
    #define D_TYPE_TRAIT_HAS_TYPE              D_INTERNAL_TYPE_TRAIT_20_HAS_TYPE
    #define D_TYPE_TRAIT_HAS_STATIC_MEMBER                                    \
        D_INTERNAL_TYPE_TRAIT_20_HAS_STATIC_MEMBER
    #define D_TYPE_TRAIT_HAS_METHOD                                            \
        D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD
    #define D_TYPE_TRAIT_HAS_BINARY_OP                                        \
        D_INTERNAL_TYPE_TRAIT_20_HAS_BINARY_OP
    #define D_TYPE_TRAIT_HAS_UNARY_OP                                          \
        D_INTERNAL_TYPE_TRAIT_20_HAS_UNARY_OP
    #define D_TYPE_TRAIT_HAS_BOOL_CONSTANT                                    \
        D_INTERNAL_TYPE_TRAIT_20_HAS_BOOL_CONSTANT
    #define D_TYPE_TRAIT_OPT_IN                D_INTERNAL_TYPE_TRAIT_20_OPT_IN
    #define D_TYPE_TRAIT_HAS_METHOD_WITH                                      \
        D_INTERNAL_TYPE_TRAIT_20_HAS_METHOD_WITH
#else
    // D_TYPE_TRAIT_TRUE
    // D_TYPE_TRAIT_TRUE_AS
    //   macros: the engine, its core and the named shapes, from the void_t
    // engine at C++11 to C++17.
    #define D_TYPE_TRAIT_TRUE                  D_INTERNAL_TYPE_TRAIT_11_TRUE
    #define D_TYPE_TRAIT_TRUE_AS               D_INTERNAL_TYPE_TRAIT_11_TRUE_AS
    #define D_TYPE_TRAIT_HAS_TYPE              D_INTERNAL_TYPE_TRAIT_11_HAS_TYPE
    #define D_TYPE_TRAIT_HAS_STATIC_MEMBER                                    \
        D_INTERNAL_TYPE_TRAIT_11_HAS_STATIC_MEMBER
    #define D_TYPE_TRAIT_HAS_METHOD                                            \
        D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD
    #define D_TYPE_TRAIT_HAS_BINARY_OP                                        \
        D_INTERNAL_TYPE_TRAIT_11_HAS_BINARY_OP
    #define D_TYPE_TRAIT_HAS_UNARY_OP                                          \
        D_INTERNAL_TYPE_TRAIT_11_HAS_UNARY_OP
    #define D_TYPE_TRAIT_HAS_BOOL_CONSTANT                                    \
        D_INTERNAL_TYPE_TRAIT_11_HAS_BOOL_CONSTANT
    #define D_TYPE_TRAIT_OPT_IN                D_INTERNAL_TYPE_TRAIT_11_OPT_IN
    #define D_TYPE_TRAIT_HAS_METHOD_WITH                                      \
        D_INTERNAL_TYPE_TRAIT_11_HAS_METHOD_WITH
#endif  // C++20 with concepts

D_ENV_PP_VARIADIC_QUIET_END

#else  // below C++11: the named shapes from the sizeof engine

    // D_TYPE_TRAIT_HAS_TYPE
    // D_TYPE_TRAIT_HAS_STATIC_MEMBER
    // D_TYPE_TRAIT_HAS_METHOD
    // D_TYPE_TRAIT_HAS_BINARY_OP
    // D_TYPE_TRAIT_HAS_UNARY_OP
    //   macros: the named shapes, as documented above, from the sizeof engine.
    #define D_TYPE_TRAIT_HAS_TYPE              D_INTERNAL_TYPE_TRAIT_98_HAS_TYPE
    #define D_TYPE_TRAIT_HAS_STATIC_MEMBER                                    \
        D_INTERNAL_TYPE_TRAIT_98_HAS_STATIC_MEMBER
    #define D_TYPE_TRAIT_HAS_METHOD                                            \
        D_INTERNAL_TYPE_TRAIT_98_HAS_METHOD
    #define D_TYPE_TRAIT_HAS_BINARY_OP                                        \
        D_INTERNAL_TYPE_TRAIT_98_HAS_BINARY_OP
    #define D_TYPE_TRAIT_HAS_UNARY_OP                                          \
        D_INTERNAL_TYPE_TRAIT_98_HAS_UNARY_OP
    // (no D_TYPE_TRAIT_HAS_BOOL_CONSTANT, D_TYPE_TRAIT_OPT_IN or
    // D_TYPE_TRAIT_HAS_METHOD_WITH: Portability, in the banner)

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_META_TRAIT_DETECT_HPP
