/*******************************************************************************
* re_std [tuple]                                                  make_tuple.hpp
*
* make_tuple factory header:
*   Creates a tuple object, deducing element types from the arguments
* and applying the standard's "decay + reference_wrapper unwrap"
* transformation. Per [tuple.creation]:
*
*   for each argument of type Ti, the corresponding tuple element type
*   Vi is decay_t<Ti> - with one exception: if decay_t<Ti> is
*   reference_wrapper<X> for some X, then Vi is X&.
*
*     make_tuple(1, 'x', 3.14)
*       -> tuple<int, char, double>
*     int n; auto t = make_tuple(ref(n));
*       -> tuple<int&>          (reference_wrapper unwrap)
*
*   REFERENCE_WRAPPER UNWRAP (completed 2026-08-25):
*   The unwrap rule is now honoured via re_std::unwrap_ref_decay, so
*
*       int n = 0;
*       auto t = make_tuple(re_std::ref(n), 1);
*       get<0>(t) = 42;                 // writes through to n
*
* behaves as [tuple.creation] requires. tie() remains the right tool
* for building a tuple of references from named lvalues; make_tuple +
* ref is the composable form.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_tuple, part of re_std's <tuple>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/tuple/make_tuple.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_TUPLE
    ----------
*/

#ifndef RE_STD_TUPLE_MAKE_TUPLE_HPP
#define RE_STD_TUPLE_MAKE_TUPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// re_std
#include "./tuple.hpp"               // tuple
#include "../type_traits/decay.hpp"  // decay
// decay + reference_wrapper unwrap, per [tuple.creation]/p2
#include "../functional/unwrap_ref_decay.hpp"  // unwrap_ref_decay


namespace re_std
{


//==============================================================================
// 1.  MAKE_TUPLE
//==============================================================================

namespace internal
{

    // make_tuple_decay
    //   trait: the [tuple.creation] Vi computation - decay, then
    // collapse reference_wrapper<X> to X&. Kept as a named alias
    // rather than using unwrap_ref_decay directly at the call site so
    // the standard's Vi notation stays visible in the signature.
    template<typename T>
    struct make_tuple_decay
    {
        // type
        //   type: T decayed, with a reference_wrapper unwrapped to a reference.
        typedef typename re_std::unwrap_ref_decay<T>::type type;
    };

}  // internal

/**
 * @brief Makes a tuple from the arguments, each type decayed and a
 *        reference_wrapper unwrapped to a reference.
 *
 * @param[in] _args  the values, forwarded.
 * @return the tuple.
 */
template<typename... Types>
RE_STD_CONSTEXPR
tuple<typename internal::make_tuple_decay<Types>::type...>
make_tuple(
    Types&&... _args
)
{
    return tuple<typename internal::make_tuple_decay<Types>::type...>(
        static_cast<Types&&>(_args)...);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_MAKE_TUPLE_HPP
