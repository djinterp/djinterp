/*******************************************************************************
* djinterp [re_std]                                           ranges_folding.hpp
*
* What a fold asks of its function:
*   ranges::fold_left and its kin call a function with a value and an element,
* and again with what it gave and the next element. The type of what it gives
* the first time, without a reference, is the type of the result.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* path:      /inc/re_std/cpp/algorithm/ranges_folding.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FOLDING_HPP
#define RE_STD_ALGORITHM_RANGES_FOLDING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"    // is_movable, takes_from
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/iter_reference_t.hpp"  // iter_reference_t
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...


namespace re_std
{

namespace internal
{

    // flipped
    //   struct: a function that takes its two arguments the other way round.
    // Only its type is of use.
    template<typename Func>
    class flipped
    {
    public:
        template<typename First,
                 typename Second>
        typename invoke_result<Func&, Second, First>::type
        operator()(
            First&&,
            Second&&
        );

    private:
        Func m_func;
    };

    // fold_step
    //   trait: what a function gives of a value and an element: a type that has
    // no member type where it cannot be called so.
    template<typename Func,
             typename Type,
             typename Iter,
             typename = void>
    struct fold_step
    {};

    // fold_step<Func, Type, Iter, void_t<...>>
    //   trait: where it can.
    template<typename Func,
             typename Type,
             typename Iter>
    struct fold_step<
        Func,
        Type,
        Iter,
        void_t<typename invoke_result<Func&,
                                      Type,
                                      iter_reference_t<Iter> >::type> >
    {
        typedef typename invoke_result<Func&, Type, iter_reference_t<Iter> >
            ::type given;
        typedef typename decay<given>::type type;
    };

    // is_folded
    //   trait: whether a function can be given the elements of an Iter's one
    // after another, and each time what it gave before, with a Type to begin
    // with.
    template<typename Func,
             typename Type,
             typename Iter,
             typename = void>
    struct is_folded
        : false_type
    {};

    // is_folded<Func, Type, Iter, void_t<...>>
    //   trait: where it can be called with the first two, the value that it
    // gives has to do for the rest.
    template<typename Func,
             typename Type,
             typename Iter>
    struct is_folded<
        Func,
        Type,
        Iter,
        void_t<typename fold_step<Func, Type, Iter>::type,
               typename invoke_result<
                   Func&,
                   typename fold_step<Func, Type, Iter>::type,
                   iter_reference_t<Iter> >::type> >
        : conjunction<
              is_copy_constructible<Func>,
              is_indirectly_readable<Iter>,
              is_movable<Type>,
              is_movable<typename fold_step<Func, Type, Iter>::type>,
              is_convertible<typename fold_step<Func, Type, Iter>::given,
                             typename fold_step<Func, Type, Iter>::type>,
              is_convertible<Type,
                             typename fold_step<Func, Type, Iter>::type>,
              takes_from<
                  typename fold_step<Func, Type, Iter>::type&,
                  typename invoke_result<
                      Func&,
                      typename fold_step<Func, Type, Iter>::type,
                      iter_reference_t<Iter> >::type> >
    {};

    // is_first_folded
    //   trait: whether the first element can be the value to begin with, too.
    template<typename Func,
             typename Iter,
             bool     IsIterator = is_input_iterator<Iter>::value>
    struct is_first_folded
        : false_type
    {};

    // is_first_folded<Func, Iter, true>
    //   trait: where it is an iterator.
    template<typename Func,
             typename Iter>
    struct is_first_folded<Func, Iter, true>
        : conjunction<
              is_folded<Func, iter_value_t<Iter>, Iter>,
              is_constructible<iter_value_t<Iter>, iter_reference_t<Iter> > >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FOLDING_HPP
