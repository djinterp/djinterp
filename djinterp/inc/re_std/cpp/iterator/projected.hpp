/*******************************************************************************
* djinterp [re_std]                                                projected.hpp
*
* projected, an iterator seen through a function:
*   The type that a predicate of an algorithm is judged by when the algorithm
* passes each element through a projection first:
*
*     indirect_unary_predicate<Pred, projected<Iter, Proj>>
*
*   It is never made into an object: its * says what the projection gives. The
* type is a member of a template, so that a call with a pointer to a projected
* does not make the compiler look into Iter and Proj for functions to call.
*
*   projected_value_t is the type of the value that an element is compared with
* once it is projected; it is C++26's, and there from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::projected and re_std::projected_value_t,
* part of re_std's <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/projected.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_PROJECTED_HPP
#define RE_STD_ITERATOR_PROJECTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result,
                                           // remove_cvref
#include "./indirect_callable.hpp"  // indirect_result_t
#include "./iter_difference_t.hpp"  // iter_difference_t
#include "./iter_value_t.hpp"       // iter_value_t
#include "./iterator_checks.hpp"    // is_weakly_incrementable


namespace re_std
{

namespace internal
{

    // projected_step
    //   struct: the difference type of an iterator that can be stepped: none
    // here.
    template<typename Iter,
             bool     IsStepped = is_weakly_incrementable<Iter>::value>
    struct projected_step
    {};

    // projected_step<Iter, true>
    //   struct: that.
    template<typename Iter>
    struct projected_step<Iter, true>
    {
        // difference_type
        //   type: iter_difference_t<Iter>.
        typedef iter_difference_t<Iter> difference_type;
    };

    // projected_by
    //   struct: holds the type that projected names.
    template<typename Iter,
             typename Proj>
    struct projected_by
    {
        // type
        //   struct: Iter seen through Proj.
        struct type
            : projected_step<Iter>
        {
            // projected_self
            //   type: this type: what indirect_value_t knows it by.
            typedef type projected_self;

            // projected_iterator
            //   type: Iter.
            typedef Iter projected_iterator;

            // projection
            //   type: Proj.
            typedef Proj projection;

            // value_type
            //   type: what the projection gives, without reference and const.
            typedef typename remove_cvref<
                indirect_result_t<Proj&, Iter> >::type value_type;

            /**
             * @brief Says what the projection gives. Declared alone.
             *
             * @return a projected element.
             */
            indirect_result_t<Proj&, Iter>
            operator*() const;
        };
    };

    // projected_if
    //   trait: projected_by, where the iterator can be read and the projection
    // called with what it refers to: none here.
    template<typename Iter,
             typename Proj,
             bool     Is = is_indirectly_regular_unary_invocable<
                               Proj, Iter>::value>
    struct projected_if
    {};

    // projected_if<Iter, Proj, true>
    //   trait: that.
    template<typename Iter,
             typename Proj>
    struct projected_if<Iter, Proj, true>
        : projected_by<Iter, Proj>
    {};

}  // internal

// projected
//   type: an iterator seen through a projection.
template<typename Iter,
         typename Proj>
using projected = typename internal::projected_if<Iter, Proj>::type;

// projected_value_t
//   type: the value of what a projection gives for an iterator's value.
template<typename Iter,
         typename Proj>
using projected_value_t =
    typename remove_cvref<
        typename invoke_result<Proj&, iter_value_t<Iter>&>::type>::type;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_PROJECTED_HPP
