/*******************************************************************************
* djinterp [re_std]                                          make_from_tuple.hpp
*
* make_from_tuple function header:
*   Constructs an object of type T using the elements of a tuple-like
* object as constructor arguments. C++17 standard library function,
* shimmed to C++11+.
*
*     struct point { point(int, int, int); };
*     auto p = make_from_tuple<point>(make_tuple(1, 2, 3));
*     // equivalent to: point p(1, 2, 3);
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_from_tuple, part of re_std's <tuple>.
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
* path:      /inc/re_std/cpp/tuple/make_from_tuple.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_FROM_TUPLE
    ---------------
*/

#ifndef RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP
#define RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "./tuple.hpp"                          // tuple
#include "./tuple_size.hpp"                     // tuple_size
#include "./tuple_get.hpp"                      // get
#include "../type_traits/remove_reference.hpp"  // remove_reference


namespace re_std
{


//==============================================================================
// 1.  MAKE_FROM_TUPLE
//==============================================================================

namespace internal
{

    // mft_index_seq + mft_make_index_seq
    //   trait: local index_seq machinery (parallels apply.hpp's).

    // mft_index_seq
    //   struct: a pack of indices, carried as template arguments.
    template<std::size_t... Is>
    struct mft_index_seq {};

    // mft_make_index_seq
    //   trait: builds mft_index_seq<0, ..., N - 1>, one index at a time.
    template<std::size_t N,
             std::size_t... Is>
    struct mft_make_index_seq
        : mft_make_index_seq<N - 1, N - 1, Is...>
    {};

    // mft_make_index_seq<0, Is...>
    //   trait: the end of the recursion: the indices gathered.
    template<std::size_t... Is>
    struct mft_make_index_seq<0, Is...>
    {
        // type
        //   type: mft_index_seq<Is...>.
        typedef mft_index_seq<Is...> type;
    };

    /**
     * @brief Makes a T from _t's elements, one per index of the pack.
     *
     * @param[in] _t  the tuple, forwarded.
     * @return T(get<Is>(_t)...).
     */
    template<typename T,
             typename Tup,
             std::size_t... Is>
    RE_STD_CONSTEXPR
    T
    make_from_tuple_impl(
        Tup&& _t,
        mft_index_seq<Is...>
    )
    {
        return T(get<Is>(static_cast<Tup&&>(_t))...);
    }

}  // internal

/**
 * @brief Makes a T from the elements of _t as its constructor's arguments.
 *
 * @param[in] _t  the tuple-like value, forwarded.
 * @return the new T.
 */
template<typename T,
         typename Tup>
RE_STD_CONSTEXPR
T
make_from_tuple(
    Tup&& _t
)
{
    return internal::make_from_tuple_impl<T>(
        static_cast<Tup&&>(_t),
        typename internal::mft_make_index_seq<
            tuple_size<typename remove_reference<Tup>::type>::value
        >::type());
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP
