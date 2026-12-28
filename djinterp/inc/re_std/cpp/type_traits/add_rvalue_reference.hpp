/*******************************************************************************
* djinterp [re_std]                                     add_rvalue_reference.hpp
*
* add_rvalue_reference trait header:
*   Yields the rvalue-reference form of Type. If Type is `void` (any
* cv-qualification), the trait is a no-op. If Type is an lvalue
* reference, reference collapsing yields an lvalue reference (`U& &&`
* collapses to `U&`). If Type is already an rvalue reference, it is
* yielded unchanged.
*
*     add_rvalue_reference<int>::type             -> int&&
*     add_rvalue_reference<int&>::type            -> int&     (collapse)
*     add_rvalue_reference<int&&>::type           -> int&&    (idempotent)
*     add_rvalue_reference<void>::type            -> void     (no-op)
*
*   PORTABILITY:
*   Rvalue references are a C++11 feature. On C++98/03 this trait is a
* pure passthrough - it yields Type unchanged for any input. This
* preserves compilation but is semantically degraded; calling code that
* requires an rvalue reference must itself be gated on
* RE_STD_LANG_HAS_RVALUE_REFERENCES.
*
* HOW TO USE
* ----------
*   Include this header for re_std::add_rvalue_reference and
* re_std::add_rvalue_reference_t, part of re_std's <type_traits>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/type_traits/add_rvalue_reference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADD_RVALUE_REFERENCE
    --------------------
2.  ADD_RVALUE_REFERENCE_T (C++11+ alias)
    -------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ADD_RVALUE_REFERENCE_HPP
#define RE_STD_TYPE_TRAITS_ADD_RVALUE_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"            // RE_STD_* configuration
#include "./add_lvalue_reference.hpp"  // internal::void_of_reference


namespace re_std
{


//==============================================================================
// 1.  ADD_RVALUE_REFERENCE
//==============================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    namespace internal
    {

        // rvalue_reference_of
        //   trait: Type itself, of which no reference can be formed: void, and
        // a function type that has const, volatile, & or && after its
        // parameters.
        template<typename Type,
                 typename = void>
        struct rvalue_reference_of
        {
            // type
            //   type: Type.
            typedef Type type;
        };

        // rvalue_reference_of<Type, void>
        //   trait: Type&&, for every other type.
        template<typename Type>
        struct rvalue_reference_of<
            Type,
            typename void_of_reference<Type&&>::type>
        {
            // type
            //   type: Type&&.
            typedef Type&& type;
        };

    }  // internal

    // add_rvalue_reference
    //   trait: yields Type&& for referenceable Type, and any other as it is;
    // reference collapsing turns `U& &&` into `U&` and `U&& &&` into `U&&`.
    template<typename Type>
    struct add_rvalue_reference
    {
        // type
        //   type: Type&&, an rvalue reference to Type, which collapses to Type&
        // when Type is an lvalue reference.
        typedef typename internal::rvalue_reference_of<Type>::type type;
    };

#else  // C++98/03: rvalue references unavailable. Passthrough.

    // add_rvalue_reference
    //   trait: passthrough on C++98/03 (rvalue references unavailable).
    template<typename Type>
    struct add_rvalue_reference
    {
        // type
        //   type: Type unchanged: C++98 has no rvalue references.
        typedef Type type;
    };

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


//==============================================================================
// 2.  ADD_RVALUE_REFERENCE_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // add_rvalue_reference_t
    //   alias: convenience alias for add_rvalue_reference<Type>::type.
    template<typename Type>
    using add_rvalue_reference_t =
        typename add_rvalue_reference<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_ADD_RVALUE_REFERENCE_HPP
