/*******************************************************************************
* djinterp [parse]                                                   machine.hpp
*
*   The C++ face of the execution substrate declared in machine.h.
*   `DMachine` derives from dj_parse_machine and `DOpSet` from dj_parse_op_set,
* neither adds a data member, and both are asserted layout-identical to their
* base - so a C++ driver hands its machine to a C operator, or a C driver
* dispatches into a C++ handler, with nothing in between.
*
*   The registration surface is where the C++ side earns its place.  A
* voperator is a plain function pointer plus a context pointer, which is what
* keeps the registry a POD and callable from either language; writing one by
* hand means spelling out the C signature and casting the context back.  The
* def() overloads below take an ordinary callable instead and generate that
* trampoline as a template, so a stateless handler registers as an empty
* functor over `machine&` - from C++20, where a lambda first has a default
* constructor, as a captureless lambda - and still costs exactly one indirect
* call to a function that inlines its body.  No std::function, no allocation,
* no type erasure beyond the function pointer the C ABI already required.
*
*   ONE CAST, DOCUMENTED.  The trampolines receive dj_parse_machine* and hand
* the handler a machine&.  That is valid because machine is standard-layout
* and adds no member, making it pointer-interconvertible with its base
* subobject - but only for an object that really is a `DMachine`.  Every
* machine the C++ layer creates is one; a machine created in C is not, so
* def_raw() exists for handlers that must serve those.  as_machine() is the
* single place the conversion happens.
*
* HOW TO USE
* ----------
*   Declare a DMachine and a DOpSet, register each operator with def() from an
* ordinary callable, and hand the machine to a C or a C++ driver.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_PARSE_OP_SET_HEAP, set in modules/parse/config/c/cfg_parse.h.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/machine.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MACHINE
    -----------
    1.  The run-state
         1.  DMachine
    2.  Conversion
         1.  as_machine
2.  OPERATORS
    ---------
    1.  The operator
         1.  voperator
         2.  DOp
    2.  The operator protocol
         1.  Voperator
         2.  StatelessVoperator
    3.  Trampolines
         1.  stateless_thunk
         2.  free_thunk
         3.  object_thunk
         4.  state_thunk
3.  THE REGISTRY
    ------------
    1.  The registry
         1.  DOpSet
    2.  Self-contained storage
         1.  DFixedOpSet
    3.  Layout guarantees
*/

#ifndef DJINTERP_PARSE_MACHINE_HPP
#define DJINTERP_PARSE_MACHINE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::is_standard_layout, std::is_empty,
                        // std::is_invocable_v
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./diagnostic.hpp"           // parse::diagnostics, parse::span,
                                      // NS_PARSE
#include "../c/machine.h"             // the C substrate this layer faces
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                       // uint32_t


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  THE MACHINE
//==============================================================================

// 1.1    The run-state
//------------------------------------------------------------------------------
// 1.1.1
// DMachine
//   struct: the shared run-state.  Public-payload layout inherited from the C
// struct - the substrate IS the protocol the operators manipulate - so
// handlers read and write `ext`, `halted`, and `ok` directly.
struct DMachine : dj_parse_machine
{
    // DMachine
    //   constructor: a fresh, un-halted run reporting into no sink.
    DMachine() noexcept
    {
        d_parse_machine_init(this, nullptr);
    }

    // DMachine
    //   constructor: a fresh, un-halted run reporting into a sink.
    explicit
    DMachine(
        dj_parse_diag_sink& _diag
    ) noexcept
    {
        d_parse_machine_init(this, &_diag);
    }

    // reset
    //   function: returns the machine to a fresh run against the same sink.
    void reset() noexcept
    {
        d_parse_machine_init(this, diag);

        return;
    }

    // halt
    //   function: stops the run and records its outcome.
    void halt(
        bool _ok
    ) noexcept
    {
        d_parse_machine_halt(this, _ok ? 1 : 0);

        return;
    }

    // fail
    //   function: stops the run as failed and reports why through the sink.
    void fail(
        re_std::uint16_t _domain,
        re_std::uint16_t _code,
        const DSpan&     _span,
        const char*      _message
    ) noexcept
    {
        d_parse_machine_fail(this, _domain, _code, _span, _message);

        return;
    }

    // step
    //   function: charges one dispatch against the step budget, returning
    // false once the run is halted or the budget is spent.
    bool step() noexcept
    {
        return (d_parse_machine_step(this) != 0);
    }

    // running
    //   accessor: whether the run may continue.
    D_CONSTEXPR_CPP14
    bool running() const noexcept
    {
        return (halted == 0);
    }

    // succeeded
    //   accessor: whether the run halted successfully.  Meaningful only once
    // the run has halted.
    D_CONSTEXPR_CPP14
    bool succeeded() const noexcept
    {
        return ( (halted != 0) &&
                 (ok != 0) );
    }

    // extension
    //   accessor: the active family's private state, typed.  The driver that
    // set `ext` is the only code that knows this type.
    template<typename State>
    State* extension() const noexcept
    {
        return static_cast<State*>(ext);
    }

    // bind
    //   function: points `ext` at the family state for this run.
    template<typename State>
    void bind(
        State& _state
    ) noexcept
    {
        ext = static_cast<void*>(&_state);

        return;
    }
};

// 1.2    Conversion
//------------------------------------------------------------------------------
// 1.2.1
// as_machine
//   function: views a C machine as its C++ face.  The single sanctioned
// conversion point; see the banner for the guarantee it rests on and the
// condition under which it holds.
inline
DMachine& as_machine(
    dj_parse_machine& _raw
) noexcept
{
    return static_cast<DMachine&>(_raw);
}


//==============================================================================
// 2.  OPERATORS
//==============================================================================

// 2.1    The operator
//------------------------------------------------------------------------------
// 2.1.1
// voperator
//   type: the C-ABI operator signature - an effect on the machine, taking its
// context pointer.  Registered handlers are always this; the def() overloads
// below produce one from friendlier shapes.
using DVoperator = ::dj_parse_voperator;

// 2.1.2
// DOp
//   type: one registered operator - what to call, what to pass it, and what
// to call it in a trace.
using DOp = ::dj_parse_op;

// 2.2    The operator protocol
//------------------------------------------------------------------------------
#if defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                               \
    (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1)

    // 2.2.1
    // Voperator
    //   concept: names the operator protocol - anything invocable as
    // `void(machine&)`.  PascalCase per the project's concept convention.
    template<typename Op>
    concept Voperator = requires(Op _op, DMachine& _machine)
    {
        _op(_machine);
    };

    // 2.2.2
    // StatelessVoperator
    //   concept: a Voperator that carries nothing - a captureless lambda or
    // an empty functor.  These register with no context pointer at all, which
    // is the case that reduces to a direct call after inlining.
    template<typename Op>
    concept StatelessVoperator = ( Voperator<Op>             &&
                                   std::is_empty<Op>::value  &&
                                   std::is_default_constructible<Op>::value );

    // D_INTERNAL_PARSE_VOP
    //   macro: what heads a template's operator parameter: the concept that
    // checks it where the language has concepts, and typename where not.
    #define D_INTERNAL_PARSE_VOP            Voperator
    // D_INTERNAL_PARSE_VOP_STATELESS
    //   macro: the same, for an operator that carries nothing.
    #define D_INTERNAL_PARSE_VOP_STATELESS  StatelessVoperator

#else

    // D_INTERNAL_PARSE_VOP
    //   macro: an operator parameter's head, unchecked.
    #define D_INTERNAL_PARSE_VOP            typename
    // D_INTERNAL_PARSE_VOP_STATELESS
    //   macro: a stateless operator parameter's head, unchecked.
    #define D_INTERNAL_PARSE_VOP_STATELESS  typename

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 2.3    Trampolines
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // stateless_thunk
    //   function: the C-ABI shim for a callable that carries nothing.  The
    // context slot is unused and the functor is constructed on the spot, so
    // an optimiser sees straight through to the handler body.
    template<typename Fn>
    void stateless_thunk(
        dj_parse_machine* _machine,
        void*             _ctx
    )
    {
        (void)_ctx;

        Fn{}(as_machine(*_machine));

        return;
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // a template<auto> parameter
    // 2.3.2
    // free_thunk
    //   function: the C-ABI shim for a free function taking only the machine.
    // The function is a template argument, so the shim is a direct call with
    // an unused context slot.
    template<auto Fn>
    void free_thunk(
        dj_parse_machine* _machine,
        void*             _ctx
    )
    {
        (void)_ctx;

        Fn(as_machine(*_machine));

        return;
    }
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // 2.3.3
    // object_thunk
    //   function: the C-ABI shim for a callable the caller owns and keeps
    // alive, reached through the context slot.
    template<typename Obj>
    void object_thunk(
        dj_parse_machine* _machine,
        void*             _ctx
    )
    {
        (*static_cast<Obj*>(_ctx))(as_machine(*_machine));

        return;
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // a template<auto> parameter
    // 2.3.4
    // state_thunk
    //   function: the C-ABI shim for a free function taking the machine and
    // its family's state.  The function is a template argument, so the call is
    // direct and only the state travels through the context slot.
    template<auto     Fn,
             typename State>
    void state_thunk(
        dj_parse_machine* _machine,
        void*             _ctx
    )
    {
        Fn(as_machine(*_machine), *static_cast<State*>(_ctx));

        return;
    }
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_END  // internal


//==============================================================================
// 3.  THE REGISTRY
//==============================================================================

// 3.1    The registry
//------------------------------------------------------------------------------
// 3.1.1
// DOpSet
//   class: a family's opcode-to-operator table, with lifetime.  Derives from
// the C registry and adds no data member, so `&ops` is a dj_parse_op_set* the
// moment a C driver asks for one.  Move-only for the same reason the sink is.
class DOpSet : public dj_parse_op_set
{
public:
    // DOpSet
    //   constructor: an empty registry over one opcode space, owning nothing.
    explicit
    DOpSet(
        re_std::uint16_t _family = 0u
    ) noexcept
    {
        d_parse_op_set_init(this, _family, nullptr, 0u);
    }

    // DOpSet
    //   constructor: a registry over a caller-supplied table.
    DOpSet(
        re_std::uint16_t _family,
        dj_parse_op*     _ops,
        re_std::uint32_t _capacity
    ) noexcept
    {
        d_parse_op_set_init(this, _family, _ops, _capacity);
    }

    DOpSet(
        const DOpSet& _other
    ) = delete;
    DOpSet& operator=(
        const DOpSet& _other
    ) = delete;

    // DOpSet
    //   constructor: takes over another registry's table and ownership.
    DOpSet(
        DOpSet&& _other
    ) noexcept
        : dj_parse_op_set(_other)
    {
        d_parse_op_set_init(&_other, _other.family, nullptr, 0u);
    }

    // operator=
    //   function: releases this registry, then takes over another's.
    DOpSet&
    operator=(
        DOpSet&& _other
    ) noexcept
    {
        // guard against self-move, which would release the table being taken
        if (this != &_other)
        {
            d_parse_op_set_release(this);

            static_cast<dj_parse_op_set&>(*this) = _other;

            d_parse_op_set_init(&_other, _other.family, nullptr, 0u);
        }

        return *this;
    }

    // ~op_set
    //   destructor: releases any table this registry owns.
    ~DOpSet() noexcept
    {
        d_parse_op_set_release(this);
    }

#if (D_INTERNAL_PARSE_OP_SET_HEAP == 1)
    // reserve
    //   function: replaces this registry's table with one it allocates and
    // owns, which then grows on demand.  Returns false if refused.
    D_NODISCARD bool reserve(
        re_std::uint32_t _capacity = 0u
    ) noexcept
    {
        const re_std::uint16_t space = family;

        d_parse_op_set_release(this);

        return (d_parse_op_set_init_heap(this, space, _capacity) == 0);
    }
#endif  // D_INTERNAL_PARSE_OP_SET_HEAP

    // def_raw
    //   function: registers a C-ABI operator directly.  The form to use for a
    // handler that must also serve machines created outside C++.
    D_NODISCARD bool def_raw(
        int         _code,
        const char* _name,
        DVoperator  _fn,
        void*       _ctx = nullptr
    ) noexcept
    {
        return (d_parse_op_set_def(this, _code, _name, _fn, _ctx) == 0);
    }

    // def
    //   function: registers a callable that carries nothing: an empty functor
    // at every level and, from C++20, a captureless lambda.  The trampoline
    // constructs its callable on the spot, and before C++20 a lambda has no
    // default constructor; below it, def_raw() takes a captureless lambda of
    // the C signature, as the function pointer it converts to.  No context
    // pointer is stored and the trampoline inlines away.
    template<D_INTERNAL_PARSE_VOP_STATELESS Fn>
    D_NODISCARD bool def(
        int         _code,
        const char* _name,
        Fn
    ) noexcept
    {
        D_STATIC_ASSERT(std::is_empty<Fn>::value,
                        "this def() takes a callable that captures nothing; "
                        "use def_object for one that owns state, or def_raw "
                        "for a plain C-ABI operator");
        D_STATIC_ASSERT(std::is_default_constructible<Fn>::value,
                        "this def() constructs its callable on the spot, and a "
                        "lambda has no default constructor before C++20; below "
                        "it pass an empty functor, or use def_object or "
                        "def_raw");

        return def_raw(_code, _name, &internal::stateless_thunk<Fn>, nullptr);
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // a template<auto> parameter
    // def
    //   function: registers a free function taking only the machine - the
    // shape most handlers written in C++ take.  The function is a template
    // argument, so the dispatch is one indirect call to a direct call.
    template<auto Fn>
    D_NODISCARD bool def(
        int         _code,
        const char* _name
    ) noexcept
    {
        D_STATIC_ASSERT((std::is_invocable<decltype(Fn), DMachine&>::value),
                        "this def() takes a function callable as (machine&); "
                        "use def_state for one that also takes family state");

        return def_raw(_code, _name, &internal::free_thunk<Fn>, nullptr);
    }
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // def_object
    //   function: registers a callable the caller owns.  The object must
    // outlive every dispatch through this registry.
    template<D_INTERNAL_PARSE_VOP Obj>
    D_NODISCARD bool def_object(
        int         _code,
        const char* _name,
        Obj&        _object
    ) noexcept
    {
        return def_raw(_code,
                       _name,
                       &internal::object_thunk<Obj>,
                       static_cast<void*>(&_object));
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // a template<auto> parameter
    // def_state
    //   function: registers a free function taking the machine and its
    // family's state.  The function is known at compile time, so the dispatch
    // is one indirect call to a direct call.
    template<auto Fn,
             typename State>
    D_NODISCARD bool def_state(
        int         _code,
        const char* _name,
        State&      _state
    ) noexcept
    {
        D_STATIC_ASSERT((std::is_invocable<decltype(Fn),
                                           DMachine&,
                                           State&>::value),
                        "def_state takes a function callable as "
                        "(machine&, State&)");

        return def_raw(_code,
                       _name,
                       &internal::state_thunk<Fn, State>,
                       static_cast<void*>(&_state));
    }
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    // find
    //   accessor: the operator registered for an opcode, or null.
    const DOp* find(
        int _code
    ) const noexcept
    {
        return d_parse_op_set_find(this, _code);
    }

    // name_of
    //   accessor: the display name registered for an opcode, or "?".
    const char* name_of(
        int _code
    ) const noexcept
    {
        return d_parse_op_set_name(this, _code);
    }

    // dispatch
    //   function: charges a step, then runs the operator for an opcode.  An
    // unregistered opcode halts the run and reports it.
    bool dispatch(
        DMachine& _machine,
        int       _code
    ) const noexcept
    {
        return (d_parse_op_set_dispatch(&_machine, this, _code) != 0);
    }

    // covers
    //   accessor: whether this registry implements every opcode another one
    // defines.  The gate that keeps a second reading of one opcode space
    // honest - an interpreter and a compiler over the same program, say.
    bool covers(
        const dj_parse_op_set& _reference,
        int*                   _missing = nullptr
    ) const noexcept
    {
        return (d_parse_op_set_covers(this, &_reference, _missing) != 0);
    }

    // size
    //   accessor: one past the highest opcode ever defined.
    D_CONSTEXPR_CPP14
    re_std::uint32_t size() const noexcept
    {
        return count;
    }

    // space
    //   accessor: which private opcode space this registry reads.
    D_CONSTEXPR_CPP14
    re_std::uint16_t space() const noexcept
    {
        return family;
    }
};

// 3.2    Self-contained storage
//------------------------------------------------------------------------------
// 3.2.1
// DFixedOpSet
//   class: a registry carrying its own table, for a family whose opcode space
// is known at compile time - which is every family, since an opcode space is
// an enum.  Allocates nothing.
template<re_std::uint32_t Capacity>
class DFixedOpSet : public DOpSet
{
public:
    // DFixedOpSet
    //   constructor: binds the embedded table as this registry's storage.
    explicit
    DFixedOpSet(
        re_std::uint16_t _family = 0u
    ) noexcept
    {
        d_parse_op_set_init(this, _family, m_ops, Capacity);
    }

private:
    dj_parse_op m_ops[Capacity];
};

// 3.3    Layout guarantees
//------------------------------------------------------------------------------
//   The claim this header makes is that its types cost nothing over the C
// ones.  These assertions are that claim, checked.
D_STATIC_ASSERT(sizeof(DMachine) == sizeof(dj_parse_machine),
                "parse::machine must add no data member");
D_STATIC_ASSERT(alignof(DMachine) == alignof(dj_parse_machine),
                "parse::machine must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DMachine>::value,
                "parse::machine must remain standard-layout, since the "
                "trampolines rest on pointer-interconvertibility with its "
                "base");
D_STATIC_ASSERT(sizeof(DOpSet) == sizeof(dj_parse_op_set),
                "parse::op_set must add no data member");
D_STATIC_ASSERT(alignof(DOpSet) == alignof(dj_parse_op_set),
                "parse::op_set must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DOpSet>::value,
                "parse::op_set must remain standard-layout");

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_MACHINE_HPP
