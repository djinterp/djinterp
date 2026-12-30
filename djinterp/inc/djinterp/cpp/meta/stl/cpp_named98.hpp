/*******************************************************************************
* djinterp [meta]                                                cpp_named98.hpp
*
* The C++98 named-requirement traits, by sizeof-based SFINAE.
*   Provides compile-time detection of fundamental named requirements using
* C++98-compatible sizeof-based SFINAE techniques. These traits predate
* <type_traits> and rely on overload resolution with sized return types.
*   Supported requirements:
*     - DefaultConstructible  (is_default_constructible)
*     - CopyConstructible     (is_copy_constructible)
*     - CopyAssignable        (is_copy_assignable)
*     - Destructible          (is_destructible)
*     - ScalarType            (is_scalar, limited - see note)
*   Limitations:
*     - MoveConstructible and MoveAssignable are not available (no rvalue
*       references in C++98).
*     - sizeof-based SFINAE cannot detect private/deleted constructors on all
*       compilers. Traits default to true for non-class types and may require
*       manual specialization for complex user-defined types.
*     - Expression SFINAE is not fully supported in C++98; these traits use
*       function-signature SFINAE which is more portable but less precise.
*     - is_scalar uses explicit specializations and cannot detect enumeration
*       types without compiler intrinsics. Enums will report false.
*   Naming conventions:
*     djinterp::re_std::is_default_constructible<T>::value
*     djinterp::re_std::is_copy_constructible<T>::value
*     djinterp::re_std::is_copy_assignable<T>::value
*     djinterp::re_std::is_destructible<T>::value
*
* HOW TO USE
* ----------
*   Include it, or the layer for your standard, and read
* re_std::is_default_constructible<T>::value and the rest.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. From C++11 it is empty, and
* cpp_named11.hpp takes its place.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/meta/stl/cpp_named98.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.27
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMED REQUIREMENT TRAITS (C++98)
    --------------------------------
2.  TYPE CLASSIFICATION TRAITS (C++98)
    ----------------------------------
3.  COMPARISON TRAITS (C++98)
    -------------------------
4.  CONTAINER TRAITS (C++98)
    ------------------------
5.  ITERATOR TRAITS (C++98)
    -----------------------
*/

#ifndef DJINTERP_META_STL_CPP_NAMED98_HPP
#define DJINTERP_META_STL_CPP_NAMED98_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "cpp_named98.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// C++98 SFINAE-based implementations are only active when <type_traits>
// is not available; C++11 supersedes these with compiler-intrinsic traits.
#if !D_ENV_LANG_IS_CPP11_OR_HIGHER

// std

NS_DJINTERP
D_NAMESPACE(stl)

NS_INTERNAL

    // yes_type
    //   type: sizeof-distinguishable return type for SFINAE success.
    typedef char yes_type;

    // no_type
    //   type: sizeof-distinguishable return type for SFINAE failure.
    struct no_type
    {
        char m_padding[2];
    };

    // default_constructible_test
    //   trait: internal SFINAE test for default construction viability.
    template<typename T>
    struct default_constructible_test
    {
    private:
        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(new U)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

    // copy_constructible_test
    //   trait: internal SFINAE test for copy construction viability.
    template<typename T>
    struct copy_constructible_test
    {
    private:
        static
        T& m_make_ref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(U(m_make_ref()))]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

    // copy_assignable_test
    //   trait: internal SFINAE test for copy assignment viability.
    template<typename T>
    struct copy_assignable_test
    {
    private:
        static
        T& m_make_lref();

        static
        const T& m_make_cref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(m_make_lref() = m_make_cref(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

    // destructible_test
    //   trait: internal SFINAE test for destructor viability.
    // note: in C++98 almost all complete types are destructible; this test
    // catches incomplete types and types with inaccessible destructors on
    // compilers that support sizeof-based SFINAE in this context.
    template<typename T>
    struct destructible_test
    {
    private:
        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(static_cast<U*>(0)->~U(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

NS_END  // internal


//==============================================================================
// 1.  NAMED REQUIREMENT TRAITS (C++98)
//==============================================================================

// is_default_constructible
//   trait: evaluates to true if T can be default-constructed.
// note: may produce false positives for types with private constructors on
// some C++98 compilers. See cpp_named11.hpp for a precise implementation.
template<typename T>
struct is_default_constructible
{
    static const bool value =
        internal::default_constructible_test<T>::value;
};

// is_copy_constructible
//   trait: evaluates to true if T can be copy-constructed from a
// const lvalue reference.
template<typename T>
struct is_copy_constructible
{
    static const bool value =
        internal::copy_constructible_test<T>::value;
};

// is_copy_assignable
//   trait: evaluates to true if T can be copy-assigned from a
// const lvalue reference.
template<typename T>
struct is_copy_assignable
{
    static const bool value =
        internal::copy_assignable_test<T>::value;
};

// is_destructible
//   trait: evaluates to true if T has an accessible destructor.
template<typename T>
struct is_destructible
{
    static const bool value =
        internal::destructible_test<T>::value;
};


//==============================================================================
// 2.  TYPE CLASSIFICATION TRAITS (C++98)
//==============================================================================

NS_INTERNAL

    // remove_cv_98
    //   trait: strips top-level const and volatile qualifiers (C++98).
    template<typename T>
    struct remove_cv_98
    {
        typedef T type;
    };

    template<typename T>
    struct remove_cv_98<const T>
    {
        typedef T type;
    };

    template<typename T>
    struct remove_cv_98<volatile T>
    {
        typedef T type;
    };

    template<typename T>
    struct remove_cv_98<const volatile T>
    {
        typedef T type;
    };

    // is_scalar_helper
    //   trait: primary template; defaults to non-scalar.
    template<typename T>
    struct is_scalar_helper
    {
        static const bool value = false;
    };

    // is_scalar_helper specializations
    //   trait: explicit specializations for arithmetic types.
    template<>
    struct is_scalar_helper<bool>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<char>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<signed char>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<unsigned char>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<wchar_t>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<short>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<unsigned short>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<int>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<unsigned int>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<long>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<unsigned long>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<float>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<double>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<long double>
    {
        static const bool value = true;
    };

    //   long long, where the build has it (an extension below C++11, absent
    // in ISO strict C++98), with its diagnostic bracketed (decision 4.6)
#if D_ENV_HAS_LONG_LONG
    D_LONG_LONG_DIAG_PUSH
    template<>
    struct is_scalar_helper<long long>
    {
        static const bool value = true;
    };

    template<>
    struct is_scalar_helper<unsigned long long>
    {
        static const bool value = true;
    };
    D_LONG_LONG_DIAG_POP
#endif  // D_ENV_HAS_LONG_LONG

    // is_scalar_helper<T*>
    //   trait: partial specialization for pointer types.
    template<typename T>
    struct is_scalar_helper<T*>
    {
        static const bool value = true;
    };

    // is_scalar_helper<T C::*>
    //   trait: partial specialization for pointer-to-member types.
    template<typename T,
             typename C>
    struct is_scalar_helper<T C::*>
    {
        static const bool value = true;
    };

NS_END  // internal

// is_scalar
//   trait: evaluates to true if T is a scalar type (arithmetic,
// pointer, pointer-to-member, or enumeration).
// note: C++98 implementation cannot detect enumeration types without
// compiler intrinsics. Enum types will report false. See cpp_named11.hpp
// for a complete implementation.
template<typename T>
struct is_scalar
{
    static const bool value =
        internal::is_scalar_helper<
            typename internal::remove_cv_98<T>::type>::value;
};


//==============================================================================
// 3.  COMPARISON TRAITS (C++98)
//==============================================================================

NS_INTERNAL

    // equality_comparable_test
    //   trait: internal SFINAE test for operator== viability.
    template<typename T>
    struct equality_comparable_test
    {
    private:
        static
        T& m_make_ref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(m_make_ref() == m_make_ref(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

    // less_than_comparable_test
    //   trait: internal SFINAE test for operator< viability.
    template<typename T>
    struct less_than_comparable_test
    {
    private:
        static
        T& m_make_ref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(m_make_ref() < m_make_ref(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<T>(0)) == sizeof(yes_type));
    };

NS_END  // internal

// is_equality_comparable
//   trait: evaluates to true if T supports operator==.
// note: C++98 implementation tests syntactic validity only; does not
// verify that the result is convertible to bool. See cpp_named11.hpp for
// a precise implementation.
template<typename T>
struct is_equality_comparable
{
    static const bool value =
        internal::equality_comparable_test<T>::value;
};

// is_less_than_comparable
//   trait: evaluates to true if T supports operator<.
// note: same limitations as is_equality_comparable above.
template<typename T>
struct is_less_than_comparable
{
    static const bool value =
        internal::less_than_comparable_test<T>::value;
};


//==============================================================================
// 4.  CONTAINER TRAITS (C++98)
//==============================================================================

NS_INTERNAL

    // container_test
    //   trait: internal SFINAE test for basic Container member
    // viability (begin, end, size).
    template<typename C>
    struct container_test
    {
    private:
        static
        C& m_make_ref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof( m_make_ref().begin(), m_make_ref().end(),
                                  m_make_ref().size(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<C>(0)) == sizeof(yes_type));
    };

NS_END  // internal

// is_container
//   trait: evaluates to true if C has begin(), end(), and size()
// members (partial Container check).
// note: C++98 implementation cannot verify nested types (value_type,
// iterator, etc.). See cpp_named11.hpp for a thorough implementation.
template<typename C>
struct is_container
{
    static const bool value =
        internal::container_test<C>::value;
};


//==============================================================================
// 5.  ITERATOR TRAITS (C++98)
//==============================================================================

NS_INTERNAL

    // legacy_iterator_test
    //   trait: internal SFINAE test for LegacyIterator viability:
    // dereferenceable (*it) and incrementable (++it).
    template<typename I>
    struct legacy_iterator_test
    {
    private:
        static
        I& m_make_ref();

        template<typename U>
        static
        yes_type m_test(
            int (*_probe)[sizeof(*m_make_ref(), ++m_make_ref(), 1)]
        );

        template<typename U>
        static
        no_type m_test(
            ...
        );

    public:
        static const bool value =
            (sizeof(m_test<I>(0)) == sizeof(yes_type));
    };

NS_END  // internal

// is_legacy_iterator
//   trait: evaluates to true if I supports dereference (*it) and
// prefix increment (++it) (partial LegacyIterator check).
// note: C++98 implementation cannot verify iterator_traits nested
// types or CopyConstructible/CopyAssignable requirements. See
// cpp_named11.hpp for a thorough implementation.
template<typename I>
struct is_legacy_iterator
{
    static const bool value =
        internal::legacy_iterator_test<I>::value;
};

NS_END  // stl
NS_END  // djinterp

#endif  // !D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_META_STL_CPP_NAMED98_HPP
