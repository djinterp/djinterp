/*******************************************************************************
* re_std [tuple]                                      tuple_common_reference.hpp
*
* what two tuples have in common:
*   common_type of two tuples is the tuple of their elements' common types, and
* common_reference the tuple of their elements' common references, where there
* are such for every one. So a tuple of references and the tuple that it refers
* to have something in common, as an iterator's reference and its value must
* have: zip's have, and an algorithm can compare and sort them.
*
*   One of the two may be what stands for a tuple: a pair, an array or a complex
* number. Two pairs are ../utility/pair_common_reference.hpp's.
*
*   FROM C++23, as std has it. Before that two tuples of one type had that type
* in common even where an element is const, and here they have it without const.
*
* HOW TO USE
* ----------
*   Include this header, part of re_std's <tuple>, for re_std::common_type and
* re_std::common_reference of tuples.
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
* path:      /include/re_std/cpp/tuple/tuple_common_reference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARTS OF BOTH
    -----------------
2.  WHAT THEY HAVE IN COMMON
    ------------------------
*/

#ifndef RE_STD_TUPLE_COMMON_REFERENCE_HPP
#define RE_STD_TUPLE_COMMON_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    // re_std
    #include "../type_traits/basic_common_reference.hpp"  // the trait
    #include "../type_traits/common_reference.hpp"        // common_reference
    #include "../type_traits/common_type.hpp"             // common_type
    #include "../type_traits/is_same.hpp"                 // is_same
    #include "../type_traits/remove_cvref.hpp"            // remove_cvref
    #include "../type_traits/void_t.hpp"                  // void_t
    #include "./tuple.hpp"                                // tuple
    #include "./tuple_get.hpp"                            // is_tuple
    #include "./tuple_param.hpp"                          // tuple_types
    #include "./tuple_storage.hpp"                        // tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  THE PARTS OF BOTH
//==============================================================================

namespace internal
{

    // tuple_common_types
    //   trait: the tuple of the types that the parts of two have in common:
    // nothing where two parts have none, or one of them has more parts.
    template<typename Types1,
             typename Types2,
             typename = void>
    struct tuple_common_types
    {};

    template<typename... T1,
             typename... T2>
    struct tuple_common_types
    <
        tuple_types<T1...>,
        tuple_types<T2...>,
        void_t<typename common_type<T1, T2>::type...>
    >
    {
        // type
        //   type: that tuple.
        typedef tuple<typename common_type<T1, T2>::type...> type;
    };

    // tuple_common_references
    //   trait: the tuple of the references that the parts of two have in
    // common, each taken as TQual and UQual make it, under the same conditions.
    template<typename                 Types1,
             typename                 Types2,
             template<typename> class TQual,
             template<typename> class UQual,
             typename = void>
    struct tuple_common_references
    {};

    template<typename...              T1,
             typename...              T2,
             template<typename> class TQual,
             template<typename> class UQual>
    struct tuple_common_references
    <
        tuple_types<T1...>,
        tuple_types<T2...>,
        TQual,
        UQual,
        void_t<typename common_reference<TQual<T1>, UQual<T2> >::type...>
    >
    {
        // type
        //   type: that tuple.
        typedef tuple<
            typename common_reference<TQual<T1>, UQual<T2> >::type...> type;
    };

    // tuple_beside
    //   constant: whether one of the two is a tuple and the other one, too, or
    // stands for one, neither of them const or a reference.
    template<typename Type1,
             typename Type2>
    inline constexpr bool tuple_beside =
        ( ( (is_tuple<Type1>::value) ||
            (is_tuple<Type2>::value) )                                 &&
          (is_same<Type1, typename remove_cvref<Type1>::type>::value)  &&
          (is_same<Type2, typename remove_cvref<Type2>::type>::value)  &&
          (tuple_pieces<Type1>::value)                                 &&
          (tuple_pieces<Type2>::value) );

}  // internal


//==============================================================================
// 2.  WHAT THEY HAVE IN COMMON
//==============================================================================

// common_type<Type1, Type2>
//   trait: the tuple of what the parts have in common, where one is a tuple.
template<typename Type1,
         typename Type2>
requires (internal::tuple_beside<Type1, Type2>)  &&
         requires
         {
             typename internal::tuple_common_types<
                 typename internal::tuple_pieces<Type1>::types,
                 typename internal::tuple_pieces<Type2>::types>::type;
         }
struct common_type<Type1, Type2>
{
    // type
    //   type: that tuple.
    typedef typename internal::tuple_common_types<
        typename internal::tuple_pieces<Type1>::types,
        typename internal::tuple_pieces<Type2>::types>::type type;
};

// basic_common_reference<Type1, Type2, TQual, UQual>
//   trait: the tuple of the references that the parts have in common, where one
// is a tuple.
template<typename                 Type1,
         typename                 Type2,
         template<typename> class TQual,
         template<typename> class UQual>
requires (internal::tuple_beside<Type1, Type2>)  &&
         requires
         {
             typename internal::tuple_common_references<
                 typename internal::tuple_pieces<Type1>::types,
                 typename internal::tuple_pieces<Type2>::types,
                 TQual, UQual>::type;
         }
struct basic_common_reference<Type1, Type2, TQual, UQual>
{
    // type
    //   type: that tuple.
    typedef typename internal::tuple_common_references<
        typename internal::tuple_pieces<Type1>::types,
        typename internal::tuple_pieces<Type2>::types,
        TQual, UQual>::type type;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER


#endif  // RE_STD_TUPLE_COMMON_REFERENCE_HPP
