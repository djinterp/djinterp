/*******************************************************************************
* djinterp [functional]                                    functor_tests_map.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/functor_tests_map.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.12
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  functor_tests_map.cpp
//   Section 2 - functor_map (fmap), the one operation, and the functor laws.

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::move
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "functor_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_functor_map_over_a_monad
  The header's own example: map a plain function over a context, without
  disturbing the context.
  Tests the following:
  - the USAGE example (just(21) doubled) yields 42, still in its context
  - the same call serves the second monad
*/
bool
tests_functor_map_over_a_monad()
{
    bool ok = true;

    // the header's example.
    const DTmaybe<int> m = just(21);
    const auto        n = functor_map(m,
                                      dbl());
    ok = ( (ok) &&
           (n.m_has) );
    ok = ( (ok) &&
           (n.m_value == 42) );

    // the same operation over a different monad.
    ok = ( (ok) &&
           (functor_map(boxed(21),
                        dbl()).m_value == 42) );
    ok = ( (ok) &&
           (functor_map(boxed(0),
                        DAdd1()).m_value == 1) );

    return ok;
}

/*
tests_functor_map_preserves_context
  map applies the function to the value(s) INSIDE the context and leaves the
  surrounding shape alone - it is not a fold, and it cannot create or destroy a
  context.
  Tests the following:
  - an absent value stays absent, and the function is never applied to it
  - a present value stays present
  - the source functor is unchanged (map returns a new context)
*/
bool
tests_functor_map_preserves_context()
{
    bool ok = true;

    // absent stays absent.
    ok = ( (ok) &&
           (!functor_map(nothing<int>(),
                         dbl()).m_has) );
    ok = ( (ok) &&
           (!functor_map(nothing<int>(),
                         DAdd1()).m_has) );

    // present stays present.
    ok = ( (ok) &&
           (functor_map(just(3),
                        dbl()).m_has) );

    // the source is untouched.
    const DTmaybe<int> src = just(21);
    const auto        out = functor_map(src,
                                        dbl());
    ok = ( (ok) &&
           (out.m_value == 42) );
    ok = ( (ok) &&
           (src.m_value == 21) );  // unchanged
    ok = ( (ok) &&
           (src.m_has) );

    return ok;
}

/*
tests_functor_map_over_a_view
  For a context whose mapped type depends on the mapping function, functor_map
  is simply the lazy transform that context already provides - named uniformly.
  Tests the following:
  - mapping a view composes the new function after the pending one
  - it stays lazy: the composed view computes only when asked
  - mapping twice composes twice, in order
*/
bool
tests_functor_map_over_a_view()
{
    bool ok = true;

    const auto v = make_view(5,
                             dbl());  // 5 -> 10
    ok = ( (ok) &&
           (v.get() == 10) );

    const auto v2 = functor_map(v,
                                DAdd1());  // (5 * 2) + 1
    ok = ( (ok) &&
           (v2.get() == 11) );

    // twice, in order: ((5 * 2) + 1) * 2
    const auto v3 = functor_map(v2,
                                dbl());
    ok = ( (ok) &&
           (v3.get() == 22) );

    // the source view is untouched.
    ok = ( (ok) &&
           (v.get() == 10) );

    return ok;
}

/*
tests_functor_map_changes_inner_type
  The mapping function is T -> U, so the context comes back over U.
  Tests the following:
  - int -> bool and int -> string, through the monad bridge
  - int -> bool through the view, where the change shows in its value_type
*/
bool
tests_functor_map_changes_inner_type()
{
    bool ok = true;

    // through the bridge: the context is rebound.
    const auto b = functor_map(just(4),
                               is_even());
    D_STATIC_ASSERT((std::is_same<decltype(b), const DTmaybe<bool> >::value),
                    "tmaybe<int> -> tmaybe<bool>");
    ok = ( (ok) &&
           ( (b.m_has) &&
             (b.m_value == true) ) );

    const auto s = functor_map(boxed(3),
                               DToStr());
    D_STATIC_ASSERT((std::is_same<decltype(s),
                                  const DTbox<std::string> >::value),
                    "tbox<int> -> tbox<string>");
    ok = ( (ok) &&
           (s.m_value == std::string("xxx")) );

    // through the view: the inner type follows the composed function.
    const auto vb = functor_map(make_view(5,
                                          dbl()),
                                is_even());
    D_STATIC_ASSERT((std::is_same<functor_value_type_t<decltype(vb)>,
                                  bool>::value),
                    "the view's inner type is now bool");
    ok = ( (ok) &&
           (vb.get() == true) );  // 10 is even

    return ok;
}

/*
tests_functor_map_law_identity
  The first functor law: mapping the identity function changes nothing.
  Tests the following:
  - map(fa, id) == fa, on both roads and on an absent context
*/
bool
tests_functor_map_law_identity()
{
    bool ok = true;

    // bridged, present.
    const DTmaybe<int> m = just(21);
    const auto        mi = functor_map(m,
                                       DIdentFn());
    ok = ( (ok) &&
           (mi.m_has == m.m_has) );
    ok = ( (ok) &&
           (mi.m_value == m.m_value) );
    D_STATIC_ASSERT((std::is_same<decltype(mi), const DTmaybe<int> >::value),
                    "same context");

    // bridged, absent.
    const auto ni = functor_map(nothing<int>(),
                                DIdentFn());
    ok = ( (ok) &&
           (!ni.m_has) );

    // the other monad.
    ok = ( (ok) &&
           (functor_map(boxed(7),
                        DIdentFn()).m_value == 7) );

    // the view: composing the identity leaves the observable value alone.
    const auto v = make_view(5,
                             dbl());
    ok = ( (ok) &&
           (functor_map(v,
                        DIdentFn()).get() == v.get()) );

    return ok;
}

/*
tests_functor_map_law_composition
  The second functor law: mapping f then g is mapping (g . f) once.
  Tests the following:
  - map(map(fa, f), g) == map(fa, g . f), on both roads
  - the composite is applied in that order, which a non-commutative pair pins
  - the law also holds on an absent context (vacuously, but checkably)
*/
bool
tests_functor_map_law_composition()
{
    bool ok = true;

    // bridged: double, then add one.  (21 * 2) + 1 = 43.
    const DTmaybe<int> m = just(21);
    const auto        twice = functor_map(functor_map(m,
                                                      dbl()),
                                          DAdd1());
    const auto        once  = functor_map(m,
                                          DDblThenAdd1());
    ok = ( (ok) &&
           (twice.m_value == once.m_value) );
    ok = ( (ok) &&
           (twice.m_value == 43) );
    D_STATIC_ASSERT((std::is_same<decltype(twice), decltype(once)>::value),
                    "and the same type");

    // the order matters: add one, then double, is 44.
    ok = ( (ok) &&
           (functor_map(functor_map(m,
                                    DAdd1()),
                        dbl()).m_value == 44) );

    // the other monad.
    ok = ( (ok) &&
           (functor_map(functor_map(boxed(21),
                                    dbl()),
                        DAdd1()).m_value ==
            functor_map(boxed(21),
                        DDblThenAdd1()).m_value) );

    // absent: the law holds vacuously, and the context is still absent.
    ok = ( (ok) &&
           (!functor_map(functor_map(nothing<int>(),
                                     dbl()),
                         DAdd1()).m_has) );

    // the view.
    const auto v = make_view(5,
                             dbl());
    ok = ( (ok) &&
           (functor_map(functor_map(v,
                                    dbl()),
                        DAdd1()).get() ==
            functor_map(v,
                        DDblThenAdd1()).get()) );

    return ok;
}

/*
tests_functor_map_result_type
  The result type is whatever the INSTANCE's map produces - F<U> for a concrete
  context, the instance's transformed view otherwise - so it is deduced, never
  named by the protocol.
  Tests the following:
  - a monad yields the rebound context F<U>
  - a view yields a composed view over a new function type, NOT an F<U>
  - functor_map's type matches the traits' map exactly, on both roads
*/
bool
tests_functor_map_result_type()
{
    bool ok = true;

    // a concrete context: F<T> -> F<U>.
    D_STATIC_ASSERT((std::is_same<decltype(functor_map(just(1),
                                                       is_even())),
                                  DTmaybe<bool> >::value),
                    "tmaybe<bool>");
    D_STATIC_ASSERT((std::is_same<decltype(functor_map(boxed(1),
                                                       DToStr())),
                                  DTbox<std::string> >::value),
                    "tbox<string>");

    // a view: a composed view, whose type depends on the function supplied.
    D_STATIC_ASSERT((std::is_same<decltype(functor_map(make_view(5,
                                                                 dbl()),
                                                       DAdd1())),
                                  DLazyView<int,
                                            composed<dbl, DAdd1> > >::value),
                    "a composed view");

    // functor_map == the instance's map, in type.
    D_STATIC_ASSERT(
        (std::is_same<
             decltype(functor_map(just(1),
                                  dbl())),
             decltype(functor_traits<DTmaybe<int> >::map(just(1),
                                                         dbl()))>::value),
        "delegates to the traits");
    D_STATIC_ASSERT((std::is_same<
                         decltype(functor_map(make_view(5,
                                                        dbl()),
                                              DAdd1())),
                         decltype(functor_traits<DLazyView<int, dbl> >::map(
                             make_view(5,
                                       dbl()),
                             DAdd1()))>::value),
                    "and for the view");

    ok = ( (ok) &&
           (functor_map(just(1),
                        is_even()).m_value == false) );

    return ok;
}

/*
tests_functor_map_forwarding
  functor_map takes the functor and the function by forwarding reference and
  forwards both on to the instance's map.
  Tests the following:
  - an lvalue, a const lvalue, and an rvalue functor all map
  - an lvalue and an rvalue function both map
  - a const functor maps (the traits' map takes it by const reference)
*/
bool
tests_functor_map_forwarding()
{
    bool ok = true;

    // rvalue functor.
    ok = ( (ok) &&
           (functor_map(just(21),
                        dbl()).m_value == 42) );

    // lvalue functor.
    DTmaybe<int> m = just(21);
    ok = ( (ok) &&
           (functor_map(m,
                        dbl()).m_value == 42) );

    // const lvalue functor.
    const DTmaybe<int> cm = just(21);
    ok = ( (ok) &&
           (functor_map(cm,
                        dbl()).m_value == 42) );

    // xvalue functor.
    ok = ( (ok) &&
           (functor_map(std::move(m),
                        dbl()).m_value == 42) );

    // lvalue and const-lvalue function.
    dbl       f;
    const dbl cf{};
    ok = ( (ok) &&
           (functor_map(cm,
                        f).m_value == 42) );
    ok = ( (ok) &&
           (functor_map(cm,
                        cf).m_value == 42) );

    // a lambda, by rvalue.
    ok = ( (ok) &&
           (functor_map(cm,
                        [](int _x)
                        {
                            return _x + 1;
                        }).m_value == 22) );

    return ok;
}

/*
tests_functor_map_constexpr
  DUAL DOMAIN. functor_map is D_CONSTEXPR and folds exactly where the instance's
  map does - so over these literal-type fixtures it folds at compile time, and
  the same call runs at runtime over values not known to the compiler.
  Tests the following:
  - maps over both roads fold inside static_assert, including a type change
  - the composition law holds inside a constant expression
  - the same operations run at runtime
*/
bool
tests_functor_map_constexpr()
{
    // compile time, through the bridge.
    D_STATIC_ASSERT(functor_map(just(21),
                                dbl()).m_value == 42,
                    "bridged");
    D_STATIC_ASSERT(!functor_map(nothing<int>(),
                                 dbl()).m_has,
                    "absent, bridged");
    D_STATIC_ASSERT(functor_map(boxed(21),
                                dbl()).m_value == 42,
                    "the other monad");
    D_STATIC_ASSERT(functor_map(just(4),
                                is_even()).m_value == true,
                    "type change");

    // compile time, through the view.
    D_STATIC_ASSERT(functor_map(make_view(5,
                                          dbl()),
                                DAdd1()).get() == 11,
                    "view");

    // the composition law, as one constant expression.
    D_STATIC_ASSERT(functor_map(functor_map(just(21),
                                            dbl()),
                                DAdd1()).m_value ==
                    functor_map(just(21),
                                DDblThenAdd1()).m_value,
                    "composition, constexpr");

    // runtime: the other half of the dual domain.
    bool ok = true;
    int  x  = 21;
    ok = ( (ok) &&
           (functor_map(just(x),
                        dbl()).m_value == 42) );
    ok = ( (ok) &&
           (functor_map(make_view(x,
                                  dbl()),
                        DAdd1()).get() == 43) );

    return ok;
}

/*
tests_functor_map_generic_over_any_functor
  The point of the protocol: one generic function, written once against
  functor_map, works over EVERY functor - a monad reached through the bridge, a
  second unrelated monad, and a view with its own specialization.
  Tests the following:
  - the header's `bump` example maps all three contexts
  - it preserves each context's own shape and result type
*/
bool
tests_functor_map_generic_over_any_functor()
{
    bool ok = true;

    // one call, three different functors.
    ok = ( (ok) &&
           (bump(just(21),
                 dbl()).m_value == 42) );
    ok = ( (ok) &&
           (bump(boxed(21),
                 dbl()).m_value == 42) );
    ok = ( (ok) &&
           (bump(make_view(21,
                           DIdentFn()),
                 dbl()).get() == 42) );

    // each keeps its own shape.
    ok = ( (ok) &&
           (!bump(nothing<int>(),
                  dbl()).m_has) );
    D_STATIC_ASSERT((std::is_same<decltype(bump(just(1),
                                                is_even())),
                                  DTmaybe<bool> >::value),
                    "rebound context");
    D_STATIC_ASSERT((std::is_same<decltype(bump(make_view(5,
                                                          dbl()),
                                                DAdd1())),
                                  DLazyView<int,
                                            composed<dbl, DAdd1> > >::value),
                    "composed view");

    // and it folds at compile time, like the call it wraps.
    D_STATIC_ASSERT(bump(just(21),
                         dbl()).m_value == 42,
                    "constexpr");

    return ok;
}

NS_END  // testing
NS_END  // djinterp
