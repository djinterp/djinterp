/*******************************************************************************
* djinterp [parsegen]                                               registry.hpp
*
*   The C++ face of the capability vocabulary and the stage registry.
*   `DFeatureSet` wraps the C mask in a strong type so a capability profile
* cannot be confused with any other integer and composes with `|`; it is one
* word, constexpr throughout, and converts to the C type implicitly, so a
* profile can be built at compile time and handed to a C query for nothing.
*
*   `DRegistry` derives from dj_parsegen_registry, adds no data member, and is
* asserted layout-identical.  `DStage` is an ALIAS rather than a derived type,
* for the same reason `instr` is: a registry is an array of them.
*
* HOW TO USE
* ----------
*   Build a capability profile as a DFeatureSet, register stages in a DRegistry,
* and ask the registry which stages a profile allows.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_PARSEGEN_REGISTRY_HEAP, set in modules/parsegen/config/c/cfg_parsegen.h.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parsegen/cpp/registry.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_REGISTRY_HPP
#define DJINTERP_PARSEGEN_REGISTRY_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_standard_layout
// djinterp
#include "../../parse/cpp/diagnostic.hpp"  // parse::diagnostics
#include "./parsegen.hpp"                  // framework root, NS_PARSEGEN
#include "../c/registry.h"                 // the C registry this layer faces
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t,
                                                       // uint32_t


NS_DJINTERP
NS_PARSEGEN

// DFeature
//   enum: one capability a grammar may use or a stage may handle.  A scoped
// enum over the C bits, so a capability cannot be passed where an opcode or a
// family identifier was meant.
enum class DFeature : re_std::uint64_t
{
    none                = D_PARSEGEN_FEATURE_NONE,
    ordered_choice      = D_PARSEGEN_ORDERED_CHOICE,
    unordered_choice    = D_PARSEGEN_UNORDERED_CHOICE,
    bounded_repeat      = D_PARSEGEN_BOUNDED_REPEAT,
    empty_production    = D_PARSEGEN_EMPTY_PRODUCTION,
    left_recursion      = D_PARSEGEN_LEFT_RECURSION,
    syntactic_predicate = D_PARSEGEN_SYNTACTIC_PREDICATE,
    precedence          = D_PARSEGEN_PRECEDENCE,
    rule_parameters     = D_PARSEGEN_RULE_PARAMETERS,
    character_class     = D_PARSEGEN_CHARACTER_CLASS,
    literal_string      = D_PARSEGEN_LITERAL_STRING,
    case_insensitive    = D_PARSEGEN_CASE_INSENSITIVE,
    unicode             = D_PARSEGEN_UNICODE,
    capture             = D_PARSEGEN_CAPTURE,
    host_action         = D_PARSEGEN_HOST_ACTION,
    error_recovery      = D_PARSEGEN_ERROR_RECOVERY,
    token_stream        = D_PARSEGEN_TOKEN_STREAM,
    indentation         = D_PARSEGEN_INDENTATION,
    lookahead_k         = D_PARSEGEN_LOOKAHEAD_K,
    ambiguity           = D_PARSEGEN_AMBIGUITY,
    memoization         = D_PARSEGEN_MEMOIZATION,
    incremental         = D_PARSEGEN_INCREMENTAL
};

// DFeatureSet
//   class: a set of capabilities.  One word, constexpr throughout, and
// implicitly convertible to the C mask, so a profile declared at compile time
// costs exactly what the integer costs.
class DFeatureSet
{
public:
    // DFeatureSet
    //   constructor: the empty set.
    constexpr DFeatureSet() noexcept
        : m_bits(0u)
    {}

    // DFeatureSet
    //   constructor: the set of one capability.
    constexpr DFeatureSet(
        DFeature _feature
    ) noexcept
        : m_bits(static_cast<re_std::uint64_t>(_feature))
    {}

    // DFeatureSet
    //   constructor: adopts a raw mask, for a bit outside the named range.
    explicit constexpr DFeatureSet(
        dj_parsegen_features _bits
    ) noexcept
        : m_bits(_bits)
    {}

    // operator dj_parsegen_features
    //   function: the underlying mask, so every C entry point takes this type
    // directly.
    constexpr
    operator dj_parsegen_features() const noexcept
    {
        return m_bits;
    }

    // operator|
    //   function: the union of two sets.
    constexpr
    DFeatureSet operator|(
        const DFeatureSet& _other
    ) const noexcept
    {
        return DFeatureSet(m_bits | _other.m_bits);
    }

    // operator|=
    //   function: adds another set to this one.
    D_CONSTEXPR_CPP14
    DFeatureSet& operator|=(
        const DFeatureSet& _other
    ) noexcept
    {
        m_bits |= _other.m_bits;

        return *this;
    }

    // operator&
    //   function: the intersection of two sets.
    constexpr
    DFeatureSet operator&(
        const DFeatureSet& _other
    ) const noexcept
    {
        return DFeatureSet(m_bits & _other.m_bits);
    }

    // has
    //   accessor: whether every capability of another set is present.
    constexpr
    bool has(
        const DFeatureSet& _required
    ) const noexcept
    {
        return (m_bits & _required.m_bits) == _required.m_bits;
    }

    // any
    //   accessor: whether any capability of another set is present.  The
    // rejection test.
    constexpr
    bool any(
        const DFeatureSet& _probe
    ) const noexcept
    {
        return (m_bits & _probe.m_bits) != 0u;
    }

    // missing
    //   accessor: the capabilities another set requires that this lacks -
    // what a diagnostic prints rather than merely that something did not fit.
    constexpr
    DFeatureSet missing(
        const DFeatureSet& _required
    ) const noexcept
    {
        return DFeatureSet(_required.m_bits & ~m_bits);
    }

    // empty
    //   accessor: whether the set holds any capability.
    constexpr
    bool empty() const noexcept
    {
        return (m_bits == 0u);
    }

    // render
    //   function: writes the named bits into a caller buffer, `|`-separated.
    std::size_t render(
        char*       _out,
        std::size_t _size
    ) const noexcept
    {
        return d_parsegen_features_render(m_bits, _out, _size);
    }

private:
    dj_parsegen_features m_bits;
};

// operator|
//   function: builds a set from two capabilities, so a profile reads as
// `DFeature::ordered_choice | feature::capture`.
constexpr
DFeatureSet operator|(
    DFeature _left,
    DFeature _right
) noexcept
{
    return DFeatureSet(_left) | DFeatureSet(_right);
}

// DStageKind
//   enum: what part of the pipeline a stage occupies.
enum class DStageKind : re_std::uint32_t
{
    frontend = D_PARSEGEN_STAGE_FRONTEND,
    pass     = D_PARSEGEN_STAGE_PASS,
    family   = D_PARSEGEN_STAGE_FAMILY,
    backend  = D_PARSEGEN_STAGE_BACKEND
};

// DStage
//   type: one registrable stage, unchanged.  An alias rather than a derived
// type, because a registry is an array of them.
using DStage = ::dj_parsegen_stage;

// DRegistry
//   class: the stages a pipeline can be built from, with lifetime.  Move-only,
// as every owning container here is.
class DRegistry : public dj_parsegen_registry
{
public:
    using const_iterator = const DStage*;

    // DRegistry
    //   constructor: an empty registry owning nothing.
    DRegistry() noexcept
    {
        d_parsegen_registry_init(this, nullptr, 0u);
    }

    // DRegistry
    //   constructor: a registry over a caller-supplied table.
    DRegistry(
        DStage*           _stages,
        re_std::uint32_t _capacity
    ) noexcept
    {
        d_parsegen_registry_init(this, _stages, _capacity);
    }

    DRegistry(
        const DRegistry& _other
    ) = delete;
    DRegistry& operator=(
        const DRegistry& _other
    ) = delete;

    // DRegistry
    //   constructor: takes over another registry's table and ownership.
    DRegistry(
        DRegistry&& _other
    ) noexcept
        : dj_parsegen_registry(_other)
    {
        d_parsegen_registry_init(&_other, nullptr, 0u);
    }

    // operator=
    //   function: releases this registry, then takes over another's.
    DRegistry&
    operator=(
        DRegistry&& _other
    ) noexcept
    {
        // guard against self-move, which would release the table being taken
        if (this != &_other)
        {
            d_parsegen_registry_release(this);

            static_cast<dj_parsegen_registry&>(*this) = _other;

            d_parsegen_registry_init(&_other, nullptr, 0u);
        }

        return *this;
    }

    // ~registry
    //   destructor: releases any table this registry owns.
    ~DRegistry() noexcept
    {
        d_parsegen_registry_release(this);
    }

#if (D_INTERNAL_PARSEGEN_REGISTRY_HEAP == 1)
    // reserve
    //   function: replaces this registry's table with one it allocates and
    // owns, which then grows on demand.
    D_NODISCARD bool reserve(
        re_std::uint32_t _capacity = 0u
    ) noexcept
    {
        d_parsegen_registry_release(this);

        return (d_parsegen_registry_init_heap(this, _capacity) == 0);
    }
#endif  // D_INTERNAL_PARSEGEN_REGISTRY_HEAP

    // add
    //   function: registers a stage, replacing any earlier one of the same
    // kind and name.
    D_NODISCARD bool add(
        const DStage& _stage
    ) noexcept
    {
        return (d_parsegen_registry_add(this, &_stage) == 0);
    }

    // find
    //   accessor: the stage of one kind registered under a name, or null.  A
    // failure is explained through the sink, listing what is registered.
    const DStage* find(
        DStageKind          _kind,
        const char*         _name,
        dj_parse_diag_sink* _diag = nullptr
    ) const noexcept
    {
        return d_parsegen_registry_find(this,
                                        static_cast<re_std::uint32_t>(_kind),
                                        _name,
                                        _diag);
    }

    // select
    //   accessor: the stage of one kind best suited to a capability profile,
    // or null.  A failure is explained candidate by candidate, each with the
    // capability that ruled it out.
    const DStage* select(
        DStageKind          _kind,
        const DFeatureSet&  _features,
        dj_parse_diag_sink* _diag = nullptr
    ) const noexcept
    {
        return d_parsegen_registry_select(this,
                                          static_cast<re_std::uint32_t>(_kind),
                                          _features,
                                          _diag);
    }

    // count_of
    //   accessor: how many stages of one kind are registered.
    re_std::uint32_t count_of(
        DStageKind _kind
    ) const noexcept
    {
        return d_parsegen_registry_count_of(
                   this,
                   static_cast<re_std::uint32_t>(_kind));
    }

    // size
    //   accessor: how many stages are registered, of every kind.
    D_CONSTEXPR_CPP14
    re_std::uint32_t size() const noexcept
    {
        return count;
    }

    // begin
    //   accessor: a pointer to the first registered stage.
    D_CONSTEXPR_CPP14
    const_iterator begin() const noexcept
    {
        return stages;
    }

    // end
    //   accessor: a pointer one past the last registered stage.
    D_CONSTEXPR_CPP14
    const_iterator end() const noexcept
    {
        return (stages != nullptr) ? (stages + count) : nullptr;
    }
};

// DFixedRegistry
//   class: a registry carrying its own table.  The usual shape: a build links
// in the stages it wants and registers them once, allocating nothing.
template<re_std::uint32_t Capacity>
class DFixedRegistry : public DRegistry
{
public:
    // DFixedRegistry
    //   constructor: binds the embedded table as this registry's storage.
    DFixedRegistry() noexcept
    {
        d_parsegen_registry_init(this, m_stages, Capacity);
    }

private:
    DStage m_stages[Capacity];
};

//   The claim these types cost nothing over the C ones, checked.
D_STATIC_ASSERT(sizeof(DFeatureSet) == sizeof(dj_parsegen_features),
                "parsegen::feature_set must be exactly the mask it wraps");
D_STATIC_ASSERT(std::is_trivially_copyable<DFeatureSet>::value,
                "parsegen::feature_set must remain trivially copyable");
D_STATIC_ASSERT(sizeof(DRegistry) == sizeof(dj_parsegen_registry),
                "parsegen::registry must add no data member");
D_STATIC_ASSERT(alignof(DRegistry) == alignof(dj_parsegen_registry),
                "parsegen::registry must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DRegistry>::value,
                "parsegen::registry must remain standard-layout");

NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_REGISTRY_HPP
