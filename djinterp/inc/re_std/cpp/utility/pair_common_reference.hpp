/*******************************************************************************
* djinterp [re_std]                                    pair_common_reference.hpp
*
* what two pairs have in common:
*   common_type of two pairs is the pair of their members' common types, and
* common_reference the pair of their members' common references, where there are
* such. So a pair of references and the pair that it refers to have something in
* common, as an iterator's reference and its value must have, and an algorithm
* can compare a pair<const int, char> with a pair<int, char>.
*
*   FROM C++11, though std has it from C++23. Before C++23 two pairs of one type
* have that type in common even where a member is const, as std has it there;
* from C++23 on they have it without const.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/utility/pair_common_reference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP
#define RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <type_traits>  // std::basic_common_reference
#endif

// re_std
#include "../type_traits/basic_common_reference.hpp"  // the trait
#include "../type_traits/common_reference.hpp"        // common_reference
#include "../type_traits/common_type.hpp"             // common_type
#include "../type_traits/conditional.hpp"             // conditional
#include "../type_traits/is_same.hpp"                 // is_same
#include "../type_traits/type_identity.hpp"           // type_identity
#include "../type_traits/void_t.hpp"                  // void_t
#include "./pair.hpp"                                 // pair


namespace re_std
{

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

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

#else

namespace internal
{

    // pair_common_types
    //   trait: the pair of the types that the members of two have in common:
    // nothing, where two have none.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2,
             typename = void>
    struct pair_common_types
    {};

    // pair_common_types<T1, T2, U1, U2, void_t<...> >
    //   trait: has it.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2>
    struct pair_common_types<T1,
                             T2,
                             U1,
                             U2,
                             void_t<typename common_type<T1, U1>::type,
                                    typename common_type<T2, U2>::type> >
    {
        // type
        //   type: that pair.
        typedef pair<typename common_type<T1, U1>::type,
                     typename common_type<T2, U2>::type> type;
    };

    // pair_common_references
    //   trait: the pair of the references that the members of two have in
    // common, each as TQual and UQual made it: nothing, where two have none.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2,
             typename = void>
    struct pair_common_references
    {};

    // pair_common_references<T1, T2, U1, U2, void_t<...> >
    //   trait: has it.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2>
    struct pair_common_references<
        T1,
        T2,
        U1,
        U2,
        void_t<typename common_reference<T1, U1>::type,
               typename common_reference<T2, U2>::type> >
    {
        // type
        //   type: that pair.
        typedef pair<typename common_reference<T1, U1>::type,
                     typename common_reference<T2, U2>::type> type;
    };

    // pair_common_none
    //   struct: says nothing.
    struct pair_common_none
    {};

}  // internal

// common_type<pair<T1, T2>, pair<U1, U2> >
//   trait: the pair of what the members have in common; that of two of one type
// is that type.
template<typename T1,
         typename T2,
         typename U1,
         typename U2>
struct common_type<pair<T1, T2>, pair<U1, U2> >
    : conditional<
          is_same<pair<T1, T2>, pair<U1, U2> >::value,
          type_identity<pair<T1, T2> >,
          internal::pair_common_types<T1, T2, U1, U2> >::type
{};

// basic_common_reference<pair<T1, T2>, pair<U1, U2>, TQual, UQual>
//   trait: the pair of the references that the members have in common; it says
// nothing of two of one type, which have that.
template<typename                 T1,
         typename                 T2,
         typename                 U1,
         typename                 U2,
         template<typename> class TQual,
         template<typename> class UQual>
struct basic_common_reference<pair<T1, T2>, pair<U1, U2>, TQual, UQual>
    : conditional<
          is_same<pair<T1, T2>, pair<U1, U2> >::value,
          internal::pair_common_none,
          internal::pair_common_references<TQual<T1>,
                                           TQual<T2>,
                                           UQual<U1>,
                                           UQual<U2> > >::type
{};

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

}  // re_std

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

namespace std
{

// basic_common_reference<re_std::pair<T1, T2>, re_std::pair<U1, U2>, ...>
//   trait: what re_std says of two of its pairs, so that std's algorithms take
// a range that gives pairs of references.
template<typename                 T1,
         typename                 T2,
         typename                 U1,
         typename                 U2,
         template<typename> class TQual,
         template<typename> class UQual>
requires requires
{
    typename re_std::basic_common_reference<re_std::pair<T1, T2>,
                                            re_std::pair<U1, U2>,
                                            TQual,
                                            UQual>::type;
}
struct basic_common_reference<re_std::pair<T1, T2>,
                              re_std::pair<U1, U2>,
                              TQual,
                              UQual>
{
    // type
    //   type: that pair.
    using type = typename re_std::basic_common_reference<
        re_std::pair<T1, T2>,
        re_std::pair<U1, U2>,
        TQual,
        UQual>::type;
};

}  // std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_PAIR_COMMON_REFERENCE_HPP
