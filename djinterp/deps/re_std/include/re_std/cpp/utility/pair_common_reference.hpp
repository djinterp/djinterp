/*******************************************************************************
* re_std [utility]                                     pair_common_reference.hpp
*
* what two pairs have in common:
*   common_type of two pairs is the pair of their members' common types, and
* common_reference the pair of their members' common references, where there are
* such. So a pair of references and the pair that it refers to have something in
* common, as an iterator's reference and its value must have, and an algorithm
* can compare a pair<const int, char> with a pair<int, char>.
*
*   FROM C++23, as std has it. Before that two pairs of one type had that type
* in common even where a member is const, and here they have it without const.
*
* HOW TO USE
* ----------
*   Include this header, part of re_std's <utility>, for re_std::common_type and
* re_std::common_reference of pairs.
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
* requires:  C++23 <--> C++26
* path:      /include/re_std/cpp/utility/pair_common_reference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP
#define RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    // re_std
    #include "../type_traits/basic_common_reference.hpp"  // the trait
    #include "../type_traits/common_reference.hpp"        // common_reference
    #include "../type_traits/common_type.hpp"             // common_type
    #include "./pair.hpp"                                 // pair


namespace re_std
{

// common_type<pair<T1, T2>, pair<U1, U2> >
//   trait: the pair of what the members have in common.
template<typename T1,
         typename T2,
         typename U1,
         typename U2>
requires requires
{
    typename pair<typename common_type<T1, U1>::type,
                  typename common_type<T2, U2>::type>;
}
struct common_type<pair<T1, T2>, pair<U1, U2> >
{
    // type
    //   type: that pair.
    typedef pair<typename common_type<T1, U1>::type,
                 typename common_type<T2, U2>::type> type;
};

// basic_common_reference<pair<T1, T2>, pair<U1, U2>, TQual, UQual>
//   trait: the pair of the references that the members have in common.
template<typename                 T1,
         typename                 T2,
         typename                 U1,
         typename                 U2,
         template<typename> class TQual,
         template<typename> class UQual>
requires requires
{
    typename pair<
        typename common_reference<TQual<T1>, UQual<U1> >::type,
        typename common_reference<TQual<T2>, UQual<U2> >::type>;
}
struct basic_common_reference<pair<T1, T2>, pair<U1, U2>, TQual, UQual>
{
    // type
    //   type: that pair.
    typedef pair<
        typename common_reference<TQual<T1>, UQual<U1> >::type,
        typename common_reference<TQual<T2>, UQual<U2> >::type> type;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER


#endif  // RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP
