/*******************************************************************************
* djinterp [re_std]                                         indirect_value_t.hpp
*
* the standard's exposition-only indirect-value-t:
*   A reference to a value that an algorithm has set aside, as its function or
* its predicate gets it: iter_value_t<I>&, and for a projected iterator what the
* projection gives for such a reference. Without the second an algorithm would
* have to take a projection that gives a reference for one that gives a value.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that states what may be called with an
* iterator's value; a program has no use for it.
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
* path:      /inc/re_std/cpp/iterator/indirect_value_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INDIRECT_VALUE_T_HPP
#define RE_STD_ITERATOR_INDIRECT_VALUE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_same
#include "./iter_value_t.hpp"              // iter_value_t


namespace re_std
{

namespace internal
{

    // indirect_value
    //   trait: a reference to an iterator's value.
    template<typename Iter,
             typename = void>
    struct indirect_value
    {
        // type
        //   type: iter_value_t<Iter>&.
        typedef iter_value_t<Iter>& type;
    };

    // indirect_value<Iter, enable_if<...>>
    //   trait: that of a projected, which names itself projected_self.
    template<typename Iter>
    struct indirect_value<
        Iter,
        typename enable_if<
            is_same<typename Iter::projected_self, Iter>::value>::type>
        : invoke_result<
              typename Iter::projection&,
              typename indirect_value<typename Iter::projected_iterator>::type>
    {};

    // indirect_value_t
    //   type: the same.
    template<typename Iter>
    using indirect_value_t = typename indirect_value<Iter>::type;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_INDIRECT_VALUE_T_HPP
