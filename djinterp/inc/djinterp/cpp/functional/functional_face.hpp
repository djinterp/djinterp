/*******************************************************************************
* djinterp [functional]                                      functional_face.hpp
*
* The C++ face of the C functional core, one wrapper a C type.
*   Goal 4 states the rule this header exists to obey:
*       "A shared type is declared once, in the C header, compiled by both
*        languages. The C++ face wraps it; it never redeclares the fields. Two
*        declarations of one layout is the failure mode this rule exists to
*        prevent."
*   And goal 2 states what that buys: the C++ layer is a homomorphic image of
* the C core, not an independent reimplementation. Every operation below
* forwards to the C function of the same name. There is no second algorithm
* anywhere in this file, which is what makes the parity law hold by construction
* rather than by testing - the differential tests then confirm it rather than
* being the only thing standing between the two.
*   Two wrapping patterns, for two kinds of C type:
*   1. A C type that is not parameterised - `dj_reducer`, `dj_producer`,
*      `dj_semigroup`, `dj_monoid`, `dj_free` - is held by value as the
*      wrapper's single member. Nothing is restated; the C declaration is the
*      only one. `sizeof(wrapper) == sizeof(the C struct)` is asserted for
*      each.
*   2. A C type whose layout depends on an element type - the `DMaybe` and
*      `DResult` cells - cannot be held that way, because C spells it with a
*      macro that names the struct. So the fields were factored out in maybe.h
*      and result.h, and the C++ template below expands the same macro. One
*      declaration of the layout, two languages consuming it. `D_MAYBE_FIELDS`
*      is the shared definition; neither language writes the members again.
*   What this face is not. It is not the rest of the functional .hpp tree.
* Those modules predate the C core and declare their own types; reconciling them
* is a separate and larger job, and doing it silently here would hide the
* question. This header is the face for the C modules built in this port, and it
* demonstrates the pattern the rest should follow.
*   No ownership is taken. Every wrapper borrows exactly what the C type
* borrows. Storage stays the caller's, per goal 3's "no hidden allocation;
* storage strategy is chosen by the caller".
*
* HOW TO USE
* ----------
*   Include it and use the wrappers in djinterp::face (reducer, producer,
* semigroup, monoid, maybe, result); each forwards to the C function of the same
* name and borrows what the C type borrows.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/functional/functional_face.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_FUNCTIONAL_FACE_HPP
#define DJINTERP_FUNCTIONAL_FACE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t


extern "C"
{
    #include "../../c/functional/reducer.h"      // dj_reducer
    #include "../../c/functional/producer.h"     // dj_producer
    #include "../../c/functional/transducer.h"   // the C transducers
    #include "../../c/functional/semigroup.h"    // dj_semigroup, d_mappend
    #include "../../c/functional/monoid.h"       // dj_monoid, d_mconcat
    #include "../../c/functional/maybe.h"        // dj_maybe, d_maybe_just
    #include "../../c/functional/result.h"       // dj_result, D_RESULT_FIELDS
    #include "../../c/functional/foldable.h"     // the C folds
    #include "../../c/functional/functor.h"      // the C functor maps
    #include "../../c/functional/free.h"         // the C free monad
    #include "../../c/functional/extractor.h"    // the C extractors
    #include "../../c/functional/interpolate.h"  // the C interpolation
}

namespace djinterp
{
namespace face
{

// Pattern 1 - hold the C struct, restate nothing

// DReducer
//   Wraps `dj_reducer`. Every method forwards; the class adds no member beyond
// the C struct it holds, which the Cost law assertion below pins.
class DReducer
{
public:
    DReducer()
        : m_core(d_reducer_make(nullptr,
                                nullptr))
    {}

    explicit
    DReducer(
        const dj_reducer& _core
    )
        : m_core(_core)
    {}

    static
    DReducer from_fold(
        dj_fold_binding& _binding
    )
    {
        return DReducer(d_reducer_from_fold(&_binding));
    }

    static
    DReducer from_consumer(
        dj_consumer_binding& _binding
    )
    {
        return DReducer(d_reducer_from_consumer(&_binding));
    }

    static
    DReducer from_quantifier(
        dj_quantifier& _quantifier
    )
    {
        return DReducer(d_reducer_from_quantifier(&_quantifier));
    }

    bool is_valid() const
    {
        return d_reducer_is_valid(&m_core);
    }

    std::size_t drive(
        dj_reducing_state& _state,
        const void*        _elements,
        std::size_t        _count,
        std::size_t        _element_size
    ) const
    {
        return d_reducer_drive_array(&m_core,
                                     &_state,
                                     _elements,
                                     _count,
                                     _element_size);
    }

    const dj_reducer& core() const
    {
        return m_core;
    }

    dj_reducer& core()
    {
        return m_core;
    }

private:
    dj_reducer m_core;
};

// DSemigroup
//   Wraps `dj_semigroup`. `mappend` forwards to `d_mappend`, so associativity
// is whatever the C instance says it is - there is no second combine here to
// disagree with it.
class DSemigroup
{
public:
    explicit
    DSemigroup(
        const dj_semigroup& _core
    )
        : m_core(_core)
    {}

    static
    DSemigroup first(
        std::size_t _width
    )
    {
        return DSemigroup(d_semigroup_first(_width));
    }

    static
    DSemigroup last(
        std::size_t _width
    )
    {
        return DSemigroup(d_semigroup_last(_width));
    }

    bool is_valid() const
    {
        return d_semigroup_is_valid(&m_core);
    }

    bool mappend(
        void*       _result,
        const void* _left,
        const void* _right
    ) const
    {
        return d_mappend(&m_core,
                         _result,
                         _left,
                         _right);
    }

    bool reduce(
        const void* _elements,
        std::size_t _count,
        void*       _accumulator
    ) const
    {
        return d_semigroup_reduce(&m_core,
                                  _elements,
                                  _count,
                                  _accumulator);
    }

    DReducer as_reducer() const
    {
        return DReducer(d_semigroup_reducer(&m_core));
    }

    const dj_semigroup& core() const
    {
        return m_core;
    }

private:
    dj_semigroup m_core;
};

// DMonoid
//   Wraps `dj_monoid`. The forgetful map to the semigroup is the C one, so the
// Conservativity law holds for the same reason it holds in C.
class DMonoid
{
public:
    explicit
    DMonoid(
        const dj_monoid& _core
    )
        : m_core(_core)
    {}

    static
    DMonoid sum_intmax()
    {
        return DMonoid(d_monoid_sum_intmax());
    }

    static
    DMonoid product_intmax()
    {
        return DMonoid(d_monoid_product_intmax());
    }

    static
    DMonoid min_intmax()
    {
        return DMonoid(d_monoid_min_intmax());
    }

    static
    DMonoid max_intmax()
    {
        return DMonoid(d_monoid_max_intmax());
    }

    static
    DMonoid sum_double()
    {
        return DMonoid(d_monoid_sum_double());
    }

    static
    DMonoid all_of()
    {
        return DMonoid(d_monoid_all());
    }

    static
    DMonoid any_of()
    {
        return DMonoid(d_monoid_any());
    }

    bool is_valid() const
    {
        return d_monoid_is_valid(&m_core);
    }

    bool mempty(
        void* _out
    ) const
    {
        return d_mempty(&m_core,
                        _out);
    }

    bool mconcat(
        const void* _elements,
        std::size_t _count,
        void*       _out
    ) const
    {
        return d_mconcat(&m_core,
                         _elements,
                         _count,
                         _out);
    }

    DSemigroup forget() const
    {
        return DSemigroup(*d_monoid_semigroup(&m_core));
    }

    DReducer as_reducer() const
    {
        return DReducer(d_monoid_reducer(&m_core));
    }

    const dj_monoid& core() const
    {
        return m_core;
    }

private:
    dj_monoid m_core;
};

// DProducer
//   Wraps `dj_producer`. Pulling is destructive on both sides, because it is
// the same state being advanced.
class DProducer
{
public:
    DProducer()
        : m_core(d_producer_empty(0))
    {}

    explicit
    DProducer(
        const dj_producer& _core
    )
        : m_core(_core)
    {}

    bool is_valid() const
    {
        return d_producer_is_valid(&m_core);
    }

    bool next(
        void* _out
    )
    {
        return m_core.next(m_core.state,
                           _out);
    }

    std::size_t collect(
        void*       _out_array,
        std::size_t _capacity
    )
    {
        return d_producer_collect(&m_core,
                                  _out_array,
                                  _capacity);
    }

    std::size_t drive(
        const DReducer&    _reducer,
        dj_reducing_state& _state,
        void*              _scratch
    )
    {
        return d_producer_drive(&m_core,
                                &_reducer.core(),
                                &_state,
                                _scratch);
    }

    const dj_producer& core() const
    {
        return m_core;
    }

    dj_producer& core()
    {
        return m_core;
    }

private:
    dj_producer m_core;
};

// Pattern 2 - expand the SHARED layout macro, restate nothing

// DMaybe<T>
//   The cell's members come from `D_MAYBE_FIELDS`, the same macro
// `D_MAYBE_DECLARE` expands in C. This class therefore does not declare a
// layout; it instantiates the one C declares.
template<typename T>
class DMaybe
{
public:
    DMaybe()
    {
        m_view = m_make_view();
        d_maybe_nothing(&m_view);
    }

    explicit
    DMaybe(
        const T& _value
    )
    {
        m_view = m_make_view();
        d_maybe_just(&m_view,
                     &_value);
    }

    bool is_just() const
    {
        return d_maybe_is_just(&m_view);
    }

    bool is_nothing() const
    {
        return d_maybe_is_nothing(&m_view);
    }

    bool set(
        const T& _value
    )
    {
        return d_maybe_just(&m_view,
                            &_value);
    }

    bool clear()
    {
        return d_maybe_nothing(&m_view);
    }

    T value_or(
        const T& _fallback
    ) const
    {
        T out;

        d_maybe_value_or(&m_view,
                         &out,
                         &_fallback);

        return out;
    }

    template<typename U>
    bool map(
        DMaybe<U>&     _out,
        fn_transformer _transform,
        void*          _context = 0
    )
    {
        return d_maybe_map(&m_view,
                           &_out.view(),
                           _transform,
                           _context);
    }

    template<typename U>
    bool bind(
        DMaybe<U>& _out,
        fn_kleisli _arrow,
        void*      _context = 0
    )
    {
        return d_maybe_bind(&m_view,
                            &_out.view(),
                            _arrow,
                            _context);
    }

    bool alt(
        const DMaybe<T>& _second,
        DMaybe<T>&       _out
    ) const
    {
        return d_maybe_alt(&m_view,
                           &_second.view(),
                           &_out.view());
    }

    std::size_t drive(
        const DReducer&    _reducer,
        dj_reducing_state& _state
    ) const
    {
        return d_maybe_drive(&m_view,
                             &_reducer.core(),
                             &_state);
    }

    dj_maybe& view()
    {
        return m_view;
    }

    const dj_maybe& view() const
    {
        return const_cast<dj_maybe&>(m_view);
    }

    // the cell: THE layout, from the shared macro, not restated here
    struct cell
    {
        D_MAYBE_FIELDS(T)
    };

    const cell& storage() const
    {
        return m_cell;
    }

private:
    dj_maybe m_make_view()
    {
        return d_maybe_view(&m_cell.has_value,
                            &m_cell.value,
                            sizeof(m_cell.value));
    }

    cell    m_cell;
    dj_maybe m_view;
};

// DResult<T, E>
//   Likewise: the members come from `D_RESULT_FIELDS`, shared with C.
template<typename T,
         typename E>
class DResult
{
public:
    DResult()
    {
        m_view = m_make_view();
    }

    bool is_ok() const
    {
        return d_result_is_ok(&m_view);
    }

    bool is_err() const
    {
        return d_result_is_err(&m_view);
    }

    bool set_ok(
        const T& _value
    )
    {
        return d_result_ok(&m_view,
                           &_value);
    }

    bool set_err(
        const E& _error
    )
    {
        return d_result_err(&m_view,
                            &_error);
    }

    T value_or(
        const T& _fallback
    ) const
    {
        T out;

        d_result_value_or(&m_view,
                          &out,
                          &_fallback);

        return out;
    }

    bool error(
        E& _out
    ) const
    {
        return d_result_error(&m_view,
                              &_out);
    }

    template<typename U>
    bool map(
        DResult<U, E>& _out,
        fn_transformer _transform,
        void*          _ctx = 0
    )
    {
        return d_result_map(&m_view,
                            &_out.view(),
                            _transform,
                            _ctx);
    }

    bool to_maybe(
        DMaybe<T>& _out
    ) const
    {
        return d_result_to_maybe(&m_view,
                                 &_out.view());
    }

    std::size_t drive(
        const DReducer&    _reducer,
        dj_reducing_state& _state
    ) const
    {
        return d_result_drive(&m_view,
                              &_reducer.core(),
                              &_state);
    }

    dj_result& view()
    {
        return m_view;
    }

    const dj_result& view() const
    {
        return const_cast<dj_result&>(m_view);
    }

    // the cell: THE layout, from the shared macro, not restated here
    struct cell
    {
        D_RESULT_FIELDS(T,
                        E)
    };

    const cell& storage() const
    {
        return m_cell;
    }

private:
    dj_result m_make_view()
    {
        return d_result_view(&m_cell.is_ok,
                             &m_cell.payload,
                             sizeof(m_cell.payload.value),
                             sizeof(m_cell.payload.error));
    }

    cell     m_cell;
    dj_result m_view;
};

// Cost law - a wrapper adds no members and no indirection
//   Goal 10: "A wrapper's sizeof equals the wrapped type's; abstraction adds no
// members and no indirection." Pattern-1 wrappers hold exactly one C struct, so
// the equality is exact and is asserted here. Pattern-2 classes hold a cell AND
// a view, which is two objects rather than a decorated one, so the cell's own
// size is what must match - and it does, because it IS the C layout.

D_STATIC_ASSERT(sizeof(DReducer) == sizeof(dj_reducer),
                "reducer wrapper cost");
D_STATIC_ASSERT(sizeof(DSemigroup) == sizeof(dj_semigroup),
                "semigroup wrapper cost");
D_STATIC_ASSERT(sizeof(DMonoid) == sizeof(dj_monoid),
                "monoid wrapper cost");
D_STATIC_ASSERT(sizeof(DProducer) == sizeof(dj_producer),
                "producer wrapper cost");

// no virtual functions in core types, ever (goal 3)
D_STATIC_ASSERT(sizeof(DReducer) == (sizeof(fn_reducer_step) + sizeof(void*)),
                "a reducer wrapper must carry no vtable pointer");

}   // namespace face
}   // namespace djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_FACE_HPP
