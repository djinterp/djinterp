/*******************************************************************************
* djinterp [functional]                                               reduce.hpp
*
* The reduce drivers: one reducer run at run time or compile time.
*   The dual-domain design separates a pure step (a reducer (acc, x) -> acc,
* written once, domain-agnostic) from a driver that performs the iteration. This
* header is the driver layer. A single reducer - whether it folds runtime
* values, NTTP value carriers, or type carriers - is run by one of two drivers:
*     reduce_rt   a runtime loop over an iterable (constexpr, so it also folds
*                 at compile time over a constexpr range).  Lazy/large/infinite
*                 sources are fine: it pulls until the range ends.
*     reduce_ct   a compile-time recursion.  Two overloads cover the two pack
*                 kinds that remain irreducibly kinded (the roadmap's
*                 "irreducible residue"): DValueList<auto...> for the NTTP
*                 domain and std::tuple<typename...> - the dtuple sequence
*                 type - for the type domain.  The DValueList overload
*                 delegates to DValueList's own fold; the tuple overload
*                 recurses over the element types and feeds each as a type_c
*                 carrier.
*   The same reducer body therefore serves all three domains; only the driver
* (loop vs. recursion) and the leaf differ. This is the substrate the transducer
* spine (transducer.hpp) and the stream modules hang off.
*   Type-domain entry points. reduce_ct over a tuple is offered two ways:
*     reduce_ct(rf, acc, type_c<std::tuple<Ts...>>)   - preferred; the sequence
*         is carried as a type, so element types need not be default-
*         constructible.
*     reduce_ct(rf, acc, std::tuple<Ts...>{})         - convenience matching the
*         section 10.3 value-passing style; requires default-constructible
*         elements.
*   Tier. reduce_ct and the value carriers are C++17 facilities, so the module
* is gated to the C++17 lifted-functional floor; under C++11 this header is
* empty. The drivers are deliberately left unconstrained so one body serves
* every domain; a C++20 caller may layer the Reducer / Transducer concepts
* (structural_traits.hpp) at the call site.
*
* HOW TO USE
* ----------
*   Include it and run a reducer with reduce_rt(rf, acc, range), or with
* reduce_ct over a DValueList or a std::tuple of types.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/functional/reduce.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  reduce_rt  (runtime driver)
    ---------------------------
2.  reduce_ct  (compile-time driver)
    --------------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_REDUCE_HPP
#define DJINTERP_FUNCTIONAL_REDUCE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <iterator>  // std::begin, std::end
#include <tuple>     // std::tuple
// djinterp
#include "../djinterp.hpp"         // framework root
#include "../meta/carrier.hpp"     // type_c / val (carriers)
#include "../meta/value_list.hpp"  // DValueList + fold (the NTTP driver)


NS_DJINTERP

//   The drivers are an auto-NTTP / carrier facility (C++17); the module is
// gated to the lifted-functional floor and contributes nothing at the C++11
// floor.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 1.  reduce_rt  (runtime driver)
//==============================================================================

// reduce_rt
//   function: left fold over an iterator range [_first, _last).  constexpr, so
// it also folds at compile time over a constexpr range.  `_rf` is a reducer
// (acc, *it) -> acc and `_acc` is the seed; the accumulator type is fixed
// across the fold.
template<typename Rf,
         typename Acc,
         typename It>
D_CONSTEXPR_CPP14
Acc
reduce_rt(
    Rf  _rf,
    Acc _acc,
    It  _first,
    It  _last
)
{
    // pull each element through the reducer until the range is exhausted
    for (; _first != _last; ++_first)
    {
        _acc = _rf(_acc,
                   *_first);
    }

    return _acc;
}

// reduce_rt
//   function: left fold over an iterable (anything with begin()/end()).
// Convenience wrapper around the iterator-range form above.
template<typename Rf,
         typename Acc,
         typename Iterable>
D_CONSTEXPR_CPP14
Acc
reduce_rt(
    Rf              _rf,
    Acc             _acc,
    const Iterable& _iterable
)
{
    using std::begin;
    using std::end;

    // pull each element through the reducer until the range is exhausted
    for (auto _it = begin(_iterable); _it != end(_iterable); ++_it)
    {
        _acc = _rf(_acc,
                   *_it);
    }

    return _acc;
}


//==============================================================================
// 2.  reduce_ct  (compile-time driver)
//==============================================================================

// --- value domain (DValueList) -------------------------------------------

// reduce_ct
//   function: compile-time left fold over a DValueList.  Delegates to
// DValueList's own fold - the value-domain recursion lives there - so this is
// purely the unified entry point.  `_rf` is a reducer (acc, val_t<V>) -> acc.
template<typename Rf,
         typename Acc,
         auto...  Values>
constexpr
auto
reduce_ct(
    Rf                    _rf,
    Acc                   _acc,
    DValueList<Values...> _list
)
{
    return fold(_list,
                _acc,
                _rf);
}

// --- type domain (std::tuple) ---------------------------------------------

NS_INTERNAL

    // reduce_ct_tuple_impl
    //   trait: primary template (declared); specialized on the tuple's element
    // pack so the recursion walks element TYPES (no tuple value is built).
    // forward declarations
    template<typename Rf,
             typename Acc,
             typename Tuple>
    struct reduce_ct_tuple_impl;

    // reduce_ct_tuple_impl<..., std::tuple<>>
    //   trait: base case - the empty tuple folds to the accumulator.
    template<typename Rf,
             typename Acc>
    struct reduce_ct_tuple_impl<Rf, Acc, std::tuple<>>
    {
        static constexpr
        Acc apply(
            Rf,
            Acc _acc
        )
        {
            return _acc;
        }
    };

    // reduce_ct_tuple_impl<..., std::tuple<T0, Ts...>>
    //   trait: recursive case - fold the head type (as a type_c carrier) into
    // the accumulator, recurse on the tail.
    template<typename    Rf,
             typename    Acc,
             typename    T0,
             typename... Ts>
    struct reduce_ct_tuple_impl<Rf, Acc, std::tuple<T0, Ts...>>
    {
        static constexpr
        auto apply(
            Rf  _rf,
            Acc _acc
        )
        {
            return reduce_ct_tuple_impl<
                       Rf,
                       decltype(_rf(_acc,
                                    type_c<T0>)),
                       std::tuple<Ts...>
                   >::apply(_rf,
                            _rf(_acc,
                                type_c<T0>));
        }
    };

NS_END  // internal

// reduce_ct
//   function: compile-time left fold over a tuple's element TYPES, carried as
// type_c<std::tuple<Ts...>>.  Preferred type-domain entry: the sequence is a
// type, so element types need not be default-constructible.  `_rf` is a reducer
// (acc, type_c<T>) -> acc.
template<typename    Rf,
         typename    Acc,
         typename... Ts>
constexpr
auto
reduce_ct(
    Rf  _rf,
    Acc _acc,
    type_t<std::tuple<Ts...>>
)
{
    return internal::reduce_ct_tuple_impl<Rf, Acc,
                                          std::tuple<Ts...>>::apply(_rf,
                                                                    _acc);
}

// reduce_ct
//   function: convenience overload taking a std::tuple VALUE directly (the
// §10.3 value-passing style).  Requires default-constructible element types;
// otherwise prefer the type_c<std::tuple<...>> form above.
template<typename    Rf,
         typename    Acc,
         typename... Ts>
constexpr
auto
reduce_ct(
    Rf  _rf,
    Acc _acc,
    std::tuple<Ts...>
)
{
    return internal::reduce_ct_tuple_impl<Rf, Acc,
                                          std::tuple<Ts...>>::apply(_rf,
                                                                    _acc);
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_REDUCE_HPP
